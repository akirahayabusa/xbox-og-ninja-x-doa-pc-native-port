// Shared declarations for hayabusa.dll: config, logging, shutdown, symbols.
#pragma once

#include <windows.h>

#include <atomic>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

typedef LONG NTSTATUS;

// NTSTATUS values used by the HLE kernel (Xbox uses the NT values).
constexpr NTSTATUS XSTATUS_SUCCESS = 0x00000000;
constexpr NTSTATUS XSTATUS_ALERTED = 0x00000101;
constexpr NTSTATUS XSTATUS_TIMEOUT = 0x00000102;
constexpr NTSTATUS XSTATUS_PENDING = 0x00000103;
constexpr NTSTATUS XSTATUS_USER_APC = 0x000000C0;
constexpr NTSTATUS XSTATUS_NO_MORE_FILES = (NTSTATUS)0x80000006;
constexpr NTSTATUS XSTATUS_UNSUCCESSFUL = (NTSTATUS)0xC0000001;
constexpr NTSTATUS XSTATUS_NOT_IMPLEMENTED = (NTSTATUS)0xC0000002;
constexpr NTSTATUS XSTATUS_INVALID_HANDLE = (NTSTATUS)0xC0000008;
constexpr NTSTATUS XSTATUS_INVALID_PARAMETER = (NTSTATUS)0xC000000D;
constexpr NTSTATUS XSTATUS_NO_MEMORY = (NTSTATUS)0xC0000017;
constexpr NTSTATUS XSTATUS_ACCESS_DENIED = (NTSTATUS)0xC0000022;
constexpr NTSTATUS XSTATUS_BUFFER_TOO_SMALL = (NTSTATUS)0xC0000023;
constexpr NTSTATUS XSTATUS_OBJECT_TYPE_MISMATCH = (NTSTATUS)0xC0000024;
constexpr NTSTATUS XSTATUS_OBJECT_NAME_INVALID = (NTSTATUS)0xC0000033;
constexpr NTSTATUS XSTATUS_OBJECT_NAME_NOT_FOUND = (NTSTATUS)0xC0000034;
constexpr NTSTATUS XSTATUS_OBJECT_NAME_COLLISION = (NTSTATUS)0xC0000035;
constexpr NTSTATUS XSTATUS_OBJECT_PATH_NOT_FOUND = (NTSTATUS)0xC000003A;
constexpr NTSTATUS XSTATUS_NOT_SUPPORTED = (NTSTATUS)0xC00000BB;
constexpr NTSTATUS XSTATUS_INVALID_DEVICE_REQUEST = (NTSTATUS)0xC0000010;

#define NT_OK(s) ((NTSTATUS)(s) >= 0)

// The game window's display mode; the numbers are hayabusa.ini fullscreen's (0 window, 1 borderless, 2 exclusive)
enum class DisplayMode : uint8_t { Window = 0, Borderless = 1, Fullscreen = 2 };

struct BuildProfile; // build_profile.h: per-build facts (hash, fs patch count, initializer tables, hooked sections)

