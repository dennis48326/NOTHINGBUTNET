cmake_minimum_required(VERSION 3.20)
# Nothing But Net: ESPN NBA 2K5 (Xbox), recompiled. See README.md
project(nba2k5 C CXX)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
add_compile_definitions(WIN32_LEAN_AND_MEAN NOMINMAX)

set(XBOXRECOMP_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../xboxrecomp" CACHE PATH "xboxrecomp toolkit")
add_subdirectory(${XBOXRECOMP_DIR} ${CMAKE_BINARY_DIR}/xboxrecomp)

file(GLOB RECOMP_GEN_SOURCES CONFIGURE_DEPENDS "src/recomp/gen/*.c")

# SDL3: window, keyboard and gamepads (any SDL3 Visual C++ development package)
set(NBA_SDL3_DIR "Q:/Claude/SIMMY/decomp/build/_deps/sdl3_prebuilt-src/cmake" CACHE PATH
    "Directory holding SDL3Config.cmake")
find_package(SDL3 CONFIG REQUIRED PATHS "${NBA_SDL3_DIR}" NO_DEFAULT_PATH)

# Dear ImGui for the launcher (any source tree with backends/)
set(NBA_IMGUI_DIR "Q:/Claude/SIMMY/decomp/build/_deps/imgui-src" CACHE PATH "Dear ImGui source tree")
set(IMGUI_SOURCES
    ${NBA_IMGUI_DIR}/imgui.cpp ${NBA_IMGUI_DIR}/imgui_draw.cpp
    ${NBA_IMGUI_DIR}/imgui_tables.cpp ${NBA_IMGUI_DIR}/imgui_widgets.cpp
    ${NBA_IMGUI_DIR}/backends/imgui_impl_sdl3.cpp ${NBA_IMGUI_DIR}/backends/imgui_impl_dx11.cpp)

# Xbox Live's place, the part for every game: live/ in the ESPN NFL 2K5 port (FOURTHDOWN)
set(LIVE_HOME "${CMAKE_CURRENT_SOURCE_DIR}/../../2K/nfl2k5" CACHE PATH "The FOURTHDOWN source tree, for its live/")
include(${LIVE_HOME}/live/live.cmake)

add_executable(${PROJECT_NAME} WIN32
    src/main.c
    src/recomp_manual.c
    src/d3d_hle.c        # the game's 17 Direct3D entry points
    src/gfx_d3d11.c      # Direct3D 11 back end for the NV2A executor
    src/input_sdl.c      # SDL3 gamepads (replaces the toolkit's XInput backend)
    src/music_import.c   # the user's music folder as Xbox soundtracks
    src/launcher.cpp     # the start-up launcher (Dear ImGui), NothingButNet.ini
    ${IMGUI_SOURCES}
    ${LIVE_SOURCES}      # (this game's own part: src/live.inc and src/netplay.inc, in d3d_hle.c)
    src/prof.c           # NBA_PROF sampling profiler (debug aid)
    ${RECOMP_GEN_SOURCES})
set_target_properties(${PROJECT_NAME} PROPERTIES OUTPUT_NAME NothingButNet)
target_include_directories(${PROJECT_NAME} PRIVATE
    src src/recomp ${XBOXRECOMP_DIR}/include ${XBOXRECOMP_DIR}/src/kernel ${XBOXRECOMP_DIR}/src/input
    ${NBA_IMGUI_DIR} ${NBA_IMGUI_DIR}/backends ${LIVE_DIR})
target_link_libraries(${PROJECT_NAME} PRIVATE xboxrecomp SDL3::SDL3
    d3d11 dxgi dxguid d3dcompiler dbghelp winmm ws2_32 xinput
    mfplat mfreadwrite mfuuid mf ole32 ${LIVE_LIBRARIES})
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD COMMAND ${CMAKE_COMMAND} -E
    copy_if_different $<TARGET_FILE:SDL3::SDL3> $<TARGET_FILE_DIR:${PROJECT_NAME}>)
if(MSVC)
    target_link_options(${PROJECT_NAME} PRIVATE /LARGEADDRESSAWARE)
    target_compile_options(${PROJECT_NAME} PRIVATE /bigobj)
endif()
