#include "strings.h"

#include "games.h"
#include "strings_parts.h"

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

// A series' own wording of texts strings.inc words for every series. A paragraph two of them share is written once, as a
// part (strings_parts.h); what follows a game's features is joined by S_game.
struct Own {
    Str name;
    Pair text;
};
const Own kNgText[] = {
#define X(name, zh, en) {Str::name, {zh, en}},
#include "strings_ng.inc"
#undef X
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
// In games.h's Series order: Ninja Gaiden, Dead or Alive, Tenchu
const SeriesTable kSeriesText[] = {SeriesTable(kNgText, std::size(kNgText)), SeriesTable(kDoaText, std::size(kDoaText)),
                                   SeriesTable(kTenchuText, std::size(kTenchuText))};
// A new series names its texts here: without its entry its pages would show Ninja Gaiden's (strings.inc's and strings_ng.inc's)
static_assert(std::size(kSeriesText) == launcher::kSeriesCount, "kSeriesText: one entry for each Series (games.h)");

} // namespace

int g_text_series = 0;

const wchar_t *S(Str s)
{
    const int t = g_text_series >= 0 && g_text_series < (int)std::size(kSeriesText) ? g_text_series : 0;
    const Pair &p = *kSeriesText[t].text[(int)s];
    return g_lang == Lang::Zh ? p.zh : p.en;
}

std::wstring S_game(Str s, const launcher::GameInfo &game)
{
    if (s == Str::HelpKeyboard && game.two_boards)
        return std::wstring(S(Str::KeyboardTwo)) + L"\n\n" + S(Str::KeyboardDefaults) + L"\n\n" + S(Str::KeyboardTail);
    if (s == Str::HelpPad && game.pad_ports) return std::wstring(S(Str::PadPlayers)) + L"\n\n" + S(s);
    if (s == Str::ResetControls && game.two_boards) return S(Str::ResetControlsTwo);
    // the defaults named are the settings the game's page shows (an aspect choice, the screen flashes setting)
    if (s == Str::ResetDisplay) return S_with(s, game.aspect_count > 1 ? S(Str::ResetAspect) : L"");
    if (s == Str::ResetGraphics) return S_with(s, game.move_flash ? S(Str::ResetFlash) : L"");
    if (s == Str::HelpResolution) // the game's own picture on the Xbox, which the scale is relative to
        return S_with(s, std::to_wstring(game.buffer_w) + L"\u00D7" + std::to_wstring(game.buffer_h));
    std::wstring t = S(s);
    // a game's update: told once, where updates are (the Online page of a game that goes online, the update cards)
    if (s == Str::HelpOnline && game.online) t += std::wstring(L"\n\n") + S(Str::UpdateFirst) + L"\n\n" + S(Str::UpdateFailed);
    if (s == Str::HelpTu || s == Str::HelpDlc) t += std::wstring(L"\n\n") + S(Str::UpdateFailed);
    if (s == Str::ResetOnline) { // what else the game's Online page has goes back too (prefs.cpp reset_page)
        if (game.upnp) t += S(Str::ResetOnlineUpnp);
        if (game.voice) t += S(Str::ResetOnlineVoice);
    }
    return t;
}

std::wstring S_with(Str s, const std::wstring &what)
{
    std::wstring t = S(s);
    const size_t at = t.find(L"%ls");
    return at == std::wstring::npos ? t + what : t.replace(at, 3, what);
}
