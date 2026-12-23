// hayabusa.dll entry: BlackMain is called by the game programs (the address-space stub) and never returns.
#include "title_update.h"
#include "xbe_identity.h"
#include "common.h"
#include "fiber.h"
#include "kernel/cri_lock.h"
#include "kernel/handles.h"
#include "kernel/starve_guard.h"

#include <algorithm>
#include <vector>

#include "audio/soundtrack.h"
#include "build_profile.h"
#include "game_features.h"
#include "d3d/dispatch.h"
#include "d3d/host.h"
#include "hooks.h"
#include "image.h"
#include "port_files.h"
#include "settings.h"
#include "kernel/ktable.h"
#include "kernel/pass.h"
#include "kernel/xboxkrnl.h"
#include "net/nvnet.h"
#include "nv2a_display.h"
#include "dashboard.h"
#include "usb_ohci.h"
#include "net/online.h"
#include "net/upnp.h"
#include "net/dashfonts.h"
#include "perf.h"
#include "xbe.h"
#include "games/games.h"
#include "xthread.h"

namespace xk {
void load_launch_data(const std::wstring &file); // kernel/k_misc.cpp
void set_image_file_name(const std::wstring &xbe_path, const std::wstring &game_dir); // kernel/k_misc.cpp
}

#include <bcrypt.h>
#include <shellapi.h>

