#include "app.h"
#include "command_line.h"

#include <functiondiscoverykeys_devpkey.h>
#include <mmdeviceapi.h>

namespace launcher {


// --- the Online page -----------------------------------------------------------------------------------------------
// hayabusa.ini online = 1 with online_eeprom / online_hdd (the xemu files the player registered with Insignia) and
// online_dns_mode (insignia / insigniadns with online_insigniadns; the older console): the game program's
// net/online.cpp and net/vnet.cpp, project/docs/09.

std::wstring from_utf8(const std::string &s)
{
    std::wstring w(MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0), L'\0');
    if (!w.empty()) MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], (int)w.size());
    return w;
}

std::string to_utf8(const std::wstring &w)
{
    std::string s(WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr), '\0');
    if (!s.empty()) WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), &s[0], (int)s.size(), nullptr, nullptr);
    return s;
}

// What the game program finds in the chosen files (--online-check: whether the EEPROM verifies, the disk has a
// registered console and which gamertags, the console's DNS setting, whether xemu runs; nothing secret), asked again
// only when the files change. One "key = value" a line; a key may repeat (account).
// Runs the game program with the xemu files chosen here (hayabusa.ini online_eeprom / online_hdd, maybe not saved yet)
// and one of its online options writing "key = value" lines to cache\<name>; those lines, empty if it did not run
std::map<std::string, std::vector<std::string>> online_tool(const wchar_t *option, const wchar_t *name, DWORD wait_ms,
                                                            const std::wstring &hdd_dir)
{
    std::map<std::string, std::vector<std::string>> r;
    std::string ee = game_ini("online_eeprom"), hdd = game_ini("online_hdd");
    CreateDirectoryW((g.dir + L"\\cache").c_str(), nullptr);
    std::wstring out = g.dir + L"\\cache\\" + name;
    DeleteFileW(out.c_str());
    // the save folder the game will be started with (launch_game): the port's own console is there; or hdd_dir's
    const std::wstring hdd_used = hdd_dir.empty() ? ini_get(L"hdd", (g.dir + L"\\savedata").c_str()) : hdd_dir;
    std::wstring cmd = quoted(game_exe()) + L" --background --hdd " + quoted(hdd_used);
    if (!ee.empty()) cmd += L" --online-eeprom " + quoted(from_utf8(ee));
    if (!hdd.empty()) cmd += L" --online-hdd " + quoted(from_utf8(hdd));
    cmd += std::wstring(L" ") + option + L" " + quoted(out) + L" " + quoted(g.game); // option may carry an argument before out
    STARTUPINFOW si = {sizeof si};
    PROCESS_INFORMATION pi = {};
    if (!CreateProcessW(nullptr, &cmd[0], nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, g.dir.c_str(), &si, &pi)) return r;
    WaitForSingleObject(pi.hProcess, wait_ms);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    FILE *f = _wfopen(out.c_str(), L"r");
    if (!f) return r;
    char line[512];
    while (fgets(line, sizeof line, f)) {
        std::string l = line;
        size_t eq = l.find(" = ");
        if (eq == std::string::npos) continue;
        l.erase(l.find_last_not_of("\r\n") + 1);
        r[l.substr(0, eq)].push_back(l.substr(eq + 3));
    }
    fclose(f);
    return r;
}

// The port's own console in the save folder and what the chosen xemu files hold (--online-check: whether the EEPROM
// verifies, the disk has a registered console and which gamertags, which of them are not here yet, the DNS setting,
// whether xemu runs; nothing secret), asked again only when the files change or after an import
void online_check()
{
    std::string key = game_ini("online_eeprom") + "|" + game_ini("online_hdd");
    if (key == g.online_for) return;
    g.online_for = key;
    g.online = online_tool(L"--online-check", L"online_check.txt", 10000);
}

