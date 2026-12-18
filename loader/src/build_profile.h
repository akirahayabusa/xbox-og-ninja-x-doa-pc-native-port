// Per-build facts the loader needs before it can run an XBE: which build it is (SHA-256 of default.xbe), how many
// fs:[KPCR] accesses the fs patcher should find, where the CRT initializer tables are (their entries are library
// code that must run natively), which XBE sections hold the libraries replaced by HLE, and which game and program it is.
// Everything else (section layout, kernel imports, entry point) is read from the XBE itself.
//
// The structures only: every build's values are its game's (games/<game>/profiles.h), gathered with the list of known
// programs in games/known_builds.cpp (docs/43 stage 2).
#pragma once

#include <cstdint>
#include <cstddef>

struct PatchSites; // a game's own patch addresses (games/patch_sites.h)

struct InitTableRange {
    uint32_t begin, end; // [begin, end) of function pointers in .data; 0 / -1 entries are skipped by the CRT
};

// The engine's load meter (game_load.cpp): where it keeps its frame's start, the GPU's share and the CPU percentage,
// and the GPU timer callback it pushes.
struct LoadMeter {
    uint32_t frame_start, gpu_cycles, cpu_load, gpu_callback;
};

// Wider than 16:9 (d3d/draw.cpp squeeze_169): the draws the game makes from these places keep the 16:9 shape. The
// return addresses of the movie player's full-screen blit (a call of DrawVerticesUP) and of the underwater ripples'
// draw, and the menus' 2D routine.
struct Wide2D {
    uint32_t movie_ret, ripples_ret, menu_lo, menu_hi;
};

// The CRI middleware's (ADX, Sofdec) lock made of thread priorities, which the port replaces by one with an owner
// (kernel/cri_lock.cpp): its two functions (each checked for its first instruction before it is changed), and the
// library's wrappers that take it through a count of their own ("if (!count) lock(); count++" / "if (!--count)
// unlock()"), each checked byte for byte: a count of all threads, which only the console's scheduling made safe
struct CriCountedLock {
    uint32_t enter, leave, count;
};
struct CriLockSites {
    uint32_t lock, unlock;
    CriCountedLock counted[2]; // {0, 0, 0}: none
    // The library's server thread's pass ("push 2; call exec; add esp, 4; ret"), raised above the game's threads while
    // it runs (kernel/cri_lock.cpp); 0: no server thread (Dead or Alive 3 decodes on its main thread)
    uint32_t server_pass = 0;
};

// The Xbox Communicator (voice headset, input/voice.cpp): XPP's device types of its microphone and headphone, each
// {connected, changed, previous} port bits
struct VoicePorts {
    uint32_t microphone, headphone;
};

// The game a build belongs to: its values are the games' (games/game_ids.h); the shared code names none of them
enum class Game : uint8_t;
// Which of its game's programs a build is: the game itself or a program it launches
enum class Program : uint8_t {
    Main,       // the game itself (default.xbe)
    Arcade,     // Ninja Gaiden Black's arcade Ninja Gaiden (NinjaTomoe, NinjaTrilogy)
    Snes,       // the SNES trilogy (Ninja Gaiden Black Hurricane's NinjaFCJ / NinjaFCU; Ninja Gaiden 2004's Tomoe / Trilogy)
    Downloader, // Ninja Gaiden 2004's Xbox Live content downloader
    Updater,    // Ninja Gaiden 2004's Xbox Live title updater
    Dashboard,  // the Xbox Live dashboard
    Boot,       // a disc's default.xbe that only starts one of its games (Dead or Alive Ultimate: DOA1 / DOA2; Tenchu's
                // European disc: UK / France)
};