struct Config {
    const BuildProfile *profile = nullptr; // the build default.xbe matched (main.cpp); nullptr with --force on an unknown build
    std::wstring xbe_path;     // game\default.xbe
    std::wstring game_dir;     // directory holding default.xbe = \Device\CdRom0
    std::wstring port_dir;     // black.exe's folder: the port's own files (savedata, hayabusa.ini, hayabusa.log, cache, perf)
    std::wstring hdd_dir;      // host folder backing \Device\Harddisk0\PartitionN (default port_dir\savedata)
    std::wstring cache_dir;    // --cache-dir D: the hard disk's cache partitions (3-5) and partition table there instead: games
                               // that keep files of the same names in them can share the saves (games.h StubProgram::cache)
    std::wstring seed_dir;     // port_dir\seed\<StubProgram::seed>: the package's files made ahead for this game (shaders,
                               // draw states, texture pool, vertex programs); a folder that is not there: none
    std::wstring learned_dir;  // port_dir\cache\<StubProgram::seed>: what this game's runs learned beyond its seed
    std::wstring log_path;     // default port_dir\hayabusa.log
    std::wstring launch_data;  // --launch-data FILE: the 4 KB XLAUNCH_DATA_PAGE the previous XBE left (XLaunchNewImage)
    std::vector<std::wstring> args; // the command line as given (without the program), for relaunching another XBE
    int xbe_arg = -1;               // index in args of the XBE path, -1 = none given
    std::wstring symbols_path; // optional functions.csv for crash reports
    std::wstring screenshot_dir; // --screenshot: PNG frames go here
    bool trace = false;        // log every kernel call, not just the first of each kind
    bool verbose = false;      // --verbose: the whole log on the console too (default: only logc lines)
    bool log_sounds = false;   // --log-sounds: log every sound buffer Play (default: the first 60)
    bool tex_pool = true;      // --no-tex-pool: no textures made ahead (d3d/texture.cpp texture pool; comparisons, a way out)
    int texture_budget_mb = 256; // --texture-budget MB: host copies of textures kept before unused ones go (d3d/texture.cpp).
                                 // 0: all stay, as before 1.3.2. "test", here -1: none, half a second after their last use
    int target_frames = 3600; // --target-frames N: a render target not used for N frames goes once the game has written over all of
                              // its memory (d3d/device.cpp drop_targets). 0: all stay, as before 1.3.2
    bool cri_shared_counts = false; // --cri-shared-counts: the CRI lock's count wrappers as the game has them (kernel/cri_lock.cpp)
    bool honour_boost_off = false; // --honour-boost-off: a game's KeSetDisableBoostThread is done on the host too (kernel/k_thread.cpp)
    bool cri_idle_late_test = false; // --cri-idle-late-test (tests): that raise forced once (kernel/cri_lock.cpp)
    int cri_unlock_stall = 0;     // --cri-unlock-stall-test N (tests): leaving the CRI lock, a thread at 0 or below sleeps 3 ms
                                  // in the host, at most every N ms (kernel/cri_lock.cpp)
    int cri_unlock_stall_from = 0; // ... from this many seconds after a thread first left it
    int cri_unlock_stall_ms = 3;   // ... for this long
    bool read_after_wait = true;  // --reads-as-host (comparison): a read's end is told when Windows has it, not after its
                                  // thread waited (kernel/k_file.cpp, docs/50)
    bool read_after_others = true; // --reads-own-wait (comparison): ... nor after the other threads that were ready went on
    bool cri_idle_lowered = true; // --cri-idle-as-game: the CRI idle thread keeps a priority given too late (kernel/cri_lock.cpp)
    bool starve_guard = true; // --no-starve-guard: kernel/starve_guard.cpp
    bool strict_order = true; // --loose-thread-order: a boosted game thread may outrank a higher one, where the game relies on
                              // the order (strict_thread_order, kernel/k_thread.cpp)
    bool thread_start_raised = true; // --thread-start-own-level: Windows starts and ends a game thread at the game's level for
                                     // it (host_part, kernel/k_thread.cpp)
    bool dsound_spin = true;   // --no-dsound-spin: a game thread sleeps for the mixer's voice lock, as before (audio/dsound.cpp)
    bool ring_rotate = true;   // --ring-discard: one draw ring set renamed with D3DLOCK_DISCARD, made at the first draw, as
                               // before 2.2.31 (comparisons; d3d/draw.cpp)
    bool strict = false;       // stop at the first call to an unimplemented kernel function
    bool multicore = false;    // default: pin to one CPU like the Xbox
    int game_cpu = -1;         // --game-cpu N: the logical CPU for the game threads (default: first CPU of the last core)
    bool skip_videos = false;  // dev, BLACK only: its videos are replaced by the 9-second logo video (games/black)
    uint32_t shot_every = 60;  // --screenshot cadence in frames
    uint32_t shot_start = 0;   // --shot-start: no cadence screenshots before this many seconds
    unsigned debug_frame_end = 0; // --debug-frame N-M: last frame of a traced range (0 = single frame)
    float gamma = 1.0f;        // output gamma applied when presenting (F7/F8 adjust it live)
    float scale = 3.0f;        // render resolution = Xbox resolution x scale (any factor, e.g. 2.25 = 1080 lines)
    int render_w = 0, render_h = 0; // --resolution WxH or H: the picture's render size instead of a scale
    bool render_native = false;     // --resolution native: render at the window's (or screen's) size
    float render_factor = 1.0f;     // with native: render at this multiple of the window
    std::wstring rescale_at;        // tests: --rescale-at "S:factor,..." = native at that factor from S seconds
    int window_w = 0, window_h = 0; // window client size; 0 = fit the screen
    bool fs_window_res = false;     // hayabusa.ini fullscreen_res = window: fullscreen at the window size (host frame_layout)
    // The console's video settings report a widescreen TV (EEPROM XC_VIDEO bit 16), as the Xbox Series does
    // for original Xbox games: BLACK then uses a 16:9 projection and its `_wide` UI layouts in the same 640x480
    // buffer (anamorphic), and the loader renders and shows that buffer at 16:9. --normal-aspect turns it off.
    bool widescreen = true;
    // The widescreen shape (hayabusa.ini aspect, Ninja Gaiden Black only): 16:9 as the game has it, or 16:10 / 21:9 by
    // replacing the game's 16:9 constant (ngb_aspect.cpp). 4:3 is widescreen = false.
    int aspect_w = 16, aspect_h = 9;
    // hayabusa.ini fullscreen: the mode at the start, then the one the player switched to (d3d/host.cpp switch_display),
    // saved on quitting. Fullscreen is exclusive (D3D9 Windowed = FALSE). --fullscreen / --windowed: this run only.
    DisplayMode display = DisplayMode::Window;
    // hayabusa.ini fullscreen_kind (1 borderless, 2 exclusive): where Alt+Enter goes from a window. Each fullscreen entered
    // makes the other one next, so a window sits between them: window, borderless, window, fullscreen, window, ...
    DisplayMode next_fullscreen = DisplayMode::Borderless;
    // Mouse look rotates the player directly (input/mouselook.cpp): mouse_sens x 0.022 degrees per count, the
    // scale most PC shooters use.
    float mouse_sens = 2.0f;
    bool mouse_invert = false;
    bool timer_vblank = false; // hayabusa.ini timer_vblank / --timer-vblank: the 59.94 Hz timer, never following the display (d3d/frame_clock.h)
    bool display_vblank = false; // --display-vblank (tests): follow the display even with --background
    float tick_phase_ms = 0;     // --tick-phase MS (tests): a followed tick this long after the vblank (negative: before; 0: automatic)
    bool no_scanline = false;    // --no-scanline (tests): the clock follows the compositor's timing as when the scanline cannot be read
    bool frame_marker = false;   // --frame-marker (tests): each Present's number in the top-left corner (d3d/host.cpp present)
    bool tear_trace = false;     // --tear-trace (tests): the scanline at each exclusive Present (d3d/host.cpp)
    bool copy_present = false;   // --copy-present (tests): windows present by COPY, not by flip (d3d/host.cpp decide_window_flip)
    bool move_flash = true;     // hayabusa.ini move_flash: the full-screen glow and blur some moves add (d3d/draw.cpp skip_move_flash)
    // hayabusa.ini exclusive_60hz (named so since 2.2.34) / --keep-refresh: on a screen the game's clock cannot follow (144,
    // 165 Hz), exclusive fullscreen with vsync (d3d/host.cpp exclusive_mode) and borderless (d3d/display_refresh.cpp) at 60 Hz
    bool fullscreen_60hz = true;
    bool effects_native = false; // the small effect buffers at their Xbox size (PC SETTINGS); default: render scale, smoothed
    int shadow_scale = 4;        // shadow maps at this many times their Xbox size (hayabusa.ini shadow: 1, 2, 4, 8, 16)
    bool vsync = false;          // present on the display's refresh (hayabusa.ini vsync); off: frames paced by the Xbox vblank only
    bool perfhud = false;        // the performance overlay (hayabusa.ini perfhud; d3d/perfhud.cpp)
    int aniso = 1;               // anisotropic texture filtering (hayabusa.ini aniso: 1 off = as the game sets, 2-16; d3d/draw.cpp)
    bool seam_fill = false;    // fill hairline cracks between geometry pieces (PC SETTINGS, hayabusa.ini seamfill = 1; off by default since 2.2.32, --no-seamfill)
    bool autoaim = false;      // the game's view pull toward targets, off by default (input/autoaim.cpp; --autoaim, PC SETTINGS)
    float fov = 70.0f;         // horizontal field of view in play, degrees (fov.cpp; --fov, PC SETTINGS; the game's is 70)
    int language = 1;          // the console's language (EEPROM XC_LANGUAGE, kernel/k_misc.cpp): 1 English, 2 Japanese,
                               // 3 German, 4 French, 5 Spanish, 6 Italian, 7 Korean, 8 Chinese, 9 Portuguese (--language)
    int audio_mode = 0;        // the console's analog audio (EEPROM XC_AUDIO, kernel/k_misc.cpp): 0 stereo, 1 mono,
                               // 2 Dolby Surround (hayabusa.ini audio_mode; --audio)
    bool audio_ac3 = false;    // digital output: Dolby Digital / DTS on (audio_ac3 / audio_dts): the mix goes out as 5.1
    bool audio_dts = false;
    bool skip_movies = true;   // A / START skip any movie, also unseen ones (input/movies.cpp; --no-movie-skip, PC SETTINGS)
    // Online play through Insignia (net/online.cpp, project/docs/09): off unless hayabusa.ini online = 1 (or --online-eeprom
    // and --online-hdd) names the player's registered xemu EEPROM and hard disk image; both are only read.
    bool online = false;
    std::wstring return_xbe; // --return-xbe F: the game the port's Xbox Live dashboard goes back to (kernel/k_misc.cpp)
    std::vector<std::wstring> game_options; // --game-option name=value: a game's own values (games.h game_option)
    std::wstring online_config_out; // --online-config-out F (tests): the disk's config area as the game left it, saved to F
                                    // after each write (net/online.cpp; the registered disk stays unchanged)
    bool online_unplugged = false; // --online-unplugged (tests): the console and its accounts as online, the cable out
    bool offline_net_stub = false; // --offline-net-stub (comparison): online play off, XNetStartup and WSAStartup report
                                   // no network (before 2026-12-14) instead of the controller with its cable out
                                   // (the NIC reports no link and drops what it is given: net/nvnet.cpp)
    std::wstring music_dir;    // --music-dir / hayabusa.ini music_dir: the player's music as the console's soundtracks
                               // (audio/soundtrack.h); empty: the saves' own MUSIC folder only, as before
    int music_convert_at = 10; // --music-convert-at S (comparison): the music folder's files not in the cache are looked at
                               // (encoder check, reading, converting) from S seconds after the game's first frame; 0: at
                               // once (before 2026-12-15: it slowed DOAX's start)
    std::wstring online_eeprom, online_hdd, online_dns; // online_dns: Insignia's DNS server (default 46.101.64.175)
    // hayabusa.ini online_dns_mode: insignia (default) relays every DNS query to online_dns; console sends them where the
    // console's network settings say (manual DNS such as a PC running InsigniaDNS), as the Xbox / xemu would
    bool online_dns_console = false;
    // insigniadns: every DNS query to online_insigniadns, the address of a PC running InsigniaDNS (for a proxy that
    // captures public DNS: the launcher's 联网 page); the console's settings are not used
    bool online_dns_pc = false;
    std::wstring online_insigniadns;
    // The Xbox's network address (net/vnet.cpp choose_guest_address): online_lan = 1 gives it this PC's LAN address, so
    // consoles behind one router reach each other (peer-to-peer play); 0 keeps it at 10.0.2.15 behind the virtual
    // gateway. online_lan_ip names that address when the choice is wrong. online_upnp asks the home router to forward UDP
    // 3074 to this PC (net/upnp.cpp). Both off for Ninja Gaiden (docs/35 §7b); a product's defaults are its own.
    bool online_lan = false;
    std::wstring online_lan_ip;
    bool online_upnp = false;
    std::wstring online_check; // --online-check FILE: check the online files, write the result there and exit (the launcher)
    std::wstring online_import; // --online-import FILE: import from xemu's files into the hard disk folder, report there, exit
    std::wstring online_new_console; // --online-new-console FILE: a console of the port's own, report there, exit
    std::wstring online_delete_out, online_delete_name; // --online-delete-account NAME FILE: one account off the port's console
    std::wstring online_dash_from, online_dash_out; // --online-dash-from IMAGE FILE: the dashboard's files from IMAGE
    bool known_build = false;  // the XBE is the NTSC-U build the address tables are for (main.cpp)
    std::wstring game_override; // --game-override: files there replace the game's of the same relative path
    std::wstring menu_cache;    // the port's rebuilt front-end files (fe/pages.cpp), served like --game-override after it
    bool pc_menus = true;       // build the in-game PC SETTINGS pages (--no-pc-menus: the game's own menus only)
    std::wstring press_file;    // --press-file (tests): presses and screenshot requests appended by a driver
    std::wstring dump_settings; // --dump-settings FILE (tests): the settings as parsed (hayabusa.ini lines, the keys the
                                // command line set) written there, then exit (settings.cpp settings_dump; docs/33 stage 3)
    int fps = 60;              // 60 (default): swap interval TWO paced as ONE, world step 1/60 s, weapon refire kept at
                               // whole 1/30 s steps (timing.cpp); --fps 30 = the original
    // Menu choices for widescreen and fps, which the game reads at boot: saved to hayabusa.ini for the next run while
    // the running session keeps the values above (0 / -1 = no change chosen).
    int fps_next = 0;
    int widescreen_next = -1;
    bool reverb = true;        // mix the I3DL2 reverb send (--no-reverb to compare)
    bool hrtf = true;          // 3D voices through the Xbox HRTF when the game asks for it (audio/hrtf.h); hayabusa.ini hrtf,
                               // press-file "cfg:hrtf:0/1"
    bool gpfx = true;          // the console's DSP effects for the 3D bins and the reverb (audio/gp_effects.h) when the game
                               // loads the XDK's standard image; hayabusa.ini gpfx, press-file "cfg:gpfx:0/1"
    float reverb_gain = 1.0f;  // --reverb-gain: overall reverb level
    bool background = false;   // --background (tests): window minimised without focus, audio muted
    bool scripted_input = false; // --scripted-input (tests): the pads read only --press / --press-file presses, not the PC's
                                 // controllers (XInput pads are global: a player's pad also reached test windows)
    bool callback_tls = true;  // --no-callback-tls: the loader's threads that call the game's code get no TLS block
                               // (kernel/k_thread.cpp callback_tls_size)
    bool thread_resume_first = false; // --thread-resume-first (comparison): a new game thread resumed before its log line
                                      // (kernel/k_thread.cpp PsCreateSystemThreadEx)
    bool creator_first = true; // --no-creator-first (comparison): a new game thread is let go at once, not kept suspended
                               // until its creator waits (kernel/k_thread.cpp hold_for_creator)
    bool pass_trace = false;     // --pass-trace (tests): the pass scheduler's timings to the log (kernel/pass.cpp dump)
    bool pass_check = false;     // --pass-check (diagnosis): threads that run without the pass, host code under one it interrupts
    bool pass_game_levels = false; // --pass-game-levels (comparison): with the scheduler, the threads keep the levels and the
                                   // CPU they have without it (kernel/k_thread.cpp device_interrupt_thread)
    bool pass_dispatch_held = false; // --pass-dispatch-held (comparison): with the scheduler, a wait at DISPATCH_LEVEL keeps the
                                     // IRQL lock, as before (irql.cpp DispatchAside)
    int stall_test = 0;          // --stall-test N (tests): a thread above 0 sleeps 3 ms in the host in a change of its priority, at most every N ms
    bool pass_scheduler = false; // hayabusa.ini pass_scheduler / --pass-scheduler: which game thread runs is the console's rules' choice (kernel/pass.h)
    bool close_at_once = false; // --close-at-once (comparison): closing the window ends the game even in the middle of a save (d3d/host.cpp)
    bool file_attr_mask = true; // --no-file-attr-mask (comparison): a file's attributes go to Windows as the game gave them
                                // (kernel/k_file.cpp NtCreateFile; Windows refuses bits the console's kernel ignores)
    bool thread_yield_test = false; // --thread-yield-after-create (tests): the creator gives up the rest of its time right
                                    // after it lets a new thread go, as when Windows ends its time there (k_thread.cpp)
    bool copy_check = false;   // --copy-check (diagnosis): scaled host texture copies made both ways and compared
    bool device_hold = true;   // --no-device-hold (comparison): what is bound not counted in Common as the library counts it,
                               // and textures put at +0xF98 as before (d3d/resources.cpp device_hold)
    bool trace_fog_ps = false; // --trace-fog-ps (diagnosis): trace the frame after the first fogged pixel-shader draw
    bool ms_copy = true;       // press-file "cfg:mscopy:0": CopyRects counts a multisampled back buffer in Xbox pixels, not its
                               // samples (d3d/device.cpp bb_samples; Tenchu 3's cutscenes then fill half the screen)
    bool keep_pictures = true; // press-file "cfg:keeppics:0": a Reset drops what the render targets hold (d3d/device.cpp recover_device)
    bool lock_writes = true; // press-file "cfg:lockwrites:0": a locked back buffer is uploaded even when nothing was written into it (d3d/device.cpp)
    bool ms_stencil = true;    // press-file "cfg:msstencil:0": the 2D with the stencil on is drawn without MSAA too (d3d/draw.cpp begin_draw)
    bool draw_copy = true;     // press-file "cfg:drawcopy:0": scaled copies between host textures by StretchRect, not a draw
    bool rt_unbind_epoch = true; // press-file "cfg:rtunbind:0": a render target left for another does not count as changed, as
                                 // before 1.2.2: a copy made of it while it was bound stays in use (d3d/device.cpp bind_render_target)
    bool front_written = true; // press-file "cfg:frontwritten:0": the presented picture's copy in the front buffer is not noted
                               // as colour, nor as changed, as before 1.2.2 (d3d/device.cpp copy_to_frontbuffer)
    bool target_reuse = true;  // press-file "cfg:targetreuse:0": a texture loaded where a render target of its size was is drawn
                               // with the target's picture, as before 1.3.3 (d3d/device.cpp target_memory_reused)
    bool vs_divide_fix = true; // press-file "cfg:vsdivide:0": refraction coordinates divided per vertex, as the game does
    bool vs_tex_w = true;      // press-file "cfg:progw:0": a vertex program's texture coordinates not divided by their w when the
                               // pixels are the fixed pipeline's (d3d/vshader.cpp vs_tex_w_stages)
    uint32_t dump_vs_texmodes = 0; // press-file "cfg:dumpvs:HEX": in a traced frame, dump the vertex program inputs of pixel-shader draws with these texture modes
    uint32_t skip_caller = 0;  // press-file "cfg:skipcaller:HEX": drop draws with this game return address on the stack (diagnosis)
    uint32_t skip_texmodes = 0; // press-file "cfg:skiptexmodes:HEX": drop pixel-shader draws with these PSTextureModes (diagnosis)
    int pix_watch_x = -1, pix_watch_y = -1; // press-file "cfg:pixwatch:X,Y" (Xbox back-buffer pixel): traced frames log
                                            // the draws that change it (d3d/draw.cpp pixwatch_check; diagnosis)
    int force_localviewer = -1; // press-file "cfg:localviewer:N": 0 / 1 force D3DRS_LOCALVIEWER, 2 the game's value,
                                // -1 (default, any other N) TRUE for draws with a reflection stage (d3d/draw.cpp)
    uint32_t pix_watch_rt = 0; // press-file "cfg:pixwatchrt:HEX": watch that render target (its data address) instead
    int z_probe = 0; // press-file "cfg:zprobe:N" (with pixwatch): also log the depth there, and the N-th shadow-map pass
                     // of the frame is drawn ALWAYS / depth-writing / unbiased to read its own depth (diagnosis)
    bool edge_mirror = true;  // press-file "cfg:edgemirror:0": projected reads past a render target clamp as on the Xbox
                              // (on: alpha 0 past the edge, d3d/draw.cpp apply_texture_stages)
    bool sdl_pads = true;     // --no-sdl-pads: XInput pads only (input/sdlpad.cpp)
    int virtual_pads = 0;     // --virtual-pads N (tests): N pads made by SDL, pressed by "v1:a" .. in --press / --press-file
    bool pad_ports = true;    // hayabusa.ini pad_ports: each PC pad is a player (a game of one player: never, GameHooks::one_port); 0: all are player 1's
    bool pad_swap = false;    // hayabusa.ini pad_swap: there the first pad is player 2 and the second player 1 (input/ports.h)
    bool voice = true;        // hayabusa.ini voice: the Xbox Communicator from the PC's microphone and speakers, in programs
                              // that have one (BuildProfile::voice, input/voice.cpp)
    std::wstring voice_microphone, voice_speaker; // hayabusa.ini: the endpoints chosen in the launcher (IDs); empty: Windows' default
    bool rhw_edge_fix = true; // press-file "cfg:rhwedge:0": keep XYZRHW quads that stop a pixel short of their target (d3d/draw.cpp)
    int shadow_pull_bias = -1; // press-file "cfg:shadowpullc:N" / "cfg:shadowpulls:N": the pull's constant and slope
    int shadow_pull_slope = -1; // parts in steps on their own (-1: shadow_pull's); tests
    int zoffset_mode = 2; // the polygon offset of vertex-program draws (the shadow passes; d3d/draw.cpp apply_render_states):
                          // 2 the host's depth bias, slope per Xbox pixel taken on the smaller render-scale axis, no pull;
                          // 1 per pixel in the pixel shader as the NV2A does (2.1.2: about 2 ms more on the iGPU at 4K,
                          // it loses early depth rejection); 0 as before 2.1.2 (larger axis + the pull). cfg:zoffset:N
    bool bias_round = true;   // press-file "cfg:biasround:0": the game's depth bias goes to the host as it is (d3d/draw.cpp host_bias_steps)
    int shadow_pull = 1;       // press-file "cfg:shadowpull:N": Ryu's shadow pass pulled toward the camera, N steps (d3d/draw.cpp)
    bool vs_snap = false;      // vertex-program positions snapped to 1/8 Xbox pixel (d3d/nv2a_vsh.cpp): BLACK only
                               // (main.cpp, its destructible walls); press-file "cfg:vsnap:0/1"
    bool rhw_tex_matrix = false; // press-file "cfg:rhwtexmat:1": XYZRHW coordinates through the game's texture matrix
                                 // (before 2.1.1; the console never applies it: d3d/draw.cpp rhw_tex_scales)
    int shadow_pcf = 1;        // shadow maps read with linear filtering: 2x2 percentage-closer filtering, as the NV2A
                               // does (d3d/nv2a_psh.cpp); 1 over the host map's texels (since 2.2.18: smooth at every
                               // shadow resolution, as ngbrecomp), 2 over the Xbox map's (the console's width, stepped like
                               // a 128x128 map above 1x), 0 one sample; hayabusa.ini shadowsoft = 1 / 0; press-file "cfg:shadowpcf:N"
    bool quad_snap = true;     // press-file "cfg:quadsnap:0": 2D quads above 1x drawn as before (d3d/draw.cpp quad_snap)
    bool quad_weight = true;   // press-file "cfg:quadweight:0": QuadSnap without the alpha-weighted four-texel read (diagnosis)
    int msaa = 0;              // hayabusa.ini msaa: 0 off, 2 / 4 / 8 samples for the frame's targets (d3d/device.cpp)
    bool hud_trace = false;    // --hud-trace: each new call chain of the 2D squeezed on a screen not 16:9, with its box (d3d/draw.cpp)
    bool hud_centre = false;   // hayabusa.ini hud_centre = 1 / press-file "cfg:hudcentre:1": wider than 16:9 (21:9 and the ultrawides) the whole HUD
                               // about the middle 16:9, as before 2.2.12 (d3d/draw.cpp wide_hud_place)
    bool quad_grad = false;    // press-file "cfg:quadgrad:1": QuadSnap's four texel reads with explicit gradients, as before 2.2.5 (comparison; d3d/ffp_ps.cpp)
    int resolve = 1;           // press-file "cfg:resolve:2": the tap resolve (kResolvePS) instead of the box resolve; "cfg:resolve:0": the frame to the window by the old chain (seam fill, ramp and FXAA at the frame's size, then a bilinear scale; d3d/device.cpp present_backbuffer)
    bool rhw_offset = true;    // press-file "cfg:rhwoffset:0": XYZRHW positions ignore the screen-space offset (comparison)
    bool zview8 = false;       // press-file "cfg:zview8:1": depth views back to A8R8G8B8 (8-bit depth) for comparison
    bool api_count = false;    // --api-count (diagnosis): Direct3D 9 calls by kind per frame (d3d/apicount.cpp)
    std::wstring wav_path;     // --wav: record the mixer output (16-bit stereo 48 kHz)
    std::wstring rawvideo;     // --rawvideo: the shown picture as raw BGRX frames (from --shot-start, --clip-seconds)
    uint32_t clip_seconds = 4;
    std::wstring hooks_dump; // --hooks-dump: every library function's hook, the replacement by name (tests, d3d/hooks_dump.cpp)
    std::wstring frame_hashes; // --frame-hashes: a hash of the shown picture at every Swap, the whole run (tests)
    // Output gain after the game's gamma ramp (F5/F6 adjust it live). The ramp (d3d/device.cpp, ramp_texture)
    // already doubles the framebuffer like the Xbox's video DAC did (BLACK's art uses 0x80 = full brightness).
    float gain = 1.0f;
    bool ramp = true;          // apply the game's gamma ramp (fades, brightness); --no-ramp = identity
    bool aa = true;            // post-process anti-aliasing on the final picture (--no-aa)
    bool info_only = false;    // print XBE info and exit
    bool force = false;        // run even if the XBE is not the build the address tables were made for
    unsigned timeout_s = 0;    // exit after N seconds (0 = never)
    uint32_t watch[4] = {};    // --watch: hardware write breakpoints (Xbox addresses)
    int watch_count = 0;
    uint32_t watch_rw = 0;     // bit i: --watch address i had an "r" suffix (break on reads too)
    uint32_t probe[16] = {};   // --probe: log each time execution reaches these addresses
    int probe_count = 0;
    unsigned debug_draws = 0;  // --debug-draws: describe the first N draws
    unsigned debug_frame = 0;  // --debug-frame: describe every draw of this frame
    bool no_fog = false;       // --no-fog: never enable host fog (diagnosis of dark scenes)
    bool no_specular = false;  // press-file "spec:0": never enable host specular lighting (diagnosis of light patches)
    bool original_load = false; // --original-load: the engine's own load figure, Direct3D time in it (game_load.cpp)
    unsigned tsc_divisor = 1;  // --tsc-divisor N: the engine's frame timer (rdtsc) runs N times slower than the Xbox TSC (docs/04 §3.17)
    std::wstring coverage;     // --coverage FILE: one-shot probes at the hex addresses listed (first word of each line)
    int untex = 3;             // press-file "cfg:untex:N": a stage reading an unbound texture is 3 skipped, or the texture reads as 1 the diffuse colour, 0 white (d3d/ffp_ps.cpp)
    bool flash_watch = false;  // press-file "cfg:flashwatch:1": detect single dark / flat frames, save them with draw statistics
    bool vis_later = true;     // press-file "cfg:vislater:0": a visibility test is waited for at its end, not when its result is asked for
    bool vis_all = false;      // press-file "cfg:visall:1": visibility tests report every pixel visible (diagnosis of culling)
    bool draw_ring = true;        // press-file "cfg:ring:0": indexed draws through DrawIndexedPrimitiveUP again (d3d/draw.cpp)
    bool tex_periodic = false;    // press-file "cfg:texperiodic:1": also re-hash stable textures every 16th frame (write-watch fallback)
    bool tex_every_frame = false; // press-file "cfg:texcheck:1": check every texture's contents every frame (diagnosis of stale images)
    bool tex_hash_moving = true;  // press-file "cfg:texhash:0": the contents check reads the first dword of each group again (d3d/tex_hash.h)
    bool far_one = true;       // press-file "cfg:farone:0": a projection's _33 a rounding step from 1 is sent as the game has it (d3d/device.cpp host_projection)
    int zmode = 3;             // press-file "cfg:zmode:N": fixed-function sampling of a depth-format header (0 depth, 1 bytes, 2 shadow func vs 0, 3 back buffer colour)
    bool no_rdtsc = false;     // --no-rdtsc: leave rdtsc to the host TSC (diagnosis)
    bool host_ffp = false;     // --host-ffp: fixed-function draws use the host's pixel pipeline, not the generated stage shader
    bool ffp_vs = false;       // --ffp-vs: fixed-function draws with 3D positions use the generated vertex shader (d3d/ffp_vs.cpp), not the host's pipeline
    int ffp_vs_eye = -1;       // press-file "cfg:ffpvseye:1": the generated shader's viewer at infinity towards +z, not -z (tests)
    int ffp_vs_blend = 1;      // press-file "cfg:ffpvsblend:N": how the generated shader blends positions (d3d/ffp_vs.cpp Key; tests)
    unsigned ffp_vs_check = 0; // --ffp-vs-check N: N fixed-function draws drawn both ways and compared (d3d/draw.cpp ffp_vs_check)
    bool draw_warm = true;     // --no-draw-warm: no draw states recorded and drawn at start (d3d/drawwarm.cpp)
    std::wstring vsh_record;   // --vsh-record FILE (tests): every game vertex program translated, for tools/make_vsh_seed.py
    bool log_vsh = false;      // --log-vsh: each game vertex program's disassembly in the log (d3d/vshader.cpp)
    bool cpu_tex_verify = false; // --cpu-tex-verify (tests): kept ripple textures compared with the game's own, byte for byte
    bool compile_port_shaders = false; // --compile-port-shaders (tests): every variant of the port's own pixel shaders into the cache at start, for the seed (d3d/device.cpp)
    bool cpu_tex = true;       // --no-cpu-tex: the game's CPU-made ripple textures computed every time (ngb_cpu_textures.cpp)
    bool saved_volumes = true; // --no-saved-volumes: a cold start keeps the default sound volumes, as the console (ngb_sound_boot.cpp)
    double compile_budget_ms = -1; // --compile-budget MS: compiling on the render thread a frame before the rest go to threads and their draws are left out (-1, the default: all now)
    bool above_normal = false; // hayabusa.ini above_normal / --above-normal: the process above ordinary programs while in front (process_priority.h)
    bool present_early = false; // hayabusa.ini low_latency_present / --present-early 0|1: the Present before the vblank wait (d3d/device.cpp; off by default again since 2.2.34)
    unsigned ffp_debug = 0;    // press-file "cfg:ffpdebug:N": the stage shader shows stage 1's texture colour (1) or alpha (2)
    std::wstring press_script; // --press: "frame:button,frame:button" scripted controller input
    std::wstring perf_at;      // --perf-at S:D: record performance for D seconds from S seconds after the first frame
    std::wstring memdump;      // --memdump [*]ADDR:SIZE:F1,F2,...: raw memory to the --screenshot dir at those frames
    unsigned watch_pad = 0;    // --watch-pad N: from frame N, log game code that reads the right stick (DR3)
    uint32_t watch_read = 0;   // --watch-read [w][*]ADDR[+OFF]: with --watch-pad, watch these 4 bytes instead
    uint32_t watch_read_off = 0; // (* = ADDR holds a pointer, read when the watch starts; w = writes only)
    bool watch_read_deref = false, watch_write_only = false;
};
extern Config g_cfg;
extern DWORD_PTR g_game_cpu; // affinity of the threads that run game code (0 = any, --multicore)
extern DWORD_PTR g_game_threads_mask; // --multicore on a hybrid CPU: its performance cores for the game threads (0 = any)
extern uint32_t g_pad_watch; // address DR3 watches for --watch-pad (input/xinput.cpp), 0 = off
extern std::atomic<uint32_t> g_frame_count; // frames presented so far (d3d/device.cpp)