// "Import from xemu": the xemu console's accounts the save folder does not have yet (the game program's
// --online-import; the first time the console itself). The result stays on the page until the next import.
void online_import()
{
    auto r = online_tool(L"--online-import", L"online_import.txt", 60000);
    auto names = [&](const char *k) {
        std::wstring s;
        for (const std::string &n : r[k]) s += (s.empty() ? L"" : L", ") + from_utf8(n);
        return s;
    };
    g.import_bad = r.empty() || r.count("error");
    if (r.empty()) g.import_result = std::wstring(S(Str::OnlineImportFailed)) + S(Str::OnlineCheckFailed);
    else if (r.count("error")) g.import_result = S(Str::OnlineImportFailed) + names("error");
    else {
        std::wstring s;
        auto part = [&](Str label, const char *k) {
            if (!r.count(k)) return;
            s += (s.empty() ? L"" : L"\uFF1B") + std::wstring(S(label)) + names(k);
        };
        part(Str::OnlineImported, "imported");
        part(Str::OnlineExists, "exists");
        part(Str::OnlineFull, "full");
        part(Str::OnlineDamaged, "damaged");
        g.import_result = s.empty() ? S(Str::OnlineNothing) : s;
        g.import_bad = r.count("full") && !r.count("imported");
    }
    g.online_for.clear(); // look again: the accounts here changed
}

// What the console's row says in place of its state until the page is looked at again: what went wrong, or (good)
// what was done
void local_note(const std::wstring &s, bool good)
{
    g.local_result = s;
    g.local_result_good = good;
}

// "New console": a console of the port's own in the save folder (the game program's --online-new-console), not yet
// registered with Insignia; only when there is none (asked first: kAskNewConsole)
void new_console()
{
    auto r = online_tool(L"--online-new-console", L"online_new.txt", 15000);
    local_note({});
    if (!r.count("created")) local_note(std::wstring(S(Str::NewConsoleFailed)) + (r.count("error") ? from_utf8(r["error"][0]) : S(Str::OnlineCheckFailed)));
    g.online_for.clear();
}

// "Delete" on an account row (asked first: kAskDeleteAccount): that gamertag off the port's own console (the game
// program's --online-delete-account); what happened in the console's row
void delete_account()
{
    auto r = online_tool((L"--online-delete-account " + quoted(g.delete_account)).c_str(), L"online_delete.txt", 15000);
    wchar_t b[256];
    if (r.count("deleted")) swprintf(b, 256, S(Str::AccountDeleted), g.delete_account.c_str()), local_note(b, true);
    else {
        const std::string e = r.count("error") ? r["error"][0] : "";
        local_note(e == "missing" ? S(Str::AccountDeleteMissing) : e == "ambiguous" ? S(Str::AccountDeleteAmbiguous)
                       : e == "write" ? S(Str::AccountDeleteWrite) : e == "busy" ? S(Str::AccountDeleteBusy) : S(Str::AccountDeleteNoReply));
    }
    g.online_for.clear(); // look again: the accounts here changed
}

// "Rebuild": the console's files damaged or not matching (no import can mend that without xemu): they are kept as
// *.old in the save folder (*.old2 and so on beside earlier ones: a console given up twice is still there) and a new
// console is made, to be registered again
void rebuild_console()
{
    const std::wstring hdd = save_hdd(); // the game's save folder (a relative one is the launcher's, not the working folder's)
    const wchar_t *const files[] = {L"online_eeprom.bin", L"online_accounts.bin", L"online_accounts.bak", L"online_registered.txt"};
    std::wstring old = L".old"; // one ending for all four, not used by any of them yet
    auto used = [&] { return std::any_of(std::begin(files), std::end(files), [&](const wchar_t *f) { return exists(hdd + L"\\" + f + old); }); };
    for (int i = 2; used(); i++) old = L".old" + std::to_wstring(i);
    std::vector<std::wstring> moved;
    for (const wchar_t *f : files) {
        std::wstring p = hdd + L"\\" + f;
        if (!exists(p)) continue;
        if (MoveFileExW(p.c_str(), (p + old).c_str(), 0)) {
            moved.push_back(p);
            continue;
        }
        // a file in use (a game open) or not writable: the ones moved go back, the old console stays whole and no new
        // one is made over it
        for (const std::wstring &m : moved) MoveFileExW((m + old).c_str(), m.c_str(), MOVEFILE_REPLACE_EXISTING);
        wchar_t b[512];
        swprintf(b, 512, S(Str::RebuildMoveFailed), f);
        local_note(b);
        g.online_for.clear();
        return;
    }
    new_console();
}