namespace {

// The builds the address tables are made for are in build_profile.h (BLACK NTSC-U, Ninja Gaiden Black x2.1).

HANDLE g_exit_event;
std::atomic<int> g_exit_code{-1};
Xbe g_xbe;

// black.exe is a Windows-subsystem program, so a double-click shows only the game window. Started from a command
// prompt it attaches to that console for the short summary (logc lines, --help, --info); output redirected to a file
// or pipe by the parent stays there. False when there is nowhere to print.
bool console_init()
{
    if (_fileno(stdout) >= 0) return true; // the parent passed a file or pipe
    if (!AttachConsole(ATTACH_PARENT_PROCESS)) return false;
    FILE *f = nullptr;
    freopen_s(&f, "CONOUT$", "w", stdout);
    freopen_s(&f, "CONOUT$", "w", stderr);
    fputs("\n", stdout); // the prompt does not wait for a windowed program: start below it
    return true;
}

bool g_console;

void usage()
{
    static const char kUsage[] =
           "BLACK PC port " BLACK_VERSION "\n"
           "usage: black.exe [options] [path\\to\\default.xbe | game folder]\n"
           "  --info            print the XBE structure and exit\n"
           "  --hdd <dir>       host folder for the Xbox hard disk (saved games; default savedata next to black.exe)\n"
           "  --log <file>      log file (default hayabusa.log next to the game program)\n"
           "  --symbols <csv>   functions.csv for names in logs (default notes\\functions.csv if present)\n"
           "  --trace           log every kernel call, not only the first of each kind\n"
           "  --trace-d3d       log every D3D call\n"
           "  --watch <hexaddr> log every write to a dword (hardware breakpoint, up to 4); <hexaddr>r: reads too\n"
           "  --probe <hexaddr> log registers/arguments each time code reaches an address (up to 16)\n"
           "  --debug-draws <n> describe the first n draws; --debug-frame <f> describe every draw of frame f\n"
           "  --press <f:btn,...> scripted controller presses at frame f (start a b x y back up down left right)\n"
           "  --game-option n=v a game's own value, kept by the programs it starts (games/games.h game_option)\n"
           "  --screenshot <dir> save frames as PNG (frame 1, every 60th, and when the run stops)\n"
           "  --strict          stop at the first call to an unimplemented kernel function\n"
           "  --timeout <sec>   exit after this many seconds\n"
           "  --multicore       do not pin the process to one CPU\n"
           "  --honour-boost-off a game turning its threads' priority boosts off does it on the host too (default: not)\n"
           "  --cri-idle-as-game the CRI idle thread keeps a raise that came too late (as before)\n"
           "  --cri-idle-late-test (tests) that late raise forced once, after the first stop it served\n"
           "  --texture-budget MB  copies of textures kept before those unused for a minute go (default 256 MB; 0: all stay, as\n"
           "                    before 1.3.2; test: none, half a second after their last use)\n"
           "  --target-frames N  a render target not used for N frames goes once the game has written over all of its memory\n"
           "                    (default 3600; 0: all stay, as before 1.3.2)\n"
           "  --reads-as-host   (comparison) a file read started without waiting is told done as soon as Windows has it, not\n"
           "                    once its thread has waited or run 5 ms (as before)\n"
           "  --reads-own-wait  (comparison) ... once that thread has, whether or not the other game threads went on (as 1.3.0)\n"
           "  --cri-unlock-stall-test N[@S][/D] (tests) a thread at priority 0 or below leaving the CRI lock sleeps D ms (3), at\n"
           "                    most every N ms (from S s after a thread first left it)\n"
           "  --no-starve-guard  a game thread at the highest priority may keep the game's CPU for good (as before)\n"
           "  --loose-thread-order Dead or Alive 3 and Xtreme: Windows' boosts may lift a thread over one the game set above\n"
           "                    it (as before; default: the console's order)\n"
           "  --thread-start-own-level a thread starts and ends at the game's priority for it, so a low one can keep the others\n"
           "                    from starting while the game waits for them (as before)\n"
           "  --no-dsound-spin  a game thread sleeps for the sound mixer's lock (as before; default: it waits on its CPU)\n"
           "  --original-load   the engine measures its load with the port's Direct3D time in it (it then sheds\n"
           "                    the shadow and HUD on a slower PC; comparing)\n"
           "  --game-cpu N      run the game threads on logical CPU N (default: the last physical core)\n"
           "  --skip-videos     BLACK only: its 9-second logo video instead of the others (dev: unskippable intro/briefings)\n"
           "  --shot-every N    with --screenshot: every N frames (default 60)\n"
           "  --shot-start S    with --screenshot: start the cadence S seconds after the first frame\n"
           "  --gamma G         extra output gamma after the game's ramp (default 1.0; >1 brighter; F7/F8 adjust live)\n"
           "  --scale K         render at K x the Xbox resolution, any factor 0.5-10 (default 3 = 2880x1440 widescreen)\n"
           "  --resolution R    render size instead of --scale: WxH (e.g. 1920x1080), H (width from the aspect)\n"
           "                    or native (the window's size at start, the screen's with --fullscreen)\n"
           "  --window WxH      window client size (default: largest size of the game's aspect that fits the screen)\n"
           "  --normal-aspect   4:3 like an original Xbox on a standard TV (default: widescreen 16:9)\n"
           "  --fullscreen      start in borderless fullscreen\n"
           "  --fullscreen-res window|screen  fullscreen and borderless at the window size scaled up to the screen\n"
           "                    (the screen's shape within it; the display mode stays), or at the screen's (default)\n"
           "  --fps 30|60       frame rate (default 60; 30 is the original)\n"
           "  --no-reverb       do not mix the room reverb\n"
           "  --reverb-gain K   room reverb level (default 1.0)\n"
           "  --background      (tests) start minimised without focus, audio muted\n"
           "  --scripted-input  (tests) the game reads only scripted presses, not the PC's controllers\n"
           "  --no-callback-tls (comparison) the loader's threads that call the game's code get no TLS block\n"
           "  --copy-check      (diagnosis) the first scaled copies between host textures made both ways and compared\n"
           "  --no-device-hold  (comparison) bound textures, palettes, streams, index buffers and render targets are not\n"
           "                    counted as held by the device, as before\n"
           "  --thread-resume-first (comparison) a new game thread starts before its creation is logged, and on any\n"
           "                    CPU until it moves itself to the game's; over --no-creator-first and the default\n"
           "  --no-creator-first (comparison) a new game thread starts at once, not when its creator first waits\n"
           "                    (as on the console)\n"
           "  --pass-scheduler  (experimental) the game's threads take turns by the console's rules, not Windows' priorities\n"
           "                    (hayabusa.ini pass_scheduler; --no-pass-scheduler: off)\n"
           "  --pass-check      (diagnosis) with it: logs a thread that runs without its turn, and host code under one it interrupts\n"
           "  --pass-game-levels (comparison) with it: the threads keep the levels and the CPU they have without it\n"
           "  --pass-dispatch-held (comparison) with it: a thread that waits at DISPATCH_LEVEL or above keeps the IRQL lock\n"
           "                    meanwhile, as before\n"
           "  --pass-trace      (tests) timings to the log: the delays' overshoot; with --pass-scheduler also each try to stop the\n"
           "                    running thread, the lock's waits, how soon a thread runs once given the pass, the clock's lateness\n"
           "  --stall-test N    (tests) a game thread above priority 0 sleeps 3 ms in the host in a change of its priority, at most every N ms\n"
           "  --close-at-once   (comparison) closing the window ends the game at once, in the middle of a save too\n"
           "  --no-file-attr-mask (comparison) file attributes go to Windows as the game gave them (DOAX's soundtracks: refused)\n"
           "  --thread-yield-after-create (tests) the creator gives up its time right after it lets a new thread go\n"
           "  --offline-net-stub (comparison) online play off: XNetStartup and WSAStartup report no network, not\n"
           "                    the network controller with its cable out\n"
           "  --wav <file>      record the audio output as a WAV file\n"
           "  --rawvideo <file> record the picture as raw BGRX frames from --shot-start for --clip-seconds (default 4)\n"
           "  --frame-hashes <file> a hash of the shown picture at every frame of the run (tests: tools/fingerprint.py)\n"
           "  --hooks-dump <file> what every library function was hooked with, by name (tests: docs/35 5b)\n"
           "  --mouse-sens K    mouse look sensitivity, K x 0.022 degrees per count (default 2.0)\n"
           "  --mouse-invert    mouse forward looks down\n"
           "  --autoaim         the game's auto-aim (the view pulling toward enemies), off by default; --no-autoaim\n"
           "  --fov D           horizontal field of view in play, 50-120 degrees (default 70, the game's; PC SETTINGS > VIDEO)\n"
           "  --language N      the console's language: 1 English (default), 2 Japanese, 3 German, 4 French, 5 Spanish,\n"
           "                    6 Italian, 7 Korean, 8 Chinese, 9 Portuguese (hayabusa.ini language)\n"
           "  --audio M         the console's audio: stereo (default), mono, surround (Dolby Surround: rear matrixed\n"
           "                    into the two channels), ac3 or dts (Dolby Digital / DTS: 5.1 out) (hayabusa.ini audio_mode...)\n"
           "  --no-movie-skip   movies skip only as in the original (default: A / START skip every movie)\n"
           "  --no-sdl-pads     XInput controllers only (default: also DualShock, DualSense, Switch and DirectInput pads)\n"
           "  --music-dir D     the music in folder D (MP3, AAC, FLAC, WAV, WMA; a console's MUSIC folder with its\n"
           "                    ST.DB too) as soundtracks the games can play, besides the saves' own\n"
           "  --music-convert-at S (comparison) its files not in the cache: from S s after the first frame (default 10; 0: at once)\n"
           "  --online-eeprom F --online-hdd F  online play through Insignia with this registered EEPROM and xemu disk\n"
           "                    image (both only read; hayabusa.ini online = 1, online_eeprom, online_hdd); --offline: off\n"
           "  --online-check F  check the online files (hayabusa.ini or the flags above), write what was found to F, exit\n"
           "  --online-import F import the xemu console's accounts the port lacks into the hard disk folder, report to F, exit\n"
           "  --online-new-console F  make a console of the port's own in the hard disk folder (none there yet), report to F\n"
           "  --online-delete-account NAME F  delete the Live account NAME from the port's own console, report to F, exit\n"
           "  --online-dns-mode M  insignia (default): every DNS query to Insignia's; insigniadns: every query to the\n"
           "                    InsigniaDNS at --online-insigniadns IP; console: as the console's settings\n"
           "  --no-pc-menus     no PC SETTINGS pages in the game's Options menu (built at start into cache\\menus\n"
           "                    next to black.exe)\n"
           "  --gain K          output gain after the game's gamma ramp (default 1.0; F5/F6 adjust live)\n"
           "  --no-ramp         ignore the game's gamma ramp (no fades, half brightness: the raw framebuffer)\n"
           "  --no-aa           no anti-aliasing (default: edge-directed post filter)\n"
           "  --vsync           wait for the display's refresh when presenting (hayabusa.ini vsync)\n"
           "  --perfhud         the performance overlay: frame rate, GPU, CPU, memory, disk (hayabusa.ini perfhud)\n"
           "  --aniso N         anisotropic texture filtering 2-16 (hayabusa.ini aniso; 1 = as the game sets)\n"
           "  --no-seamfill     do not fill hairline cracks between geometry pieces (destructible walls)\n"
           "  --perf-at S:D     record performance for D seconds from S seconds after the first frame (perf\\)\n"
           "  --timer-vblank    vblank from a 59.94 Hz timer instead of the display's refresh (default: follow a ~60 Hz display)\n"
           "  --above-normal    the process above ordinary programs while its window is in front (hayabusa.ini above_normal;\n"
           "                    --normal-priority: never, the default)\n"
           "  --force           run an XBE other than the known NTSC-U build\n"
           "  --verbose         print the whole log on the console too (default: startup, errors, exit; all in the log file)\n";
    if (g_console) fputs(kUsage, stdout);
    else if (!g_cfg.background) MessageBoxW(nullptr, widen(kUsage).c_str(), L"BLACK - command-line options", MB_OK);
}

// The program this is (the stub's NGB_GAME, BlackMainFor; games.h StubProgram; BlackMain: 0, any game): the game started
// without one on the command line, what the messages say, the settings' section, the seed and cache folders, and the
// program another game of its disc is started in (kernel/k_misc.cpp relaunch).
const StubProgram *g_stub = nullptr;
bool g_game_from_default; // no game on the command line: found beside the program (launcher.ini, game folders)

// Command-line flags that set a hayabusa.ini setting for this run: each becomes the file's line "key = value", read by the
// same code as the file (settings.cpp kSettings) after it, so the file does not override it and settings_save does not
// write it. value nullptr: the next argument. (docs/33 stage 3: up to then each flag parsed its value its own way, and
// some clamped it differently from hayabusa.ini.) --window, --resolution and --audio, which hayabusa.ini cannot say as one
// line, are below in parse_args.
struct CliSetting {
    const wchar_t *flag;
    const char *key;
    const char *value;
};
const CliSetting kCliSettings[] = {
    {L"--online", "online", "1"}, // the launcher's Register console
    {L"--offline", "online", "0"},
    {L"--online-dns-mode", "online_dns_mode", nullptr}, // insignia / insigniadns / console
    {L"--online-insigniadns", "online_insigniadns", nullptr},
    {L"--online-lan-ip", "online_lan_ip", nullptr},
    {L"--multicore", "multicore", "1"},
    {L"--msaa", "msaa", nullptr},
    {L"--normal-aspect", "widescreen", "0"},
    {L"--aspect", "aspect", nullptr}, // W:H widescreen shape (Ninja Gaiden Black: 16:9, 16:10, 21:9)
    {L"--fullscreen", "fullscreen", "1"}, // this run only: neither hayabusa.ini's mode nor where its Alt+Enter goes is saved
    {L"--windowed", "fullscreen", "0"},
    {L"--fullscreen-res", "fullscreen_res", nullptr},
    {L"--no-reverb", "reverb", "0"},
    {L"--reverb-gain", "reverb_gain", nullptr},
    {L"--compile-budget", "compile_budget", nullptr},
    {L"--keep-refresh", "exclusive_60hz", "0"},
    {L"--present-early", "low_latency_present", nullptr},
    {L"--no-aa", "aa", "0"},
    {L"--no-seamfill", "seamfill", "0"},
    {L"--vsync", "vsync", "1"},
    {L"--perfhud", "perfhud", "1"},
    {L"--aniso", "aniso", nullptr},
    {L"--fps", "fps", nullptr},
    {L"--mouse-sens", "mouse_sens", nullptr},
    {L"--mouse-invert", "mouse_invert", "1"},
    {L"--autoaim", "autoaim", "1"},
    {L"--no-autoaim", "autoaim", "0"},
    {L"--language", "language", nullptr}, // the console's language, 1-9
    {L"--fov", "fov", nullptr},
    {L"--no-movie-skip", "skipanymovie", "0"},
    {L"--timer-vblank", "timer_vblank", "1"},
    {L"--above-normal", "above_normal", "1"}, // the process above ordinary programs while its window is in front
    {L"--normal-priority", "above_normal", "0"},
    {L"--pass-scheduler", "pass_scheduler", "1"}, // the game's threads by the console's rules (kernel/pass.h)
    {L"--no-pass-scheduler", "pass_scheduler", "0"},
    {L"--gamma", "gamma", nullptr},
    {L"--gain", "gain", nullptr},
    {L"--scale", "scale", nullptr},
    {L"--music-dir", "music_dir", nullptr}, // the player's music as the console's soundtracks (audio/soundtrack.h)
    {L"--online-eeprom", "online_eeprom", nullptr}, // Insignia (project/docs/09): these three turn online play on too
    {L"--online-hdd", "online_hdd", nullptr},
    {L"--online-dns", "online_dns", nullptr},
};

bool parse_args()
{
    int argc = 0;
    wchar_t **argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    std::wstring target;
    for (int i = 1; i < argc; i++) g_cfg.args.push_back(argv[i]);
    for (int i = 1; i < argc; i++) {
        std::wstring a = argv[i];
        auto next = [&](std::wstring &out) {
            if (i + 1 >= argc) return false;
            out = argv[++i];
            return true;
        };
        const CliSetting *cs = nullptr;
        for (const CliSetting &c : kCliSettings)
            if (a == c.flag) cs = &c;
        if (cs) {
            std::wstring v;
            if (!cs->value && !next(v)) return false;
            settings_cli_flag(cs->key, cs->value ? std::string(cs->value) : narrow(v));
            if (a == L"--online-eeprom" || a == L"--online-hdd" || a == L"--online-dns") settings_cli_flag("online", "1");
            if (!strcmp(cs->key, "fullscreen")) settings_mark_cli("fullscreen_kind"); // nor where Alt+Enter goes
            if (!strcmp(cs->key, "scale")) settings_mark_cli("render"); // else hayabusa.ini's render replaced it (r287)
            continue;
        }
        if (a == L"--info") g_cfg.info_only = true;
        else if (a == L"--trace") g_cfg.trace = true;
        else if (a == L"--verbose") g_cfg.verbose = true;
        else if (a == L"--log-sounds") g_cfg.log_sounds = true;
        else if (a == L"--hitch-detail") perf::g_detail = true; // tests: where a [hitch] frame's time went (perf.h)
        else if (a == L"--no-tex-pool") g_cfg.tex_pool = false;
        else if (a == L"--texture-budget") {
            std::wstring v;
            if (!next(v)) return false;
            g_cfg.texture_budget_mb = v == L"test" ? -1 : std::max(0, _wtoi(v.c_str()));
        }
        else if (a == L"--target-frames") {
            std::wstring v;
            if (!next(v)) return false;
            g_cfg.target_frames = std::max(0, _wtoi(v.c_str()));
        }
        else if (a == L"--cri-shared-counts") g_cfg.cri_shared_counts = true;
        else if (a == L"--honour-boost-off") g_cfg.honour_boost_off = true;
        else if (a == L"--cri-idle-as-game") g_cfg.cri_idle_lowered = false;
        else if (a == L"--cri-idle-late-test") g_cfg.cri_idle_late_test = true;
        else if (a == L"--reads-as-host") g_cfg.read_after_wait = false;
        else if (a == L"--reads-own-wait") g_cfg.read_after_others = false;
        else if (a == L"--cri-unlock-stall-test") {
            std::wstring v;
            if (!next(v)) return false;
            g_cfg.cri_unlock_stall = _wtoi(v.c_str());
            if (size_t at = v.find(L'@'); at != std::wstring::npos) g_cfg.cri_unlock_stall_from = _wtoi(v.c_str() + at + 1);
            if (size_t ms = v.find(L'/'); ms != std::wstring::npos) g_cfg.cri_unlock_stall_ms = _wtoi(v.c_str() + ms + 1);
        }
        else if (a == L"--no-starve-guard") g_cfg.starve_guard = false;
        else if (a == L"--loose-thread-order") g_cfg.strict_order = false;
        else if (a == L"--thread-start-own-level") g_cfg.thread_start_raised = false;
        else if (a == L"--no-dsound-spin") g_cfg.dsound_spin = false;
        else if (a == L"--ring-discard") g_cfg.ring_rotate = false;
        else if (a == L"--trace-d3d") g_trace_d3d = true;
        else if (a == L"--screenshot") { if (!next(g_cfg.screenshot_dir)) return false; }
        else if (a == L"--watch") {
            std::wstring v;
            if (!next(v) || g_cfg.watch_count >= 4) return false;
            if (!v.empty() && (v.back() == L'r' || v.back() == L'R')) g_cfg.watch_rw |= 1u << g_cfg.watch_count;
            g_cfg.watch[g_cfg.watch_count++] = (uint32_t)wcstoul(v.c_str(), nullptr, 16);
        } else if (a == L"--debug-frame") {
            std::wstring v;
            if (!next(v)) return false;
            g_cfg.debug_frame = (unsigned)_wtoi(v.c_str());
            size_t dash = v.find(L'-');
            if (dash != std::wstring::npos) g_cfg.debug_frame_end = (unsigned)_wtoi(v.c_str() + dash + 1);
        } else if (a == L"--watch-read") {
            std::wstring v;
            if (!next(v)) return false;
            const wchar_t *q = v.c_str();
            if (*q == L'w') { g_cfg.watch_write_only = true; q++; }
            if (*q == L'*') { g_cfg.watch_read_deref = true; q++; }
            wchar_t *end = nullptr;
            g_cfg.watch_read = (uint32_t)wcstoul(q, &end, 16);
            if (end && *end == L'+') g_cfg.watch_read_off = (uint32_t)wcstoul(end + 1, nullptr, 16);
        } else if (a == L"--watch-pad") {
            std::wstring v;
            if (!next(v)) return false;
            g_cfg.watch_pad = (unsigned)_wtoi(v.c_str());
        } else if (a == L"--memdump") {
            if (!next(g_cfg.memdump)) return false;
        } else if (a == L"--press") {
            if (!next(g_cfg.press_script)) return false;
        } else if (a == L"--debug-draws") {
            std::wstring v;
            if (!next(v)) return false;
            g_cfg.debug_draws = (unsigned)_wtoi(v.c_str());
        } else if (a == L"--probe") {
            std::wstring v;
            if (!next(v) || g_cfg.probe_count >= 16) return false;
            g_cfg.probe[g_cfg.probe_count++] = (uint32_t)wcstoul(v.c_str(), nullptr, 16);
        }
        else if (a == L"--strict") g_cfg.strict = true;
        else if (a == L"--scripted-input") g_cfg.scripted_input = true;
        else if (a == L"--online-unplugged") g_cfg.online_unplugged = true; // with the online files: no cable
        else if (a == L"--online-config-out") { if (!next(g_cfg.online_config_out)) return false; }
        else if (a == L"--return-xbe") { if (!next(g_cfg.return_xbe)) return false; }
        else if (a == L"--game-option") {
            std::wstring v;
            if (!next(v) || v.find(L'=') == std::wstring::npos || v[0] == L'=') return false;
            g_cfg.game_options.push_back(v);
        }
        else if (a == L"--online-check") { if (!next(g_cfg.online_check)) return false; }
        else if (a == L"--online-import") { if (!next(g_cfg.online_import)) return false; }
        else if (a == L"--online-new-console") { if (!next(g_cfg.online_new_console)) return false; }
        else if (a == L"--online-delete-account") { if (!next(g_cfg.online_delete_name) || !next(g_cfg.online_delete_out)) return false; }
        else if (a == L"--online-dash-from") { if (!next(g_cfg.online_dash_from) || !next(g_cfg.online_dash_out)) return false; }
        else if (a == L"--set" && i + 1 < argc) settings_cli_set(narrow(argv[++i])); // a hayabusa.ini line, e.g. --set shadowsoft=0 (tests)
        else if (a == L"--game-cpu") {
            std::wstring v;
            if (!next(v)) return false;
            g_cfg.game_cpu = _wtoi(v.c_str());
        }
        else if (a == L"--skip-videos") g_cfg.skip_videos = true;
        else if (a == L"--hud-trace") g_cfg.hud_trace = true;
        else if (a == L"--no-fog") g_cfg.no_fog = true;
        else if (a == L"--host-ffp") g_cfg.host_ffp = true;
        else if (a == L"--ffp-vs") g_cfg.ffp_vs = true; // tests: the generated fixed-function vertex shaders (off by default)
        else if (a == L"--no-draw-warm") g_cfg.draw_warm = false;
        else if (a == L"--log-vsh") g_cfg.log_vsh = true;
        else if (a == L"--no-cpu-tex") g_cfg.cpu_tex = false;
        else if (a == L"--no-saved-volumes") g_cfg.saved_volumes = false;
        else if (a == L"--cpu-tex-verify") g_cfg.cpu_tex_verify = true;
        else if (a == L"--compile-port-shaders") g_cfg.compile_port_shaders = true;
        else if (a == L"--vsh-record") {
            if (!next(g_cfg.vsh_record)) return false;
        }
        else if (a == L"--ffp-vs-check") {
            std::wstring v;
            if (!next(v)) return false;
            g_cfg.ffp_vs_check = (unsigned)_wtoi(v.c_str());
        }
        else if (a == L"--no-rdtsc") g_cfg.no_rdtsc = true;
        else if (a == L"--coverage") {
            if (!next(g_cfg.coverage)) return false;
        }
        else if (a == L"--original-load") g_cfg.original_load = true;
        else if (a == L"--tsc-divisor") {
            std::wstring v;
            if (!next(v)) return false;
            g_cfg.tsc_divisor = (unsigned)_wtoi(v.c_str());
            if (!g_cfg.tsc_divisor) g_cfg.tsc_divisor = 1;
        }
        else if (a == L"--no-ramp") g_cfg.ramp = false;
        else if (a == L"--rescale-at") { if (!next(g_cfg.rescale_at)) return false; }
        else if (a == L"--background") g_cfg.background = true;
        else if (a == L"--no-callback-tls") g_cfg.callback_tls = false;
        else if (a == L"--thread-resume-first") g_cfg.thread_resume_first = true;
        else if (a == L"--no-creator-first") g_cfg.creator_first = false;
        else if (a == L"--pass-check") g_cfg.pass_check = true;
        else if (a == L"--pass-dispatch-held") g_cfg.pass_dispatch_held = true;
        else if (a == L"--pass-game-levels") g_cfg.pass_game_levels = true;
        else if (a == L"--pass-trace") g_cfg.pass_trace = true;
        else if (a == L"--stall-test") {
            std::wstring v;
            if (!next(v)) return false;
            g_cfg.stall_test = _wtoi(v.c_str());
        }
        else if (a == L"--thread-yield-after-create") g_cfg.thread_yield_test = true;
        else if (a == L"--close-at-once") g_cfg.close_at_once = true;
        else if (a == L"--no-file-attr-mask") g_cfg.file_attr_mask = false;
        else if (a == L"--music-convert-at") {
            std::wstring v;
            if (!next(v)) return false;
            g_cfg.music_convert_at = _wtoi(v.c_str());
        }
        else if (a == L"--copy-check") g_cfg.copy_check = true;
        else if (a == L"--no-device-hold") g_cfg.device_hold = false;
        else if (a == L"--offline-net-stub") g_cfg.offline_net_stub = true;
        else if (a == L"--api-count") g_cfg.api_count = true;
        else if (a == L"--trace-fog-ps") g_cfg.trace_fog_ps = true;
        else if (a == L"--wav") { if (!next(g_cfg.wav_path)) return false; }
        else if (a == L"--rawvideo") { if (!next(g_cfg.rawvideo)) return false; }
        else if (a == L"--frame-hashes") { if (!next(g_cfg.frame_hashes)) return false; }
        else if (a == L"--hooks-dump") { if (!next(g_cfg.hooks_dump)) return false; }
        else if (a == L"--clip-seconds") {
            std::wstring v;
            if (!next(v)) return false;
            g_cfg.clip_seconds = (uint32_t)_wtoi(v.c_str());
        }
        else if (a == L"--audio") { // stereo | mono | surround | ac3 | dts: hayabusa.ini's audio_mode, audio_ac3, audio_dts
            std::wstring v;
            if (!next(v)) return false;
            settings_cli_flag("audio_mode", v == L"mono" ? "mono" : v == L"surround" ? "surround" : "stereo");
            settings_cli_flag("audio_ac3", v == L"ac3" ? "1" : "0");
            settings_cli_flag("audio_dts", v == L"dts" ? "1" : "0");
        } else if (a == L"--game-override") {
            if (!next(g_cfg.game_override)) return false;
        } else if (a == L"--dump-settings") {
            if (!next(g_cfg.dump_settings)) return false;
        } else if (a == L"--press-file") {
            if (!next(g_cfg.press_file)) return false;
        } else if (a == L"--virtual-pads") {
            std::wstring v;
            if (!next(v)) return false;
            g_cfg.virtual_pads = std::clamp(_wtoi(v.c_str()), 0, 8);
        }
        else if (a == L"--no-sdl-pads") g_cfg.sdl_pads = false;
        else if (a == L"--no-pc-menus") g_cfg.pc_menus = false;
        else if (a == L"--display-vblank") g_cfg.display_vblank = true;
        else if (a == L"--frame-marker") g_cfg.frame_marker = true;
        else if (a == L"--tear-trace") g_cfg.tear_trace = true;
        else if (a == L"--copy-present") g_cfg.copy_present = true;
        else if (a == L"--no-scanline") g_cfg.no_scanline = true;
        else if (a == L"--tick-phase") {
            std::wstring v;
            if (!next(v)) return false;
            g_cfg.tick_phase_ms = (float)_wtof(v.c_str());
        }
        else if (a == L"--perf-at") {
            if (!next(g_cfg.perf_at)) return false;
        }
        else if (a == L"--resolution") {
            settings_mark_cli("render");
            std::wstring v;
            if (!next(v)) return false;
            if (v == L"native") g_cfg.render_native = true;
            else {
                size_t x = v.find_first_of(L"xX");
                if (x == std::wstring::npos) g_cfg.render_h = _wtoi(v.c_str()); // height only: width from the aspect
                else {
                    g_cfg.render_w = _wtoi(v.c_str());
                    g_cfg.render_h = _wtoi(v.c_str() + x + 1);
                }
                if (g_cfg.render_h < 240 || g_cfg.render_h > 8192) g_cfg.render_w = g_cfg.render_h = 0;
            }
        } else if (a == L"--window") {
            settings_mark_cli("window");
            std::wstring v;
            if (!next(v)) return false;
            g_cfg.window_w = _wtoi(v.c_str());
            size_t x = v.find_first_of(L"xX");
            g_cfg.window_h = x == std::wstring::npos ? 0 : _wtoi(v.c_str() + x + 1); // 0: from the aspect
        } else if (a == L"--shot-every") {
            std::wstring v;
            if (!next(v)) return false;
            g_cfg.shot_every = _wtoi(v.c_str()) > 0 ? (uint32_t)_wtoi(v.c_str()) : 60;
        } else if (a == L"--shot-start") {
            std::wstring v;
            if (!next(v)) return false;
            g_cfg.shot_start = (uint32_t)_wtoi(v.c_str());
        }
        else if (a == L"--force") g_cfg.force = true;
        else if (a == L"--hdd") { if (!next(g_cfg.hdd_dir)) return false; }
        else if (a == L"--cache-dir") { if (!next(g_cfg.cache_dir)) return false; }
        else if (a == L"--log") { if (!next(g_cfg.log_path)) return false; }
        else if (a == L"--launch-data") { if (!next(g_cfg.launch_data)) return false; }
        else if (a == L"--symbols") { if (!next(g_cfg.symbols_path)) return false; }
        else if (a == L"--timeout") {
            std::wstring v;
            if (!next(v)) return false;
            g_cfg.timeout_s = (unsigned)_wtoi(v.c_str());
        } else if (a == L"--help" || a == L"-h" || a == L"/?") return false;
        else if (!a.empty() && a[0] == L'-') return false;
        else {
            target = a;
            g_cfg.xbe_arg = i - 1;
        }
    }
    LocalFree(argv);
    // The port keeps its own files beside the program (the release's folder, with the launcher).
    wchar_t exe[MAX_PATH];
    DWORD n = GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring exe_path(exe, n);
    g_cfg.port_dir = exe_path.substr(0, exe_path.find_last_of(L"\\/"));
    g_cfg.seed_dir = g_cfg.port_dir + L"\\seed\\" + g_stub->seed;
    g_cfg.learned_dir = g_cfg.port_dir + L"\\cache\\" + g_stub->seed;
    // No game given (the program double-clicked rather than started by the launcher, which failed: the user's
    // friend, 2026-10-22): the game the launcher installed (launcher.ini beside the program: the program's key, and hdd
    // for the saves), else the program's own paths beside it (games/<game>/programs.cpp). Another program's game found
    // there is refused at load.
    if (target.empty()) {
        g_game_from_default = true;
        std::wstring ini = g_cfg.port_dir + L"\\launcher.ini";
        wchar_t v[MAX_PATH] = L"";
        const auto absolute = [](const std::wstring &p) {
            return (p.size() > 1 && (p[1] == L':' || p[0] == L'\\')) ? p : g_cfg.port_dir + L"\\" + p;
        };
        GetPrivateProfileStringW(L"launcher", g_stub->ini_key, L"", v, MAX_PATH, ini.c_str());
        // the program's path, or (Dead or Alive) its game's folder, the program's file in it
        const std::wstring installed = v[0] && g_stub->xbe ? absolute(v) + L"\\" + g_stub->xbe : std::wstring(v);
        if (!installed.empty() && GetFileAttributesW(installed.c_str()) != INVALID_FILE_ATTRIBUTES) target = installed;
        if (g_cfg.hdd_dir.empty()) {
            v[0] = 0;
            GetPrivateProfileStringW(L"launcher", L"hdd", g_stub->hdd_default ? g_stub->hdd_default : L"", v, MAX_PATH, ini.c_str());
            if (v[0]) g_cfg.hdd_dir = absolute(v);
        }
        for (size_t i = 0; i < g_stub->path_count && target.empty(); i++)
            if (GetFileAttributesW((g_cfg.port_dir + L"\\" + g_stub->paths[i]).c_str()) != INVALID_FILE_ATTRIBUTES)
                target = g_cfg.port_dir + L"\\" + g_stub->paths[i];
        if (target.empty()) target = g_stub->paths[0];
    }
    // Started from a shortcut or another folder: if a relative game path is not found here, look for it
    // from black.exe's own folder upwards (port -> the folder with game; work\run -> work -> project root) and make
    // that folder current, so relative paths given on the command line (--hdd, --log) and notes\ resolve against it.
    bool relative = !(target.size() >= 2 && (target[1] == L':' || (target[0] == L'\\' && target[1] == L'\\')));
    if (relative && GetFileAttributesW(target.c_str()) == INVALID_FILE_ATTRIBUTES) {
        std::wstring dir = exe_path;
        for (int up = 0; up < 4; up++) {
            size_t cut = dir.find_last_of(L"\\/");
            if (cut == std::wstring::npos) break;
            dir.resize(cut);
            if (GetFileAttributesW((dir + L"\\" + target).c_str()) != INVALID_FILE_ATTRIBUTES) {
                SetCurrentDirectoryW(dir.c_str());
                break;
            }
        }
    }
    DWORD attr = GetFileAttributesW(target.c_str());
    if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY)) target += L"\\default.xbe";
    g_cfg.xbe_path = target;
    size_t slash = target.find_last_of(L"\\/");
    g_cfg.game_dir = slash == std::wstring::npos ? L"." : target.substr(0, slash);
    if (g_cfg.hdd_dir.empty()) g_cfg.hdd_dir = g_cfg.port_dir + L"\\savedata";
    // The cache partitions in the saves' folder's cache_<program's> (one per disc: its games' install is one), however the
    // game was started: by the launcher (--hdd and the game), a shortcut, or another game (relaunch). Until 1.0.1 only a
    // start without a game got it, so every game the launcher started shared the saves' own partitions. --cache-dir wins.
    if (g_cfg.cache_dir.empty() && g_stub->cache) g_cfg.cache_dir = g_cfg.hdd_dir + L"\\cache_" + g_stub->cache;
    if (g_cfg.log_path.empty()) g_cfg.log_path = g_cfg.port_dir + L"\\" + kLogFile;
    settings_load(g_stub->ini_section); // hayabusa.ini in the port folder, this game's section; flags given above keep their values
    if (g_cfg.symbols_path.empty() && GetFileAttributesW(L"notes\\functions.csv") != INVALID_FILE_ATTRIBUTES)
        g_cfg.symbols_path = L"notes\\functions.csv";
    return true;
}

