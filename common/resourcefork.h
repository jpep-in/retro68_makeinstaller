// SPDX-License-Identifier: GPL-3.0-or-later
// Resources of a resource fork (Inside Macintosh: More Macintosh Toolbox, 1-121).
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace makeinstaller {

struct Resource {
    std::uint32_t type = 0;
    std::int16_t id = 0;
    std::vector<std::uint8_t> data;
    std::string name;            // MacRoman, empty without one
    std::uint8_t attributes = 0; // resSysHeap, resProtected...
};

// Every resource of the fork, in the order of its map. An empty fork holds
// none; a malformed one throws Error.
std::vector<Resource> readResources(const std::vector<std::uint8_t>& fork);

// The data of resource TYPE ID, or nothing if the fork does not hold it.
std::optional<std::vector<std::uint8_t>> findResource(const std::vector<std::uint8_t>& fork, std::uint32_t type,
                                                      std::int16_t id);

} // namespace makeinstaller