// The Insignia Setup Assistant the player gave (cache\insignia\default.xbe, taken from Insignia-Setup.iso): its title ID
// is FFFF0002 (the certificate's, at 8)
std::wstring setup_xbe() { return g.dir + L"\\cache\\insignia\\default.xbe"; }
bool is_setup_assistant(const std::wstring &xbe)
{
    FILE *f = _wfopen(xbe.c_str(), L"rb");
    if (!f) return false;
    uint8_t h[0x1000];
    size_t n = fread(h, 1, sizeof h, f);
    fclose(f);
    if (n < 0x180 || memcmp(h, "XBEH", 4)) return false;
    uint32_t base, cert, id;
    memcpy(&base, h + 0x104, 4);
    memcpy(&cert, h + 0x118, 4);
    if (cert < base || cert - base + 12 > n) return false;
    memcpy(&id, h + cert - base + 8, 4);
    return id == 0xFFFF0002;
}

// "Register": the Insignia Setup Assistant on the port's own console, online (whatever the switch: registering needs
// the network), with the DNS chosen here; its Register Xbox writes the machine account the console needs (the game
// program keeps it in the save folder). Asked for once (the ISO or its default.xbe), kept in cache\insignia.
void register_console()
{
    if (g.setup_proc || game_running()) return;
    local_note({});
    std::wstring xbe = setup_xbe();
    if (!is_setup_assistant(xbe)) {
        COMDLG_FILTERSPEC spec = {S(Str::InsigniaFilter), L"*.iso;*.xbe"};
        std::wstring f;
        if (!pick(false, &f, &spec)) return;
        std::wstring dir = g.dir + L"\\cache\\insignia";
        CreateDirectoryW((g.dir + L"\\cache").c_str(), nullptr);
        CreateDirectoryW(dir.c_str(), nullptr);
        if (f.size() > 4 && !_wcsicmp(f.c_str() + f.size() - 4, L".xbe")) CopyFileW(f.c_str(), xbe.c_str(), FALSE);
        else {
            // Only an image as small as the Assistant's (a few MB): a game's chosen by mistake would be written out whole
            const install::ImageInfo im = install::identify_image(f);
            if (im.kind == install::ImageKind::Other && im.bytes <= (256ull << 20)) {
                install::Progress p;
                install::extract(f, dir, p); // its own files; the check for the game's that follows fails, as it should
            }
        }
        if (!is_setup_assistant(xbe)) {
            DeleteFileW(xbe.c_str());
            local_note(S(Str::NotSetupAssistant));
            return;
        }
    }
    std::wstring hdd = ini_get(L"hdd", (g.dir + L"\\savedata").c_str());
    std::wstring cmd = quoted(game_exe()) + L" --hdd " + quoted(hdd) + L" --online --force";
    std::string mode = game_ini("online_dns_mode"), addr = game_ini("online_insigniadns");
    if (!mode.empty()) cmd += L" --online-dns-mode " + quoted(from_utf8(mode));
    if (!addr.empty()) cmd += L" --online-insigniadns " + quoted(from_utf8(addr));
    CreateDirectoryW((g.dir + L"\\logs").c_str(), nullptr);
    cmd += L" --log " + quoted(g.dir + L"\\logs\\insignia-setup.log") + L" " + quoted(xbe);
    STARTUPINFOW si = {sizeof si};
    PROCESS_INFORMATION pi = {};
    if (!CreateProcessW(nullptr, &cmd[0], nullptr, nullptr, FALSE, 0, nullptr, g.dir.c_str(), &si, &pi)) return;
    CloseHandle(pi.hThread);
    g.setup_proc = pi.hProcess;
    g.setup_is_dash = false;
    SetTimer(g.hwnd, kTimerSetup, 500, nullptr);
}

