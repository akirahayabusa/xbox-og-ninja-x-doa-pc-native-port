# Dead or Alive (games/doa/): its HLE tables, its code and a program for each game (loader/CMakeLists.txt includes every
# games/<game>/game.cmake).
set(NGB_DOA_TABLES
  src/games/doa/doa_tables.cpp
  src/games/doa/programs.cpp
)
list(APPEND NGB_GAME_TABLE_SOURCES ${NGB_DOA_TABLES})
list(APPEND NGB_GAME_INSTALLS install_dead_or_alive) # its module's install (games/games.cpp kModules)
target_sources(hayabusa PRIVATE ${NGB_DOA_TABLES} src/games/doa/doa.cpp)
# DOA_ICON, Dead or Alive's: "DOA" on a plate, drawn by tools/make_doa_icon.ps1 (no game art), as in the DOA port
# (the user, 2026-12-11: its own icon).
set(DOA_ICON "${CMAKE_CURRENT_SOURCE_DIR}/../launcher_doa/art/icon.ico" CACHE FILEPATH "Dead or Alive's .ico; empty: no icon")
# A program for each game (4-7, games/doa/programs.cpp), names as doa-native's. Target doa builds the four.
ngb_game_program(doa1 4 "Dead or Alive 1 Ultimate" "Dead or Alive 1 Ultimate" "${DOA_ICON}")
ngb_game_program(doa2 5 "Dead or Alive 2 Ultimate" "Dead or Alive 2 Ultimate" "${DOA_ICON}")
ngb_game_program(doa3 6 "Dead or Alive 3" "Dead or Alive 3" "${DOA_ICON}")
ngb_game_program(doax 7 "Dead or Alive Xtreme Beach Volleyball" "Dead or Alive Xtreme Beach Volleyball" "${DOA_ICON}")
add_custom_target(doa DEPENDS doa1 doa2 doa3 doax)
