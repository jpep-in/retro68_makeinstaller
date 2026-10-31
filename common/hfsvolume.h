// SPDX-License-Identifier: GPL-3.0-or-later
// HFS volume in an image file, through libhfs.
#pragma once

#include "macbinary.h"

#include <cstdint>
#include <string>

struct _hfsvol_;

namespace makeinstaller {

class HfsVolume {
public:
    // Creates the image file, of the given size, holding an empty volume.
    static void format(const std::string& image, std::uint64_t bytes, const std::string& name);

    HfsVolume(const std::string& image, bool writable);
    ~HfsVolume();
    HfsVolume(const HfsVolume&) = delete;
    HfsVolume& operator=(const HfsVolume&) = delete;

    // Unmounts and reports a failure, which the destructor cannot.
    void close();

    // Writes a file at the root, forks and catalog information as given.
    // Throws if the name is taken (HFS compares names without case) or the
    // volume is full; no partial file is left behind.
    void writeFile(const MacFile& file);

    MacFile readFile(const std::string& name);

private:
    _hfsvol_* vol_ = nullptr;
};

} // namespace makeinstaller
