// The launcher's state, types, constants and functions, declared for its modules (docs/37 §18 5.2: main.cpp split
// into these files, the code moved as it was). The definitions: prefs.cpp (settings), game.cpp (install, the game
// shown), online.cpp, save_actions.cpp, ui.cpp (fonts, painting, lists), page_*.cpp (Painter's pages, painter.h),
// main.cpp (the window and the command line).
#pragma once

#include "games.h"
#include "hayabusa_ini.h"
#include "install.h"
#include "keys.h"
#include "migrate.h"
#include "music.h"
#include "pads.h"
#include "port_files.h"
#include "saves.h"
#include "resource.h"
#include "strings.h"

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <windowsx.h>
#include <iphlpapi.h>
#include <d2d1.h>
#include <dwrite.h>
#include <dwrite_1.h>
#include <dxgi1_6.h>
#include <shellapi.h>
#include <shobjidl.h>
#include <wincodec.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace launcher {

// Layout, in DIPs
constexpr float kW = 1180, kH = 700, kNavW = 236;
const uint32_t kInk = 0x0b0a0d, kInk3 = 0x2a2630, kBone = 0xece7dd, kAsh = 0xa39c92, kBlood = 0xcf3640, kGold = 0xcfa650;

enum Page { kStart, kInstall, kDisplay, kGraphics, kControls, kSaves, kOnline, kAbout, kSupport, kPageCount };
const wchar_t *const kIcons[kPageCount] = {L"\xE768", L"\xE896", L"\xE7F4", L"\xE790", L"\xE7FC", L"\xE74E", L"\xE774", L"\xE946", L"\xEB52"};

template <class T> void release(T *&p)
{
    if (p) p->Release();
    p = nullptr;
}

struct App {
    HWND hwnd = nullptr;
    ID2D1Factory *d2d = nullptr;
    IDWriteFactory *dw = nullptr;
    IWICImagingFactory *wic = nullptr;
    ID2D1HwndRenderTarget *rt = nullptr;
    IWICBitmapSource *texture_src = nullptr; // decoded once, made into bitmaps per target
    IWICBitmapSource *hero_src[kGameCount] = {}; // each game's key art (2004: its title screen)
    IWICBitmapSource *pay_src[2] = {}; // the author's WeChat Pay and Alipay codes (the Support page)
    Page page = kStart;
    int hover = -1; // hit id under the mouse
    float mouse_x = -1, mouse_y = -1; // where the mouse is (DIPs; -1 outside the window): a cut text's full wording there
    int tip = -1;                     // which one shows (an index into g_tips), -1 none
    bool pressed = false;
    bool snapping = false; // --snap: drawing a picture, which must not depend on what else runs (game_running)
    std::wstring dir;  // the launcher's folder
    std::wstring ini;  // launcher.ini
    std::wstring game; // default.xbe
    int module = kBlack; // the game shown: an index into kGames (games.h; launcher.ini module = its key)
    bool game_other = false; // the game folder holds the other game (Black in the 2004 module, or the reverse)
    // Ninja Gaiden 2004's Hurricane Packs (its Install page): the installer folder chosen, what the hard disk has, the
    // last result
    std::wstring dlc_dir;
    install::DlcStatus dlc;
    std::vector<install::ContentItem> content; // what can be uninstalled (read with dlc)
    std::wstring uninstall_id, uninstall_name, uninstall_size; // the one the confirmation asks about
    bool dlc_read = false;
    std::wstring dlc_result;
    bool dlc_bad = false;
    install::UpdateState tu_state = install::UpdateState::None; // Dead or Alive Ultimate's title update (the card shares dlc_*)

