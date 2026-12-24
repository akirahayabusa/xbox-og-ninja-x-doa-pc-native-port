#include "app.h"

namespace launcher {

// The picture shapes (hayabusa.ini widescreen + aspect): 16:9, 16:10, 21:9 (the game program widens its projection and
// keeps the HUD and menus 16:9: loader ngb_aspect.cpp, d3d/draw.cpp scale_rhw), 4:3 (widescreen = 0), and the
// monitor's own shape (init_monitor_aspect): an ultrawide is seldom exactly 21:9 (5120x2160 and 2560x1080 are 64:27,
// 3440x1440 43:18, 3840x1600 12:5), and at 21:9 one showed thin black bars at its sides (the user, 2026-10-24)
// 5-7: the common ultrawides by name, whatever this PC's monitor (a player at 5120x2160 saw only 64:27 under "Match
// the monitor" and took 3440x1440 and 3840x1600 for unsupported, 2026-10-24)
int kAspects[8][2] = {{16, 9}, {16, 10}, {21, 9}, {4, 3}, {16, 9}, {64, 27}, {43, 18}, {12, 5}};
bool g_monitor_aspect_ok; // within the shapes the game program takes (loader settings.cpp: 1.5:1 to 2.5:1)
int g_monitor_w, g_monitor_h;
// The window sizes offered (client area) for each shape; 0 x 0 = auto (the largest that fits the screen). The
// monitor's shape: half, two thirds, three quarters and all of the monitor's height (init_monitor_aspect).
// 21:9 had 2560x1080 and 3440x1440, which are 64:27 and 43:18: the picture had bars inside such a window.
int kWins[kAspectCount][5][2] = {{{0, 0}, {1280, 720}, {1600, 900}, {1920, 1080}, {2560, 1440}},
                                 {{0, 0}, {1280, 800}, {1440, 900}, {1680, 1050}, {1920, 1200}},
                                 {{0, 0}, {1680, 720}, {2240, 960}, {2520, 1080}, {3360, 1440}},
                                 {{0, 0}, {960, 720}, {1280, 960}, {1440, 1080}, {1920, 1440}},
                                 {{0, 0}, {1280, 720}, {1600, 900}, {1920, 1080}, {2560, 1440}},
                                 {{0, 0}, {1280, 540}, {1920, 810}, {2560, 1080}, {5120, 2160}},
                                 {{0, 0}, {1290, 540}, {1720, 720}, {2580, 1080}, {3440, 1440}},
                                 {{0, 0}, {1920, 800}, {2400, 1000}, {2880, 1200}, {3840, 1600}}};
int g_pending_gpu = -1;                                                // a graphics card preference not saved yet
std::wstring render_size(double scale, int aspect)
{
    // the game's buffer (GameInfo::buffer_w x buffer_h) widened to the shape: x 0.75 x aw / ah (16:9: 4/3, 4:3: 1),
    // within Direct3D 9's 8192 (loader d3d/device.cpp setup_render_scale, host_w / host_h)
    double k = 0.75 * kAspects[aspect][0] / kAspects[aspect][1];
    int w = (int)std::lround(std::min(game().buffer_w * scale * k, 8192.0)), h = (int)std::lround(game().buffer_h * scale);
    return std::to_wstring(w) + L"\u00D7" + std::to_wstring(h);
}
std::wstring aspect_name(int aspect) { return std::to_wstring(kAspects[aspect][0]) + L":" + std::to_wstring(kAspects[aspect][1]); }
int help_id(Str label)
{
    for (int i = 0; i < kSettingHelpCount; i++)
        if (kSettingHelp[i].label == label) return kHitHelpSet + i;
    return 0;
}

// The primary monitor's shape in pixels (not scaled by DPI), as the nearest W:H with H up to 64: the game program
// steps the window in whole multiples of H (loader d3d/host.cpp open_window), so 1366x768 is 16:9, not 683:384
// (8:5 is named 16:10, as the list's own row)
void init_monitor_aspect(int test_w, int test_h) // test_w x test_h: --monitor (with --snap)
{
    DEVMODEW dm = {};
    dm.dmSize = sizeof dm;
    if (test_w > 0 && test_h > 0) dm.dmPelsWidth = test_w, dm.dmPelsHeight = test_h;
    else if (!EnumDisplaySettingsW(nullptr, ENUM_CURRENT_SETTINGS, &dm)) return;
    if (!dm.dmPelsWidth || !dm.dmPelsHeight) return;
    g_monitor_w = (int)dm.dmPelsWidth;
    g_monitor_h = (int)dm.dmPelsHeight;
    double r = (double)g_monitor_w / g_monitor_h, best = 1e9;
    for (int h = 1; h <= 64; h++) {
        int w = (int)std::lround(r * h);
        if (fabs((double)w / h - r) < best - 1e-9) best = fabs((double)w / h - r), kAspects[kAspectMonitor][0] = w, kAspects[kAspectMonitor][1] = h;
    }
    if (kAspects[kAspectMonitor][0] == 8 && kAspects[kAspectMonitor][1] == 5) kAspects[kAspectMonitor][0] = 16, kAspects[kAspectMonitor][1] = 10;
    int aw = kAspects[kAspectMonitor][0], ah = kAspects[kAspectMonitor][1];
    g_monitor_aspect_ok = aw * 10 >= ah * 15 && aw * 10 <= ah * 25;
    const int parts[4][2] = {{1, 2}, {2, 3}, {3, 4}, {1, 1}};
    for (int i = 0; i < 4; i++) {
        int h = std::max(1, (int)std::lround((double)g_monitor_h * parts[i][0] / parts[i][1] / ah)) * ah;
        kWins[kAspectMonitor][i + 1][0] = h / ah * aw;
        kWins[kAspectMonitor][i + 1][1] = h;
    }
}
float slider_value(int id)
{
    if (g.drag == id) return g.drag_value;
    std::string v = game_ini(id == kHitGain ? "gain" : "gamma");
    return v.empty() ? 1.0f : (float)atof(v.c_str());
}

std::wstring ini_get(const wchar_t *key, const wchar_t *def)
{
    wchar_t buf[1024];
    GetPrivateProfileStringW(L"launcher", key, def, buf, 1024, g.ini.c_str());
    return buf;
}

void ini_set(const wchar_t *key, const std::wstring &v) { WritePrivateProfileStringW(L"launcher", key, v.c_str(), g.ini.c_str()); }

std::wstring game_exe_of(int module) { return g.dir + L"\\" + kGames[module].exe; }
std::wstring game_exe() { return game_exe_of(g.module); } // the selected game's

// The default game folder: game next to the launcher (the release layout; the game program looks there too when
// double-clicked). 0.1.0 used game\x21: a launcher.ini from then keeps its path.
// launcher.ini's key for the game's default.xbe, and its default folder: each game its own (2004: game_ng04)
const wchar_t *game_key() { return game().folder_key; }
std::wstring default_game_folder() { return g.dir + L"\\" + game().folder; }
// A folder relative to the launcher's (as Dead or Alive's launcher.ini may hold it) made absolute
std::wstring absolute(const std::wstring &p)
{
    if (p.size() >= 2 && (p[1] == L':' || (p[0] == L'\\' && p[1] == L'\\'))) return p;
    return g.dir + L"\\" + p;
}
// The shown game's program in a folder (Dead or Alive Ultimate's folder holds two: Doa1.xbe, DOA2.xbe)
std::wstring game_in(const std::wstring &dir) { return dir + L"\\" + game().xbe; }
// Where a game is (launcher.ini), else its default folder
std::wstring game_path(int m)
{
    const GameInfo &gi = kGames[m];
    const std::wstring v = ini_get(gi.folder_key);
    if (v.empty()) return g.dir + L"\\" + gi.folder + L"\\" + gi.xbe;
    return gi.key_holds_folder ? absolute(v) + L"\\" + gi.xbe : v;
}
std::wstring saved_game() { return game_path(g.module); }
// The shown game is in dir from now on (launcher.ini)
void remember_game_folder(const std::wstring &dir) { ini_set(game_key(), game().key_holds_folder ? dir : game_in(dir)); }

bool exists(const std::wstring &p) { return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; }

// hayabusa.ini next to the game programs: the shown game's section and the keys every game shares (shared/hayabusa_ini.h)
// The settings pages change these, not the files: hayabusa.ini and the graphics card preference are written only when
// the player saves (the user, 2026-10-22). game_ini / gpu_preference give the page's value (changed or saved).
const char *ini_section() { return game().section; } // the shown game's section
// A key's changes are kept by section, so switching the game shown keeps each game's own (the global keys under "")
std::string pending_section(const char *key) { return hini::is_global(key) ? "" : ini_section(); }
bool unsaved()
{
    for (const auto &s : g_pending)
        if (!s.second.empty()) return true;
    return g_pending_gpu >= 0;
}

// The gold line under an installed game: which supported build the check found. No default: an edition without its line
// stops the build (it would say Ninja Gaiden Black's)
#pragma warning(push)
#pragma warning(error : 4062) // an enumerator not handled in a switch
Str checked_text(install::Edition e)
{
    using install::Edition;
    switch (e) {
    case Edition::None: break;
    case Edition::X21: return Str::GameChecked;
    case Edition::X21Jp: return Str::GameCheckedJp;
    case Edition::BasicX2: return Str::GameCheckedBasic;
    case Edition::Us: return Str::GameCheckedUs;
    case Edition::JapanKorea: return Str::GameCheckedJk;
    case Edition::Europe: return Str::GameCheckedEu;
    case Edition::Ng04: return Str::GameCheckedNg04;
    case Edition::Ng04Europe: return Str::GameCheckedNg04Eu;
    case Edition::Ng04JpDemo: return Str::GameCheckedNg04JpDemo;
    case Edition::Ultimate: return Str::GameCheckedUltimate;
    case Edition::Doa3: return Str::GameCheckedDoa3;
    case Edition::Doa3Europe: return Str::GameCheckedDoa3Eu;
    case Edition::Doa3Japan: return Str::GameCheckedDoa3Jp;
    case Edition::Doa3Asia: return Str::GameCheckedDoa3As;
    case Edition::Xtreme: return Str::GameCheckedXtreme;
    case Edition::Tenchu3Japan: return Str::GameCheckedT3Jp;
    case Edition::Tenchu3Chinese: return Str::GameCheckedT3Zh;
    case Edition::Tenchu3Us: return Str::GameCheckedT3Us;
    case Edition::Tenchu3Europe: return Str::GameCheckedT3Eu;
    }
    return Str::GameChecked;
}
#pragma warning(pop)

std::wstring settings_path() { return g.dir + L"\\" + kSettingsFile; }

// hayabusa.ini as saved, for a game's section
static std::string saved_in(const char *section, const char *key)
{
    hini::File f;
    hini::load(settings_path(), &f);
    return hini::get(f, section, key);
}
std::string game_ini_saved(const char *key) { return saved_in(ini_section(), key); }

// A game's value as its pages show it: changed and not saved yet, else saved
std::string game_ini_of(int module, const char *key)
{
    const auto s = g_pending.find(hini::is_global(key) ? "" : kGames[module].section);
    if (s != g_pending.end()) {
        const auto it = s->second.find(key);
        if (it != s->second.end()) return it->second;
    }
    return saved_in(kGames[module].section, key);
}
std::string game_ini(const char *key) { return game_ini_of(g.module, key); }

// Sets key = value in hayabusa.ini for the shown game (its section; a global key in the head), keeping every other line (the
// game writes the file on exit too)
// false: not saved (hini::save), the file as it was
bool game_ini_write(const char *key, const std::string &value)
{
    hini::File f;
    if (!hini::load_for_change(settings_path(), &f)) return false;
    hini::set_line(f, ini_section(), key, std::string(key) + " = " + value);
    return hini::save(settings_path(), f);
}

// A change on a settings page: kept until saved (no change when it is the saved value)
void game_ini_set(const char *key, const std::string &value)
{
    auto &pending = g_pending[pending_section(key)];
    if (value == game_ini_saved(key)) pending.erase(key);
    else pending[key] = value;
}
// A setting written at once (the Start page's): no change of it left to save
void forget_pending(const char *key) { g_pending[pending_section(key)].erase(key); }

static void say_not_saved() { MessageBoxW(g.hwnd, S(Str::SettingsNotSaved), window_title().c_str(), MB_OK | MB_ICONWARNING); }

// A setting of the Start page: in hayabusa.ini at once
void game_ini_set_now(const char *key, const std::string &value)
{
    if (!game_ini_write(key, value)) return say_not_saved();
    forget_pending(key);
}

// A program's value there: "name=value;" parts, of which GpuPreference is one. Windows' graphics settings keep others in
// it (AutoHDREnable, SwapEffectUpgradeEnable): "" when it has none
static std::wstring gpu_value(HKEY k, const std::wstring &exe)
{
    wchar_t v[512] = L"";
    DWORD size = sizeof v - sizeof(wchar_t), type;
    return RegQueryValueExW(k, exe.c_str(), nullptr, &type, (BYTE *)v, &size) || type != REG_SZ ? L"" : v;
}
// That value with another GpuPreference, its other parts kept
static std::wstring with_gpu_preference(const std::wstring &value, int v)
{
    std::wstring out = L"GpuPreference=" + std::to_wstring(v) + L";";
    for (size_t at = 0; at < value.size();) {
        size_t end = value.find(L';', at);
        if (end == std::wstring::npos) end = value.size();
        const std::wstring part = value.substr(at, end - at);
        if (!part.empty() && part.compare(0, 14, L"GpuPreference=")) out += part + L";";
        at = end + 1;
    }
    return out;
}

void write_gpu_preference(int v) // 2 high performance, 1 power saving, 0 let Windows decide
{
    HKEY k;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\DirectX\\UserGpuPreferences", 0, nullptr, 0,
                        KEY_QUERY_VALUE | KEY_SET_VALUE, nullptr, &k, nullptr))
        return;
    for (int m = 0; m < kGameCount; m++) { // one setting for every game's program (a global setting, docs/37)
        const std::wstring s = with_gpu_preference(gpu_value(k, game_exe_of(m)), v);
        RegSetValueExW(k, game_exe_of(m).c_str(), 0, REG_SZ, (const BYTE *)s.c_str(), (DWORD)((s.size() + 1) * sizeof(wchar_t)));
    }
    RegCloseKey(k);
}

