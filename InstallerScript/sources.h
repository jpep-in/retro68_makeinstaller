// SPDX-License-Identifier: GPL-3.0-or-later
// The source files of a kit, as its distribution disk holds them.
#pragma once

#include "kit.h"
#include "macbinary.h"

#include <string>
#include <vector>

namespace makeinstaller {

// A source lies at the root of the distribution disk, which bears the
// kit's name, under the name of the first file it installs.
struct SourceFile {
    std::string source;   // as the kit writes it
    std::string path;     // on the host
    std::string diskName; // MacRoman
    MacFile file;
    Place place; // of the first kit file that installs it
};

// The host path of the source of kit file F.
std::string sourcePath(const KitFile& f, const std::string& kitPath);

// Each source file of the kit once, in the order of the kit. Throws Error,
// with the place in the kit, for a file that cannot be read, or for two
// sources that would bear the same name on the disk.
std::vector<SourceFile> readSources(const Kit& kit, const std::string& kitPath);

// HFS ignores case in names; ASCII is enough to catch the usual mistakes.
std::string folded(std::string name);

} // namespace makeinstaller
