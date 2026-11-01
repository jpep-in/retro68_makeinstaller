// SPDX-License-Identifier: GPL-3.0-or-later
// MakeInstaller KIT.yaml --installer INSTALLER.bin --script SCRIPT.bin -o DISK.dsk [--size SIZE] [--sources FOLDER]...
// MakeInstaller ... -o DISK.hda --driver-from TEMPLATE.hda
// Builds the distribution disk of a kit: an HFS volume named after the
// kit, holding at its root Apple's Installer, the script that
// InstallerScript wrote for the kit, and the kit's source files, looked for
// as InstallerScript does (--sources FOLDER, or beside the kit). A .hda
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
#include <filesystem>
#include <iostream>
#include <map>
#include <set>

using namespace makeinstaller;

namespace {

constexpr std::uint32_t kAppl = 0x4150504C, kKajr = 0x6B616A72; // 'APPL', 'kajr'
constexpr std::uint64_t k800K = 819200, kBlock = 512;

// Finder flags that a Finder sets on its own copy: on a new disk the Finder
// must find the files uninitialized, to read their bundle and place them.
constexpr std::uint16_t kHasBeenInited = 0x0100, kIsOnDesk = 0x0001;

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
        const std::string path = kit.name + ":" + f.diskName;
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

// The files of the disk, as they are written and then read back.
std::vector<MacFile> diskFiles(const MacFile& installer, const MacFile& script, const std::vector<SourceFile>& sources)
{
    std::vector<MacFile> files = {installer, script};
    for (const SourceFile& s : sources) {
        files.push_back(s.file);
        files.back().name = s.diskName;
    }
    std::set<std::string> names;
    for (MacFile& f : files) {
        f.finderFlags &= ~(kHasBeenInited | kIsOnDesk);
        if (!names.insert(folded(f.name)).second)
            throw Error("two files would be named \"" + macRomanToUtf8(f.name)
                        + "\" on the disk: the Installer, the script and the kit's files need different names");
    }
    return files;
}

void writeVolume(const std::string& image, std::uint64_t size, const std::string& name,
                 const std::vector<MacFile>& files)
{
    HfsVolume::format(image, size, name);
    HfsVolume volume(image, true);
    for (const MacFile& f : files)
        volume.writeFile(f);
    volume.close();
}

void verifyVolume(const std::string& image, int partition, const std::vector<MacFile>& files)
{
    HfsVolume volume(image, false, partition);
    for (const MacFile& f : files)
        if (!(volume.readFile(f.name) == f))
            throw Error(image + ": \"" + macRomanToUtf8(f.name) + "\" reads back different from what was written");
    volume.close();
}

std::uint32_t get32(const std::vector<std::uint8_t>& b, std::size_t at)
{
    return std::uint32_t(b[at]) << 24 | std::uint32_t(b[at + 1]) << 16 | std::uint32_t(b[at + 2]) << 8 | b[at + 3];
}

void put32(std::vector<std::uint8_t>& b, std::size_t at, std::uint32_t value)
{
    for (int k = 0; k < 4; ++k)
        b[at + k] = static_cast<std::uint8_t>(value >> (24 - 8 * k));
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
                 "                     [--sources FOLDER]...\n"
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
        if ((arg == "--installer" || arg == "--script" || arg == "-o" || arg == "--size" || arg == "--driver-from")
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
        const std::vector<MacFile> files = diskFiles(installer, script, sources);

        const bool fixed = !options["--size"].empty();
        std::uint64_t size = k800K;
        if (fixed) {
            size = parseSize(options["--size"]);
        } else {
            std::uint64_t needed = 0;
            for (const MacFile& f : files)
                needed += blocks(f.data.size()) + blocks(f.rsrc.size());
            size = std::max(size, blocks(needed + needed / 8 + 64 * 1024));
        }
        // shortcut: an automatic size grows by a quarter until the files fit,
        // rather than computing the B-trees and bitmap of libhfs.
        for (;;) {
            try {
                writeVolume(volumeImage, size, kit.name, files);
                break;
            } catch (const VolumeFull& e) {
                if (fixed)
                    throw Error("the files do not fit on a disk of " + options["--size"] + ": " + e.what());
                size = blocks(size + size / 4);
            }
        }
        verifyVolume(volumeImage, 0, files);
        if (hda) {
            writeFileBytes(partial, partitioned(options["--driver-from"], readFileBytes(volumeImage)));
            verifyVolume(partial, 1, files);
            std::filesystem::remove(volumeImage);
        }
        std::filesystem::rename(partial, output);
        std::cout << output << ": \"" << macRomanToUtf8(kit.name) << "\", " << files.size() << " files, "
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