struct BuildProfile {
    const char *name;          // shown in the log and in the "wrong build" message (the programs it runs: shared/known_xbes.inc)
    uint32_t title_id;
    int fs_patch_count;        // expected fs:[0x04/0x20/0x24/0x28/0x58] rewrites (xthread.cpp)
    Game game;
    Program program;
    InitTableRange init_tables[3]; // _rtinit, _cinit C and C++ tables (XAPI 5849 layout); unused = {0, 0}
    const char *hooked_sections[8]; // library sections whose every function is HLE or stop-on-first-call; nullptr-terminated
    uint32_t xdevice_type_gamepad; // XAPI's g_DeviceType_Gamepad descriptor (XbSymbolDatabase), the XDEVICE_TYPE_GAMEPAD value
    uint32_t switch_to_fiber;      // XAPI SwitchToFiber, replaced so Windows knows the fiber stacks (fiber.cpp); 0 = no fibers
    uint32_t fiber_tls_index;      // the dword holding XAPI's fiber TLS index (read by SwitchToFiber's first instruction)
    const uint32_t *rdtsc_sites;   // rdtsc instructions in game / XAPI code, trapped to a 733.33 MHz counter (hooks.cpp)
    int rdtsc_site_count;
    uint32_t rdtsc_qpc_site;       // the one inside XAPI's QueryPerformanceCounter: full rate; the engine's timer sites get --tsc-divisor
    const char *tables;            // its HLE tables' name (registered by its game: d3d/dispatch.h HleGroup, docs/35 §5b); nullptr:
                                   // none. Builds of the same code share one (NG2004's SNES: NinjaFCJ / FCU)
    const wchar_t *window_title = nullptr; // the game window's title (every known build has one: tests/reach_test.cpp)
    bool chinese = false;                  // its menus have Chinese text (x2.1's language switch, [0xDB9890] = 0)
    const LoadMeter *load_meter = nullptr; // the engine's load meter (game_load.cpp); nullptr: none
    uint32_t aspect_const = 0;             // the game's 16/9 float (ngb_aspect.cpp: other widescreen shapes); 0: 16:9 only
    const Wide2D *wide2d = nullptr;        // its 2D that keeps the 16:9 shape when wider (draw.cpp); nullptr: none known
    // The addresses of the game patches that work at addresses (games/patch_sites.h: the EXIT GAME row, the Live boxes),
    // one set per build of the code; nullptr: none of them (game_features.cpp)
    const PatchSites *patch_sites = nullptr;
    const CriLockSites *cri_lock = nullptr; // the CRI middleware's lock (kernel/cri_lock.cpp); nullptr: none
    bool pad_ports = false; // a controller port for each player, the keyboard two players (input/ports.h); false: every PC pad is port 0's
    const VoicePorts *voice = nullptr; // a communicator on player 1's port (input/voice.cpp); nullptr: none
    bool widescreen_flag_43 = false;   // shown 4:3 when the game asks for no widescreen picture (d3d/device.cpp CreateDevice)
};

// Every program the port knows, by SHA-256, and the profile that runs it: shared/known_xbes.inc, the list the launcher
// reads too (builds that differ only outside the code, as Redump's signed files, share a profile there); kept in
// games/known_builds.cpp
enum class KnownNeed { Main, Bundled, Other, TitleUpdate }; // known_xbes.inc's need column
struct KnownXbe {
    const char *sha256;
    const BuildProfile *profile;
    KnownNeed need;
};
struct KnownXbes {
    const KnownXbe *first, *last;
    const KnownXbe *begin() const { return first; }
    const KnownXbe *end() const { return last; }
};
KnownXbes known_xbes();
// The profile of the program whose SHA-256 (lower-case hex) this is, or nullptr for an unknown build.
const BuildProfile *build_profile_for(const char *sha256_hex);
// Whether this SHA-256 is a known title update (a program the console runs from TDATA\<title>\$u instead of the disc's)
bool known_title_update(const char *sha256_hex);
// Whether the program whose SHA-256 this is, is the console's Xbox Live dashboard in a build the port runs
bool is_known_dashboard(const char *sha256_hex);