// --multicore (the launcher's automatic CPU cores): the game threads are not pinned, but on a hybrid CPU they stay on the
// performance cores (the efficiency cores took the game thread 8.5 ms a frame against 6.2: see pin_to_one_cpu). Host
// threads are left free. Nothing changes on a CPU whose cores are all of one kind.
void limit_to_performance_cores()
{
    DWORD_PTR proc = 0, sys = 0;
    GetProcessAffinityMask(GetCurrentProcess(), &proc, &sys);
    DWORD len = 0;
    GetLogicalProcessorInformationEx(RelationProcessorCore, nullptr, &len);
    std::vector<uint8_t> buf(len);
    std::vector<std::pair<DWORD_PTR, int>> all;
    int best = -1, worst = 1 << 30;
    if (len && GetLogicalProcessorInformationEx(RelationProcessorCore, (SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX *)buf.data(), &len)) {
        for (DWORD at = 0; at < len;) {
            auto *r = (SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX *)(buf.data() + at);
            if (r->Relationship == RelationProcessorCore && r->Processor.GroupCount && r->Processor.GroupMask[0].Group == 0 &&
                (r->Processor.GroupMask[0].Mask & proc)) {
                int cls = r->Processor.EfficiencyClass;
                all.push_back({(DWORD_PTR)(r->Processor.GroupMask[0].Mask & proc), cls});
                best = std::max(best, cls);
                worst = std::min(worst, cls);
            }
            at += r->Size;
        }
    }
    DWORD_PTR mask = 0;
    for (auto &c : all)
        if (c.second == best) mask |= c.first;
    if (best <= worst || !mask || mask == proc) {
        logf("cpu: game threads not pinned: Windows spreads them over all the cores (hayabusa.ini multicore = 1, the launcher's "
             "automatic CPU cores; experimental)");
        return;
    }
    g_game_threads_mask = mask;
    SetThreadAffinityMask(GetCurrentThread(), mask);
    logf("cpu: game threads not pinned to one CPU: Windows spreads them over the performance cores, mask 0x%lx of 0x%lx "
         "(hayabusa.ini multicore = 1, the launcher's automatic CPU cores; experimental); host threads use any core",
         (unsigned long)mask, (unsigned long)proc);
}