void open_dashboard()
{
    if (g.setup_proc || game_running()) return;
    local_note({});
    // Its network test needs the DNS to give Insignia's servers: with a proxy's TUN on, Insignia's public DNS is
    // captured and the test makes no machine account, though registering worked (HTTPS goes through the proxy)
    {
        bool pc = false;
        std::wstring why;
        if (dns_ask(dns_server(&pc), pc, &why)) {
            local_note(std::wstring(S(Str::DashNoDns)) + why);
            return;
        }
    }
    std::wstring hdd = ini_get(L"hdd", (g.dir + L"\\savedata").c_str());
    std::wstring xbe = hdd + L"\\Partition2\\xodash\\xonlinedash.xbe";
    // its sounds are the main dashboard's C:\Audio (silent without them; 2.2.0-2.2.2 did not take them): taken with the
    // rest, or alone for a dashboard set up before. Asked for once then (an image again); not given, it runs silent.
    const bool need_files = !exists(xbe);
    const bool need_audio = !exists(hdd + L"\\Partition2\\Audio\\mainaudio\\Global A Button Select.wav") &&
                            (need_files || game_ini("online_dash_audio_asked") != "1");
    if (need_files || need_audio) {
        if (!need_files) game_ini_write("online_dash_audio_asked", "1"); // at once: not a change of the player's to save
        auto ask = [](std::wstring *image) {
            // an image, or in a copy of an Xbox's C: (FTP from a real Xbox) its xboxdash.xbe or xodash\xonlinedash.xbe:
            // the game program takes the three from that folder (net/dashfonts.cpp dash_from_folder)
            COMDLG_FILTERSPEC spec = {S(Str::DashFilter), L"*.qcow2;*.img;*.bin;*.raw;xboxdash.xbe;xonlinedash.xbe"};
            if (!pick(false, image, &spec)) return false;
            size_t slash = image->find_last_of(L"\\/");
            std::wstring name = slash == std::wstring::npos ? *image : image->substr(slash + 1);
            if (!_wcsicmp(name.c_str(), L"xboxdash.xbe")) image->resize(slash);
            else if (!_wcsicmp(name.c_str(), L"xonlinedash.xbe")) {
                image->resize(slash);                       // ...\xodash
                image->resize(image->find_last_of(L"\\/")); // ...: the copy of C:
            }
            return true;
        };
        auto take = [&xbe](const std::wstring &image) {
            auto r = online_tool((L"--online-dash-from " + quoted(image)).c_str(), L"online_dash.txt", 120000);
            return r.count("dashboard") && r["dashboard"][0] == "ok" && exists(xbe);
        };
        // The xemu image chosen for importing first, without asking; it may hold no dashboard (xemu's own empty disk):
        // then, as with none chosen, the player's
        std::wstring image = from_utf8(game_ini("online_hdd"));
        const bool chosen = !image.empty() && exists(image);
        bool got = chosen && take(image);
        if (!got && need_files && chosen) { // why another file is asked for, behind the file window
            local_note(S(Str::DashMissing));
            if (!g.hwnd) return; // --snap: nobody to ask
            InvalidateRect(g.hwnd, nullptr, FALSE);
            UpdateWindow(g.hwnd);
        }
        if (!got && (need_files || !chosen)) {
            if (ask(&image)) got = take(image);
            else if (need_files) return;
        }
        if (need_files && !got) return local_note(S(Str::DashMissing));
        local_note({}); // got, or without its sounds: open it
    }
    // the launch data of a title asking for its XBOX LIVE menu (LDT_LAUNCH_DASHBOARD 1, reason 0xC; loader kernel/k_misc.cpp
    // dashboard_open): B at that menu ends the dashboard, back here. With the main dashboard's (type 2, title FFFE0000)
    // B there did nothing: it would go back to the main dashboard, which the port does not run (a player, 2026-11-05)
    std::vector<uint8_t> page(4096, 0);
    uint32_t type = 1, title = 0x5443000D, menu = 0xC; // the title: Ninja Gaiden Black's (any but the dashboard's)
    memcpy(&page[0], &type, 4);
    memcpy(&page[4], &title, 4);
    strcpy((char *)&page[8], "\\Device\\Harddisk0\\Partition2\\XODash;xonlinedash.xbe");
    memcpy(&page[0x400], &menu, 4);
    CreateDirectoryW((g.dir + L"\\cache").c_str(), nullptr);
    std::wstring page_file = g.dir + L"\\cache\\dashboard.launchdata";
    if (FILE *f = _wfopen(page_file.c_str(), L"wb")) {
        fwrite(page.data(), 1, page.size(), f);
        fclose(f);
    } else return;
    std::wstring cmd = quoted(game_exe()) + L" --hdd " + quoted(hdd) + L" --online";
    std::string mode = game_ini("online_dns_mode"), addr = game_ini("online_insigniadns");
    if (!mode.empty()) cmd += L" --online-dns-mode " + quoted(from_utf8(mode));
    if (!addr.empty()) cmd += L" --online-insigniadns " + quoted(from_utf8(addr));
    CreateDirectoryW((g.dir + L"\\logs").c_str(), nullptr);
    cmd += L" --log " + quoted(g.dir + L"\\logs\\dashboard.log") + L" --launch-data " + quoted(page_file) + L" " + quoted(xbe);
    STARTUPINFOW si = {sizeof si};
    PROCESS_INFORMATION pi = {};
    if (!CreateProcessW(nullptr, &cmd[0], nullptr, nullptr, FALSE, 0, nullptr, g.dir.c_str(), &si, &pi)) return;
    CloseHandle(pi.hThread);
    g.setup_proc = pi.hProcess;
    g.setup_is_dash = true;
    SetTimer(g.hwnd, kTimerSetup, 500, nullptr);
}