    // the install page
    std::wstring iso, dest;        // the chosen image, where it goes
    uint64_t iso_need = 0;         // bytes of its files; 0: it cannot be installed here (set_image says why)
    std::wstring status;           // the image's check, then the last result line
    bool status_bad = false;
    bool offer_delete = false;     // installed from iso: offer to move it to the Recycle Bin
    install::Progress prog;
    std::thread worker;
    uint64_t dest_size = 0;        // bytes already in dest (replaced by an install over them)
    std::wstring checked_game;     // the game folder last checked, and the result
    bool game_ok = false;
    install::GameCheck game_check;
    install::Edition game_edition = install::Edition::None; // which supported build the check found
    int help = 0; // the "?" panel open: 0 none, else its hit id
    int ask = 0;  // the confirmation open: 0 none, else kAsk*
    int copy_from = -1; // the game whose settings Copy from takes (kAskCopy)
    int shortcut[kGameCount] = {}; // the list of the games: each one's shortcut made (1) or failed (2) this time
    // the Saves page: what is on disk (read when the page is opened and after each action), the backup to restore
    std::vector<saves::Slot> slots;
    std::vector<std::vector<saves::Slot>> same_number; // Black's slots claiming one slot number (saves.h)
    std::vector<saves::Slot> dup_rows; // those, in the order shown: row i's Remove is kHitDupRemove + i
    int dup_pick = -1;                 // the row whose removal is being confirmed (kAskRemoveDup)
    std::vector<saves::Backup> backups;
    bool saves_read = false;
    bool snap_bottom = false; // --snap-bottom (tests, with --snap): the page drawn scrolled to its end
    bool as_running = false; // --as-running (tests): the pages drawn as if a game ran
    int ctl_tab = 0;      // the Controls page's tab: the keyboards (1, or 2 with ports), then the pads (1, or 4); ctl_*()
    std::vector<pads::Pad> pads; // the controllers connected, read while a pad's tab is open (kTimerPads)
    int virtual_pads = 0, virtual_unknown = 0; // --virtual-pads, --virtual-unknown (tests: pads SDL makes up)
    int capture = -1;     // a key box waiting for a key: input * 2 + slot
    int restore_index = -1;
    struct AudioDev {
        std::string id;   // Windows' endpoint ID (hayabusa.ini voice_microphone / voice_speaker; input/voice.cpp)
        std::wstring name;
    };
    std::vector<AudioDev> mics, speakers; // voice chat's lists, read when the Online page opens
    bool audio_read = false;
    std::wstring import_root; // the Saves page's import: where the chosen folder keeps the saves
    migrate::Plan migrate;     // the folder chosen to move in from (kAskMigrate)
    std::wstring migrate_result; // what moving in did, or why it could not
    std::wstring launch_error;   // Play: why Windows did not start the game program (launch_game), beside the button
    double test_free_gb = -1;     // tests (--test-free GB, before --migrate-ask): the free space moving in sees
    bool moving_games = false;   // the worker (prog) moves games in (migrate::move_games), not an install
    std::vector<migrate::MoveResult> moved; // what it did, for each game (read when it is over: moves_finished)
    bool close_anyway = false;   // the close asked during an install was confirmed (kAskCloseInstalling)
    std::wstring install_note;   // the install's progress line: why the game shown did not change (switch_module)
    bool migrate_bad = false;
    std::wstring save_status; // the last action's result
    bool save_status_bad = false;
    int list_open = 0; // the drop-down list open: 0 none, else its hit id (kHitResList, kHitGpu)
    int list_scroll = 0, list_scroll_max = 0; // the open list's first row and its last possible first row
    int drag = 0;         // the slider being dragged (kHitGain, kHitGamma), its value until the button is released
    float drag_value = 1.0f;
    // the Online page: what the game program found in the chosen files (--online-check), for which files; the network
    // check's result (made on a thread of its own)
    std::map<std::string, std::vector<std::string>> online;
    std::string online_for;
    std::mutex net_lock;
    std::wstring net_result;
    bool net_bad = false, net_busy = false;
    // the last import from xemu: what came over, was already here or did not fit (or why it failed)
    std::wstring import_result;
    bool import_bad = false;
    // the port's own console: why making one failed; the Insignia Setup Assistant while it runs (it registers it)
    std::wstring local_result;
    bool local_result_good = false; // local_result says something was done (an account deleted), not what went wrong
    std::wstring delete_account; // the gamertag whose deletion is being confirmed (kAskDeleteAccount)
    HANDLE setup_proc = nullptr; // the Setup Assistant or the dashboard (setup_is_dash) while it runs
    bool setup_is_dash = false;
    // the help panel's text scrolls when it is longer than the panel (which help it is for: a new one starts at the top)
    float help_scroll = 0, help_target = 0, help_max = 0;
    int help_for = 0;
    // the page scrolls when it is taller than the window: where it is, where the wheel sends it (it slides there), and
    // how far it can go (the page's height less the window's, found when it is drawn)
    float page_scroll = 0, scroll_target = 0, page_max = 0;
    // the InsigniaDNS address being typed in the DNS card's field (digits and dots), and what was found or wrong
    bool dns_edit = false;
    std::wstring dns_text, dns_note;
    bool dns_note_bad = false;
    // the music row (musiclib): the folder just chosen (ask to convert once it is read); the song list open
    bool music_ask = false;
    bool music_list = false;
    bool music_close_anyway = false; // the close asked during the music's conversion was confirmed (kAskMusicClose)
};
enum { kAskOverwrite = 1, kAskNonEmpty, kAskDelete, kAskReset, kAskUnsavedStart, kAskUnsavedClose, kAskRestore, kAskImport,
       kAskExport, kAskResign, kAskUninstall, kAskNewConsole, kAskRebuildConsole, kAskDeleteAccount, kAskRemoveDup, kAskImportFolder, kAskCopy, kAskMigrate,
       kAskCloseInstalling, kAskMusicConvert, kAskMusicClose, kAskMusicStart };