// Threads that run game code share one CPU like the single-core Xbox (XAPI/DSound code assumes it); every
// Xbox thread takes this mask in xthread_bind. Host threads (audio mixer and XAudio2, the graphics driver,
// the window) stay free to use the other CPUs, so the game keeping its core busy at 60 fps does not starve
// the sound.
void pin_to_one_cpu()
{
    DWORD_PTR proc = 0, sys = 0;
    GetProcessAffinityMask(GetCurrentProcess(), &proc, &sys);
    // Physical cores (logical CPU masks); hyperthreads of one core share it. Only the fastest kind of core on a hybrid
    // CPU (the highest EfficiencyClass): on Intel's 12th generation and later "the last core" is an efficiency core,
    // and the game thread there took 8.5 ms a frame against 6.2 ms on a performance core (i5-12500H, chapter 1:
    // r655 / r662). On other CPUs every core has the same class and the choice is as before.
    std::vector<DWORD_PTR> cores;
    int best_class = -1;
    {
        DWORD len = 0;
        GetLogicalProcessorInformationEx(RelationProcessorCore, nullptr, &len);
        std::vector<uint8_t> buf(len);
        std::vector<std::pair<DWORD_PTR, int>> all;
        if (len && GetLogicalProcessorInformationEx(RelationProcessorCore, (SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX *)buf.data(), &len)) {
            for (DWORD at = 0; at < len;) {
                auto *r = (SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX *)(buf.data() + at);
                if (r->Relationship == RelationProcessorCore && r->Processor.GroupCount && r->Processor.GroupMask[0].Group == 0 &&
                    (r->Processor.GroupMask[0].Mask & proc)) {
                    int cls = r->Processor.EfficiencyClass;
                    all.push_back({(DWORD_PTR)(r->Processor.GroupMask[0].Mask & proc), cls});
                    best_class = std::max(best_class, cls);
                }
                at += r->Size;
            }
        }
        for (auto &c : all)
            if (c.second == best_class) cores.push_back(c.first);
    }
    if (cores.empty()) { // the older call (no core classes)
        DWORD len = 0;
        GetLogicalProcessorInformation(nullptr, &len);
        std::vector<SYSTEM_LOGICAL_PROCESSOR_INFORMATION> info(len / sizeof(SYSTEM_LOGICAL_PROCESSOR_INFORMATION) + 1);
        if (len && GetLogicalProcessorInformation(info.data(), &len))
            for (DWORD i = 0; i < len / sizeof(SYSTEM_LOGICAL_PROCESSOR_INFORMATION); i++)
                if (info[i].Relationship == RelationProcessorCore && (info[i].ProcessorMask & proc)) cores.push_back(info[i].ProcessorMask & proc);
    }
    DWORD_PTR one = 0, core = 0;
    if (g_cfg.game_cpu >= 0 && g_cfg.game_cpu < (int)(8 * sizeof(DWORD_PTR)) && (proc & ((DWORD_PTR)1 << g_cfg.game_cpu))) {
        one = (DWORD_PTR)1 << g_cfg.game_cpu;
        for (DWORD_PTR c : cores)
            if (c & one) core = c;
    } else if (cores.size() > 1) { // the last core: CPU 0 takes most interrupts and is where Windows puts work first
        core = cores.back();
        one = core & (~core + 1);
    }
    if (!one) one = proc & (~proc + 1); // lowest available CPU
    if (!one) return;
    g_game_cpu = one;
    SetThreadAffinityMask(GetCurrentThread(), one);
    // Keep the core's other hyperthread free: threads created from now on (driver, audio) use the other cores.
    DWORD_PTR sibling = core & ~one;
    if (sibling && (proc & ~core)) SetProcessAffinityMask(GetCurrentProcess(), proc & ~sibling);
    logf("cpu: game threads pinned to CPU mask 0x%lx like the single-core Xbox%s%s; host threads use the others; --game-cpu N to "
         "choose, --multicore to disable", (unsigned long)one, sibling && (proc & ~core) ? " (its hyperthread sibling left idle)" : "",
         best_class > 0 ? " (a performance core of this hybrid CPU)" : "");
}

} // namespace