// Logging: every line goes to the log file and the console, prefixed with time and host thread id.
void log_init(const std::wstring &path);
void logf(const char *fmt, ...); // the log file (and the console with --verbose)
void logv(const char *fmt, va_list ap);
void logc(const char *fmt, ...); // the log file and the console: startup, setup errors, exit, crashes
void make_learned_dir(); // g_cfg.learned_dir, before a learned file is written there
void error_box(const std::string &text); // logc + a message box (not with --background); Chinese lines left out without a Chinese font
// The player's language is Chinese: the launcher's choice (launcher.ini lang), else Windows'. For what a game program says of
// itself outside the game's own pictures; the Alt+Enter note keeps to the game's language (d3d/host.cpp show_mode).
bool player_chinese();
inline const wchar_t *player_text(const wchar_t *zh, const wchar_t *en) { return player_chinese() ? zh : en; }
[[noreturn]] void fatal(const char *fmt, ...);
std::string narrow(const std::wstring &w);
std::wstring widen(const std::string &s);
std::wstring host_full_path(const std::wstring &p); // absolute (kernel/k_file.cpp)

// Request process exit; the host main thread performs it.
void request_exit(int code, const char *why);
bool exit_requested();
// A waitable timer that wakes one thread, within about 0.5 ms where Windows has it (10 1803 and later), else an ordinary one
inline HANDLE precise_timer()
{
    HANDLE t = CreateWaitableTimerExW(nullptr, nullptr, 0x2 /* CREATE_WAITABLE_TIMER_HIGH_RESOLUTION */, TIMER_ALL_ACCESS);
    return t ? t : CreateWaitableTimerW(nullptr, FALSE, nullptr);
}

// Address -> "name+off" using functions.csv if it was loaded (crash reports and hook logs).
void symbols_load(const std::wstring &csv_path);
std::string sym_name(uint32_t addr);
bool sym_function(uint32_t addr, std::string *name, uint32_t *start); // the function containing addr, if known

// Kernel call tracing: first call of each function is always logged; with --trace every call.
#define KTRACE(fmt, ...)                                                                    \
    do {                                                                                    \
        static std::atomic<bool> s_seen_{false};                                            \
        if (g_cfg.trace || !s_seen_.exchange(true))                                         \
            logf("[k] %s(" fmt ")%s", __func__, ##__VA_ARGS__, g_cfg.trace ? "" : "  <first call>"); \
    } while (0)

// One-shot note about a partially implemented path.
#define KNOTE_ONCE(fmt, ...)                                     \
    do {                                                         \
        static std::atomic<bool> s_noted_{false};                \
        if (!s_noted_.exchange(true)) logf("[k] note: " fmt, ##__VA_ARGS__); \
    } while (0)