// Hit ids: 0..kPageCount-1 the navigation, then these
enum {
    kHitStart = 100, kHitLangZh, kHitLangEn, kHitPickIso, kHitPickDest, kHitInstall, kHitCancel, kHitDeleteIso, kHitPickGame,
    kHitHelpImage, kHitHelpInstalled, kHitHelpClose, kHitAskYes, kHitAskNo, kHitDefaultPath, kHitResetPage,
    kHitSave, kHitDiscard, kHitAskAlt,
    kHitHelpSet = 400, // + the setting's index in kSettingHelp: its "?"
    kHitMode = 200, kHitAspect = 210, kHitAa = 230, kHitSeam = 240, kHitFx = 250, kHitGpu = 260, kHitListClose = 269,
    kHitGain = 270, kHitGamma, kHitWin = 280, kHitVsync = 290, kHitHud = 294, kHitFsRes = 296, kHitBudget = 298, kHitResList = 300, kHitShadow = 320, kHitAniso = 340, kHitSysLang = 350, kHitAudioMode = 360, kHitDigital = 364, kHitMusicPick = 368, kHitMusicClear = 369, kHitShadowSoft = 370, kHitCpuMode = 380, kHitPresent = 384, kHitExcl60 = 386, kHitMoveFlash = 388, kHitFixedClock = 390, kHitAboveNormal = 396, kHitPassScheduler = 398,
    kHitCtlTab = 600, kHitKey = 620, kHitPadPorts = 680, kHitPadSwap = 684, kHitPadMap = 700, // + input * 2 + slot; + button * 16 (+ 1 + row: its list)
    kHitWebsite = 484, kHitClearCache = 495, kHitOpenSaves = 500, kHitBackupNow, kHitOpenBackups, kHitPickXrevive, kHitImport, kHitExport, kHitRestore = 510,
    kHitOnline = 520, kHitPickEeprom = 530, kHitPickHdd, kHitImportXemu, kHitNewConsole, kHitRegister, kHitDashboard, kHitRebuildConsole, kHitDnsMode = 540, kHitNetCheck = 545, kHitInsignia, kHitDnsAddr, kHitDnsFind, kHitHelpRegister, kHitVoice = 560, kHitUpnp = 562,
    kHitPickDlc = 585, kHitInstallDlc, kHitHelpDlc, kHitExportDlc, kHitPickDlcImage,
    kHitResign = 590, kHitImportFolder,
    kHitVoiceMic = 1600, kHitVoiceOut = 1700, // the voice devices' lists (+ 1 + row)
    kHitDeleteAccount = 1800, // + row of the Online page's accounts: its Delete (8 at most: the console's slots)
    kHitDupRemove = 1900, // + row of the Saves page's same-number list (App::dup_rows): its Remove
    kHitUninstall = 2000, // Ninja Gaiden 2004's content to uninstall: its drop-down list (+ 1 + row)
    kHitModule = 3000, // + GameId: the game switch
    kHitSeries = 3010, // the series' drop-down list (+ 1 + Series)
    kHitLibrary = 3020, // + GameId: a row of the Install page's list of the games
    kHitCopyFrom = 3030, // a settings page's Copy from list (+ 1 + row)
    kHitShortcut = 3040, // + GameId: its desktop shortcut (the Install page's list of the games)
    kHitMigrate = 3050, kHitMigrateKeep = 3052, // moving in from an older folder; its console choice (+ 0 here, 1 old)
    kHitMigrateMove = 3054, // its games' choice (+ 0 they stay where they are, 1 they move here)
    kHitMusicConvert = 3060, kHitMusicList, // the music row's Convert / Resume / Stop, and its song list's switch
};
// The Start page's prominent toggles. One entry per card; the click handler and the card share this table,
// so adding a second one does not duplicate the key or the geometry.
struct StartToggle {
    int base;
    Str title;
    Str note;
    const char *key;
};
constexpr StartToggle kFixedClock = {kHitFixedClock, Str::FixedClock, Str::FixedClockNote, "timer_vblank"};
// One game thread at a time, by the console's rules (loader kernel/pass.h); nothing with CPU cores Automatic, which its note says
constexpr StartToggle kPassScheduler = {kHitPassScheduler, Str::PassScheduler, Str::PassSchedulerNote, "pass_scheduler"};
constexpr StartToggle kPassSchedulerAuto = {kHitPassScheduler, Str::PassScheduler, Str::PassSchedulerAuto, "pass_scheduler"};
constexpr int kDupRowsMax = 60; // same-number rows with a Remove button (30 numbers; more than two a number is rare)
// Ids in a range must not run into the next fixed id (2.2.8's kHitClearCache once put Export on Open folder's 500).
static_assert(kHitClearCache < kHitOpenSaves && kHitExport < kHitRestore, "button ids overlap");
static_assert(kHitModule + kGameCount <= kHitSeries && kHitSeries + 1 + kSeriesCount <= kHitLibrary, "button ids overlap");
static_assert(kHitDeleteAccount + 8 <= kHitDupRemove && kHitPadMap + 16 * 16 + 16 < kHitDupRemove && kHitDupRemove + kDupRowsMax <= kHitUninstall, "button ids overlap");
constexpr int kMsaaLevels[3] = {2, 4, 8}; // the anti-aliasing list's MSAA rows (hayabusa.ini msaa)
// Render resolution: "the window's size" or 1x to 10x the game's buffer (GameInfo::buffer_w x buffer_h: the one it
// asks for at CreateDevice, 720x480 for Ninja Gaiden and Dead or Alive, 640x480 for Tenchu 3; hayabusa.log). Widescreen widens the width by 4/3 (anamorphic); a width is at most 8192, Direct3D 9's
// texture limit (loader d3d/device.cpp setup_render_scale: 10x widescreen renders 8192x4800, r289).
constexpr int kMaxScale = 10;
constexpr int kAspectMonitor = 4;
constexpr int kAspectCount = 8;
const int kAspectShown[kAspectCount] = {0, 1, 2, 5, 6, 7, 3, 4}; // the list's order (index into kAspects)
// Every setting's "?": its label and the help it opens (what it does and, where it matters, what it costs;
// the figures are measurements on the Iris Xe in the chapter-1 bench, project/docs/08)
const struct {
    Str label, help;
} kSettingHelp[] = {
    {Str::DisplayMode, Str::HelpDisplayMode},
    {Str::Aspect, Str::HelpAspect},
    {Str::WindowSize, Str::HelpWindowSize},
    {Str::FsRes, Str::HelpFsRes},
    {Str::Brightness, Str::HelpBrightness},
    {Str::Gamma, Str::HelpGamma},
    {Str::Resolution, Str::HelpResolution},
    {Str::ShadowQuality, Str::HelpShadowQuality},
    {Str::ShadowSoft, Str::HelpShadowSoft},
    {Str::TexFilter, Str::HelpTexFilter},
    {Str::AntiAlias, Str::HelpAntiAlias},
    {Str::VSync, Str::HelpVSync},
    {Str::SeamFill, Str::HelpSeamFill},
    {Str::EffectsNative, Str::HelpEffectsNative},
    {Str::PerfHud, Str::HelpPerfHud},
    {Str::CompileBudget, Str::HelpCompileBudget},
    {Str::PresentEarly, Str::HelpPresentEarly},
    {Str::AboveNormal, Str::HelpAboveNormal},
    {Str::Exclusive60, Str::HelpExclusive60},
    {Str::MoveFlash, Str::HelpMoveFlash},
    {Str::GpuCard, Str::HelpGpuCard},
    {Str::ConsoleCard, Str::HelpConsole},
    {Str::SavesCard, Str::HelpSavesCard},
    {Str::BackupCard, Str::HelpBackupCard},
    {Str::ImportCard, Str::HelpImportCard},
    {Str::XreviveCard, Str::HelpXreviveCard},
    {Str::KeyboardCard, Str::HelpKeyboard},
    {Str::PadCard, Str::HelpPad},
    {Str::PortsCard, Str::HelpPorts},
    {Str::OnlineCard, Str::HelpOnline},
    {Str::DnsCard, Str::HelpDns},
    {Str::AllGamesTag, Str::HelpAllGames},
    {Str::AllGames, Str::HelpLibrary},
    {Str::MigrateCard, Str::HelpMigrate},
    {Str::MusicRow, Str::HelpMusic},
    {Str::PassScheduler, Str::HelpPassScheduler} // last: the help panels' numbers before it stay (tools/launcher_clicks.ps1)
};
constexpr int kSettingHelpCount = (int)(sizeof kSettingHelp / sizeof kSettingHelp[0]);
// Texture filtering levels (1 = off, the game's own linear filtering)
const int kAnisoLevels[5] = {1, 2, 4, 8, 16};
// Shadow quality: the shadow map's scale for each level (low = the Xbox's 128x128)
const int kShadowScales[4] = {1, 4, 8, 16};
// The project's site (the author's; About page)
const wchar_t kSite[] = L"https://akirahayabusa.github.io/ngb-hurricane-patch/";
// The author's links on the About page (the user, 2026-10-22): signed "bilibili 哈雅布撒", with the release and source
// repositories (the source public since 2026-11-11, GPL) and contacts. Clicking one opens it (kHitWebsite + index).
const wchar_t *const kLinks[6] = {kSite, L"https://github.com/akirahayabusa/xbox-og-ninja-x-doa-pc-launcher-release",
                                  L"https://github.com/akirahayabusa/xbox-og-ninja-x-doa-pc-native-port", // every game (renamed from ngb-pc-native-port, the user 2026-12-12)
                                  L"https://github.com/akirahayabusa/DOA123x-xbox-collection-pc-native-port",
                                  L"https://space.bilibili.com/20292587", L"mailto:2682557218@qq.com"};
