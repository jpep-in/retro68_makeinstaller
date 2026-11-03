// SPDX-License-Identifier: GPL-3.0-or-later
// The source files of a kit, as its distribution disk holds them.
#pragma once

#include "kit.h"
#include "macbinary.h"

#include <string>
#include <vector>

namespace makeinstaller {

// A source lies on the distribution disk, which bears the kit's name, at
// its root or in the folder of the kit's disk layout, under the name of
// the first file it installs; a file that only holds resources keeps the
// name its MacBinary header gives.
struct SourceFile {
    std::string source;   // as the kit writes it
    std::string path;     // on the host
    std::string diskName; // MacRoman
    MacFile file;
    Place place; // of the first kit file or resource that installs it
};

// Where the relative sources of a kit are looked for, in order: FOLDERS,
// as --sources gives them, or else the kit's own folder.
std::vector<std::string> sourceFolders(const std::string& kitPath, const std::vector<std::string>& folders);

// The host path of SOURCE, written at PLACE of the kit: the first of FOLDERS
// that holds it, unless it is an absolute path. Throws Error if none holds it.
std::string sourcePath(const std::string& source, const Place& place, const std::vector<std::string>& folders);

// Each source file of the kit once, in the order of the kit. Throws Error,
// with the place in the kit, for a file that cannot be found or read, or for
// two sources that would bear the same name on the disk.
std::vector<SourceFile> readSources(const Kit& kit, const std::vector<std::string>& folders);

// The path by which the script finds SOURCE on the distribution disk:
// "Kit:file", or "Kit:folder:file".
std::string diskPath(const Kit& kit, const SourceFile& source);

// Writes at PATH a Make rule, the format of depfiles: TARGET depends on INPUTS.
void writeDepfile(const std::string& path, const std::string& target, const std::vector<std::string>& inputs);

// HFS ignores case in names; ASCII is enough to catch the usual mistakes.
std::string folded(std::string name);

} // namespace makeinstaller
