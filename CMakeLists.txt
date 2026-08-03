cmake_minimum_required(VERSION 3.14)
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

# --- Nintendo Switch: portlibs SDL (no FetchContent) ---
if(NINTENDO_SWITCH)
    message(STATUS "Configuring build for Nintendo Switch (homebrew)")

    set(CMAKE_C_STANDARD 99)
    add_compile_definitions(NINTENDO_SWITCH SWITCH __SWITCH__)

    include(${CMAKE_SOURCE_DIR}/cmake/SwitchTools.cmake)

    find_program(PKG_CONFIG_EXECUTABLE
            NAMES aarch64-none-elf-pkg-config pkg-config
            PATHS "${PORTLIBS}/bin" "${DEVKITPRO}/portlibs/switch/bin"
            NO_DEFAULT_PATH
    )
    if(NOT PKG_CONFIG_EXECUTABLE)
        find_program(PKG_CONFIG_EXECUTABLE NAMES aarch64-none-elf-pkg-config pkg-config)
    endif()
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(SDL2 REQUIRED sdl2)
    pkg_check_modules(SDL2_IMAGE REQUIRED SDL2_image)
    pkg_check_modules(SDL2_MIXER REQUIRED SDL2_mixer)
    pkg_check_modules(SDL2_TTF REQUIRED SDL2_ttf)

    set(SDL2_INCLUDE_DIRS ${SDL2_INCLUDE_DIRS})
    set(SDL2_IMAGE_INCLUDE_DIRS ${SDL2_IMAGE_INCLUDE_DIRS})
    set(SDL2_MIXER_INCLUDE_DIRS ${SDL2_MIXER_INCLUDE_DIRS})
    set(SDL2_TTF_INCLUDE_DIRS ${SDL2_TTF_INCLUDE_DIRS})

    # Stage RomFS contents next to the binary for elf2nro
    set(SWITCH_ROMFS_DIR "${CMAKE_BINARY_DIR}/romfs")
    file(MAKE_DIRECTORY "${SWITCH_ROMFS_DIR}")
    file(COPY "${CMAKE_SOURCE_DIR}/data" DESTINATION "${SWITCH_ROMFS_DIR}")
    file(COPY "${CMAKE_SOURCE_DIR}/SETUP.ini" DESTINATION "${SWITCH_ROMFS_DIR}")
    file(COPY "${CMAKE_SOURCE_DIR}/README.md" DESTINATION "${SWITCH_ROMFS_DIR}")
    file(COPY "${CMAKE_SOURCE_DIR}/LICENSE" DESTINATION "${SWITCH_ROMFS_DIR}")