std::string online_value(const char *key)
{
    auto it = g.online.find(key);
    return it == g.online.end() || it->second.empty() ? "" : it->second[0];
}

// The lookups go to a PC running InsigniaDNS: online_dns_mode = insigniadns, or the first launcher's console (the
// console's manual DNS, which names a PC as well)
bool dns_by_pc()
{
    std::string m = game_ini("online_dns_mode");
    return m == "insigniadns" || m == "console";
}

// A dotted IPv4 address, written as Windows writes it back (no "1.2.3", no leading zeros)
bool ipv4(const std::string &s)
{
    in_addr a;
    char b[16];
    return inet_pton(AF_INET, s.c_str(), &a) == 1 && inet_ntop(AF_INET, &a, b, sizeof b) && s == b;
}

// The DNS server the game will ask first: Insignia's (hayabusa.ini online_dns, default 46.101.64.175), with
// online_dns_mode = insigniadns online_insigniadns (the game program falls back to Insignia's when it is no address),
// with console the console's first manual server
std::string dns_server(bool *pc)
{
    std::string relay = game_ini("online_dns");
    if (relay.empty()) relay = "46.101.64.175";
    std::string mode = game_ini("online_dns_mode"), addr = game_ini("online_insigniadns");
    *pc = true;
    if (mode == "insigniadns" && ipv4(addr)) return addr;
    if (mode == "console" && online_value("dns") == "manual" && !online_value("dns1").empty()) return online_value("dns1");
    *pc = false;
    return relay;
}

