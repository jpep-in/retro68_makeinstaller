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
if(NOT HFS_INCLUDE_DIR OR NOT HFS_LIBRARY)
    message(FATAL_ERROR "libhfs not found: set RETRO68_TOOLCHAIN to an installed Retro68 toolchain")
endif()
add_library(libhfs STATIC IMPORTED)
set_target_properties(libhfs PROPERTIES IMPORTED_LOCATION "${HFS_LIBRARY}")
# The toolchain's include folder also holds other host headers: hfs.h is
# copied alone so that nothing else shadows the system headers.
configure_file("${HFS_INCLUDE_DIR}/hfs.h" "${CMAKE_CURRENT_BINARY_DIR}/libhfs/hfs.h" COPYONLY)

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Common layer: MacRoman names, MacBinary II, HFS volumes.
add_library(installer_common STATIC
    common/macroman.cpp
    common/macbinary.cpp
    common/hfsvolume.cpp)
target_include_directories(installer_common PUBLIC common)
target_include_directories(installer_common SYSTEM PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/libhfs")
target_link_libraries(installer_common PRIVATE libhfs)

# InstallerScript reads kits in YAML and validates them against the schema,
# built into the tool so that it always matches the one editors use.
find_package(yaml-cpp REQUIRED)
find_package(valijson REQUIRED)
file(READ schema/macinstaller.schema.json KIT_SCHEMA)
configure_file(InstallerScript/kit-schema.cpp.in kit-schema.cpp @ONLY)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS schema/macinstaller.schema.json)
add_library(installer_kit STATIC InstallerScript/kit.cpp "${CMAKE_CURRENT_BINARY_DIR}/kit-schema.cpp")
target_include_directories(installer_kit PUBLIC InstallerScript)
target_link_libraries(installer_kit PUBLIC installer_common PRIVATE yaml-cpp::yaml-cpp valijson)

add_executable(InstallerScript InstallerScript/main.cpp)
target_link_libraries(InstallerScript PRIVATE installer_kit)

enable_testing()
add_executable(unit-tests tests/unit-tests.cpp)
target_link_libraries(unit-tests PRIVATE installer_kit)
add_test(NAME unit-tests COMMAND unit-tests "${CMAKE_CURRENT_BINARY_DIR}/test-work")

add_executable(hfs-roundtrip tests/hfs-roundtrip.cpp)
target_link_libraries(hfs-roundtrip PRIVATE installer_common)
