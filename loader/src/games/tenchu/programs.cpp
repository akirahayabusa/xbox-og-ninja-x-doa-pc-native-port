// Tenchu 3's program (games.h StubProgram; the stub's NGB_GAME 8). One program for its four games and the European disc's
// start program: launcher.ini [launcher] game_tenchu3 keeps the installed disc's folder, the program its default.xbe there
// (the European disc's starts UK.xbe or France.xbe beside it). The saves: launcher.ini's hdd, else savedata beside the
// program; the cache partitions: cache_tenchu3 in it.
// No wrong-game check (title_id 0): its discs have three title ids (46530005, 41560026, 41560036).
#include "games/games.h"
#include "port_files.h"

#include <iterator>

namespace {

std::string tenchu_not_found(const std::string &path, const std::string &err)
{
    const std::string launcher = kLauncherFile; // shared/port_files.h
    return "找不到天诛的游戏文件。请用启动器（" + launcher + "）安装，或在命令行上给出游戏文件所在的文件夹。\n\n"
           "Tenchu's game files were not found (" + path + ": " + err + ").\n\n"
           "Install the game with the launcher (" + launcher + "), or give the folder holding the game's files on the "
           "command line.";
}

const wchar_t *const kPaths[] = {L"game_tenchu3\\default.xbe"};

const StubProgram kPrograms[] = {
    {8, "Tenchu Return from Darkness.exe", 0, L"game_tenchu3", "tenchu3", L"tenchu3", kPaths, std::size(kPaths), tenchu_not_found,
     nullptr, L"default.xbe", L"savedata", L"tenchu3"},
};

} // namespace

StubPrograms tenchu_programs() { return {kPrograms, std::size(kPrograms)}; }
