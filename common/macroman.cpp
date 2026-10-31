// SPDX-License-Identifier: GPL-3.0-or-later
#include "macroman.h"

#include "error.h"

#include <cstdint>

namespace makeinstaller {

namespace {

// Unicode code points of MacRoman bytes $80 to $FF; $DB is the euro sign,
// as in Mac OS 8.5 and later (the currency sign before).
const char32_t kHighHalf[128] = {
    0x00C4, 0x00C5, 0x00C7, 0x00C9, 0x00D1, 0x00D6, 0x00DC, 0x00E1,
    0x00E0, 0x00E2, 0x00E4, 0x00E3, 0x00E5, 0x00E7, 0x00E9, 0x00E8,
    0x00EA, 0x00EB, 0x00ED, 0x00EC, 0x00EE, 0x00EF, 0x00F1, 0x00F3,
    0x00F2, 0x00F4, 0x00F6, 0x00F5, 0x00FA, 0x00F9, 0x00FB, 0x00FC,
    0x2020, 0x00B0, 0x00A2, 0x00A3, 0x00A7, 0x2022, 0x00B6, 0x00DF,
    0x00AE, 0x00A9, 0x2122, 0x00B4, 0x00A8, 0x2260, 0x00C6, 0x00D8,
    0x221E, 0x00B1, 0x2264, 0x2265, 0x00A5, 0x00B5, 0x2202, 0x2211,
    0x220F, 0x03C0, 0x222B, 0x00AA, 0x00BA, 0x03A9, 0x00E6, 0x00F8,
    0x00BF, 0x00A1, 0x00AC, 0x221A, 0x0192, 0x2248, 0x2206, 0x00AB,
    0x00BB, 0x2026, 0x00A0, 0x00C0, 0x00C3, 0x00D5, 0x0152, 0x0153,
    0x2013, 0x2014, 0x201C, 0x201D, 0x2018, 0x2019, 0x00F7, 0x25CA,
    0x00FF, 0x0178, 0x2044, 0x20AC, 0x2039, 0x203A, 0xFB01, 0xFB02,
    0x2021, 0x00B7, 0x201A, 0x201E, 0x2030, 0x00C2, 0x00CA, 0x00C1,
    0x00CB, 0x00C8, 0x00CD, 0x00CE, 0x00CF, 0x00CC, 0x00D3, 0x00D4,
    0xF8FF, 0x00D2, 0x00DA, 0x00DB, 0x00D9, 0x0131, 0x02C6, 0x02DC,
    0x00AF, 0x02D8, 0x02D9, 0x02DA, 0x00B8, 0x02DD, 0x02DB, 0x02C7,
};

void appendUtf8(std::string& out, char32_t cp)
{
    if (cp < 0x80) {
        out += static_cast<char>(cp);
    } else if (cp < 0x800) {
        out += static_cast<char>(0xC0 | cp >> 6);
        out += static_cast<char>(0x80 | (cp & 0x3F));
    } else {
        out += static_cast<char>(0xE0 | cp >> 12);
        out += static_cast<char>(0x80 | (cp >> 6 & 0x3F));
        out += static_cast<char>(0x80 | (cp & 0x3F));
    }
}

} // namespace

std::string utf8ToMacRoman(const std::string& utf8)
{
    // shortcut: a decomposed accent (e followed by U+0301, as some macOS
    // file names are) is refused; compose it here if such names come in.
    std::string out;
    for (std::size_t i = 0; i < utf8.size();) {
        unsigned char lead = utf8[i];
        int extra = lead < 0x80 ? 0 : (lead & 0xE0) == 0xC0 ? 1 : (lead & 0xF0) == 0xE0 ? 2 : 3;
        if (i + extra >= utf8.size())
            throw Error("invalid UTF-8 in \"" + utf8 + "\"");
        char32_t cp = extra == 0 ? lead : lead & (0x3F >> extra);
        for (int k = 1; k <= extra; ++k) {
            unsigned char next = utf8[i + k];
            if ((next & 0xC0) != 0x80)
                throw Error("invalid UTF-8 in \"" + utf8 + "\"");
            cp = cp << 6 | (next & 0x3F);
        }
        i += extra + 1;

        int byte = cp < 0x80 ? static_cast<int>(cp) : -1;
        for (int k = 0; k < 128 && byte < 0; ++k)
            if (kHighHalf[k] == cp)
                byte = 0x80 + k;
        if (byte < 0)
            throw Error("\"" + utf8 + "\" has a character that MacRoman cannot represent");
        out += static_cast<char>(byte);
    }
    return out;
}

std::string macRomanToUtf8(const std::string& macRoman)
{
    std::string out;
    for (unsigned char b : macRoman)
        appendUtf8(out, b < 0x80 ? b : kHighHalf[b - 0x80]);
    return out;
}

void checkHfsName(const std::string& macRoman, std::size_t maxLength)
{
    std::string shown = "\"" + macRomanToUtf8(macRoman) + "\"";
    if (macRoman.empty() || macRoman.size() > maxLength)
        throw Error(shown + ": an HFS name has 1 to " + std::to_string(maxLength) + " characters");
    if (macRoman.find(':') != std::string::npos)
        throw Error(shown + ": an HFS name cannot contain a colon");
}

} // namespace makeinstaller
