# XBOX OG NINJA x DOA: seven original-Xbox games as native Windows programs

32-bit Windows programs that load the player's own `default.xbe`, map it at its own address and run its original x86 code;
the Xbox kernel, Direct3D 8, DirectSound, XAPI input and the network card are replaced (HLE). One runtime (`hayabusa.dll`),
seven game programs, one launcher. Games: Ninja Gaiden Black, Ninja Gaiden (2004), Dead or Alive 1 Ultimate, 2 Ultimate, 3,
Xtreme Beach Volleyball, Tenchu: Return from Darkness. The project began as a port of Criterion's BLACK, whose code is kept
(`loader/src/games/black/`) but not released; `NOTES.md`, `TODO.md`, `docs/ROADMAP.md` and `PC_SETUP.md` are its history (2026-10).

## Read first

| For | Read |
|---|---|
| What a player gets, the build commands, the switches | `README.md` (`README.en.md`), `README-Ninja-Gaiden.md`, `README-DOA.md` |
| What is still open: the one list | `project/docs/48_待办总表.md` |
| The order of work, what was done and the evidence | `project/docs/46_优化路线图.md` |
| Adding a game or an edition, the checks, the release list | `project/docs/44_新增游戏指南.md` |
| The runtime, its options and folders | `loader/README.md` |
| Findings by subject (graphics, sound, files, online...) | `project/docs/`, numbered |

## Where things go

- Dependencies go down only: `loader/src/games/<game>/` > `loader/src/xdk/` > the shared code. The shared code names no game
  and holds no game address: `tools/check_layers.py` stops the build otherwise, `tools/check_addresses.py` the release checks and the
  GitHub build.
- The shared code does what the console does. A game's exception is in its own folder: data in its `BuildProfile`
  (`games/<game>/profiles.h`), behaviour in `GameHooks` (`games/games.h`), with the evidence.
- What both the launcher and the game programs know (settings, known programs by SHA-256, names of files) is in `shared/`.
- Generated tables (`*functions.inc`, `*_tables.inc`, `tests/reach/`) are made by the scripts named at their top, not edited.

## Rules

- Never commit game data: discs, `*.xbe`, saves, disassembly, pictures of the games beyond the decided exceptions (README,
  Legal). The repository holds addresses, sizes and names. No Microsoft XDK code.
- A change of behaviour has evidence (address, log, picture) and a switch back to the old way; say what was not tested.
- Nothing added may slow a game. Speed is compared at high quality: integrated graphics `--scale 4 --aniso 16`, dedicated
  `--scale 8 --aniso 16`; the quality is named with every number.
- A test run gets a hard disk folder of its own (`--hdd`), never the player's saves. Release packages hold no test code.
- Help in the launcher changes with the behaviour it describes, in both languages.
- Commits, pushes and releases are the maintainer's decision.

## Checks

The build runs its own tests and stops when one fails (`loader/CMakeLists.txt`, `tests/`). With the games at hand:
`tools/ngb_checks.ps1`, `tools/doa_checks.ps1`, `tools/device_checks.py`, `tools/hrtf_tables_check.py`; `tools/make_release.ps1`
runs them all before it packs.
