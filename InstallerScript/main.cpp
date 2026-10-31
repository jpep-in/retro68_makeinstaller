// SPDX-License-Identifier: GPL-3.0-or-later
// InstallerScript KIT.yaml
// For now (step A4, first part) it reads a kit, validates it and sums it up;
// writing the Installer script comes next.
#include "error.h"
#include "kit.h"
#include "macroman.h"

#include <iostream>

using namespace makeinstaller;

int main(int argc, char** argv)
{
    if (argc != 2) {
        std::cerr << "usage: InstallerScript KIT.yaml\n";
        return 3;
    }
    try {
        Kit kit = loadKit(argv[1]);
        std::size_t files = 0, removals = 0;
        for (const KitPackage& p : kit.packages) {
            files += p.files.size();
            removals += p.removals.size();
        }
        std::cout << macRomanToUtf8(kit.name) << ": " << kit.packages.size() << " packages, " << files << " files, "
                  << removals << " removals\n";
        return 0;
    } catch (const Error& e) {
        std::cerr << e.what() << "\n";
        return 3; // invalid input
    }
}
