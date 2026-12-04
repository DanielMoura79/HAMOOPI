cmake_minimum_required(VERSION 3.16)
project(HAMOOPI C)
set(EXECUTABLE_NAME "HAMOOPI")
set(ICON_NAME "hamoopi")

option(STEAMDECK "Build specifically for Steam Deck (SteamOS)" OFF)

# --- Validação ---
if(STEAMDECK AND (NOT UNIX OR APPLE))
    message(FATAL_ERROR "STEAMDECK build is only supported on Linux (SteamOS)")
endif()

# --- Global static configuration ---
set(BUILD_SHARED_LIBS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE OFF)
set(CMAKE_FIND_FRAMEWORK NEVER)
set(CMAKE_FIND_APPBUNDLE NEVER)

# --- Steam Deck global flags ---
if(STEAMDECK)
    message(STATUS "🟢 Configuring build for Steam Deck")

    set(CMAKE_C_STANDARD 99)
    set(CMAKE_BUILD_TYPE Release)

    # Steam Deck CPU (Zen 2)
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O2 -march=znver2 -mtune=znver2 -fno-plt")

    # Nunca gerar binário totalmente estático
    set(CMAKE_EXE_LINKER_FLAGS "")

    add_compile_definitions(STEAMDECK LINUX)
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

# --- Audio and video backends (Linux) ---
if(UNIX AND NOT APPLE)

    # Audio backends
    if(STEAMDECK)
        # SteamOS: avoid static PipeWire linking problems
        set(SDL_PIPEWIRE OFF CACHE BOOL "" FORCE)
        set(SDL_PULSEAUDIO ON CACHE BOOL "" FORCE)
        set(SDL_ALSA ON CACHE BOOL "" FORCE)

        # Dynamically load audio dependencies
        set(SDL_PULSEAUDIO_SHARED ON CACHE BOOL "" FORCE)
        set(SDL_ALSA_SHARED ON CACHE BOOL "" FORCE)

    else()
        set(SDL_PIPEWIRE OFF CACHE BOOL "" FORCE)
        set(SDL_PULSEAUDIO ON CACHE BOOL "" FORCE)
        set(SDL_ALSA ON CACHE BOOL "" FORCE)
    endif()

    # Video backends
    set(SDL_X11 ON CACHE BOOL "" FORCE)
    set(SDL_WAYLAND ON CACHE BOOL "" FORCE)

endif()

set(SDL_CAMERA OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_TEST OFF CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)

FetchContent_Declare(SDL3
        GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
        GIT_TAG release-3.4.22
        GIT_SHALLOW TRUE)
# PNG/JPG come from in-tree stb. Skip codec submodules (avif, webp, tiff, jxl).
FetchContent_Declare(SDL3_image
        GIT_REPOSITORY https://github.com/libsdl-org/SDL_image.git
        GIT_TAG release-3.4.10
        GIT_SHALLOW TRUE
        GIT_SUBMODULES "")
# WAVE, stb_vorbis and timidity are in-tree. Skip flac/ogg/opus/mpg123/xmp/gme/wavpack.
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
# PNG/JPG via stb. Skip formats that pull nasm, libtiff, or extra codecs.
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
        src/backend/platform_sdl3.c
        src/backend/minini/minIni.c
)

target_include_directories(HAMOOPI_LIB PRIVATE
        ${CMAKE_SOURCE_DIR}/src/backend/minini
)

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

target_link_libraries(HAMOOPI_LIB PUBLIC
        SDL3::SDL3
        SDL3_image::SDL3_image
        SDL3_mixer::SDL3_mixer
        SDL3_ttf::SDL3_ttf
)

target_link_libraries(HAMOOPI
        HAMOOPI_LIB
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
