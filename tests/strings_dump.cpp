// Every launcher text as each game shows it (S_game: its series' wording, with what its features add), in both languages,
// one line each (line breaks as \n): the before and after of a change to the launcher's text are compared with it
// (docs/48 P36). Not run by the build, not packed.
//   strings_dump <file>
#include "app.h"
#include "strings.h"
#include "games.h"

#include <cstdio>
#include <string>

namespace {

const char *const kNames[] = {
#define X(name, zh, en) #name,
#include "strings.inc"
#undef X
};
static_assert(sizeof kNames / sizeof *kNames == (size_t)Str::Count, "one name for each text");

std::string utf8(const std::wstring &w)
{
    std::string o;
    for (size_t i = 0; i < w.size(); i++) {
        unsigned c = w[i];
        if (c >= 0xD800 && c < 0xDC00 && i + 1 < w.size()) c = 0x10000 + ((c - 0xD800) << 10) + (w[++i] - 0xDC00);
        if (c == L'\n') o += "\\n";
        else if (c == L'\\') o += "\\\\";
        else if (c < 0x80) o += (char)c;
        else if (c < 0x800) o += (char)(0xC0 | c >> 6), o += (char)(0x80 | (c & 0x3F));
        else if (c < 0x10000) o += (char)(0xE0 | c >> 12), o += (char)(0x80 | (c >> 6 & 0x3F)), o += (char)(0x80 | (c & 0x3F));
        else
            o += (char)(0xF0 | c >> 18), o += (char)(0x80 | (c >> 12 & 0x3F)), o += (char)(0x80 | (c >> 6 & 0x3F)),
                o += (char)(0x80 | (c & 0x3F));
    }
    return o;
}

} // namespace

namespace launcher { App g; } // games.cpp's game() reads it; unused here
namespace saves { const SignedPart kSignedFirst20 = {}; } // games.cpp names it (saves.cpp); unused here

#ifdef STRINGS_DUMP_BEFORE // built against a launcher from before S_game (1.2.6's c76f40f): what it showed was S's
std::wstring S_game(Str s, const launcher::GameInfo &) { return S(s); }
#endif

int main(int argc, char **argv)
{
    if (argc != 2) {
        std::fprintf(stderr, "strings_dump <file>\n");
        return 2;
    }
    FILE *f = std::fopen(argv[1], "wb");
    if (!f) return 1;
    for (int k = 0; k < launcher::kGameCount; k++)
        for (Lang lang : {Lang::Zh, Lang::En}) {
            const launcher::GameInfo &game = launcher::kGames[k];
            g_text_series = (int)game.series;
            g_lang = lang;
            for (int i = 0; i < (int)Str::Count; i++)
                std::fprintf(f, "%s %s %s: %s\n", utf8(game.key).c_str(), lang == Lang::Zh ? "zh" : "en", kNames[i],
                             utf8(S_game((Str)i, game)).c_str());
        }
    return std::fclose(f) ? 1 : 0;
}