// Updating from a release with the one "Ninja Gaiden Black Any.exe": a graphics preference set for it (in this
// folder) is copied to the new programs that have none, so the player's choice is kept (else the game's first run
// would set "high performance"). Run at each start; it only writes where a new program has nothing.
void carry_over_gpu_preference()
{
    HKEY k;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\DirectX\\UserGpuPreferences", 0, KEY_QUERY_VALUE | KEY_SET_VALUE, &k))
        return;
    const std::wstring old = gpu_value(k, g.dir + L"\\Ninja Gaiden Black Any.exe");
    if (!old.empty())
        for (int m = 0; m < kGameCount; m++)
            if (RegQueryValueExW(k, game_exe_of(m).c_str(), nullptr, nullptr, nullptr, nullptr) == ERROR_FILE_NOT_FOUND)
                RegSetValueExW(k, game_exe_of(m).c_str(), 0, REG_SZ, (const BYTE *)old.c_str(), (DWORD)((old.size() + 1) * sizeof(wchar_t)));
    RegCloseKey(k);
}

// Windows' per-program graphics preference for the game (the game sets "high performance" on its first run): the
// selected game's program, else another's (set when only that one has run)
int gpu_preference_saved()
{
    HKEY k;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\DirectX\\UserGpuPreferences", 0, KEY_QUERY_VALUE, &k)) return -1;
    int pref = -1;
    std::vector<int> order = {g.module};
    for (int m = 0; m < kGameCount; m++)
        if (m != g.module) order.push_back(m);
    for (int m : order) {
        const std::wstring v = gpu_value(k, game_exe_of(m));
        const size_t at = v.find(L"GpuPreference=");
        if (at != std::wstring::npos) {
            pref = _wtoi(v.c_str() + at + 14);
            break;
        }
    }
    RegCloseKey(k);
    return pref;
}

