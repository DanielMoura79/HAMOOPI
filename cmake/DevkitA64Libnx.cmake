## Toolchain file for Nintendo Switch homebrew with devkitA64 & libnx.
## Usage: cmake -DNINTENDO_SWITCH=ON -DCMAKE_TOOLCHAIN_FILE=cmake/DevkitA64Libnx.cmake ...

set(CMAKE_SYSTEM_NAME "Generic")
set(CMAKE_SYSTEM_VERSION "DKA-NX-14")
set(CMAKE_SYSTEM_PROCESSOR "aarch64")

# Multi-platform check (also defined as a compile macro below)
set(SWITCH TRUE)
set(NINTENDO_SWITCH TRUE CACHE BOOL "Build for Nintendo Switch homebrew" FORCE)

file(TO_CMAKE_PATH "$ENV{DEVKITPRO}" DEVKITPRO)
if(NOT IS_DIRECTORY "${DEVKITPRO}")
    message(FATAL_ERROR "Please install devkitA64 or set DEVKITPRO in your environment.")
endif()

set(DEVKITA64 "${DEVKITPRO}/devkitA64")
set(LIBNX "${DEVKITPRO}/libnx")
set(PORTLIBS "${DEVKITPRO}/portlibs/switch")

if(WIN32)
    set(CMAKE_C_COMPILER "${DEVKITA64}/bin/aarch64-none-elf-gcc.exe")
    set(CMAKE_CXX_COMPILER "${DEVKITA64}/bin/aarch64-none-elf-g++.exe")
    set(CMAKE_AR "${DEVKITA64}/bin/aarch64-none-elf-gcc-ar.exe" CACHE STRING "")
    set(CMAKE_RANLIB "${DEVKITA64}/bin/aarch64-none-elf-gcc-ranlib.exe" CACHE STRING "")
else()
    set(CMAKE_C_COMPILER "${DEVKITA64}/bin/aarch64-none-elf-gcc")
    set(CMAKE_CXX_COMPILER "${DEVKITA64}/bin/aarch64-none-elf-g++")
    set(CMAKE_AR "${DEVKITA64}/bin/aarch64-none-elf-gcc-ar" CACHE STRING "")
    set(CMAKE_RANLIB "${DEVKITA64}/bin/aarch64-none-elf-gcc-ranlib" CACHE STRING "")
endif()

list(APPEND CMAKE_PROGRAM_PATH "${DEVKITPRO}/tools/bin" "${DEVKITA64}/bin")

set(CMAKE_FIND_ROOT_PATH ${DEVKITPRO} ${DEVKITA64} ${PORTLIBS})
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

set(CMAKE_PREFIX_PATH ${PORTLIBS} CACHE PATH "Find libraries in the portlibs directory")

set_property(GLOBAL PROPERTY TARGET_SUPPORTS_SHARED_LIBS FALSE)

# Feature checks (SDL's check_symbol_exists etc.) must really link against
# libnx, otherwise POSIX calls the Switch lacks (sigaction, iconv...) pass.
set(CMAKE_EXE_LINKER_FLAGS_INIT "-specs=${LIBNX}/switch.specs")
set(CMAKE_C_STANDARD_LIBRARIES "-L${LIBNX}/lib -lnx -lm")
set(CMAKE_CXX_STANDARD_LIBRARIES "-L${LIBNX}/lib -lnx -lm")

# Every target needs libnx (<switch.h>) and portlibs (EGL/GLES), including
# SDL3 and its satellites built through FetchContent.
set(CMAKE_C_STANDARD_INCLUDE_DIRECTORIES "${LIBNX}/include" "${PORTLIBS}/include")
set(CMAKE_CXX_STANDARD_INCLUDE_DIRECTORIES "${LIBNX}/include" "${PORTLIBS}/include")

add_definitions(-DNINTENDO_SWITCH -DSWITCH -D__SWITCH__)

set(ARCH "-march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE")
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -g -Wall -O2 -ffunction-sections ${ARCH}" CACHE STRING "C flags")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${CMAKE_C_FLAGS} -fno-rtti -fno-exceptions" CACHE STRING "C++ flags")
set(CMAKE_STATIC_LINKER_FLAGS "" CACHE STRING "Library linker flags")
set(CMAKE_MODULE_LINKER_FLAGS "" CACHE STRING "Module linker flags")

# Prefer Switch pkg-config when resolving portlibs
set(ENV{PKG_CONFIG} "${PORTLIBS}/bin/aarch64-none-elf-pkg-config")
set(ENV{PKG_CONFIG_PATH} "${PORTLIBS}/lib/pkgconfig")
set(ENV{PKG_CONFIG_LIBDIR} "${PORTLIBS}/lib/pkgconfig")
set(ENV{PKG_CONFIG_SYSROOT_DIR} "${PORTLIBS}")
