// SPDX-License-Identifier: GPL-3.0-or-later
// MacRoman, the encoding of HFS names and of the Installer's strings.
#pragma once

#include <cstddef>
#include <string>

namespace makeinstaller {

// Throws Error for invalid UTF-8 or a character MacRoman cannot represent.
std::string utf8ToMacRoman(const std::string& utf8);

std::string macRomanToUtf8(const std::string& macRoman);

// HFS names have 1 to 31 bytes (27 for a volume) and no colon, which
// separates the parts of a path.
void checkHfsName(const std::string& macRoman, std::size_t maxLength = 31);

} // namespace makeinstaller