int gpu_preference() { return g_pending_gpu >= 0 ? g_pending_gpu : gpu_preference_saved(); }
void set_gpu_preference(int v) { g_pending_gpu = v == gpu_preference_saved() ? -1 : v; }

// Save: the settings pages' changes into hayabusa.ini and Windows' preference; discard: forget them. false: the file
// could not be saved, the changes are still there to save
bool save_settings()
{
    hini::File f;
    if (!hini::load_for_change(settings_path(), &f)) return false;
    bool any = false;
    for (const auto &s : g_pending) // every game's changes (a global key's section is "": set_line puts it in the head)
        for (const auto &kv : s.second) {
            hini::set_line(f, s.first.empty() ? ini_section() : s.first.c_str(), kv.first, kv.first + " = " + kv.second);
            any = true;
        }
    if (any && !hini::save(settings_path(), f)) return false;
    g_pending.clear();
    if (g_pending_gpu >= 0) write_gpu_preference(g_pending_gpu);
    g_pending_gpu = -1;
    return true;
}
// The same, saying so when they are not saved
bool save_settings_or_say()
{
    const bool ok = save_settings();
    if (!ok) say_not_saved();
    return ok;
}
void discard_settings()
{
    g_pending.clear();
    g_pending_gpu = -1;
}
const std::vector<GpuChoice> &gpu_choices()
{
    static std::vector<GpuChoice> v;
    static bool done;
    if (done) return v;
    done = true;
    IDXGIFactory6 *f6 = nullptr;
    IDXGIFactory1 *f = nullptr;
    std::wstring name[3];
    LUID luid[3] = {};
    if (SUCCEEDED(CreateDXGIFactory1(IID_PPV_ARGS(&f))) && SUCCEEDED(f->QueryInterface(IID_PPV_ARGS(&f6)))) {
        const DXGI_GPU_PREFERENCE prefs[3] = {DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, DXGI_GPU_PREFERENCE_MINIMUM_POWER,
                                              DXGI_GPU_PREFERENCE_UNSPECIFIED};
        for (int i = 0; i < 3; i++) {
            IDXGIAdapter1 *a = nullptr;
            DXGI_ADAPTER_DESC1 d;
            if (SUCCEEDED(f6->EnumAdapterByGpuPreference(0, prefs[i], IID_PPV_ARGS(&a))) && SUCCEEDED(a->GetDesc1(&d))) {
                name[i] = d.Description;
                luid[i] = d.AdapterLuid;
            }
            release(a);
        }
    }
    release(f6);
    release(f);
    if (!name[0].empty()) v.push_back({name[0], 2});
    if (!name[1].empty() && (luid[1].LowPart != luid[0].LowPart || luid[1].HighPart != luid[0].HighPart))
        v.push_back({name[1], 1});
    v.push_back({name[2], 0});
    return v;
}

