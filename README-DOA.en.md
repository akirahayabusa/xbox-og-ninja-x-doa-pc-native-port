[简体中文](README-DOA.md) | **English**

# Dead or Alive · the four original Xbox games

The Dead or Alive games of this collection are the four on the original Xbox:

| | Game | Picture |
|---|---|---|
| DOA1U | Dead or Alive 1 Ultimate | 4:3 |
| DOA2U | Dead or Alive 2 Ultimate | 16:9 / 4:3 |
| DOA3 | Dead or Alive 3 | 16:9 / 4:3 |
| DOAX | Dead or Alive Xtreme Beach Volleyball | 16:9 / 4:3 |

Choose Dead or Alive at the launcher's top left, then the game. Each game has its own program (`Dead or Alive 1 Ultimate.exe`,
`Dead or Alive 2 Ultimate.exe`, `Dead or Alive 3.exe`, `Dead or Alive Xtreme Beach Volleyball.exe`), which can also be run without the launcher.

## Screenshots

Taken while running in this port, in [docs/screenshots/doa/](docs/screenshots/doa/). Single-player pictures were rendered at 2880×1440 and scaled down.

## What each game has

**Games**

- All single-player and versus modes of the four games.
- The two discs of Ultimate hold the same games: install either and both 1 and 2 can be played. When one jumps to the other in the game,
  the other's program takes over.
- The four games share one save area as on the console, so DOA2U finds DOA3's and DOAX's saves. Their caches are kept apart and do not delete each other's.
- The languages the games have: the US discs English and Japanese; Dead or Alive 3's European and Japanese discs also German, French, Spanish
  and Italian (the Asian one has no Japanese). The language follows System language on the Display page.

**Online play (1 and 2 Ultimate only)**

- DOA1U and DOA2U over Insignia: sign-in, quick match, OptiMatch, hosting, friends and world rankings, together with players on the console and in xemu.
  Dead or Alive 3 and Xtreme Beach Volleyball never had online play.
- Voice chat: the PC's microphone and speakers as the Xbox headset.
- The title update Insignia asks for at the first sign-in is downloaded and installed by the game itself; the updated games run from then on.
  The Title update card of the Install page also installs it from a folder another player exported, exports it, or uninstalls it to go back to the disc's programs.

**Controls**

- Up to four players, one for each controller; players 1 to 4 have their own buttons, players 1 and 2 swap with one click, and the launcher shows live
  which controller is whose. All controllers can also play player 1.
- Two players on one keyboard: player 1 on WASD, player 2 on the arrow keys; the keys can be changed (1P keys and 2P keys on the Controls page).

**Picture**

- 16:9 and 4:3; DOA1U is the original 4:3.
- Only the picture settings that work in Dead or Alive are shown: Ninja Gaiden's move flashes, ultrawide shapes and the like are not.

