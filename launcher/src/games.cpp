#include "games.h"
#include "app.h"

#include <iterator>

namespace launcher {

// Dead or Alive's shapes: 16:9 and 4:3 (hayabusa.ini widescreen; its loader keeps aspect 16:9: docs/07 of its port)
const int kAspectsDoa[2] = {0, 3};
// Tenchu 3's: 4:3 only (it asks for no widescreen picture: BuildProfile::widescreen_flag_43, run/t3_jp5)
const int kAspectsTenchu[1] = {3};

// What the Saves page's re-sign signs (saves.h), from each game's code, checked on saves the game wrote (2026-12-12, the
// DOA session's disassembly):
// - Ninja Gaiden: system.dat and save000.dat, bound to the console, the signature first over the rest;
// - 1 Ultimate: doasave.sav, 1476 bytes, roamable, the signature first (FUN_0004d7c0); and the disc's profiles and battle
//   records, which both games read and write alike (below);
// - 2 Ultimate (FUN_000205a0 / FUN_0001ffa0): ups.dat bound to the console, br.dat roamable, each the signature first;
//   ups.dat is also encrypted with the console's address (doa_profile.h: made again with the port's). Its "T:\system.dat"
//   is a string no code reads (2026-12-22, DOA2.xbe 0x3C2998), so not signed;
// - 3: the European, Japanese and Asian builds' DOA3SAVE.DAT, 15432 bytes, roamable, the signature last over the rest
//   (EU 0x21269 reads, 0x20d1a writes; JP 0x21378, AS 0x21244); the US build's (15376 bytes) is not signed, its size
//   leaves it alone;
// - Xtreme: doaxuser.dat, 11176 bytes, bound to the console, two parts, each after its part's 8-byte checksum, over that
//   part's data from +0x60 (FUN_0001ae60 / FUN_0001a120);
// - Tenchu 3: "saved game.dat" in its "Player&Option" slot, 1096 bytes, roamable, the signature first over the 0x434 bytes
//   after it (2026-12-22: XCalculateSignatureBegin(0) at US 0x584F6 writes, 0x58942 reads; JP 0x5B1F6, UK 0x584A6,
//   France 0x58416 the same code). Ninja Gaiden 2004's other XCalculateSignature uses are its downloads' content check
//   (0x2D7FA8, flag 2) and a random seed (0x2EDDCC), no file; its Japanese demo signs no save.
const saves::Signing kSignNg[] = {{L"system.dat save*.dat", 0, true, &saves::kSignedFirst20, 1}, {}};
const saves::Signing kSignDoa1[] = {{L"doasave.sav", 0x5c4, false, &saves::kSignedFirst20, 1},
                                    {L"ups.dat", 0, true, &saves::kSignedFirst20, 1, true},
                                    {L"br.dat", 0, false, &saves::kSignedFirst20, 1}, {}};
const saves::Signing kSignDoa2[] = {{L"ups.dat", 0, true, &saves::kSignedFirst20, 1, true},
                                    {L"br.dat", 0, false, &saves::kSignedFirst20, 1}, {}};
const saves::SignedPart kDoa3Part = {0x3c34, 0, 0x3c34};
const saves::Signing kSignDoa3[] = {{L"DOA3SAVE.DAT", 0x3c48, false, &kDoa3Part, 1}, {}};
const saves::SignedPart kDoaxParts[2] = {{0x08, 0x60, 0x2178}, {0x21e0, 0x2238, 0x970}};
const saves::Signing kSignDoax[] = {{L"doaxuser.dat", 0x2ba8, true, kDoaxParts, 2}, {}};
const saves::Signing kSignTenchu3[] = {{L"saved*game.dat", 0x448, false, &saves::kSignedFirst20, 1}, {}}; // the space: *

const SeriesInfo kSeries[] = {
    {L"\x5FCD\x8005\x9F99\x5251\x4F20", L"NINJA GAIDEN", 26, Str::SeriesNg, L"last_ng", kBlack},
    {nullptr, L"DEAD OR ALIVE", 25, Str::SeriesDoa, L"last_doa", kDoa2}, // 2 Ultimate first, as its launcher had it
    {nullptr, L"TENCHU", 26, Str::SeriesTenchu, L"last_tenchu", kTenchu3},
};

// Ninja Gaiden's launcher.ini keys hold the default.xbe's path (game, game_ng04), Dead or Alive's the folder (game_dou,
// game_doa3, game_doax): each as its launcher wrote them, so an older launcher.ini keeps working.
const GameInfo kGames[] = {
    [] { // Ninja Gaiden Black
        GameInfo g = {};
        g.series = kSeriesNg; g.key = L"black"; g.section = "black"; g.exe = L"Ninja Gaiden Black.exe";
        g.folder_key = L"game"; g.folder = L"game"; g.xbe = L"default.xbe"; g.title_id = L"5443000d";
        g.backups = L"savedata_backups"; g.log = kLogFile; g.brand = L"NINJA GAIDEN BLACK";
        g.kicker = L"NINJA GAIDEN BLACK  \x00B7  NATIVE PC PORT"; g.tab = Str::ModuleBlack; g.name = Str::GameNameBlack;
        g.title = Str::Title; g.subtitle = Str::Subtitle; g.is_this = Str::GameIsBlack;
        g.help_from_image = Str::HelpFromImage; g.hero = IDR_HERO; g.hero_h = 450; g.extra = Extra::None;
        g.aspects = kAspectShown; g.aspect_count = kAspectCount; g.aspect_note = Str::AspectSoon; g.shadow_pixels = true;
        g.move_flash = true; g.resign = kSignNg; g.online = true; g.xrevive = true; g.same_number = true;
        return g;
    }(),
    [] { // Ninja Gaiden (2004)
        GameInfo g = {};
        g.series = kSeriesNg; g.key = L"ng04"; g.section = "ng04"; g.exe = L"Ninja Gaiden.exe";
        g.folder_key = L"game_ng04"; g.folder = L"game_ng04"; g.xbe = L"default.xbe"; g.title_id = L"54430003";
        g.backups = L"savedata_backups_ng2004"; g.log = kLogFile; g.brand = L"NINJA GAIDEN";
        g.kicker = L"NINJA GAIDEN  \x00B7  NATIVE PC PORT"; g.tab = Str::ModuleNg04; g.name = Str::GameNameNg04;
        g.title = Str::TitleNg04; g.subtitle = Str::SubtitleNg04; g.is_this = Str::GameIsNg04;
        g.help_from_image = Str::HelpFromImageNg04; g.hero = IDR_HERO_NG04; g.hero_h = 450;
        g.extra = Extra::HurricanePacks; g.aspects = kAspectShown; g.aspect_count = kAspectCount;
        g.aspect_note = Str::AspectSoon; g.shadow_pixels = true; g.move_flash = true; g.resign = kSignNg;
        g.online = true;
        return g;
    }(),
    [] { // Dead or Alive 1 Ultimate
        GameInfo g = {};
        g.series = kSeriesDoa; g.key = L"doa1"; g.section = "doa1u"; g.exe = L"Dead or Alive 1 Ultimate.exe";
        g.folder_key = L"game_dou"; g.key_holds_folder = true; g.folder = L"game_dou"; g.xbe = L"Doa1.xbe";
        g.title_id = L"54430006"; g.log = L"doa1.log"; g.brand = L"1 ULTIMATE"; g.resign = kSignDoa1;
        g.kicker = L"DEAD OR ALIVE ULTIMATE  \x00B7  NATIVE PC PORT"; g.tab = Str::TabDoa1; g.name = Str::NameDoa1;
        g.title = Str::TitleDoa1; g.subtitle = Str::SubDoa1; g.is_this = Str::GameIsDoaU;
        g.help_from_image = Str::HelpFromImage; g.hero = IDR_HERO_DOA1; g.hero_h = 506; g.extra = Extra::TitleUpdate;
        g.aspects = kAspectsDoa; g.aspect_count = 2; g.aspect_note = Str::AspectNote; g.tdata_saves = true;
        g.pad_ports = g.two_boards = true; g.online = true; g.voice = true; g.upnp = true;
        return g;
    }(),
    [] { // Dead or Alive 2 Ultimate
        GameInfo g = {};
        g.series = kSeriesDoa; g.key = L"doa2"; g.section = "doa2u"; g.exe = L"Dead or Alive 2 Ultimate.exe";
        g.folder_key = L"game_dou"; g.key_holds_folder = true; g.folder = L"game_dou"; g.xbe = L"DOA2.xbe";
        g.title_id = L"54430006"; g.log = L"doa2.log"; g.brand = L"2 ULTIMATE";
        g.kicker = L"DEAD OR ALIVE ULTIMATE  \x00B7  NATIVE PC PORT"; g.tab = Str::TabDoa2; g.name = Str::NameDoa2;
        g.title = Str::TitleDoa2; g.subtitle = Str::SubDoa2; g.is_this = Str::GameIsDoaU;
        g.help_from_image = Str::HelpFromImage; g.hero = IDR_HERO_DOA2; g.hero_h = 506; g.extra = Extra::TitleUpdate;
        g.aspects = kAspectsDoa; g.aspect_count = 2; g.aspect_note = Str::AspectNote; g.tdata_saves = true;
        g.resign = kSignDoa2; g.pad_ports = g.two_boards = true; g.online = true; g.voice = true; g.upnp = true;
        g.english_for = 1u << 7 | 1u << 8 | 1u << 9; // Korean, Chinese, Portuguese
        return g;
    }(),
    [] { // Dead or Alive 3
        GameInfo g = {};
        g.series = kSeriesDoa; g.key = L"doa3"; g.section = "doa3"; g.exe = L"Dead or Alive 3.exe";
        g.folder_key = L"game_doa3"; g.key_holds_folder = true; g.folder = L"game_doa3"; g.xbe = L"default.xbe";
        g.title_id = L"54430001"; g.log = L"doa3.log"; g.brand = L"3"; g.resign = kSignDoa3;
        g.kicker = L"DEAD OR ALIVE 3  \x00B7  NATIVE PC PORT"; g.tab = Str::TabDoa3; g.name = Str::NameDoa3;
        g.title = Str::TitleDoa3; g.subtitle = Str::SubDoa3; g.is_this = Str::GameIsDoa3;
        g.help_from_image = Str::HelpFromImage; g.hero = IDR_HERO_DOA3; g.hero_h = 506; g.extra = Extra::None;
        g.aspects = kAspectsDoa; g.aspect_count = 2; g.aspect_note = Str::AspectNote; g.tdata_saves = true;
        g.pad_ports = g.two_boards = true;
        return g;
    }(),
    [] { // Dead or Alive Xtreme Beach Volleyball
        GameInfo g = {};
        g.series = kSeriesDoa; g.key = L"doax"; g.section = "doax"; g.exe = L"Dead or Alive Xtreme Beach Volleyball.exe";
        g.folder_key = L"game_doax"; g.key_holds_folder = true; g.folder = L"game_doax"; g.xbe = L"default.xbe";
        g.title_id = L"54430007"; g.log = L"doax.log"; g.brand = L"XTREME";
        g.kicker = L"DEAD OR ALIVE XTREME  \x00B7  NATIVE PC PORT"; g.tab = Str::TabDoax; g.name = Str::NameDoax;
        g.title = Str::TitleDoax; g.subtitle = Str::SubDoax; g.is_this = Str::GameIsDoax;
        g.help_from_image = Str::HelpFromImage; g.hero = IDR_HERO_DOAX; g.hero_h = 506; g.extra = Extra::None;
        g.aspects = kAspectsDoa; g.aspect_count = 2; g.aspect_note = Str::AspectNote; g.tdata_saves = true;
        g.resign = kSignDoax; g.pad_ports = g.two_boards = true; g.soundtracks = true;
        g.english_for = 1u << 7 | 1u << 8 | 1u << 9; // Korean, Chinese, Portuguese
        return g;
    }(),
    [] { // Tenchu 3 (project/docs/40): its Japanese (and that one in Chinese), US and European discs. As its program (loader games/tenchu/programs.cpp):
         // launcher.ini game_tenchu3 holds the folder, the program its default.xbe (the European one starts UK.xbe or
         // France.xbe by the console's language). A port for each pad and two keyboard players (its co-op and
         // versus; loader games/tenchu/tenchu.cpp), no communicator; Xbox Live: the Online switch (the user signed in to Insignia and saw the
         // leaderboards on the US disc, 2026-12-13, run/t3_online), no UPnP (no matches between players known);
         // its saves' re-sign (kSignTenchu3); the US disc's title screen behind it
        GameInfo g = {};
        g.series = kSeriesTenchu; g.key = L"tenchu3"; g.section = "tenchu3"; g.exe = L"Tenchu Return from Darkness.exe";
        g.folder_key = L"game_tenchu3"; g.key_holds_folder = true; g.folder = L"game_tenchu3"; g.xbe = L"default.xbe";
        g.title_id = L"46530005"; g.log = L"tenchu3.log"; g.brand = L"RETURN FROM DARKNESS";
        g.kicker = L"TENCHU 3  \x00B7  NATIVE PC PORT"; g.tab = Str::TabTenchu3; g.name = Str::NameTenchu3;
        g.title = Str::TitleTenchu3; g.subtitle = Str::SubTenchu3; g.is_this = Str::GameIsTenchu3;
        g.help_from_image = Str::HelpFromImageTenchu3; g.hero = IDR_HERO_TENCHU3; g.hero_h = 506; g.extra = Extra::None;
        g.buffer_w = 640; // all four programs, the European disc's (PAL) too: run/t3_snd7, t3_us1, t3_eu2, t3_fr2
        g.aspects = kAspectsTenchu; g.aspect_count = 1; g.aspect_note = Str::AspectNoteTenchu3;
        g.pad_ports = g.two_boards = true; g.online = true; g.resign = kSignTenchu3;
        return g;
    }(),
};
// A game or a series without its entry stops the build (it would be one of zeros)
static_assert(std::size(kSeries) == kSeriesCount, "kSeries: one entry for each Series (games.h)");
static_assert(std::size(kGames) == kGameCount, "kGames: one entry for each GameId (games.h)");

const GameInfo &game() { return kGames[g.module]; }
const SeriesInfo &series() { return kSeries[game().series]; }

int game_by_key(const wchar_t *key)
{
    for (int i = 0; i < kGameCount; i++)
        if (!wcscmp(key, kGames[i].key)) return i;
    return kBlack;
}

#pragma warning(push)
#pragma warning(error : 4062) // an edition without its game stops the build (it would open Ninja Gaiden Black)
unsigned games_of(install::Edition e)
{
    using install::Edition;
    switch (e) {
    case Edition::None: return 0;
    case Edition::Ng04:
    case Edition::Ng04Europe:
    case Edition::Ng04JpDemo: return 1u << kNg04;
    case Edition::Ultimate: return 1u << kDoa1 | 1u << kDoa2;
    case Edition::Doa3:
    case Edition::Doa3Europe:
    case Edition::Doa3Japan:
    case Edition::Doa3Asia: return 1u << kDoa3;
    case Edition::Xtreme: return 1u << kDoax;
    case Edition::Tenchu3Japan:
    case Edition::Tenchu3Chinese:
    case Edition::Tenchu3Us:
    case Edition::Tenchu3Europe: return 1u << kTenchu3;
    case Edition::X21:
    case Edition::X21Jp:
    case Edition::BasicX2:
    case Edition::Us:
    case Edition::JapanKorea:
    case Edition::Europe: return 1u << kBlack;
    }
    return 0;
}
#pragma warning(pop)

int first_game(unsigned games)
{
    for (int i = 0; i < kGameCount; i++)
        if (games & 1u << i) return i;
    return kBlack;
}

int game_for(unsigned games)
{
    if (games & 1u << g.module) return g.module;
    const int first = first_game(games);
    const GameId s = kSeries[kGames[first].series].first;
    return games & 1u << s ? s : first; // Ultimate's disc: 2 Ultimate, as its launcher
}

// The discs whose saves are under a title of their own, not their game's title_id: Dead or Alive 3's European disc (its
// launcher's game_title); Tenchu 3's US and European discs (their XBE certificates' title ids, project/docs/39)
const struct {
    install::Edition edition;
    const wchar_t *title;
} kOwnTitles[] = {{install::Edition::Doa3Europe, L"4D53002D"},
                  {install::Edition::Tenchu3Us, L"41560026"},
                  {install::Edition::Tenchu3Europe, L"41560036"}};
std::wstring saves_title()
{
    for (const auto &t : kOwnTitles)
        if (g.game_edition == t.edition) return t.title;
    return game().title_id;
}
const saves::Signing *save_signing() { return g.game_edition == install::Edition::Doa3 ? nullptr : game().resign; }

} // namespace launcher
