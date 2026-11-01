# SPDX-License-Identifier: GPL-3.0-or-later
# Example: an application built with Retro68, and its installer.
#
#   cmake -S examples/hello -B build-hello \
#       -DCMAKE_TOOLCHAIN_FILE=<Retro68 toolchain>/m68k-apple-macos/cmake/retro68.toolchain.cmake \
#       -DMAKEINSTALLER_TOOLS=<build folder of retro68_makeinstaller> \
#       [-DAPPLE_INSTALLER=<Installer 4.0.3.bin>] [-DMAKEINSTALLER_DRIVER_FROM=<partitioned image>]
#   cmake --build build-hello
cmake_minimum_required(VERSION 3.20)
project(Hello C)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake")
include(add_installer)

add_application(Hello hello.c hello.r CREATOR MIex)
add_installer(HelloKit KIT kit.yaml SCRIPT "Hello Kit Script.bin" DEPENDS Hello_APPL)