// The choice in effect: not set yet is high performance (the game sets that on its first run)
int gpu_choice_index(bool saved)
{
    const std::vector<GpuChoice> &v = gpu_choices();
    int pref = saved ? gpu_preference_saved() : gpu_preference();
    if (pref < 0) pref = 2;
    for (size_t i = 0; i < v.size(); i++)
        if (v[i].pref == pref) return (int)i;
    return 0; // power saving with a single card: that card
}

// "Let Windows decide · Intel ..." / the card's name
std::wstring gpu_label(const GpuChoice &ch)
{
    if (ch.pref) return ch.name;
    return std::wstring(S(Str::GpuWindows)) + (ch.name.empty() ? L"" : L"  \x00B7  " + ch.name);
}

// The pick of an On / Off pair (segmented): option 0 writes key = 1, option 1 key = 0 (kept until Save)
std::function<void(int)> on_off(const char *key)
{
    return [key](int i) { game_ini_set(key, i == 0 ? "1" : "0"); };
}

// --- the Controls page ---------------------------------------------------------------------------------------------

int kb_tabs() { return game().two_boards ? 2 : 1; }
int pad_tab()
{
    const int pads = game().two_boards ? kPadPlayers : 1;
    if (g.ctl_tab >= kb_tabs() + pads) g.ctl_tab = 0; // another game's tab (more players)
    return g.ctl_tab >= kb_tabs() ? g.ctl_tab - kb_tabs() : -1;
}

