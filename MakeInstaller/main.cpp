// SPDX-License-Identifier: GPL-3.0-or-later
// MakeInstaller KIT.yaml --installer INSTALLER.bin --script SCRIPT.bin -o DISK.dsk [--size SIZE] [--sources FOLDER]...
//               [--depfile FILE]
// MakeInstaller ... -o DISK.hda --driver-from TEMPLATE.hda
// Builds the distribution disk of a kit: an HFS volume named after the
// kit, holding at its root Apple's Installer, the script that
// InstallerScript wrote for the kit, and the kit's source files, looked for
// as InstallerScript does (--sources FOLDER, or beside the kit). The kit's
// "disk" key may put the source files in a folder, add documents and
// folders at the root, empty or filled from a disk image, and set out the
// icons in rows. --depfile writes the files the disk was made from. A .hda
// output wraps the volume in a partition map whose driver comes from
// TEMPLATE, a partitioned image of the user's. SIZE is 800K, 1440K, or any
// size in K or M; without it the volume is the smallest that holds the
// files, 800K at least. The disk is written beside the output, read back
// and compared with its files, then renamed. Exit codes: 0 success, 2 the
// script does not match the kit, 3 invalid input.
#include "check.h"
#include "error.h"
#include "hfsvolume.h"
#include "kit.h"
#include "macbinary.h"
#include "macroman.h"
#include "resourcefork.h"
#include "sources.h"

#include <algorithm>
#include <cctype>
#include <ctime>
#include <filesystem>
#include <iostream>
#include <map>
#include <set>
#include <sys/stat.h>
#include <tuple>
#include <unistd.h>

using namespace makeinstaller;

