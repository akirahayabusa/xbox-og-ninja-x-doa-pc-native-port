// What the games can reach of the hooked libraries, against the HLE tables of this build: run by every build (loader
// CMakeLists.txt reach_test; a failure fails it). The tables are the loader's own, registered as it registers them
// (games/games.cpp register_game_hle), each program's found by its SHA-256 as the loader finds it
// (build_profile.h build_profile_for, BuildProfile::tables, d3d/hle_groups.cpp hle_entry_at: the rows in effect, the
// rule install_d3d_hooks takes them by too).
//
// The lists (tests/reach/, docs/41 §9) are generated from the programs themselves (project/tools/gen_reach_lists.py:
// their XBEs and the loader's --hooks-dump of each, on a machine that has them):
//   called.inc    every library function a program's code outside the hooked sections comes to (calls, jumps, an
//                 address it holds), with what it was at the generation: H replaced, N run natively by a table row,
//                 R run natively by the loader's own rule (no row: audio/dsound.cpp dsound_native_code, the C++
//                 initializers), S stops on its first call
//   blockers.inc  for every stop the libraries' own code can come to, each replaced or stopped function its ways up end
//                 at (a blocked chain holds while that function does not run natively)
// and loader/src/games/kept_stops.inc is written by hand (games.h kept_stop: the loader's own list, which names the
// decision in the log when one is reached): the stops kept as they are (the user's decisions, docs/41), and the calls
// through a register or memory read by hand.
// Fails, naming the program, the function and what to do, when:
//   - a function of called.inc stops now (no row) and is not kept, or a kept one has a row now (it is replaced or
//     runs: take it out of kept_stops.inc);
//   - a blocker or a stop of blockers.inc runs natively now (a row without a replacement): the chain opens;
//   - a program with HLE tables is not in the lists (nor waived: not on the machine that wrote them), or one in the
//     lists is not known (regenerate).
// What it cannot see: a new program's code, an address computed at run time, and the loader's own rules (R): they
// read the game's memory (dsound_native_code finds the library's code by its bytes, the initializers are the C++
// initializer tables' contents), so R is what the generator read from the hooks dump and is not worked out again at
// the build. A change to dsound_native_code or to the initializer tables' rule needs the hooks dumps and the lists
// made again (project/tools/hooks_ab.ps1, then gen_reach_lists.py).
//
//   reach_test               the checks
//   reach_test --states      reads "<sha256> <hex address>" lines, writes each line's state now (H / N / -, or ? for
//                            an unknown program): the generator's view of the tables
#include "build_profile.h"
#include "d3d/dispatch.h"
#include "games/game_ids.h"
#include "games/games.h"

#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

void logf(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
}

namespace xd3d {
void hle_impls_ngb() {} // games/ngb/d3d_ngb.cpp: replacements by name, not the tables' rows (not linked here)
}
// the games' installs (games/modules.h): what they put into a running build, not its tables (not linked here)
void install_black(const GameInstall &) {}
void install_ninja_gaiden(const GameInstall &) {}
void install_dead_or_alive(const GameInstall &) {}

