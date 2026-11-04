// SPDX-License-Identifier: GPL-3.0-or-later
// A kit: what an installer installs, as its YAML file describes it.
#pragma once

#include <cstdint>
#include <map>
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
    std::string label;  // what an unless-present file stands for in messages; empty for its name
};

// A resource installed in the System file of the target disk.
struct KitResource {
    std::uint32_t type = 0;
    std::int16_t id = 0;
    std::string name;    // empty without one
    std::string source;  // MacBinary path, looked for as a file's
    std::string version; // where it holds its version: "after-driver-name" or "in-header"
    bool byName = false;
    Place place;
};

// The information window of a package; 0 for each field it leaves out.
struct KitAbout {
    std::string text;           // MacRoman, lines ended by CR; empty without a window
    std::uint32_t version = 0;  // as in 'vers'
    std::uint32_t date = 0;     // seconds since 1904
    std::uint32_t memory = 0;   // bytes
    std::string iconSource;     // MacBinary path, looked for as a file's source; empty without an icon
    std::int16_t iconID = 0;
    Place iconPlace;
};

struct KitPackage {
    std::string name;
    std::string description;
    bool listed = true; // false for an empty description: no line in Easy Install
    KitAbout about;
    bool restart = false;
    std::vector<KitFile> files;
    std::vector<KitFile> removals; // source is empty
    std::vector<KitFile> unlessPresent; // files that leave the package out; source is empty
    std::vector<KitResource> resources;
    Place place;
};

// A file that the target disk must hold, at a version or later, before
// anything is installed.
struct KitRequirement {
    KitFile file;                   // source is empty
    std::uint32_t version = 0;      // as in 'vers'
    std::uint32_t beforeSystem = 0; // checked only below this System version, 0 for always
    std::string message;            // MacRoman
    Place place;
};

// A named set of packages, listed before them in Custom Install and
// installed in one click.
struct KitBundle {
    std::string name;
    std::string description;
    KitAbout about;
    std::vector<std::size_t> packages; // indexes in Kit::packages
    Place place;
};

// A PICT file of the host.
struct KitPicture {
    std::string source; // looked for as a file's source; empty when absent
    Place place;
};

// A file copied to the distribution disk and not installed.
struct KitDocument {
    std::string name;   // MacRoman
    std::string source; // a UTF-8 .txt file, or MacBinary; looked for as a file's source
    Place place;
};

// A folder at the root of the distribution disk: empty, or filled with the
// volume of a disk image.
struct KitDiskFolder {
    std::string name;                          // MacRoman
    std::string source;                        // the image, empty for an empty folder; looked for as a file's source
    std::map<std::string, std::string> rename; // renamed-files, MacRoman: name on the volume, name in the folder
    Place place;
};

// The layout of the distribution disk; every field empty without its key.
struct KitDisk {
    std::string packagesFolder;                   // holds the files of the packages; empty for the root
    std::vector<KitDocument> documents;           // at the root
    std::vector<KitDiskFolder> folders;           // at the root
    std::vector<std::vector<std::string>> icons;  // rows of names in the disk's window
    Place place;
};

struct Kit {
    std::string name;
    std::string minSystem;               // empty when absent
    std::uint32_t minSystemVersion = 0; // as in 'vers', 0 when absent
    KitPicture splash;      // shown when the Installer opens
    KitPicture colorSplash; // shown instead on screens of 16 colors or more
    std::vector<KitPackage> packages;
    std::vector<KitBundle> bundles;
    std::vector<KitRequirement> requirements;
    int easyInstall = -1; // the bundle Easy Install installs, -1 for every package
    KitDisk disk;
};

// The version of the kit schema built into the tools, such as "1.0".
extern const char* const kKitSchemaVersion;

// Reads a kit and validates it against schema/v1/macinstaller.schema.json,
// built into the tool. Throws Error with one line per problem, each
// starting with file:line:column.
Kit loadKit(const std::string& path);

} // namespace makeinstaller
