[简体中文](README.md) | **English**

# XBOX OG NINJA×DOA PC Launcher

An unofficial native Windows port of seven original-Xbox games of three series, Ninja Gaiden, Dead or Alive and Tenchu, in one package
with one launcher:

| Series | Games and releases | This series' notes |
|---|---|---|
| Ninja Gaiden | *Ninja Gaiden Black*: the original US, Japan / Korea and European releases, the basic edition va-zh-x2 and the Hurricane editions vb-zh-x2.1 / vb-jp-x2.1; *Ninja Gaiden* (2004): the US and European discs (each with its online update), the Japanese shop demo and the Hurricane Packs | [README-Ninja-Gaiden.en.md](README-Ninja-Gaiden.en.md) |
| Dead or Alive | *Dead or Alive 1 Ultimate*, *Dead or Alive 2 Ultimate*, *Dead or Alive 3* (US, European, Japanese, Asian), *Dead or Alive Xtreme Beach Volleyball* | [README-DOA.en.md](README-DOA.en.md) |
| Tenchu | *Tenchu: Return from Darkness*: the Japanese (also translated into Simplified Chinese), US and European (English, French) discs | "Tenchu: Return from Darkness" below |

This file covers what the three series share: the launcher and installing, the settings kept per game and the ones all seven
share, display, controllers, getting ready for online play, running on Windows and Linux, building. Which releases each
game supports, screenshots, the change history, known issues and everything only one series has are in each series' notes above.

Each game has its own program, which loads your own `default.xbe` and runs the original x86 game code directly on the PC;
the Xbox kernel, Direct3D 8, DirectSound and the other system parts are reimplemented on the PC by the loader all seven
share, `hayabusa.dll` (HLE). The game code is not interpreted instruction by instruction, and it is never modified on disk.

