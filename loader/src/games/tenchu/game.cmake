# Tenchu 3 (games/tenchu/): its HLE tables and its program (loader/CMakeLists.txt includes every games/<game>/game.cmake).
set(NGB_TENCHU_TABLES
  src/games/tenchu/tenchu_tables.cpp
  src/games/tenchu/programs.cpp
)
list(APPEND NGB_GAME_TABLE_SOURCES ${NGB_TENCHU_TABLES})
target_sources(hayabusa PRIVATE ${NGB_TENCHU_TABLES} src/games/tenchu/tenchu.cpp)
list(APPEND NGB_GAME_INSTALLS install_tenchu) # its module's install (games/games.cpp kModules)
# TENCHU_ICON, Tenchu 3's: 天诛 (larger, thinner-edged at 16 and 24 px) on Dead or Alive's plate with an indigo bar, drawn by
# tools/make_doa_icon.ps1 (no game art; the user chose the indigo one, 2026-12-14).
set(TENCHU_ICON "${CMAKE_CURRENT_SOURCE_DIR}/../launcher_tenchu/art/icon.ico" CACHE FILEPATH "Tenchu 3's .ico; empty: no icon")
# Its image ends at 0x01BE6000 (.data's virtual size 0x17A4D1C, project/docs/40), past the default reserve's 0x01090000.
# RESERVE 0x1C00000 ends it at 0x01C10000: 168 KB past the image's end in all four builds, more than tools/check_xdk.py's
# 64 KB margin.
ngb_game_program(tenchu3 8 "Tenchu Return from Darkness" "Tenchu: Return from Darkness" "${TENCHU_ICON}" RESERVE 0x1C00000)
