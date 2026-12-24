# Builds the parts of the kit that need no host tree (no melonDS, no ROM): the recompiler, the ROM tools and the
# ROM-free tests. The runtime pieces under */runtime still build inside a host game; see docs/LAYERS.md.
#
#   cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug && cmake --build build && ctest --test-dir build
#   -DNTR_LAYER_DSI=OFF -DNTR_GAME_FSAE=OFF   builds the DS layer alone
cmake_minimum_required(VERSION 3.20)
project(ntr-recomp-dsi LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
  add_compile_definitions(_CRT_SECURE_NO_WARNINGS NOMINMAX)
endif()

option(NTR_LAYER_DSI "Build the dsi/ layer" ON)
option(NTR_GAME_FSAE "Build with games/fsae" ON)
if(NTR_GAME_FSAE AND NOT NTR_LAYER_DSI)
  message(FATAL_ERROR "games/fsae is a DSi title: it needs NTR_LAYER_DSI=ON")
endif()

enable_testing()
find_package(Python3 COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
  add_test(NAME layers COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_layers.py)
endif()

# ---- ds ----
if(NTR_GAME_FSAE)
  set(NTR_GAME_DATA games/fsae/known_roms.cpp)
else()
  set(NTR_GAME_DATA ds/common/src/default_game.cpp)
endif()
add_library(ntr_common STATIC
  ds/common/src/aes.cpp
  ds/common/src/blz.cpp
  ds/common/src/rom.cpp
  ds/common/src/rom_ids.cpp
  ds/common/src/rom_patch.cpp
  ds/common/src/sha1.cpp
  ${NTR_GAME_DATA})
target_include_directories(ntr_common PUBLIC ds/common/include)

if(NTR_LAYER_DSI)
  set(NTR_CONSOLE_MODULES ${CMAKE_CURRENT_SOURCE_DIR}/dsi/recompiler/twl_modules.cpp)
endif()
add_subdirectory(ds/recompiler)

add_executable(rominfo ds/tools/rominfo/main.cpp)
target_link_libraries(rominfo PRIVATE ntr_common)

add_executable(test_aes ds/tests/test_aes.cpp)
target_link_libraries(test_aes PRIVATE ntr_common)
add_test(NAME aes COMMAND test_aes)

add_executable(test_mainram_mirror ds/tests/test_mainram_mirror.cpp)
target_include_directories(test_mainram_mirror PRIVATE ds/runtime/src ds/runtime/include)
add_test(NAME mainram_mirror COMMAND test_mainram_mirror)

# ---- dsi ----
if(NTR_LAYER_DSI)
  add_library(ntr_dsi STATIC
    dsi/common/modcrypt.cpp
    dsi/runtime/dsi_aes.cpp
    dsi/runtime/dsi_console.cpp
    dsi/runtime/dsi_swi.cpp
    dsi/dsiware/cia.cpp
    dsi/dsiware/vnand.cpp
    dsi/dsiware/third_party_aes/aes.c)
  target_include_directories(ntr_dsi PUBLIC dsi/common dsi/runtime dsi/dsiware ds/runtime/include)
  target_link_libraries(ntr_dsi PUBLIC ntr_common)

  foreach(t dsi_aes cia dsi_console)
    add_executable(test_${t} dsi/tests/test_${t}.cpp)
    target_link_libraries(test_${t} PRIVATE ntr_dsi)
    add_test(NAME ${t} COMMAND test_${t})
  endforeach()
  target_sources(test_dsi_aes PRIVATE dsi/tests/test_dsi_aes_main.cpp)
endif()