This project is a fork of [black-pc](https://github.com/Spark198rus/black-pc), the native port of BLACK (Chinese
name 《黑煞》: Criterion / EA's 2006 first-person shooter, **not Ninja Gaiden Black**).

**You need your own copy of the games.** Neither this repository nor the package contains game code or data, or
Microsoft XDK code.

**Download**: [xbox-og-ninja-x-doa-pc-launcher-release](https://github.com/akirahayabusa/xbox-og-ninja-x-doa-pc-launcher-release),
from 1.0.0. The settings, saves and online console of the Ninja Gaiden port (last released as 3.0.0) and the Dead or Alive
port (last released as 1.1.0) move in with the launcher's "Move in from an older folder" (see below).

## Smoothness settings

The game's speed is right with any setting: on a 60 / 120 / 240 Hz-class screen the game's clock lines up with the screen's
refreshes (at most 0.4% from 59.94 Hz), at other refresh rates it is a fixed 59.94 Hz, and it never waits for the screen. The
settings below only change how evenly frames are shown and whether the picture tears.

| Monitor | Display mode | V-Sync | 60 Hz in fullscreen | Low-latency present |
|---|---|---|---|---|
| 60 Hz | Borderless (least lag); any | Exclusive: on or off | No effect | On in a window or exclusive; borderless: off for smoothness (see below) |
| 120 / 240 Hz | Any | Exclusive: on | No effect | Little or no effect |
| 144 / 165 Hz | Borderless or exclusive | Exclusive: on | On (default) | On in a window or exclusive; borderless: off for smoothness (see below) |
| G-SYNC / FreeSync on | Borderless or exclusive, defaults | On or off | On (default, the most even); off to keep the high refresh | On in a window or exclusive; borderless: off for smoothness (see below) |

A window on a 144 / 165 Hz screen still shows each frame for 3 and then 2 refreshes (a window cannot change the screen's refresh
rate by itself); set Windows' refresh rate to 60 Hz for an even window. Details in `Smoothness-Settings-EN.md` in the package.

## Running

**Requirements**: Windows 10 or 11 (64-bit is fine; the program itself is 32-bit), a Direct3D 9 graphics card
(integrated graphics work too), and your own game image (one of the releases each series' notes list). Nothing else to install: Direct3D, XAudio2 and
XInput come with Windows, and the C++ runtime is built into the programs.

**With the launcher (recommended)**:

1. Unzip the package. Its `XBOX-OG-NINJA-x-DOA\` folder can go anywhere:

   ```
   XBOX-OG-NINJA-x-DOA\
     XBOX OG NINJA x DOA PC Launcher.exe         the launcher: the way into all seven games
     Ninja Gaiden Black.exe                      Ninja Gaiden Black
     Ninja Gaiden.exe                            Ninja Gaiden (2004)
     Dead or Alive 1 Ultimate.exe                Dead or Alive 1 Ultimate
     Dead or Alive 2 Ultimate.exe                Dead or Alive 2 Ultimate
     Dead or Alive 3.exe                         Dead or Alive 3
     Dead or Alive Xtreme Beach Volleyball.exe   Dead or Alive Xtreme Beach Volleyball
     Tenchu Return from Darkness.exe             Tenchu: Return from Darkness
     hayabusa.dll                                the runtime all seven programs use
     seed\                                       shaders and more made ahead, one set per game (Tenchu's: up to the first mission's opening): fewer hitches the first time
     game\  game_ng04\  game_dou\  game_doa3\  game_doax\  game_tenchu3\
                                                 where each game is installed (by the launcher; Ultimate 1 and 2 are one
                                                 disc and share game_dou)
     savedata\                                   the Xbox hard disk: saved games and the game's settings (made at first start)
     hayabusa.ini                                the settings: a section per game, the ones all seven share at the top
   ```

2. Open the launcher and pick the series at the top left (Ninja Gaiden / Dead or Alive / Tenchu), then the game. On the Install page
   choose that game's disc image (`.iso`) and install it to the game folder (by default the matching `game...` folder next
   to the launcher). The game's programs are checked file by file after installing, and the image can go to the Recycle
   Bin. For a game you have already unpacked, choose that folder on the same page.
   "The seven games" at the bottom of the Install page shows which are installed; click one to show it. An installed game's
   "Shortcut" button puts one on the desktop that starts it just as Play does. Once installed, each game program also
   starts by double-clicking it, and finds the game the launcher installed.
3. Adjust the Display, Graphics, Controls and Online pages as needed (Save applies them; the "?" beside each setting
   explains it), then start from the Play page.

**Settings are per game**: each game keeps its own, and changing one game's never changes another's. Settings with the gold
"All games" tag are shared by all seven: the system language, sound and digital output, the graphics card, CPU cores and
the fixed game clock, and for online play the console, accounts, DNS, UPnP and voice devices. Click the tag for the whole
list. To make a game like another, "Copy from" in a page's header copies that page's settings from the other game: what
this game does not have is not copied, and the confirmation lists it; Save then applies them.

**Moving in from an older version**: if you used the separate Ninja Gaiden port (3.x and earlier) or Dead or Alive port
(1.x), choose its folder under "Move in from an older folder" on the Install or Online page: the settings, saves, backups
and online console move in, and the games installed there are by default used where they are, with no reinstall; the old
folder is not changed. You can instead choose "Move into this folder" in the confirmation: the games then sit with the
launcher and the old folder can go, but the older launcher no longer finds them. On the same drive this is at once; to
another drive the game is copied (with room for it: some 4 GB a Dead or Alive game), and the old folder goes to the Recycle
Bin only once the copy checks out; if it does not, the copy is removed and the game stays where it was. When both folders have an online console you choose which stays (by default the registered one); the two
consoles' accounts are not merged for now. Caches are not copied, so each area is prepared once more the first time.

The Saves page backs up and restores saves and imports saves from another folder; the About page has the version, the
source and the legal notes; the Support page has the author's WeChat Pay and Alipay codes, entirely optional.

There are three display modes: window (`fullscreen = 0` in `hayabusa.ini`), borderless (`fullscreen = 1`) and exclusive
fullscreen (`fullscreen = 2`); the launcher's Display page chooses the one to start in. In the game **Alt+Enter** goes
round: window -> borderless -> window -> fullscreen -> window ..., always a window between borderless and fullscreen;
each switch shows the mode and where the next one goes at the picture's bottom right. Quitting keeps the last mode and
which fullscreen Alt+Enter goes to from a window next (`fullscreen_kind`: 1 borderless, 2 fullscreen).

On a slow machine, set **Fullscreen size** on the Display page to "Window size" (`fullscreen_res = window`, default
`screen`): fullscreen and borderless then show the picture at the window size (the screen's shape, shrunk to fit it)
and scale it up over the screen with linear filtering, so the last full-screen passes of each frame have fewer pixels;
with the render resolution at "Window size" the 3D picture is drawn at that size too. The display's resolution stays:
borderless, Windows scales it; exclusive, the graphics card does before showing it. Measured on integrated graphics
(1920x1200 screen, 3x render, 1280x720 window): borderless 9.37 -> 8.47 ms a frame on average.

**Graphics card**: the dedicated one by default, the integrated one where there is none. On its first run, if Windows'
graphics settings have no preference for the program yet, it registers "high performance" for itself; to change it
later, use the launcher's Graphics page or Windows Settings > System > Display > Graphics, and the program never
overrides that choice. The log line
`host: Direct3D 9 device ... on '<card>'` names the card in use.

**Graphics settings** (the launcher's Graphics page, or `hayabusa.ini`): `shadow` scales the shadow map (1 = the Xbox's
128x128, default 4 = 512x512, up to 16); `vsync = 1` waits for the display's refresh in exclusive fullscreen (no
tearing; a window or borderless fullscreen never tears anyway; measured at almost no cost; off by default); `perfhud = 1` shows FPS, average and maximum frame interval, input-to-present latency, GPU/CPU/RAM/disk model and total use, the game's own use, the busiest thread and the system's busiest core; the panel keeps a fixed size and does not scale with the window (off by default); `aniso` anisotropic texture filtering (1 = off, 2-16); `above_normal = 1` puts the game ahead of ordinary programs while its window is in front (the launcher's "Ahead of other programs", 1.2.2; switching away undoes it; no gain that we could measure, off by default, best left off); `pass_scheduler = 1` runs the game's threads one at a time by the Xbox kernel's rules ("Console thread order" on the launcher's Play page, experimental; needs one core; measured at most about 0.3 ms more a frame on average and about 1.1 ms more in the slowest 1%, the same speed; in a development version a thread once waited over 2 s for its turn while Ninja Gaiden 2004 started, not seen again in 510 starts after later improvements, its cause not found; off by default, best left off; on the command line `--pass-scheduler` / `--no-pass-scheduler`). On the command line: `--vsync`,
`--perfhud`, `--aniso N`; command-line values hold for that run only and are not written back to `hayabusa.ini`.

**Keyboard and controller**: the game itself reads only its controller; each key presses one controller input (the default keys differ by game: see each series' notes). The launcher's Controls page changes them and can remap the controller's buttons. In `hayabusa.ini`: `kb_<input> = Key[,Key]` and
`padmap_<input> = <input>`. Keys do not reach the game while Alt is held.

**Supported controllers**: Xbox and other XInput controllers are read through Windows' XInput; the rest through the
built-in SDL3 (zlib licence, linked into `hayabusa.dll`), with no DS4Windows or similar needed (running one adds a virtual controller: one pad then takes two players' places): PS4 / PS5 controllers
(USB or Bluetooth), the Switch Pro Controller, Joy-Cons (a pair as one controller, or one held sideways), DirectInput pads
and USB adapters for PS1 / PS2 pads (whether an adapter rumbles depends on the adapter). A PS3 controller needs its
driver first (DsHidMini, for example). Buttons follow the Xbox layout by position: bottom A, right B, left X, top Y, so
the button marked B on a Nintendo pad is A; a PlayStation pad's touchpad click is Back. Several controllers can be
plugged in at once: in Ninja Gaiden they all drive the same character, in Dead or Alive and Tenchu 3 each is a
player (see [README-DOA.en.md](README-DOA.en.md)). A controller the built-in library does not
know cannot be used: the launcher's Controls page lists it as not recognised. If it has an X / D mode switch, set it to X
(Xbox mode). `--no-sdl-pads` keeps to XInput.

**Shader cache**: the first time the program meets a shader it compiles it on the spot, which can stutter; the result
is kept in `cache\shaders\` next to the program (shared by all seven) and read into memory at the next start, so it stutters no more.
The Graphics page's "Clear shader cache" button removes it after a confirmation; deleting the folder by hand is also safe.

**Online (Insignia, optional)**

The port keeps a "console" of its own in the save folder (`savedata\`): `online_eeprom.bin` is its identity and
`online_accounts.bin` its network settings, machine account and gamer accounts. The game goes online with these two
files only, not xemu's, and its own online code runs unchanged, as on a real Xbox. There are two ways to get a console
that can go online, both on the launcher's Online page ("How to register" has the same steps):

**A. Played online in xemu before: import from xemu** (the simplest)

1. Close xemu.
2. In the Import from xemu card, choose xemu's EEPROM (`eeprom.bin`) and hard disk image (`xbox_hdd.qcow2`) with
   "Choose file…". Both files are only read.
3. Press Import. The first time brings xemu's console over with its accounts; later imports add only the accounts not
   here yet (A and D here, A, B and C in xemu: A, B, C and D after). Accounts from another console can be imported too:
   they are encrypted again with this console's key.
   Players who had online play on in an earlier version get one import automatically the first time 2.2.0 goes online.

**B. Never used xemu: make and register a console in the port**

You need:

- Insignia's Setup Assistant, `Insignia-Setup.iso`, from Insignia's website.
- Microsoft's Xbox dashboard (updated to 5960, as Insignia asks). The port reads the Xbox Live dashboard's files from it
  and changes nothing. It is Microsoft's and cannot come with the port; any one of these will do:
  - an xemu hard disk image with the official dashboard, `xbox_hdd.qcow2` (registered with Insignia or not);
  - an image of your own Xbox's hard disk (made with XboxHDM, FATXplorer and the like);
  - a modded Xbox's whole C: copied off by FTP: choose its `xboxdash.xbe` when asked, and the port takes `xodash`,
    `fonts` and `xboxdash.xbe` from that folder.

  The ready-made image on xemu's website has no Microsoft dashboard (it has a simple stand-in) and does not work.

1. On the This console row, press New console: a new console (random serial number) is made in the save folder.
2. Press Register and choose `Insignia-Setup.iso`. In the Setup Assistant choose Register Xbox, then Quit when it succeeds.
3. Press Xbox Live (the first time it asks for the hard disk image or `xboxdash.xbe` above). In the dashboard, run the connection test in
   NETWORK SETUP: once it passes, the console has its machine account and can sign in. With a proxy's TUN on this step
   fails; see "If it cannot connect" below.
4. Still in the dashboard, make a gamertag with NEW ACCOUNT (fill it in as Insignia's instructions say).

**In the game**: on that game's Online page set Online to On and press Save. Where the game's online menu is and what it
offers differs by game; see each series' notes: Ninja Gaiden's leaderboards ([README-Ninja-Gaiden.en.md](README-Ninja-Gaiden.en.md)),
Dead or Alive Ultimate 1 and 2's DOA ONLINE ([README-DOA.en.md](README-DOA.en.md)), Tenchu's XBOX LIVE on its title menu
(see "Tenchu: Return from Darkness" below). The console, accounts and DNS are shared by all seven games: changing them on any game's Online page is the same.

**The accounts file's backup**: each run, before it first changes `online_accounts.bin`, the old one is kept as
`online_accounts.bak`; a missing or damaged `online_accounts.bin` is read back from it. To back up, copy the whole
`savedata` folder. When the console's files are damaged beyond that, the This console row offers Rebuild: the old files
are kept as `.old` and a new console is made, to be registered again.

**With xemu running**: a console imported from xemu is the same console as xemu's, so the game stays offline while xemu
runs (one console cannot sign in twice); a console made in the port is not affected.

**When the update fails in the game**: if a game's online update stops halfway, does not install, or the game asks for it
again every time, close the game, delete the folder named `$t` (where the game downloads the update to; no saves are there), and
start the game again to update. Every Xbox game that updates uses it; it is in one of `Partition3`, `Partition4` and
`Partition5` (which depends on what ran before), so delete it in whichever has one:

| Game | Where to look for `$t` |
|---|---|
| Ninja Gaiden Black, Ninja Gaiden (2004) | `savedata\Partition3` to `Partition5` |
| Dead or Alive 1 and 2 Ultimate | `savedata\cache_dou\Partition3` to `Partition5` |
| Tenchu: Return from Darkness | `savedata\cache_tenchu3\Partition3` to `Partition5` |

Ninja Gaiden (2004)'s and Dead or Alive 1 and 2 Ultimate's updates can also be installed on the launcher's Install page.

**Do you need InsigniaDNS.exe?** Not by default. First, two things with nearly the same name:

- **Insignia's public DNS**: Insignia's DNS server on the internet (`46.101.64.175`); nothing to install.
- **Local InsigniaDNS.exe**: a small program from Insignia running on your PC; it answers on that PC's LAN address.

The Online page's DNS "Lookups" choose between them:

- **Insignia public DNS** (the default, recommended): the port sends every DNS lookup of the game to it (change the
  address with `online_dns = …`), whatever xemu was set to, with no InsigniaDNS.exe. Only inside the port; the
  console's files are not changed.
- **Local InsigniaDNS.exe**: every lookup goes to a PC running InsigniaDNS.exe, at the InsigniaDNS.exe address entered.
  "This PC" finds InsigniaDNS.exe running on this PC and fills in its address. It listens on the LAN address
  (`192.168.x.x`) only; `127.0.0.1` does not work. The address is kept in the port's settings, not taken from the DNS
  entered in xemu, so on another PC or network change it here. Use it with a proxy's TUN on (see below).

The DNS in use row shows the DNS the game will actually use: "Automatic 46.101.64.175 (Insignia's public DNS)" or
"Manual 192.168.x.x (local InsigniaDNS.exe)", following the choice above. The DNS entered in the console's setting in xemu is not used and
no longer shown: the port sends every DNS lookup of the game to the address shown here.

**If it cannot connect:**

- Press Check network on the Online page first. It asks for `AS.XBOXLIVE.COM` the way the lookups are set:
  - an address: DNS works;
  - `198.18.x.x`: a proxy's (Clash etc.) TUN / fake-ip mode captures DNS;
  - no answer: check the network, or the InsigniaDNS.exe on that PC.

  To keep TUN on: **turn TUN off, start InsigniaDNS.exe, turn TUN back on**, then choose "Local InsigniaDNS.exe".
  InsigniaDNS.exe on a LAN address (`192.168.x.x`) is not captured by TUN. Or just turn TUN off and use Insignia's
  public DNS.
- With TUN on and Insignia's public DNS, Register still succeeds (it goes over HTTPS, which reaches Insignia through the
  proxy), but the dashboard's connection test fails and no machine account is made. So the launcher checks DNS before it
  opens the dashboard and, when lookups are captured, says so instead; it also says so when the dashboard closes and
  the console still has no machine account.
- The game also shows why it cannot connect in the bottom-right corner: DNS captured, DNS not answering, xemu running,
  files not valid.
- In the game's "cannot connect" / "repair gamertag" boxes, Ⓐ opens the Xbox Live dashboard; without the dashboard's
  files (Xbox Live never pressed in the launcher and no xemu hard disk image chosen) Ⓐ cancels like Ⓑ.
- In `hayabusa.log`, search for `online:` and `[net]` to see whether the identity was read and what DNS answered.

**How online play works (in plain words)**

The original Xbox Live closed long ago. Insignia is a replacement run by the community: its servers act as the old Xbox
Live so that old games can go online again. To reach it, the port does four things:

1. **The game's own online code.** The game already has everything for going online (signing in, leaderboards,
   encrypted traffic). The port rewrites none of it and lets it run as it is, so to the game this is Xbox Live as it
   always was.
2. **A pretend network card.** A real Xbox has a network card; a PC port has none. The port imitates the Xbox's card in
   software: what the game sends to it, the port hands to Windows to send on the internet, and the servers' replies go
   back into the card for the game. The game posts letters in its own mailbox; the port is the postman.
3. **The identity of a registered console.** Insignia only accepts registered Xboxes. The port keeps a virtual Xbox of
   its own in the save folder: its identity card (console serial and keys) in `online_eeprom.bin`, the accounts in
   `online_accounts.bin`. It can be brought over from the one you registered in xemu, or made new and registered with
   Insignia's own Setup Assistant. A console brought from xemu cannot sign in from xemu and the port at the same time, as
   one ID card cannot be shown in two places at once.
4. **Another phone book (DNS).** The first step online is looking up where the Xbox Live servers are: DNS, a phone book.
   In an ordinary phone book, Xbox Live's numbers were disconnected long ago; Insignia's phone book points those names at
   Insignia's own servers. Whichever book the game asks, the port asks Insignia's instead: "Insignia public DNS" uses
   the one Insignia keeps on the internet; "Local InsigniaDNS.exe" uses the one the small program on your PC keeps, for
   when a proxy captures lookups.

So the game believes it reached the old Xbox Live, and Insignia believes a real Xbox (the one you registered) is calling;
the two match, and you can sign in and see the leaderboards.

In one sentence: the game stays as it is; the port gives it a network card and a registered console's identity, and
swaps the phone book for Insignia's.

Details and evidence: `project/docs/09_联网_Insignia.md`.

## Tenchu: Return from Darkness

*Tenchu: Return from Darkness* (FromSoftware / Activision) has no notes of its own yet; what differs from the other two
series:

- **Releases**: the Japanese disc and its Simplified Chinese translation (since 1.3.2.1; their saves are in the same place, loading one
  in the other was not tried), the US and
  European discs. The European one picks English (`UK.xbe`) or French (`France.xbe`) by
  the Xbox system language itself. The launcher knows the image by its `default.xbe`, installs it to `game_tenchu3\`; the
  program is `Tenchu Return from Darkness.exe`.
- **Picture**: 4:3 only, no widescreen, so the launcher's aspect list has only 4:3; no voice.
- **Controllers and keyboard**: in co-op and versus each player has a controller or a set of keys: the one whose A picks the
  mode is player 1, START from the other joins as player 2 in a two-player mode. Two can share one keyboard, or one plays on a
  controller and one on the keyboard (a single controller is player 1; "Swap 1P / 2P" on the Controls page makes it player 2);
  each player's controller has remapped buttons of its own. This game walks with the left stick and changes items with the
  D-pad. The default keys: player 1's are the earlier versions' (W S A D move, T G F H change the item, J K L I are X Y A B,
  O and Q the left and right triggers, B is Start) but for the camera, now on Y M U P (up, down, left, right), since the arrows
  are player 2's to walk with; player 2 moves with the arrows, Delete and Page Down change the item, number pad 1 2 3 5 are X Y A B, 4 6 the
  triggers, + is Start. All can be changed. Keys and remapped buttons changed in an earlier version are kept for player 1
  (the buttons for every controller).
- **Online**: tested by the author on the US disc: signing in to Insignia from XBOX LIVE on the title menu and the
  leaderboards work. The Japanese disc, its translation and the European disc are untested.
- **Not tested yet**: a playthrough from beginning to end (some missions and the two-player modes of the US disc have been
  played); real controllers; writing saves; no comparison with xemu's pictures or sound; the
  shaders made ahead (`seed\`) end at the first mission's opening, so a later scene hitches the first time. With a
  problem, please attach `logs\tenchu3.log`.

Details and evidence: `project/docs/39_天诛3静态分析.md`, `project/docs/40_天诛3移植计划.md`.

## Running on Windows and Linux

### Windows

- **Needs**: Windows 10 or 11 (64-bit; the program itself is 32-bit), a graphics card with Direct3D 9 (an integrated one will
  do), and your own game image. Nothing else to install.
- **Graphics card**: at the first start, if you have not set a Windows "graphics preference" for the game program, it sets
  "high performance", so a laptop with a dedicated card uses it. A preference you set is left alone.
- **Log**: started from the launcher, `logs\hayabusa.log`; started by double-clicking a game program (`Ninja Gaiden Black.exe` / `Ninja Gaiden.exe`), `hayabusa.log`
  next to it. Please attach it to a report.
- **When the game cannot start** it says why (from 2.2.36.3): when Direct3D cannot start, for example, which step failed, what the
  error code means, the card and its driver version, and what to try - then it exits instead of crashing.
- A few anti-virus programs give false alarms; see "Known issues".

### Linux (Wine / Proton)

There is no separate Linux build: the Windows one runs in Wine or Proton.

**Tested so far**:

| Setup | State |
|---|---|
| Standard Wine 10.0 (WineHQ's own packages, Ubuntu 24.04; the author, 2026-11-18, 2.2.36.2 / 2.2.36.3) | Start, the opening movie, the title, the main menu and leaving from the main menu all fine, with no error. Through Wine's own Direct3D translation (wined3d), rendered in software under WSL, so speed was not measured |
| Batocera v44 (wine-proton; Celeron 1037U + GT730, AMD A8-7500; one player, 2.2.36.x and every version since, 2026-11-30) | The player reports the game fully working: no texture errors, no hangs. An `autorun.cmd` with `CMD="Ninja Gaiden Black.exe"` goes straight into the game (below). The 1037U's HD4000 integrated graphics with `window = 400x300` in `hayabusa.ini` runs at 55 fps or more, playable. Earlier, 2.2.36.2 fixed "not enough free blocks" at every start and the launcher's boxes; some CG movies standing still were reported then; the player confirms they no longer do |
| Steam Deck, Proton 11.0-2 (a player, 1.1.x) | Ran; two differences between Proton and Windows were fixed then (1.1.3 a "dirty disc" message at start, 1.1.4 a crash after the warning screen); no Deck report on later versions yet |

**Steam Deck**:

1. In desktop mode, unpack the archive.
2. Steam -> "Add a Game" -> "Add a Non-Steam Game", choose `XBOX OG NINJA x DOA PC Launcher.exe`.
3. Right-click it -> "Properties" -> "Compatibility", tick "Force the use of a specific Steam Play compatibility tool" and choose Proton (11.0-2 was tried; Experimental works too).
4. Start it, install the game or choose its folder in the launcher, then play. Later, start it from the library in game mode.
5. In Proton the Deck's controls are an Xbox pad. The screen is 16:10: choose "Widescreen (16:10 monitor)" under the launcher's aspect setting.

**Other Linux (Wine, Lutris, Bottles, Batocera...)**:

1. Use Wine 10 or newer. **The program is 32-bit, so the card's 32-bit drivers are needed**, for example:
   - Debian / Ubuntu: `sudo apt install libgl1-mesa-dri:i386 mesa-vulkan-drivers:i386` (NVIDIA's own driver: its 32-bit libraries)
   - Arch: `lib32-mesa` and `lib32-vulkan-radeon` / `lib32-vulkan-intel` / `lib32-nvidia-utils`

   Without them the game shows what failed and what to install, and exits (from 2.2.36.3).
2. Run the launcher: `wine "XBOX OG NINJA x DOA PC Launcher.exe"`, install the game, set things up and play; or run
   `wine "Ninja Gaiden Black.exe"` (Black) or `wine "Ninja Gaiden.exe"` (2004) directly. With Steam, Proton as in steps 2-4 for the Deck works too.
3. Batocera: put the whole folder in `roms/windows` with a name ending in `.pc`, and an `autorun.cmd` in it with the line
   `CMD="Ninja Gaiden Black.exe"`: it goes straight into the game (install the game and set it up in the launcher first). A player
   uses wine-proton. On an old machine (like a Celeron 1037U's HD4000 integrated graphics) a small `window` in `hayabusa.ini`, such as
   `400x300`, ran at 55 fps or more for that player. Batocera and similar systems: also try another Wine runner, or switch DXVK on or off. DXVK turns Direct3D 9 into Vulkan and is usually
   faster than Wine's own translation (not measured by the author); outside Batocera, `winetricks dxvk`.

**Good to know on Linux**:

- **Chinese in the launcher and in error boxes**: Wine usually has no Chinese font. From 2.2.36.2 the launcher then shows in
  English with no icons; from 2.2.36.3 error boxes show their English part only. For Chinese, copy any Chinese font (Windows'
  `msyh.ttc`, `NotoSansCJK-Regular.ttc`, WenQuanYi) into the Wine prefix's `drive_c/windows/Fonts`. The game's own Chinese
  comes from its own font and is not affected.
- **Free space**: some file systems tell Wine nothing about free space (0). From 2.2.36.2 the program then writes 1 MB to see
  whether the disk is full, instead of a false "not enough free blocks".
- **A crash when a character loads**: most likely a cache written wrong (an old build killed, or the machine switched off, while it
  hung). Delete what is in `savedata`'s `Partition4` and `Partition5` (only the cache, the game rebuilds it; **leave `Partition1`,
  your saves, alone**). The first start after that rebuilds the cache and the opening movie may be garbled once; then it is fine.
- **Shaders**: the game compiles shaders with Wine's / Proton's own `d3dcompiler_47`; if things are missing from the picture, try
  `winetricks d3dcompiler_47`.
- Online play (Insignia) has not been tried under Wine.
- Please send the log (see Windows above) with an issue.

## Building

The project is built with Visual Studio 2017 (x86 C++ tools) and CMake, as a 32-bit program:

```
cmake -S loader -B build -G "Visual Studio 15 2017" -A Win32
cmake --build build --config RelWithDebInfo
```

This produces the seven game programs, the launcher and `hayabusa.dll` in `build\RelWithDebInfo\`. `loader/CMakePresets.json` also has upstream's
Visual Studio 2022 / 2026 presets.

**SDL3**: at configure time CMake downloads the SDL3 3.4.18 source release (SHA256 checked) and builds it with the
program; `-DNGB_SDL3_DIR=<path>` builds from an unpacked copy instead.

**Icon**: Ninja Gaiden's two programs carry `launcher/art/icon.ico` (the Dragon Sword), Dead or Alive's four
`launcher_doa/art/icon.ico`, Tenchu's `launcher_tenchu/art/icon.ico`, the launcher `launcher/art/launcher.ico` (see "Legal"; the first and the launcher's are
drawn by `tools/make_icons.py`). For another icon or none, configure with `-DPORT_ICON=<path to .ico>` /
`-DDOA_ICON=<path to .ico>` / `-DTENCHU_ICON=<path to .ico>` / `-DLAUNCHER_ICON=<path to .ico>`, or set them empty.

**Release zip**: run `tools\make_release.ps1 -Bin <build folder>\RelWithDebInfo -GameFolder <Ninja Gaiden's games>
-DoaGameFolder <Dead or Alive's games>` for `dist\xbox-og-ninja-x-doa-pc-launcher-<version>-win32.zip` (the launcher,
the seven game programs, `hayabusa.dll`, `seed\`, three pairs of READMEs, LICENSE) and a symbols zip. Before packing, the
script checks every seed, the version numbers, the icons and a Windows Defender scan, and runs the Ninja Gaiden and Dead or Alive checks (Tenchu has the start and device checks).

## Diagnostics

Started with `--press-file <file>`, the game runs each line appended to that text file at once:

| Command | Effect |
|---|---|
| `shot:name` | capture the next whole frame as `name.png` |
| `trace` / `trace:N` | log every draw of the next frame (or the next N): states, textures, vertices, callers, the constants the vertex program reads; dump the render targets |
| `cfg:pixwatch:X,Y` | in a traced frame, read one screen pixel back before every draw and log the draws that change it |
| `cfg:pixwatchrt:address` | the same for a render target (by its data address) |
| `cfg:skipcaller:address` | skip the draws with that return address on the call stack, to find who draws something |
| `cfg:<switch>:0` / `:1` | turn a fix off / on live to compare with the original, e.g. `rhwedge`, `edgemirror`, `vsdivide`, `rhwoffset` |

The start option `--debug-frame N` names a frame to trace.

Start options for tracking down performance and hitches:

| Option | Effect |
|---|---|
| `--hitch-detail` | a frame over 50 ms gets lines saying where its time went: draw calls, buffer locks, texture create / decode / upload, shader compiles, each thread's CPU, GPU time |
| `--perf-at S:D` | record performance for D seconds from second S into `perf\` (with samples of the game's code in frames over 20 ms); the report is written only when the time is up |
| `--vsh-record file` | record the game's vertex programs used, for `tools/make_vsh_seed.py` |
| `--trace` | log every kernel call (a large log) |
| `--log-vsh` | write each vertex program's disassembly |
| `--compile-budget MS` | the compile budget (off by default; see Smoothness above) |
| `--set key=value` | any hayabusa.ini setting from the command line (background test runs read no hayabusa.ini) |
| `--compile-port-shaders` | every variant of the port's own shaders compiled into the cache at start, for the seed |
| `--no-draw-warm` / `--no-tex-pool` / `--no-cpu-tex` / `--ring-discard` | turn the matching smoothness change off, to compare |
| `--no-device-hold` | bound textures, palettes, streams, index buffers and render targets not counted as held by the device (as before, textures put back where they were), to compare |
| `--cpu-tex-verify` | the game still computes every ripple texture, compared byte for byte with the kept one |
| `--ffp-vs` / `--ffp-vs-check N` | generated vertex shaders instead of D3D9's fixed-function pipeline (off) / both drawn and compared per pixel |

## Layout

| Path | Contents |
|---|---|
| `loader/` | loader source: `kernel/` kernel HLE; `d3d/` Direct3D 8 → 9, with NV2A vertex programs and register combiners translated to HLSL; `audio/` DirectSound mixing; `input/`; `ngb/` Ninja Gaiden address tables and patches |
| `project/docs/` | project documents (Simplified Chinese): inputs, toolchain, static analysis, loader and kernel, graphics, audio / input / saves, verification matrix, evidence ledger |
| `project/tools/` | analysis and comparison scripts: XBE census, function tables, image comparison, xemu save export and more |
| `launcher/` | the launcher (in progress, see `project/docs/08_PC启动器计划.md`): install from a disc image, choose the game folder, start the game; `art/` holds its background art |
| `notes/` | upstream's analysis results for BLACK |

Decompiler and disassembler output, game files and test-run folders stay local and are not in the repository.

## How it works

Each game program (`Ninja Gaiden Black.exe` / `Ninja Gaiden.exe`, one source built twice) is a small stub linked at the XBE's base address, so that it holds that address range before Windows can
put anything there. `hayabusa.dll` maps `default.xbe` into the range, provides the Xbox kernel functions the game
imports, and patches the entry points of the Xbox libraries (Direct3D 8, DirectSound, XAPI) to go to PC
implementations.

The game program runs with Data Execution Prevention (DEP) on: the original code only runs from memory `hayabusa.dll`
marks executable itself (the XBE range, contiguous memory, thunk pages); all other memory is not executable.

The Ninja Gaiden main program is an LTCG build (register arguments, inlined functions), so its library function
table was checked address by address; the launched programs use plain D3D8, and their tables are generated from
XbSymbolDatabase's results. Every emulation rule needs a basis: the original program, xemu / documentation, hardware
specifications or a measured comparison. The bases are recorded in `project/docs/07_证据盘点.md`.

## Legal

This project is not affiliated with or endorsed by Koei Tecmo, Team NINJA, FromSoftware, Activision or Microsoft. Ninja
Gaiden and Dead or Alive are trademarks of Koei Tecmo; Tenchu is a trademark of FromSoftware; Xbox is a trademark of Microsoft. Neither the repository nor the package contains game code or
data, or code from the Microsoft Xbox Development Kit. Please use your own legally obtained copies of the games.

The exceptions are the pictures in `launcher/art/` and the programs' icons:
- the launcher's backgrounds: Ninja Gaiden's taken from the author's own website (its Ryu Hayabusa key art is Koei
  Tecmo's); Dead or Alive's screenshots of the games running in this port, Koei Tecmo's artwork; Tenchu's the US game's title
  screen running in this port, its rights holders' artwork;
- the icons: Ninja Gaiden's the game's Dragon Sword texture on a plate drawn by the author (`tools/make_icons.py`);
  Dead or Alive's "DOA" lettering drawn by the author (`tools/make_doa_icon.ps1`), Tenchu's 天诛 lettering on the same
  plate with an indigo bar (the same script) and the launcher's 隼 over two crossed bars, drawn by the author
  (`tools/make_icons.py`), all three with no game art;
- the author's own two payment codes.

They are used only for the interface and the description of this non-commercial fan port; the sources are in
`launcher/art/SOURCES.md`. The sources of the screenshots in each series' notes are in `docs/screenshots/`.

This project is free software under the GNU General Public License, version 2 or (at your option) any later version.
See `LICENSE`.

## Thanks

- [black-pc](https://github.com/Spark198rus/black-pc) (Spark198rus): the loader this project is built on, first a
  native port of BLACK (2006 shooter, not Ninja Gaiden Black).
- [ngbrecomp](https://github.com/gamboozino/ngbrecomp) (GPL-2.0): the D3D symbol table of the Ninja Gaiden main
  program; these approaches also follow it (each reimplemented in this project's own structure, no code copied; taken
  from its latest version at the time):
  - a shader seed in the package (`packaging/d3d-seed.bin`, `docs/renderer.md`), 2.2.31.
  - the game's vertex programs shipped only as where they are in `default.xbe` and read from the player's copy at
    start (the same idea as `d3d-seed.bin`), 2.2.31.
  - the saved volumes applied at a cold start (0.9.54 #182, `src/sound_boot.c`), 2.2.31.
  - the compile budget: shaders past it compile in the background, cached ones are always made at once (0.9.68 #94,
    #21), 2.2.31, as an option that is off by default.
  - presenting a picture as soon as it is drawn, not on the beat (0.9.70 `docs/TECHNICAL.md` "Presentation"), 2.2.33's
    low-latency present; its steady-time present (pace_target) was tried too and gave more late frames under this
    project's D3D9 exclusive fullscreen, so it was not taken.
  - ngbrecomp also ships a draw-state warm-up table (`packaging/shader-seed/states.bin`); this project's draw-state
    replay was worked out by measuring the D3D9 drivers (lights' shapes, the matrices' 0/1 structure, ...), with its
    own format and method.
  - earlier releases: the HUD's in-play test (`src/hud.c`, 2.2.27), the chapter-2 pond's NaN LOD bias as -16 (#16,
    2.2.18), the load meter (#50, #96).
- [xemu](https://xemu.app) and [Cxbx-Reloaded](https://github.com/Cxbx-Reloaded/Cxbx-Reloaded): references for how
  the Xbox kernel and the NV2A behave (no code copied).
- [genma-pc](https://github.com/w1284603830/genma-pc): a similar native Xbox port, a reference for CLIPPLANE and other
  behaviour.
- [XbSymbolDatabase](https://github.com/Cxbx-Reloaded/XbSymbolDatabase): identifies the Xbox library functions in the
  game.
- [SDL3](https://libsdl.org) (zlib licence, linked into `hayabusa.dll`): reads the controllers beyond XInput and their
  rumble.

Developed by 哈雅布撒 (Bilibili) with Claude Code.