namespace {

constexpr std::uint32_t kAppl = 0x4150504C, kKajr = 0x6B616A72; // 'APPL', 'kajr'
constexpr std::uint64_t k800K = 819200, kBlock = 512;

// Finder flags that a Finder sets on its own copy: on a new disk the Finder
// must find the files uninitialized, to read their bundle and place them.
// A file the kit's layout places keeps hasBeenInited, so that the Finder
// keeps its place; a Finder that finds no desktop file still reads every
// bundle of the disk.
constexpr std::uint16_t kHasBeenInited = 0x0100, kIsOnDesk = 0x0001;
constexpr std::uint32_t kText = 0x54455854, kTtxt = 0x74747874; // 'TEXT', 'ttxt'
constexpr std::uint32_t kBndl = 0x424E444C; // 'BNDL'
constexpr std::uint16_t kHasBundle = 0x2000;

// Icon grid of the Finder windows the layout sets: icon positions in the
// window's coordinates, wide enough for a 31-character name under each.
constexpr int kColumnWidth = 130, kRowHeight = 72, kFirstH = 50, kFirstV = 14, kPerRow = 3;
// The root window's top left corner on the screen, below the menu bar and
// the window's title bar; each folder's window opens a little lower right,
// raised if need be to end within the 342 lines of a Macintosh Plus screen.
constexpr int kWindowTop = 62, kWindowLeft = 24, kWindowStep = 24, kHighestTop = 40, kLowestBottom = 338;
// A Disk Copy 4.2 image: an 84-byte header, whose word at byte 82 is $0100,
// then the data and tag bytes, whose sizes it gives at bytes 64 and 68.
constexpr std::size_t kDiskCopyHeader = 84;
constexpr std::uint16_t kDiskCopyPrivate = 0x0100;
constexpr std::uint32_t kBbkr = 0x62626B72; // 'bbkr', an Installer 3.x script
const std::set<std::string> kDesktopFiles = {"Desktop", "Desktop DB", "Desktop DF"};

// The script mismatches the kit: exit code 2.
struct Mismatch : Error {
    using Error::Error;
};

std::uint64_t parseSize(const std::string& text)
{
    std::size_t digits = 0;
    while (digits < text.size() && std::isdigit(static_cast<unsigned char>(text[digits])))
        ++digits;
    const std::string unit = text.substr(digits);
    if (digits == 0 || digits > 7 || (unit != "K" && unit != "M"))
        throw Error("--size " + text + ": expected a size such as 800K, 1440K or 20M");
    const std::uint64_t bytes = std::stoull(text.substr(0, digits)) * (unit == "K" ? 1024 : 1024 * 1024);
    if (bytes < k800K || bytes % kBlock)
        throw Error("--size " + text + ": at least 800K, in whole 512-byte blocks");
    return bytes;
}

std::uint64_t blocks(std::size_t bytes)
{
    return (bytes + kBlock - 1) / kBlock * kBlock;
}

// The script must be the one InstallerScript wrote for this kit and these
// source files: an 'infs' whose date, type or creator differs from its file
// would make the Installer look for another file.
void checkScriptMatches(const Kit& kit, const std::vector<SourceFile>& sources, const MacFile& script,
                        const std::string& scriptPath)
{
    if (script.type != kKajr || script.creator != kKajr)
        throw Mismatch(scriptPath + ": not an Installer 4.x script (type and creator 'kajr')");
    const std::vector<Resource> resources = readResources(script.rsrc);
    const CheckResult checked = checkScript(resources);
    if (!checked.errors.empty())
        throw Mismatch(scriptPath + ": " + checked.errors.front() + " (InstallerScript --check tells more)");

    std::map<std::string, SourceSpec> specs; // by folded path
    for (const SourceSpec& s : readSourceSpecs(resources))
        specs[folded(s.path)] = s;
    for (const SourceFile& f : sources) {
        const std::string path = diskPath(kit, f);
        auto spec = specs.find(folded(path));
        if (spec == specs.end())
            throw Mismatch(where(f.place) + "the script does not install " + f.source
                           + ": write it again with InstallerScript");
        if (spec->second.type != f.file.type || spec->second.creator != f.file.creator
            || spec->second.created != f.file.created)
            throw Mismatch(where(f.place) + f.source + " changed since the script was written"
                           + " (type, creator or creation date): write it again with InstallerScript");
        specs.erase(spec);
    }
    if (!specs.empty())
        throw Mismatch(scriptPath + ": looks for \"" + macRomanToUtf8(specs.begin()->second.path)
                       + "\", which the kit does not hold: write it again with InstallerScript");
}

// A file of the disk, at the root or in a folder.
struct DiskFile {
    MacFile file;
    std::string folder;  // path from the root, such as "Folder:Subfolder"; empty for the root
    bool copied = false; // from a disk image, with the Finder information it had there
};

// A folder of the disk, with its icon and its window when the layout sets them.
struct DiskFolder {
    std::string path; // from the root
    std::int16_t v = 0, h = 0;
    bool placed = false;
    FinderWindow window;
};

// What MakeInstaller writes on the disk and then reads back.
struct DiskContents {
    std::vector<DiskFile> files;
    std::vector<DiskFolder> folders; // each after its parent
    bool placed = false;             // the root window is set
    FinderWindow rootWindow;
    std::vector<std::string> inputs; // host files the disk is made from, besides the kit's sources
};

std::uint16_t get16(const std::vector<std::uint8_t>& b, std::size_t at)
{
    return static_cast<std::uint16_t>(b[at] << 8 | b[at + 1]);
}

std::uint32_t get32(const std::vector<std::uint8_t>& b, std::size_t at)
{
    return std::uint32_t(get16(b, at)) << 16 | get16(b, at + 2);
}

void put32(std::vector<std::uint8_t>& b, std::size_t at, std::uint32_t value)
{
    for (int k = 0; k < 4; ++k)
        b[at + k] = static_cast<std::uint8_t>(value >> (24 - 8 * k));
}

// A UTF-8 .txt document becomes a TeachText document; any other is MacBinary.
MacFile readDocument(const KitDocument& d, const std::vector<std::string>& folders, std::vector<std::string>& inputs)
{
    const std::string path = sourcePath(d.source, d.place, folders);
    inputs.push_back(path);
    MacFile file;
    if (std::filesystem::path(path).extension() == ".txt") {
        const std::vector<std::uint8_t> bytes = readFileBytes(path);
        std::string text;
        try {
            text = utf8ToMacRoman(std::string(bytes.begin(), bytes.end()));
        } catch (const Error& e) {
            throw Error(where(d.place) + d.source + ": " + e.what());
        }
        std::replace(text.begin(), text.end(), '\n', '\r');
        file.data.assign(text.begin(), text.end());
        file.type = kText;
        file.creator = kTtxt;
        struct stat st {};
        const std::time_t when = ::stat(path.c_str(), &st) == 0 ? st.st_mtime : std::time(nullptr);
        file.created = file.modified = static_cast<std::uint32_t>(when + 2082844800); // seconds since 1904
    } else {
        file = readMacBinary(readFileBytes(path));
    }
    file.name = d.name;
    return file;
}

// A window that shows ROWS rows of COLUMNS icons of the grid, opened at
// STEP steps below and to the right of the root window. The rectangle
// leaves room for the Finder's item count bar and its scroll bars.
FinderWindow gridWindow(int rows, int columns, int step)
{
    const int width = 2 * kFirstH + (columns - 1) * kColumnWidth + 32 + 15;
    const int height = kFirstV + (rows - 1) * kRowHeight + 32 + 28 + 20 + 15;
    const int top = std::max(kHighestTop, std::min(kWindowTop + step * kWindowStep, kLowestBottom - height));
    const int left = kWindowLeft + step * kWindowStep;
    return {static_cast<std::int16_t>(top), static_cast<std::int16_t>(left), static_cast<std::int16_t>(top + height),
            static_cast<std::int16_t>(left + width)};
}

// A placed file is marked as initialized, so that the Finder keeps its place:
// the Finder then no longer looks for its bundle, as it does for a new file,
// and would show a blank icon. hasBundle is set here for a file that holds
// a 'BNDL', as the Finder would have set it.
void place(MacFile& f, int row, int column)
{
    f.finderFlags |= kHasBeenInited;
    if (!f.rsrc.empty())
        for (const Resource& r : readResources(f.rsrc))
            if (r.type == kBndl)
                f.finderFlags |= kHasBundle;
    f.locationV = static_cast<std::int16_t>(kFirstV + row * kRowHeight);
    f.locationH = static_cast<std::int16_t>(kFirstH + column * kColumnWidth);
}

// Writes at TEMPORARY the volume of the disk image at PATH, whatever its
// format, for libhfs, and returns the partition that holds it: 0 for a
// raw volume, 1 for the first HFS partition of a partitioned image. A
// MacBinary file gives its data fork; a Disk Copy 4.2 image, its data bytes.
int writeImageVolume(const std::string& path, const std::string& shown, const std::string& temporary)
{
    std::vector<std::uint8_t> bytes = readFileBytes(path);
    try {
        bytes = readMacBinary(bytes).data;
    } catch (const Error&) {
        // not MacBinary: the image itself
    }
    if (bytes.size() >= kDiskCopyHeader && get16(bytes, 82) == kDiskCopyPrivate
        && kDiskCopyHeader + std::uint64_t(get32(bytes, 64)) + get32(bytes, 68) == bytes.size())
        bytes = std::vector<std::uint8_t>(bytes.begin() + kDiskCopyHeader, bytes.begin() + kDiskCopyHeader + get32(bytes, 64));
    int partition = 0;
    if (bytes.size() >= 2 && bytes[0] == 'E' && bytes[1] == 'R')
        partition = 1;
    else if (bytes.size() < 1026 || bytes[1024] != 'B' || bytes[1025] != 'D')
        throw Error(shown + ": not an HFS disk image (raw, Disk Copy 4.2, partitioned, or one of these in MacBinary);"
                            " an archive must be expanded first");
    writeFileBytes(temporary, bytes);
    return partition;
}

// The files and folders in FROM on VOLUME, added to DISK in TO with the
// Finder information they have there.
void copyTree(HfsVolume& volume, const std::string& from, const std::string& to, DiskContents& disk)
{
    for (const FolderEntry& e : volume.list(from)) {
        const std::string source = from.empty() ? e.name : from + ":" + e.name;
        if (!e.folder) {
            disk.files.push_back({volume.readFile(e.name, from), to, true});
            continue;
        }
        const FolderInfo info = volume.folderInfo(source);
        DiskFolder folder;
        folder.path = to + ":" + e.name;
        folder.v = info.v;
        folder.h = info.h;
        folder.placed = info.window.bottom > info.window.top;
        folder.window = info.window;
        disk.folders.push_back(folder);
        copyTree(volume, source, folder.path, disk);
    }
}

// A folder of the kit filled from its image. The files at the root of the
// volume go into the folder, renamed as renamed-files says, the Finder's Desktop
// files left out; its folders go into a subfolder named after the volume,
// in which an installer's script, copied with them, finds its sources.
void fillFolder(const KitDiskFolder& folder, const std::vector<std::string>& sources, DiskContents& disk)
{
    const std::string path = sourcePath(folder.source, folder.place, sources);
    disk.inputs.push_back(path);
    const std::string shown = where(folder.place) + folder.source;
    const std::filesystem::path temporary =
        std::filesystem::temp_directory_path() / ("MakeInstaller-" + std::to_string(::getpid()) + ".img");
    struct Remove {
        std::filesystem::path path;
        ~Remove()
        {
            std::error_code ignored;
            std::filesystem::remove(path, ignored);
        }
    } remove{temporary};
    HfsVolume volume(temporary.string(), false, writeImageVolume(path, shown, temporary.string()));
    const std::string volumeName = volume.name(), inner = folder.name + ":" + volumeName;
    std::set<std::string> renamed;
    bool innerMade = false;
    for (const FolderEntry& e : volume.list()) {
        if (!e.folder) {
            if (kDesktopFiles.count(e.name))
                continue;
            MacFile file = volume.readFile(e.name);
            auto to = folder.rename.find(e.name);
            if (to != folder.rename.end()) {
                file.name = to->second;
                renamed.insert(e.name);
            } else if (folded(e.name) == folded(volumeName)) {
                throw Error(shown + ": \"" + macRomanToUtf8(e.name) + "\" bears the volume's name, which the folder of"
                            " its sources takes: give it another name with renamed-files");
            }
            disk.files.push_back({file, folder.name, true});
            continue;
        }
        if (!innerMade) { // placed by the layout, opening as the volume's root did
            DiskFolder f;
            f.path = inner;
            f.window = volume.folderInfo("").window;
            disk.folders.push_back(f);
            innerMade = true;
        }
        DiskFolder sub;
        const FolderInfo info = volume.folderInfo(e.name);
        sub.path = inner + ":" + e.name;
        sub.v = info.v;
        sub.h = info.h;
        sub.placed = info.window.bottom > info.window.top;
        sub.window = info.window;
        disk.folders.push_back(sub);
        copyTree(volume, e.name, sub.path, disk);
    }
    for (const auto& [from, to] : folder.rename) {
        if (renamed.count(from))
            continue;
        const std::vector<FolderEntry> root = volume.list();
        const bool isFolder = std::any_of(root.begin(), root.end(), [&, &from = from](const FolderEntry& e) {
            return e.folder && folded(e.name) == folded(from);
        });
        throw Error(where(folder.place) + "renamed-files: \"" + macRomanToUtf8(from) + "\" "
                    + (isFolder ? "is a folder of " + folder.source + ": what it holds is looked for by its path,"
                                                                          " by the script copied with it"
                                : "names no file at the root of " + folder.source));
    }
    volume.close();
}

std::string parentOf(const std::string& path)
{
    const std::size_t colon = path.rfind(':');
    return colon == std::string::npos ? "" : path.substr(0, colon);
}

std::string lastName(const std::string& path)
{
    return path.substr(path.rfind(':') + 1);
}

// The files and folders of the disk, laid out as the kit's "disk" key says.
DiskContents diskContents(const Kit& kit, const MacFile& installer, const MacFile& script,
                          const std::vector<SourceFile>& sources, const std::vector<std::string>& folders)
{
    DiskContents disk;
    disk.files = {{installer, ""}, {script, ""}};
    for (const KitDocument& d : kit.disk.documents)
        disk.files.push_back({readDocument(d, folders, disk.inputs), ""});
    for (const SourceFile& s : sources) {
        disk.files.push_back({s.file, kit.disk.packagesFolder});
        disk.files.back().file.name = s.diskName;
    }
    if (!kit.disk.packagesFolder.empty())
        disk.folders.emplace_back().path = kit.disk.packagesFolder;
    for (const KitDiskFolder& f : kit.disk.folders) {
        disk.folders.emplace_back().path = f.name;
        if (!f.source.empty())
            fillFolder(f, folders, disk);
    }

    // Names in each folder are told apart without case. A copied file
    // keeps the place it had; the others are left for the Finder to place.
    std::map<std::string, std::map<std::string, std::string>> names; // folder, folded name, name
    for (DiskFile& f : disk.files) {
        f.file.finderFlags &= f.copied ? ~kIsOnDesk : ~(kHasBeenInited | kIsOnDesk);
        if (!names[f.folder].emplace(folded(f.file.name), f.file.name).second)
            throw Error("two files would be named \"" + macRomanToUtf8(f.file.name) + "\" on the disk: the Installer,"
                        " the script, the documents and the kit's files need different names");
    }
    for (const DiskFolder& f : disk.folders)
        if (!names[parentOf(f.path)].emplace(folded(lastName(f.path)), lastName(f.path)).second)
            throw Error("\"" + macRomanToUtf8(f.path) + "\" would name both a folder and another file or folder");
    if (kit.disk.icons.empty())
        return disk;

    // The root's icons, row by row; each root item must have its place.
    std::set<std::string> placed;
    int columns = 1;
    for (std::size_t row = 0; row < kit.disk.icons.size(); ++row) {
        columns = std::max(columns, static_cast<int>(kit.disk.icons[row].size()));
        for (std::size_t column = 0; column < kit.disk.icons[row].size(); ++column) {
            const std::string& name = kit.disk.icons[row][column];
            if (!placed.insert(folded(name)).second)
                throw Error(where(kit.disk.place) + "icons: \"" + macRomanToUtf8(name) + "\" is placed twice");
            bool found = false;
            for (DiskFile& f : disk.files)
                if (f.folder.empty() && folded(f.file.name) == folded(name)) {
                    place(f.file, static_cast<int>(row), static_cast<int>(column));
                    found = true;
                }
            for (DiskFolder& f : disk.folders)
                if (f.path.find(':') == std::string::npos && folded(f.path) == folded(name)) {
                    f.v = static_cast<std::int16_t>(kFirstV + row * kRowHeight);
                    f.h = static_cast<std::int16_t>(kFirstH + column * kColumnWidth);
                    f.placed = found = true;
                }
            if (!found)
                throw Error(where(kit.disk.place) + "icons: nothing at the root of the disk is named \""
                            + macRomanToUtf8(name) + "\"");
        }
    }
    for (const auto& [key, name] : names[""])
        if (!placed.count(key))
            throw Error(where(kit.disk.place) + "icons: \"" + macRomanToUtf8(name)
                        + "\" lies at the root but has no place in a row");
    disk.placed = true;
    disk.rootWindow = gridWindow(static_cast<int>(kit.disk.icons.size()), columns, 0);

    // The kit's files in rows of three in their folder, in name order.
    std::vector<MacFile*> inFolder;
    for (DiskFile& f : disk.files)
        if (!f.folder.empty() && !f.copied)
            inFolder.push_back(&f.file);
    std::sort(inFolder.begin(), inFolder.end(),
              [](const MacFile* a, const MacFile* b) { return folded(a->name) < folded(b->name); });
    for (std::size_t k = 0; k < inFolder.size(); ++k)
        place(*inFolder[k], static_cast<int>(k / kPerRow), static_cast<int>(k % kPerRow));

    // The first level of a folder filled from an image, in rows of three:
    // the Installer, the script and the Read Me first, then the other files
    // in name order, the folder of the sources last.
    std::map<std::string, std::size_t> filled; // folder, count of its first-level items
    for (const KitDiskFolder& kf : kit.disk.folders) {
        if (kf.source.empty())
            continue;
        struct Item {
            MacFile* file;
            DiskFolder* folder;
        };
        std::vector<Item> items;
        for (DiskFile& f : disk.files)
            if (f.folder == kf.name)
                items.push_back({&f.file, nullptr});
        for (DiskFolder& f : disk.folders)
            if (parentOf(f.path) == kf.name)
                items.push_back({nullptr, &f});
        auto rank = [](const Item& i) {
            const std::string name = i.file ? i.file->name : lastName(i.folder->path);
            const bool script = i.file && (i.file->type == kKajr || i.file->type == kBbkr);
            return std::make_tuple(i.folder != nullptr, name != "Installer", !script, name != "Read Me", folded(name));
        };
        std::sort(items.begin(), items.end(), [&](const Item& a, const Item& b) { return rank(a) < rank(b); });
        for (std::size_t k = 0; k < items.size(); ++k) {
            const int row = static_cast<int>(k / kPerRow), column = static_cast<int>(k % kPerRow);
            if (items[k].file) {
                place(*items[k].file, row, column);
                continue;
            }
            DiskFolder& f = *items[k].folder;
            f.v = static_cast<std::int16_t>(kFirstV + row * kRowHeight);
            f.h = static_cast<std::int16_t>(kFirstH + column * kColumnWidth);
            f.placed = true;
        }
        filled[kf.name] = items.size();
    }

    // Each folder at the root opens in a window sized to what it shows; an
    // empty one, in a window of the root's size. The subfolder of a filled
    // folder opens as the volume's root did, or by the grid.
    int step = 1;
    for (DiskFolder& f : disk.folders) {
        const int count = f.path == kit.disk.packagesFolder ? static_cast<int>(inFolder.size())
                          : filled.count(f.path)          ? static_cast<int>(filled[f.path])
                                                          : 0;
        if (f.path.find(':') != std::string::npos) {
            if (f.placed && f.window.bottom <= f.window.top)
                f.window = gridWindow(static_cast<int>(kit.disk.icons.size()), columns, step++);
            continue;
        }
        f.window = count ? gridWindow((count + kPerRow - 1) / kPerRow, std::min(count, kPerRow), step++)
                         : gridWindow(static_cast<int>(kit.disk.icons.size()), columns, step++);
    }
    return disk;
}

void writeVolume(const std::string& image, std::uint64_t size, const std::string& name, const DiskContents& disk)
{
    HfsVolume::format(image, size, name);
    HfsVolume volume(image, true);
    for (const DiskFolder& f : disk.folders)
        volume.makeFolder(f.path, f.v, f.h, f.placed ? &f.window : nullptr);
    for (const DiskFile& f : disk.files)
        volume.writeFile(f.file, f.folder);
    if (disk.placed)
        volume.setRootWindow(disk.rootWindow);
    volume.close();
    if (disk.placed)
        HfsVolume::setIconViews(image);
}

void verifyVolume(const std::string& image, int partition, const DiskContents& disk)
{
    HfsVolume volume(image, false, partition);
    for (const DiskFile& f : disk.files)
        if (!(volume.readFile(f.file.name, f.folder) == f.file))
            throw Error(image + ": \"" + macRomanToUtf8(f.file.name) + "\" reads back different from what was written");
    volume.close();
}

// The Driver Descriptor Map, the partition map and the driver partition of
// TEMPLATE, then VOLUME in place of its Apple_HFS partition, resized to it
// (Inside Macintosh: Devices, 3-25).
std::vector<std::uint8_t> partitioned(const std::string& templatePath, const std::vector<std::uint8_t>& volume)
{
    const std::vector<std::uint8_t> model = readFileBytes(templatePath);
    if (model.size() < kBlock || model[0] != 'E' || model[1] != 'R')
        throw Error(templatePath + ": no Driver Descriptor Map: not a partitioned disk image");
    std::size_t entry = 0, start = 0;
    for (std::size_t k = 1; k < 64 && (k + 1) * kBlock <= model.size(); ++k) {
        const std::size_t at = k * kBlock;
        if (model[at] != 'P' || model[at + 1] != 'M')
            break;
        if (std::equal(model.begin() + at + 48, model.begin() + at + 58, "Apple_HFS")) { // with its zero byte
            entry = at;
            start = get32(model, at + 8);
            break;
        }
    }
    if (!entry || start * kBlock > model.size())
        throw Error(templatePath + ": no Apple_HFS partition after its driver");
    std::vector<std::uint8_t> disk(model.begin(), model.begin() + start * kBlock);
    const std::uint32_t count = static_cast<std::uint32_t>(volume.size() / kBlock);
    put32(disk, 4, static_cast<std::uint32_t>(start) + count); // sbBlkCount
    put32(disk, entry + 12, count);                              // pmPartBlkCnt
    put32(disk, entry + 80, 0);                                  // pmLgDataStart
    put32(disk, entry + 84, count);                              // pmDataCnt
    disk.insert(disk.end(), volume.begin(), volume.end());
    return disk;
}

int usage()
{
    std::cerr << "usage: MakeInstaller KIT.yaml --installer INSTALLER.bin --script SCRIPT.bin -o DISK.dsk [--size SIZE]\n"
                 "                     [--sources FOLDER]... [--depfile FILE]\n"
                 "       MakeInstaller ... -o DISK.hda --driver-from TEMPLATE.hda\n";
    return 3;
}

} // namespace