// A keyboard player's hayabusa.ini key for an input: kb_<input>, or with two keyboard players kp1_ / kp2_<input> (loader input/padkeys.h)
static std::string kb_ini(bool two_boards, int player, int input)
{
    return std::string(two_boards ? (player ? "kp2_" : "kp1_") : "kb_") + padlayout::kIni[input];
}
static std::string kb_ini(int player, int input) { return kb_ini(game().two_boards, player, input); }
// A key slot pair as hayabusa.ini writes it: "a,b", "a", or "none"
static std::string kb_value(uint16_t k0, uint16_t k1)
{
    if (!k0) k0 = k1, k1 = 0;
    std::string v = k0 ? keynames::ini_name(k0) : "none";
    if (k1) v += "," + keynames::ini_name(k1);
    return v;
}

// The key in a slot (the page's value: changed or saved; no line = the game program's default layout)
uint16_t kb_key(int player, int input, int slot)
{
    std::string v = game_ini(kb_ini(player, input).c_str());
    if (v.empty()) return game().two_boards ? hini::player_keys(game().section)[player][input][slot] : padlayout::kDefaults[input][slot];
    size_t comma = v.find(',');
    return keynames::from_ini(slot == 0 ? v.substr(0, comma) : comma == std::string::npos ? "" : v.substr(comma + 1));
}