constexpr int kLinkCount = (int)(sizeof kLinks / sizeof kLinks[0]);
static_assert(kHitWebsite + kLinkCount <= kHitClearCache, "the About page's links run into the next button id");
// Brightness and gamma sliders: the loader's range (settings.cpp clamps gain and gamma to 0.5 - 3.0), 0.05 steps
constexpr float kSliderMin = 0.5f, kSliderMax = 3.0f, kSliderW = 260;
constexpr UINT_PTR kTimerInstall = 1;
constexpr UINT_PTR kTimerSetup = 2; // the Insignia Setup Assistant running: look again at the console when it ends
constexpr UINT_PTR kTimerScroll = 3; // the page sliding to where the wheel sent it
constexpr UINT_PTR kTimerPads = 4;   // a pad's tab open: the controllers read again
constexpr UINT_PTR kTimerMusic = 5;  // the music row's work going on (musiclib): drawn again, what follows it when it ends
constexpr UINT_PTR kTimerResign = 6; // the saves being re-signed (save_actions.cpp resign_start): its progress, its end
constexpr int kPadPlayers = 4;       // the console's controller ports (= loader input/padkeys.h)
// What the mouse can act on, made as the window is drawn: each control's area and what a click there does, registered by
// the control itself (button, segmented, drop_list, help_mark, the panels), so none can be drawn without its action (docs/33
// stage 4: a ~230-line if / else in WM_LBUTTONUP dispatched on the id, far from where the control was drawn). The id is the
// control's identity: hover looks, the open list, tests (--show-list, --hits). The topmost area takes the click; a panel or
// an open list puts a whole-window area under its own, so a click outside it only closes it. An action runs at a later
// click, when the drawing that made it is gone: it holds copies, never the Painter or its locals.
struct Hit {
    int id;
    D2D1_RECT_F r;
    std::function<void()> act; // empty: takes the click and does nothing
};
constexpr int kHitNone = 0x7fff; // an area that takes the click (inside a panel): no action, no hand cursor
// One-line texts cut short (an ellipsis): where they are on the window and their whole wording, shown when the mouse
// rests on them (Painter::tip_box)
struct Tip {
    D2D1_RECT_F r;
    std::wstring s;
};

