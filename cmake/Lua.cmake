include(FetchContent)

# Lua is linked into the SDL targets so the game can load the catalog in place.
FetchContent_Declare(hamoopi_lua_source
    URL https://www.lua.org/ftp/lua-5.4.9.tar.gz
    URL_HASH SHA256=2335b6c582a52654f94612bf10d2f4672805d05329aa6568b1d8cd9e5c6fb8e6
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(hamoopi_lua_source)

set(lua_dir "${hamoopi_lua_source_SOURCE_DIR}/src")
file(GLOB lua_sources "${lua_dir}/*.c")
list(REMOVE_ITEM lua_sources "${lua_dir}/lua.c" "${lua_dir}/luac.c")
add_library(HAMOOPI_LUA STATIC ${lua_sources})
target_include_directories(HAMOOPI_LUA PUBLIC "${lua_dir}")
if(NOT WIN32)
    target_link_libraries(HAMOOPI_LUA PUBLIC m)
endif()

add_library(HAMOOPI_LUA_CONFIG STATIC
    "${CMAKE_CURRENT_LIST_DIR}/../src/config/lua_config.c"
    "${CMAKE_CURRENT_LIST_DIR}/../src/config/match_catalog.c")
target_link_libraries(HAMOOPI_LUA_CONFIG PUBLIC HAMOOPI_LUA)
target_compile_features(HAMOOPI_LUA_CONFIG PRIVATE c_std_11)
