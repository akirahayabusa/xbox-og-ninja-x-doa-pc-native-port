[简体中文](README-Ninja-Gaiden.md) | **English**

# Ninja Gaiden Black · Ninja Gaiden (2004)

These are the notes on the two Ninja Gaiden games of [XBOX OG NINJA×DOA PC Launcher](README.en.md). The launcher, installing, the shared settings, getting ready for online play, running on Windows and Linux and building are in [README.en.md](README.en.md).

An unofficial native Windows port of *Ninja Gaiden Black* and *Ninja Gaiden* (2004) (original Xbox). Black: the original US, Japan / Korea and
European releases, and the basic edition va-zh-x2 and the Hurricane editions vb-zh-x2.1 / vb-jp-x2.1 made from it. 2004: the US and European
discs (each with its online update), the Japanese shop demo and the Hurricane Packs.

The game program (`Ninja Gaiden Black.exe`; for 2004 `Ninja Gaiden.exe`) loads your own `default.xbe` and runs the original x86 game code directly on the PC; the Xbox kernel,
Direct3D 8, DirectSound and the other system parts are reimplemented on the PC by the loader (HLE). The game code is
not interpreted instruction by instruction, and it is never modified on disk.

This project is a fork of [black-pc](https://github.com/Spark198rus/black-pc), the native port of BLACK (Chinese
name 《黑煞》: Criterion / EA's 2006 first-person shooter, **not Ninja Gaiden Black**); it adds
support for the Ninja Gaiden main program and the programs it launches to that loader. The original BLACK NTSC-U
support is kept.

**You need your own copy of the game.** This repository contains no game code or data and no Microsoft XDK code.

## Screenshots

From the game's own attract demo (it plays when the title screen is left alone) and from saves, rendered at 1440 lines and scaled down.

**Title screens** (16:9)

Ninja Gaiden Black, Hurricane vb-zh-x2.1 · Ninja Gaiden Black, original US release · Ninja Gaiden (2004)

<p>
<img src="docs/screenshots/black_title.jpg" alt="Hurricane title" width="32.3%">
<img src="docs/screenshots/black_us_title.jpg" alt="Original US title" width="32.3%">
<img src="docs/screenshots/ng04_title.jpg" alt="2004 title" width="32.3%">
</p>

**Ninja Gaiden Black** (16:9)

<p>
<img src="docs/screenshots/black_ruins.jpg" alt="A fiend in the ruins" width="32.3%">
<img src="docs/screenshots/black_ninpo.jpg" alt="Ninpo" width="32.3%">
<img src="docs/screenshots/black_railyard.jpg" alt="The military base rail yard" width="32.3%">
</p>

**Screen shapes** (Ninja Gaiden Black, the same moment): 4:3, 16:9, 16:10, 21:9. At 21:9 the picture is wider and the HUD sits at the sides; 16:10 keeps the 16:9 layout.

4:3 · 16:9

<p>
<img src="docs/screenshots/black_4x3.jpg" alt="4:3" width="41.6%">
<img src="docs/screenshots/black_16x9.jpg" alt="16:9" width="55.4%">
</p>

16:10 · 21:9

<p>
<img src="docs/screenshots/black_16x10.jpg" alt="16:10" width="39.5%">
<img src="docs/screenshots/black_21x9.jpg" alt="21:9" width="57.5%">
</p>

**Ninja Gaiden (2004)**: 16:9, 4:3, 21:9 and the menu.

16:9 · 4:3

<p>
<img src="docs/screenshots/ng04_16x9.jpg" alt="2004 16:9" width="55.4%">
<img src="docs/screenshots/ng04_4x3.jpg" alt="2004 4:3" width="41.6%">
</p>

21:9 · Menu

<p>
<img src="docs/screenshots/ng04_21x9.jpg" alt="2004 21:9" width="55.1%">
<img src="docs/screenshots/ng04_menu.jpg" alt="2004 menu" width="41.9%">
</p>

## Supported builds

The loader identifies the build by the XBE's SHA-256 and does not run any other. The values below are the programs as the disc holds them; extract-xiso, when it makes a trimmed image, by default changes one byte of the XDK start-up check in each program (to skip the disc check), so those files hash differently. The launcher and the loader put that byte back before checking, so both full redump images and extract-xiso images are recognised (from 1.2.2, for every game). Six disc images are supported: the
original US, Japan / Korea and European releases, and three editions made from the US one by 哈雅布撒 (Hayabusa).

| Main program `default.xbe` | Language | Bundled programs | SHA-256 |
|---|---|---|---|
| Original US release NINJA GAIDEN BLACK (NTSC-U) | English | 2 arcade | `df1d2af0154d771f42b77ec4df03a862417ac457ff0d39fec846c40cb55ffbda` |
| Japan / Korea release NINJA GAIDEN Black | English / Japanese | 2 arcade | `667b6c04e0952ebf39848ea59ab8f8457ae3136c3d115f268557d861eeade6ce` |
| European release NINJA GAIDEN Black | English, French, German, Spanish, Italian | 2 arcade | `b61f6eb5fba029aa39a688c6300661c35d69d618afd1c7b6a1573f989480d618` |
| Basic edition va-zh-x2 | Chinese / English | 2 arcade | `00cef52546618eb0149d7895f9042403e95f361b5483aac38933e799c67a50e1` |
| Hurricane edition vb-zh-x2.1 | Chinese / English | 2 arcade + 2 SNES | `aa3c5bec2923f83ccb37fe6a63ea5516b26d477b53c679a1620d19e4a8e4e8f6` |
| Hurricane edition vb-jp-x2.1 | Japanese / English | 2 arcade + 2 SNES | `535778c8a4623195c8f320b85d2d139f20ff13c020d40150adaed54cfdeffc38` |

The three editions are the US `default.xbe` patched: the same sections at the same addresses, the Direct3D, DirectSound
and other library sections byte for byte identical, and no change at an address the loader uses, so all four share
the same tables and fixes. The Japan / Korea release is the US disc signed again for its region (Redump's "Ninja Gaiden
Black (Japan, Korea) (En,Ja)"): code and every game file byte for byte the US release's, only the programs' certificates
and signatures differ; it uses the same tables too. The European release (Redump's "Ninja Gaiden Black (Europe)
(En,Fr,De,Es,It)") is the same source compiled again for five languages: the functions in the same order, every
address moved; its tables and addresses are carried over from the US builds' by matching code and checked one by one
(project/docs/13). Ⓐ cancels its Xbox Live boxes as
in the other builds (checked in its code, not yet tried online); the main menu has the EXIT GAME row too (in English
in every language, as the box; its letters are the menu's own). The bundled programs are identical in every build:

| Bundled program | SHA-256 |
|---|---|
| `NinjaTomoe.xbe` (bundled with the original release, Japanese) | `2aff93ad098b3b5762d294d9c17a44c36d04bfa31843e413cf5e2963f14282ff` |
| `NinjaTrilogy.xbe` (bundled with the original release, US) | `31f8efd073abba2ac339ee44f4b13011844afc470b166f826dc12f6b79ff5621` |
| `NinjaFCJ.xbe` (SNES trilogy, Japanese, added by the Hurricane editions) | `7ecddefd50668d7a7bd62a5f35b2febe675414b835f9fd6b7d26c3492dd902bb` |
| `NinjaFCU.xbe` (SNES trilogy, US, added by the Hurricane editions) | `1625808d6193d7bf3005bbdb29beb22f7400825664c3dab9897ec8d16c8cdf47` |

The launched programs are entered from the main menu's arcade and SNES entries: the game calls `XLaunchNewImage`, and
the loader restarts itself with the same options and loads the target XBE.

## Ninja Gaiden (2004)

From 2.0.0 the port also runs the first Ninja Gaiden (2004, the US disc 1.02.04) and its Hurricane Packs. Switch the
launcher to "2004" at the top left; the game installs into a folder of its own, apart from Black.

| Program | What | SHA-256 |
|---|---|---|
| `default.xbe`, disc 1.02.04 | runs without the Hurricane Packs | `86c23d787ecf9f6400b9378544a49b62cfdd478dc04d6ef01ceed2a6429e84c0` |
| `$u\default.xbe`, update 1.06.04 | installed with the packs; runs instead once installed (as on the console) | `86475ba502c0e7f147334b167041c3fd310f8fb34f9e77b0ee6e6866e0764ee3` |
| `downloader.xbe`, disc / update | the Xbox Live downloader behind "NEW NOTICE!" in the Master Ninja Tournament | `3bc7c979…` (disc) / `a99574a8…` (update) |
| `NinjaTomoe.xbe` / `NinjaTrilogy.xbe` | the bundled SNES trilogy | `a8f6a2e4…` / `e4fcb8ac…` |

Both the redump image of the US disc ("Ninja Gaiden (USA, Asia) (En,Ja)") and an extract-xiso image of it work (see the note at the start of "Supported builds"); updating to 1.06 online works the same.

The European disc 1.10.05 (Redump's "Ninja Gaiden (Europe, Australia) (En,Ja,Fr,De,Es,It)") runs too: its `default.xbe` is `369edf728cf4f5ae850d42918af82530548359936bc1e3ef8d1646b52a8e0179`, and its SNES trilogy `NinjaTomoe.xbe` / `NinjaTrilogy.xbe` are builds of its own (`bfc9bcd7…` / `18bae5e5…`). EXIT GAME on the title menu works on it too, and Ⓐ cancels the Xbox Live boxes (checked in its code, not yet tried online); the European disc has its own update 1.14.05: when it starts online the game downloads and installs it from Insignia by itself (as on the console) and runs it from then on, and the packs download in the tournament's "NEW NOTICE!" (tried 2026-12-10: the update, the download and the game afterwards all work). The first Hurricane Packs installer has only the US disc's update 1.06: for the European disc the launcher installs its packs alone; the second installer has the European 1.14 and installs it.

The Japanese shop demo (Redump's "Ninja Gaiden (Japan) (Demo)", title 54438003, 1.00.32, built 2004-01-21, a month before the US disc) runs too: its `default.xbe` is `74444adbcb245694db22250024ef245d49e5dc2308755a48080238067d0b49ee`, with no bundled programs. It is a build of its own, its tables and addresses carried over from the US disc by code matching and checked; the warnings, the Book of Genesis, the waterfall stage and the pause menus all play. Its menus are not the disc's: no EXIT GAME row (close the window or press Alt+F4), no online play, no extra content. The launcher installs it from the 7.8 GB redump image or the about 0.9 GB extract-xiso image (from 1.2.2), about 0.9 GB of files.

- **Hurricane Packs**: the Hurricane Packs card on the launcher's Install page takes two installers: the first, "Ninja Gaiden DLC
  Installer" (extract it, then pick it or the `content` inside with "Choose folder"), and the second, "Ninja Gaiden DLC" (Downloadable
  Content Installer v2: pick the extracted folder, or pick its image "Ninja Gaiden UPD&DLC" `.iso` itself with "Choose image", no
  extracting). It installs onto the game's hard disk only the installed disc's own update (US 1.06, European 1.14; the first installer has
  1.06 only), and the packs and notices, which serve both; the game then starts with the update. The card names whose update is on the
  hard disk and marks one that is not the installed disc's. The same card's Uninstall list shows what is installed (the update, packs 1
  and 2, notices) and deletes the one chosen after asking. Export copies the installed update and all content into a folder in the first
  installer's layout; another player chooses that folder on the same card to install it.
- **Updating to 1.06 online**: without the Hurricane Packs, the Master Ninja Tournament asks for the update; yes runs
  the disc's Xbox Live updater, which downloads update 1.06 from Insignia, installs it and goes back to the game
  (from 2.0.1). The updater draws with the Xbox dashboard's fonts, copied the first time from the xemu hard disk
  image registered on the Online page. If the update fails, OK goes back to the game.
- **Master Ninja Tournament**: needs online play (Insignia, as in Black; see "Online" below). The packs are signed for
  this PC when the game starts, so packs installed elsewhere work too.
- **NEW NOTICE!**: opens the Xbox Live downloader, which downloads notices and other content from Insignia and goes
  back to the game. The downloader has no sound.
- **Exit game**: the title menu has a last row, EXIT GAME (its letters cut from the menu's own words), that asks "Exit
  the game?" in the game's own box.
- Black's fixes (widescreen, 16:9 movies on 21:9, the load timing) apply to 2004 as well.

## Status

Each item's verdict and evidence are in `project/docs/06_功能验证矩阵.md` (feature verification matrix).

- **Localization**: title, main menu, save / load pages, pause menu / weapons / move lists, chapter title cards,
  opening CG and in-engine cutscene subtitles, results screen, items / shop / map / dialogue: all verified.
- **Hurricane features**: both modes of 交差之法, the Armlet of Tranquility (宁静腕轮), costume selection with the
  left trigger, the Kitetsu blade's health drain (妖刀鬼彻), a second playthrough keeping the golden scarabs, the
  Talisman of Rebirth switch (还魂护符), bow crosshair / view, Mission Mode: all verified in play.
- **Launched programs**: the arcade and SNES versions are playable from the main menu.
- **Exit game**: the main menu has a last row, 退出游戏 (EXIT GAME on the English menus), that asks "Exit the game?" in
  the game's own confirmation box: Ⓐ yes returns to the desktop, Ⓑ no goes back to the menu.
- **Online leaderboards (optional)**: with a console and account registered with Insignia, sign in inside the game and
  see the real leaderboards: in Black's Ranking menu (tested), in 2004's MASTER NINJA TOURNAMENT. The console can be imported from xemu, or made and registered in the port
  without xemu (from 2.2.0). Off by default; see "Online" below.
- **Saves**: saving, loading and loading back the same slot verified. Saves are in the standard Xbox format; copied
  into xRevive's save folder they load directly (tested). Saves are signed with the same console key whether online
  play is on or off, so switching it no longer shows Damaged Game. The launcher's Saves page re-signs saves from
  another Xbox, from xemu, from another player, or made with online play on in earlier versions, for this PC (backed
  up first).
- **Sound**: a software DirectSound mixer on XAudio2, with reverb.
- **Performance**: in a chapter 1 battle, an average frame time of 10.45 ms on Intel Iris Xe integrated graphics
  (the 60 fps budget is 16.68 ms; r178, `project/docs/05_音频输入存档.md`).
- **Input**: Xbox and other XInput controllers, plus PS3 / PS4 / PS5 controllers, the Switch Pro Controller, Joy-Cons and DirectInput pads (through SDL3); all with rumble.
- **System language**: the launcher's Display page (Console) offers the original Xbox's nine system languages (English by default); games pick their default text from it. It applies to Black and 2004, every image. Keep English for the Chinese editions.
- **Audio settings**: the same Console card has all of the original Xbox dashboard's audio options: mono / stereo (default) / Dolby Surround (the rear matrixed into the two channels, for a Pro Logic receiver), and the digital output's Dolby Digital and DTS (5.1 out: front left / right, centre, LFE, back left / right; Windows folds it for fewer speakers). Black's original plays its music and movie sound almost silent on 5.1 (its volumes multiplied by ten); the port fixes that.

### Original-game defects fixed

These also happen on the Xbox; the port fixes them. Each fix can be switched back live for comparison
(`project/docs/07_证据盘点.md`, the evidence ledger):

- Chapter 2 water: black / white jagged edges, and stretched stripes when the camera is at the water line (a
  per-vertex division moved to per pixel).
- Lava rooms: a black bar down the right (the screen copy one column short), a white blob in the heat haze, and a
  blurred band at the right edge.

### Smoothness: no hitch the first time an area shows (2.2.31)

Before, after every start, the first time an area or a cutscene showed cost a hitch (one frame of 30-280 ms). Each
cause was found and handled on its own; each can be switched off to compare. Tested on an RTX 3060 and on Iris Xe
integrated graphics (D3D9On12) with the attract demo and the performance recorder, every setting at least twice,
interleaved; changes to the picture also checked at high render scales (x8 on the RTX 3060, x4 on the Iris Xe).

| Cause | What the port does | Switch | Result |
|---|---|---|---|
| A shader compiled the first time it is used (2-40 ms each) | the package carries a shader seed, `shader_seed.bin` (429 entries), made at start | - | a new player's first start: worst frame 282 -> 113 ms (Iris Xe) |
| The game's own vertex programs (translated game code, not shippable) | only where they are in `default.xbe`, `vertex_programs.bin` (7 programs, checked in all 7 builds); at start they are read from the player's own copy and compiled | - | the attract demo's first scene: 17-23 ms of compiling gone |
| The graphics driver builds an internal program at a draw state's first draw (NVIDIA's fixed-function pipeline above all) | the draw states the game uses are recorded and all drawn once at start on a 16x16 target, `draw_states.bin` (8,339 states) | `--no-draw-warm` | area entry 47-52 -> 26 ms (RTX 3060); at x8 the 49-54 ms hitch gone |
| The driver stalling when a burst of new textures is made (34-40 ms) | a texture pool by size and format (24 MB) made ahead and refilled in the idle wait for vblank | `--no-tex-pool` | texture time in those frames 32-36 -> 1.3-3.5 ms (RTX 3060) |
| D3D9On12 waiting for new memory at the first 3D scene | the draw ring buffers are three sets used in turn and written at device creation; a forced rebuild remakes only the targets that changed | `--ring-discard` (old way) | worst frame 55-138 -> 40-45 ms (Iris Xe) |
| The port's own pixel shaders compiled at every start | through the shader cache and in the seed | - | area entry 43 -> 29 ms (Iris Xe) |
| A cutscene's first frame computing 10 ripple textures on the CPU (2.5 ms each) | kept by their arguments in `cache\cpu_textures.bin`, then copied; byte for byte the game's own | `--no-cpu-tex`, `--cpu-tex-verify` | that frame 38-56 -> 9 ms (RTX 3060), 35-36 -> under 24 ms (Iris Xe) |
| New shaders the seed does not have | an optional compile budget: shaders past it compile on background threads and their draws wait | `--compile-budget MS` (off) | cold cache worst frame 237 -> 98 ms, but about 4 frames miss pieces, so off by default |

**Where the seeds come from**: the title, the attract demo, and a recorded play of chapters 1-2 by the author (33
minutes, 2026-11-15). In that play only two frames took over 50 ms: one shader the seed did not have then (now in it),
and the game tidying its hard-disk cache on leaving the main menu (see Known issues). Checked against that play's
records, all three seeds cover 100%. Chapter 3 on has not been recorded yet; anything the seed lacks costs one hitch the
first time, then the player's own cache keeps it.

**Cost**: every start spends a little longer drawing the states (NVIDIA keeps no such D3D9 programs on disk, so it is
done at every start). Start to frame 60: RTX 3060 about 3.03 -> 3.33 s, Iris Xe about 1.9 -> 2.1 s. Frame times in play
(median, p99) are as before.

**Tools** (for development): `tools/make_shader_seed.py`, `tools/make_vsh_seed.py`, `tools/make_draw_seed.py`,
`tools/make_texture_seed.py` make the seeds; `--check` tells how much of a test run a seed covers. Changing a shader
generator's HLSL text (even a space) makes players' caches and the seed miss: run `make_shader_seed.py --check` on a
fresh cache before a release.

### Other changes (2.2.31)

- The saved volumes at a cold start: before, every start put the music, effects and voice volumes back to the default
  60, and a player who had changed them was asked "Apply changes to the sound settings?" at the title every time. Now
  the saved volumes apply from the start (after ngbrecomp 0.9.54 #182). `--no-saved-volumes` keeps the console's way.

### 2.2.32: the seeds completed, a new player's last first-start spike, what was looked into

**What changed**

| Item | What the port does | Switch / tool | Measured |
|---|---|---|---|
| A new player's last fixed first-start spike: the game computing 10 ripple textures on the CPU before a cutscene (a frame of ~40 ms) | the package carries a ripple texture seed, `cpu_textures.bin` (data the game's code computes, no code; the author agreed); read before the player's own file | `tools/make_cputex_seed.py`; `--no-cpu-tex` still turns the whole cache off | from an empty cache: frames over 33 ms 1 a run -> 0, worst 40-41 -> 28-32 ms (RTX 3060). The five Black builds and NG2004's disc and title update have the same constants and share these 10 |
| MSAA players learning the seed's states again (the records held the sample count and the multisampled depth format) | draws on multisampled targets recorded as without MSAA; the merge tool converts older recordings the same way | - | experiment: with MSAA 2x, replaying only the non-MSAA forms kept the area entry smooth (RTX 3060 no frame over 33 ms, 3 without the replay; Iris Xe no difference): the drivers' programs do not depend on MSAA. Since: the attract demo with MSAA learns 19 new states (20 without); a chapters 1-4 MSAA recording had 4,417 of the seed's |
| The port's own shaders missing for some settings (MSAA's copy, the resolves at other scales: 12) | a test option compiles every variant once into the seed | `--compile-port-shaders` | MSAA 2/4/8 and scale 8 compile none any more; box resolve AT 5 needs 655 of ps_2_a's 512 slots and goes to the old resolve as designed, its "does not compile" record is in the seed |
| NG2004's title update (the one the Hurricane Packs use) not covered by the vertex program seed | that program given to the tool too | `tools/make_vsh_seed.py --xbe` | title update 0 of 7 -> 7 of 7 |
| NG2004 not applying its saved volumes at a cold start (Black's problem, other encoding and save offsets) | the signature takes both encodings and works the offsets out | `--no-saved-volumes` | one place each in the disc, the title update and the six Black builds; a volume set to 39 read back at the next cold start (60 before), no question at the title (the author) |
| Seam fill | off by default (the author's choice) | launcher / `hayabusa.ini seamfill = 1` | players whose hayabusa.ini already holds seamfill keep it |
| The compile budget (2.2.31's command-line option) | an experimental switch as the launcher's last Graphics row, off by default (the author's choice); on, a frame compiles at most 4 ms at once and the rest go to background threads, their draws waiting | launcher / `hayabusa.ini compile_budget = 4` (`-1` off); `--compile-budget` still wins | a first visit to what the seed does not cover (2004, later chapters) stutters less, but a few frames may miss pieces (about 4 measured) |

**The seeds now**: 441 shaders, 16,679 draw states, 194 texture shapes (the 24 MB cap), 7 game vertex programs, 10 ripple textures. From the
title, the attract demo and the author's plays of chapters 1-2 (11-15) and 1-4 (11-16, MSAA 2x); each source checked with `--check`: 100%.
Cost at start, to frame 60: RTX 3060 about 3.0 -> 3.1 s, Iris Xe about 2.2 -> 2.3 s; frame times in play unchanged (Iris Xe, 3 runs each,
interleaved).

**Looked into, not the port or ruled out** (each measured, 2026-11-16):
- Every graphics setting (MSAA 2/4/8, soft shadows, FXAA, seam fill, render scale 1/2/8, native, effects at Xbox size, shadows 1/16, 21:9 /
  16:10 / 4:3, anisotropic filtering, vsync, the overlay) run from an empty cache: no game shader compiled, no frame over 50 ms. (A first
  sweep ran every configuration with the defaults, because `--background` reads no hayabusa.ini; withdrawn, rerun with `--set`, each run's
  settings checked in its log.)
- The small hitches left: after the replay, 10-20 draw calls of 1-11 ms per 170 s (frames of 20-32 ms, none over 33 ms), nearly all
  fixed-function. Ruled out: states the replay missed (every one "replayed at start"), new textures (mostly uploaded hundreds of frames
  before, the slowest had none bound), low GPU clocks (locked at 1,800 MHz they stayed, the GPU 10-20% busy), the driver's program cache
  overflowing (replaying only the 1,865 states used gave the same as all 16,679). Taken as the NVIDIA driver's own work. Without the
  replay: 50 of them and 3 frames over 33 ms.
- A few 50-108 ms hitches in the sweep: none in 6 reruns of those settings nor in 20+ default runs; interference during the tests.
- One 40-60 ms frame early on the Iris Xe: the performance recorder (`--perf-at`) starting on the render thread; players never use it.

**Test options** (new in 2.2.32): `--set key=value` (any hayabusa.ini setting, also in background runs; the settings line in the log now
gives soft shadows and MSAA too), `--compile-port-shaders`. `--hitch-detail` writes each slow draw's replay status and how many frames ago
its textures were uploaded; its GPU timestamps show when the driver handed the GPU its commands, not the GPU's work.

**Recording seeds while playing**: add to launcher.ini in the game folder
`args = --vsh-record "<game folder>\vsh_record.bin" --hitch-detail`, play, then give the author `cache\shaders\`,
`cache\draw_states.bin`, `cache\texture_pool.txt`, `cache\cpu_textures.bin`, `vsh_record.bin` and `logs\hayabusa.log` -- **before
updating to a new version**: a new version drops the draw states learned locally.

### 3.0.0: every retail region, the European online update, the Japanese shop demo, the second Hurricane Packs installer

From 2.3.1.2 to 3.0.0 (the 3.0.0t test build included). Picture, frame pacing, sound and saves work as before.

**Newly supported builds** (told by the SHA-256 of `default.xbe`; see "Supported builds" and "Ninja Gaiden (2004)" above):

| Game | Build | Notes |
|---|---|---|
| Black | the Japan / Korea release (Redump "Ninja Gaiden Black (Japan, Korea) (En,Ja)") | the US code signed again; every US fix applies |
| Black | the European release (Redump "Ninja Gaiden Black (Europe) (En,Fr,De,Es,It)") | compiled again for five languages, every address moved; its tables and addresses carried over by code matching and checked one by one; EXIT GAME on the main menu, Ⓐ cancels the Xbox Live boxes |
| 2004 | the European disc 1.10.05 (Redump "Ninja Gaiden (Europe, Australia) (En,Ja,Fr,De,Es,It)") | its main program and both SNES trilogy programs are builds of its own; EXIT GAME, Live boxes |
| 2004 | the European update 1.14.05 | the European disc downloads and installs it from Insignia when it starts online and runs it from then on (tried online by the author) |
| 2004 | the Japanese shop demo (Redump "Ninja Gaiden (Japan) (Demo)", 2004-01-21) | one playable stage; no online play, saves or bundled programs |

**Online and updates**

- **The update is chosen as the console chooses it**: the update in `TDATA\<title>\$u` on the hard disk runs instead of the disc's program
  only when it is a known update of the same game and program, for the same region, and newer. The US disc only ever takes 1.06.04,
  the European disc only 1.14.05.
- **No endless restarting**: when the game asks for an update the port does not run (unknown, another region, not newer), a message in
  Chinese and English says which file and why, and that deleting `$u` and updating online again fixes it; then the program ends.
- **The European online update finishes**: like the US disc's, the European image's two programs have one start-up check byte changed,
  so the update's patches did not fit: only half of it was made and the game asked to update at every start. The programs are now put
  back as signed before the updater reads them.

**Hurricane Packs**

- **The second installer works**: "Ninja Gaiden DLC" (Downloadable Content Installer v2; also as the image "Ninja Gaiden UPD&DLC"), with
  the US update 1.06, the European update 1.14, Hurricane Packs 1 and 2 and three tournament notices. Pick the extracted folder, or pick
  the `.iso` itself with the new "Choose image" button, no extracting. The first installer, "Ninja Gaiden DLC Installer", works as before.
- **Both images work**: "Ninja Gaiden UPD&DLC NTSC&PAL" and its "繁中乱码修复" (Traditional Chinese text fix) edition differ only in the
  installer's own font; the updates and packs are byte-identical and install the same files.
- **Where they go**: as on the console, onto the Xbox hard disk with the saves, `TDATA\54430003`: `$u` holds one update (the US disc's
  1.06.04 or the European 1.14.05; the console keeps one too, the old one is removed first), `$c` holds Hurricane Packs 1 and 2 and the
  three notices (for both regions). After changing to the other region's disc its old update is not run; install again from the same
  installer.
- **Only the installed disc's own update goes on**: the US disc gets 1.06, the European 1.14, never the other; the packs serve both. With
  the first installer the European disc gets the packs only.
- **The card shows what is really on the hard disk**: "US update 1.06 / EU update 1.14 / an unknown build", marked "not this disc's" when
  it is not the installed disc's; the Uninstall list uses the same names. The status takes up to two lines.
- With the Japanese demo installed the card is off and says the demo has no online play or extra content.

**Launcher**

- Recognises all of the builds above and names the one found under "Checked"; About, the image and Hurricane Packs help and the uninstall
  question rewritten for them.
- **The image is checked before installing**: once an image is chosen, the SHA-256 of default.xbe and the bundled programs is checked
  inside it and the game and build found are shown beside Install; nothing is written yet. A wrong image cannot be installed and the
  reason is given: Black and 2004 mixed up, the Hurricane Packs installer (pick it in the card below), an unsupported build, an
  incomplete image, no Xbox image. Before, the whole image was written into the game folder and only then checked, so a wrong image could
  spoil a game already installed there. The packs card's "Choose image" turns a game image away the same way.
- **No packs without the 2004 game**: the installer's update is chosen by the disc's region (US 1.06.04, European 1.14.05), so
  without the game there is no telling which. Before, only the packs and notices went on, no update, with "no update for this disc in
  it", and the game then kept running the disc's own version. Now Install is off and says to install the game above first; what is
  installed can still be exported and uninstalled. The card's "Not installed" names the disc's own version (US 1.02, European 1.10).
- The install failure and check texts are proper Chinese / English now (an English "installed, but ..." could show, and "Not the
  supported build:" with nothing after it); the install-done line no longer always says "4 bundled programs".

**Inside (nothing a player sees)**

- Architecture cleanup (project/docs/33, steps 0-4): no game address left in shared code; each game's code in a folder of its own; the
  `hayabusa.ini` and command-line settings in one table; the launcher's texts in one list and each control registering its own click; one
  list of known builds for the loader and the launcher (`shared/known_xbes.inc`).
- Patches at addresses come as one set per code build (`games/patch_sites.h`); every code change goes through `code_patch.h`, which checks
  the original instructions first and leaves a patch out when they differ.
- The release checks are in the repository: every installed build runs and its start-up setup is compared, plus 400 launcher pictures,
  about 1000 clicks, build recognition and EXIT GAME on each build.

### 2.3.1.2: the Fixed game clock switch back on the launcher; a few safety fixes

- **The Play page's Fixed game clock switch is back** (players asked): the console's fixed 59.94 Hz, not lined up with the screen; best
  off, and on a 60 Hz screen it repeats a frame about every 17 s. The one-time reset to off of 2.3.1 is gone; settings stay as they are.
- From problems found while bringing Dead or Alive up on the same loader; none was met in Ninja Gaiden's tests, so these are precautions:
  - with a vertex program and fixed-function pixels, texture coordinates are divided by their w as the hardware does (only outputs whose
    w can be other than 1; other draws keep their shaders);
  - the disc's files are always opened shared: they open while a virus scanner or another program reads them;
  - when a program starts another (the bundled games, the dashboard) and the log's folder cannot be written to, the PC's temporary
    folder is used;
  - the console's time zone is the PC's (it was always UTC): any date and time a game shows is in yours (which screens of Ninja Gaiden show one was not checked);
  - volume textures are uploaded and sampled; suspending another thread no longer catches it inside a lock of Windows'; reads in the
    64 MB contiguous memory are no longer checked with Windows each time.
- Performance (Iris Xe, empty cache, 2.3.1.1 and 2.3.1.2 alternated, 2 runs each): Black's attract demo at 93.70% against 93.70% game speed,
  4.33 against 4.31 ms average frame time; 2004's opening at 100% against 100%, 2.30 against 2.24 ms.
- **Repacked on 7 December** (same version): a refused sign-in logs its error code (`Kerberos error 12` again and again =
  the account was most likely recovered on another console); a launch into a title update on the hard disk goes by the
  disc's program of that name instead of the dashboard.

### 2.3.1.1: Ninja Gaiden (2004)'s load meter

- **2004's Direct3D time is now really left out of the engine's load**: the engine times its own frames and drops some detail when it finds
  itself too slow. The port is meant to take the time of the Direct3D calls out (on the console they cost next to nothing), but the range of
  functions to time was Ninja Gaiden Black's, so in 2004 (disc and title update) none was timed. The load was still capped at 80%, and the
  engine's known limits for detail are above that, so most players will see no difference; weaker PCs are on safer ground.
- A weak PC simulated (30 microseconds more per draw, 2004 title update, 1800 frames): the engine's load averaged 90.9 -> 2.5, frames over 94
  went 974 -> 0.
- The log says how many functions are timed. Ninja Gaiden Black is unchanged.
- Performance (Iris Xe, empty cache, 2.3.1 and 2.3.1.1 alternated, 2 runs each): Black's attract demo at 93.70% against 93.70% game speed,
  4.39 against 4.42 ms average frame time; 2004's opening at 100% against 100%, 2.22 against 2.31 ms.

### 2.3.1: windows and borderless present by flip, low latency judged by the screen, no old picture on Alt+Enter

- **Windows and borderless present by flip (FLIPEX)**: when the graphics card drives that screen, borderless frames flip straight to it,
  not through the desktop compositor: about 30 ms from the pad read to the screen on integrated graphics at 60 Hz, the least of all
  modes (a window about 46 ms, exclusive fullscreen about 30-61 ms, it may differ from run to run). A laptop in hybrid mode rendering
  on the dedicated GPU (the integrated one drives the panel) and Wine keep the old copy.
- **Low-latency present judged by the screen**: from the card's present statistics the program knows at which refresh each frame reached
  the screen and learns how early a frame must be ready; when early frames reach the screen no sooner it stops for a while and tries
  again. Worth it in a window and in exclusive fullscreen; borderless is the fastest anyway, and with it on it drops a frame about 5 times
  a minute when it falls back to the beat: off if smoothness matters more. Works with G-SYNC / FreeSync too: exclusive fullscreen on an
  RTX 3060 about 17 -> 4-8 ms, over 99.5% of frame gaps within 1 ms. Still off by default.
- **No old picture when Alt+Enter leaves exclusive fullscreen**: on a hybrid laptop's dedicated GPU, the moment the window came back and
  again when the mode change ended, the screen showed a picture about 5 s old; now a black frame goes before and after the switch.
  One frame per switch, nothing otherwise.
- **The Fixed game clock switch is off the launcher's Play page**: since 2.3 the clock never waits on the screen and falls back to a fixed
  59.94 Hz by itself where it cannot line up, so the switch only made a 60 Hz screen repeat a frame about every 17 s. The first start of
  the launcher after the update turns it back off where it was on (once); `timer_vblank = 1` in `hayabusa.ini` still works, to rule the
  lining-up out by hand.
- **Texts**: the launcher's display mode, low-latency present and other help say per display mode what you gain, what it costs and what to
  choose. On a hybrid laptop's dedicated GPU a window may hitch once or twice a second (the picture copied across GPUs: 226 pictures shown
  twice in 75 s, borderless 30, exclusive 13): use borderless or exclusive fullscreen, or the laptop's dedicated-GPU-only mode.
- Performance: unchanged (Iris Xe, the attract demo with an empty cache, 2.3.0.2 and 2.3.1 alternated, 2 runs each: game speed 93.70% against 93.70%, average frame time 7.53 against 7.21 ms, no hitches in either).

### 2.3.0.2: low-latency present boundary fix

- Low-latency present can now occur only in exclusive fullscreen with V-Sync on;
- window / borderless and exclusive without V-Sync no longer send early;
- exclusive + V-Sync still uses the deadline; with no deadline it keeps the old at-once path;
- fixes the 2.3.0.1 / 2.3.0.1-t low-latency boundary bug; off by default, no change with the switch off.

### 2.3.0.1: exclusive fullscreen without V-Sync, cleaned up

- Exclusive fullscreen without V-Sync no longer holds the Present; about 6 ms less lag on a high-refresh screen, the tear stays at the picture edge from the tick 1 ms before vblank;
- low-latency present only sends early in exclusive fullscreen with V-Sync; without V-Sync it no longer does, so the tear does not move back into the picture;
- display mode is rechecked lightly every 2 s; the full timing every 30 s;
- clock model state changes on a timing change / FollowsUs deadline fixed.

### 2.3.0: a new frame clock, even frames in every display mode

- **The game's clock lines up with the screen's refreshes**: on a 60 / 120 / 240 Hz-class screen (59.94, 60 and 60.1 Hz all
  count) the game's steps line up with the screen's vblanks, every frame shown for the same number of refreshes; the speed is at
  most 0.4% from 59.94 Hz and the clock never waits for the screen. When the screen refreshes is read from its scanline or from the
  Windows desktop compositor's timestamps; with neither, a fixed 59.94 Hz.
  - 60 Hz exclusive fullscreen with V-Sync: the extra refresh about every 17 s (51-72 a 150 s run measured) is down to 3-5.
  - Borderless: the burst of repeats and drops in the first seconds is gone (0).
- **Borderless on a 144 / 165 Hz screen switches to 60 Hz too**: as exclusive fullscreen does, entering borderless switches that
  monitor to 60 Hz at the same size (launcher "60 Hz in fullscreen", on by default), and back when minimised, back in a window or on
  exit. Measured: no repeats.
- **G-SYNC / FreeSync with the high refresh kept is more even**: the screen refreshes as each frame is sent, and the game takes a
  different time to draw each; every frame now goes out at the same time after its step: frame gaps within 16.7 +- 1 ms in exclusive
  fullscreen 31% -> 93%.
- **Low-latency present goes early only when it makes it**: in exclusive fullscreen a finished frame goes out early only when it makes
  the next refresh, pad to picture going out about 16.6 ms -> 1-5 ms with no picture shown twice or lost; a window and borderless no
  longer go early (one picture twice, one lost there).
- **Exclusive fullscreen without V-Sync keeps the tear at the edges**: the step comes 1 ms before the vblank, so the flip falls between
  refreshes or at the very top or bottom; tears in the middle of the picture about 66% -> 0.4%.
- Performance unchanged (RTX 3060, 2+2 runs: game speed 93.70% vs 93.72%). Not tested yet on integrated graphics. Design and all the
  measurements: `project/docs/27_帧节拍时钟_2.3.md` in the source repository.

### 2.2.37.13: the health bar steady through the Talisman of Rebirth, 16:10 back to the centred HUD

- **The health bar no longer jumps when the Talisman of Rebirth revives Ryu** (21:9 and the ultrawides): its glow is drawn
  as large 2D pictures, which were grouped with the health bar into one HUD element whose middle moved as the glow grew.
  The 2D pieces are now of three kinds, the HUD, gauges and screen effects (over 30% of the screen tall and 15% wide),
  grouped only with their own kind; a screen effect stays in the middle as the 16:9 picture has it. On a chapter clear's
  panel what is new goes with the panel, and the HUD that was there before keeps its side.
- **16:10 shows the HUD centred again**: the whole 16:9 layout in the middle with a little room above and below, as before
  2.2.6; 21:9 and the ultrawides keep the HUD at the sides.
- Code cleanup (no change in behaviour): the 2D on a wide screen is split into the shape, what each draw is and the squeeze,
  no longer one 200-line function; every program names its game and role (main, arcade, SNES, downloader, updater,
  dashboard) and one table decides what each gets installed. The 28 local programs install the same, line for line.

### 2.2.37.12: Alt+Enter goes round window, borderless, window, fullscreen

- **Alt+Enter goes round**: window -> borderless -> window -> fullscreen -> window ..., always a window between borderless
  and fullscreen. From a window it used to go only to the fullscreen chosen in the launcher.
- **Each switch says so**: about 4 s at the picture's bottom right, e.g. "Display mode: Window  (Alt+Enter: Fullscreen)":
  the mode now and where the next Alt+Enter goes. Falling back to a window when fullscreen is not available says so too.
- **Kept on quitting**: the last mode (`fullscreen`) and which fullscreen Alt+Enter goes to from a window (`fullscreen_kind`):
  the next start carries on round. The in-game PC SETTINGS fullscreen switch follows the same rule.
- Code cleanup: one variable meant both "exclusive now" and "where Alt+Enter goes", pieced together by a function as the
  settings were read, and one function did every way in and out. Now the mode is one enum, the rule is in one place, and
  entering and leaving are a function each. Alt+Enter within the frame an exclusive fullscreen takes to go back to a window
  is no longer taken (the mode recorded and the real one could differ).
- **The cursor also goes at once when the game starts the SNES trilogy, the arcade game or the dashboard (and back)**:
  from 2.2.37.11 the game takes the mouse at the start, but on this way the new program's window had the keyboard focus
  before it was in front, so it never did. Now the window says when its start is done, and its first time in front does too.
- **Handing over between two programs no longer loses the cursor clip**: the old program lets go of the mouse before the
  new one runs; the old one quitting could clear the clip the new one had just set. (Added as 2.2.37.12 was replaced.)

### 2.2.37.11: the mouse hidden from the start, Esc lets go of it

- **The game takes the mouse when it starts**: in a window, borderless or fullscreen alike the cursor goes at once, no
  click needed first. Also when the game goes into the SNES trilogy, the arcade game or the Xbox dashboard (each a new
  program).
- **Esc lets go of the mouse**: in Ninja Gaiden Black, Ninja Gaiden 2004, the SNES trilogy and the dashboard. A click in
  the picture takes it back; that click does not reach the game.
- Otherwise as before: Alt+Tab or minimizing lets go, and a click in the picture takes it back; press Esc before moving the
  window.
- The mouse code is one module now (`input/mouse`), not spread over the window, the key bindings and the input poll. Mouse
  buttons held as the game takes the mouse reach the game only once released (it was the left button only).
- The READMEs say that BLACK, the game upstream black-pc ports, is Criterion / EA's 2006 shooter (Chinese name 《黑煞》), not
  Ninja Gaiden Black.

### 2.2.37.10: the SNES trilogy louder, no white dots under the main menu's letters

- **The SNES trilogy plays about 10 dB louder** (Black Hurricane's and Ninja Gaiden 2004's): the original SNES programs are
  this quiet themselves (measured the same in xemu, about -32 dBFS, some 11 dB under the main game); now close to the main
  game. Music and effects go up together, no clipping. A deliberate change from the console; the main games and the arcade
  Ninja Gaiden are unchanged.
- **No row of small white dots under the letters of the main menu and other screens** (since 1.1.10): with 2D quads snapped
  to pixels (QuadSnap), linear filtering read the top of the next glyph in the font. A read now stays inside each quad's own
  texture area; all text and icons drawn the same way are covered. The pause menu dagger's thin line stays gone. QuadSnap
  now moves only the quads it can protect.
- The log no longer calls Black's bundled arcade Ninja Gaiden "NES trilogy".

### 2.2.37.9: the READMEs back in the package, accurate notes, Alt+Enter remembers exclusive fullscreen

- **`README.md` / `README.en.md` are in the package again**: 2.2.37.4-2.2.37.8 shipped without them (adding the smoothness
  guides replaced the line that copied them). The packaging script now checks the package's 14 files and stops on any
  missing or extra one.
- **The smoothness guides, the READMEs' "Smoothness settings" and the launcher's notes rewritten to match the code**: the game's
  speed is right with any setting; Steady game speed only affects a 60 Hz monitor in a window / borderless; V-Sync only works
  in exclusive fullscreen; exclusive fullscreen with V-Sync shows one frame a refresh longer about every 17 s (8 s at 120 Hz,
  4 s at 240 Hz); a window / borderless at 120 Hz and above is uneven (known). Claims no longer true since 2.2.37.6 are gone
  (kernel vblank dropping to 47, 120 / 240 Hz showing each frame exactly 2 / 4 refreshes).
- **Alt+Enter remembers exclusive fullscreen**: leave exclusive fullscreen for a window and close the game, and the next
  Alt+Enter goes back to exclusive fullscreen (it went borderless). New `fullscreen_kind` in `hayabusa.ini`; the launcher writes
  it with a borderless / exclusive choice.
- **A setting changed and changed back within one run is saved right**: window -> fullscreen -> window and close used to leave
  `hayabusa.ini` at fullscreen, so the next start was fullscreen.
- Small fixes: a failed window restyle no longer loses its pending flag; the focus state that was written but never read is gone.

### 2.2.37.8: window / exclusive state cleanup

- window / exclusive / focus / reset live in one `WindowState`;
- borderless fullscreen is no longer inferred from `WS_CAPTION` only;
- leaving exclusive with Alt+Enter now saves the windowed choice;
- an unavailable exclusive display mode falls back to a window; a failed `SetWindowPos` rolls back;
- exclusive + vsync off also uses `DISCARD / 2 buffers / flip`; window / borderless still use `COPY + DWM`.

### 2.2.37.7: refresh display-60 immediately on Alt+Enter

- `near_60` is rechecked as soon as `host3d::exclusive()` changes;
- high refresh + 60 Hz switch + back to window no longer briefly selects 165 Hz DwmFlush;
- 60 Hz exclusive tick is still the fixed timer;
- windowed 60 Hz still uses DwmFlush.

### 2.2.37.6: 60 Hz exclusive tick uses the timer

- 60 Hz exclusive fullscreen no longer uses kernel vblank as the game tick;
- the tick is the fixed 59.94 Hz timer;
- windowed 60 Hz still uses DwmFlush;
- high refresh / Steady game speed still use the timer;
- kernel vblank is no longer a game-time source.

### 2.2.37.5: 60 Hz exclusive vblank source fix

- 60 Hz exclusive fullscreen no longer falls back to DwmFlush when kernel vblank is unavailable;
- exclusive fullscreen falls back to the fixed 59.94 Hz timer;
- kernel retries every 300 ticks and after a display-mode change;
- the log records the kernel failure reason and every vblank source change;
- sparse CG / menu presentation still needs Presenter / frame pacing.

### 2.2.37.4: 2.2.37.3-t promoted to a release

- The Start page has a **Steady game speed** switch; on, the game clock stays at 59.94 Hz instead of following the screen;
- `hayabusa.ini` supports `timer_vblank`;
- `--timer-vblank` wins over `hayabusa.ini`;
- the zip includes Chinese / English smoothness guides;
- with the switch off, the game behaves like 2.2.37.3.

### 2.2.37.3: the stable branch without 2.2.35

This build takes **2.2.34's presentation clock** as its base and merges only the features of 2.2.36, 2.2.36.1,
2.2.36.2, 2.2.36.3 and 2.2.37.

It does **not** include 2.2.35's:

- n-th-refresh pacing at 120/180/240 Hz;
- FLIPEX / Present Statistics;
- present_early's deadline / miss / back-off;
- 2.2.35's VRR check.

So:

```text
60 Hz      -> follows the screen (2.2.34 behaviour)
120/240    -> 59.94 Hz timer (2.2.34 behaviour)
144/165    -> 59.94 Hz timer
VRR        -> no longer sped up or slowed by n x 60
```

Cost:

- the evenness at 120/240 Hz is back to 2.2.34;
- 2.2.35's "wait past a too-soon refresh" is absent, but the timer path did not need it;
- 2.2.34's low-latency present still presents early unconditionally, without 2.2.35's deadline check.

This is the "stable first, no 2.2.35" build; the presenter architecture is separate work.

The launcher's Start page now has a **Steady game speed** switch: turn it on when CG, cutscenes or combat clearly run
fast or slow. It pins the game clock to 59.94 Hz, stops following the screen, and does not cap the render rate; it
applies from the next start.

### 2.2.37: a program for each game; the launcher renamed

- **New names**: the launcher is `Ninja Gaiden Black&2004 PC Launcher.exe`; the `Ninja Gaiden Black Any.exe` both games shared is
  now `Ninja Gaiden Black.exe` (Black) and `Ninja Gaiden.exe` (2004), one program built twice, both on the `hayabusa.dll` beside them.
- **Double-clicking a game program** starts its own game, the one the launcher installed (before, a double-click always meant
  Black). If it finds the other game it says which program to use instead of running it; with nothing installed it says how to
  install, with the path in the program's folder (it showed the current folder's). A game given on the command line runs as given.
- **Launcher**: starts the program of the game chosen at the top left (online setup and the dashboard too); the graphics
  preference is set for both programs; updating from an older release, a preference set for the old program is carried over.
- An old `Ninja Gaiden Black Any.exe` left in the folder still works; it can be deleted.

### 2.2.36.3: what went wrong when the game cannot start; Windows / Linux notes

- **No crash when Direct3D cannot start**: when the drawing device could not be made the game ran on and crashed at its first
  clear, with no message (seen by the author in Wine without the 32-bit graphics libraries). Now a message says which step
  failed (making Direct3D 9 itself, or the device on the card), both tries' error codes and what they mean, the card's name /
  vendor / driver version, Windows or Wine and its version, and what to do in that case (under Wine which 32-bit driver
  packages to install, which setting to remove when Wine has no 3D renderer at all; on Windows out of video memory, the driver,
  Remote Desktop); then the game exits with code 3.
- **Error boxes show only their English part on a system without a Chinese font** (in Wine the Chinese came out as boxes); the
  log keeps both. The same for the existing "game not found" and "unsupported build" messages.
- The READMEs have a new "Running on Windows and Linux" section: where the log is, the graphics preference, what has been
  tested on Linux, 32-bit drivers, Chinese fonts, a broken cache.

### 2.2.36.2: "not enough free blocks" and box characters in the launcher under Linux / Wine

- **With no free space from the system, a 1 MB test write decides**: a Batocera (Wine) player was told "not enough free blocks"
  at every start; the system had said 0 free on a 461 GB disk. 0 may be a full disk or a file system that gives no figure, and
  the call cannot tell. Now, only when the system says 0 or the query fails, 1 MB is written to a temporary file next to the save
  folders and removed at once: it fits, and the answer is as before; it does not, and 0 is reported (the game's own "not enough
  free blocks", then true). The launcher's space check for an install from an image likewise. With a figure from the system,
  everything is as in 2.2.36.1.
- **No box characters in the launcher without a Chinese or icon font**: Wine has neither YaHei nor Windows' icon fonts. The launcher
  now takes a Chinese font the system has (SimHei, SimSun, Noto, Source Han, WenQuanYi...), else shows in English and leaves the
  icons out. On Windows every page matches 2.2.36.1 pixel for pixel.

### 2.2.36.1: "Screen flashes" off works at 16:9 and 4:3 too; a file failing over and over no longer fills the log

- **Screen flashes off did nothing at 16:9 and 4:3**: the switch needs 3D drawn this frame and read the ultrawide HUD's count, which is
  kept only when the picture is not 16:9. It now keeps its own count and works at every shape (the author at 16:9: move glows and event
  white covers left out). On, nothing changes.
- **A file failing to open over and over grew the log without end**: NG2004's Master Ninja Tournament shop asked again and again for
  `d:\NG`, which does not exist (the black screen is taken as the game's own), and the log reached 191 MB. Each name now has its own count
  (safe with files opened from several threads), and its 1st..20th failure in a row is logged, then every 10000th.
- The Screen flashes log line gives the HUD's state right at 16:9 too; the version has a fourth part (2.2.36.1 in the file properties).

### 2.2.36: a "Screen flashes" switch, the flash and the NG2004 cutscene at 21:9

- **New switch "Screen flashes"** (launcher Graphics page, `hayabusa.ini move_flash`, on by default = the original): off, the white the whole
  screen flashes for the wall-run slash, techniques, item pickups and chests is left out; the moves keep their blur, light and rays, and
  menus, fades and normal play are not affected. In Black the flash is the glow added over the whole screen, one of three pictures laid
  over the scene (left out one by one, it alone dazzled); NG2004 adds a white layer over the whole screen. The white a move or an
  event lays over the whole screen (Black's event 0x63 on entering the next area, NG2004's event 0x40) goes too (added when the
  release was replaced on its day); the fades of ordinary scene changes stay. Told by how it is drawn (the whole screen after the
  frame's 3D, added on, or white laid over during a move or event); tested in Black, the NG2004 disc and title update 1.06.04. On,
  nothing is changed.
- **At 21:9 the flash of the wall-run slash and other moves covered only the 16:9 middle**: fixed, it fills the picture. The
  shop's backdrop is still kept to 16:9 (black sides), told by the game's HUD routine's own reason word (0xFFFF = a menu) together
  with "no 3D drawn yet this frame", both measured.
- **NG2004 title update: the prologue cutscene was stretched at 21:9**: fixed, kept 16:9 like the other movies. Older return
  addresses left on the stack came before the movie player's; it now counts among the first three. The underwater ripples' check
  had the same weakness and is changed too.
- Diagnostics (`--hud-trace`): F8 traces the next frame with its render targets; the log gives full-screen plain quads, full-screen
  pictures not taken for a movie and the HUD routine's three tests.

### 2.2.35: an even picture on 120 Hz screens, the occasional few seconds of stutter fixed, the low-latency present redone (still off by default)

> 2.2.37.3 does not include this release; the section below is history.

With the low-latency present off (the default), input lag and the way frames go out are as in 2.2.34; this release changes how
the game's beat lines up with the screen.

- **Windowed on 120 / 180 / 240 Hz screens**: the beat follows every n-th refresh of the screen (it was a 59.94 Hz timer). RTX
  3060 driving the screen, 120 Hz windowed, 150 s: frames staying the wrong time about 3,490 -> 15-100. 144 and 165 Hz are
  unchanged (60 frames a second cannot be even there).
- **The occasional 5-10 s of repeated and skipped frames**: after a beat woke late the next refresh looked "too soon", the beat
  fell back to the timer and stayed off the screen for seconds; now that refresh is waited past. 60 Hz windowed at 8x: beats off
  the screen 0-273 a minute -> 0, repeat+skip pairs 0-69 -> 0. Older versions had it too.
- **Exclusive fullscreen with a variable refresh (G-SYNC / FreeSync)**: the screen's refresh follows the pictures and the beat
  drifted slow (51-52 frames a second at 120 Hz). When 60 of 600 beats are not a whole number of refreshes apart the timer takes
  over (found within 11-13 s); judged in exclusive fullscreen only.
- **The low-latency present redone**: windowed frames go out by flip (FLIPEX), the program reads which refresh showed each one
  and learns how long after the beat a frame may still go out; without such statistics a fixed 10 ms. A frame sent early that was
  still late no longer drops the deadline to the bottom, and switching back and forth backs off. 60 Hz windowed, 150 s, repeat +
  skip counted from a screen capture: RTX 3060 driving the screen off 0-7 / on 0 (about 40-84% of the frames early); the
  dedicated GPU under hybrid graphics on 0, 7; Iris Xe off about 4 / on about 6 (2.2.33 about 136; about 21% early).
  Recommended with a dedicated GPU driving the screen; about the same as off at 120 Hz, nothing windowed at 144 / 165 Hz; AMD
  and Steam Deck untested.
- On, while the window is dragged to a new size the picture is stretched and rebuilt about 20 frames after it stops.

Full notes, tables and things to know: [2.2.35 release notes](https://github.com/akirahayabusa/ngb-pc-native-port-release/releases/tag/v2.2.35).

### 2.2.34: exclusive fullscreen on a high-refresh screen without judder, its clock from the display

**The low-latency present is off by default again (experimental)**: a player on a 60 Hz display with integrated graphics
found windowed play less smooth with it on. 2.2.33's measurements covered the game's pacing and when pictures were sent,
not what the screen showed: sent as soon as it is drawn, a frame only has until the desktop compositor's deadline before
the next vblank instead of a whole frame, so a heavy one can miss it (the last picture shown twice) and then two frames
land in one composition (one never shown). A likely cause, not measured yet. While it was on by default, 2.2.33 and the
first 2.2.34 wrote `present_early = 1` into every player's hayabusa.ini, so the setting is `low_latency_present` now
(default 0) and `present_early` is not read; players who want it turn "Low-latency present" on again on the launcher's
Graphics page. It also waits for frame 300 (about 5 s): around frame 30 at the boot (the opening files loading, a black
screen) it now and then made a frame 50-56 ms (6 of 31 starts with it, 0 of 30 without, Iris Xe).

**60 Hz with V-Sync (on by default)**: the game makes 60 frames a second. On a 120, 144 or 165 Hz screen exclusive
fullscreen kept the desktop's refresh, and V-Sync could only line frames up with it: at 165 Hz each frame stayed for 3, 3,
3, 2 refreshes in turn (18 / 12 ms), a judder. Now exclusive fullscreen with V-Sync on a desktop outside 59-61 Hz takes a
60 Hz mode of the same size (if the screen has one), and each frame is shown exactly once. The launcher's Graphics page "60
Hz with V-Sync" turns it off, `hayabusa.ini exclusive_60hz = 0`; windows, borderless fullscreen and V-Sync off are not affected.
Costs: entering or leaving exclusive fullscreen (Alt+Tab too) changes the display mode, about 1.4-1.8 s more of black; a
picture waits for a 60 Hz refresh, a few ms later than at 165 Hz (worked out, not measured).

**At 60 Hz in exclusive fullscreen the game's clock follows the display's vblank**: at 60 Hz the game's beat followed the
desktop's composition (DwmFlush), which is not reliable under an exclusive device: in a cutscene movie (1.3 MB uploaded a
frame) the beat fell to 53.9 Hz, movie frames took 50-65 ms, 18 hitches over 50 ms. **Players with a 60 Hz desktop using
exclusive fullscreen had this in 2.2.33 and before.** Exclusive fullscreen now waits for the display's own vblank
(`D3DKMTWaitForVerticalBlankEvent`); windows are unchanged.

| Foreground, exclusive with V-Sync, attract demo 160 s | Game speed | Hitches | Beat |
|---|---|---|---|
| Iris Xe 60 Hz, the old sync | 93.7% | 18 | 53.9 Hz in the first minute |
| Iris Xe 60 Hz, this release | 93.7% | 1 | 3600 of 3600 from the display, 60.008 Hz |
| Iris Xe 165 Hz (this switch off) | 93.7% | 1 | 59.94 Hz timer |
| RTX 3060 60 Hz, this release (the panel is on the Iris Xe) | 93.7% | 1, worst frame 20.9 ms | 60.008 Hz |
| RTX 3060 165 Hz | 93.7% | 1, worst frame 28.1 ms | timer |

A device Reset (Alt+Tab's and Alt+Enter's path) took 153 ms and stayed at 60 Hz; a new device drew again after 3.6 s, still
synced. The log's settings line names `exclusive_60hz`. A testing note: automated runs with `--background` leave the
window inactive, and an inactive exclusive device at 60 Hz took two refreshes a frame (speed 57-86%), a test artifact
players do not get; exclusive fullscreen is measured with foreground runs.

**Seeds**: the author's 4-minute Black play of 11-17 morning added 12 draw states and 1 shader (8,493 / 447).

### 2.2.33: low-latency present, the seed's duplicates gone, NG2004 in the seed

**Low-latency present (on by default in this release; off again from 2.2.34, see above)**: the game runs on the console's beat, 60 frames a second: each frame reads the pad
at its start, is worked out and drawn, then waits for the next beat. A finished frame also waited for that beat before it
went to the screen, a dozen milliseconds for nothing; now it goes as soon as it is drawn and the wait comes after. The
game's own timing is exactly as before, only the picture comes out sooner (after ngbrecomp 0.9.70's presentation,
`docs/TECHNICAL.md` "Presentation"). The launcher's Graphics page "Low-latency present" turns it off,
`hayabusa.ini present_early = 0`; the log's settings line names `present_early`.

| From the game reading the pad to the picture going out (median) | Before | Now |
|---|---|---|
| windowed, Iris Xe / RTX 3060, 3x and 4x / 8x | 16.2-16.9 ms | 2.3-2.6 ms |
| exclusive fullscreen at 165 Hz, vsync on or off | about 18 ms | 8.1-8.5 ms |
| NG2004 (title update) | 17.5 ms | 1.5 ms |

Late frames (6.7%, the attract demo's loads and movie), game speed and the 30 fps movie's pacing are unchanged; windowed
the frame time's average is the same or lower (Iris Xe 4x 4.91 -> 4.44 ms) and the presents' spacing varies about
0.15 ms more (the desktop shows them on its refresh: not visible); exclusive, the p99 frame time is 20 -> 24 ms (the
Present's wait for its flip now comes before the beat's wait; no frame is later for it). Presenting at a steady time
after the frame's start (ngbrecomp's pace_target) was tried too: 4-12 ms only, and exclusive 60-160 more late frames a
run, so not taken. Measured with `--hitch-detail`, which logs a `[lat]` line every 600 frames.

**The seed's duplicates gone, NG2004 shares Black's seed**: a draw-state record held which elements of the view and world
matrices were exactly 0 or 1, and these follow the camera and the object, so one way of drawing was recorded many times:
Black's 16,679 records were 6,818 states, and the author's 2,958-record NG2004 play matched none of Black's (the author
found that odd; this was why). Those two are recorded as a plain affine matrix's now (the projection and texture
matrices stay: they do shape the driver's program), older files merged the same way when read. Measured (attract demo,
empty caches, 4-5 interleaved runs each): replaying only the 6,818 left no more draws for the driver to build than the
16,679 (Iris Xe 26 against 33 a run, RTX 3060 20 against 23); this build with the new seed against 2.2.32: Iris Xe
average frame 4.61 / 4.65 ms and 1.2 / 1.2 hitches, RTX 3060 4.16 / 4.13 ms and 0 / 0.

**The seeds now**: 8,481 draw states (Black's 6,818 + the author's NG2004 chapter 1 and half of 2 + more Black; 32% of
the NG2004 states are Black's too, 0% before), 446 shaders, 194 texture-pool shapes, the game's 7 vertex programs, 10
ripple textures. NG2004's title update replays all 8,481 at start, none left out.

## Known issues
- Now and then a frame of 20-32 ms (one dropped) on entering an area or a scene: the NVIDIA driver spending 1-11 ms in a few draw calls, inside the driver (see 2.2.32 above).
- Entering play from the main menu can hold the picture about 0.6 s: the game is deleting earlier chapters' cutscene
  packs from its hard-disk cache (`rtm_*.afs`); its CRI file system advances a step a frame (60 Hz) and each file takes
  two. The console does the same; not the port (found with `--trace`, 2026-11-15).

- Mirror: seen close up in first person, a dark band with horizontal streaks runs down the right of the screen. This
  is an original-game defect (the reflection camera does not cover that part of the mirror); investigated and left
  unfixed (`project/docs/07_证据盘点.md`).
- Sound: since 2.2.21 the reverb, 3D sound and Dolby Surround use the console's own DSP programs (word for word the same
  as an emulator running the originals); the voice processing before them (interpolation, HRTF filtering and so on)
  follows the console's structure and parameters in floating point, so the lowest bits are not identical. Not yet
  compared section by section with recordings from a real Xbox (`project/docs/05_音频输入存档.md`).
- Opening the Xbox Live dashboard from Ninja Gaiden 2004's Master Ninja Tournament and coming back to the game has not
  been tested yet (Black's Ranking has).
- Ninja Gaiden 2004's Xbox Live downloader has no sound.
- Running the SNES trilogy's `NinjaFCJ.xbe` / `NinjaFCU.xbe` directly, not from the main menu, crashes: without the launch
  data the main menu passes, the program's own code uses an object it has not made yet (a null read at 0x1AD7ED), the
  original program's behaviour. Entering from the main menu never takes this path; the arcade version runs fine on its own.
- A few anti-virus engines flag the game program as a trojan (on VirusTotal 2.2.22's game program scores 5/71, all
  machine-learning or generic heuristics such as Elastic, Malwarebytes and VBA32, none naming a malware family). It is
  a false positive: the game program is only a small stub holding the Xbox's memory range, the original code is put
  there and patched at run time, and nothing is code-signed, so it looks like a packed program. The game program now
  has Data Execution Prevention (DEP) on and a manifest asking for normal rights only, to cut these false positives
  ([issue #6](https://github.com/akirahayabusa/ngb-pc-native-port-release/issues/6)).
- On some Wine / Linux setups the CG movies stand still with only the subtitles moving (one Batocera player); the opening movie plays fine in standard Wine 10, cause still under investigation.
- Emulation rules still being verified are listed in the progress section of `project/docs/07_证据盘点.md`.

## Running (what only Ninja Gaiden has)

The launcher, installing, display modes, controllers and getting ready for online play are in [README.en.md](README.en.md).
Below is what only Ninja Gaiden has.

**Default keys**: WASD to move, arrows for the camera, J / K to attack, L to jump, O for the left trigger, Q for the
right, B for Start...; the launcher's Controls page changes them. Several controllers can be plugged in at once and all
drive the same character.

**With run.bat (for development)**: `run.bat` in the repository root starts the game directly, without the launcher,
from this layout:

```
xbox-og-ninja-x-doa-pc-native-port\
  run.bat
  build\RelWithDebInfo\Ninja Gaiden Black.exe   the build, with hayabusa.dll (see "Building")
  game\x21\default.xbe                                       your own extracted x2.1 image (all of its files)
  savedata\                                                  the Xbox hard disk
  logs\                                                      the log hayabusa.log, screenshots shots\, the command file presses.txt
```

Check that the hash of `default.xbe` matches the table above: `Get-FileHash game\x21\default.xbe -Algorithm SHA256`.
If the program or the game is missing, `run.bat`'s window says what is missing.

**Other locations**: drop `default.xbe` onto `run.bat`, or set the paths in a command prompt first:

```bat
set EXE=D:\ngb\Ninja Gaiden Black.exe
set GAME=D:\ngb\x21\default.xbe
set HDD=D:\ngb\savedata
set LOGDIR=D:\ngb\logs
run.bat
```

**Saved games** are in `savedata\Partition1\`: `UDATA\5443000d\` holds the save slots, `TDATA\5443000d\system.dat` the
system save. To back them up, copy the whole `savedata` folder.

**Screenshots**: append a line `shot:name` to `logs\presses.txt`, and the next frame is saved as `logs\shots\name.png`.
More commands under "Diagnostics".

**Picture shape**: with `widescreen = 1`, `aspect = 16:9` (default), `16:10` or `21:9` (experimental), on the command
line `--aspect W:H`; `widescreen = 0` is 4:3. At 21:9 the 3D view widens (the height stays), at 16:10 it is a little
narrower; the HUD, text, menus, the title screen and the intro movie keep a 16:9 shape (black at the sides at 21:9, above
and below at 16:10); at 21:9 screens such as the shop and game over have not all been checked yet. Ninja Gaiden Black
itself only: the bundled SNES / arcade programs stay 16:9. Most ultrawides are not exactly 21:9: the launcher's
aspect list has `64:27` (5120×2160, 2560×1080), `43:18` (3440×1440) and `12:5` (3840×1600), and with the matching one
the 3D picture fills the screen (the HUD and menus stay a 16:9 part in the middle); "Match the monitor" writes this PC's
main monitor's shape to `aspect`. Shapes wider than 16:9 are experimental; 1.5:1 to 2.5:1 are supported, wider ones
such as 32:9 are not.

The command `run.bat` runs (you can also type it yourself):

```
"Ninja Gaiden Black.exe" --windowed --hdd savedata --log logs\hayabusa.log --screenshot logs\shots --shot-every 100000000 --press-file logs\presses.txt game\x21\default.xbe
```

- `--shot-every 100000000` keeps timed screenshots from ever happening; screenshots are taken only on a `shot:`
  request. The default of 60 is one a second, which makes the game stutter.
- `"Ninja Gaiden Black.exe" --help` lists every option. Some of them (field of view, auto-aim, the PC SETTINGS menus and others) are
  BLACK-only and have no effect on Ninja Gaiden.

**In the game**: select On, press Save. In Black: main menu → Ranking, pick your gamertag to sign in, and view the leaderboards.
In 2004, sign in through MASTER NINJA TOURNAMENT; the first time, choose your country in the game's OPTIONS. When it connects, the
picture's bottom-right corner says so, in the launcher's language. Black's Ranking choices that go to the Xbox dashboard (a new
account, network settings, recovering a gamertag) open the same Xbox Live dashboard and come back to the game.

The page writes `hayabusa.ini` next to the game program (`online = 1` and so on), which you can also edit by hand.
