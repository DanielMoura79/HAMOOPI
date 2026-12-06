cmake_minimum_required(VERSION 3.16)
project(HAMOOPI C)
set(EXECUTABLE_NAME "HAMOOPI")
set(ICON_NAME "hamoopi")

option(STEAMDECK "Build specifically for Steam Deck (SteamOS)" OFF)
option(NINTENDO_SWITCH "Build for Nintendo Switch homebrew (devkitPro)" OFF)

# Toolchain sets SWITCH / NINTENDO_SWITCH when using DevkitA64Libnx.cmake
if(SWITCH)
    set(NINTENDO_SWITCH ON)
endif()

# --- Validação ---
if(STEAMDECK AND NINTENDO_SWITCH)
    message(FATAL_ERROR "STEAMDECK and NINTENDO_SWITCH cannot be enabled together")
endif()
if(STEAMDECK AND (NOT UNIX OR APPLE))
    message(FATAL_ERROR "STEAMDECK build is only supported on Linux (SteamOS)")
endif()
if(NINTENDO_SWITCH AND NOT SWITCH)
    message(FATAL_ERROR
        "NINTENDO_SWITCH=ON requires -DCMAKE_TOOLCHAIN_FILE=cmake/DevkitA64Libnx.cmake "
        "(and DEVKITPRO in the environment, e.g. Docker image devkitpro/devkita64)")
endif()

# --- Global static configuration ---
set(BUILD_SHARED_LIBS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE OFF)
set(CMAKE_FIND_FRAMEWORK NEVER)
set(CMAKE_FIND_APPBUNDLE NEVER)

# --- Steam Deck global flags ---
if(STEAMDECK)
    message(STATUS "Configuring build for Steam Deck")

    set(CMAKE_C_STANDARD 99)
    set(CMAKE_BUILD_TYPE Release)

    # Steam Deck CPU (Zen 2)
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O2 -march=znver2 -mtune=znver2 -fno-plt")

    # Nunca gerar binário totalmente estático
    set(CMAKE_EXE_LINKER_FLAGS "")

    add_compile_definitions(STEAMDECK LINUX)
endif()

