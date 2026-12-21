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
