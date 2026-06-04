cmake_minimum_required(VERSION 3.21)
project(verdis VERSION 0.1.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
set(FETCHCONTENT_QUIET OFF)

# ============================================================
# Dependencies
# ============================================================

# ---- SDL2 (system) ----
# Install via MSYS2: pacman -S mingw-w64-x86_64-SDL2
# Install via apt:   sudo apt install libsdl2-dev
find_package(SDL2 REQUIRED)

# ---- SDL_image (system) ----
# Uncomment in task 1.4 when tile PNG loading is needed.
# Install via MSYS2: pacman -S mingw-w64-x86_64-SDL2_image
# Install via apt:   sudo apt install libsdl2-image-dev
find_package(SDL2_image REQUIRED)

# ---- SDL_ttf (system) ----
# Uncomment in task 1.6 when debug text overlay is needed.
# Install via MSYS2: pacman -S mingw-w64-x86_64-SDL2_ttf
# Install via apt:   sudo apt install libsdl2-ttf-dev
find_package(SDL2_ttf REQUIRED)

# ---- EnTT ----
FetchContent_Declare(
    EnTT
    GIT_REPOSITORY https://github.com/skypjack/entt.git
    GIT_TAG        v3.13.2
    GIT_SHALLOW    TRUE
    GIT_PROGRESS   TRUE
)
FetchContent_MakeAvailable(EnTT)

# ---- nlohmann/json ----
set(JSON_Install OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG        v3.11.3
    GIT_SHALLOW    TRUE
    GIT_PROGRESS   TRUE
)
FetchContent_MakeAvailable(nlohmann_json)

# ---- spdlog ----
set(SPDLOG_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    spdlog
    GIT_REPOSITORY https://github.com/gabime/spdlog.git
    GIT_TAG        v1.13.0
    GIT_SHALLOW    TRUE
    GIT_PROGRESS   TRUE
)
FetchContent_MakeAvailable(spdlog)

# ---- Lua 5.4 ----
# The official Lua repo has no CMakeLists.txt, so we fetch the source
# and define the library target manually, excluding the standalone
# interpreter (lua.c) and compiler (luac.c) entry points.
FetchContent_Declare(
    lua_src
    URL                    https://www.lua.org/ftp/lua-5.4.7.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(lua_src)

file(GLOB LUA_SOURCES "${lua_src_SOURCE_DIR}/src/*.c")
list(FILTER LUA_SOURCES EXCLUDE REGEX "(lua|luac)\\.c$")

add_library(lua54 STATIC ${LUA_SOURCES})
target_include_directories(lua54 PUBLIC "${lua_src_SOURCE_DIR}/src")
if(UNIX)
    target_compile_definitions(lua54 PRIVATE LUA_USE_POSIX)
endif()

# ---- sol2 ----
# sol2 is header-only. We skip its CMake (which tries to find/build Lua)
# and include the headers directly using the source directory.
FetchContent_Declare(
    sol2
    GIT_REPOSITORY https://github.com/ThePhD/sol2.git
    GIT_TAG        v3.3.0
    GIT_SHALLOW    TRUE
    GIT_PROGRESS   TRUE
)
FetchContent_GetProperties(sol2)
if(NOT sol2_POPULATED)
    FetchContent_Populate(sol2)
endif()
# sol2_SOURCE_DIR is used below in target_include_directories.

# ---- SQLite3 (single-file amalgamation) ----
FetchContent_Declare(
    sqlite3_src
    URL                    https://www.sqlite.org/2024/sqlite-amalgamation-3450100.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(sqlite3_src)

add_library(sqlite3 STATIC "${sqlite3_src_SOURCE_DIR}/sqlite3.c")
target_include_directories(sqlite3 PUBLIC "${sqlite3_src_SOURCE_DIR}")
# Recommended compile flags for SQLite
target_compile_definitions(sqlite3 PRIVATE
    SQLITE_DQS=0
    SQLITE_DEFAULT_MEMSTATUS=0
    SQLITE_LIKE_DOESNT_MATCH_BLOBS
    SQLITE_OMIT_DEPRECATED
    SQLITE_OMIT_SHARED_CACHE
)

# ============================================================
# Main executable
# ============================================================

add_executable(verdis
    src/main.cpp
    src/core/GameLoop.cpp
    src/input/InputSystem.cpp
    src/systems/RenderSystem.cpp
    src/systems/PlayerInputSystem.cpp
    src/systems/MovementSystem.cpp
    src/systems/AnimationSystem.cpp
    src/systems/CollisionSystem.cpp
    src/systems/CameraSystem.cpp
    src/systems/EnergySystem.cpp
    src/systems/FarmingSystem.cpp
    src/systems/PlayerActionSystem.cpp
    src/systems/InteractSystem.cpp
    src/systems/FermenterSystem.cpp
    src/systems/InventorySystem.cpp
    src/world/CropDatabase.cpp
    src/world/ItemDatabase.cpp
    src/world/TileMap.cpp
    src/world/TileMapLoader.cpp
    src/world/TimeSystem.cpp
    src/ui/DebugOverlay.cpp
    src/ui/HotbarUI.cpp
    src/ui/InventoryUI.cpp
    src/ui/FermenterUI.cpp
    # src/scripting/LuaEngine.cpp    # task 2+
)

target_include_directories(verdis PRIVATE
    src/
    "${sol2_SOURCE_DIR}/include"
    ${SDL2_INCLUDE_DIRS}
)

# On Windows, SDL2main provides the WinMain -> main trampoline.
# Link order matters: SDL2main must come before SDL2.
if(WIN32)
    target_link_libraries(verdis PRIVATE SDL2::SDL2main)
endif()

target_link_libraries(verdis PRIVATE
    ${SDL2_LIBRARIES}
    SDL2_image::SDL2_image
    SDL2_ttf::SDL2_ttf
    EnTT::EnTT
    nlohmann_json::nlohmann_json
    spdlog::spdlog
    lua54
    sqlite3
)

if(MSVC)
    target_compile_options(verdis PRIVATE /W4 /utf-8)
else()
    target_compile_options(verdis PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ============================================================
# Tests (deferred — stub for Phase 1)
# ============================================================
# Uncomment and expand when ready:
#
# enable_testing()
# add_executable(verdis_tests tests/main.cpp)
# target_include_directories(verdis_tests PRIVATE src/)
# target_link_libraries(verdis_tests PRIVATE ...)
# add_test(NAME verdis_tests COMMAND verdis_tests)
