# SPDX-License-Identifier: GPL-3.0-or-later
# Host tools of retro68_makeinstaller. They run on the build machine and use
# libhfs from an installed Retro68 toolchain (RETRO68_TOOLCHAIN).
cmake_minimum_required(VERSION 3.16)
project(retro68_makeinstaller LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(RETRO68_TOOLCHAIN "" CACHE PATH "Installed Retro68 toolchain (the folder holding bin/Rez and lib/libhfs.a)")
find_path(HFS_INCLUDE_DIR hfs.h HINTS "${RETRO68_TOOLCHAIN}/include" NO_DEFAULT_PATH)
find_library(HFS_LIBRARY hfs HINTS "${RETRO68_TOOLCHAIN}/lib" NO_DEFAULT_PATH)
find_program(REZ Rez HINTS "${RETRO68_TOOLCHAIN}/bin" NO_DEFAULT_PATH)
find_program(M68K_GCC m68k-apple-macos-gcc HINTS "${RETRO68_TOOLCHAIN}/bin" NO_DEFAULT_PATH)
if(NOT HFS_INCLUDE_DIR OR NOT HFS_LIBRARY OR NOT REZ OR NOT M68K_GCC)
    message(FATAL_ERROR "libhfs, Rez or m68k-apple-macos-gcc not found: "
                        "set RETRO68_TOOLCHAIN to an installed Retro68 toolchain")
endif()
add_library(libhfs STATIC IMPORTED)
set_target_properties(libhfs PROPERTIES IMPORTED_LOCATION "${HFS_LIBRARY}")
# The toolchain's include folder also holds other host headers: hfs.h is
# copied alone so that nothing else shadows the system headers.
configure_file("${HFS_INCLUDE_DIR}/hfs.h" "${CMAKE_CURRENT_BINARY_DIR}/libhfs/hfs.h" COPYONLY)

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Common layer: MacRoman names, MacBinary II, resource forks, HFS volumes.
add_library(installer_common STATIC
    common/macroman.cpp
    common/macbinary.cpp
    common/resourcefork.cpp
    common/hfsvolume.cpp)
target_include_directories(installer_common PUBLIC common)
target_include_directories(installer_common SYSTEM PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/libhfs")
target_link_libraries(installer_common PRIVATE libhfs)

# InstallerScript reads kits in YAML and validates them against the schema,
# built into the tool so that it always matches the one editors use.
find_package(yaml-cpp REQUIRED)
find_package(valijson REQUIRED)
file(READ schema/v1/macinstaller.schema.json KIT_SCHEMA)
string(REGEX MATCH "Version ([0-9]+\\.[0-9]+) of the kit schema" _ "${KIT_SCHEMA}")
set(KIT_SCHEMA_VERSION "${CMAKE_MATCH_1}")
configure_file(InstallerScript/kit-schema.cpp.in kit-schema.cpp @ONLY)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS schema/v1/macinstaller.schema.json)

# The code resources of profile P2 run on the Macintosh: Retro68 compiles
# each entry point of functions/ into flat code, built into InstallerScript.
set(function_sources)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/functions")
foreach(entry driverVersion headerVersion checkResource deskAccessoryVersion checkDeskAccessory)
    set(flat "${CMAKE_CURRENT_BINARY_DIR}/functions/${entry}.flt")
    string(SUBSTRING "${entry}" 0 1 first)
    string(TOUPPER "${first}" first)
    string(SUBSTRING "${entry}" 1 -1 rest)
    add_custom_command(
        OUTPUT "${flat}"
        COMMAND "${M68K_GCC}" -m68000 -Os -mpcrel -ffixed-d2 -ffunction-sections -fdata-sections -Wall -Wextra
                -o "${flat}" "${CMAKE_CURRENT_SOURCE_DIR}/functions/resource-functions.c"
                -Wl,--mac-flat -Wl,--gc-sections "-Wl,-e${entry}"
        DEPENDS functions/resource-functions.c functions/resource-version.h
        COMMENT "Compiling ${entry} for the 68000"
        VERBATIM)
    add_custom_command(
        OUTPUT "${flat}.cpp"
        COMMAND "${CMAKE_COMMAND}" "-DINPUT=${flat}" "-DNAME=k${first}${rest}Code" "-DOUTPUT=${flat}.cpp"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/InstallerScript/embed-code.cmake"
        DEPENDS "${flat}" InstallerScript/embed-code.cmake
        VERBATIM)
    list(APPEND function_sources "${flat}.cpp")
endforeach()

add_library(installer_kit STATIC
    InstallerScript/kit.cpp
    InstallerScript/sources.cpp
    InstallerScript/script.cpp
    InstallerScript/check.cpp
    InstallerScript/functions.cpp
    ${function_sources}
    "${CMAKE_CURRENT_BINARY_DIR}/kit-schema.cpp")
target_include_directories(installer_kit PUBLIC InstallerScript PRIVATE functions)
target_link_libraries(installer_kit PUBLIC installer_common PRIVATE yaml-cpp::yaml-cpp valijson)

# The script is compiled by Rez with the types of RIncludes/.
add_executable(InstallerScript InstallerScript/main.cpp)
target_link_libraries(InstallerScript PRIVATE installer_kit)
target_compile_definitions(InstallerScript PRIVATE
    REZ_PATH="${REZ}" RINCLUDES_PATH="${CMAKE_CURRENT_SOURCE_DIR}/RIncludes")

add_executable(MakeInstaller MakeInstaller/main.cpp)
target_link_libraries(MakeInstaller PRIVATE installer_kit)

# add_installer() beside the tools: a project includes it from the build folder,
# whose path it already gives as MAKEINSTALLER_TOOLS.
configure_file(cmake/add_installer.cmake add_installer.cmake COPYONLY)

enable_testing()
add_executable(unit-tests tests/unit-tests.cpp)
target_link_libraries(unit-tests PRIVATE installer_kit)
target_include_directories(unit-tests PRIVATE functions)
add_test(NAME unit-tests COMMAND unit-tests "${CMAKE_CURRENT_BINARY_DIR}/test-work")

find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_test(NAME templates COMMAND Python3::Interpreter -I "${CMAKE_CURRENT_SOURCE_DIR}/tests/check-templates.py"
    "${REZ}" "${CMAKE_CURRENT_BINARY_DIR}/test-work/templates")
add_test(NAME disk COMMAND Python3::Interpreter -I "${CMAKE_CURRENT_SOURCE_DIR}/tests/check-disk.py"
    $<TARGET_FILE:InstallerScript> $<TARGET_FILE:MakeInstaller> "${REZ}" "${CMAKE_CURRENT_BINARY_DIR}/test-work/disk")
add_test(NAME script COMMAND Python3::Interpreter -I "${CMAKE_CURRENT_SOURCE_DIR}/tests/check-script.py"
    $<TARGET_FILE:InstallerScript> "${REZ}" "${CMAKE_CURRENT_BINARY_DIR}/test-work/script")
# add_installer() in a Retro68 project: examples/hello, built with the toolchain.
add_test(NAME cmake COMMAND Python3::Interpreter -I "${CMAKE_CURRENT_SOURCE_DIR}/tests/check-cmake.py"
    "${CMAKE_COMMAND}" "${RETRO68_TOOLCHAIN}/m68k-apple-macos/cmake/retro68.toolchain.cmake"
    $<TARGET_FILE_DIR:InstallerScript> "${REZ}" "${CMAKE_CURRENT_BINARY_DIR}/test-work/cmake")

add_executable(hfs-roundtrip tests/hfs-roundtrip.cpp)
target_link_libraries(hfs-roundtrip PRIVATE installer_common)