// The game programs, one per game (the user, 2026-11-18; before: Ninja Gaiden Black Any.exe for both). Each runs the
// game it is given; double-clicked, each looks for its own (Black: launcher.ini game / game\; 2004: game_ng04).

// The graphics cards the game can be given: Windows' per-program preference picks the high performance card, the
// power saving card, or leaves it to the system (DXGI 1.6 EnumAdapterByGpuPreference says which card each gives).
// With one card (a desktop with one GPU) high performance and power saving are the same card, listed once. A third
// card that no preference reaches cannot be chosen per program, so it is not offered. Read once.
struct GpuChoice {
    std::wstring name;
    int pref; // GpuPreference: 2 high performance, 1 power saving, 0 let Windows decide
};

// The free space of the folder's disk, free to us (as before). A player on Batocera / Wine was told 0 free to us and
// on the disk, of a 461 GB disk (2026-11-18) - a full disk, or a mount telling Wine nothing. With no figure (0, or no query
// worked), 1 MB is written to a temporary file in the folder to see: it fits, and the space is unknown (kSpaceUnknown,
// the install goes ahead; a disk that fills up fails the copy, which says so); it does not, and the disk is full (0).
// The test is redone at most every 10 s (the page is drawn often); a disk that gives a figure never sees it.
constexpr uint64_t kSpaceUnknown = ~0ull;

