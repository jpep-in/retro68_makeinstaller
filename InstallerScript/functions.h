// SPDX-License-Identifier: GPL-3.0-or-later
// The code resources of profile P2, compiled by Retro68 from functions/
// and built into the tool, and the parameter blocks of the copies that
// InstallerScript fills: checkResource, and the two functions of a desk
// accessory.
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
// The 'invc' and the 'inrf' function of a desk accessory: one copy of each
// per desk accessory, with its DeskAccessoryCheck filled.
extern const Code kDeskAccessoryVersionCode, kCheckDeskAccessoryCode;

// Where a resource holds its version (functions/resource-version.h).
enum class VersionPlace : std::int16_t { none = 0, afterDriverName = 1, inHeader = 2, ownedVers = 3, ownedText = 4 };

// Questions of checkResource, in the refCon of each 'inrf'.
enum class Question : std::int32_t { taken = 1, unreadable = 2, newer = 3, upToDate = 4 };

// Questions of checkDeskAccessory.
enum class DeskAccessoryQuestion : std::int32_t { unreadable = 1, newer = 2, upToDate = 3 };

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

// The parameter block of the copies of deskAccessoryVersion and
// checkDeskAccessory (functions/resource-functions.c).
struct DeskAccessoryCheck {
    std::uint32_t version = 0;   // of the source
    std::uint32_t ownedType = 0; // of the owned resource that holds the version
    std::int16_t ownedIndex = 0; // its ID less the first ID the 'DRVR' owns
    std::int16_t offset = 0;     // of the version in it
    VersionPlace place = VersionPlace::none; // ownedVers, ownedText or none
    std::string name;            // of the 'DRVR', MacRoman
    std::string file;            // the desk accessory file under System 7, MacRoman

    bool operator==(const DeskAccessoryCheck& other) const;
};

// A copy of FUNCTION, kDeskAccessoryVersionCode or kCheckDeskAccessoryCode,
// that looks for the desk accessory CHECK describes.
std::vector<std::uint8_t> deskAccessoryCode(const Code& function, const DeskAccessoryCheck& check);

// The block of a copy of FUNCTION, or nothing when CODE is not one.
std::optional<DeskAccessoryCheck> readDeskAccessoryCheck(const Code& function, const std::vector<std::uint8_t>& code);

} // namespace makeinstaller