static void kb_write(int player, int input, uint16_t k0, uint16_t k1) { game_ini_set(kb_ini(player, input).c_str(), kb_value(k0, k1)); }

// A key into a slot (0: clear it); taken from wherever else it was, the other player's too, so one key means one input
void kb_set(int player, int input, int slot, uint16_t k)
{
    for (int p = 0; k && p < kb_tabs(); p++)
        for (int i = 0; i < padlayout::kInputs; i++)
            for (int s = 0; s < 2; s++)
                if ((p != player || i != input || s != slot) && kb_key(p, i, s) == k)
                    kb_write(p, i, s ? kb_key(p, i, 0) : 0, s ? 0 : kb_key(p, i, 1));
    uint16_t a = kb_key(player, input, 0), b = kb_key(player, input, 1);
    if (slot == 0) a = k;
    else b = k;
    kb_write(player, input, a, b);
}

// A pad's hayabusa.ini key for a game button: padmap_<button>, or with two keyboard players pad1_ .. pad4_<button>
static std::string pad_ini(bool two_boards, int player, int button)
{
    return (two_boards ? "pad" + std::to_string(player + 1) + "_" : std::string("padmap_")) + padlayout::kIni[button];
}
static std::string pad_ini(int player, int button) { return pad_ini(game().two_boards, player, button); }

// The PC pad button a game button comes from (its own by default)
int pad_source(int player, int button)
{
    std::string v = game_ini(pad_ini(player, button).c_str());
    for (int b = 0; b < padlayout::kButtons; b++)
        if (v == padlayout::kIni[b]) return b;
    return button;
}
void pad_source_set(int player, int button, int from) { game_ini_set(pad_ini(player, button).c_str(), padlayout::kIni[from]); }

// The controllers, read while a pad's tab is open; true when what the page shows changed. Without ports every pad is
// player 1's (the loader's own rule then)
bool read_pads()
{
    const bool ports = game().pad_ports;
    std::vector<pads::Pad> v = pads::poll(ports && game_ini("pad_ports") != "0", ports && game_ini("pad_swap") == "1");
    bool same = v.size() == g.pads.size();
    for (size_t i = 0; same && i < v.size(); i++)
        same = v[i].player == g.pads[i].player && v[i].held == g.pads[i].held && v[i].name == g.pads[i].name && v[i].number == g.pads[i].number;
    if (!same) g.pads = v;
    return !same;
}

// On a pad's tab the controllers are read 30 times a second, elsewhere not at all (called after every paint)
void watch_pads(HWND h)
{
    static bool on;
    const bool want = g.page == kControls && pad_tab() >= 0 && !g.snapping;
    if (want == on) return;
    on = want;
    if (!want) {
        KillTimer(h, kTimerPads);
        return;
    }
    pads::start(g.virtual_pads, g.virtual_unknown);
    read_pads();
    SetTimer(h, kTimerPads, 33, nullptr);
}

