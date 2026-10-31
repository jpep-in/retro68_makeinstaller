// SPDX-License-Identifier: GPL-3.0-or-later
// A kit: what an installer installs, as its YAML file describes it.
#pragma once

#include <string>
#include <vector>

namespace makeinstaller {

// Where an error points to in the kit file, for messages.
struct Place {
    std::string file;
    int line = 0;
    int column = 0;
};

// "file:line:column: ", the start of a message about that place.
std::string where(const Place& p);

// Names and texts are already MacRoman.
struct KitFile {
    std::string name;
    std::string source; // MacBinary path, relative to the kit file
    std::string folder; // one of the schema's folders
    std::string path;   // subfolders, colon-separated, or empty
    Place place;
};

struct KitPackage {
    std::string name;
    std::string description;
    bool restart = false;
    std::vector<KitFile> files;
    std::vector<KitFile> removals; // source is empty
    Place place;
};

struct Kit {
    std::string name;
    std::string minSystem; // empty when absent
    std::vector<KitPackage> packages;
};

// Reads a kit and validates it against schema/macinstaller.schema.json,
// built into the tool. Throws Error with one line per problem, each
// starting with file:line:column.
Kit loadKit(const std::string& path);

} // namespace makeinstaller
