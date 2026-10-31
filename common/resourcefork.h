// SPDX-License-Identifier: GPL-3.0-or-later
// Resources of a resource fork (Inside Macintosh: More Macintosh Toolbox, 1-121).
#pragma once

#include <cstdint>
#include <optional>
#include <vector>

namespace makeinstaller {

// The data of resource TYPE ID, or nothing if the fork does not hold it. An
// empty fork holds no resource; a malformed one throws Error.
std::optional<std::vector<std::uint8_t>> findResource(const std::vector<std::uint8_t>& fork, std::uint32_t type,
                                                      std::int16_t id);

} // namespace makeinstaller
