# The runtime and the game programs (`loader/`)

`hayabusa.dll` runs one original-Xbox game natively in a 32-bit Windows process: it maps the player's `default.xbe` at its own
address, runs its x86 code as it is, and answers the Xbox kernel, Direct3D 8 (on Direct3D 9), DirectSound (a software mixer
into XAudio2), XAPI input (XInput, SDL3, keyboard) and the network card itself. Seven small programs, one a game, load it.
What it was when it ran Criterion's BLACK alone: `docs/BLACK-loader.md`.

## Build

```
cmake -S loader -B build -G "Visual Studio 15 2017" -A Win32
cmake --build build --config RelWithDebInfo
```

Releases are built with Visual Studio 2017; `CMakePresets.json` has 2022 and 2026. Configuring downloads SDL3's source (SHA-256
checked), or takes `-DNGB_SDL3_DIR=<folder>`. Python 3 is wanted for the layer check. Output in `build\RelWithDebInfo\`: the seven
programs, the launcher, `hayabusa.dll`, and the tests, which run as part of the build: a failed test fails it.

## Run one by hand

```
"build\RelWithDebInfo\Ninja Gaiden Black.exe" game\x21\default.xbe --hdd run\test\hdd --log run\test\game.log --background --offline
```

Use a hard disk folder of its own for every test. `--help` lists the options; the settings and the diagnostics (`--press`,
`--press-file`, `cfg:` switches, `--perf-at`) are described in the root `README.md` under 诊断工具 (Diagnostics).

| Option | What |
|---|---|
| `--hdd DIR` | the Xbox hard disk's folder |
| `--log FILE` | the log; unimplemented calls, violations and crashes are named there |
| `--timeout S` | end after S seconds |
| `--background` | do not take the foreground (tests) |
| `--offline` | no network |
| `--scale K`, `--aniso N` | render scale and texture filtering; speed is compared at 4 / 16 (integrated graphics) and 8 / 16 (dedicated) |
| `--press "20s:start,24s:a"` | a script of pad presses |
| `--screenshot DIR`, `--shot-every N` | pictures |
| `--perf-at S:D`, `--hitch-detail` | where the time goes; what made a frame late |
| `--hooks-dump FILE` | every library function and what took its place |

## Layout

| Place | What |
|---|---|
| `stub/stub.c` | the game programs: tiny, linked so that their image reserves the XBE's addresses |
| `src/main.cpp`, `image.cpp`, `game_load.cpp` | arguments, the build found by SHA-256, the XBE mapped, the order of the start |
| `src/kernel/` | the Xbox kernel: export table, memory, threads, files, timers |
| `src/d3d/` | Direct3D 8 on Direct3D 9: state, textures, draws; vertex programs and register combiners to HLSL; frame clock; shader cache |
| `src/audio/` | DirectSound: mixer, 3D and HRTF, reverb, effects, output; the player's soundtracks |
| `src/input/` | pads, ports, remapping, voice |
| `src/net/`, `dashboard.cpp`, `title_update.cpp` | the network card, Insignia, the dashboard, title updates |
| `src/xdk/` | what differs between versions of the Xbox libraries |
| `src/games/` | everything that is about one game (below) |
| `../shared/` | what the launcher and the runtime both read: settings, known programs, file names |

`src/games/<game>/`: `game.cmake` (its program and files), `programs.cpp` (what the program looks for and says), `profiles.h` (one
`BuildProfile` for each known edition: addresses and facts), the library functions' tables (generated; the script is named at
the top), and its own patches. `games.cpp` registers the modules, `known_builds.cpp` looks a build up.

Dependencies go one way: `games/` > `xdk/` > the rest. The shared code names no game and holds no game address;
`tools/check_layers.py` runs in every build and stops it, `tools/check_addresses.py` runs in the GitHub build.
To add a game: `project/docs/44_新增游戏指南.md`.
