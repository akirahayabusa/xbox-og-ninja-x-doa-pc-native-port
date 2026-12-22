// UPnP port forwarding for online play (net/upnp.h). Xbox Live peers connect to each other directly on UDP 3074; behind
// a home router a peer elsewhere reaches this PC only if the router lets it in. A router with UPnP (an Internet Gateway
// Device) does that when asked: the forwarding is added when the Xbox opens its port and taken away at exit. A
// forwarding of that port made by anything else (another device of the home, or this PC's own Teredo) is left alone and
// the next port used; one left by this port (a crash) is recognised by its description and made again.
//
// A small client of its own, every socket bound to this PC's LAN address: Windows' UPnP client (HNetCfg.NATUPnP) looks
// for the router through the default route, and with a proxy's TUN adapter that route is the TUN, which never reaches
// the router (2026-12-07: a Huawei IGD answered an SSDP search sent from the Wi-Fi address, none sent unbound). SSDP
// finds the router, its description gives the WANIPConnection / WANPPPConnection control URL, SOAP does the rest. The
// calls block for seconds, so they run on a thread of their own, never the network or the game's.
#include "net/upnp.h"

#include "common.h"

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

#include <mutex>
#include <string>
#include <thread>

namespace {

const char *const kDescription = "Xbox PC port online play"; // ours, whatever program of the port made it

std::mutex g_lock;
HANDLE g_done = nullptr; // the forwarding thread finished
bool g_started = false;
uint16_t g_mapped_port = 0; // the external port this run forwarded (0: none)
uint32_t g_pc_ip = 0;
std::string g_control_host, g_control_path, g_service; // the router's control endpoint, found once
uint16_t g_control_port = 0;

std::string ip_text(uint32_t ip)
{
    char b[16];
    snprintf(b, sizeof b, "%u.%u.%u.%u", ip >> 24, (ip >> 16) & 255, (ip >> 8) & 255, ip & 255);
    return b;
}

std::string lower(std::string s)
{
    for (char &c : s) c = (char)tolower((unsigned char)c);
    return s;
}

// http://host[:port]/path
bool split_url(const std::string &url, std::string *host, uint16_t *port, std::string *path)
{
    const size_t at = lower(url).find("http://");
    if (at == std::string::npos) return false;
    std::string rest = url.substr(at + 7);
    size_t slash = rest.find('/');
    std::string hp = rest.substr(0, slash);
    *path = slash == std::string::npos ? "/" : rest.substr(slash);
    size_t colon = hp.find(':');
    *host = hp.substr(0, colon);
    *port = colon == std::string::npos ? 80 : (uint16_t)atoi(hp.c_str() + colon + 1);
    return !host->empty();
}

// One HTTP request over a socket bound to this PC's LAN address; the whole answer (Connection: close), "" on failure
std::string http(const std::string &host, uint16_t port, const std::string &request)
{
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) return "";
    DWORD t = 4000;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char *)&t, sizeof t);
    setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, (const char *)&t, sizeof t);
    sockaddr_in me = {};
    me.sin_family = AF_INET;
    me.sin_addr.s_addr = htonl(g_pc_ip);
    sockaddr_in to = {};
    to.sin_family = AF_INET;
    to.sin_port = htons(port);
    std::string out;
    if (bind(s, (sockaddr *)&me, sizeof me) == 0 && inet_pton(AF_INET, host.c_str(), &to.sin_addr) == 1 &&
        connect(s, (sockaddr *)&to, sizeof to) == 0 && send(s, request.data(), (int)request.size(), 0) == (int)request.size()) {
        char b[4096];
        for (int n; out.size() < (1u << 20) && (n = recv(s, b, sizeof b, 0)) > 0;) out.append(b, n); // (1 MB: a router's is a few KB)
    }
    closesocket(s);
    return out;
}

// The text of the first <tag>...</tag> in xml from position from (any namespace prefix on the tag)
std::string xml_value(const std::string &xml, const std::string &tag, size_t from = 0, size_t *end = nullptr)
{
    const std::string lx = lower(xml), lt = lower(tag);
    for (size_t i = lx.find(lt + ">", from); i != std::string::npos; i = lx.find(lt + ">", i + 1)) {
        if (i == 0 || (lx[i - 1] != '<' && lx[i - 1] != ':')) continue; // a whole tag name
        size_t open = lx.rfind('<', i);
        if (open == std::string::npos || lx[open + 1] == '/') continue;
        size_t start = i + lt.size() + 1, close = lx.find("</", start);
        if (close == std::string::npos) return "";
        if (end) *end = close;
        return xml.substr(start, close - start);
    }
    return "";
}

