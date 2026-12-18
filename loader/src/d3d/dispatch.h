// Hooks for the XBE's D3D section. Every function in the section is patched at its entry: functions with
// an HLE replacement jump to a generated thunk, the rest to a logger that stops the run on first call.
#pragma once

#include "common.h"
#include "d3d/xd3d.h"

#include <initializer_list>
#include <vector>

struct BuildProfile; // build_profile.h

namespace xd3d {

// One replacement. `params` lists where each parameter of the __stdcall implementation comes from, in
// order: "s" = next stack argument of the original function, or a register name (eax ebx ecx edx esi edi)
// for LTCG register arguments. The thunk preserves ecx/edx (and eax when !returns), because LTCG callers
// may keep values in registers the original function did not touch.
struct Hle {
    uint32_t addr;
    const char *name;
    void *impl;
    const char *params;
    bool returns;
    const char *static_only = nullptr; // HleImpl::static_only of impl: called through a gate that logs its first call
};

// The HLE tables are data (docs/35 §5b): a program's are registered by its game (games/<game>/, tools/gen_*.py),
// under the name its BuildProfile::tables gives; each entry names its replacement, which the core files register by
// that name. install_d3d_hooks resolves the running program's entries once; a name nobody registered stops the start.

// One entry: a library function at addr (name: the library's, for the log), replaced by the function registered as impl
// with params and returns as in Hle above; impl nullptr leaves the library's own code in place (pure functions that
// only read fields the HLE keeps valid).
struct HleEntry {
    uint32_t addr;
    const char *name;
    const char *impl;
    const char *params;
    bool returns;
};

// A function of a hooked library section: replaced, kept or stopped on its first call
struct LibFunc {
    uint32_t addr, size;
    const char *name;
};

// A replacement by name: the function's own name in the source (HLE_IMPL)
struct HleImpl {
    const char *name;
    void *fn;
    // Non-null: written from the library's disassembly but never seen running (where the comparison is written down,
    // e.g. "docs/41 §2"). Its entries call it through a gate that logs its first call once, then jumps straight to it;
    // the others' thunks are as without the field. Taken off, in a commit with the log of the run that reached it,
    // once it has run right. tools/static_only.py lists them.
    const char *static_only = nullptr;
};
#define HLE_IMPL(fn) {#fn, (void *)&fn}
#define HLE_IMPL_STATIC_ONLY(fn, where) {#fn, (void *)&fn, where}

template <class T> struct HleSpan {
    const T *data;
    size_t count;
};
template <class T, size_t N> constexpr HleSpan<T> hle_span(const T (&a)[N]) { return {a, N}; }

// One program's tables: its library functions, its entries (at one address the later list wins), its D3D data layout
struct HleGroup {
    const char *name;
    DataLayout layout;
    std::vector<HleSpan<LibFunc>> funcs;
    std::vector<HleSpan<HleEntry>> entries;
};
void hle_register(HleGroup group);
void hle_register_impls(const HleImpl *impls, size_t count);
// What is registered (d3d/hle_groups.cpp): the tables of this name (nullptr: none), the replacements, whether a name of
// either was registered twice
const HleGroup *hle_group(const char *name);
const std::vector<HleImpl> &hle_impls();
bool hle_registered_twice();
// The rows in effect, the one rule of which row a function gets (install_d3d_hooks and tests/reach_test.cpp both
// take it from here): at one address the later list's row wins (a game's own rows after the shared ones); a row at
// address 0 is not in this build, it is there for the others to find by name (gen_aux_tables.py: WSAStartup for
// Ninja Gaiden 2004; installing it wrote a jump at 0, r830). hle_entries_in_effect: one a function, in the order the
// lists first name them; hle_entry_at: the one at addr, nullptr: none
std::vector<const HleEntry *> hle_entries_in_effect(const HleGroup &group);
const HleEntry *hle_entry_at(const HleGroup &group, uint32_t addr);

// Generated groups (tools/gen_aux_tables.py): per XBE name its functions, its layout, and one selector per core file's
// entries, in the order the group lists them
struct AuxFuncs {
    const char *xbe;
    const LibFunc *funcs;
    size_t count;
};
struct AuxLayout {
    const char *xbe;
    DataLayout layout;
};
using HleSelector = const HleEntry *(*)(const char *xbe, size_t *count);
void hle_register_generated(HleSpan<AuxFuncs> funcs, HleSpan<AuxLayout> layouts, std::initializer_list<HleSelector> selectors);

// The core files' replacements (each at the end of its file)
void hle_impls_device();    // d3d/device.cpp
void hle_impls_resources(); // d3d/resources.cpp
void hle_impls_draw();      // d3d/draw.cpp
void hle_impls_dsound();    // audio/dsound.cpp
void hle_impls_input();     // input/xinput.cpp

// Library functions DirectSound itself calls that are kept as the game has them (audio/dsound.cpp): the I3DL2
// conversion. addr / size: the library functions of the hooked sections, before any is patched; returns how many
// of them it put in keep (at most max).
size_t dsound_native_code(const uint32_t *addr, const uint32_t *size, size_t n, uint32_t *keep, size_t max);

bool install_d3d_hooks(const ::BuildProfile &profile);
// The game's in-play HUD routine found in its code and its end redirected, so its frames are counted (d3d/draw.cpp
// hud_in_play): for a build whose 2D is known (BuildProfile::wide2d), installed by its game (games/modules.h)
void install_hud_probe(uint8_t *text, uint32_t size);

} // namespace xd3d

// Trace helper for D3D calls (first call always, every call with --trace-d3d).
extern bool g_trace_d3d;
#define DTRACE(fmt, ...)                                                                               \
    do {                                                                                               \
        static std::atomic<bool> s_seen_{false};                                                       \
        if (g_trace_d3d || !s_seen_.exchange(true))                                                    \
            logf("[d3d] %s(" fmt ")%s", __func__, ##__VA_ARGS__, g_trace_d3d ? "" : "  <first call>"); \
    } while (0)