namespace {

struct ProgramRow {
    int id;
    const char *sha256;
    const char *tag;
};
struct CalledRow {
    int program;
    uint32_t addr;
    const char *name;
    char state;
};
struct BlockerRow {
    int program;
    uint32_t stop;
    const char *stop_name;
    uint32_t blocker;
    char state;
    const char *chain;
};

const ProgramRow kPrograms[] = {
#define PROGRAM(id, sha256, tag) {id, sha256, tag},
#define WAIVED(sha256, why)
#include "reach/programs.inc"
#undef PROGRAM
#undef WAIVED
    {-1, nullptr, nullptr},
};
// Known programs not on the machine that wrote the lists (project/tools/program_waivers.txt): not checked
const char *const kWaived[] = {
#define PROGRAM(id, sha256, tag)
#define WAIVED(sha256, why) sha256,
#include "reach/programs.inc"
#undef PROGRAM
#undef WAIVED
    nullptr,
};

bool waived(const char *sha256)
{
    for (const char *const *w = kWaived; *w; w++)
        if (!strcmp(*w, sha256)) return true;
    return false;
}
const CalledRow kCalled[] = {
#define CALLED(program, addr, name, state) {program, addr, name, state},
#include "reach/called.inc"
#undef CALLED
    {-1, 0, nullptr, 0},
};
const BlockerRow kBlockers[] = {
#define BLOCKER(program, stop, stop_name, blocker, state, chain) {program, stop, stop_name, blocker, state, chain},
#include "reach/blockers.inc"
#undef BLOCKER
    {-1, 0, nullptr, 0, 0, nullptr},
};

const char kRegenerate[] =
    "regenerate the lists on a machine with the programs (docs/41 §9: project/tools/gen_reach_lists.py)";

int g_failed;

void fail(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    fputs("reach_test: FAIL: ", stdout);
    vprintf(fmt, ap);
    va_end(ap);
    fputc('\n', stdout);
    g_failed++;
}

// A program's tables now: nullptr for a program without (every function stops)
const xd3d::HleGroup *group_of(const BuildProfile *p)
{
    return p && p->tables ? xd3d::hle_group(p->tables) : nullptr;
}

// What the function at addr is now: H replaced, N runs natively (a row without a replacement), '-' no row (it stops,
// unless the loader's own rule runs it)
char state_now(const xd3d::HleGroup *g, uint32_t addr)
{
    const xd3d::HleEntry *e = g ? xd3d::hle_entry_at(*g, addr) : nullptr;
    return !e ? '-' : e->impl ? 'H' : 'N';
}

int states()
{
    char sha[80];
    unsigned addr;
    while (scanf("%79s %x", sha, &addr) == 2) {
        const BuildProfile *p = build_profile_for(sha);
        printf("%s %08x %c\n", sha, addr, p ? state_now(group_of(p), addr) : '?');
    }
    return 0;
}

int check()
{
    std::map<int, const ProgramRow *> programs;
    std::map<const BuildProfile *, const ProgramRow *> covered;
    for (const ProgramRow *r = kPrograms; r->sha256; r++) {
        programs[r->id] = r;
        const BuildProfile *p = build_profile_for(r->sha256);
        if (!p) fail("%s (%s): no profile runs it now; %s", r->tag, r->sha256, kRegenerate);
        else covered[p] = r;
    }
    for (const auto &k : known_xbes()) { // every known build's game has its module (games/games.cpp kModules), only one
        int owners = game_modules_owning(k.profile->game), want = k.profile->game == Game::XboxDashboard ? 0 : 1;
        if (owners != want) fail("%s: its game is owned by %d of the modules (games/games.cpp kModules), not %d", k.profile->name, owners, want);
        if (!k.profile->window_title) fail("%s: no window title (BuildProfile::window_title)", k.profile->name);
        if (build_profile_for(k.sha256) != k.profile) fail("%s (%s): looked up as another profile (a row twice?)", k.profile->name, k.sha256);
    }
    for (const auto &k : known_xbes())
        if (group_of(k.profile) && !covered.count(k.profile) && !waived(k.sha256))
            fail("%s (%s) has HLE tables (%s) but is not in the lists; %s", k.profile->name, k.sha256,
                 k.profile->tables, kRegenerate);

    const KeptStops kept = kept_stops();
    for (size_t i = 0; i < kept.count; i++) {
        const KeptStop &k = kept.data[i];
        if (!covered.count(k.profile)) {
            fail("kept_stops.inc: %s 0x%08X %s: no program of its profile in the lists", k.profile->name, k.addr,
                 k.name);
            continue;
        }
        const char now = state_now(group_of(k.profile), k.addr);
        if (now != '-')
            fail("%s 0x%08X %s is kept as a stop (%s) but %s now: take it out of kept_stops.inc", k.profile->name,
                 k.addr, k.name, k.where, now == 'H' ? "is replaced" : "runs natively");
    }

    int called = 0, blockers = 0;
    for (const CalledRow *c = kCalled; c->program >= 0; c++, called++) {
        const ProgramRow *r = programs[c->program];
        if (!r) continue;
        const char now = state_now(group_of(build_profile_for(r->sha256)), c->addr);
        if (now == '-' && c->state != 'R' && !kept_stop(build_profile_for(r->sha256), c->addr))
            fail("%s: 0x%08X %s, which its code calls (it was %c), stops on its first call now and is not kept "
                 "(games/kept_stops.inc, docs/41)", r->tag, c->addr, c->name, c->state);
    }
    for (const BlockerRow *b = kBlockers; b->program >= 0; b++, blockers++) {
        const ProgramRow *r = programs[b->program];
        if (!r) continue;
        const xd3d::HleGroup *g = group_of(build_profile_for(r->sha256));
        if (state_now(g, b->blocker) == 'N')
            fail("%s: 0x%08X (it was %c) runs natively now, which opens the way to the stop 0x%08X %s: %s; read the "
                 "chain, then %s", r->tag, b->blocker, b->state, b->stop, b->stop_name, b->chain, kRegenerate);
        if (state_now(g, b->stop) == 'N')
            fail("%s: the stop 0x%08X %s runs natively now: what it calls is not in the lists; %s", r->tag, b->stop,
                 b->stop_name, kRegenerate);
    }
    printf("reach_test: %zu programs, %d functions called, %zu kept, %d blockers: %s\n", programs.size(), called,
           kept.count, blockers, g_failed ? "FAILED" : "all passed");
    return g_failed ? 1 : 0;
}

} // namespace

int main(int argc, char **argv)
{
    register_game_hle();
    if (xd3d::hle_registered_twice()) {
        printf("reach_test: FAIL: a name of the HLE tables is registered twice (above)\n");
        return 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--states")) return states();
    return check();
}
