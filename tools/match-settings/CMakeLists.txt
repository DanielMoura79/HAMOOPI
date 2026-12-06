cmake_minimum_required(VERSION 3.16)
project(hamoopi_match_settings C)

if(NOT TARGET HAMOOPI_LUA_CONFIG)
    include("${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/Lua.cmake")
endif()

set(SRC "${CMAKE_CURRENT_SOURCE_DIR}/../../src")
add_executable(hamoopi-match-settings
    main.c
    "${SRC}/core/combat/match_settings.c"
    "${SRC}/core/combat/round.c")
target_include_directories(hamoopi-match-settings PRIVATE "${SRC}")
target_link_libraries(hamoopi-match-settings PRIVATE HAMOOPI_LUA_CONFIG)
target_compile_features(hamoopi-match-settings PRIVATE c_std_11)
set_target_properties(hamoopi-match-settings PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")

install(TARGETS hamoopi-match-settings RUNTIME DESTINATION .)
install(FILES README.md DESTINATION . RENAME MATCH-SETTINGS.md)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    include(CTest)
endif()
if(NOT DEFINED BUILD_TESTING OR BUILD_TESTING)
    find_package(Python3 QUIET COMPONENTS Interpreter)
    if(Python3_Interpreter_FOUND)
        add_test(NAME match_settings_transfer COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/test_transfer.py" $<TARGET_FILE:hamoopi-match-settings>)
    endif()
endif()