if(NINTENDO_SWITCH OR EMSCRIPTEN)
    file(GLOB_RECURSE HAMOOPI_LUA_FILES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/data/*.lua")
    list(APPEND HAMOOPI_LUA_FILES "${CMAKE_SOURCE_DIR}/SETUP.lua")
    set(HAMOOPI_LUA_MANIFEST "${CMAKE_BINARY_DIR}/lua-files.txt")
    file(GENERATE OUTPUT "${HAMOOPI_LUA_MANIFEST}" CONTENT "${HAMOOPI_LUA_FILES}\n")
    set(HAMOOPI_LUA_PACKAGE_DEPS ${HAMOOPI_LUA_FILES} "${HAMOOPI_LUA_MANIFEST}")
endif()

# --- Nintendo Switch host (SDL itself is fetched below, same as desktop) ---
if(NINTENDO_SWITCH)
    message(STATUS "Configuring build for Nintendo Switch (homebrew)")

    set(CMAKE_C_STANDARD 99)
    add_compile_definitions(NINTENDO_SWITCH SWITCH __SWITCH__)

    include(${CMAKE_SOURCE_DIR}/cmake/SwitchTools.cmake)

    # Stage RomFS contents next to the binary for elf2nro
    set(SWITCH_ROMFS_DIR "${CMAKE_BINARY_DIR}/romfs")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${HAMOOPI_LUA_FILES})
    file(REMOVE_RECURSE "${SWITCH_ROMFS_DIR}")
    file(MAKE_DIRECTORY "${SWITCH_ROMFS_DIR}")
    file(COPY "${CMAKE_SOURCE_DIR}/data" DESTINATION "${SWITCH_ROMFS_DIR}")
    file(COPY "${CMAKE_SOURCE_DIR}/SETUP.lua" DESTINATION "${SWITCH_ROMFS_DIR}")
    file(COPY "${CMAKE_SOURCE_DIR}/README.md" DESTINATION "${SWITCH_ROMFS_DIR}")
    file(COPY "${CMAKE_SOURCE_DIR}/LICENSE" DESTINATION "${SWITCH_ROMFS_DIR}")

    set(PLATFORM_HOST_SRC src/backend/switch/platform_switch.c)
    # Upstream SDL3 has no homebrew Switch driver. This branch is SDL 3.4 plus that port.
    set(HAMOOPI_SDL_GIT_REPOSITORY https://github.com/devkitPro/SDL.git)
    set(HAMOOPI_SDL_GIT_TAG switch-sdl-3.4)
else()
    set(PLATFORM_HOST_SRC src/backend/sdl/platform_host_default.c)
    set(HAMOOPI_SDL_GIT_REPOSITORY https://github.com/libsdl-org/SDL.git)
    set(HAMOOPI_SDL_GIT_TAG release-3.4.22)
endif()

include(FetchContent)

    # --- bzip2 ---
    FetchContent_Declare(
        bzip2
        URL https://mirrors.edge.kernel.org/sourceware/bzip2/bzip2-1.0.8.tar.gz
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    FetchContent_MakeAvailable(bzip2)

    # --- zlib ---
    set(ZLIB_BUILD_SHARED OFF CACHE BOOL "" FORCE)
    set(ZLIB_BUILD_STATIC ON CACHE BOOL "" FORCE)
    set(ZLIB_BUILD_TESTING OFF CACHE BOOL "" FORCE)

    FetchContent_Declare(
            zlib
            GIT_REPOSITORY https://github.com/madler/zlib.git
            GIT_TAG v1.3.1.2
    )
    FetchContent_MakeAvailable(zlib)

    if(TARGET zlibstatic AND NOT TARGET ZLIB::ZLIB)
        add_library(ZLIB::ZLIB ALIAS zlibstatic)
    endif()

    # --- libpng ---
    set(PNG_SHARED OFF CACHE BOOL "" FORCE)
    set(PNG_STATIC ON CACHE BOOL "" FORCE)
    set(PNG_FRAMEWORK OFF CACHE BOOL "" FORCE)
    set(PNG_TESTS OFF CACHE BOOL "" FORCE)
    set(PNG_INSTALL OFF CACHE BOOL "" FORCE)
    set(PNG_SKIP_INSTALL_ALL ON CACHE BOOL "" FORCE)
    set(SKIP_INSTALL_ALL ON CACHE BOOL "" FORCE)
    set(PNG_ZLIB_VERSION "internal" CACHE STRING "" FORCE)
    set(ZLIB_ROOT "${zlib_SOURCE_DIR}" CACHE PATH "" FORCE)
    set(ZLIB_LIBRARY zlib CACHE FILEPATH "" FORCE)
    set(ZLIB_INCLUDE_DIR ${zlib_SOURCE_DIR} CACHE PATH "" FORCE)

    FetchContent_Declare(
            libpng
            GIT_REPOSITORY https://github.com/glennrp/libpng.git
            GIT_TAG v1.6.53
    )
    FetchContent_MakeAvailable(libpng)

    # --- Audio and video backends (Linux) ---
    if(UNIX AND NOT APPLE AND NOT EMSCRIPTEN)
        if(STEAMDECK)
            set(SDL_PIPEWIRE OFF CACHE BOOL "" FORCE)
            set(SDL_PULSEAUDIO ON CACHE BOOL "" FORCE)
            set(SDL_ALSA ON CACHE BOOL "" FORCE)
            set(SDL_PULSEAUDIO_SHARED ON CACHE BOOL "" FORCE)
            set(SDL_ALSA_SHARED ON CACHE BOOL "" FORCE)
        else()
            set(SDL_PIPEWIRE OFF CACHE BOOL "" FORCE)
            set(SDL_PULSEAUDIO ON CACHE BOOL "" FORCE)
            set(SDL_ALSA ON CACHE BOOL "" FORCE)
        endif()

        set(SDL_X11 ON CACHE BOOL "" FORCE)
        set(SDL_WAYLAND ON CACHE BOOL "" FORCE)
    endif()

    set(SDL_CAMERA OFF CACHE BOOL "" FORCE)
    set(SDL_STATIC ON CACHE BOOL "" FORCE)
    set(SDL_SHARED OFF CACHE BOOL "" FORCE)
    set(SDL_TEST OFF CACHE BOOL "" FORCE)
    set(SDL_TESTS OFF CACHE BOOL "" FORCE)

    FetchContent_Declare(SDL3
            GIT_REPOSITORY ${HAMOOPI_SDL_GIT_REPOSITORY}
            GIT_TAG ${HAMOOPI_SDL_GIT_TAG}
            GIT_SHALLOW TRUE)
    FetchContent_Declare(SDL3_image
            GIT_REPOSITORY https://github.com/libsdl-org/SDL_image.git
            GIT_TAG release-3.4.10
            GIT_SHALLOW TRUE
            GIT_SUBMODULES "")
    FetchContent_Declare(SDL3_mixer
            GIT_REPOSITORY https://github.com/libsdl-org/SDL_mixer.git
            GIT_TAG release-3.2.6
            GIT_SHALLOW TRUE
            GIT_SUBMODULES "")
    FetchContent_Declare(SDL3_ttf
            GIT_REPOSITORY https://github.com/libsdl-org/SDL_ttf.git
            GIT_TAG release-3.2.2
            GIT_SHALLOW TRUE
            GIT_SUBMODULES "external/freetype")

    set(SDLIMAGE_INSTALL OFF CACHE BOOL "" FORCE)
    set(SDLIMAGE_DEPS_SHARED OFF CACHE BOOL "" FORCE)
    set(SDLIMAGE_VENDORED ON CACHE BOOL "" FORCE)
    set(SDLIMAGE_SAMPLES OFF CACHE BOOL "" FORCE)
    set(SDLIMAGE_TESTS OFF CACHE BOOL "" FORCE)
    set(SDLIMAGE_PNG_LIBPNG OFF CACHE BOOL "" FORCE)
    set(SDLIMAGE_AVIF OFF CACHE BOOL "" FORCE)
    set(SDLIMAGE_JXL OFF CACHE BOOL "" FORCE)
    set(SDLIMAGE_TIF OFF CACHE BOOL "" FORCE)
    set(SDLIMAGE_WEBP OFF CACHE BOOL "" FORCE)

    set(SDLMIXER_INSTALL OFF CACHE BOOL "" FORCE)
    set(SDLMIXER_DEPS_SHARED OFF CACHE BOOL "" FORCE)
    set(SDLMIXER_VENDORED ON CACHE BOOL "" FORCE)
    set(SDLMIXER_TESTS OFF CACHE BOOL "" FORCE)
    set(SDLMIXER_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(SDLMIXER_MIDI ON CACHE BOOL "" FORCE)
    set(SDLMIXER_WAVE ON CACHE BOOL "" FORCE)
    set(SDLMIXER_VORBIS_STB ON CACHE BOOL "" FORCE)
    set(SDLMIXER_VORBIS_VORBISFILE OFF CACHE BOOL "" FORCE)
    set(SDLMIXER_FLAC OFF CACHE BOOL "" FORCE)
    set(SDLMIXER_GME OFF CACHE BOOL "" FORCE)
    set(SDLMIXER_MOD OFF CACHE BOOL "" FORCE)
    set(SDLMIXER_MP3 OFF CACHE BOOL "" FORCE)
    set(SDLMIXER_OPUS OFF CACHE BOOL "" FORCE)
    set(SDLMIXER_WAVPACK OFF CACHE BOOL "" FORCE)

    set(SDLTTF_INSTALL OFF CACHE BOOL "" FORCE)
    set(SDLTTF_VENDORED ON CACHE BOOL "" FORCE)
    set(SDLTTF_SAMPLES OFF CACHE BOOL "" FORCE)
    set(SDLTTF_HARFBUZZ OFF CACHE BOOL "" FORCE)
    set(SDLTTF_PLUTOSVG OFF CACHE BOOL "" FORCE)

    FetchContent_MakeAvailable(SDL3 SDL3_image SDL3_mixer SDL3_ttf)

set(PLATFORM_BACKEND_SRC src/backend/sdl/platform_sdl3.c)
include(cmake/Lua.cmake)

# --- Biblioteca ---
add_library(HAMOOPI_LIB STATIC
        src/modules/input.c
        src/desktop/catalog.c
        src/desktop/combat.c
        src/desktop/match_config.c
        src/core/combat/chbox.c
        src/core/combat/combat_read.c
        src/core/combat/fight_input.c
        src/core/combat/fighter.c
        src/core/combat/hit.c
        src/core/combat/match.c
        src/core/combat/match_settings.c
        src/core/combat/fight_motion.c
        src/core/combat/fight_state.c
        src/core/combat/special_input.c
        src/core/combat/round.c
        src/modules/collision.c
        src/modules/player.c
        src/modules/editor.c
        src/game_loop/donation.c
        src/game_loop/intro.c
        src/game_loop/presentation.c
        src/game_loop/play.c
        src/game_loop/stage_select.c
        src/game_loop/char_select.c
        src/game_loop/options.c
        src/game_loop/versus.c
        src/game_loop/edit.c
        ${PLATFORM_BACKEND_SRC}
        ${PLATFORM_HOST_SRC}
)

# Satellites first: with static archives SDL3 must come after its users.
target_link_libraries(HAMOOPI_LIB PUBLIC
        HAMOOPI_LUA_CONFIG
        SDL3_image::SDL3_image
        SDL3_mixer::SDL3_mixer
        SDL3_ttf::SDL3_ttf
        SDL3::SDL3
)

if(NINTENDO_SWITCH)
    target_include_directories(HAMOOPI_LIB PRIVATE
            ${LIBNX}/include
            ${PORTLIBS}/include
    )
endif()

# --- Executável ---
add_executable(HAMOOPI src/main.c)

if(NOT NINTENDO_SWITCH)
    enable_testing()
    add_executable(HAMOOPI_CHBOX_TEST tests/chbox_test.c src/core/combat/chbox.c)
    target_include_directories(HAMOOPI_CHBOX_TEST PRIVATE ${CMAKE_SOURCE_DIR}/src)
    add_test(NAME chbox COMMAND HAMOOPI_CHBOX_TEST)

    add_executable(HAMOOPI_FIGHT_STATE_TEST tests/fight_state_test.c src/core/combat/fight_state.c)
    target_include_directories(HAMOOPI_FIGHT_STATE_TEST PRIVATE ${CMAKE_SOURCE_DIR}/src)
    add_test(NAME fight_state COMMAND HAMOOPI_FIGHT_STATE_TEST)

    set(COMBAT_TEST_SOURCES
            src/core/combat/chbox.c
            src/core/combat/fight_input.c
            src/core/combat/fight_motion.c
            src/core/combat/fight_state.c
            src/core/combat/fighter.c
            src/core/combat/hit.c
            src/core/combat/round.c
            src/core/combat/special_input.c
            src/game_data/combat/ryu_data.c
            src/game_data/combat/tpl_data.c)
    add_executable(HAMOOPI_COMBAT_CORE_TEST tests/combat_core_test.c ${COMBAT_TEST_SOURCES})
    target_include_directories(HAMOOPI_COMBAT_CORE_TEST PRIVATE ${CMAKE_SOURCE_DIR}/src)
    add_test(NAME combat_core COMMAND HAMOOPI_COMBAT_CORE_TEST)

    add_executable(HAMOOPI_MATCH_TEST
            tests/match_test.c
            src/core/combat/combat_read.c
            src/core/combat/match.c
            src/core/combat/match_settings.c
            src/game_data/presentation/ryu_poses.c
            src/game_data/presentation/tpl_poses.c
            src/presentation/combat_pose.c
            src/presentation/match_display.c
            ${COMBAT_TEST_SOURCES})
    target_include_directories(HAMOOPI_MATCH_TEST PRIVATE ${CMAKE_SOURCE_DIR}/src)
    add_test(NAME match COMMAND HAMOOPI_MATCH_TEST)

    add_executable(HAMOOPI_SELECTION_TEST tests/selection_test.c src/core/combat/selection.c)
    target_include_directories(HAMOOPI_SELECTION_TEST PRIVATE ${CMAKE_SOURCE_DIR}/src)
    add_test(NAME selection COMMAND HAMOOPI_SELECTION_TEST)

    add_executable(HAMOOPI_SPECIAL_INPUT_TEST tests/special_input_test.c src/core/combat/special_input.c)
    target_include_directories(HAMOOPI_SPECIAL_INPUT_TEST PRIVATE ${CMAKE_SOURCE_DIR}/src)
    add_test(NAME special_input COMMAND HAMOOPI_SPECIAL_INPUT_TEST)

    add_executable(HAMOOPI_ROUND_TEST tests/round_test.c src/core/combat/round.c)
    target_include_directories(HAMOOPI_ROUND_TEST PRIVATE ${CMAKE_SOURCE_DIR}/src)
    add_test(NAME round COMMAND HAMOOPI_ROUND_TEST)
endif()

if(NOT NINTENDO_SWITCH AND NOT EMSCRIPTEN)
    add_subdirectory(tools/match-settings)
endif()

if(WIN32)
    target_compile_definitions(HAMOOPI PRIVATE SDL_MAIN_HANDLED)
endif()

if(APPLE)
    target_link_libraries(HAMOOPI
            "-framework CoreFoundation"
            "-framework Foundation"
            "-framework Cocoa"
            "-framework IOKit"
            "-framework ForceFeedback"
            "-framework GameController"
            "-framework CoreHaptics"
            "-framework CoreAudio"
            "-framework AudioToolbox"
            "-framework AudioUnit"
            "-framework CoreVideo"
            "-framework CoreGraphics"
            "-framework Metal"
            "-framework AppKit"
    )
endif()

if(NINTENDO_SWITCH)
    target_include_directories(HAMOOPI PRIVATE
            ${LIBNX}/include
            ${PORTLIBS}/include
    )
    target_link_directories(HAMOOPI PRIVATE
            ${PORTLIBS}/lib
            ${LIBNX}/lib
    )
    target_link_libraries(HAMOOPI
            HAMOOPI_LIB
            png_static
            zlibstatic
            EGL
            GLESv2
            glapi
            drm_nouveau
            stdc++
            nx
            m
    )

    set_target_properties(HAMOOPI PROPERTIES
            APP_TITLE "HAMOOPI"
            APP_AUTHOR "HAMOOPI"
            APP_VERSION "1.0.0"
            ROMFS "${SWITCH_ROMFS_DIR}"
    )
    add_nro_target(HAMOOPI ${HAMOOPI_LUA_PACKAGE_DEPS})

    install(FILES "${CMAKE_BINARY_DIR}/HAMOOPI.nro" DESTINATION .)
else()
    target_link_libraries(HAMOOPI
            HAMOOPI_LIB
            png_static
            zlibstatic
    )

    if(STEAMDECK)
        target_link_libraries(HAMOOPI
                m
                dl
                pthread
                rt
        )

        set_target_properties(HAMOOPI PROPERTIES
                BUILD_WITH_INSTALL_RPATH TRUE
                INSTALL_RPATH "$ORIGIN"
        )
    endif()

    if(UNIX AND NOT APPLE AND NOT EMSCRIPTEN)
        target_link_libraries(HAMOOPI
                asound
        )
    endif()

    if(EMSCRIPTEN)
        # Output HAMOOPI.html/.js/.wasm/.data. The game loop is a plain while();
        # ASYNCIFY lets SDL_Delay and each present yield back to the browser.
        set_target_properties(HAMOOPI PROPERTIES SUFFIX ".html")
        target_link_options(HAMOOPI PRIVATE
                -sASYNCIFY
                -sASYNCIFY_STACK_SIZE=65536
                -sSTACK_SIZE=1048576
                -sALLOW_MEMORY_GROWTH=1
                -sINITIAL_MEMORY=134217728
                "--preload-file=${CMAKE_SOURCE_DIR}/data@/data"
                "--preload-file=${CMAKE_SOURCE_DIR}/SETUP.lua@/SETUP.lua"
                "--shell-file=${CMAKE_SOURCE_DIR}/wasm/shell.html"
        )
        set_property(TARGET HAMOOPI APPEND PROPERTY LINK_DEPENDS
                "${CMAKE_SOURCE_DIR}/wasm/shell.html" ${HAMOOPI_LUA_PACKAGE_DEPS})
    endif()

    if(UNIX AND NOT APPLE AND NOT EMSCRIPTEN)
        install(FILES data/system/hamoopi_logo.png DESTINATION .)
        install(FILES ${CMAKE_BINARY_DIR}/hamoopi.desktop DESTINATION .)
        configure_file(
                ${CMAKE_SOURCE_DIR}/cmake/hamoopi.desktop.in
                ${CMAKE_BINARY_DIR}/hamoopi.desktop
                @ONLY
        )
    endif()

    install(TARGETS HAMOOPI RUNTIME DESTINATION .)
    install(DIRECTORY data DESTINATION .)
    install(FILES SETUP.lua README.md LICENSE DESTINATION .)
endif()