else()
    include(FetchContent)

    # --- bzip2 ---
    FetchContent_Declare(
            bzip2
            GIT_REPOSITORY https://sourceware.org/git/bzip2.git
            GIT_TAG bzip2-1.0.8
    )
    FetchContent_MakeAvailable(bzip2)

    # --- zlib ---
    set(ZLIB_BUILD_SHARED OFF CACHE BOOL "" FORCE)
    set(ZLIB_BUILD_STATIC ON CACHE BOOL "" FORCE)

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
    set(ZLIB_BUILD_TESTING OFF CACHE BOOL "" FORCE)

    FetchContent_Declare(
            libpng
            GIT_REPOSITORY https://github.com/glennrp/libpng.git
            GIT_TAG v1.6.53
    )
    FetchContent_MakeAvailable(libpng)

    if(STEAMDECK)
        # SDL estático, áudio dinâmico (CORRETO)
        set(SDL_AUDIO_DRIVER_PIPEWIRE OFF CACHE BOOL "" FORCE)
        set(SDL_AUDIO_DRIVER_PULSEAUDIO OFF CACHE BOOL "" FORCE)
        set(SDL_AUDIO_DRIVER_ALSA OFF CACHE BOOL "" FORCE)

        set(SDL_VIDEO_WAYLAND ON CACHE BOOL "" FORCE)
        set(SDL_VIDEO_X11 ON CACHE BOOL "" FORCE)

        set(SDL_HIDAPI_JOYSTICK ON CACHE BOOL "" FORCE)
    endif()

    set(SDL_STATIC ON CACHE BOOL "" FORCE)
    set(SDL_SHARED OFF CACHE BOOL "" FORCE)
    set(SDL_TEST OFF CACHE BOOL "" FORCE)

    FetchContent_Declare(SDL2 GIT_REPOSITORY https://github.com/libsdl-org/SDL.git GIT_TAG release-2.32.10 GIT_SHALLOW TRUE)
    FetchContent_Declare(SDL2_image GIT_REPOSITORY https://github.com/libsdl-org/SDL_image.git GIT_TAG release-2.8.8 GIT_SHALLOW TRUE)
    FetchContent_Declare(SDL2_mixer GIT_REPOSITORY https://github.com/libsdl-org/SDL_mixer.git GIT_TAG release-2.8.1 GIT_SHALLOW TRUE)
    FetchContent_Declare(SDL2_ttf GIT_REPOSITORY https://github.com/libsdl-org/SDL_ttf.git GIT_TAG release-2.24.0 GIT_SHALLOW TRUE)

    set(SDL2IMAGE_INSTALL OFF CACHE BOOL "" FORCE)
    set(SDL2IMAGE_DEPS_SHARED OFF CACHE BOOL "" FORCE)
    set(SDL2IMAGE_VENDORED ON CACHE BOOL "" FORCE)

    set(SDL2MIXER_INSTALL OFF CACHE BOOL "" FORCE)
    set(SDL2MIXER_DEPS_SHARED OFF CACHE BOOL "" FORCE)
    set(SDL2MIXER_VENDORED ON CACHE BOOL "" FORCE)
    set(SDL2MIXER_MIDI ON CACHE BOOL "" FORCE)
    set(SDL2MIXER_WAVE ON CACHE BOOL "" FORCE)
    # Audio backends (Linux)
    if(UNIX AND NOT APPLE)
        set(SDL_AUDIO_DRIVER_ALSA ON CACHE BOOL "" FORCE)
        set(SDL_AUDIO_DRIVER_PULSEAUDIO ON CACHE BOOL "" FORCE)
        set(SDL_AUDIO_DRIVER_PIPEWIRE ON CACHE BOOL "" FORCE)

        set(SDL_VIDEO_X11 ON CACHE BOOL "" FORCE)
        set(SDL_VIDEO_WAYLAND ON CACHE BOOL "" FORCE)
    endif()

    set(SDL2TTF_INSTALL OFF CACHE BOOL "" FORCE)
    set(SDL2TTF_VENDORED ON CACHE BOOL "" FORCE)
    # Disable AVIF / dav1d (avoids NASM dependency)
    set(SDL2IMAGE_AVIF OFF CACHE BOOL "" FORCE)
    set(SDL2IMAGE_VENDORED_DAV1D OFF CACHE BOOL "" FORCE)
    # Disable TIFF support (avoids libtiff.so dependency)
    set(SDL2IMAGE_TIF OFF CACHE BOOL "" FORCE)
    set(SDL2IMAGE_TIFF OFF CACHE BOOL "" FORCE)

    FetchContent_MakeAvailable(SDL2 SDL2_image SDL2_mixer SDL2_ttf)

    # --- Includes ---
    set(SDL2_INCLUDE_DIRS "./build/_deps/sdl2-src/include")
    set(SDL2_IMAGE_INCLUDE_DIRS "./build/_deps/sdl2_image-src/include")
    set(SDL2_MIXER_INCLUDE_DIRS "./build/_deps/sdl2_mixer-src/include")
    get_target_property(_SDL2_TTF_INCLUDES SDL2_ttf::SDL2_ttf-static INTERFACE_INCLUDE_DIRECTORIES)
    set(SDL2_TTF_INCLUDE_DIRS ${_SDL2_TTF_INCLUDES})
endif()

# --- Host backend (one of: default desktop, Switch, future Steam Deck, ...) ---
if(NINTENDO_SWITCH)
    set(PLATFORM_HOST_SRC src/backend/platform_switch.c)
else()
    set(PLATFORM_HOST_SRC src/backend/platform_host_default.c)
endif()

# --- Biblioteca ---
add_library(HAMOOPI_LIB STATIC
        src/modules/input.c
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
        src/backend/platform_sdl2.c
        ${PLATFORM_HOST_SRC}
        src/backend/minini/minIni.c
)

target_include_directories(HAMOOPI_LIB PRIVATE
        ${SDL2_INCLUDE_DIRS}
        ${SDL2_IMAGE_INCLUDE_DIRS}
        ${SDL2_MIXER_INCLUDE_DIRS}
        ${SDL2_TTF_INCLUDE_DIRS}
        ${CMAKE_SOURCE_DIR}/src/backend/minini
)

if(NINTENDO_SWITCH)
    target_include_directories(HAMOOPI_LIB PRIVATE
            ${LIBNX}/include
            ${PORTLIBS}/include
    )
    target_compile_options(HAMOOPI_LIB PRIVATE ${SDL2_CFLAGS_OTHER})
endif()

# --- Executável ---
add_executable(HAMOOPI src/main.c)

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
            ${SDL2_INCLUDE_DIRS}
            ${SDL2_IMAGE_INCLUDE_DIRS}
            ${SDL2_MIXER_INCLUDE_DIRS}
            ${SDL2_TTF_INCLUDE_DIRS}
            ${LIBNX}/include
            ${PORTLIBS}/include
            ${CMAKE_SOURCE_DIR}/src/backend/minini
    )
    target_compile_options(HAMOOPI PRIVATE ${SDL2_CFLAGS_OTHER})
    target_link_directories(HAMOOPI PRIVATE
            ${SDL2_LIBRARY_DIRS}
            ${SDL2_IMAGE_LIBRARY_DIRS}
            ${SDL2_MIXER_LIBRARY_DIRS}
            ${SDL2_TTF_LIBRARY_DIRS}
            ${PORTLIBS}/lib
            ${LIBNX}/lib
    )
    target_link_libraries(HAMOOPI
            HAMOOPI_LIB
            ${SDL2_TTF_LIBRARIES}
            ${SDL2_MIXER_LIBRARIES}
            ${SDL2_IMAGE_LIBRARIES}
            ${SDL2_LIBRARIES}
            nx
            m
    )

    set_target_properties(HAMOOPI PROPERTIES
            APP_TITLE "HAMOOPI"
            APP_AUTHOR "HAMOOPI"
            APP_VERSION "1.0.0"
            ROMFS "${SWITCH_ROMFS_DIR}"
            LINK_FLAGS "-specs=${LIBNX}/switch.specs"
    )
    add_nro_target(HAMOOPI)

    install(FILES "${CMAKE_BINARY_DIR}/HAMOOPI.nro" DESTINATION .)
else()
    target_link_libraries(HAMOOPI
            HAMOOPI_LIB
            SDL2::SDL2-static
            SDL2_image::SDL2_image-static
            SDL2_mixer::SDL2_mixer-static
            SDL2_ttf::SDL2_ttf-static
            png_static
            zlibstatic
    )

    # --- Steam Deck: runtime-safe link + RPATH ---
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

    if(UNIX AND NOT APPLE)
        target_link_libraries(HAMOOPI
                asound
        )
    endif()

    # --- Includes ---
    target_include_directories(HAMOOPI PRIVATE
            ${SDL2_INCLUDE_DIRS}
            ${SDL2_IMAGE_INCLUDE_DIRS}
            ${SDL2_MIXER_INCLUDE_DIRS}
            ${SDL2_TTF_INCLUDE_DIRS}
            ${CMAKE_SOURCE_DIR}/src/backend/minini
    )

    if(UNIX AND NOT APPLE)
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
    install(FILES SETUP.ini README.md LICENSE DESTINATION .)
endif()
