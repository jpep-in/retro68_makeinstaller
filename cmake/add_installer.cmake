# SPDX-License-Identifier: GPL-3.0-or-later
# add_installer(): the Installer script and distribution disks of a kit, in a
# Retro68 project, written by the host tools InstallerScript and MakeInstaller.
#
#   include(add_installer)
#   add_installer(<name>
#       KIT <kit.yaml>
#       [SCRIPT <file name>]   the script, "<name> Script.bin" by default; the
#                              Finder shows its name without ".bin"
#       [SIZE <size>]          a fixed volume size, such as 800K for a floppy
#       [SOURCES <folder>...]  where the kit's relative sources are looked for,
#                              in turn: by default the current binary folder,
#                              then the kit's folder
#       [DISKS <dsk|hda>...]   the disks to write: by default <name>.dsk,
#                              and <name>.hda with MAKEINSTALLER_DRIVER_FROM
#       [DEPENDS <target>...]) the targets that build the sources, such as
#                              <application>_APPL
#
# The target <name>_INSTALLER writes, in the current binary folder, the
# script, then the disks. Each is written again when the kit or a file it
# names changes. Without APPLE_INSTALLER it writes the script alone; without
# InstallerScript and MakeInstaller there is no target. MAKEINSTALLER_STRICT
# makes both a configuration error.
#
# The build folder of retro68_makeinstaller holds a copy of this module
# beside the tools: a project can add MAKEINSTALLER_TOOLS to
# CMAKE_MODULE_PATH and include(add_installer OPTIONAL).
include_guard(GLOBAL)

if(CMAKE_VERSION VERSION_LESS 3.20)
    message(FATAL_ERROR "add_installer() needs CMake 3.20 or later, for DEPFILE with the Makefile generators")
endif()

# Files of the build machine, never of the project: Apple's Installer and the
# user's own disk image.
set(APPLE_INSTALLER "" CACHE FILEPATH "Apple's Installer 4.0.3, in MacBinary: without it, add_installer() writes no disk")
set(MAKEINSTALLER_DRIVER_FROM "" CACHE FILEPATH
    "A partitioned disk image whose driver the .hda disks of add_installer() take: without it, no .hda")
set(MAKEINSTALLER_TOOLS "" CACHE PATH "Folder of InstallerScript and MakeInstaller: the build folder of retro68_makeinstaller")
option(MAKEINSTALLER_STRICT "add_installer() fails the configuration without APPLE_INSTALLER or the tools" OFF)

find_program(INSTALLERSCRIPT_TOOL InstallerScript HINTS "${MAKEINSTALLER_TOOLS}" "${CMAKE_CURRENT_LIST_DIR}")
find_program(MAKEINSTALLER_TOOL MakeInstaller HINTS "${MAKEINSTALLER_TOOLS}" "${CMAKE_CURRENT_LIST_DIR}")

cmake_policy(PUSH)
cmake_policy(SET CMP0116 NEW) # Ninja reads the depfile's paths as InstallerScript writes them

