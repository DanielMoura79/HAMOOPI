cmake_minimum_required(VERSION 3.16)
project(PALLETEGEN)

add_executable(PALLETEGEN PalleteGenerator.c)

find_package(SDL3 REQUIRED CONFIG)
find_package(SDL3_image REQUIRED CONFIG)
find_package(SDL3_ttf REQUIRED CONFIG)

target_link_libraries(PALLETEGEN PRIVATE
    SDL3_image::SDL3_image
    SDL3_ttf::SDL3_ttf
    SDL3::SDL3
)

if(UNIX)
    target_link_libraries(PALLETEGEN PRIVATE m)
endif()

add_custom_command(TARGET PALLETEGEN POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:PALLETEGEN> ${CMAKE_CURRENT_SOURCE_DIR}/PALLETEGEN
    COMMENT "Copying executable to pallete-generator folder..."
)