// The shape chosen: 0 16:9, 1 16:10, 2 21:9, 3 4:3, 4 the monitor's, 5 64:27, 6 43:18, 7 12:5 (hayabusa.ini widescreen,
// aspect); a named shape before the monitor's when they are the same
static int shape_of(const std::string &wide, const std::string &a)
{
    if (wide == "0") return 3;
    if (a == "16:10") return 1;
    if (a == "21:9") return 2;
    for (int i = 5; i < kAspectCount; i++)
        if (a == std::to_string(kAspects[i][0]) + ":" + std::to_string(kAspects[i][1])) return i;
    if (a != "16:9" && a == std::to_string(kAspects[kAspectMonitor][0]) + ":" + std::to_string(kAspects[kAspectMonitor][1]))
        return kAspectMonitor;
    return 0;
}
// A shape the shown game does not offer counts as its first: the game program shows that one (Dead or Alive keeps 16:9
// whatever the ratio says, its port's docs/07; Tenchu 3 is 4:3 whatever widescreen says, BuildProfile::widescreen_flag_43),
// so the window sizes follow it too
int aspect_index(bool saved)
{
    const int a = saved ? shape_of(game_ini_saved("widescreen"), game_ini_saved("aspect"))
                        : shape_of(game_ini("widescreen"), game_ini("aspect"));
    for (int i = 0; i < game().aspect_count; i++)
        if (game().aspects[i] == a) return a;
    return game().aspects[0];
}

// A settings page's keys and their defaults (what the game uses with no hayabusa.ini line, loader common.h Config):
// Restore defaults sets them, Copy from takes them from another game. shape: the picture shape's keys, set together
// by its list (16:9 / 4:3, the ratio, and the window size that belongs to it); only: the game flag the key needs.
struct PageKey {
    const char *key, *def;
    bool shape;
    bool GameInfo::*only;
};
const PageKey kDisplayKeys[] = {
    {"fullscreen", "0", false, nullptr},     {"fullscreen_kind", "1", false, nullptr}, // Alt+Enter: borderless first
    {"widescreen", "1", true, nullptr},      {"aspect", "16:9", true, nullptr},       {"window", "auto", true, nullptr},
    {"fullscreen_res", "screen", false, nullptr}, {"gain", "1.00", false, nullptr}, {"gamma", "1.00", false, nullptr},
    {"language", "1", false, nullptr},       {"audio_mode", "stereo", false, nullptr}, {"audio_ac3", "0", false, nullptr},
    {"audio_dts", "0", false, nullptr}};
const PageKey kGraphicsKeys[] = {
    {"render", "scale", false, nullptr},     {"render_factor", "1.00", false, nullptr}, {"scale", "3", false, nullptr},
    {"shadow", "4", false, nullptr},         {"shadowsoft", "1", false, nullptr},      {"aniso", "1", false, nullptr},
    {"aa", "1", false, nullptr},             {"msaa", "0", false, nullptr},            {"vsync", "0", false, nullptr},
    {"seamfill", "0", false, nullptr},       {"compile_budget", "-1", false, nullptr}, {"low_latency_present", "0", false, nullptr},
    {"exclusive_60hz", "1", false, nullptr}, {"move_flash", "1", false, &GameInfo::move_flash},
    {"effectsnative", "0", false, nullptr},  {"perfhud", "0", false, nullptr},
    {"above_normal", "0", false, nullptr}};

