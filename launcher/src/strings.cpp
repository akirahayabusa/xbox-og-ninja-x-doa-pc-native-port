#include "strings.h"

#include "games.h"

#include <iterator>

Lang g_lang = Lang::Zh;

namespace {

// What to do when a game's own update fails, the same for every game: an Xbox game downloads its update to z:\$t, and
// which of the cache partitions 3 to 5 is its Z: depends on what ran before (docs/48 P27). Used in strings*.inc.
#define UPDATE_FAILED_ZH \
    L"游戏里的更新失败（下载中断、装不上、每次开游戏都又要更新）时：先关掉游戏，删掉名为 $t 的文件夹（游戏下载更新用的临时文件夹），再开游戏重新更新。" \
    L"它在存档文件夹的 Partition3、Partition4 或 Partition5 里，哪个里有就删哪个：忍者龙剑传两作直接在存档文件夹下，死或生 1、2 终极版在 cache_dou 下，天诛 参在 cache_tenchu3 下。" \
    L"存档不在这里，删它不影响存档。"
#define UPDATE_FAILED_EN \
    L"If an update fails in the game (the download stops, it does not install, or the game asks for it again every time): close " \
    L"the game, delete the folder named $t (where the game downloads the update to), and start the game again to update. It is in " \
    L"Partition3, Partition4 or Partition5, whichever has one: straight in the save folder for the two Ninja Gaidens, in its " \
    L"cache_dou for Dead or Alive 1 and 2 Ultimate, in its cache_tenchu3 for Tenchu 3. No saves are kept there."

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

std::wstring S_with(Str s, const std::wstring &what)
{
    std::wstring t = S(s);
    const size_t at = t.find(L"%ls");
    return at == std::wstring::npos ? t + what : t.replace(at, 3, what);
}