// This PC's InsigniaDNS: a program on UDP port 53 at one of the PC's addresses (InsigniaDNS listens on the LAN address
// only, not on 127.0.0.1: the author's PC, 2026-10-23), else the address of the connection with a gateway (Wi-Fi or
// Ethernet; a proxy's TUN adapter is neither). Returns whether something listens on port 53.
bool find_insigniadns(std::string *addr)
{
    addr->clear();
    bool any = false; // a program on 0.0.0.0:53 (every address)
    char b[16];
    ULONG size = 0;
    GetExtendedUdpTable(nullptr, &size, FALSE, AF_INET, UDP_TABLE_OWNER_PID, 0);
    std::vector<uint8_t> buf(size + 1024);
    size = (ULONG)buf.size();
    if (GetExtendedUdpTable(buf.data(), &size, FALSE, AF_INET, UDP_TABLE_OWNER_PID, 0) == NO_ERROR) {
        const auto *t = (const MIB_UDPTABLE_OWNER_PID *)buf.data();
        for (DWORD i = 0; i < t->dwNumEntries && addr->empty(); i++) {
            const MIB_UDPROW_OWNER_PID &r = t->table[i];
            if (ntohs((u_short)r.dwLocalPort) != 53) continue;
            in_addr a;
            a.s_addr = r.dwLocalAddr;
            if (!r.dwLocalAddr) any = true;
            else if (ntohl(r.dwLocalAddr) >> 24 != 127 && inet_ntop(AF_INET, &a, b, sizeof b)) *addr = b;
        }
    }
    if (!addr->empty()) return true;
    const ULONG flags = GAA_FLAG_INCLUDE_GATEWAYS | GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER;
    size = 0;
    GetAdaptersAddresses(AF_INET, flags, nullptr, nullptr, &size);
    std::vector<uint64_t> abuf(size / 8 + 1);
    size = (ULONG)(abuf.size() * 8);
    auto *ad = (IP_ADAPTER_ADDRESSES *)abuf.data();
    if (GetAdaptersAddresses(AF_INET, flags, nullptr, ad, &size) == NO_ERROR)
        for (; ad && addr->empty(); ad = ad->Next) {
            if (ad->OperStatus != IfOperStatusUp || !ad->FirstGatewayAddress ||
                (ad->IfType != IF_TYPE_ETHERNET_CSMACD && ad->IfType != IF_TYPE_IEEE80211))
                continue;
            for (auto *u = ad->FirstUnicastAddress; u && addr->empty(); u = u->Next) {
                const auto *sin = (const sockaddr_in *)u->Address.lpSockaddr;
                if (sin->sin_family == AF_INET && ntohl(sin->sin_addr.s_addr) >> 16 != 0xA9FE &&
                    inet_ntop(AF_INET, &sin->sin_addr, b, sizeof b))
                    *addr = b;
            }
        }
    return any && !addr->empty();
}

// "This PC": the address found goes into the field, with whether InsigniaDNS seems to run
void dns_find()
{
    std::string a;
    bool found = find_insigniadns(&a);
    g.dns_edit = false;
    g.dns_note_bad = !found;
    if (a.empty()) {
        g.dns_note = S(Str::DnsFindNone);
        return;
    }
    game_ini_set("online_insigniadns", a);
    g.dns_note = S(found ? Str::DnsFound : Str::DnsFoundNoListener);
}

// The field typed in: kept (Enter, a click elsewhere) when it is an address, else what it was stays
void dns_edit_end(bool keep)
{
    if (!g.dns_edit) return;
    g.dns_edit = false;
    std::string v = to_utf8(g.dns_text);
    if (!keep || v == game_ini("online_insigniadns")) return;
    if (ipv4(v)) {
        game_ini_set("online_insigniadns", v);
        g.dns_note.clear();
    } else {
        g.dns_note = S(Str::DnsAddrBad);
        g.dns_note_bad = true;
    }
}

// Check network: dns_ask on a thread of its own
void net_check()
{
    if (g.net_busy) return;
    bool pc = false;
    std::string server = dns_server(&pc);
    g.net_busy = true;
    {
        std::lock_guard<std::mutex> l(g.net_lock);
        g.net_result = S(Str::NetChecking);
        g.net_bad = false;
    }
    std::thread([server, pc] {
        std::wstring result;
        bool bad = dns_ask(server, pc, &result);
        {
            std::lock_guard<std::mutex> l(g.net_lock);
            g.net_result = result;
            g.net_bad = bad;
        }
        g.net_busy = false;
        InvalidateRect(g.hwnd, nullptr, FALSE);
    }).detach();
}