void request_exit(int code, const char *why)
{
    int expected = -1;
    if (g_exit_code.compare_exchange_strong(expected, code)) logc("exit requested: %s (code %d)", why, code);
    if (g_exit_event) SetEvent(g_exit_event);
}

bool exit_requested() { return g_exit_code.load() >= 0; }

const StubProgram *this_program() { return g_stub; } // games.h

namespace {
// Proton/Wine can leave the last thread stuck on the way out (a D3D or audio thread in a driver call), so the
// process would stay alive after EXIT GAME. Once the exit is asked for, give the normal path a few seconds and
// then terminate from this thread as well. On Windows the normal path is already gone before this runs.
DWORD WINAPI exit_watchdog(void *)
{
    WaitForSingleObject(g_exit_event, INFINITE);
    Sleep(3000);
    TerminateProcess(GetCurrentProcess(), (UINT)g_exit_code.load());
    return 0;
}
} // namespace

namespace {

bool g_image_mapped; // once true, black.exe's code is gone and BlackMain must not return

// The graphics card: the dedicated one where there is one, else the integrated one (the user, 2026-10-22). That is
// Windows' per-program "high performance" preference (HKCU\Software\Microsoft\DirectX\UserGpuPreferences, a value
// named by the program's path, "GpuPreference=2;"), which Direct3D 9 follows here: 82 runs logged the RTX 3060 with
// it, 185 the Iris Xe without (run\*\hayabusa.log, 2026-10-17..22). Written only when nothing is set for this program, so
// a choice made in Windows' graphics settings stays.
void prefer_dedicated_gpu()
{
    wchar_t exe[MAX_PATH];
    if (!GetModuleFileNameW(nullptr, exe, MAX_PATH)) return;
    HKEY k;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\DirectX\\UserGpuPreferences", 0, nullptr, 0,
                        KEY_QUERY_VALUE | KEY_SET_VALUE, nullptr, &k, nullptr) != ERROR_SUCCESS)
        return;
    wchar_t cur[64] = L"";
    DWORD type = 0, size = sizeof cur - sizeof(wchar_t);
    LONG q = RegQueryValueExW(k, exe, nullptr, &type, (BYTE *)cur, &size);
    if (q == ERROR_FILE_NOT_FOUND) {
        static const wchar_t v[] = L"GpuPreference=2;";
        LONG r = RegSetValueExW(k, exe, 0, REG_SZ, (const BYTE *)v, sizeof v);
        logf("gpu: no Windows graphics preference for this program; set to high performance (%s)", r == ERROR_SUCCESS ? "ok" : "failed");
    } else {
        logf("gpu: Windows graphics preference for this program kept: %s", q == ERROR_SUCCESS ? narrow(cur).c_str() : "(unreadable)");
    }
    RegCloseKey(k);
}

