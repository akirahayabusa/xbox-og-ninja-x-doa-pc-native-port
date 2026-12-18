// The games the loader knows (games.h): one row each, what it registers and what it installs. A new game is a row here
// (with its rows in shared/known_games.inc and shared/known_xbes.inc, its Game in build_profile.h and its program in
// loader/CMakeLists.txt).
// Each game's StubProgram numbers (NGB_GAME) and title IDs are its own, and so are the names of its HLE tables and
// replacements: a name registered twice stops the start (d3d/dispatch.cpp), so the rows' order does not matter.
#include "games/modules.h"

#include "build_profile.h"

#include <iterator>
#include <wchar.h>

namespace {

struct GameModule {
    const char *name;           // for the reader
    StubPrograms (*programs)(); // its programs (games.h StubProgram); nullptr: none of the release's (BLACK)
    void (*register_hle)();     // its HLE tables and its own replacements (d3d/dispatch.h)
    bool (*owns)(Game g);                     // whether a game is one of its own
    void (*install)(const GameInstall &g);    // its patches and hooks for a build of its own (install_game); nullptr: none
};

const GameModule kModules[] = {
    {"BLACK", nullptr, register_black_hle, [](Game g) { return g == Game::Black; }, install_black},
    {"Ninja Gaiden", ninja_gaiden_programs, register_ninja_gaiden_hle,
     [](Game g) { return g == Game::NinjaGaidenBlack || g == Game::NinjaGaiden2004; }, install_ninja_gaiden},
    {"Dead or Alive", doa_programs, register_doa_hle,
     [](Game g) {
         return g == Game::DeadOrAlive1 || g == Game::DeadOrAlive2 || g == Game::DeadOrAlive3 || g == Game::DeadOrAliveXtreme;
     },
     install_dead_or_alive},
    // none of its own yet (project/docs/40: each is added when a run shows it is needed)
    {"Tenchu", tenchu_programs, register_tenchu_hle, [](Game g) { return g == Game::Tenchu3; }, nullptr},
};

template <class F> const StubProgram *find_program(F match)
{
    for (const GameModule &m : kModules) {
        if (!m.programs) continue;
        const StubPrograms list = m.programs();
        for (const StubProgram *p = list.data, *end = p + list.count; p != end; p++)
            if (match(*p)) return p;
    }
    return nullptr;
}

} // namespace

void register_game_hle()
{
    for (const GameModule &m : kModules) m.register_hle();
}

int game_modules_owning(Game g)
{
    int n = 0;
    for (const GameModule &m : kModules) n += m.owns(g);
    return n;
}

void install_game(const GameInstall &g)
{
    for (const GameModule &m : kModules)
        if (m.owns(g.profile.game)) {
            if (m.install) m.install(g);
            return;
        }
}

const StubProgram *stub_program(int id)
{
    return find_program([&](const StubProgram &p) { return p.id == id; });
}

const StubProgram *stub_program_for_title(uint32_t title_id)
{
    if (!title_id) return nullptr;
    return find_program([&](const StubProgram &p) { return p.title_id == title_id; });
}

// Only programs under the same launcher.ini key start each other: that key is one folder, one disc (Dead or Alive
// Ultimate's game_dou holds Doa1.xbe and DOA2.xbe). Their file names differ in case on the disc, so case is ignored.
const StubProgram *stub_program_for_xbe(const StubProgram *self, const wchar_t *xbe)
{
    if (!self || !self->xbe || !self->ini_key || !xbe) return nullptr;
    return find_program([&](const StubProgram &p) {
        return p.xbe && p.ini_key && !_wcsicmp(p.ini_key, self->ini_key) && !_wcsicmp(p.xbe, xbe);
    });
}