bool dns_ask(const std::string &server, bool pc, std::wstring *out)
{
    {
        WSADATA wd;
        WSAStartup(MAKEWORD(2, 2), &wd);
        uint8_t q[64] = {0x4E, 0x47, 0x01, 0x00, 0, 1, 0, 0, 0, 0, 0, 0}; // id "NG", recursion desired, one question
        size_t n = 12;
        for (const char *label : {"AS", "XBOXLIVE", "COM"}) {
            q[n++] = (uint8_t)strlen(label);
            memcpy(q + n, label, strlen(label));
            n += strlen(label);
        }
        q[n++] = 0;
        const uint8_t tail[4] = {0, 1, 0, 1}; // type A, class IN
        memcpy(q + n, tail, 4);
        n += 4;
        SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        DWORD timeout = 3000;
        setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char *)&timeout, sizeof timeout);
        sockaddr_in to = {};
        to.sin_family = AF_INET;
        to.sin_port = htons(53);
        inet_pton(AF_INET, server.c_str(), &to.sin_addr);
        uint8_t r[512];
        int got = sendto(s, (const char *)q, (int)n, 0, (sockaddr *)&to, sizeof to) > 0 ? recv(s, (char *)r, sizeof r, 0) : -1;
        closesocket(s);
        std::string addr; // the first address in the answer
        if (got > 12 && r[0] == 0x4E && r[1] == 0x47) {
            int answers = r[6] << 8 | r[7];
            size_t i = 12;
            while (i < (size_t)got && r[i]) i += r[i] >= 0xC0 ? 2 : 1 + r[i];
            i += 5; // the name's end, type, class
            for (int k = 0; k < answers && addr.empty() && i + 12 <= (size_t)got; k++) {
                if (r[i] >= 0xC0) i += 2;
                else {
                    while (i < (size_t)got && r[i]) i += 1 + r[i];
                    i++;
                }
                if (i + 10 > (size_t)got) break;
                int type = r[i] << 8 | r[i + 1], len = r[i + 8] << 8 | r[i + 9];
                if (type == 1 && len == 4 && i + 14 <= (size_t)got) {
                    char b[16];
                    snprintf(b, sizeof b, "%u.%u.%u.%u", r[i + 10], r[i + 11], r[i + 12], r[i + 13]);
                    addr = b;
                }
                i += 10 + len;
            }
        }
        std::wstring w_server = from_utf8(server), w_addr = from_utf8(addr), result;
        bool bad = true;
        wchar_t b[256];
        if (got <= 0) {
            swprintf(b, 256, S(pc ? Str::NetSilentPc : Str::NetSilent), w_server.c_str());
            result = b;
        } else if (addr.empty()) {
            result = S(Str::NetNoAddr);
        } else if (addr.rfind("198.18.", 0) == 0 || addr.rfind("198.19.", 0) == 0) {
            swprintf(b, 256, S(Str::NetFake), w_addr.c_str());
            result = b;
        } else {
            result = S(Str::NetOk) + w_addr + L"  (" + w_server + L")";
            bad = false;
        }
        *out = result;
        return bad;
    }
}

// Windows' active microphones and speakers for voice chat's lists: endpoint ID (what hayabusa.ini keeps, the game program
// opens it, input/voice.cpp) and the name Windows shows (the Dead or Alive port's launcher)
void read_audio_devices()
{
    g.audio_read = true;
    g.mics.clear();
    g.speakers.clear();
    IMMDeviceEnumerator *e = nullptr;
    if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&e)))) return;
    for (EDataFlow flow : {eCapture, eRender}) {
        IMMDeviceCollection *c = nullptr;
        UINT n = 0;
        if (FAILED(e->EnumAudioEndpoints(flow, DEVICE_STATE_ACTIVE, &c))) continue;
        c->GetCount(&n);
        for (UINT i = 0; i < n; i++) {
            IMMDevice *d = nullptr;
            if (FAILED(c->Item(i, &d))) continue;
            LPWSTR id = nullptr;
            IPropertyStore *ps = nullptr;
            PROPVARIANT name;
            PropVariantInit(&name);
            if (SUCCEEDED(d->GetId(&id)) && SUCCEEDED(d->OpenPropertyStore(STGM_READ, &ps)) &&
                SUCCEEDED(ps->GetValue(PKEY_Device_FriendlyName, &name)) && name.vt == VT_LPWSTR)
                (flow == eCapture ? g.mics : g.speakers).push_back({to_utf8(id), name.pwszVal});
            PropVariantClear(&name);
            if (ps) ps->Release();
            if (id) CoTaskMemFree(id);
            d->Release();
        }
        c->Release();
    }
    e->Release();
}

} // namespace launcher