// SSDP: the router's description URL, the search sent from this PC's LAN address (3 s)
std::string find_router()
{
    SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == INVALID_SOCKET) return "";
    sockaddr_in me = {};
    me.sin_family = AF_INET;
    me.sin_addr.s_addr = htonl(g_pc_ip);
    in_addr iface;
    iface.s_addr = htonl(g_pc_ip);
    int ttl = 2;
    DWORD t = 500;
    setsockopt(s, IPPROTO_IP, IP_MULTICAST_IF, (const char *)&iface, sizeof iface);
    setsockopt(s, IPPROTO_IP, IP_MULTICAST_TTL, (const char *)&ttl, sizeof ttl);
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char *)&t, sizeof t);
    std::string location;
    if (bind(s, (sockaddr *)&me, sizeof me) == 0) {
        sockaddr_in to = {};
        to.sin_family = AF_INET;
        to.sin_port = htons(1900);
        inet_pton(AF_INET, "239.255.255.250", &to.sin_addr);
        for (const char *st : {"urn:schemas-upnp-org:device:InternetGatewayDevice:1", "urn:schemas-upnp-org:service:WANIPConnection:1"}) {
            std::string m = std::string("M-SEARCH * HTTP/1.1\r\nHOST: 239.255.255.250:1900\r\nMAN: \"ssdp:discover\"\r\nMX: 2\r\nST: ") + st + "\r\n\r\n";
            sendto(s, m.data(), (int)m.size(), 0, (sockaddr *)&to, sizeof to);
        }
        const ULONGLONG end = GetTickCount64() + 3000;
        char b[2048];
        while (location.empty() && GetTickCount64() < end) {
            int n = recv(s, b, sizeof b - 1, 0);
            if (n <= 0) continue;
            b[n] = 0;
            std::string a = b, la = lower(a);
            size_t i = la.find("\nlocation:");
            if (i == std::string::npos) continue;
            size_t e = a.find('\r', i);
            location = a.substr(i + 10, e == std::string::npos ? std::string::npos : e - i - 10);
            while (!location.empty() && location[0] == ' ') location.erase(0, 1);
        }
    }
    closesocket(s);
    return location;
}

// The router's WANIPConnection (or WANPPPConnection) control URL, from its description
bool find_control()
{
    std::string url = find_router();
    if (url.empty()) return false;
    std::string host, path;
    uint16_t port;
    if (!split_url(url, &host, &port, &path)) return false;
    std::string desc = http(host, port, "GET " + path + " HTTP/1.1\r\nHost: " + host + ":" + std::to_string(port) + "\r\nConnection: close\r\n\r\n");
    const std::string ld = lower(desc);
    for (const char *svc : {"urn:schemas-upnp-org:service:wanipconnection:2", "urn:schemas-upnp-org:service:wanipconnection:1",
                            "urn:schemas-upnp-org:service:wanpppconnection:1"}) {
        size_t at = ld.find(std::string(svc) + "<");
        if (at == std::string::npos) continue;
        std::string control = xml_value(desc, "controlURL", at);
        if (control.empty()) continue;
        g_service = desc.substr(at, strlen(svc));
        if (lower(control).rfind("http://", 0) == 0) {
            if (!split_url(control, &g_control_host, &g_control_port, &g_control_path)) return false;
        } else {
            g_control_host = host;
            g_control_port = port;
            g_control_path = control[0] == '/' ? control : "/" + control;
        }
        return true;
    }
    logf("[net] UPnP: the router at %s has no WANIPConnection / WANPPPConnection service", url.c_str());
    return false;
}

// A SOAP action on the router; its answer ("" when none). *ok: HTTP 200.
std::string soap(const char *action, const std::string &args, bool *ok)
{
    std::string body = "<?xml version=\"1.0\"?>\r\n<s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" "
                       "s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\"><s:Body><u:" + std::string(action) +
                       " xmlns:u=\"" + g_service + "\">" + args + "</u:" + action + "></s:Body></s:Envelope>\r\n";
    std::string req = "POST " + g_control_path + " HTTP/1.1\r\nHost: " + g_control_host + ":" + std::to_string(g_control_port) +
                      "\r\nContent-Type: text/xml; charset=\"utf-8\"\r\nSOAPAction: \"" + g_service + "#" + action +
                      "\"\r\nContent-Length: " + std::to_string(body.size()) + "\r\nConnection: close\r\n\r\n" + body;
    std::string a = http(g_control_host, g_control_port, req);
    *ok = a.rfind("HTTP/1.", 0) == 0 && a.size() > 12 && a.compare(9, 3, "200") == 0;
    return a;
}

