cmake_minimum_required(VERSION 3.14)
set(CMAKE_BUILD_RPATH /usr/local/lib)
project(RLEnv LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)   # writes compile_commands.json for editors (clangd)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# --- raylib -----------------------------------------------------------------
# 1) use an installed raylib that ships CMake config
# 2) else, with -DRAYLIB_FETCH=ON, download and build it
# 3) else, link the system library by name (same behaviour as the old CMakeLists)
option(RAYLIB_FETCH "Download and build raylib if it is not installed" OFF)
find_package(raylib QUIET)
if(raylib_FOUND)
    set(RAYLIB_TARGET raylib)
elseif(RAYLIB_FETCH)
    include(FetchContent)
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG 5.5
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(raylib)
    set(RAYLIB_TARGET raylib)
else()
    set(RAYLIB_TARGET raylib)
endif()

# --- sources ----------------------------------------------------------------
set(ENGINE_SRC
    engine/Track.cpp
    engine/Agent.cpp
    engine/TrackPresets.cpp
    render/Renderer.cpp
)

# Main app: menu + 4 games. Entry point lives one level up: raylib_engine/main.cpp
add_executable(Arcade
    ../main.cpp
    games/Menu.cpp
    games/FlappyGame.cpp
    games/PlatformerGame.cpp
    games/TrackGame.cpp
    games/TrafficGame.cpp
    ${ENGINE_SRC}
)
target_include_directories(Arcade PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    engine
    render
    games
)
target_link_libraries(Arcade PRIVATE ${RAYLIB_TARGET})

# Old standalone track test. Not built by default: cmake --build build --target TrackVisual
add_executable(TrackVisual EXCLUDE_FROM_ALL
    render/main_visual.cpp
    ${ENGINE_SRC}
)
target_include_directories(TrackVisual PRIVATE engine render)
target_link_libraries(TrackVisual PRIVATE ${RAYLIB_TARGET})

# Copy assets (FiraCode.ttf) next to the binaries so "assets/FiraCode.ttf" resolves.
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/assets)
    foreach(tgt Arcade TrackVisual)
        add_custom_command(TARGET ${tgt} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory
                    ${CMAKE_CURRENT_SOURCE_DIR}/assets
                    $<TARGET_FILE_DIR:${tgt}>/assets)
    endforeach()
endif()

# --- RL environments (headless: no raylib, no window) -------------------------
set(ENV_SRC
    rl_interface/FlappyEnv.cpp
    rl_interface/PlatformerEnv.cpp
    rl_interface/TrafficEnv.cpp
    rl_interface/TrackEnv.cpp
    engine/Track.cpp
    engine/Agent.cpp
    engine/TrackPresets.cpp
)

# Pure C++ smoke test. Not built by default: cmake --build <dir> --target EnvBench
add_executable(EnvBench EXCLUDE_FROM_ALL rl_interface/env_bench.cpp ${ENV_SRC})
target_include_directories(EnvBench PRIVATE engine rl_interface)

# Python module "rlenv". Needs pybind11: -DBUILD_PYTHON=ON -Dpybind11_DIR=$(python -m pybind11 --cmakedir)
option(BUILD_PYTHON "Build the rlenv Python module" OFF)
if(BUILD_PYTHON)
    find_package(pybind11 CONFIG REQUIRED)
    pybind11_add_module(rlenv rl_interface/bindings.cpp ${ENV_SRC})
    target_include_directories(rlenv PRIVATE engine rl_interface)
endif()