// --- drawing ----------------------------------------------------------------------------------------------------

// A row of a drop-down list (Painter::drop_list): the choice, then two details (strong: 1 or 2 = that one brighter)
struct ListRow {
    std::wstring a, b, c;
    int strong = 0;
    bool off = false; // shown dimmed, cannot be chosen
};
// A drop-down list's shape: the box's width, the open list's width, where its b and c columns start (0: c is
// right-aligned)
struct ListShape {
    float box_w, list_w, col_b, col_c;
};

const DWRITE_TRIMMING kNoTrim = {DWRITE_TRIMMING_GRANULARITY_NONE, 0, 0};

extern App g;
extern int kAspects[8][2];
extern bool g_monitor_aspect_ok;
extern int g_monitor_w, g_monitor_h;
extern int kWins[kAspectCount][5][2];
extern std::vector<Hit> g_hits;
extern std::vector<Tip> g_tips;
extern std::map<std::string, std::map<std::string, std::string>> g_pending;
extern int g_pending_gpu;
extern const wchar_t *g_icon_font;
extern bool g_fonts_basic;
extern std::wstring g_zh_family;
extern std::wstring g_hits_out;
extern bool g_note_overflow; // --overflow (tests, main.cpp)
extern std::vector<std::wstring> g_overflow;