// Setup errors a player can fix (no game files, another build): started by a double-click, the console closes with
// the process, so they also get a message box.
void startup_error(const std::string &text) { error_box(text); }

} // namespace

// Whether the system has a font with Chinese characters (a GB2312 font). Wine on Linux often has none, and a message
// box's Chinese then shows as boxes (2026-11-18).
static bool has_chinese_font()
{
    LOGFONTW lf = {};
    lf.lfCharSet = GB2312_CHARSET;
    bool found = false;
    HDC dc = GetDC(nullptr);
    EnumFontFamiliesExW(dc, &lf, [](const LOGFONTW *, const TEXTMETRICW *, DWORD, LPARAM p) -> int {
        *(bool *)p = true;
        return 0;
    }, (LPARAM)&found, 0);
    ReleaseDC(nullptr, dc);
    return found;
}

void error_box(const std::string &text)
{
    logc("%s", text.c_str());
    if (g_cfg.background) return;
    std::wstring w = widen(text);
    if (!has_chinese_font()) { // keep the lines without Chinese (the English part), and no leading / trailing "---"
        std::wstring out, line;
        auto chinese = [](const std::wstring &s) {
            for (wchar_t c : s)
                if ((c >= 0x3000 && c <= 0x9FFF) || (c >= 0xFF00 && c <= 0xFFEF)) return true;
            return false;
        };
        for (size_t i = 0; i <= w.size(); i++) {
            if (i < w.size() && w[i] != L'\n') {
                line += w[i];
                continue;
            }
            if (!chinese(line)) out += line + L"\n";
            line.clear();
        }
        while (!out.empty() && (out[0] == L'\n' || !out.compare(0, 4, L"---\n"))) out.erase(0, out[0] == L'\n' ? 1 : 4);
        for (;;) {
            if (!out.empty() && out.back() == L'\n') out.pop_back();
            else if (out.size() >= 3 && !out.compare(out.size() - 3, 3, L"---")) out.resize(out.size() - 3);
            else break;
        }
        w = out;
    }
    std::wstring title = L"XBOX OG NINJA x DOA";
    if (const StubProgram *p = this_program())
        if (p->exe) title = widen(std::string(p->exe).substr(0, std::string(p->exe).rfind('.'))); // the game's own name
    // The game ends after it: its window goes first, or the message would lie behind it, unseen in fullscreen
    if (HWND game = host3d::window()) ShowWindowAsync(game, SW_HIDE);
    MessageBoxW(nullptr, w.c_str(), title.c_str(), MB_OK | MB_ICONERROR | MB_TOPMOST | MB_SETFOREGROUND);
}