std::string port_args(uint16_t port)
{
    return "<NewRemoteHost></NewRemoteHost><NewExternalPort>" + std::to_string(port) + "</NewExternalPort><NewProtocol>UDP</NewProtocol>";
}

void forward(uint16_t external, uint16_t host_port)
{
    const std::string me = ip_text(g_pc_ip);
    if (!find_control()) {
        logf("[net] UPnP: no router answered from %s (none with UPnP, or UPnP off in it): UDP %u is not forwarded; peers "
             "elsewhere may not reach this PC unless the router forwards it", me.c_str(), external);
        SetEvent(g_done);
        return;
    }
    // The port itself, else the next few: a router port already forwarded by someone else, to another device of the home
    // or to this PC (Windows' Teredo takes UDP 3074: "Teredo 192.168.2.42:3074->3074 UDP", 2026-12-07), is left to it, and the
    // forwarding made from the next free one. A router keeps a forwarding's outside port for this PC's own packets
    // from that inside port, so Xbox Live sees, and gives peers, the port that leads here.
    bool ok = false;
    uint16_t outside = external;
    for (; outside < external + 6; outside++) {
        std::string have = soap("GetSpecificPortMappingEntry", port_args(outside), &ok);
        if (ok) { // already there: ours (our description) or someone else's, this PC's own Teredo included
            const std::string client = xml_value(have, "NewInternalClient"), desc = xml_value(have, "NewPortMappingDescription");
            // A router that keeps no description: a forwarding to this very address and port is taken for ours too
            const bool ours = desc == kDescription ||
                              (desc.empty() && client == me && xml_value(have, "NewInternalPort") == std::to_string(host_port));
            if (!ours) {
                logf("[net] UPnP: the router's UDP %u already goes to %s (\"%s\", not this port's): left as it is",
                     outside, client.c_str(), desc.c_str());
                continue;
            }
            soap("DeletePortMapping", port_args(outside), &ok);
        }
        soap("AddPortMapping",
             port_args(outside) + "<NewInternalPort>" + std::to_string(host_port) + "</NewInternalPort><NewInternalClient>" + me +
                 "</NewInternalClient><NewEnabled>1</NewEnabled><NewPortMappingDescription>" + kDescription +
                 "</NewPortMappingDescription><NewLeaseDuration>0</NewLeaseDuration>",
             &ok);
        if (ok) {
            std::lock_guard<std::mutex> l(g_lock);
            g_mapped_port = outside;
            logf("[net] UPnP: the router (%s) forwards UDP %u to %s:%u", g_control_host.c_str(), outside, me.c_str(), host_port);
        } else {
            logf("[net] UPnP: the router (%s) refused to forward UDP %u", g_control_host.c_str(), outside);
        }
        break;
    }
    if (outside == external + 6)
        logf("[net] UPnP: the router's UDP %u-%u are all forwarded elsewhere: nothing forwarded to this PC", external, external + 5);
    SetEvent(g_done);
}

} // namespace

void upnp_forward(uint16_t external_port, uint32_t pc_ip, uint16_t host_port)
{
    if (!g_cfg.online_upnp || !pc_ip) return;
    {
        std::lock_guard<std::mutex> l(g_lock);
        if (g_started) return; // once a run
        g_started = true;
    }
    g_pc_ip = pc_ip;
    g_done = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    std::thread(forward, external_port, host_port).detach();
}

void upnp_close(unsigned wait_ms)
{
    if (!g_done) return;
    const ULONGLONG start = GetTickCount64();
    WaitForSingleObject(g_done, wait_ms); // a forward still being made: let it finish first
    uint16_t port;
    {
        std::lock_guard<std::mutex> l(g_lock);
        port = g_mapped_port;
        g_mapped_port = 0;
    }
    if (!port || GetTickCount64() - start >= wait_ms) return;
    bool ok = false;
    soap("DeletePortMapping", port_args(port), &ok);
    logf("[net] UPnP: forwarding of UDP %u taken away at exit%s", port, ok ? "" : " (the router did not confirm)");
}
