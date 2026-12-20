#include "strings.h"

#include "games.h"

#include <iterator>

Lang g_lang = Lang::Zh;

namespace {

struct Pair {
    const wchar_t *zh, *en;
};

const Pair kText[(int)Str::Count] = {
#define X(name, zh, en) {zh, en},
#include "strings.inc"
#undef X
};

// A series' own wording of texts strings.inc words otherwise
struct Own {
    Str name;
    Pair text;
};
const Own kDoaText[] = {
#define X(name, zh, en) {Str::name, {zh, en}},
#include "strings_doa.inc"
#undef X
};
const Own kTenchuText[] = {
#define X(name, zh, en) {Str::name, {zh, en}},
#include "strings_tenchu.inc"
#undef X
};

// Each text's wording while a series' game is shown: the series' own where it has one, else strings.inc's
struct SeriesTable {
    const Pair *text[(int)Str::Count];
    SeriesTable(const Own *own = nullptr, size_t n = 0)
    {
        for (int i = 0; i < (int)Str::Count; i++) text[i] = &kText[i];
        for (size_t i = 0; i < n; i++) text[(int)own[i].name] = &own[i].text;
    }
};
// In games.h's Series order: Ninja Gaiden (strings.inc), Dead or Alive, Tenchu
const SeriesTable kSeriesText[] = {SeriesTable(), SeriesTable(kDoaText, std::size(kDoaText)),
                                   SeriesTable(kTenchuText, std::size(kTenchuText))};
// A new series names its texts here: without its entry its pages would show Ninja Gaiden's
static_assert(std::size(kSeriesText) == launcher::kSeriesCount, "kSeriesText: one entry for each Series (games.h)");

} // namespace

int g_text_series = 0;

const wchar_t *S(Str s)
{
    const int t = g_text_series >= 0 && g_text_series < (int)std::size(kSeriesText) ? g_text_series : 0;
    const Pair &p = *kSeriesText[t].text[(int)s];
    return g_lang == Lang::Zh ? p.zh : p.en;
}
