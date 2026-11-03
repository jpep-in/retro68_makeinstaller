// SPDX-License-Identifier: GPL-3.0-or-later
// HFS volume in an image file, through libhfs.
#pragma once

#include "error.h"
#include "macbinary.h"

#include <cstdint>
#include <string>
#include <vector>

struct _hfsvol_;

namespace makeinstaller {

// No room left on the volume for a file.
struct VolumeFull : Error {
    using Error::Error;
};

// A Finder window: its rectangle in global coordinates, as the folder's
// DInfo keeps it.
struct FinderWindow {
    std::int16_t top = 0, left = 0, bottom = 0, right = 0;
};

// An item of a folder.
struct FolderEntry {
    std::string name; // MacRoman
    bool folder = false;
};

// A folder's Finder information: its icon in its parent's window, and its
// own window, all zero for a folder the Finder never opened.
struct FolderInfo {
    std::uint16_t finderFlags = 0;
    std::int16_t v = 0, h = 0;
    FinderWindow window;
};

class HfsVolume {
public:
    // Creates the image file, of the given size, holding an empty volume.
    static void format(const std::string& image, std::uint64_t bytes, const std::string& name);

    // PARTITION 0 is the whole image; 1 is the first Apple_HFS partition
    // of a partitioned one.
    HfsVolume(const std::string& image, bool writable, int partition = 0);
    ~HfsVolume();
    HfsVolume(const HfsVolume&) = delete;
    HfsVolume& operator=(const HfsVolume&) = delete;

    // Unmounts and reports a failure, which the destructor cannot.
    void close();

    // FOLDER, in these calls, is a path from the root with ':' between the
    // names, such as "Folder:Subfolder"; empty for the root.

    // Writes a file at the root, or in FOLDER, forks and catalog
    // information as given. Throws if the name is taken (HFS compares names
    // without case), or VolumeFull; no partial file is left behind.
    void writeFile(const MacFile& file, const std::string& folder = {});

    MacFile readFile(const std::string& name, const std::string& folder = {});

    // The volume's name, MacRoman.
    std::string name();

    // The items of FOLDER, in the catalog's order.
    std::vector<FolderEntry> list(const std::string& folder = {});

    FolderInfo folderInfo(const std::string& folder);

    // Creates the folder at PATH, whose parent exists. With a window, its
    // icon is placed at (v, h) in its parent's window and marked as placed
    // (hasBeenInited), and the folder opens in that window.
    void makeFolder(const std::string& path, std::int16_t v = 0, std::int16_t h = 0, const FinderWindow* window = nullptr);

    // The window in which the root opens.
    void setRootWindow(const FinderWindow& window);

    // Sets the view of every folder of the unmounted volume in IMAGE that
    // has none to "by icon", as the Finder writes it: a Finder shows a
    // folder without a view by small icon. libhfs keeps the DInfo field
    // frView but does not expose it, so the catalog B-tree is changed in
    // place. The catalog must lie in the three extents that the master
    // directory block records, as on a volume that MakeInstaller has just
    // written.
    static void setIconViews(const std::string& image);

private:
    _hfsvol_* vol_ = nullptr;
};

} // namespace makeinstaller
