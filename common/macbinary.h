// SPDX-License-Identifier: GPL-3.0-or-later
// Macintosh files and their MacBinary II form.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace makeinstaller {

// Both forks and the catalog information a copy must keep. Dates stay raw
// HFS values (seconds since 1904 in the local time of the Mac that wrote
// them): converting them would shift them by the host's time zone.
struct MacFile {
    std::string name; // MacRoman
    std::uint32_t type = 0;
    std::uint32_t creator = 0;
    std::uint16_t finderFlags = 0;
    std::int16_t locationV = 0;
    std::int16_t locationH = 0;
    bool locked = false;
    std::uint32_t created = 0;
    std::uint32_t modified = 0;
    std::vector<std::uint8_t> data;
    std::vector<std::uint8_t> rsrc;

    bool operator==(const MacFile& other) const;
};

// Refuses anything but MacBinary II or III: a wrong zero byte, a bad name
// length, a header CRC that does not match, or a fork that runs past the
// end. The secondary header and the Get Info comment are skipped.
MacFile readMacBinary(const std::vector<std::uint8_t>& bytes);

std::vector<std::uint8_t> writeMacBinary(const MacFile& file);

std::vector<std::uint8_t> readFileBytes(const std::string& path);
void writeFileBytes(const std::string& path, const std::vector<std::uint8_t>& bytes);

} // namespace makeinstaller
