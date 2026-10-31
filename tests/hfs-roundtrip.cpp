// SPDX-License-Identifier: GPL-3.0-or-later
// Checks that MacBinary files go through an HFS volume without loss.
//
//   hfs-roundtrip write IMAGE KILOBYTES VOLUME FILE.bin...
//       formats IMAGE, copies the files to its root, remounts it and
//       compares each file read back with its MacBinary source
//   hfs-roundtrip check IMAGE FILE.bin...
//       compares the files of an existing volume (made by another tool)
//       with their MacBinary sources
//   hfs-roundtrip same A.bin B.bin
//       compares two MacBinary files field by field
//
// Prints one line per file; exits with 1 if any file differs.
#include "error.h"
#include "hfsvolume.h"
#include "macbinary.h"
#include "macroman.h"

#include <iostream>

using namespace makeinstaller;

namespace {

// One line naming the first field that differs, or "ok".
bool report(const MacFile& expected, const MacFile& actual)
{
    const char* field = expected.name != actual.name               ? "name"
                        : expected.type != actual.type             ? "type"
                        : expected.creator != actual.creator       ? "creator"
                        : expected.finderFlags != actual.finderFlags ? "Finder flags"
                        : expected.locationV != actual.locationV || expected.locationH != actual.locationH
                            ? "icon location"
                        : expected.locked != actual.locked         ? "lock"
                        : expected.created != actual.created       ? "creation date"
                        : expected.modified != actual.modified     ? "modification date"
                        : expected.data != actual.data             ? "data fork"
                        : expected.rsrc != actual.rsrc             ? "resource fork"
                                                                   : nullptr;
    std::cout << (field ? "DIFFERS (" + std::string(field) + ")" : std::string("ok")) << "  "
              << macRomanToUtf8(expected.name) << "  data " << expected.data.size() << ", resources "
              << expected.rsrc.size() << "\n";
    return !field;
}

int compareVolume(const std::string& image, char** files, int count)
{
    HfsVolume volume(image, false);
    bool allSame = true;
    for (int i = 0; i < count; ++i) {
        MacFile source = readMacBinary(readFileBytes(files[i]));
        allSame &= report(source, volume.readFile(source.name));
    }
    return allSame ? 0 : 1;
}

} // namespace

int main(int argc, char** argv)
{
    const std::string command = argc > 1 ? argv[1] : "";
    try {
        if (command == "write" && argc >= 5) {
            HfsVolume::format(argv[2], std::stoull(argv[3]) * 1024, utf8ToMacRoman(argv[4]));
            HfsVolume volume(argv[2], true);
            for (int i = 5; i < argc; ++i)
                volume.writeFile(readMacBinary(readFileBytes(argv[i])));
            volume.close();
            return compareVolume(argv[2], argv + 5, argc - 5);
        }
        if (command == "check" && argc >= 3)
            return compareVolume(argv[2], argv + 3, argc - 3);
        if (command == "same" && argc == 4)
            return report(readMacBinary(readFileBytes(argv[2])), readMacBinary(readFileBytes(argv[3]))) ? 0 : 1;
    } catch (const Error& e) {
        std::cerr << "hfs-roundtrip: " << e.what() << "\n";
        return 2;
    }
    std::cerr << "usage: hfs-roundtrip write IMAGE KILOBYTES VOLUME FILE.bin...\n"
                 "       hfs-roundtrip check IMAGE FILE.bin...\n"
                 "       hfs-roundtrip same A.bin B.bin\n";
    return 2;
}
