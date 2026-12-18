# Ninja Gaiden Black and Ninja Gaiden (2004) (games/ngb/, games/ng04/, games/ninja_gaiden/): their HLE tables (with the
# aux tables of the dashboard and 2004's updater, and the Ninja Gaiden Black library replacements other games' tables use),
# their code and their two programs (loader/CMakeLists.txt includes every games/<game>/game.cmake).
set(NGB_NINJA_GAIDEN_TABLES
  src/games/ngb/hle_tables.cpp
  src/games/ninja_gaiden/aux_tables.cpp
  src/games/ninja_gaiden/programs.cpp
)
list(APPEND NGB_GAME_TABLE_SOURCES ${NGB_NINJA_GAIDEN_TABLES})
list(APPEND NGB_GAME_INSTALLS install_ninja_gaiden) # its module's install (games/games.cpp kModules)
target_sources(hayabusa PRIVATE
  ${NGB_NINJA_GAIDEN_TABLES}
  src/games/ngb/ngb_aspect.cpp
  src/games/ngb/ngb_music51.cpp
  src/games/ngb/ngb_exitmenu.cpp
  src/games/ngb/d3d_ngb.cpp
  src/games/ng04/ng04_exitmenu.cpp
  src/games/ninja_gaiden/install.cpp
  src/games/ninja_gaiden/ngb_livedash.cpp
  src/games/ninja_gaiden/ngb_cpu_textures.cpp
  src/games/ninja_gaiden/ngb_sound_boot.cpp
  src/games/ninja_gaiden/xtex.cpp
)
# PORT_ICON, Ninja Gaiden's: the Dragon Sword from the game's weapons page (launcher/art/sword.png), in the repository and
# the release at the user's decision (2026-10-22; CLAUDE.md, README Legal); since 2026-12-12 over the launcher's steel bar on
# Dead or Alive's plate: launcher/art/icon.ico, drawn by tools/make_icons.py.
set(PORT_ICON "${CMAKE_CURRENT_SOURCE_DIR}/../launcher/art/icon.ico" CACHE FILEPATH "Ninja Gaiden's .ico; empty: no icon")
ngb_game_program(black 1 "Ninja Gaiden Black" "Ninja Gaiden Black" "${PORT_ICON}")
ngb_game_program(ng04 2 "Ninja Gaiden" "Ninja Gaiden (2004)" "${PORT_ICON}")
