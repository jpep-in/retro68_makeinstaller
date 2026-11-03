// SPDX-License-Identifier: GPL-3.0-or-later
#include "hfsvolume.h"

#include "error.h"
#include "macroman.h"

#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>

extern "C" {
#include <hfs.h>
}

namespace makeinstaller {

namespace {

// libhfs gives dates as Unix times shifted by the host's time zone, using
// the daylight saving state of today for every date. In UTC the shift is
// zero, so a raw HFS date goes through unchanged.
void useRawDates()
{
    static bool done = false;
    if (!done) {
        setenv("TZ", "UTC0", 1);
        tzset();
        done = true;
    }
}

const std::int64_t kSeconds1904To1970 = 2082844800;

std::time_t unixTime(std::uint32_t hfsDate)
{
    return static_cast<std::time_t>(std::int64_t(hfsDate) - kSeconds1904To1970);
}

std::uint32_t hfsDate(std::time_t unixTime)
{
    return static_cast<std::uint32_t>(std::int64_t(unixTime) + kSeconds1904To1970);
}

Error hfsError(const std::string& what)
{
    return Error(what + ": " + (hfs_error ? hfs_error : std::strerror(errno)));
}

[[noreturn]] void throwWriteError(const std::string& what)
{
    if (errno == ENOSPC)
        throw VolumeFull(what + ": the volume is full");
    throw hfsError(what);
}

void writeFork(hfsfile* f, int fork, const std::vector<std::uint8_t>& bytes, const std::string& what)
{
    if (hfs_setfork(f, fork) == -1)
        throw hfsError(what);
    if (!bytes.empty() && hfs_write(f, bytes.data(), bytes.size()) != bytes.size())
        throwWriteError(what);
}

std::vector<std::uint8_t> readFork(hfsfile* f, int fork, unsigned long size, const std::string& what)
{
    std::vector<std::uint8_t> bytes(size);
    if (hfs_setfork(f, fork) == -1 || (size && hfs_read(f, bytes.data(), size) != size))
        throw hfsError(what);
    return bytes;
}

} // namespace

void HfsVolume::format(const std::string& image, std::uint64_t bytes, const std::string& name)
{
    useRawDates();
    checkHfsName(name, HFS_MAX_VLEN);
    std::ofstream(image, std::ios::binary | std::ios::trunc);
    std::filesystem::resize_file(image, bytes);
    if (hfs_format(image.c_str(), 0, 0, name.c_str(), 0, nullptr) == -1)
        throw hfsError(image);
}

HfsVolume::HfsVolume(const std::string& image, bool writable, int partition)
{
    useRawDates();
    vol_ = hfs_mount(image.c_str(), partition, writable ? HFS_MODE_RDWR : HFS_MODE_RDONLY);
    if (!vol_)
        throw hfsError(image);
}

HfsVolume::~HfsVolume()
{
    if (vol_)
        hfs_umount(vol_);
}

void HfsVolume::close()
{
    hfsvol* vol = vol_;
    vol_ = nullptr;
    if (hfs_umount(vol) == -1)
        throw hfsError("unmount");
}

namespace {

std::string inFolder(const std::string& folder, const std::string& name)
{
    return ":" + (folder.empty() ? "" : folder + ":") + name;
}

} // namespace

void HfsVolume::writeFile(const MacFile& file, const std::string& folder)
{
    checkHfsName(file.name);
    const std::string path = inFolder(folder, file.name);
    const std::string shown = "\"" + macRomanToUtf8(file.name) + "\"";

    // The real type and creator go in with the other attributes below:
    // hfs_create takes them as C strings, which a zero byte would cut.
    hfsfile* f = hfs_create(vol_, path.c_str(), "????", "????");
    if (!f) {
        if (errno == EEXIST)
            throw Error(shown + ": a file of that name (case ignored) is already on the volume");
        throwWriteError(shown);
    }
    try {
        writeFork(f, 0, file.data, shown);
        writeFork(f, 1, file.rsrc, shown);
        if (hfs_close(f) == -1) {
            f = nullptr;
            throwWriteError(shown);
        }
        f = nullptr;

        // Set last: closing the file stamps the modification date.
        hfsdirent ent;
        if (hfs_stat(vol_, path.c_str(), &ent) == -1)
            throw hfsError(shown);
        for (int k = 0; k < 4; ++k) {
            ent.u.file.type[k] = static_cast<char>(file.type >> (24 - 8 * k));
            ent.u.file.creator[k] = static_cast<char>(file.creator >> (24 - 8 * k));
        }
        ent.fdflags = static_cast<short>(file.finderFlags);
        ent.fdlocation.v = file.locationV;
        ent.fdlocation.h = file.locationH;
        ent.crdate = unixTime(file.created);
        ent.mddate = unixTime(file.modified);
        ent.flags = file.locked ? ent.flags | HFS_ISLOCKED : ent.flags & ~HFS_ISLOCKED;
        if (hfs_setattr(vol_, path.c_str(), &ent) == -1)
            throw hfsError(shown);
    } catch (...) {
        if (f)
            hfs_close(f);
        hfs_delete(vol_, path.c_str());
        throw;
    }
}

MacFile HfsVolume::readFile(const std::string& name, const std::string& folder)
{
    const std::string path = inFolder(folder, name);
    const std::string shown = "\"" + macRomanToUtf8(name) + "\"";
    hfsfile* f = hfs_open(vol_, path.c_str());
    if (!f)
        throw hfsError(shown);

    MacFile file;
    hfsdirent ent;
    try {
        if (hfs_fstat(f, &ent) == -1)
            throw hfsError(shown);
        file.data = readFork(f, 0, ent.u.file.dsize, shown);
        file.rsrc = readFork(f, 1, ent.u.file.rsize, shown);
    } catch (...) {
        hfs_close(f);
        throw;
    }
    hfs_close(f);

    file.name = ent.name;
    for (int k = 0; k < 4; ++k) {
        file.type = file.type << 8 | static_cast<unsigned char>(ent.u.file.type[k]);
        file.creator = file.creator << 8 | static_cast<unsigned char>(ent.u.file.creator[k]);
    }
    file.finderFlags = static_cast<std::uint16_t>(ent.fdflags);
    file.locationV = ent.fdlocation.v;
    file.locationH = ent.fdlocation.h;
    file.locked = ent.flags & HFS_ISLOCKED;
    file.created = hfsDate(ent.crdate);
    file.modified = hfsDate(ent.mddate);
    return file;
}

std::string HfsVolume::name()
{
    hfsvolent ent;
    if (hfs_vstat(vol_, &ent) == -1)
        throw hfsError("volume");
    return ent.name;
}

std::vector<FolderEntry> HfsVolume::list(const std::string& folder)
{
    const std::string path = ":" + folder, shown = folder.empty() ? "root folder" : "\"" + macRomanToUtf8(folder) + "\"";
    hfsdir* dir = hfs_opendir(vol_, path.c_str());
    if (!dir)
        throw hfsError(shown);
    std::vector<FolderEntry> entries;
    hfsdirent ent;
    while (hfs_readdir(dir, &ent) == 0)
        entries.push_back({ent.name, (ent.flags & HFS_ISDIR) != 0});
    hfs_closedir(dir);
    return entries;
}

FolderInfo HfsVolume::folderInfo(const std::string& folder)
{
    const std::string path = ":" + folder;
    hfsdirent ent;
    if (hfs_stat(vol_, path.c_str(), &ent) == -1)
        throw hfsError(folder.empty() ? "root folder" : "\"" + macRomanToUtf8(folder) + "\"");
    const auto& r = ent.u.dir.rect;
    return {static_cast<std::uint16_t>(ent.fdflags), ent.fdlocation.v, ent.fdlocation.h, {r.top, r.left, r.bottom, r.right}};
}

void HfsVolume::makeFolder(const std::string& folder, std::int16_t v, std::int16_t h, const FinderWindow* window)
{
    checkHfsName(folder.substr(folder.rfind(':') + 1));
    const std::string path = ":" + folder, shown = "\"" + macRomanToUtf8(folder) + "\"";
    if (hfs_mkdir(vol_, path.c_str()) == -1) {
        if (errno == EEXIST)
            throw Error(shown + ": a file or folder of that name (case ignored) is already on the volume");
        throwWriteError(shown);
    }
    if (!window)
        return;
    hfsdirent ent;
    if (hfs_stat(vol_, path.c_str(), &ent) == -1)
        throw hfsError(shown);
    ent.fdflags = static_cast<short>(ent.fdflags | HFS_FNDR_HASBEENINITED);
    ent.fdlocation.v = v;
    ent.fdlocation.h = h;
    ent.u.dir.rect = {window->top, window->left, window->bottom, window->right};
    if (hfs_setattr(vol_, path.c_str(), &ent) == -1)
        throw hfsError(shown);
}

void HfsVolume::setIconViews(const std::string& image)
{
    // Inside Macintosh: Files, 2-61 to 2-75: master directory block at byte
    // 1024, with the catalog's size and its first three extents; catalog
    // leaf nodes chained from the header node; frView at byte 14 of the
    // DInfo, itself at byte 22 of a folder record.
    constexpr std::uint16_t kByIcon = 0x0100;
    std::vector<std::uint8_t> v = readFileBytes(image);
    auto get16 = [&](std::size_t at) { return static_cast<std::uint32_t>(v.at(at) << 8 | v.at(at + 1)); };
    auto get32 = [&](std::size_t at) { return get16(at) << 16 | get16(at + 2); };
    const std::size_t mdb = 1024;
    const std::uint32_t blockSize = get32(mdb + 0x14);
    const std::size_t first = 512 * get16(mdb + 0x1C);
    std::vector<std::size_t> blocks; // offset in the image of each block of the catalog
    for (int k = 0; k < 3; ++k)
        for (std::uint32_t b = 0; b < get16(mdb + 0x98 + 4 * k); ++b)
            blocks.push_back(first + (get16(mdb + 0x96 + 4 * k) + std::size_t(b)) * blockSize);
    if (blocks.size() * blockSize < get32(mdb + 0x92))
        throw Error(image + ": the catalog goes beyond its first three extents");
    auto at = [&](std::size_t offset) { return blocks.at(offset / blockSize) + offset % blockSize; };
    auto byte = [&](std::size_t offset) -> std::uint8_t& { return v.at(at(offset)); };
    auto word = [&](std::size_t offset) { return static_cast<std::uint32_t>(byte(offset) << 8 | byte(offset + 1)); };
    auto longWord = [&](std::size_t offset) { return word(offset) << 16 | word(offset + 2); };
    const std::uint32_t nodeSize = word(32);
    for (std::uint32_t leaf = longWord(24); leaf;) {
        const std::size_t node = std::size_t(leaf) * nodeSize;
        for (std::uint32_t k = 0, count = word(node + 10); k < count; ++k) {
            const std::size_t key = node + word(node + nodeSize - 2 - 2 * k);
            const std::size_t record = key + 1 + byte(key) + (1 + byte(key)) % 2; // the key, padded to a word
            if (byte(record) == 1 && word(record + 36) == 0) {                   // a folder without a view
                byte(record + 36) = kByIcon >> 8;
                byte(record + 37) = kByIcon & 0xFF;
            }
        }
        leaf = longWord(node);
    }
    writeFileBytes(image, v);
}

void HfsVolume::setRootWindow(const FinderWindow& window)
{
    hfsdirent ent;
    if (hfs_stat(vol_, ":", &ent) == -1)
        throw hfsError("root folder");
    ent.u.dir.rect = {window.top, window.left, window.bottom, window.right};
    if (hfs_setattr(vol_, ":", &ent) == -1)
        throw hfsError("root folder");
}

} // namespace makeinstaller
