## Minimal Switch homebrew helpers: nacp + nro (+ optional RomFS/icon).
## Requires cmake/DevkitA64Libnx.cmake (SWITCH / LIBNX defined).

if(NOT SWITCH)
    message(FATAL_ERROR "SwitchTools.cmake requires the DevkitA64Libnx toolchain (SWITCH).")
endif()

macro(find_switch_tool tool)
    if(NOT ${tool})
        find_program(${tool} ${tool})
        if(NOT ${tool})
            message(FATAL_ERROR "${tool} not found (is DEVKITPRO/tools on PATH?)")
        endif()
    endif()
endmacro()

find_switch_tool(elf2nro)
find_switch_tool(nacptool)

function(add_nro_target target)
    get_filename_component(target_we ${target} NAME_WE)

    get_target_property(app_title ${target} APP_TITLE)
    get_target_property(app_author ${target} APP_AUTHOR)
    get_target_property(app_version ${target} APP_VERSION)
    get_target_property(icon ${target} ICON)
    get_target_property(romfs ${target} ROMFS)

    if("${app_title}" STREQUAL "app_title-NOTFOUND" OR "${app_title}" STREQUAL "")
        set(app_title "${CMAKE_PROJECT_NAME}")
    endif()
    if("${app_author}" STREQUAL "app_author-NOTFOUND" OR "${app_author}" STREQUAL "")
        set(app_author "HAMOOPI")
    endif()
    if("${app_version}" STREQUAL "app_version-NOTFOUND" OR "${app_version}" STREQUAL "")
        set(app_version "1.0.0")
    endif()

    set(nacp_file "${CMAKE_CURRENT_BINARY_DIR}/${target_we}.nacp")
    set(nro_file "${CMAKE_CURRENT_BINARY_DIR}/${target_we}.nro")

    set(elf2nro_cmd
            ${elf2nro}
            $<TARGET_FILE:${target}>
            "${nro_file}"
            --nacp=${nacp_file}
    )
    if(NOT "${icon}" STREQUAL "icon-NOTFOUND" AND EXISTS "${icon}")
        list(APPEND elf2nro_cmd --icon=${icon})
    elseif(EXISTS "${LIBNX}/default_icon.jpg")
        list(APPEND elf2nro_cmd --icon=${LIBNX}/default_icon.jpg)
    endif()
    if(NOT "${romfs}" STREQUAL "romfs-NOTFOUND" AND IS_DIRECTORY "${romfs}")
        list(APPEND elf2nro_cmd --romfsdir=${romfs})
    endif()

    add_custom_command(
        OUTPUT "${nacp_file}"
        COMMAND ${nacptool} --create "${app_title}" "${app_author}" "${app_version}" "${nacp_file}"
        DEPENDS ${target}
        COMMENT "Generating ${target_we}.nacp"
        VERBATIM
    )

    add_custom_command(
        OUTPUT "${nro_file}"
        COMMAND ${elf2nro_cmd}
        DEPENDS ${target} "${nacp_file}" ${ARGN}
        COMMENT "Generating ${target_we}.nro"
        VERBATIM
    )

    add_custom_target(${target_we}_nro ALL DEPENDS "${nro_file}")
    set_target_properties(${target} PROPERTIES NRO_FILE "${nro_file}")
endfunction()
