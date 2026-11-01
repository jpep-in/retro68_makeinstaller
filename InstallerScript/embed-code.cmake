# SPDX-License-Identifier: GPL-3.0-or-later
# Writes OUTPUT, a C++ source that defines the Code named NAME (functions.h)
# from the flat 68000 code in INPUT:
#   cmake -DINPUT=<file.flt> -DNAME=<kSomethingCode> -DOUTPUT=<file.cpp> -P embed-code.cmake
file(READ "${INPUT}" hex HEX)
string(REGEX REPLACE "(..)" "0x\\1," bytes "${hex}")
string(REGEX REPLACE "((0x..,){16})" "\\1\n    " bytes "${bytes}")
file(WRITE "${OUTPUT}" "// Written by embed-code.cmake from ${INPUT}: do not edit.
#include \"functions.h\"

namespace makeinstaller {
namespace {
const std::uint8_t bytes[] = {
    ${bytes}
};
} // namespace
const Code ${NAME} = {bytes, sizeof bytes};
} // namespace makeinstaller
")
