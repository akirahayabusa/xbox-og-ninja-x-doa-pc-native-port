# BLACK (games/black/): its HLE tables and its code, in hayabusa.dll (loader/CMakeLists.txt includes every
# games/<game>/game.cmake). No program of the release's: black-pc's own game.
list(APPEND NGB_GAME_TABLE_SOURCES src/games/black/hle_tables.cpp)
list(APPEND NGB_GAME_INSTALLS install_black) # its module's install (games/games.cpp kModules)
target_sources(hayabusa PRIVATE
  src/games/black/hle_tables.cpp
  src/games/black/black.cpp
  src/games/black/timing.cpp
  src/games/black/fov.cpp
  src/games/black/fe/calls.cpp
  src/games/black/fe/vars.cpp
  src/games/black/fe/pc_settings.cpp
  src/games/black/fe/apt.cpp
  src/games/black/fe/pages.cpp
  src/games/black/fe/bind_list.cpp
  src/games/black/fe/pause_ui.cpp
  src/games/black/input/mouselook.cpp
  src/games/black/input/autoaim.cpp
  src/games/black/input/bindings.cpp
  src/games/black/input/movies.cpp
)
