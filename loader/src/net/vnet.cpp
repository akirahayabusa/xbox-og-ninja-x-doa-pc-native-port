// Virtual network for online play (net/vnet.h). Only what an Xbox needs to reach Xbox Live: ARP for the gateway, a
// DHCP lease, DNS relayed to Insignia's server (or to a PC running InsigniaDNS, hayabusa.ini online_dns_mode = insigniadns,
// or where the console's settings send it, = console), and UDP through host sockets (Kerberos on 88, the security gateway
// on 3074: everything after sign-in travels inside that UDP tunnel), and TCP through host sockets (Insignia's content
// server: downloads and notices). IP fragments are reassembled before they leave
// and large replies are fragmented for the Xbox. Nothing of the payloads is logged.
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>

#include "net/vnet.h"

#include "common.h"
#include "d3d/perfhud.h"
#include "kernel/xboxkrnl.h"
#include "net/nvnet.h"
#include "net/upnp.h"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <map>
#include <set>
#include <mutex>
#include <string>
#include <vector>

void note_frame(const char *dir, const uint8_t *f, size_t len);

namespace {

// A Kerberos answer that is an error (KRB-ERROR, [APPLICATION 30]): its error-code ([6] INTEGER) logged, the one
// number that says why a sign-in was refused (an account or console Insignia does not take, a clock too far off). The
// rest of the answer is not looked at or logged.
void krb_error_log(const uint8_t *p, int n)
{
    // DER: a tag, a length (short, or 0x81 / 0x82 long form), then the contents
    auto item = [&](int at, int end, uint8_t *tag, int *body, int *len) {
        if (at + 2 > end) return false;
        *tag = p[at];
        int l = p[at + 1], h = 2;
        if (l == 0x81 && at + 3 <= end) l = p[at + 2], h = 3;
        else if (l == 0x82 && at + 4 <= end) l = p[at + 2] << 8 | p[at + 3], h = 4;
        else if (l & 0x80) return false;
        *body = at + h;
        *len = l;
        return *body + l <= end;
    };
    uint8_t tag;
    int body, len;
    if (!item(0, n, &tag, &body, &len) || tag != 0x7E) return; // not an error
    if (!item(body, n, &tag, &body, &len) || tag != 0x30) return;
    const int end = body + len;
    for (int at = body; item(at, end, &tag, &body, &len); at = body + len) {
        if (tag != 0xA6) continue; // error-code
        uint8_t t2;
        int b2, l2;
        if (!item(body, body + len, &t2, &b2, &l2) || t2 != 0x02 || l2 < 1 || l2 > 4) return;
        int32_t code = (int8_t)p[b2];
        for (int i = 1; i < l2; i++) code = code << 8 | p[b2 + i];
        const char *name = code == 6 ? "client unknown" : code == 7 ? "server unknown" : code == 12 ? "KDC policy rejects the request" : code == 18 ? "client revoked"
                         : code == 23 ? "key expired" : code == 24 ? "pre-authentication failed (wrong key)"
                         : code == 25 ? "pre-authentication required" : code == 37 ? "clock skew too great"
                         : code == 41 ? "message modified" : code == 60 ? "generic" : "";
        logf("[net] Kerberos error %d%s%s", code, *name ? ": " : "", name);
        return;
    }
}

constexpr uint32_t NET = 0x0A000200;               // 10.0.2.0/24: the virtual gateway and DNS relay
constexpr uint32_t GW_IP = NET | 2, DNS_IP = NET | 3;
// The Xbox's address, its network and router (choose_guest_address): this PC's LAN address, else 10.0.2.15 in the
// virtual network. Xbox Live sends to a peer's LAN address when the two share one public address (one router): with
// every port at 10.0.2.15 a peer looked like the console itself and joining it never left the game (docs/09, r209).
uint32_t g_guest_ip = NET | 15, g_lan = NET, g_lan_mask = 0xFFFFFF00, g_lan_gw = GW_IP;
uint32_t g_pc_ip = 0; // this PC's LAN address (0: none found), where UPnP sends the router's port
const uint8_t kGwMac[6] = {0x52, 0x55, 0x0A, 0x00, 0x02, 0x02};
constexpr int MTU = 1500;
constexpr size_t kPeersLogged = 1024; // addresses logged a run at most: anybody on the internet can send to a forwarded port

uint8_t g_guest_mac[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
uint32_t g_dns_server;  // host byte order
bool g_dns_pc;          // g_dns_server is the InsigniaDNS of online_dns_mode = insigniadns (not Insignia's instead)
WSAEVENT g_sock_event;

bool xbox_dns_name(const std::string &name);
DWORD WINAPI refresh_after_silence(void *);
std::vector<uint32_t> dns_order(const std::string &name, uint32_t asked);

struct Flow {
    SOCKET s = INVALID_SOCKET;
    uint16_t guest_port = 0;
    bool dns = false;     // a DNS relay: replies come from the server the Xbox asked (dns_server:53)
    uint32_t dns_server = 0;
    std::vector<uint32_t> dns_servers; // host servers to try, in order (registration vs Xbox Live, fallback)
    std::vector<uint8_t> dns_query;    // the query, to send again to the next server after a timeout
    size_t dns_try = 0;
    uint64_t last_use = 0;
    uint64_t asked = 0; // a DNS query sent and not answered yet: when (kclock_ms)
    uint32_t sent = 0, received = 0;
};
std::map<uint16_t, Flow> g_flows;     // guest source port -> socket
std::map<uint16_t, Flow> g_dns_flows; // the same for DNS queries (relayed to Insignia's server)

struct Frag {
    std::vector<uint8_t> data;
    std::vector<bool> have;
    size_t total = 0;
    uint64_t started = 0;
};
std::map<uint64_t, Frag> g_frags; // (src, id, proto) -> reassembly

uint16_t rd16(const uint8_t *p) { return (uint16_t)(p[0] << 8 | p[1]); }
uint32_t rd32(const uint8_t *p) { return (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
void wr16(uint8_t *p, uint16_t v) { p[0] = (uint8_t)(v >> 8), p[1] = (uint8_t)v; }
void wr32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)(v >> 24), p[1] = (uint8_t)(v >> 16), p[2] = (uint8_t)(v >> 8), p[3] = (uint8_t)v; }

// A message for the player at the picture's bottom-right (d3d/perfhud.cpp), each kind once a run, and in the log
void tell(int kind, const wchar_t *text)
{
    static bool told[4];
    if (told[kind]) return;
    told[kind] = true;
    logf("[net] shown to the player: %s", narrow(text).c_str());
    perfhud::notice(text, 8000);
}
enum { TELL_FAKE_DNS, TELL_DNS_SILENT, TELL_CONNECTED };

std::string ip_str(uint32_t ip)
{
    char b[16];
    snprintf(b, sizeof b, "%u.%u.%u.%u", ip >> 24, (ip >> 16) & 255, (ip >> 8) & 255, ip & 255);
    return b;
}

uint32_t csum_add(uint32_t sum, const uint8_t *p, size_t n)
{
    for (size_t i = 0; i + 1 < n; i += 2) sum += rd16(p + i);
    if (n & 1) sum += p[n - 1] << 8;
    return sum;
}

uint16_t csum_fold(uint32_t sum)
{
    while (sum >> 16) sum = (sum & 0xFFFF) + (sum >> 16);
    return (uint16_t)~sum;
}

void send_eth(const uint8_t dst[6], uint16_t type, const uint8_t *payload, size_t len)
{
    std::vector<uint8_t> f(14 + len);
    memcpy(&f[0], dst, 6);
    memcpy(&f[6], kGwMac, 6);
    wr16(&f[12], type);
    memcpy(&f[14], payload, len);
    note_frame("to Xbox", f.data(), f.size());
    nvnet_to_guest(f.data(), f.size());
}

uint16_t g_ip_id = 1;

// An IP datagram to the Xbox, fragmented at the MTU
void send_ip(uint32_t src, uint32_t dst, uint8_t proto, const uint8_t *payload, size_t len, const uint8_t *dst_mac = g_guest_mac)
{
    uint16_t id = g_ip_id++;
    size_t max_data = (MTU - 20) & ~7u;
    for (size_t off = 0; off < len || (off == 0 && len == 0);) {
        size_t n = std::min(max_data, len - off);
        bool more = off + n < len;
        uint8_t h[20] = {0x45, 0};
        wr16(h + 2, (uint16_t)(20 + n));
        wr16(h + 4, id);
        wr16(h + 6, (uint16_t)((more ? 0x2000 : 0) | (off / 8)));
        h[8] = 64;
        h[9] = proto;
        wr32(h + 12, src);
        wr32(h + 16, dst);
        wr16(h + 10, csum_fold(csum_add(0, h, 20)));
        std::vector<uint8_t> pkt(h, h + 20);
        pkt.insert(pkt.end(), payload + off, payload + off + n);
        send_eth(dst_mac, 0x0800, pkt.data(), pkt.size());
        off += n;
        if (!more) break;
    }
}

void send_udp(uint32_t src, uint16_t sport, uint32_t dst, uint16_t dport, const uint8_t *data, size_t len,
              const uint8_t *dst_mac = g_guest_mac)
{
    std::vector<uint8_t> u(8 + len);
    wr16(&u[0], sport);
    wr16(&u[2], dport);
    wr16(&u[4], (uint16_t)u.size());
    memcpy(&u[8], data, len);
    uint8_t pseudo[12];
    wr32(pseudo, src);
    wr32(pseudo + 4, dst);
    pseudo[8] = 0;
    pseudo[9] = 17;
    wr16(pseudo + 10, (uint16_t)u.size());
    uint16_t c = csum_fold(csum_add(csum_add(0, pseudo, 12), u.data(), u.size()));
    wr16(&u[6], c ? c : 0xFFFF);
    send_ip(src, dst, 17, u.data(), u.size(), dst_mac);
}

// --- ARP ---

void arp(const uint8_t *a, size_t len)
{
    if (len < 28 || rd16(a + 6) != 1) return; // requests only
    uint32_t target = rd32(a + 24), sender = rd32(a + 14);
    memcpy(g_guest_mac, a + 8, 6);
    // the virtual services, and every other address of the Xbox's network (its router and the LAN's PCs: their
    // datagrams go through this PC's sockets); not the Xbox's own (a gratuitous / probe ARP)
    if (((target & 0xFFFFFF00) != NET && (target & g_lan_mask) != g_lan) || target == g_guest_ip || target == sender) return;
    uint8_t r[28];
    memcpy(r, a, 6);  // htype, ptype, hlen, plen
    wr16(r + 6, 2);   // reply
    memcpy(r + 8, kGwMac, 6);
    wr32(r + 14, target);
    memcpy(r + 18, a + 8, 6);
    wr32(r + 24, sender);
    send_eth(a + 8, 0x0806, r, sizeof r);
}

// --- DHCP ---

void dhcp(const uint8_t *b, size_t len)
{
    if (len < 240 || b[0] != 1 || rd32(b + 236) != 0x63825363) return;
    int type = 0;
    for (size_t i = 240; i < len && b[i] != 255;) {
        if (b[i] == 0) { i++; continue; }
        if (i + 1 >= len) break;
        if (b[i] == 53 && b[i + 1] >= 1) type = b[i + 2];
        i += 2 + b[i + 1];
    }
    if (type != 1 && type != 3) return; // DISCOVER, REQUEST
    std::vector<uint8_t> r(240, 0);
    r[0] = 2;
    r[1] = 1;
    r[2] = 6;
    memcpy(&r[4], b + 4, 4);    // xid
    memcpy(&r[10], b + 10, 2);  // flags
    wr32(&r[16], g_guest_ip);   // yiaddr
    wr32(&r[20], GW_IP);        // siaddr
    memcpy(&r[28], b + 28, 16); // chaddr
    wr32(&r[236], 0x63825363);
    auto opt = [&](uint8_t code, std::initializer_list<uint8_t> v) {
        r.push_back(code);
        r.push_back((uint8_t)v.size());
        r.insert(r.end(), v.begin(), v.end());
    };
    opt(53, {(uint8_t)(type == 1 ? 2 : 5)}); // OFFER / ACK
    opt(54, {10, 0, 2, 2});
    opt(51, {0, 1, 0x51, 0x80}); // 86400 s
    opt(1, {(uint8_t)(g_lan_mask >> 24), (uint8_t)(g_lan_mask >> 16), (uint8_t)(g_lan_mask >> 8), (uint8_t)g_lan_mask});
    opt(3, {(uint8_t)(g_lan_gw >> 24), (uint8_t)(g_lan_gw >> 16), (uint8_t)(g_lan_gw >> 8), (uint8_t)g_lan_gw});
    opt(6, {10, 0, 2, 3});
    r.push_back(255);
    r.resize(std::max<size_t>(r.size(), 300), 0);
    static const uint8_t bcast[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    send_udp(GW_IP, 67, 0xFFFFFFFF, 68, r.data(), r.size(), bcast);
    logf("[net] DHCP %s: Xbox %s, gateway %s, DNS 10.0.2.3 (relayed to %s)", type == 1 ? "offer" : "ack",
         ip_str(g_guest_ip).c_str(), ip_str(g_lan_gw).c_str(), ip_str(g_dns_server).c_str());
}

// --- UDP NAT ---

Flow *flow_for(uint16_t guest_port, bool dns)
{
    auto &table = dns ? g_dns_flows : g_flows;
    auto it = table.find(guest_port);
    if (it != table.end()) return &it->second;
    Flow f;
    f.s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (f.s == INVALID_SOCKET) return nullptr;
    sockaddr_in a = {};
    a.sin_family = AF_INET;
    a.sin_port = dns ? 0 : htons(guest_port); // the Xbox's own port when the host has it free (3074 for Live)
    if (bind(f.s, (sockaddr *)&a, sizeof a) != 0) {
        a.sin_port = 0;
        bind(f.s, (sockaddr *)&a, sizeof a);
    }
    WSAEventSelect(f.s, g_sock_event, FD_READ);
    f.guest_port = guest_port;
    f.dns = dns;
    sockaddr_in local = {};
    int ll = sizeof local;
    getsockname(f.s, (sockaddr *)&local, &ll);
    logf("[net] UDP %s port %u -> host port %u", dns ? "DNS relay for Xbox" : "Xbox", guest_port, ntohs(local.sin_port));
    // Xbox Live's port (peers and the security gateway): the home router asked to let peers elsewhere in (net/upnp.cpp)
    if (!dns && guest_port == 3074) upnp_forward(3074, g_pc_ip, ntohs(local.sin_port));
    return &(table[guest_port] = f);
}

void dns_names(const uint8_t *d, size_t len, std::string &out) // the first question's name (logged: no payload data)
{
    if (len < 12) return;
    size_t i = 12;
    while (i < len && d[i] && d[i] < 64) {
        if (!out.empty()) out += '.';
        out.append((const char *)d + i + 1, std::min<size_t>(d[i], len - i - 1));
        i += 1 + d[i];
    }
}

void udp(uint32_t src, uint32_t dst, const uint8_t *u, size_t len)
{
    if (len < 8) return;
    uint16_t sport = rd16(u), dport = rd16(u + 2), ulen = rd16(u + 4);
    if (ulen < 8 || ulen > len) return;
    const uint8_t *data = u + 8;
    size_t n = ulen - 8;
    if (dport == 67) {
        dhcp(data, n);
        return;
    }
    // broadcast / multicast: system link only. The two networks' own broadcast addresses, not every address ending in .255:
    // on the internet that is a peer's like any other
    if (dst == 0xFFFFFFFF || dst == (g_lan | ~g_lan_mask) || dst == (NET | 0xFF) || (dst >> 28) == 0xE) return;
    // DNS: every query goes to online_dns (Insignia's), whatever server the console's settings name; with
    // online_dns_mode = console it goes where they send it (manual DNS, e.g. the PC running InsigniaDNS) and only the
    // DHCP-given 10.0.2.3 is relayed
    bool dns = dport == 53 && (dst == DNS_IP || !g_cfg.online_dns_console);
    // Each destination a guest port first sends to, logged once (addresses only): a peer the game tries to reach shows
    // here, also on a port already open (3074 carries Xbox Live and the peers)
    static std::set<uint64_t> seen;
    const bool first_to = !dns && seen.size() < kPeersLogged && seen.insert((uint64_t)sport << 48 | (uint64_t)dport << 32 | dst).second;
    if ((dst & 0xFFFFFF00) == NET && !dns) {
        if (first_to) logf("[net] UDP Xbox:%u -> %s:%u dropped: an address inside the virtual network", sport, ip_str(dst).c_str(), dport);
        return;
    }
    Flow *f = flow_for(sport, dns);
    if (!f) return;
    std::string name;
    if (dns) dns_names(data, n, name);
    uint32_t server;
    if (dns) {
        f->dns_server = dst;
        f->dns_servers = dns_order(name, dst);
        f->dns_try = 0;
        f->dns_query.assign(data, data + n);
        server = f->dns_servers.front();
    } else {
        server = dst;
    }
    if (dns && !f->asked) f->asked = kclock_ms();
    sockaddr_in to = {};
    to.sin_family = AF_INET;
    to.sin_addr.s_addr = htonl(server);
    to.sin_port = htons(dport);
    if (dns) {
        logf("[net] DNS query %s to %s", name.c_str(), ip_str(server).c_str());
    } else if (first_to) {
        logf("[net] UDP Xbox:%u -> %s:%u (%s, %zu bytes)", sport, ip_str(dst).c_str(), dport, f->sent ? "new destination" : "first datagram", n);
    }
    sendto(f->s, (const char *)data, (int)n, 0, (sockaddr *)&to, sizeof to);
    f->sent++;
    f->last_use = kclock_ms();
}

void dns_answer_log(const uint8_t *d, size_t len)
{
    if (len < 12) return;
    std::string name;
    dns_names(d, len, name);
    int answers = rd16(d + 6);
    size_t i = 12;
    while (i < len && d[i]) i += (d[i] >= 0xC0) ? 2 : 1 + d[i];
    i += 5; // root label, type, class
    std::string ips;
    for (int k = 0; k < answers && i + 12 <= len; k++) {
        if (d[i] >= 0xC0) i += 2;
        else {
            while (i < len && d[i]) i += 1 + d[i];
            i++;
        }
        if (i + 10 > len) break;
        uint16_t type = rd16(d + i), rdlen = rd16(d + i + 8);
        if (type == 1 && rdlen == 4 && i + 14 <= len) {
            ips += (ips.empty() ? "" : ", ") + ip_str(rd32(d + i + 10));
            if ((rd32(d + i + 10) & 0xFFFE0000) == 0xC6120000) // 198.18.0.0/15: a proxy's fake-ip answer, not Insignia's
                tell(TELL_FAKE_DNS, player_text(L"联网：DNS 被代理的 TUN 截走（198.18.x.x）：改用本地 InsigniaDNS.exe 或关掉 TUN",
                                                L"Online: a proxy's TUN answers the DNS (198.18.x.x): use InsigniaDNS.exe or turn the TUN off"));
        }
        i += 10 + rdlen;
    }
    logf("[net] DNS answer %s -> %s (rcode %u)", name.c_str(), ips.empty() ? "(no address)" : ips.c_str(), d[3] & 15);
}

void drain(std::map<uint16_t, Flow> &table)
{
    static std::vector<char> buf(65536);
    for (auto &kv : table) {
        Flow &f = kv.second;
        for (;;) {
            sockaddr_in from = {};
            int fl = sizeof from;
            int n = recvfrom(f.s, buf.data(), (int)buf.size(), 0, (sockaddr *)&from, &fl);
            if (n < 0) break;
            uint32_t ip = ntohl(from.sin_addr.s_addr);
            uint16_t port = ntohs(from.sin_port);
            if (f.dns) {
                f.asked = 0;
                dns_answer_log((const uint8_t *)buf.data(), n);
                send_udp(f.dns_server, 53, g_guest_ip, f.guest_port, (const uint8_t *)buf.data(), n);
            } else {
                static std::set<uint64_t> heard; // each source a guest port first hears from, once (a peer answering)
                if (heard.size() < kPeersLogged && heard.insert((uint64_t)f.guest_port << 48 | (uint64_t)port << 32 | ip).second)
                    logf("[net] UDP %s:%u -> Xbox:%u (%s, %d bytes)", ip_str(ip).c_str(), port, f.guest_port,
                         f.received ? "new source" : "first reply", n);
                if (port == 88) krb_error_log((const uint8_t *)buf.data(), n); // why Insignia refused a sign-in
                if (port == 3074) tell(TELL_CONNECTED, player_text(L"联网：已连接 Insignia", L"Online: connected to Insignia")); // the security gateway answered
                send_udp(ip, port, g_guest_ip, f.guest_port, (const uint8_t *)buf.data(), n);
            }
            f.received++;
            f.last_use = kclock_ms();
        }
    }
}

void expire()
{
    uint64_t now = kclock_ms();
    for (auto &kv : g_dns_flows) {
        Flow &f = kv.second;
        if (!f.asked || now - f.asked <= 4000) continue; // the Xbox gives up on a server after a few seconds
        if (f.dns_try + 1 < f.dns_servers.size() && !f.dns_query.empty()) {
            uint32_t old = f.dns_servers[f.dns_try++];
            uint32_t next = f.dns_servers[f.dns_try];
            logf("[net] DNS: no answer from %s in 4 s; trying %s", ip_str(old).c_str(), ip_str(next).c_str());
            sockaddr_in to = {};
            to.sin_family = AF_INET;
            to.sin_addr.s_addr = htonl(next);
            to.sin_port = htons(53);
            sendto(f.s, (const char *)f.dns_query.data(), (int)f.dns_query.size(), 0, (sockaddr *)&to, sizeof to);
            f.asked = now;
            f.last_use = now;
            continue;
        }
        uint32_t server = f.dns_servers.empty() ? g_dns_server : f.dns_servers[f.dns_try];
        logf("[net] DNS: no answer from %s in 4 s", ip_str(server).c_str());
        if (server != g_dns_server) QueueUserWorkItem(refresh_after_silence, nullptr, WT_EXECUTEDEFAULT);
        const std::wstring at = widen(ip_str(server));
        std::wstring text;
        if ((g_cfg.online_dns_console && server != g_dns_server) || g_dns_pc)
            text = player_text(L"联网：DNS ", L"Online: the DNS ") + at +
                   player_text(L" 没有回应（那台电脑上 InsigniaDNS.exe 开着吗？）", L" does not answer (is InsigniaDNS.exe running on that PC?)");
        else if (server == g_dns_server)
            text = player_text(L"联网：Insignia 公网 DNS 没有回应，请检查网络", L"Online: Insignia's DNS does not answer; check the network");
        else
            text = player_text(L"联网：本机 DNS ", L"Online: this PC's DNS ") + at +
                   player_text(L" 没有回应，请检查网络", L" does not answer; check the network");
        tell(TELL_DNS_SILENT, text.c_str());
        f.asked = 0;
    }
    for (auto *table : {&g_flows, &g_dns_flows})
        for (auto it = table->begin(); it != table->end();) {
            if (now - it->second.last_use > (it->second.dns ? 30000u : 600000u)) {
                closesocket(it->second.s);
                it = table->erase(it);
            } else {
                ++it;
            }
        }
    for (auto it = g_frags.begin(); it != g_frags.end();)
        it = now - it->second.started > 30000 ? g_frags.erase(it) : std::next(it);
}

// --- TCP NAT ---
// The Xbox's TCP connections (Ninja Gaiden 2004's content downloader fetches its downloads and notices over TCP from
// Insignia's content server, r756) end here: this side plays the server to the Xbox (handshake, sequence numbers,
// acknowledgements, its window) and a host socket carries the bytes to the real server. The link to the Xbox is in
// process, so a lost segment is rare (its receive ring full): data not acknowledged within 0.7 s is sent again.

constexpr uint8_t TCP_FIN = 1, TCP_SYN = 2, TCP_RST = 4, TCP_PSH = 8, TCP_ACK = 16;

struct Tcp {
    SOCKET s = INVALID_SOCKET;
    uint32_t dst = 0;
    uint16_t dport = 0, gport = 0;
    uint32_t rcv_nxt = 0;              // the next sequence number expected from the Xbox
    uint32_t iss = 0, snd_una = 0, snd_nxt = 0;
    uint32_t guest_wnd = 0, mss = 1460;
    bool connected = false, syn_acked = false, guest_fin = false, host_eof = false, fin_sent = false, fin_acked = false,
         host_shut = false;
    std::vector<uint8_t> to_host;      // the Xbox's bytes the host socket has not taken yet
    std::vector<uint8_t> unacked;      // bytes sent to the Xbox from snd_una on
    uint64_t last_use = 0, last_send = 0;
    uint64_t up = 0, down = 0;
};
std::map<uint64_t, Tcp> g_tcp; // (Xbox port, server address, server port) -> connection

uint64_t tcp_key(uint16_t gport, uint32_t dst, uint16_t dport) { return (uint64_t)gport << 48 | (uint64_t)dst << 16 | dport; }

void send_tcp(uint32_t src, uint16_t sport, uint16_t dport, uint32_t seq, uint32_t ack, uint8_t flags, const uint8_t *data,
              size_t len, bool mss_option = false)
{
    size_t hl = mss_option ? 24 : 20;
    std::vector<uint8_t> t(hl + len);
    wr16(&t[0], sport);
    wr16(&t[2], dport);
    wr32(&t[4], seq);
    wr32(&t[8], ack);
    t[12] = (uint8_t)((hl / 4) << 4);
    t[13] = flags;
    wr16(&t[14], 65535); // this side's window: the host socket takes what comes
    if (mss_option) {
        t[20] = 2, t[21] = 4;
        wr16(&t[22], 1460);
    }
    if (len) memcpy(&t[hl], data, len);
    uint8_t pseudo[12];
    wr32(pseudo, src);
    wr32(pseudo + 4, g_guest_ip);
    pseudo[8] = 0;
    pseudo[9] = 6;
    wr16(pseudo + 10, (uint16_t)t.size());
    wr16(&t[16], csum_fold(csum_add(csum_add(0, pseudo, 12), t.data(), t.size())));
    send_ip(src, g_guest_ip, 6, t.data(), t.size());
}

void tcp_to_guest(Tcp &c, uint32_t seq, uint8_t flags, const uint8_t *data, size_t len, bool mss_option = false)
{
    send_tcp(c.dst, c.dport, c.gport, seq, c.rcv_nxt, flags, data, len, mss_option);
    c.last_send = kclock_ms();
}

void tcp_close(std::map<uint64_t, Tcp>::iterator it, const char *why)
{
    Tcp &c = it->second;
    logf("[net] TCP Xbox:%u -> %s:%u closed (%s; %llu bytes up, %llu down)", c.gport, ip_str(c.dst).c_str(), c.dport, why,
         (unsigned long long)c.up, (unsigned long long)c.down);
    if (c.s != INVALID_SOCKET) closesocket(c.s);
    g_tcp.erase(it);
}

// A segment from the Xbox
void tcp(uint32_t src, uint32_t dst, const uint8_t *t, size_t len)
{
    if (len < 20) return;
    uint16_t sport = rd16(t), dport = rd16(t + 2);
    uint32_t seq = rd32(t + 4), ack = rd32(t + 8);
    size_t off = (t[12] >> 4) * 4u;
    uint8_t flags = t[13];
    uint16_t wnd = rd16(t + 14);
    if (off < 20 || off > len) return;
    const uint8_t *data = t + off;
    size_t n = len - off;
    if ((dst & 0xFFFFFF00) == NET) { // nothing listens on the virtual network itself
        if (!(flags & TCP_RST)) send_tcp(dst, dport, sport, (flags & TCP_ACK) ? ack : 0, seq + (uint32_t)n + ((flags & TCP_SYN) ? 1 : 0),
                                         TCP_RST | TCP_ACK, nullptr, 0);
        return;
    }
    auto it = g_tcp.find(tcp_key(sport, dst, dport));
    if (flags & TCP_RST) {
        if (it != g_tcp.end()) tcp_close(it, "reset by the Xbox");
        return;
    }
    if ((flags & TCP_SYN) && !(flags & TCP_ACK)) {
        if (it != g_tcp.end()) {
            if (it->second.connected) tcp_to_guest(it->second, it->second.iss, TCP_SYN | TCP_ACK, nullptr, 0, true);
            return; // still connecting: the answer goes when the host's connect completes
        }
        Tcp c;
        c.dst = dst, c.dport = dport, c.gport = sport;
        c.rcv_nxt = seq + 1;
        c.iss = (uint32_t)(kclock_ms() * 2654435761u) ^ ((uint32_t)sport << 16 | dport);
        c.snd_una = c.snd_nxt = c.iss;
        c.guest_wnd = wnd;
        for (size_t i = 20; i + 1 < off;) { // options: the Xbox's MSS
            uint8_t kind = t[i];
            if (kind == 0) break;
            if (kind == 1) { i++; continue; }
            uint8_t ol = t[i + 1];
            if (ol < 2 || i + ol > off) break;
            if (kind == 2 && ol == 4) c.mss = std::max<uint32_t>(536, std::min<uint32_t>(1460, rd16(t + i + 2)));
            i += ol;
        }
        c.s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (c.s == INVALID_SOCKET) {
            send_tcp(dst, dport, sport, 0, seq + 1, TCP_RST | TCP_ACK, nullptr, 0);
            return;
        }
        BOOL one = TRUE;
        setsockopt(c.s, IPPROTO_TCP, TCP_NODELAY, (const char *)&one, sizeof one);
        WSAEventSelect(c.s, g_sock_event, FD_CONNECT | FD_READ | FD_WRITE | FD_CLOSE); // also makes it non-blocking
        sockaddr_in to = {};
        to.sin_family = AF_INET;
        to.sin_addr.s_addr = htonl(dst);
        to.sin_port = htons(dport);
        if (connect(c.s, (sockaddr *)&to, sizeof to) != 0 && WSAGetLastError() != WSAEWOULDBLOCK) {
            logf("[net] TCP Xbox:%u -> %s:%u: connect failed (%d)", sport, ip_str(dst).c_str(), dport, WSAGetLastError());
            closesocket(c.s);
            send_tcp(dst, dport, sport, 0, seq + 1, TCP_RST | TCP_ACK, nullptr, 0);
            return;
        }
        c.last_use = kclock_ms();
        logf("[net] TCP Xbox:%u -> %s:%u connecting", sport, ip_str(dst).c_str(), dport);
        g_tcp[tcp_key(sport, dst, dport)] = std::move(c);
        return;
    }
    if (it == g_tcp.end()) { // not a connection this side knows: reset it
        send_tcp(dst, dport, sport, (flags & TCP_ACK) ? ack : 0, seq + (uint32_t)n, TCP_RST | ((flags & TCP_ACK) ? 0 : TCP_ACK),
                 nullptr, 0);
        return;
    }
    Tcp &c = it->second;
    c.last_use = kclock_ms();
    c.guest_wnd = wnd;
    if (flags & TCP_ACK) {
        uint32_t acked = ack - c.snd_una;
        if (acked && acked <= c.snd_nxt - c.snd_una) {
            if (!c.syn_acked) c.syn_acked = true, c.snd_una++, acked--;
            uint32_t bytes = std::min<uint32_t>(acked, (uint32_t)c.unacked.size());
            c.unacked.erase(c.unacked.begin(), c.unacked.begin() + bytes);
            c.snd_una += bytes;
            if (c.fin_sent && ack == c.snd_nxt) c.fin_acked = true, c.snd_una = c.snd_nxt;
        }
    }
    if (!c.syn_acked) return;
    bool answer = false;
    if (n) {
        if (seq == c.rcv_nxt && c.to_host.size() + n <= (1u << 20)) {
            c.to_host.insert(c.to_host.end(), data, data + n);
            c.rcv_nxt += (uint32_t)n;
            c.up += n;
        }
        answer = true; // in order: taken; out of order or a repeat: say again what is expected
    }
    if ((flags & TCP_FIN) && !c.guest_fin && seq + (uint32_t)n == c.rcv_nxt) {
        c.guest_fin = true;
        c.rcv_nxt++;
        answer = true;
    }
    if (answer) tcp_to_guest(c, c.snd_nxt, TCP_ACK, nullptr, 0);
}

// The host side of every connection: connects completed, bytes each way, closes, sending again what was not acknowledged
void tcp_pump()
{
    static std::vector<uint8_t> buf(65536);
    uint64_t now = kclock_ms();
    for (auto it = g_tcp.begin(); it != g_tcp.end();) {
        Tcp &c = it->second;
        WSANETWORKEVENTS ne = {};
        WSAEnumNetworkEvents(c.s, nullptr, &ne);
        if (!c.connected) {
            if (ne.lNetworkEvents & FD_CONNECT) {
                if (ne.iErrorCode[FD_CONNECT_BIT]) {
                    logf("[net] TCP Xbox:%u -> %s:%u: the server did not take the connection (%d)", c.gport, ip_str(c.dst).c_str(),
                         c.dport, ne.iErrorCode[FD_CONNECT_BIT]);
                    send_tcp(c.dst, c.dport, c.gport, 0, c.rcv_nxt, TCP_RST | TCP_ACK, nullptr, 0);
                    tcp_close(it++, "connect failed");
                    continue;
                }
                c.connected = true;
                c.snd_nxt = c.iss + 1;
                tcp_to_guest(c, c.iss, TCP_SYN | TCP_ACK, nullptr, 0, true);
                logf("[net] TCP Xbox:%u -> %s:%u connected", c.gport, ip_str(c.dst).c_str(), c.dport);
            } else if (now - c.last_use > 20000) {
                send_tcp(c.dst, c.dport, c.gport, 0, c.rcv_nxt, TCP_RST | TCP_ACK, nullptr, 0);
                tcp_close(it++, "connect timed out");
                continue;
            }
            ++it;
            continue;
        }
        // the Xbox's bytes to the server
        while (!c.to_host.empty()) {
            int sent = send(c.s, (const char *)c.to_host.data(), (int)std::min<size_t>(c.to_host.size(), 65536), 0);
            if (sent <= 0) break;
            c.to_host.erase(c.to_host.begin(), c.to_host.begin() + sent);
        }
        if (c.guest_fin && c.to_host.empty() && !c.host_shut) shutdown(c.s, SD_SEND), c.host_shut = true;
        // the server's bytes to the Xbox, as far as its window allows
        bool failed = false;
        while (c.syn_acked && !c.host_eof) {
            uint32_t inflight = (uint32_t)c.unacked.size(), room = c.guest_wnd > inflight ? c.guest_wnd - inflight : 0;
            if (!room) break;
            int got = recv(c.s, (char *)buf.data(), (int)std::min<uint32_t>(room, (uint32_t)buf.size()), 0);
            if (got == 0) { c.host_eof = true; break; }
            if (got < 0) {
                failed = WSAGetLastError() != WSAEWOULDBLOCK;
                break;
            }
            c.unacked.insert(c.unacked.end(), buf.begin(), buf.begin() + got);
            for (int o = 0; o < got; o += (int)c.mss) {
                int part = std::min<int>((int)c.mss, got - o);
                tcp_to_guest(c, c.snd_nxt, TCP_ACK | (o + part == got ? TCP_PSH : 0), buf.data() + o, part);
                c.snd_nxt += (uint32_t)part;
            }
            c.down += got;
            c.last_use = now;
        }
        if (failed) {
            send_tcp(c.dst, c.dport, c.gport, c.snd_nxt, c.rcv_nxt, TCP_RST | TCP_ACK, nullptr, 0);
            tcp_close(it++, "the server's side failed");
            continue;
        }
        if (c.host_eof && c.unacked.empty() && !c.fin_sent && c.syn_acked) {
            tcp_to_guest(c, c.snd_nxt, TCP_FIN | TCP_ACK, nullptr, 0);
            c.snd_nxt++;
            c.fin_sent = true;
        }
        // not acknowledged within 0.7 s: again, from the first unacknowledged byte
        if (kclock_ms() - c.last_send > 700) { // (not now: last_send may be later than it, sent in this pass)
            if (!c.syn_acked) {
                tcp_to_guest(c, c.iss, TCP_SYN | TCP_ACK, nullptr, 0, true);
            } else if (!c.unacked.empty()) {
                uint32_t limit = std::min<uint32_t>((uint32_t)c.unacked.size(), std::max<uint32_t>(c.guest_wnd, c.mss));
                for (uint32_t o = 0; o < limit; o += c.mss)
                    tcp_to_guest(c, c.snd_una + o, TCP_ACK, c.unacked.data() + o, std::min<uint32_t>(c.mss, limit - o));
            } else if (c.fin_sent && !c.fin_acked) {
                tcp_to_guest(c, c.snd_nxt - 1, TCP_FIN | TCP_ACK, nullptr, 0);
            }
        }
        if ((c.fin_acked && c.guest_fin) || now - c.last_use > 300000) {
            tcp_close(it++, c.fin_acked && c.guest_fin ? "both sides done" : "idle");
            continue;
        }
        ++it;
    }
}

// IPv4 from the Xbox, reassembled if fragmented
void ip(const uint8_t *p, size_t len)
{
    if (len < 20 || (p[0] >> 4) != 4) return;
    size_t ihl = (p[0] & 15) * 4u, total = rd16(p + 2);
    if (ihl < 20 || total < ihl || total > len) return;
    uint32_t src = rd32(p + 12), dst = rd32(p + 16);
    uint8_t proto = p[9];
    uint16_t frag = rd16(p + 6);
    const uint8_t *data = p + ihl;
    size_t n = total - ihl;
    std::vector<uint8_t> whole;
    if (frag & 0x3FFF) { // MF set or an offset: collect
        uint64_t key = (uint64_t)src << 32 | (uint64_t)rd16(p + 4) << 8 | proto;
        Frag &fr = g_frags[key];
        if (!fr.started) fr.started = kclock_ms();
        size_t off = (frag & 0x1FFF) * 8u;
        if (off + n > 65535) return;
        if (fr.data.size() < off + n) fr.data.resize(off + n), fr.have.resize(off + n);
        memcpy(&fr.data[off], data, n);
        for (size_t i = off; i < off + n; i++) fr.have[i] = true;
        if (!(frag & 0x2000)) fr.total = off + n;
        if (!fr.total || fr.data.size() < fr.total) return;
        for (size_t i = 0; i < fr.total; i++)
            if (!fr.have[i]) return;
        whole.assign(fr.data.begin(), fr.data.begin() + fr.total);
        g_frags.erase(key);
        data = whole.data();
        n = whole.size();
    }
    if (proto == 17) {
        udp(src, dst, data, n);
    } else if (proto == 6) {
        tcp(src, dst, data, n);
    } else if (proto == 1 && n >= 8 && data[0] == 8 && (dst & 0xFFFFFF00) == NET) { // ping the gateway / DNS: echo reply
        std::vector<uint8_t> r(data, data + n);
        r[0] = 0;
        r[2] = r[3] = 0;
        wr16(&r[2], csum_fold(csum_add(0, r.data(), r.size())));
        send_ip(dst, src, 1, r.data(), r.size());
    } else {
        static int noted;
        if (noted++ < 8)
            logf("[net] IP protocol %u from the Xbox to %s not relayed (%zu bytes)%s", proto, ip_str(dst).c_str(), n,
                 proto == 6 && n >= 4 ? (" port " + std::to_string(rd16(data + 2))).c_str() : "");
    }
}

// The host's own DNS servers, in adapter order: used for names Insignia's DNS does not serve (the Setup Assistant's
// insignia.live). 8.8.8.8 is only a last resort. GetAdaptersAddresses took 11 ms on average (16 ms max, 19 ms the
// first time) on the development PC, so it is never called on the network thread: that thread is pinned to the game's
// core (xthread), where every call would cost the game about a frame.
std::vector<uint32_t> query_system_dns()
{
    std::vector<uint32_t> out;
    ULONG size = 0;
    DWORD rc = GetAdaptersAddresses(AF_INET, GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST, nullptr, nullptr, &size);
    if (rc == ERROR_BUFFER_OVERFLOW && size) {
        std::vector<uint8_t> buf(size);
        IP_ADAPTER_ADDRESSES *aa = (IP_ADAPTER_ADDRESSES *)buf.data();
        if (GetAdaptersAddresses(AF_INET, GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST, nullptr, aa, &size) == NO_ERROR) {
            for (IP_ADAPTER_ADDRESSES *a = aa; a; a = a->Next) {
                if (a->OperStatus != IfOperStatusUp || a->IfType == IF_TYPE_SOFTWARE_LOOPBACK) continue;
                for (IP_ADAPTER_DNS_SERVER_ADDRESS *d = a->FirstDnsServerAddress; d; d = d->Next) {
                    if (!d->Address.lpSockaddr || d->Address.lpSockaddr->sa_family != AF_INET) continue;
                    uint32_t ip = ntohl(((sockaddr_in *)d->Address.lpSockaddr)->sin_addr.s_addr);
                    if (!ip || (ip >> 24) == 127) continue;
                    if (std::find(out.begin(), out.end(), ip) == out.end()) out.push_back(ip);
                }
            }
        }
    }
    if (out.empty()) out.push_back(0x08080808);
    return out;
}

// The list, read once at start and again when Windows reports an interface change (a VPN/TUN up or down, another
// network) or when every server of it went silent; Windows' own threads do the reading. A query takes the copy.
std::mutex g_sys_dns_lock;
std::vector<uint32_t> g_sys_dns;
HANDLE g_ifc_notify;

void refresh_system_dns(const char *why)
{
    std::vector<uint32_t> list = query_system_dns();
    std::lock_guard<std::mutex> g(g_sys_dns_lock);
    if (list == g_sys_dns) return;
    std::string s;
    for (uint32_t ip : list) s += (s.empty() ? "" : ", ") + ip_str(ip);
    logf("[net] system DNS (%s): %s", why, s.c_str());
    g_sys_dns.swap(list);
}

void CALLBACK interface_changed(void *, MIB_IPINTERFACE_ROW *, MIB_NOTIFICATION_TYPE)
{
    refresh_system_dns("the network changed");
}

DWORD WINAPI refresh_at_start(void *)
{
    refresh_system_dns("at start");
    return 0;
}

DWORD WINAPI refresh_after_silence(void *)
{
    refresh_system_dns("its servers went silent");
    return 0;
}

std::vector<uint32_t> system_dns_servers()
{
    std::lock_guard<std::mutex> g(g_sys_dns_lock);
    if (!g_sys_dns.empty()) return g_sys_dns;
    return {0x08080808}; // not read yet (the first notification is a few ms after start)
}

// This PC's LAN address (g_pc_ip), its network and router: online_lan_ip when given, else the IPv4 address of the
// adapter with a default gateway (Ethernet or Wi-Fi, up: not a proxy's TUN or a VPN). The Xbox takes it (g_guest_ip) so
// consoles behind one router reach each other; else 10.0.2.15 behind the virtual gateway as before. UPnP forwards the
// router's port to g_pc_ip whichever the Xbox has. Read once at start (GetAdaptersAddresses, about 11 ms). Each is a
// setting (online_lan, online_upnp), off for Ninja Gaiden, whose online play is scores and downloads, no console to
// console (docs/35 §7b): with both off nothing is looked up and the Xbox is 10.0.2.15 as before.
void choose_guest_address()
{
    if (!g_cfg.online_lan && !g_cfg.online_upnp) return;
    const std::string wanted = narrow(g_cfg.online_lan_ip);
    in_addr w = {};
    const bool named = !wanted.empty() && inet_pton(AF_INET, wanted.c_str(), &w) == 1;
    uint32_t mask = 0, gw_ip = 0;
    int bits = 0;
    const ULONG flags = GAA_FLAG_INCLUDE_GATEWAYS | GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER;
    ULONG size = 0;
    GetAdaptersAddresses(AF_INET, flags, nullptr, nullptr, &size);
    std::vector<uint64_t> buf(size / 8 + 1);
    size = (ULONG)(buf.size() * 8);
    auto *aa = (IP_ADAPTER_ADDRESSES *)buf.data();
    if (size && GetAdaptersAddresses(AF_INET, flags, nullptr, aa, &size) == NO_ERROR)
        for (IP_ADAPTER_ADDRESSES *a = aa; a && !g_pc_ip; a = a->Next) {
            if (a->OperStatus != IfOperStatusUp || !a->FirstGatewayAddress) continue;
            if (!named && a->IfType != IF_TYPE_ETHERNET_CSMACD && a->IfType != IF_TYPE_IEEE80211) continue;
            const auto *gw = (const sockaddr_in *)a->FirstGatewayAddress->Address.lpSockaddr;
            if (gw->sin_family != AF_INET) continue;
            for (IP_ADAPTER_UNICAST_ADDRESS *u = a->FirstUnicastAddress; u && !g_pc_ip; u = u->Next) {
                const auto *sin = (const sockaddr_in *)u->Address.lpSockaddr;
                const uint32_t ip = ntohl(sin->sin_addr.s_addr);
                if (sin->sin_family != AF_INET || (ip >> 16) == 0xA9FE || (named && ip != ntohl(w.s_addr))) continue;
                // a PC inside 10.0.2.0/24 itself (a VirtualBox / QEMU guest): its address could be the virtual gateway or
                // DNS, and udp() drops that network as the virtual one; the Xbox stays at 10.0.2.15 (Ninja Gaiden's review)
                if ((ip & 0xFFFFFF00) == NET) continue;
                bits = std::min<int>(std::max<int>(u->OnLinkPrefixLength, 8), 30);
                mask = 0xFFFFFFFFu << (32 - bits);
                gw_ip = ntohl(gw->sin_addr.s_addr);
                g_pc_ip = ip;
            }
        }
    if (!g_pc_ip) {
        logf("[net] %s: the Xbox is 10.0.2.15 behind the virtual gateway (peers behind this PC's router cannot reach it)",
             named ? "online_lan_ip names no address of this PC's adapters with a gateway" : "no LAN adapter with a gateway");
        return;
    }
    if (!g_cfg.online_lan) {
        logf("[net] online_lan = 0: the Xbox is 10.0.2.15 behind the virtual gateway (this PC %s for UPnP)", ip_str(g_pc_ip).c_str());
        return;
    }
    // online_dns_mode = console: the console's own DNS setting is often this PC's InsigniaDNS, at this PC's address;
    // an Xbox at that address would take its DNS server for itself and never send a query (the Ninja Gaiden port's
    // review, 2026-12-07). Kept at 10.0.2.15 then, unless online_lan_ip names an address.
    if (g_cfg.online_dns_console && !named) {
        logf("[net] online_dns_mode = console: the Xbox stays at 10.0.2.15 (its DNS may be this PC's own address %s)",
             ip_str(g_pc_ip).c_str());
        return;
    }
    g_guest_ip = g_pc_ip;
    g_lan_mask = mask;
    g_lan = g_pc_ip & mask;
    g_lan_gw = gw_ip;
    logf("[net] the Xbox takes this PC's LAN address %s/%d (router %s%s): consoles behind one router reach each other",
         ip_str(g_guest_ip).c_str(), bits, ip_str(g_lan_gw).c_str(), named ? ", online_lan_ip" : "");
}

// Xbox Live names Insignia's public DNS is for. insignia.live (registration) is deliberately not one of them.
bool xbox_dns_name(const std::string &name)
{
    std::string n;
    n.reserve(name.size());
    for (char c : name) n += (char)tolower((unsigned char)c);
    if (!n.empty() && n.back() == '.') n.pop_back();
    auto ends = [&](const char *s) {
        size_t k = strlen(s);
        return n.size() >= k && n.compare(n.size() - k, k, s) == 0;
    };
    return n == "xboxlive.com" || ends(".xboxlive.com") || n == "xbox.com" || ends(".xbox.com");
}

std::vector<uint32_t> dns_order(const std::string &name, uint32_t asked)
{
    std::vector<uint32_t> out;
    auto add = [&](uint32_t ip) {
        if (ip && std::find(out.begin(), out.end(), ip) == out.end()) out.push_back(ip);
    };
    if (g_cfg.online_dns_console) {
        add(asked == DNS_IP ? g_dns_server : asked); // 10.0.2.3: the relay's server; another: the one the console names
    } else if (g_dns_pc) {
        add(g_dns_server);
    } else if (xbox_dns_name(name)) {
        add(g_dns_server); // Insignia's public DNS; do not send Xbox Live names to the host's DNS
    } else {
        for (uint32_t ip : system_dns_servers()) add(ip); // registration API and other non-Live names
    }
    if (out.empty()) add(asked ? asked : 0x08080808);
    return out;
}

} // namespace

void vnet_start()
{
    WSADATA wd;
    WSAStartup(MAKEWORD(2, 2), &wd);
    g_sock_event = WSACreateEvent();
    choose_guest_address();
    std::string dns = g_cfg.online_dns_pc ? narrow(g_cfg.online_insigniadns)
                    : g_cfg.online_dns.empty() ? "46.101.64.175" : narrow(g_cfg.online_dns);
    in_addr a;
    g_dns_server = inet_pton(AF_INET, dns.c_str(), &a) == 1 ? ntohl(a.s_addr) : 0x2E6540AF;
    g_dns_pc = g_cfg.online_dns_pc && ip_str(g_dns_server) == dns;
    if (g_cfg.online_dns_pc && !g_dns_pc) { // no address (or not an IPv4 one): Insignia's instead
        g_dns_server = 0x2E6540AF;
        logf("[net] online_insigniadns \"%s\" is not an IPv4 address: DNS goes to Insignia's", dns.c_str());
        tell(TELL_DNS_SILENT, player_text(L"联网：InsigniaDNS.exe 的地址无效，改用 Insignia 公网 DNS",
                                          L"Online: the InsigniaDNS.exe address is not valid; using Insignia's DNS"));
    }
    if (!g_cfg.online_dns_console && !g_dns_pc) {
        // The system DNS list: read on a thread-pool thread now and on Windows' notification thread after each
        // change. No initial notification: Windows makes that call on this (pinned) thread before returning (26 ms).
        QueueUserWorkItem(refresh_at_start, nullptr, WT_EXECUTEDEFAULT);
        DWORD rc = NotifyIpInterfaceChange(AF_INET, interface_changed, nullptr, FALSE, &g_ifc_notify);
        if (rc != NO_ERROR) logf("[net] NotifyIpInterfaceChange failed (%lu): the system DNS list is read at start only", rc);
    }
    logf("[net] virtual network up: Xbox %s, gateway %s, DNS relay to %s (%s)", ip_str(g_guest_ip).c_str(), ip_str(g_lan_gw).c_str(), ip_str(g_dns_server).c_str(),
         g_cfg.online_dns_console ? "10.0.2.3 only; other servers as the console's settings name them"
         : g_dns_pc              ? "every DNS query, to InsigniaDNS"
                                 : "Xbox Live names to Insignia, others to the system DNS");
}

// The first frames each way, by header only (evidence of the exchange; no payload bytes)
void note_frame(const char *dir, const uint8_t *f, size_t len)
{
    static int noted;
    if (noted >= 80 || len < 14) return;
    noted++;
    uint16_t type = rd16(f + 12);
    const uint8_t *p = f + 14;
    if (type == 0x0800 && len >= 34) {
        uint8_t proto = p[9];
        size_t ihl = (p[0] & 15) * 4u;
        bool ports = (proto == 17 || proto == 6) && len >= 14 + ihl + 4 && !(rd16(p + 6) & 0x1FFF);
        logf("[net] frame %s: IP %u %s:%u -> %s:%u, %zu bytes%s", dir, proto, ip_str(rd32(p + 12)).c_str(), ports ? rd16(p + ihl) : 0,
             ip_str(rd32(p + 16)).c_str(), ports ? rd16(p + ihl + 2) : 0, len, (rd16(p + 6) & 0x3FFF) ? " (fragment)" : "");
    } else if (type == 0x0806 && len >= 42) {
        logf("[net] frame %s: ARP %s %s -> %s", dir, rd16(p + 6) == 1 ? "request" : "reply", ip_str(rd32(p + 14)).c_str(),
             ip_str(rd32(p + 24)).c_str());
    } else {
        char hex[3 * 48 + 1] = {};
        for (size_t i = 0; i < 48 && i < len; i++) snprintf(hex + 3 * i, 4, "%02x ", f[i]);
        logf("[net] frame %s: type 0x%04x, %zu bytes: %s", dir, type, len, hex);
    }
}

void vnet_from_guest(const uint8_t *frame, size_t len)
{
    if (len < 14) return;
    note_frame("from Xbox", frame, len);
    uint16_t type = rd16(frame + 12);
    if (type == 0x0806) arp(frame + 14, len - 14);
    else if (type == 0x0800) {
        memcpy(g_guest_mac, frame + 6, 6);
        ip(frame + 14, len - 14);
    }
}

void vnet_wait(HANDLE wake, int timeout_ms)
{
    HANDLE h[2] = {wake, g_sock_event};
    WaitForMultipleObjects(2, h, FALSE, (DWORD)timeout_ms);
    WSAResetEvent(g_sock_event);
    drain(g_flows);
    drain(g_dns_flows);
    tcp_pump();
    static uint64_t last_expire;
    uint64_t now = kclock_ms();
    if (now - last_expire > 5000) {
        last_expire = now;
        expire();
    }
}