function(add_installer name)
    cmake_parse_arguments(PARSE_ARGV 1 ARG "" "KIT;SCRIPT;SIZE" "SOURCES;DISKS;DEPENDS")
    if(ARG_UNPARSED_ARGUMENTS OR ARG_KEYWORDS_MISSING_VALUES)
        message(FATAL_ERROR "add_installer(${name}): unexpected or empty argument: "
                            "${ARG_UNPARSED_ARGUMENTS} ${ARG_KEYWORDS_MISSING_VALUES}")
    endif()
    if(NOT ARG_KIT)
        message(FATAL_ERROR "add_installer(${name}): KIT is required")
    endif()
    get_filename_component(kit "${ARG_KIT}" ABSOLUTE)
    if(NOT EXISTS "${kit}")
        message(FATAL_ERROR "add_installer(${name}): ${kit} not found")
    endif()
    if(NOT INSTALLERSCRIPT_TOOL OR NOT MAKEINSTALLER_TOOL)
        set(level STATUS)
        if(MAKEINSTALLER_STRICT)
            set(level FATAL_ERROR)
        endif()
        message(${level} "add_installer(${name}): InstallerScript or MakeInstaller not found, no installer: "
                         "set MAKEINSTALLER_TOOLS to the build folder of retro68_makeinstaller")
        return()
    endif()
    if(NOT DEFINED ARG_DISKS)
        set(ARG_DISKS dsk)
        if(MAKEINSTALLER_DRIVER_FROM)
            list(APPEND ARG_DISKS hda)
        endif()
    endif()
    foreach(disk IN LISTS ARG_DISKS)
        if(NOT disk MATCHES "^(dsk|hda)$")
            message(FATAL_ERROR "add_installer(${name}): DISKS ${disk}: expected dsk or hda")
        endif()
    endforeach()
    if("hda" IN_LIST ARG_DISKS AND NOT MAKEINSTALLER_DRIVER_FROM)
        message(FATAL_ERROR "add_installer(${name}): DISKS hda needs MAKEINSTALLER_DRIVER_FROM, a partitioned disk image")
    endif()
    if(NOT ARG_SCRIPT)
        set(ARG_SCRIPT "${name} Script.bin")
    endif()
    if(NOT ARG_SOURCES)
        get_filename_component(kit_folder "${kit}" DIRECTORY)
        set(ARG_SOURCES "${CMAKE_CURRENT_BINARY_DIR}" "${kit_folder}")
    endif()
    set(sources)
    foreach(folder IN LISTS ARG_SOURCES)
        get_filename_component(folder "${folder}" ABSOLUTE)
        list(APPEND sources --sources "${folder}")
    endforeach()

    # The depfile names the sources that the kit lists: the script is
    # written again when one of them changes, the disks then follow.
    set(out "${CMAKE_CURRENT_BINARY_DIR}")
    set(script "${out}/${ARG_SCRIPT}")
    add_custom_command(
        OUTPUT "${script}"
        BYPRODUCTS "${out}/${name}.r"
        COMMAND "${INSTALLERSCRIPT_TOOL}" "${kit}" -o "${script}" --rez "${out}/${name}.r"
                --depfile "${out}/${name}.d" ${sources}
        DEPENDS "${kit}" "${INSTALLERSCRIPT_TOOL}" ${ARG_DEPENDS}
        DEPFILE "${out}/${name}.d"
        COMMENT "Writing the Installer script of ${name}"
        VERBATIM)
    set(outputs "${script}")

    if(NOT APPLE_INSTALLER)
        if(MAKEINSTALLER_STRICT)
            message(FATAL_ERROR "add_installer(${name}): APPLE_INSTALLER is not set, and MAKEINSTALLER_STRICT is on")
        endif()
        message(STATUS "add_installer(${name}): APPLE_INSTALLER is not set: the script is written, not the disks")
    else()
        # Read in hexadecimal: in text, CMake reads by lines and can add a newline.
        set(type_creator "")
        if(EXISTS "${APPLE_INSTALLER}")
            file(READ "${APPLE_INSTALLER}" type_creator OFFSET 65 LIMIT 8 HEX)
        endif()
        if(NOT type_creator STREQUAL "4150504c6b616a72") # 'APPL', 'kajr'
            message(FATAL_ERROR "APPLE_INSTALLER: ${APPLE_INSTALLER} is not found, or is not "
                                "Apple's Installer 4.x in MacBinary (type 'APPL', creator 'kajr')")
        endif()
        set(disk_args "${kit}" --installer "${APPLE_INSTALLER}" --script "${script}" ${sources})
        if(ARG_SIZE)
            list(APPEND disk_args --size "${ARG_SIZE}")
        endif()
        # The depfile names the documents and images of the kit's disk.
        if("dsk" IN_LIST ARG_DISKS)
            add_custom_command(
                OUTPUT "${out}/${name}.dsk"
                COMMAND "${MAKEINSTALLER_TOOL}" ${disk_args} -o "${out}/${name}.dsk" --depfile "${out}/${name}.dsk.d"
                DEPENDS "${script}" "${APPLE_INSTALLER}" "${MAKEINSTALLER_TOOL}"
                DEPFILE "${out}/${name}.dsk.d"
                COMMENT "Writing the distribution disk ${name}.dsk"
                VERBATIM)
            list(APPEND outputs "${out}/${name}.dsk")
        endif()

        if("hda" IN_LIST ARG_DISKS)
            set(signature "")
            if(EXISTS "${MAKEINSTALLER_DRIVER_FROM}")
                file(READ "${MAKEINSTALLER_DRIVER_FROM}" signature LIMIT 2 HEX)
            endif()
            if(NOT signature STREQUAL "4552") # "ER", the Driver Descriptor Map
                message(FATAL_ERROR "MAKEINSTALLER_DRIVER_FROM: ${MAKEINSTALLER_DRIVER_FROM} "
                                    "is not found, or is not a partitioned disk image")
            endif()
            add_custom_command(
                OUTPUT "${out}/${name}.hda"
                COMMAND "${MAKEINSTALLER_TOOL}" ${disk_args} -o "${out}/${name}.hda"
                        --driver-from "${MAKEINSTALLER_DRIVER_FROM}" --depfile "${out}/${name}.hda.d"
                DEPENDS "${script}" "${APPLE_INSTALLER}" "${MAKEINSTALLER_TOOL}" "${MAKEINSTALLER_DRIVER_FROM}"
                DEPFILE "${out}/${name}.hda.d"
                COMMENT "Writing the distribution disk ${name}.hda"
                VERBATIM)
            list(APPEND outputs "${out}/${name}.hda")
        endif()
    endif()
    add_custom_target(${name}_INSTALLER ALL DEPENDS ${outputs})
endfunction()

cmake_policy(POP)