// prefs.cpp
std::wstring render_size(double scale, int aspect);
std::wstring aspect_name(int aspect);
int help_id(Str label);
void init_monitor_aspect(int test_w = 0, int test_h = 0);
float slider_value(int id);
std::wstring ini_get(const wchar_t *key, const wchar_t *def = L"");
void ini_set(const wchar_t *key, const std::wstring &v);
std::wstring game_exe_of(int module);
std::wstring game_exe();
const wchar_t *game_key();
std::wstring default_game_folder();
std::wstring absolute(const std::wstring &p);
std::wstring game_in(const std::wstring &dir);
std::wstring saved_game();
std::wstring game_path(int m);
void remember_game_folder(const std::wstring &dir);
bool exists(const std::wstring &p);
const char *ini_section();
std::string pending_section(const char *key);
bool unsaved();
Str checked_text(install::Edition e);
std::wstring settings_path();
std::string game_ini_saved(const char *key);
std::string game_ini(const char *key);
std::string game_ini_of(int module, const char *key);
bool game_ini_write(const char *key, const std::string &value);
void game_ini_set_now(const char *key, const std::string &value);
void game_ini_set(const char *key, const std::string &value);
void forget_pending(const char *key);
void write_gpu_preference(int v);
void carry_over_gpu_preference();
int gpu_preference_saved();
int gpu_preference();
void set_gpu_preference(int v);
bool save_settings();
bool save_settings_or_say();
void discard_settings();
const std::vector<GpuChoice> &gpu_choices();
int gpu_choice_index(bool saved = false);
std::wstring gpu_label(const GpuChoice &ch);
std::function<void(int)> on_off(const char *key);
void read_audio_devices();
int kb_tabs();                         // the Controls page: keyboard players (GameInfo::two_boards: 2, else 1)
int pad_tab();                         // the pad page open: its player 0-3; -1 a keyboard's
uint16_t kb_key(int player, int input, int slot);
void kb_set(int player, int input, int slot, uint16_t k);
int pad_source(int player, int button);
void pad_source_set(int player, int button, int from);
bool read_pads();
void watch_pads(HWND h);
int aspect_index(bool saved = false);
void reset_page(Page p);
std::vector<Str> copy_settings(Page p, int from, bool apply);
bool can_copy(Page p, int from);