int main(int argc, char** argv)
{
    std::map<std::string, std::string> options;
    std::string kitPath;
    std::vector<std::string> folders;
    for (int k = 1; k < argc; ++k) {
        const std::string arg = argv[k];
        if ((arg == "--installer" || arg == "--script" || arg == "-o" || arg == "--size" || arg == "--driver-from"
             || arg == "--depfile")
            && k + 1 < argc)
            options[arg] = argv[++k];
        else if (arg == "--sources" && k + 1 < argc)
            folders.push_back(argv[++k]);
        else if (kitPath.empty() && !arg.empty() && arg[0] != '-')
            kitPath = arg;
        else
            return usage();
    }
    const std::string output = options["-o"];
    const bool hda = std::filesystem::path(output).extension() == ".hda";
    if (kitPath.empty() || options["--installer"].empty() || options["--script"].empty() || output.empty()
        || hda != !options["--driver-from"].empty())
        return usage();

    // Written beside the output, renamed once read back.
    const std::string partial = output + ".partial", volumeImage = hda ? output + ".volume.partial" : partial;
    auto cleanUp = [&] {
        std::error_code ignored;
        std::filesystem::remove(partial, ignored);
        std::filesystem::remove(volumeImage, ignored);
    };
    try {
        const Kit kit = loadKit(kitPath);
        const std::vector<SourceFile> sources = readSources(kit, sourceFolders(kitPath, folders));
        const MacFile installer = readMacBinary(readFileBytes(options["--installer"]));
        if (installer.type != kAppl || installer.creator != kKajr)
            throw Error(options["--installer"] + ": not Apple's Installer 4.x (type 'APPL', creator 'kajr')");
        const MacFile script = readMacBinary(readFileBytes(options["--script"]));
        checkScriptMatches(kit, sources, script, options["--script"]);
        const std::vector<std::string> sourceDirs = sourceFolders(kitPath, folders);
        const DiskContents disk = diskContents(kit, installer, script, sources, sourceDirs);

        const bool fixed = !options["--size"].empty();
        std::uint64_t size = k800K;
        if (fixed) {
            size = parseSize(options["--size"]);
        } else {
            std::uint64_t needed = 0;
            for (const DiskFile& f : disk.files)
                needed += blocks(f.file.data.size()) + blocks(f.file.rsrc.size());
            size = std::max(size, blocks(needed + needed / 8 + 64 * 1024));
        }
        // shortcut: an automatic size grows by a quarter until the files fit,
        // rather than computing the B-trees and bitmap of libhfs.
        for (;;) {
            try {
                writeVolume(volumeImage, size, kit.name, disk);
                break;
            } catch (const VolumeFull& e) {
                if (fixed)
                    throw Error("the files do not fit on a disk of " + options["--size"] + ": " + e.what());
                size = blocks(size + size / 4);
            }
        }
        verifyVolume(volumeImage, 0, disk);
        if (hda) {
            writeFileBytes(partial, partitioned(options["--driver-from"], readFileBytes(volumeImage)));
            verifyVolume(partial, 1, disk);
            std::filesystem::remove(volumeImage);
        }
        std::filesystem::rename(partial, output);
        if (!options["--depfile"].empty()) {
            std::vector<std::string> inputs = {kitPath, options["--installer"], options["--script"]};
            if (hda)
                inputs.push_back(options["--driver-from"]);
            for (const SourceFile& s : sources)
                inputs.push_back(s.path);
            inputs.insert(inputs.end(), disk.inputs.begin(), disk.inputs.end());
            writeDepfile(options["--depfile"], output, inputs);
        }
        std::cout << output << ": \"" << macRomanToUtf8(kit.name) << "\", " << disk.files.size() << " files, "
                  << size / 1024 << "K volume\n";
        return 0;
    } catch (const Mismatch& e) {
        cleanUp();
        std::cerr << e.what() << "\n";
        return 2;
    } catch (const std::exception& e) { // Error, or a file system error
        cleanUp();
        std::cerr << e.what() << "\n";
        return 3;
    }
}
