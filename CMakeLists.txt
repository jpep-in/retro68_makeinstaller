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

enable_testing()
add_executable(unit-tests tests/unit-tests.cpp)
target_link_libraries(unit-tests PRIVATE installer_common)
add_test(NAME unit-tests COMMAND unit-tests "${CMAKE_CURRENT_BINARY_DIR}/test-work")

add_executable(hfs-roundtrip tests/hfs-roundtrip.cpp)
target_link_libraries(hfs-roundtrip PRIVATE installer_common)
