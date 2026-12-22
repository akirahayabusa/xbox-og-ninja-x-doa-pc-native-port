// The launcher's text in Simplified Chinese and English.
#pragma once

#include <string>

enum class Lang { Zh, En };
extern Lang g_lang;
// The shown game's series (games.h Series): S() gives its own wording of a text where its series has one
// (strings_doa.inc, strings_tenchu.inc); the first series' is strings.inc itself
extern int g_text_series;

enum class Str {
#define X(name, zh, en) name,
#include "strings.inc"
#undef X
    Count
};

const wchar_t *S(Str s);
std::wstring S_with(Str s, const std::wstring &what); // S(s) with its "%ls" replaced, however long what is (a path)
// S(s) as a game shows it: with what follows from the game's features (two keyboard players, a port for each pad, UPnP,
// voice chat) joined here, the same for every game, so no series writes its own copy of the rest (docs/48 P36).
// g_text_series must be the game's series (as it is for the shown game).
namespace launcher { struct GameInfo; }
std::wstring S_game(Str s, const launcher::GameInfo &game);
