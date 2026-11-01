// SPDX-License-Identifier: GPL-3.0-or-later
// The code resources of profile P2, compiled by Retro68 from functions/
// and built into the tool, and the parameter block of checkResource.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace makeinstaller {

struct Code {
    const std::uint8_t* bytes;
    std::size_t size;
};

// 'invc' functions: the version of the target resource, read after a
// driver's name, or at offset 8 of a code resource header.
extern const Code kDriverVersionCode, kHeaderVersionCode;
// 'inrf' function: one copy per resource, with its ResourceCheck filled.
extern const Code kCheckResourceCode;

// Where a resource holds its version (functions/resource-version.h).
enum class VersionPlace : std::int16_t { afterDriverName = 1, inHeader = 2 };

// Questions of checkResource, in the refCon of each 'inrf'.
enum class Question : std::int32_t { taken = 1, unreadable = 2, newer = 3, upToDate = 4 };

// The parameter block of a copy of checkResource (functions/resource-functions.c).
struct ResourceCheck {
    std::uint32_t type = 0;
    std::int16_t id = 0;
    VersionPlace place = VersionPlace::afterDriverName;
    bool byName = false;
    std::uint32_t version = 0;
    std::string name; // MacRoman
};

// A copy of checkResource that tests CHECK.
std::vector<std::uint8_t> checkResourceCode(const ResourceCheck& check);

// The block of a copy of checkResource, or nothing when CODE is not one:
// its bytes outside the block must be those of kCheckResourceCode.
std::optional<ResourceCheck> readResourceCheck(const std::vector<std::uint8_t>& code);

} // namespace makeinstaller
