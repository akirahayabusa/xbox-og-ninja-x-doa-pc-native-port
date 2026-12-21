#include "painter.h"

namespace launcher {


// Online: the switch, the registered console's files, DNS and a network check, how to sign in (hayabusa.ini online*)
void Painter::online_page()
{
    online_check();
    D2D1_RECT_F c;
    // the console card: the switch, the console, then its gamertags one a row (8 at most)
    auto it_acc = g.online.find("local_account");
    size_t n_acc = it_acc == g.online.end() ? 0 : it_acc->second.size();
    bool local_ok = online_value("local") == "ok";
    const bool live = game().online, voice = game().voice;
    float y = settings_page(Str::NavOnline, Str::OnlineCard, 2 + (game().upnp ? 1 : 0) + (voice ? 3 : 0) + (local_ok ? (int)std::max<size_t>(n_acc, 1) : 0), &c);
    const float lx = c.left + 26, cx = c.left + 210, right = c.right - 26, bw = 120;
    auto label = [&](Str s) { text(S(s), {lx, y, cx - 10, y + 30}, 13.5f, kAsh); };
    auto path_row = [&](Str s, const char *key, int hit) {
        label(s);
        std::string v = game_ini(key);
        text(v.empty() ? std::wstring(S(Str::NotChosen)) : from_utf8(v), {cx, y, right - bw - 12, y + 30}, 13.5f,
             v.empty() ? kAsh : kBone, v.empty() ? 0.7f : 1.0f, DWRITE_FONT_WEIGHT_NORMAL, nullptr, DWRITE_TEXT_ALIGNMENT_LEADING,
             0.0f, true);
        button(hit, {right - bw, y, right, y + 30}, S(Str::ChooseFile), false, [hit] {
            COMDLG_FILTERSPEC spec = {S(Str::OnlineFilter), hit == kHitPickEeprom ? L"*.bin;*.rom" : L"*.qcow2;*.img;*.bin"};
            std::wstring f;
            if (pick(false, &f, &spec)) {
                game_ini_set(hit == kHitPickEeprom ? "online_eeprom" : "online_hdd", to_utf8(f));
                g.import_result.clear(); // it was about the files before
            }
        });
        y += 40;
    };
    auto switch_row = [&](int hit, const char *key, bool on_default) { // hayabusa.ini key: 1 / 0, absent: on_default
        const std::string v = game_ini(key);
        segmented(hit, cx, y, {S(Str::On), S(Str::Off)}, (v.empty() ? on_default : v != "0") ? 0 : 1, on_off(key), 72);
    };
    if (live) {
        label(Str::OnlineSwitch);
        switch_row(kHitOnline, "online", false);
        y += 40;
    } else { // no Xbox Live in this game: the shared console and DNS stay manageable here
        text(S(Str::OnlineNotThisGame), {lx, y - 4, right, y + 34}, 12.5f, kGold, 0.9f);
        y += 40;
    }
    if (game().upnp) {
        // UPnP: the home router asked to forward Xbox Live's port to this PC for the players' matches (online_upnp,
        // default on; every game's setting)
        shared_label(Str::UpnpRow, lx, y, cx);
        switch_row(kHitUpnp, "online_upnp", true);
        text(S(Str::UpnpNote), {cx + 2 * 78 + 10, y - 4, right, y + 34}, 12, kAsh, 0.8f);
        y += 40;
    }
    if (voice) { // voice chat: its switch (this game's), the devices (every game's; empty: Windows' default)
        label(Str::VoiceSwitch);
        switch_row(kHitVoice, "voice", true);
        text(S(Str::VoiceNote), {cx + 2 * 78 + 10, y - 4, right, y + 34}, 12, kAsh, 0.8f);
        y += 40;
        if (!g.audio_read) read_audio_devices();
        auto device_list = [&](int hit, Str row, const char *key, const std::vector<App::AudioDev> &devs) {
            shared_label(row, lx, y, cx);
            std::vector<ListRow> rows = {{S(Str::VoiceDefaultDev), L"", L""}};
            int sel = 0;
            const std::string chosen = game_ini(key);
            for (size_t i = 0; i < devs.size(); i++) {
                rows.push_back({devs[i].name, L"", L""});
                if (devs[i].id == chosen) sel = (int)i + 1;
            }
            drop_list(hit, cx, y - 1, {420, 480, 0, 0}, rows[sel], rows, sel, L"", [k = std::string(key), devs](int row) {
                if (row >= 0 && row <= (int)devs.size()) game_ini_set(k.c_str(), row ? devs[row - 1].id : std::string());
            });
            y += 40;
        };
        device_list(kHitVoiceMic, Str::VoiceMicRow, "voice_microphone", g.mics);
        device_list(kHitVoiceOut, Str::VoiceOutRow, "voice_speaker", g.speakers);
    }
    auto names = [&](const char *k) {
        std::wstring s;
        auto it = g.online.find(k);
        if (it != g.online.end())
            for (size_t i = 0; i < it->second.size(); i++) s += (i ? L", " : L"") + from_utf8(it->second[i]);
        return s;
    };
    // the port's own console, what the game uses: registered and its gamertags, or what to do
    shared_label(Str::OnlineLocal, lx, y, cx);
    {
        std::string local = online_value("local");
        std::wstring st;
        bool good = false;
        if (g.online.empty()) st = S(Str::OnlineCheckFailed);
        else if (local == "none" || local.empty()) st = S(Str::OnlineLocalNone);
        else if (local == "other") st = S(Str::OnlineLocalOther);
        else if (local != "ok") st = S(Str::OnlineLocalBad);
        else if (online_value("local_registered") != "1")
            st = S(online_value("local_insignia") == "1" ? Str::OnlineLocalRegistered : Str::OnlineLocalNotReg);
        else st = S(Str::OnlineLocalOk), good = true;
        // xemu running matters only for the console that came from it (one console must not sign in twice)
        bool xemu_runs = online_value("xemu") == "1" && online_value("same_console") == "1";
        if (good && xemu_runs) st = S(Str::OnlineXemu), good = false;
        // None yet but xemu's registered console chosen below (a player from before 2.2): the game imports it at its
        // first online start, so no New console here (a new one would stop that and need registering)
        bool will_import = online_value("eeprom") == "ok" && online_value("hdd") == "ok" && online_value("registered") == "1";
        // its buttons: New console when there is none; with one, Register while Insignia has not said yes (the
        // registration steps: the Setup Assistant, then the dashboard's network test) and the Xbox Live dashboard;
        // Rebuild for a console whose files are damaged or do not match
        bool none = !g.online.empty() && (local == "none" || local.empty()), ok = local == "ok";
        bool broken = !g.online.empty() && !none && !ok;
        if (none && will_import) st = S(Str::OnlineLocalWillImport);
        bool unreg = ok && online_value("local_registered") != "1";
        bool show_register = unreg && online_value("local_insignia") != "1";
        const float dw = 140; // the dashboard's button
        bool show_new = none && !will_import;
        float text_right = show_new || broken ? right - bw - 12 : ok ? right - dw - 12 - (show_register ? bw + 10 : 0) : right;
        bool busy = g.setup_proc != nullptr;
        if (busy) st = S(g.setup_is_dash ? Str::DashRunning : Str::RegisterRunning), good = true;
        if (!g.local_result.empty()) st = g.local_result, good = g.local_result_good;
        text(st, {cx, y, text_right, y + 30}, 13, good ? kGold : !g.local_result.empty() ? kBlood : none ? kAsh : unreg ? kBone : kBlood,
             1.0f, DWRITE_FONT_WEIGHT_NORMAL, nullptr, DWRITE_TEXT_ALIGNMENT_LEADING, 0.0f, true);
        bool can = !busy && !xemu_runs && !game_running();
        if (show_new) button(kHitNewConsole, {right - bw, y, right, y + 30}, S(Str::NewConsole), false, [] { g.ask = kAskNewConsole; }, can);
        if (broken) button(kHitRebuildConsole, {right - bw, y, right, y + 30}, S(Str::RebuildConsole), false, [] { g.ask = kAskRebuildConsole; }, can);
        if (ok) {
            if (show_register) button(kHitRegister, {right - dw - 10 - bw, y, right - dw - 10, y + 30}, S(Str::RegisterConsole), can, [] { register_console(); }, can);
            button(kHitDashboard, {right - dw, y, right, y + 30}, S(Str::OpenDashboard), false, [] { open_dashboard(); }, can);
        }
    }
    y += 40;
    if (local_ok) { // its gamertags, or how to make one
        label(Str::OnlineAccountsRow);
        if (!n_acc) {
            text(S(Str::OnlineNoGamertag), {cx, y, right, y + 30}, 13, kAsh, 1.0f, DWRITE_FONT_WEIGHT_NORMAL, nullptr,
                 DWRITE_TEXT_ALIGNMENT_LEADING, 0.0f, true);
            y += 40;
        }
        // each with its Delete (asked first); not while a game or the dashboard has the console open (they write it)
        const bool can_delete = !g.setup_proc && !game_running();
        for (size_t i = 0; i < n_acc && i < 8; i++) {
            const std::wstring name = from_utf8(it_acc->second[i]);
            text(L"\u2022  " + name, {cx, y, right - bw - 12, y + 30}, 13.5f, kBone, 1.0f, DWRITE_FONT_WEIGHT_NORMAL,
                 nullptr, DWRITE_TEXT_ALIGNMENT_LEADING, 0.0f, true);
            button(kHitDeleteAccount + (int)i, {right - bw, y, right, y + 30}, S(Str::DeleteAccount), false, [name] {
                g.delete_account = name;
                g.ask = kAskDeleteAccount;
            }, can_delete);
            y += 40;
        }
    }

    // importing from xemu: its files and what they hold (only for a console registered in xemu)
    D2D1_RECT_F cx2 = {c.left, c.bottom + 12, c.right, c.bottom + 12 + 50 + 3 * 40 + 8};
    y = card(cx2, S(Str::OnlineXemuCard), 0, true);
    path_row(Str::OnlineEeprom, "online_eeprom", kHitPickEeprom);
    path_row(Str::OnlineHdd, "online_hdd", kHitPickHdd);
    label(Str::OnlineStatus);
    // the xemu console: what is wrong first, else valid, its gamertags and which are not here yet; the import's
    // result in its place once there is one
    std::wstring st;
    bool good = false, can_import = false;
    std::string ee = online_value("eeprom"), hdd = online_value("hdd");
    bool none = game_ini("online_eeprom").empty() || game_ini("online_hdd").empty();
    if (none) st = S(online_value("local") == "ok" ? Str::OnlineXemuOptional : Str::OnlineFilesNone);
    else if (g.online.empty()) st = S(Str::OnlineCheckFailed);
    else if (ee == "unreadable") st = S(Str::OnlineEepromUnreadable);
    else if (ee != "ok") st = S(Str::OnlineEepromBad);
    else if (hdd != "ok") st = S(Str::OnlineHddBad) + from_utf8(hdd);
    else if (online_value("registered") != "1") st = S(Str::OnlineNotRegistered);
    else {
        st = S(Str::OnlineXemuOk);
        if (g.online.count("importable")) { // another console's accounts move onto this one (re-encrypted: loader net/online.cpp)
            st += S(Str::OnlineImportable) + names("importable"), can_import = true;
            if (online_value("same_console") == "0") st += S(Str::OnlineOtherConsole);
        }
        else if (g.online.count("account")) st = S(Str::OnlineAllHere);
        can_import = can_import || online_value("local") != "ok"; // the console itself comes over the first time
        good = true;
    }
    if (good && online_value("xemu") == "1") st = S(Str::OnlineXemu), good = false, can_import = false;
    const bool open = g.setup_proc || game_running(); // it has the console open and writes it back whole (loader online_import)
    if (can_import && open) st = S(Str::ImportBusy), good = can_import = false;
    bool show_import = !g.import_result.empty();
    if (show_import) st = g.import_result;
    text(st, {cx, y, right - bw - 12, y + 30}, 13,
         show_import ? (g.import_bad ? kBlood : kGold) : good ? kGold : none ? kAsh : kBlood, 1.0f, DWRITE_FONT_WEIGHT_NORMAL,
         nullptr, DWRITE_TEXT_ALIGNMENT_LEADING, 0.0f, true);
    button(kHitImportXemu, {right - bw, y, right, y + 30}, S(Str::OnlineImport), can_import, [] {
        SetCursor(LoadCursorW(nullptr, IDC_WAIT));
        online_import();
    }, can_import);

    // DNS
    bool pc = dns_by_pc(); // a row more: the InsigniaDNS address
    D2D1_RECT_F c2 = {c.left, cx2.bottom + 12, c.right, cx2.bottom + 12 + 50 + (pc ? 4 : 3) * 40 + 8};
    y = card(c2, S(Str::DnsCard), help_id(Str::DnsCard), true);
    // the DNS the game will use, as chosen below (not the console's own setting: the port redirects every lookup)
    label(Str::DnsConsole);
    bool by_pc = false;
    std::wstring server = from_utf8(dns_server(&by_pc));
    bool no_addr = !by_pc && game_ini("online_dns_mode") == "insigniadns"; // the game falls back to Insignia's
    Str whose = no_addr ? Str::DnsFallback : !by_pc ? Str::DnsInsigniaOwn
              : game_ini("online_dns_mode") == "console" ? Str::DnsLegacy : Str::DnsPc;
    text(S(by_pc ? Str::DnsManual : Str::DnsAuto) + server + S(whose), {cx, y, right, y + 30}, 13.5f, no_addr ? kBlood : kBone);
    y += 40;
    label(Str::DnsMode);
    segmented(kHitDnsMode, cx, y, {S(Str::DnsInsignia), S(Str::DnsByConsole)}, pc ? 1 : 0, [](int i) {
        game_ini_set("online_dns_mode", i == 0 ? "insignia" : "insigniadns");
        if (i != 0 && game_ini("online_insigniadns").empty()) dns_find(); // first time: this PC's
    }, 170);
    text(S(pc ? Str::DnsConsoleNote : Str::DnsInsigniaNote), {cx + 2 * 176 + 10, y - 4, right, y + 34}, 12, kAsh, 0.8f);
    y += 40;
    if (pc) { // the address, typed (WM_CHAR) or found on this PC
        label(Str::DnsAddr);
        D2D1_RECT_F f = {cx, y, cx + 200, y + 30};
        g_hits.push_back({kHitDnsAddr, f, [] {
                              if (g.dns_edit) return;
                              g.dns_edit = true; // typing the address
                              g.dns_text = from_utf8(game_ini("online_insigniadns"));
                              g.dns_note.clear();
                              SetFocus(g.hwnd);
                          }});
        std::string addr = game_ini("online_insigniadns");
        fill(f, kInk, 0.9f);
        stroke(f, g.dns_edit ? kGold : g.hover == kHitDnsAddr ? kAsh : kInk3);
        bool hint = !g.dns_edit && addr.empty();
        text(g.dns_edit ? g.dns_text + L"\u258F" : hint ? std::wstring(S(Str::DnsAddrHint)) : from_utf8(addr),
             {f.left + 10, f.top, f.right - 6, f.bottom}, 13.5f, hint ? kAsh : kBone, hint ? 0.7f : 1.0f);
        button(kHitDnsFind, {cx + 212, y, cx + 212 + 100, y + 30}, S(Str::DnsFind), false, [] { dns_find(); });
        if (!g.dns_note.empty())
            text(g.dns_note, {cx + 324, y - 5, right, y + 35}, 12, g.dns_note_bad ? kBlood : kGold);
        y += 40;
    }
    button(kHitNetCheck, {cx, y, cx + 170, y + 30}, S(Str::NetCheck), false, [] { net_check(); }, !g.net_busy);
    {
        std::lock_guard<std::mutex> l(g.net_lock);
        if (!g.net_result.empty())
            text(g.net_result, {cx + 182, y - 5, right, y + 35}, 12.5f, g.net_busy ? kAsh : g.net_bad ? kBlood : kGold);
    }

    // how to sign in
    D2D1_RECT_F c3 = {c.left, c2.bottom + 12, c.right, c2.bottom + 12 + 50 + 62}; // three lines (Dead or Alive's wording)
    y = card(c3, S(Str::LoginCard));
    text(S(Str::LoginHow), {lx, y - 6, right - 300, y + 56}, 12.5f, kBone, 0.9f);
    button(kHitHelpRegister, {right - 280, y + 2, right - 152, y + 32}, S(Str::RegisterSteps), false, [] { g.help = kHitHelpRegister; });
    button(kHitInsignia, {right - 140, y + 2, right, y + 32}, S(Str::InsigniaSite), false, [] { ShellExecuteW(g.hwnd, L"open", L"https://insignia.live/", nullptr, nullptr, SW_SHOWNORMAL); });

    // an older folder's console (and the rest) moved in: the Install page's card again (docs/37 §10: both pages)
    migrate_card(c.left, c.right - c.left, c3.bottom + 12);
}

} // namespace launcher
