// The launcher's games (launcher/src/games.cpp kGames) against the game programs' own tables (loader/src/games/*/programs.cpp
// StubProgram) and the settings' sections (shared/known_games.inc): three lists written by hand that have to say the same
// (docs/46 R4). Run by every build (loader/CMakeLists.txt games_match_test; a failure fails it). What is checked: each
// game's program, the launcher.ini key it is found by and whether that key holds a folder, its default folder, the file it
// starts there, its section of hayabusa.ini; and that no program and no section is without its game.
#include "../launcher/src/app.h" // (the launcher's games.h: first, from its own folder)

#include "games/games.h"

#include <cstdarg>
#include <cstdio>

// What games.cpp refers to of the rest of the launcher, not used here
namespace launcher { App g; }
namespace saves { const SignedPart kSignedFirst20 = {}; }

namespace {

int g_failed;

void fail(const char *fmt, ...)
{
    va_list a;
    va_start(a, fmt);
    printf("games_match_test: FAILED: ");
    vprintf(fmt, a);
    printf("\n");
    va_end(a);
    g_failed++;
}

std::string narrow(const wchar_t *s) // (names in these tables are ASCII)
{
    std::string r;
    for (; s && *s; s++) r += (char)*s;
    return r;
}

void same(const launcher::GameInfo &g, const char *what, const std::string &launcher_has, const std::string &loader_has)
{
    if (launcher_has != loader_has)
        fail("%s: %s: the launcher has \"%s\", the game's program \"%s\" (launcher/src/games.cpp, loader/src/games/*/programs.cpp)",
             narrow(g.key).c_str(), what, launcher_has.c_str(), loader_has.c_str());
}

const char *const kSections[] = {
#define G(section, lacks, keys) section,
#include "known_games.inc"
#undef G
};

} // namespace

int main()
{
    int programs = 0;
    for (const StubPrograms list : {ninja_gaiden_programs(), doa_programs(), tenchu_programs()})
        for (size_t i = 0; i < list.count; i++) {
            const StubProgram &p = list.data[i];
            if (!p.exe) continue; // the development program for any game
            programs++;
            const launcher::GameInfo *g = nullptr;
            for (int k = 0; k < launcher::kGameCount; k++)
                if (narrow(launcher::kGames[k].exe) == p.exe) g = &launcher::kGames[k];
            if (!g) {
                fail("%s: no game of the launcher starts it", p.exe);
                continue;
            }
            same(*g, "launcher.ini's key", narrow(g->folder_key), narrow(p.ini_key));
            same(*g, "hayabusa.ini's section", g->section, p.ini_section);
            same(*g, "what the key holds", g->key_holds_folder ? "a folder" : "a path", p.xbe ? "a folder" : "a path");
            if (p.xbe) same(*g, "the program's file", narrow(g->xbe), narrow(p.xbe));
            same(*g, "its default place", narrow(g->folder) + "\\" + narrow(g->xbe), narrow(p.path_count ? p.paths[0] : L""));
        }
    if (programs != launcher::kGameCount) fail("%d game programs, %d games in the launcher", programs, (int)launcher::kGameCount);
    for (int k = 0; k < launcher::kGameCount; k++) {
        const launcher::GameInfo &g = launcher::kGames[k];
        bool found = false;
        for (const char *s : kSections) found |= !strcmp(s, g.section);
        if (!found) fail("%s: no section [%s] (shared/known_games.inc)", narrow(g.key).c_str(), g.section);
    }
    if (std::size(kSections) != (size_t)launcher::kGameCount) fail("%zu sections, %d games", std::size(kSections), (int)launcher::kGameCount);
    if (g_failed) return 1;
    printf("games_match_test: %d games, the launcher and their programs agree, all passed\n", programs);
    return 0;
}