// game.cpp
void launch_game();
std::wstring game_options(int m, const std::wstring &game);
bool make_shortcut(int m, const std::wstring &dir);
void migrate_pick();
void migrate_now();
std::wstring folder_of(const std::wstring &p);
void check_game();
std::wstring fault_text(const install::GameCheck &c);
bool pick(bool folder, std::wstring *out, const COMDLG_FILTERSPEC *filter = nullptr);
bool room_by_write(const std::wstring &dir);
uint64_t free_space(std::wstring dir);
bool installing();
void set_image(const std::wstring &p);
void choose_image();
uint64_t folder_size(const std::wstring &dir);
bool folder_empty(const std::wstring &dir);
uint64_t space_needed();
void set_dest(const std::wstring &d);
void request_install();
void start_install();
void install_finished();
void delete_image();
void clear_shader_cache();
void clear_music();                  // the music row's Clear: music_dir off and cache\music deleted, asked first
void music_refresh(bool ask);        // the music folder read again (musiclib::read); ask: offer to convert once read
void music_convert_request();        // Convert: asked first (how many, how long, the space), or why it cannot
void music_convert_start();          // the conversion started (agreed), the row followed by kTimerMusic
void music_ended();                  // the music row's work ended (kTimerMusic): the ask after a folder was chosen
bool music_space_ok(const musiclib::State &s, std::wstring *why); // room for the conversion
uint64_t music_free();               // free space where the converted songs go
std::wstring music_time(uint32_t seconds); // "40 s" / "3 min"
void request_start();                // Play: asked first while the music converts, or while settings are unsaved
void set_game_folder(const std::wstring &dir);
void switch_module(int m, bool remember = true);
void switch_series(int s);
Str update_label();
bool update_not_ours();
void set_dlc_image(const std::wstring &p);
void install_dlc_now();
std::wstring content_size_text(uint64_t bytes);
void export_dlc_now();
void uninstall_now();
void install_update_now();
void export_update_now(std::wstring dir = L"");
std::wstring content_label(const install::ContentItem &c);
void choose_existing();

// online.cpp
std::wstring from_utf8(const std::string &s);
std::string to_utf8(const std::wstring &w);
std::map<std::string, std::vector<std::string>> online_tool(const wchar_t *option, const wchar_t *name, DWORD wait_ms,
                                                            const std::wstring &hdd = L"");
void online_check();
void online_import();
void new_console();
void rebuild_console();
void delete_account();
void local_note(const std::wstring &s, bool good = false);
std::wstring setup_xbe();
bool is_setup_assistant(const std::wstring &xbe);
void register_console();
void open_dashboard();
std::string online_value(const char *key);
bool dns_by_pc();
bool ipv4(const std::string &s);
std::string dns_server(bool *pc);
bool find_insigniadns(std::string *addr);
void dns_find();
void dns_edit_end(bool keep);
void net_check();
bool dns_ask(const std::string &server, bool pc, std::wstring *out);

// save_actions.cpp
std::wstring save_hdd();
std::wstring backup_root();
bool game_running();
void open_folder(const std::wstring &dir); // one of the port's, made first when it is not there yet
void refresh_saves();
void saves_result(bool ok, const std::wstring &msg);
void saves_action(int what);
bool resigning();                     // the saves being re-signed (save_actions.cpp): their actions, Play and another game wait
void resign_start(const std::wstring &root);
void resign_tick();                   // kTimerResign: its progress on the status line, its result at the end
void resign_stop();                   // the window closes: stopped, nothing written

// ui.cpp
D2D1_COLOR_F rgb(uint32_t v, float a = 1.0f);
bool inside(const D2D1_RECT_F &r, float x, float y);
IWICBitmapSource *load_jpeg(int id);
bool has_family(const wchar_t *name);
const wchar_t *icon_font();
const wchar_t *zh_font();
const wchar_t *title_font();
const wchar_t *ui_font();
ID2D1Bitmap *to_bitmap(ID2D1RenderTarget *rt, IWICBitmapSource *src);
void paint();
int hit_at(float x, float y);
std::wstring window_title();
void update_title();
void open_list(int id);
void close_list();
void show_page(Page p);
void ask_yes(int ask);
void ask_alt(int ask);
void set_lang(Lang l);
void drag_to(float x);

// main.cpp
LRESULT CALLBACK wndproc(HWND h, UINT msg, WPARAM wp, LPARAM lp);
void write_hits();
int snap(const wchar_t *out, int page);

} // namespace launcher
