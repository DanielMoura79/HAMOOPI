cmake_minimum_required(VERSION 3.16)
project(hamoopi_match_settings C)

set(SRC "${CMAKE_CURRENT_SOURCE_DIR}/../../src")
add_executable(hamoopi-match-settings
    main.c
    "${SRC}/backend/sdl/minini/minIni.c"
    "${SRC}/core/combat/match_settings.c"
    "${SRC}/core/combat/round.c")
target_include_directories(hamoopi-match-settings PRIVATE "${SRC}")
target_compile_features(hamoopi-match-settings PRIVATE c_std_11)

include(CTest)
if(BUILD_TESTING)
    find_package(Python3 QUIET COMPONENTS Interpreter)
    if(Python3_Interpreter_FOUND)
        add_test(NAME match_settings_transfer COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/test_transfer.py" $<TARGET_FILE:hamoopi-match-settings>)
    endif()
endif()