// A page's keys for a game, with their defaults (the Controls page's follow its keyboard and pad layout)
struct KeyDefault {
    std::string key, def;
    bool shape;
    bool GameInfo::*only;
};
static std::vector<KeyDefault> page_keys(Page p, const GameInfo &gi)
{
    std::vector<KeyDefault> out;
    if (p == kDisplay || p == kGraphics) {
        const PageKey *t = p == kDisplay ? kDisplayKeys : kGraphicsKeys;
        const size_t n = p == kDisplay ? std::size(kDisplayKeys) : std::size(kGraphicsKeys);
        for (size_t i = 0; i < n; i++)
            if (!t[i].only || gi.*t[i].only) out.push_back({t[i].key, t[i].def, t[i].shape, t[i].only});
        return out;
    }
    if (p != kControls) return out;
    const bool two = gi.two_boards;
    const padlayout::PlayerKeys &keys = hini::player_keys(gi.section);
    for (int pl = 0; pl < (two ? 2 : 1); pl++)
        for (int i = 0; i < padlayout::kInputs; i++)
            out.push_back({kb_ini(two, pl, i),
                           two ? kb_value(keys[pl][i][0], keys[pl][i][1])
                                 : kb_value(padlayout::kDefaults[i][0], padlayout::kDefaults[i][1]),
                           false, nullptr});
    for (int pl = 0; pl < (two ? kPadPlayers : 1); pl++)
        for (int b = 0; b < padlayout::kButtons; b++) out.push_back({pad_ini(two, pl, b), padlayout::kIni[b], false, nullptr});
    if (gi.pad_ports) {
        out.push_back({"pad_ports", "1", false, &GameInfo::pad_ports});
        out.push_back({"pad_swap", "0", false, &GameInfo::pad_ports});
    }
    return out;
}

// "Restore defaults" on a settings page: that page's settings only, back to what the game uses with no hayabusa.ini
// and, for the graphics card, what the game sets on its first run (high performance). The Display page's console
// settings are every game's (the page and its confirmation say so).
void reset_page(Page p)
{
    for (const KeyDefault &k : page_keys(p, game())) game_ini_set(k.key.c_str(), k.def);
    if (p == kGraphics) set_gpu_preference(2);
    else if (p == kOnline) { // the chosen files and the console stay
        if (game().online) game_ini_set("online", "0");
        game_ini_set("online_dns_mode", "insignia");
        if (game().upnp) game_ini_set("online_upnp", "1");
        if (game().voice) {
            game_ini_set("voice", "1");
            game_ini_set("voice_microphone", "");
            game_ini_set("voice_speaker", "");
        }
    }
}

// Copy from: whether another game's settings on page p can be copied to the shown one (controls only between games
// with one keyboard and pad layout, and one table of default keys: their keys differ)
bool can_copy(Page p, int from)
{
    if (from < 0 || from >= kGameCount || from == g.module) return false;
    return p == kDisplay || p == kGraphics || (p == kControls && kGames[from].two_boards == game().two_boards &&
                                                   &hini::player_keys(kGames[from].section) == &hini::player_keys(game().section));
}

// Copy from: another game's settings on page p (its page's values: changed or saved, the default where it has none)
// become changes to save here. The shared settings are not copied (they are one already). Returns the settings not
// copied, which the shown game does not have (a shape it does not offer, the move glow); apply false: only that.
std::vector<Str> copy_settings(Page p, int from, bool apply)
{
    std::vector<Str> skipped;
    if (!can_copy(p, from)) return skipped;
    const GameInfo &src = kGames[from];
    bool shape_ok = true;
    if (p == kDisplay) {
        const std::string wide = game_ini_of(from, "widescreen"), a = game_ini_of(from, "aspect");
        const int shape = shape_of(wide.empty() ? "1" : wide, a.empty() ? "16:9" : a);
        shape_ok = false;
        for (int i = 0; i < game().aspect_count; i++) shape_ok |= game().aspects[i] == shape;
        if (!shape_ok) skipped.push_back(Str::Aspect);
    }
    if (p == kGraphics && src.move_flash && !game().move_flash) skipped.push_back(Str::MoveFlash);
    if (!apply) return skipped;
    for (const KeyDefault &k : page_keys(p, src)) {
        if (hini::is_global(k.key.c_str()) || (k.shape && !shape_ok) || (k.only && !(game().*k.only))) continue;
        const std::string v = game_ini_of(from, k.key.c_str());
        if (v.empty() && game_ini(k.key.c_str()).empty()) continue; // both at the default with no line: none written
        game_ini_set(k.key.c_str(), v.empty() ? k.def : v);
    }
    return skipped;
}

} // namespace launcher
