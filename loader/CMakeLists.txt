cmake_minimum_required(VERSION 3.24)
if(POLICY CMP0184)
  cmake_policy(SET CMP0184 NEW) # MSVC_RUNTIME_CHECKS property
endif()
project(black_loader VERSION 1.3.2.1 LANGUAGES C CXX) # XBOX OG NINJA x DOA from 1.0.0 (the user, 2026-12-12; Ninja Gaiden alone ended at 3.0.0): the release number (About box, first log line); a 4th part for a fix release
if(PROJECT_VERSION_TWEAK STREQUAL "")
  set(NGB_VERSION_TWEAK 0)
else()
  set(NGB_VERSION_TWEAK ${PROJECT_VERSION_TWEAK})
endif()
set(NGB_VERSION_STRING "1.3.2.1") # test packages carry -tN (1.1.5-t..1.1.8-t, 2.2.0-t1, -t2); releases none

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
  message(FATAL_ERROR "The loader must be 32-bit: configure with -A Win32 (or use the 'win32' preset).")
endif()
if(NOT MSVC)
  message(FATAL_ERROR "MSVC (cl or clang-cl) is required: the loader uses MSVC x86 inline asm and linker options.")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# The version block in each program's Properties > Details (version.rc.in): product, version, description.
function(ngb_version_info target type desc file)
  set(NGB_RC_TYPE ${type})
  set(NGB_RC_DESC "${desc}")
  set(NGB_RC_FILE "${file}")
  set(NGB_RC_INTERNAL ${target})
  configure_file("${CMAKE_CURRENT_SOURCE_DIR}/version.rc.in" "${CMAKE_CURRENT_BINARY_DIR}/version_${target}.rc" @ONLY)
  target_sources(${target} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/version_${target}.rc")
endfunction()

# The games' registry (games/games.cpp: the modules, kept_stops.cpp, known_builds.cpp: the known programs) and, added by
# each game's games/<game>/game.cmake (below), its HLE tables and its programs' list: the runtime and reach_test both
# build them.
set(NGB_GAME_TABLE_SOURCES
  src/games/games.cpp
  src/games/kept_stops.cpp
  src/games/known_builds.cpp
)
set(NGB_GAME_INSTALLS) # each module's install function (games/modules.h), named by its game.cmake

# hayabusa.dll, the runtime of every game program (blackrt.dll before 2026-12-11, the user's decision when Dead or Alive
# came in: one runtime, Dead or Alive port's name): XBE loader, HLE kernel, hooks. Everything that is real code lives here.
add_library(hayabusa SHARED
  ${NGB_GAME_TABLE_SOURCES}
  src/main.cpp
  src/log.cpp
  src/xbe.cpp
  src/image.cpp
  src/xthread.cpp
  src/irql.cpp
  src/game_cpu.cpp
  src/process_priority.cpp
  src/hooks.cpp
  src/game_load.cpp
  ../shared/hayabusa_ini.cpp
  ../shared/keynames.cpp
  ../shared/sha256.cpp
  ../shared/xbe_identity.cpp
  src/input/padkeys.cpp
  src/input/ports.cpp
  src/input/memunit.cpp
  src/input/voice.cpp
  src/input/mouse.cpp
  src/audio/ep_surround.cpp
  src/audio/gp_effects.cpp
  src/audio/hrtf.cpp
  src/audio/reverb.cpp
  src/audio/soundtrack.cpp
  ../shared/st_db.cpp
  ../shared/music_cache.cpp
  src/settings.cpp
  src/game_features.cpp
  src/game_options.cpp
  src/code_patch.cpp
  src/frame_end.cpp
  src/title_update.cpp
  src/perf.cpp
  src/sha1.cpp
  src/kernel/ktable.cpp
  src/kernel/k_memory.cpp
  src/kernel/k_thread.cpp
  src/kernel/handles.cpp
  src/kernel/k_sync.cpp
  src/kernel/k_dpc.cpp
  src/kernel/k_file.cpp
  src/kernel/k_rtl.cpp
  src/kernel/status_dos.cpp
  src/kernel/k_misc.cpp
  src/kernel/k_ngb.cpp
  src/kernel/k_crypto.cpp
  src/kernel/k_nxdk.cpp
  src/mmio_decode.cpp
  src/nv2a_display.cpp
  src/usb_ohci.cpp
  src/dashboard.cpp
  src/net/online.cpp
  src/net/nvnet.cpp
  src/net/vnet.cpp
  src/net/upnp.cpp
  src/net/dashfonts.cpp
  src/fiber.cpp
  src/kernel/k_content.cpp
  src/d3d/dispatch.cpp
  src/d3d/hle_groups.cpp
  src/d3d/thunk.cpp
  src/d3d/hooks_dump.cpp
  src/xdk/oldxdk.cpp
  src/xdk/x4928.cpp
  src/xdk/xdk.cpp
  src/kernel/cri_lock.cpp
  src/kernel/pass.cpp
  src/kernel/pass_rules.cpp
  src/kernel/starve_guard.cpp
  src/d3d/device.cpp
  src/d3d/frame_clock.cpp
  src/d3d/display_refresh.cpp
  src/d3d/present_stats.cpp
  src/d3d/host.cpp
  src/d3d/apicount.cpp
  src/d3d/pushbuf.cpp
  src/d3d/draw.cpp
  src/d3d/formats.cpp
  src/d3d/resources.cpp
  src/d3d/texture.cpp
  src/d3d/vshader.cpp
  src/d3d/nv2a_vsh.cpp
  src/d3d/nv2a_psh.cpp
  src/d3d/pshader.cpp
  src/d3d/ffp_ps.cpp
  src/d3d/ffp_vs.cpp
  src/d3d/drawwarm.cpp
  src/d3d/shader_cache.cpp
  src/d3d/perfhud.cpp
  src/audio/dsound.cpp
  src/audio/output.cpp
  src/input/xinput.cpp
)
target_include_directories(hayabusa PRIVATE src ../shared) # shared/: what the launcher reads too (known_xbes.inc)
target_compile_definitions(hayabusa PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS UNICODE _UNICODE
  BLACK_VERSION="${NGB_VERSION_STRING}")
target_compile_options(hayabusa PRIVATE /W3 /utf-8 /EHsc)
target_link_libraries(hayabusa PRIVATE mfuuid ntdll bcrypt d3d9 d3dcompiler windowscodecs ole32 user32 gdi32 winmm dbghelp advapi32 shell32 pdh dxgi psapi ws2_32 iphlpapi avrt)

# SDL3 (zlib licence), linked statically, only its gamepad side: the controllers XInput does not see (DualShock 3/4,
# DualSense, Switch Pro and Joy-Con, DirectInput pads and adapters; input/sdlpad.cpp). NGB_SDL3_DIR: an unpacked
# SDL3-3.4.18 to build from instead of downloading the release.
set(NGB_SDL3_DIR "" CACHE PATH "SDL3 source tree (empty: download SDL3 3.4.18)")
if(NGB_SDL3_DIR)
  set(FETCHCONTENT_SOURCE_DIR_SDL3 "${NGB_SDL3_DIR}")
endif()
foreach(_off SDL_SHARED SDL_TEST_LIBRARY SDL_TESTS SDL_EXAMPLES SDL_INSTALL SDL_AUDIO SDL_VIDEO SDL_GPU SDL_RENDER
             SDL_CAMERA SDL_DIALOG SDL_TRAY SDL_POWER)
  set(${_off} OFF CACHE BOOL "" FORCE)
endforeach()
set(SDL_STATIC ON CACHE BOOL "" FORCE)
include(FetchContent)
FetchContent_Declare(SDL3
  URL https://github.com/libsdl-org/SDL/releases/download/release-3.4.18/SDL3-3.4.18.tar.gz
  URL_HASH SHA256=9c75cf16330322c217dedd2e0609f1124f1b54b8633e763467b4684d0f4334a3
  EXCLUDE_FROM_ALL)
FetchContent_MakeAvailable(SDL3)
target_sources(hayabusa PRIVATE src/input/sdlpad.cpp)
target_link_libraries(hayabusa PRIVATE SDL3::SDL3-static)
# Xbox SEH handlers run through the same fs:[0] chain; no SafeSEH tables anywhere in the process.
ngb_version_info(hayabusa VFT_DLL "Ninja Gaiden / Dead or Alive PC port runtime" "hayabusa.dll")
# hayabusa.map: port addresses in crash logs -> functions. /INCREMENTAL:NO: the RelWithDebInfo default (/INCREMENTAL) sent
# every call between objects through a jump (25218 of them) and hid the functions' names from --perf-at (docs/46 R7).
target_link_options(hayabusa PRIVATE /SAFESEH:NO /MAP /INCREMENTAL:NO)

# black.exe: tiny stub with no CRT. Linked at 0x10000 with a large BSS so its own image owns the
# XBE's address range (0x10000-0x587a40) before Windows can place heaps or stacks there.
# hayabusa.dll then maps the XBE over this image (headers included) and never returns.
# A Windows-subsystem program: no console window; started from a command prompt it attaches to that one (main.cpp).
# A game program for each game from the one stub, named after its game (the user, 2026-11-18; before: one
# "Ninja Gaiden Black Any.exe" for both): Ninja Gaiden Black.exe (NGB_GAME=1), Ninja Gaiden.exe (2004, NGB_GAME=2) and
# the four of Dead or Alive (4-7).
# Either runs either game given on the command line; started without one, each looks for its own (main.cpp).
# The programs' icons (icon group 1, also the windows'); another .ico can be given, empty builds without one. Each game's
# own is set in its game.cmake.
# LAUNCHER_ICON, the launcher's: the character Hayabusa over a steel and a red bar crossed, drawn by tools/make_icons.py
# (no game art; the user, 2026-12-12).
set(LAUNCHER_ICON "${CMAKE_CURRENT_SOURCE_DIR}/../launcher/art/launcher.ico" CACHE FILEPATH "The launcher's .ico; empty: no icon")
# target: its icon from the .ico at path (none when path is empty or missing)
function(ngb_icon target path)
  if(path AND EXISTS "${path}")
    file(TO_CMAKE_PATH "${path}" _ico)
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/icon_${target}.rc" "1 ICON \"${_ico}\"\n")
    target_sources(${target} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/icon_${target}.rc")
  endif()
endfunction()
# [RESERVE size]: the address space the stub keeps for the XBE image (stub/stub.c XBOX_RESERVE_SIZE, its default when not
# given), for a game whose image ends past the default's 0x1090000; tools/check_xdk.py --program reads it here.
function(ngb_game_program target game name desc icon)
  cmake_parse_arguments(PARSE_ARGV 5 _p "" "RESERVE" "")
  add_executable(${target} stub/stub.c)
  set_target_properties(${target} PROPERTIES OUTPUT_NAME "${name}")
  target_compile_definitions(${target} PRIVATE NGB_GAME=${game})
  if(_p_RESERVE)
    target_compile_definitions(${target} PRIVATE XBOX_RESERVE_SIZE=${_p_RESERVE}u)
  endif()
  ngb_icon(${target} "${icon}")
  ngb_version_info(${target} VFT_APP "${desc}" "${name}.exe")
  target_link_libraries(${target} PRIVATE hayabusa kernel32)
  set_property(TARGET ${target} PROPERTY MSVC_RUNTIME_CHECKS "")
  target_compile_options(${target} PRIVATE /GS- /Gs999999)
  # /NXCOMPAT (DEP): the Xbox code only runs from memory hayabusa.dll makes executable itself (the image range in
  # image.cpp, contiguous RAM in k_memory.cpp, thunk pages). The embedded manifest is the linker's default (asInvoker
  # only). Both make the exe look less like a packed program to anti-virus models (release repo issue #6).
  target_link_options(${target} PRIVATE
    /BASE:0x10000 /FIXED /DYNAMICBASE:NO /NXCOMPAT /SAFESEH:NO /LARGEADDRESSAWARE
    /NODEFAULTLIB /ENTRY:StubEntry /SUBSYSTEM:WINDOWS /MANIFEST:EMBED /MANIFESTUAC:"level='asInvoker' uiAccess='false'"
    /INCREMENTAL:NO)
endfunction()
# Each game: its sources, HLE tables and programs (games/<game>/game.cmake; a new game is a folder with one, docs/43 stage 4)
# The glob is sorted (black, doa, ninja_gaiden, tenchu); nothing depends on that order: a name two games' tables
# register stops reach_test (xd3d::hle_registered_twice), so no table overrides another's.
file(GLOB NGB_GAME_CMAKES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/games/*/game.cmake")
foreach(game_cmake ${NGB_GAME_CMAKES})
  include("${game_cmake}")
endforeach()

# The launcher (project/docs/08): installs and starts the game, display / graphics card / controls / saves.
add_executable(launcher WIN32 ../launcher/src/main.cpp ../launcher/src/ui.cpp ../launcher/src/prefs.cpp ../launcher/src/game.cpp
  ../launcher/src/games.cpp ../launcher/src/online.cpp ../launcher/src/save_actions.cpp ../launcher/src/page_start.cpp ../launcher/src/page_install.cpp
  ../launcher/src/page_display.cpp ../launcher/src/page_graphics.cpp ../launcher/src/page_controls.cpp
  ../launcher/src/page_saves.cpp ../launcher/src/page_online.cpp ../launcher/src/page_about.cpp
  ../launcher/src/strings.cpp ../launcher/src/install.cpp ../launcher/src/migrate.cpp
  ../launcher/src/saves.cpp ../launcher/src/doa_profile.cpp ../launcher/src/keys.cpp ../shared/keynames.cpp ../shared/sha256.cpp ../shared/xbe_identity.cpp ../shared/hayabusa_ini.cpp
  ../launcher/src/music.cpp ../shared/music_cache.cpp ../shared/st_db.cpp # the music row: the game program's own cache and code
  ../launcher/src/launcher.rc)
target_include_directories(launcher PRIVATE ../shared) # known_xbes.inc, padlayout.h, keynames: what the loader reads too
# The Controls page's live pad list (launcher/src/pads.cpp) reads the pads with the game program's own reader and port
# rules, built a second time here: pad_shim's common.h stands in for the loader's (what sdlpad.cpp needs of it)
add_library(launcher_pads OBJECT ../launcher/src/pads.cpp src/input/sdlpad.cpp src/input/ports.cpp)
target_include_directories(launcher_pads PRIVATE ../launcher/src/pad_shim src)
target_compile_definitions(launcher_pads PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS _WIN32_WINNT=0x0A00 WINVER=0x0A00)
target_compile_options(launcher_pads PRIVATE /W3 /utf-8 /EHsc)
target_link_libraries(launcher_pads PRIVATE SDL3::SDL3-static)
target_link_libraries(launcher PRIVATE launcher_pads)
# Tests of the code the loader and the launcher share, run by every build (a failure fails it; docs/34): the key names
# and the layout (tests/shared_tests.cpp). Not packed.
add_executable(shared_tests ../tests/shared_tests.cpp ../shared/keynames.cpp ../shared/sha256.cpp ../shared/xbe_identity.cpp
  ../shared/hayabusa_ini.cpp)
target_link_libraries(shared_tests PRIVATE bcrypt shell32)
target_include_directories(shared_tests PRIVATE ../shared)
target_compile_options(shared_tests PRIVATE /W3 /utf-8 /EHsc)
add_custom_command(TARGET shared_tests POST_BUILD COMMAND shared_tests COMMENT "shared tests")
add_dependencies(launcher shared_tests)
# The launcher's readers of files a player brings (saves, disc images), given damaged ones (tests/player_files_test.cpp)
add_executable(player_files_test ../tests/player_files_test.cpp ../launcher/src/saves.cpp ../launcher/src/doa_profile.cpp ../launcher/src/install.cpp
  ../launcher/src/strings.cpp ../shared/sha256.cpp ../shared/xbe_identity.cpp)
target_link_libraries(player_files_test PRIVATE bcrypt shell32)
target_include_directories(player_files_test PRIVATE ../shared)
target_compile_definitions(player_files_test PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS _WIN32_WINNT=0x0A00 WINVER=0x0A00)
target_compile_options(player_files_test PRIVATE /W3 /utf-8 /EHsc)
add_custom_command(TARGET player_files_test POST_BUILD COMMAND player_files_test COMMENT "player files test")
add_dependencies(launcher player_files_test)
# The controller port rules (input/ports.cpp: a port for each player), alone (tests/ports_test.cpp; docs/34)
add_executable(ports_test ../tests/ports_test.cpp src/input/ports.cpp)
target_include_directories(ports_test PRIVATE src)
target_compile_options(ports_test PRIVATE /W3 /utf-8 /EHsc)
add_custom_command(TARGET ports_test POST_BUILD COMMAND ports_test COMMENT "ports test")
add_dependencies(hayabusa ports_test)
# The console's soundtrack database (shared/st_db.cpp), alone (tests/soundtrack_test.cpp)
add_executable(soundtrack_test ../tests/soundtrack_test.cpp ../shared/st_db.cpp)
target_include_directories(soundtrack_test PRIVATE ../shared)
target_compile_options(soundtrack_test PRIVATE /W3 /utf-8 /EHsc)
add_custom_command(TARGET soundtrack_test POST_BUILD COMMAND soundtrack_test COMMENT "soundtrack test")
add_dependencies(hayabusa soundtrack_test)
# The first-call gate of the HLE thunks (d3d/thunk.cpp: dispatch.h HleImpl::static_only) against the plain thunk
add_executable(thunk_test ../tests/thunk_test.cpp src/d3d/thunk.cpp)
target_include_directories(thunk_test PRIVATE src)
target_compile_options(thunk_test PRIVATE /W3 /utf-8 /EHsc)
add_custom_command(TARGET thunk_test POST_BUILD COMMAND thunk_test COMMENT "thunk test")
add_dependencies(hayabusa thunk_test)
# The texture cache's contents check sees a new picture in every format's data (d3d/tex_hash.h)
add_executable(tex_hash_test ../tests/tex_hash_test.cpp)
target_include_directories(tex_hash_test PRIVATE src)
target_compile_definitions(tex_hash_test PRIVATE _CRT_SECURE_NO_WARNINGS)
target_compile_options(tex_hash_test PRIVATE /W3 /utf-8 /EHsc)
add_custom_command(TARGET tex_hash_test POST_BUILD COMMAND tex_hash_test COMMENT "tex_hash test")
add_dependencies(hayabusa tex_hash_test)
# The 3D voices' filter, four samples at a time, against the plain one (audio/hrtf.cpp process): the same to the bit
add_executable(hrtf_test ../tests/hrtf_test.cpp src/audio/hrtf.cpp)
target_include_directories(hrtf_test PRIVATE src)
target_compile_definitions(hrtf_test PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS UNICODE _UNICODE)
target_compile_options(hrtf_test PRIVATE /W3 /utf-8 /EHsc)
add_custom_command(TARGET hrtf_test POST_BUILD COMMAND hrtf_test COMMENT "hrtf test")
add_dependencies(hayabusa hrtf_test)
# The launcher's games against the game programs' own tables and the settings' sections (tests/games_match_test.cpp)
set(_programs ${NGB_GAME_TABLE_SOURCES})
list(FILTER _programs INCLUDE REGEX "/programs\\.cpp$")
add_executable(games_match_test ../tests/games_match_test.cpp ../launcher/src/games.cpp ${_programs})
target_include_directories(games_match_test PRIVATE src ../shared)
target_compile_definitions(games_match_test PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS UNICODE _UNICODE)
target_compile_options(games_match_test PRIVATE /W3 /utf-8 /EHsc)
add_custom_command(TARGET games_match_test POST_BUILD COMMAND games_match_test COMMENT "games match test")
add_dependencies(launcher games_match_test)
# Every launcher text as each game shows it, for comparing before and after a change to the text (tests/strings_dump.cpp;
# docs/48 P36). Built with the launcher, not run by the build, not packed.
add_executable(strings_dump ../tests/strings_dump.cpp ../launcher/src/strings.cpp ../launcher/src/games.cpp)
target_include_directories(strings_dump PRIVATE ../shared ../launcher/src)
target_compile_definitions(strings_dump PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS UNICODE _UNICODE)
target_compile_options(strings_dump PRIVATE /W3 /utf-8 /EHsc)
add_dependencies(launcher strings_dump)
# What the games can reach of the hooked libraries against this build's HLE tables (tests/reach_test.cpp; docs/41 §9):
# the tables and the games' registration as the loader has them, the lists generated from the programs (tests/reach/)
# The modules' installs, which reach_test does not link the games' code for: empty, one for each game.cmake's
set(_stubs "// written by loader/CMakeLists.txt from the games' NGB_GAME_INSTALLS: reach_test links no game's code\nstruct GameInstall;\n")
foreach(f ${NGB_GAME_INSTALLS})
  string(APPEND _stubs "void ${f}(const GameInstall &) {}\n")
endforeach()
file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/reach_installs.cpp" CONTENT "${_stubs}")
add_executable(reach_test ../tests/reach_test.cpp src/d3d/hle_groups.cpp ${NGB_GAME_TABLE_SOURCES}
               "${CMAKE_CURRENT_BINARY_DIR}/reach_installs.cpp")
target_include_directories(reach_test PRIVATE src ../shared ../tests)
target_compile_definitions(reach_test PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS UNICODE _UNICODE)
target_compile_options(reach_test PRIVATE /W3 /utf-8 /EHsc)
add_custom_command(TARGET reach_test POST_BUILD COMMAND reach_test COMMENT "reach test")
add_dependencies(hayabusa reach_test)
# The loader's layers in their order (tools/check_layers.py; docs/35 §2.1, docs/43): a broken rule stops the build, as
# the tests do. Without Python it is only said.
find_package(Python3 COMPONENTS Interpreter)
if(Python3_FOUND)
  add_custom_target(check_layers COMMAND Python3::Interpreter -I "${CMAKE_CURRENT_SOURCE_DIR}/../tools/check_layers.py"
                    COMMENT "layer rules")
  add_dependencies(hayabusa check_layers)
  # Every call of the game's code from the port's is reviewed: no lock is held over one (tools/check_game_calls.py; docs/49)
  add_custom_target(check_game_calls COMMAND Python3::Interpreter -I "${CMAKE_CURRENT_SOURCE_DIR}/../tools/check_game_calls.py"
                    COMMENT "calls of the game's code")
  add_dependencies(hayabusa check_game_calls)
  # The launcher's texts: no series shown another's (tools/check_launcher_texts.py)
  add_custom_target(check_launcher_texts COMMAND Python3::Interpreter -I "${CMAKE_CURRENT_SOURCE_DIR}/../tools/check_launcher_texts.py"
                    COMMENT "launcher texts")
  add_dependencies(launcher check_launcher_texts)
else()
  message(WARNING "no Python found: tools/check_layers.py does not run with the build")
endif()
# The Xbox kernel's RtlNtStatusToDosError (kernel/status_dos.cpp), alone (tests/status_dos_test.cpp)
add_executable(status_dos_test ../tests/status_dos_test.cpp src/kernel/status_dos.cpp)
target_include_directories(status_dos_test PRIVATE src)
target_compile_options(status_dos_test PRIVATE /W3 /utf-8 /EHsc)
add_custom_command(TARGET status_dos_test POST_BUILD COMMAND status_dos_test COMMENT "status_dos test")
add_dependencies(hayabusa status_dos_test)

# The state of the port's own 2D quads (d3d/quad_states.h) on a real device: nothing a game leaves set changes them
# (tests/quad_states_test.cpp; docs/04 section 15). Without a Direct3D 9 device it says so and passes.
add_executable(quad_states_test ../tests/quad_states_test.cpp)
target_include_directories(quad_states_test PRIVATE src)
target_compile_definitions(quad_states_test PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(quad_states_test PRIVATE /W3 /utf-8 /EHsc)
target_link_libraries(quad_states_test PRIVATE d3d9 d3dcompiler user32)
add_custom_command(TARGET quad_states_test POST_BUILD COMMAND quad_states_test COMMENT "quad states test")
add_dependencies(hayabusa quad_states_test)

# The released sound buffers' objects (audio/retired.h), alone (tests/retired_test.cpp; docs/48 P38)
add_executable(retired_test ../tests/retired_test.cpp)
target_include_directories(retired_test PRIVATE src)
target_compile_options(retired_test PRIVATE /W3 /utf-8 /EHsc)
add_custom_command(TARGET retired_test POST_BUILD COMMAND retired_test COMMENT "retired sound objects test")
add_dependencies(hayabusa retired_test)

# The console's rules for which thread runs (kernel/pass_rules.cpp), alone (tests/pass_rules_test.cpp; docs/49)
add_executable(pass_rules_test ../tests/pass_rules_test.cpp src/kernel/pass_rules.cpp)
target_include_directories(pass_rules_test PRIVATE src)
target_compile_options(pass_rules_test PRIVATE /W3 /utf-8 /EHsc)
add_custom_command(TARGET pass_rules_test POST_BUILD COMMAND pass_rules_test COMMENT "pass rules test")
add_dependencies(hayabusa pass_rules_test)
# ... and with real threads: completion routines that come in a wait, the objects behind handles (tests/pass_host_test.cpp)
add_executable(pass_host_test ../tests/pass_host_test.cpp src/kernel/pass.cpp src/kernel/pass_rules.cpp
               src/kernel/handles.cpp src/irql.cpp)
target_include_directories(pass_host_test PRIVATE src ../shared)
target_compile_definitions(pass_host_test PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN _CRT_SECURE_NO_WARNINGS)
target_compile_options(pass_host_test PRIVATE /W3 /utf-8 /EHsc)
add_custom_command(TARGET pass_host_test POST_BUILD COMMAND pass_host_test
                   COMMAND pass_host_test --pass-game-levels COMMAND pass_host_test --no-level-above COMMENT "pass host test")
add_dependencies(hayabusa pass_host_test)

# The keyboard's two players and the players' pad remapping (input/padkeys.cpp), alone, with a keyboard of its own
# (tests/padkeys_test.cpp, from doa-native: DOA's release ran it)
add_executable(padkeys_test ../tests/padkeys_test.cpp src/input/padkeys.cpp ../shared/keynames.cpp)
target_include_directories(padkeys_test PRIVATE src ../shared)
target_compile_definitions(padkeys_test PRIVATE _USER32_ GetAsyncKeyState=test_key _CRT_SECURE_NO_WARNINGS) # the test presses the keys itself
                                                                                   # (_USER32_: declared without dllimport)
target_compile_options(padkeys_test PRIVATE /W3 /utf-8 /EHsc)
add_custom_command(TARGET padkeys_test POST_BUILD COMMAND padkeys_test COMMENT "padkeys test")
add_dependencies(hayabusa padkeys_test)
# The name: docs/37 §16 (the user's wish, named by the Ninja Gaiden session, 2026-12-12; shared/port_files.h kLauncherFile)
set_target_properties(launcher PROPERTIES OUTPUT_NAME "XBOX OG NINJA x DOA PC Launcher")
ngb_version_info(launcher VFT_APP "XBOX OG NINJA x DOA PC Launcher" "XBOX OG NINJA x DOA PC Launcher.exe")
target_compile_definitions(launcher PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS _WIN32_WINNT=0x0A00 WINVER=0x0A00
  GAME_VERSION="${NGB_VERSION_STRING}") # the game program's release number, for the About page
target_compile_options(launcher PRIVATE /W3 /utf-8 /EHsc)
target_link_libraries(launcher PRIVATE d2d1 dwrite windowscodecs ole32 shell32 user32 advapi32 bcrypt dxgi ws2_32 iphlpapi mfuuid SDL3::SDL3-static)
ngb_icon(launcher "${LAUNCHER_ICON}")