bool player_chinese()
{
    static const bool zh = [] {
        wchar_t v[8] = L"";
        GetPrivateProfileStringW(L"launcher", L"lang", L"", v, 8, (g_cfg.port_dir + L"\\launcher.ini").c_str());
        return (v[0] ? wcscmp(v, L"en") != 0 : PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_CHINESE) && has_chinese_font();
    }();
    return zh;
}

namespace {

int run(void *reserve, unsigned reserve_size)
{
    if (!parse_args()) {
        usage();
        return 2;
    }
    if (!g_cfg.dump_settings.empty()) {
        settings_dump(g_cfg.dump_settings);
        return 0;
    }
    if (g_cfg.info_only) {
        std::string err;
        if (!g_xbe.load(g_cfg.xbe_path, err)) {
            fprintf(stderr, "%s: %s\n", narrow(g_cfg.xbe_path).c_str(), err.c_str());
            return 1;
        }
        printf("File            %s\n", narrow(g_cfg.xbe_path).c_str());
        g_xbe.print_info(&kernel_export_name);
        return 0;
    }
    if (!g_cfg.online_check.empty()) return online_check(g_cfg.online_check) ? 0 : 1; // the launcher's 联网 page
    if (!g_cfg.online_import.empty()) return online_import(g_cfg.online_import) ? 0 : 1; // its import from xemu
    if (!g_cfg.online_new_console.empty()) return online_new_console(g_cfg.online_new_console) ? 0 : 1; // its new console
    if (!g_cfg.online_delete_out.empty()) return online_delete_account(g_cfg.online_delete_out, g_cfg.online_delete_name) ? 0 : 1;
    if (!g_cfg.online_dash_from.empty()) return online_dash_from(g_cfg.online_dash_from, g_cfg.online_dash_out) ? 0 : 1;

    log_init(g_cfg.log_path);
    g_exit_event = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (g_exit_event) CloseHandle(CreateThread(nullptr, 0, exit_watchdog, nullptr, 0, nullptr));
    logc("BLACK loader " BLACK_VERSION " (hayabusa) - XBE %s, hdd %s, log %s%s%s", narrow(g_cfg.xbe_path).c_str(), narrow(g_cfg.hdd_dir).c_str(),
         narrow(g_cfg.log_path).c_str(), g_cfg.trace ? ", trace" : "", g_cfg.strict ? ", strict" : "");
    logf("address-space stub: reserve %p + 0x%x", reserve, reserve_size);
    // Which program this is and what it took from that (games/<game>/programs.cpp): a game another one started
    // (XLaunchNewImage, kernel/k_misc.cpp relaunch) can be checked to run under its own
    logf("program: %s (game %d), settings [%s], seed %ls, cache partitions in %ls", g_stub->exe ? g_stub->exe : "the program for any game", g_stub->id, g_stub->ini_section,
         g_stub->seed, g_cfg.cache_dir.empty() ? L"the saves' folder" : g_cfg.cache_dir.c_str());
    // What hayabusa.ini (the launcher's pages) and the command line set, as read: the launcher's choices can be checked here
    logf("settings: render %s, scale %.2f, aa %d, seamfill %d, effectsnative %d, shadow %d, vsync %d, perfhud %d, aniso %d, widescreen %d, fullscreen %d, "
         "fullscreen_kind %d, window %dx%d, fullscreen_res %s, gain %.2f, gamma %.2f, shadowsoft %d, msaa %d, low_latency_present %d, exclusive_60hz %d, "
         "timer_vblank %d, move_flash %d, above_normal %d, pass_scheduler %d",
         g_cfg.render_native ? "native" : g_cfg.render_h ? std::to_string(g_cfg.render_h).c_str() : "scale", g_cfg.scale,
         g_cfg.aa, g_cfg.seam_fill, g_cfg.effects_native, g_cfg.shadow_scale, g_cfg.vsync, g_cfg.perfhud, g_cfg.aniso, g_cfg.widescreen,
         (int)g_cfg.display, (int)g_cfg.next_fullscreen,
         g_cfg.window_w, g_cfg.window_h, g_cfg.fs_window_res ? "window" : "screen", g_cfg.gain, g_cfg.gamma, g_cfg.shadow_pcf, g_cfg.msaa,
         g_cfg.present_early ? 1 : 0, g_cfg.fullscreen_60hz ? 1 : 0, g_cfg.timer_vblank ? 1 : 0, g_cfg.move_flash ? 1 : 0, g_cfg.above_normal ? 1 : 0,
         g_cfg.pass_scheduler ? 1 : 0);

    std::string err;
    if (!g_xbe.load(g_cfg.xbe_path, err)) {
        wchar_t full[MAX_PATH];
        if (!GetFullPathNameW(g_cfg.xbe_path.c_str(), MAX_PATH, full, nullptr)) wcscpy_s(full, g_cfg.xbe_path.c_str());
        // nothing found beside the program: name the place it looked, the program's folder (the relative default was
        // resolved against the current folder, which a shortcut or a command prompt may have set elsewhere)
        const bool relative = !(g_cfg.xbe_path.size() >= 2 && (g_cfg.xbe_path[1] == L':' || g_cfg.xbe_path[0] == L'\\'));
        if (g_game_from_default && relative) wcscpy_s(full, (g_cfg.port_dir + L"\\" + g_cfg.xbe_path).c_str());
        startup_error(g_stub->not_found(narrow(full), err));
        return 1;
    }
    // Found beside the program but another program's game (a 2004 install in Black's folder, say): name the right program
    // rather than run a game this one is not named for. A game given on the command line runs as given.
    const StubProgram *owner = stub_program_for_title(g_xbe.title_id);
    if (g_stub->title_id && owner && owner != g_stub) {
        if (g_game_from_default) {
            wchar_t full[MAX_PATH];
            if (!GetFullPathNameW(g_cfg.xbe_path.c_str(), MAX_PATH, full, nullptr)) wcscpy_s(full, g_cfg.xbe_path.c_str());
            startup_error(g_stub->wrong_game(narrow(full)));
            return 1;
        }
        logf("program: %s runs the other game, given on the command line", g_stub->exe);
    }
    std::string title = narrow(g_xbe.title);
    logf("xbe: '%s' title id %08X, base 0x%08x size 0x%x entry 0x%08x, %zu sections, %zu kernel imports", title.c_str(),
         g_xbe.title_id, g_xbe.base, g_xbe.size_of_image, g_xbe.entry, g_xbe.sections.size(), g_xbe.kernel_imports().size());
    size_t xiso_bytes = 0;
    std::string hash = xbe_sha256(g_xbe.data, &xiso_bytes); // the build, extract-xiso's changed byte or not (xbe_identity.h)
    // A title update on the hard disk runs instead of the disc's program, as on the console (title_update.h). Ninja Gaiden
    // 2004: the US disc 1.02.04's default.xbe and downloader.xbe by update 1.06.04's, the European disc 1.10.05's by its
    // update 1.14.05's. The update comes from Xbox Live or the Hurricane Packs' installer; without it the disc's own
    // program runs, and Xbox Live (Insignia) turns the disc's downloader away with "update required" (r755). The disc
    // stays D: either way.
    {
        TitleUpdate tu = title_update_for(g_xbe, g_cfg.xbe_path);
        const BuildProfile *as = build_profile_for(hash.c_str());
        if (tu.runs) {
            logf("xbe: %s %08x; the title update on the hard disk runs instead (%08x, %s)", as->name, g_xbe.version,
                 tu.xbe.version, narrow(tu.path).c_str());
            g_xbe = std::move(tu.xbe);
            g_cfg.xbe_path = tu.path;
            hash = tu.sha256;
            xiso_bytes = 0; // the hard disk's program, not the image's
        } else if (!tu.path.empty()) {
            logf("xbe: %s %08x runs: the hard disk's %s is %s", as->name, g_xbe.version, narrow(tu.path).c_str(), tu.why.c_str());
        }
    }
    const BuildProfile *profile = build_profile_for(hash.c_str());
    bool known_build = profile != nullptr;
    g_cfg.known_build = known_build;
    g_cfg.profile = profile;
    logc("xbe: sha256 %s (%s)%s", hash.c_str(), profile ? profile->name : "UNKNOWN build",
         xiso_bytes ? ", from an extract-xiso image (its changed start-up byte put back for the check)" : "");
    if (!known_build && !g_cfg.force) {
        std::string known;
        for (const auto &k : known_xbes()) known += std::string("\n  ") + k.profile->name + ": " + k.sha256;
        startup_error("This default.xbe is not a build the port supports (its SHA-256 is " + hash + "). Supported:" + known +
                      "\nThe port's address tables are for those builds only; --force tries anyway.");
        return 1;
    }
    if (profile && profile->title_id != g_xbe.title_id)
        logf("warning: profile %s expects title id %08X, the XBE says %08X", profile->name, profile->title_id, g_xbe.title_id);

    if (!g_cfg.symbols_path.empty()) symbols_load(g_cfg.symbols_path);
    if (!g_cfg.multicore) pin_to_one_cpu();
    else limit_to_performance_cores();
    if (!kmem_init()) return 1;
    if (!xthread_init_slots()) return 1;
    prefer_dedicated_gpu();
    host3d::load_program_icons(); // the program's resources are gone once the XBE is mapped over its image
    g_image_mapped = true; // set before mapping: a partial copy also destroys the stub
    if (!image_map(g_xbe)) return 1;
    int patched = patch_fs_accesses(g_xbe);
    if (profile && patched != profile->fs_patch_count)
        logf("warning: expected %d fs patches for this build, made %d", profile->fs_patch_count, patched);
    if (g_cfg.pass_scheduler && handles::start() && !pass::start()) handles::stop(); // before the first thunk and the first thread
    if (!kernel_resolve_thunks(g_xbe)) return 1;
    if (!kfile_init()) return 1;
    online_init(); // before the hooks: online play keeps the game's own XNetStartup (d3d/dispatch.cpp)
    // online play off: the NIC with its cable out, as a console without one (net/nvnet.cpp), before the hooks too
    if (!online_enabled() && (running_unknown() || !g_cfg.offline_net_stub)) nvnet_install_unplugged();
    // Ninja Gaiden 2004's title updater draws with the dashboard's fonts (C:\fonts): from the registered xemu disk, once;
    // and it patches the disc's programs as they were signed (net/dashfonts.h)
    if (running_program(Program::Updater)) {
        dash_fonts_ensure(g_cfg.online_hdd, host_full_path(g_cfg.hdd_dir) + L"\\Partition2");
        updater_signed_sources(host_full_path(g_cfg.game_dir), g_cfg.port_dir + L"\\cache\\ng04_signed");
    }
    sign_title_content(g_xbe.title_id); // after online_init: XboxHDKey is the EEPROM's with online play
    install_crash_handlers();
    install_probes();
    install_coverage();
    if (profile && !xd3d::install_d3d_hooks(*profile)) return 1;
    if (profile && !install_fiber_switch(*profile)) return 1;
    if (profile && !install_cri_lock(*profile)) return 1;
    if (const XbeSection *text = g_xbe.section_named(".text")) install_cri_idle(text->vaddr, text->vsize);
    if (profile && !g_cfg.no_rdtsc && !install_rdtsc_emulation(*profile)) return 1;
    // The game's own patches and hooks, by the game whose build this is (games/games.cpp); Ⓐ in the Live boxes opens the
    // port's Xbox Live dashboard when it can run (dashboard.cpp), else the game cancels them as Ⓑ
    const bool live_dash = !running_unknown() && !running_program(Program::Dashboard) && dashboard_available();
    if (profile) {
        const XbeSection *text = g_xbe.section_named(".text");
        install_game({*profile, text ? text->vaddr : 0, text ? text->vsize : 0, live_dash});
    }
    // the player's music: only for a game that lists soundtracks (music_dir is every game's setting, chosen in one)
    if (g_game_hooks.soundtracks) soundtrack::start(host_full_path(g_cfg.hdd_dir));
    else if (!g_cfg.music_dir.empty()) logf("[soundtrack] a music folder is set; this game does not list soundtracks: not used");
    if (!g_game_hooks.other_shapes) g_cfg.aspect_w = 16, g_cfg.aspect_h = 9; // its game shows 16:9 only
    if (live_dash) logf("live boxes: Ⓐ on their dashboard choices opens the port's Xbox Live dashboard (dashboard.cpp)");
    // A program the port does not know drives the hardware itself: the display, USB (the NIC: above)
    nvnet_install_trap(); // the NIC's registers (net/nvnet.cpp), after every other exception handler
    nv2a_display_install(); // (nv2a_display.cpp: only for a program without a profile)
    usb_ohci_install();     // ... and USB, with an Xbox controller on it (usb_ohci.cpp)
    if (running_unknown()) g_cfg.fps = 30;
    if (!kdpc_init()) {
        logf("could not start the kernel DPC/timer thread");
        return 1;
    }
    if (!pass::on()) starve_guard_start(); // with the pass scheduler the thread that has the CPU is the one that should

    xk::set_image_file_name(g_cfg.xbe_path, g_cfg.game_dir);
    if (!g_cfg.launch_data.empty()) xk::load_launch_data(g_cfg.launch_data);
    logf("starting XBE entry point 0x%08x", g_xbe.entry);
    HANDLE boot = nullptr;
    if (!NT_OK(kthread_create(&boot, nullptr, g_xbe.stack_commit, 0, g_xbe.entry, 0, 0, false, "boot", true))) {
        logf("could not create the boot thread");
        return 1;
    }

    DWORD wait = g_cfg.timeout_s ? g_cfg.timeout_s * 1000 : INFINITE;
    if (WaitForSingleObject(g_exit_event, wait) == WAIT_TIMEOUT) {
        // the threads first: once the exit is asked for, the exit watchdog ends the process 3 s later, and a dump after it
        // was cut short (a DOAX run that stood still: 4 of its 10 threads logged). On a thread of its own, waited for
        // 10 s at most: a dump that stands still itself (the log's lock held by a thread that stood still) ends the
        // process here, with the timeout's code, as nothing more can be logged.
        auto dump_all = [](void *) -> DWORD {
            logf("timeout: the game's threads, as they stand");
            pass::dump();
            dump_threads();
            return 0;
        };
        if (HANDLE dump = CreateThread(nullptr, 0, dump_all, nullptr, 0, nullptr)) {
            const bool dumped = WaitForSingleObject(dump, 10000) == WAIT_OBJECT_0;
            CloseHandle(dump);
            if (!dumped) TerminateProcess(GetCurrentProcess(), 5);
        } else {
            dump_all(nullptr);
        }
        request_exit(5, "timeout");
    }
    upnp_close(1500); // the router's forwarding of this run taken away (net/upnp.cpp); the watchdog ends us at 3 s
    return g_exit_code.load();
}

} // namespace