**Your music (DOAX's radio)**

- On the console, songs ripped from CDs play on the RADIO STATION of DOAX's island map. The port does the same: the soundtracks in the saves
  play as they are, and Your music on the Display page takes a folder whose subfolders are albums, in MP3, M4A/AAC, FLAC, WAV or WMA;
  a MUSIC folder copied from a console (with its ST.DB) can be chosen too.
- The game plays only WMA, so other formats are converted once (with Windows' Media Foundation, in the background, two or three seconds a song).
  Once a folder is chosen the launcher says how many songs need it, about how long and how much space, and starts when you agree;
  the progress and the song list are on that row.
- DOAX reads its song list once, when the game starts: start the game once the conversion is done and the radio has them. The radio lists every song, up to the game list's 100 albums.

## Online play notes

- In the game: DOA ONLINE is in MODE SELECT in DOA2U and in the title menu in DOA1U; then sign in with your gamertag.
  At the first sign-in, install the game update when asked (about a minute).
- Do not sign in with one console in two places at once (Ninja Gaiden and Dead or Alive running together, for example).

## Default keys

| | Directions | X Y A B | Triggers | Start |
|---|---|---|---|---|
| Player 1 | W S A D | J K L I | U O | Enter |
| Player 2 | arrow keys | number pad 1 2 3 5 (or `,` `.` `/` `;`) | number pad 4 6 (or `[` `]`) | number pad + (or `'`) |

Ordinary keyboards miss keys when many are held at once; for two players, at least one controller is better.

## Saves

- The saves are in `savedata\Partition1` (the Xbox's own format), shared by the four games; the caches in `savedata\cache_dou`, `cache_doa3`
  and `cache_doax` can be deleted and are made again.
- The European Dead or Alive 3 keeps its saves apart from the US disc's (another title id), so DOA2U does not find them, as on the console;
  the Japanese and Asian discs keep theirs in the same place as the US disc's (see Known issues).
- Saves from another console or from xemu: the games check a save's signature when they load it, and this program signs with another key
  than a console, so after importing them press Re-sign saves on the Saves page. Re-signing is needed for DOA1U's `doasave.sav`, DOA2U's
  `ups.dat` and `br.dat`, the European, Japanese and Asian Dead or Alive 3's `DOA3SAVE.DAT` and DOAX's `doaxuser.dat`; the US Dead or
  Alive 3 signs no save, so its saves work as they are.

## Supported versions

**The original US retail disc images are supported, and Dead or Alive 3's European, Japanese and Asian discs.** The program knows a game by
the SHA-256 of its `default.xbe`; versions not in the table (other Japanese and European images, modified ones) do not run.

| Disc | SHA-256 of `default.xbe` |
|---|---|
| Ultimate, one disc | `07e468c8e535696e69764404427729a11b41fe21233695bb227bcb1ff97fa288` |
| Ultimate, the other | `7d449965fd0a46f64befaad699efea62ccb3b7c9f700497ff6eea726390aad2e` |
| Dead or Alive 3 | `e523dd15d0765899a43a1824c023e0219d129e9a8b41e8213e4e645755d2bfa3` |
| Dead or Alive 3, European (Europe, Australia; English, Japanese, German, French, Spanish, Italian) | `2d1b63b072fdefcd97174afeb28a111ce9443633f3f2a12122a8dea3fca037ab` |
| Dead or Alive 3, Japanese (the same six languages) | `469cb086048020d04fbc45b05fd5c470b479f06013d77d736c0ea11df5de85df` |
| Dead or Alive 3, Asian (Asia, Korea; English, French, German, Spanish, Italian) | `c7a0371905698076e1a70854a46b042cd302c833b742f41b4d368f02671e390e` |
| Dead or Alive Xtreme Beach Volleyball | `053d44e885fa33c1d15d909a533f39dfbd976e97eeaf67e4fdef8438ea7e5c54` |

Ultimate's game update (title id 54430006, `doa2.xbe` and `doa1.xbe`) runs only in the version Insignia hands out.

## Known issues

- Which language a game uses with a system language it does not have was tested only for Korean, Chinese and Portuguese: DOA2U and
  DOAX use English; DOA1U and Dead or Alive 3 do not fail, but their menus' language is not confirmed yet. German, French, Spanish and
  Italian on the US discs are not tested yet.
- The US Dead or Alive 3 and the Japanese and Asian discs keep their saves in the same place (the same title id) in different formats (the
  US one is not signed), so neither takes the other's, as when changing discs on the console; re-signing does not help. Back the saves up on
  the Saves page before playing another of these discs. The European disc keeps its saves apart and is not affected.
- DOA2U's `system.dat` is not re-signed (how it is signed is not known yet); if one from another console is called damaged after importing,
  please report it.

## Future plan

- **LAN play**: players on one network (or a virtual one such as ZeroTier or Tailscale) fight each other without an Insignia account or the internet.
- **Ultrawide**: 16:10, 21:9 and other shapes.
- **Faithful picture**: scene by scene against the console, the differences fixed.
- **Stage reverb**: each stage's reverb from the game's own sound programs.

## Legal

Dead or Alive is a trademark of Koei Tecmo. The launcher's Dead or Alive backgrounds are pictures taken while the games ran in this port;
they are Koei Tecmo's, used only as the interface and documentation of this non-commercial fan port; see `launcher/art/SOURCES.md`.