extern "C" __declspec(dllexport) int __cdecl BlackMain(void *reserve, unsigned reserve_size);

void make_learned_dir()
{
    CreateDirectoryW((g_cfg.port_dir + L"\\cache").c_str(), nullptr);
    CreateDirectoryW(g_cfg.learned_dir.c_str(), nullptr);
}

// The stubs of Ninja Gaiden Black.exe (game 1) and Ninja Gaiden.exe (game 2): which game a start without one is for.
extern "C" __declspec(dllexport) int __cdecl BlackMainFor(void *reserve, unsigned reserve_size, int game)
{
    g_stub = stub_program(game);
    return BlackMain(reserve, reserve_size);
}

extern "C" __declspec(dllexport) int __cdecl BlackMain(void *reserve, unsigned reserve_size)
{
    if (!g_stub) g_stub = stub_program(0); // started as BlackMain, or a stub's game not known: any game
    g_console = console_init();
    int code = run(reserve, reserve_size);
    if (!g_image_mapped) return code; // --info, bad arguments, or failure before the stub was overwritten
    logc("exiting with code %d", code);
    // The caller's code has been replaced by the XBE, and game threads may hold locks: terminate here.
    // logc above already flushed stdout and the log. If a write to a pipe Proton stopped reading ever blocks, it blocks
    // there; the exit watchdog ends the process 3 s after the exit was asked for.
    TerminateProcess(GetCurrentProcess(), (UINT)code);
    for (;;) Sleep(INFINITE);
}
