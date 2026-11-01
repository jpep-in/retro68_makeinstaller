// SPDX-License-Identifier: GPL-3.0-or-later
// Checks of the common layer and of kit loading. Usage: unit-tests WORK_FOLDER
#include "error.h"
#include "hfsvolume.h"
#include "kit.h"
#include "macbinary.h"
#include "macroman.h"
#include "resourcefork.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>

using namespace makeinstaller;

namespace {

int failures = 0;

void check(bool ok, const std::string& what)
{
    if (!ok) {
        std::cerr << "FAIL " << what << "\n";
        ++failures;
    }
}

void checkThrows(const std::function<void()>& action, const std::string& what)
{
    try {
        action();
        check(false, what + " (no error)");
    } catch (const Error&) {
    }
}

std::vector<std::uint8_t> pattern(std::size_t size, std::uint8_t seed)
{
    std::vector<std::uint8_t> bytes(size);
    for (std::size_t i = 0; i < size; ++i)
        bytes[i] = static_cast<std::uint8_t>(seed + i * 7);
    return bytes;
}

MacFile sample(const std::string& name, std::size_t dataSize, std::size_t rsrcSize)
{
    MacFile f;
    f.name = name;
    f.type = 0x54455854;    // TEXT
    f.creator = 0x74747874; // ttxt
    f.finderFlags = 0x2100;
    f.locationV = -12;
    f.locationH = 300;
    f.created = 2871763200;  // 1995-01-01, raw
    f.modified = 2887315200; // 1995-06-30: a summer date must not move by an hour
    f.data = pattern(dataSize, 1);
    f.rsrc = pattern(rsrcSize, 2);
    return f;
}

void testMacRoman()
{
    check(utf8ToMacRoman("Syst\xC3\xA8me") == "Syst\x8F" "me", "UTF-8 to MacRoman");
    check(macRomanToUtf8("Syst\x8F" "me") == "Syst\xC3\xA8me", "MacRoman to UTF-8");
    std::string all;
    for (int b = 1; b < 256; ++b)
        all += static_cast<char>(b);
    check(utf8ToMacRoman(macRomanToUtf8(all)) == all, "all 255 MacRoman bytes go there and back");
    checkThrows([] { utf8ToMacRoman("\xE6\x97\xA5"); }, "character outside MacRoman");
    checkThrows([] { utf8ToMacRoman("\xC3" "A"); }, "broken UTF-8 sequence");
    checkThrows([] { checkHfsName(std::string(32, 'a')); }, "32-character name");
    checkThrows([] { checkHfsName("a:b"); }, "name with a colon");
    checkHfsName(std::string(31, 'a'));
}

void testMacBinary()
{
    for (std::size_t size : {0, 1, 127, 128, 129, 100000}) {
        MacFile f = sample("Payload", size, size / 2 + 3);
        check(readMacBinary(writeMacBinary(f)) == f, "MacBinary round trip, data fork " + std::to_string(size));
    }
    std::vector<std::uint8_t> good = writeMacBinary(sample("Payload", 10, 10));
    auto bad = [&](std::size_t at, std::uint8_t value) {
        std::vector<std::uint8_t> b = good;
        b[at] = value;
        return b;
    };
    checkThrows([&] { readMacBinary(bad(70, 'x')); }, "header CRC");
    checkThrows([&] { readMacBinary(bad(74, 1)); }, "byte 74");
    checkThrows([&] { readMacBinary(std::vector<std::uint8_t>(good.begin(), good.end() - 200)); }, "truncated file");
}

// A fork holding one resource: header, data, then the map with one type
// and one reference.
std::vector<std::uint8_t> oneResourceFork(std::uint32_t type, std::int16_t id, const std::vector<std::uint8_t>& data)
{
    std::vector<std::uint8_t> fork(16);
    auto put = [&](std::size_t at, std::uint32_t value, int size) {
        if (fork.size() < at + size)
            fork.resize(at + size);
        for (int k = 0; k < size; ++k)
            fork[at + k] = static_cast<std::uint8_t>(value >> (8 * (size - 1 - k)));
    };
    const std::size_t map = 16 + 4 + data.size();
    put(0, 16, 4);
    put(4, map, 4);
    put(16, data.size(), 4);
    fork.insert(fork.end(), data.begin(), data.end());
    put(map + 24, 28, 2);                 // type list, from the map
    put(map + 26, 50, 2);                 // name list
    put(map + 28, 0, 2);                  // one type
    put(map + 30, type, 4);
    put(map + 34, 0, 2);                  // one reference
    put(map + 36, 10, 2);                 // reference list, from the type list
    put(map + 38, static_cast<std::uint16_t>(id), 2);
    put(map + 40, 0xFFFF, 2);             // no name
    put(map + 42, 0, 4);                  // attributes, data at offset 0
    put(map + 46, 0, 4);
    return fork;
}

void testResourceFork()
{
    const std::uint32_t vers = 0x76657273;
    const std::vector<std::uint8_t> data = {0x02, 0x00, 0x80, 0x00, 0x00, 0x00};
    std::vector<std::uint8_t> fork = oneResourceFork(vers, 1, data);
    check(findResource(fork, vers, 1) == data, "resource found");
    check(!findResource(fork, vers, 2) && !findResource(fork, 0x54455854, 1), "other ID or type not found");
    check(!findResource({}, vers, 1), "empty fork holds nothing");
    checkThrows([&] { findResource(std::vector<std::uint8_t>(fork.begin(), fork.end() - 10), vers, 1); },
                "truncated map");
    fork[19] = 0xFF; // data length past the end
    checkThrows([&] { findResource(fork, vers, 1); }, "data past the end");
}

void testHfsVolume(const std::string& work)
{
    std::filesystem::create_directories(work);
    const std::string image = work + "/volume.dsk";
    HfsVolume::format(image, 819200, "Test Kit");

    std::vector<MacFile> files = {
        sample("Empty", 0, 0),
        sample("Data only", 1, 0),
        sample("Resource only", 0, 513),
        sample("Both forks", 100000, 511),
        sample(utf8ToMacRoman("\xC3\x89t\xC3\xA9 \xC3\xA0 l'\xC3\xA9tranger, version longue"), 3, 3),
    };
    files[0].created = 0xA5A5A5A5; // searched for in the image below
    files[0].modified = 0x5A5A5A5A;
    files[1].created = 0;
    files[1].modified = 0xFFFFFFFF;
    files[2].finderFlags = 0xFFFF;
    files[3].locked = true;
    files[3].type = 0;  // zero bytes in an OSType must survive
    files[4].name.resize(31);

    HfsVolume writer(image, true);
    for (const MacFile& f : files)
        writer.writeFile(f);
    checkThrows([&] { writer.writeFile(sample("EMPTY", 1, 1)); }, "name taken, other case");
    bool full = false;
    try {
        writer.writeFile(sample("Too big", 900000, 0));
    } catch (const VolumeFull&) {
        full = true; // MakeInstaller tries a larger volume on this one only
    }
    check(full, "volume full reported as VolumeFull");
    writer.close();

    // Reading back through libhfs undoes any time zone shift of the write,
    // so the raw dates are looked for in the catalog bytes themselves.
    std::vector<std::uint8_t> disk = readFileBytes(image);
    for (std::uint8_t b : {0xA5, 0x5A}) {
        const std::uint8_t date[4] = {b, b, b, b};
        check(std::search(disk.begin(), disk.end(), date, date + 4) != disk.end(), "raw date stored unchanged");
    }

    HfsVolume reader(image, false);
    for (const MacFile& f : files)
        check(reader.readFile(f.name) == f, "HFS round trip of \"" + macRomanToUtf8(f.name) + "\"");
    checkThrows([&] { reader.readFile("Too big"); }, "no partial file after a full volume");
}

// Loads a kit written to the work folder; returns the error text, or "".
std::string kitError(const std::string& work, const std::string& yaml, Kit* kit = nullptr)
{
    const std::string path = work + "/kit.yaml";
    std::ofstream(path) << yaml;
    try {
        Kit loaded = loadKit(path);
        if (kit)
            *kit = loaded;
        return "";
    } catch (const Error& e) {
        return e.what();
    }
}

void checkKitError(const std::string& work, const std::string& yaml, const std::string& expected)
{
    std::string error = kitError(work, yaml);
    check(error.find(work + "/kit.yaml:" + expected) != std::string::npos,
          "kit error \"" + expected + "\", got \"" + error + "\"");
}

void testKit(const std::string& work)
{
    const std::string header = "name: Mon Kit\nmin-system: \"6.0.7\"\npackages:\n";
    Kit kit;
    check(kitError(work,
                   header + "  - name: Mamba\n    restart: true\n    files:\n"
                            "      - { name: Mamba, source: Mamba.bin, folder: extensions, path: \"Mon Dossier:Sous\" }\n"
                            "    remove:\n      - { name: Vieux Mamba, folder: extensions }\n",
                   &kit)
              .empty(),
          "valid kit loads");
    check(kit.packages.size() == 1 && kit.packages[0].restart && kit.packages[0].files[0].path == "Mon Dossier:Sous"
              && kit.packages[0].removals[0].name == "Vieux Mamba" && kit.packages[0].files[0].place.line == 7,
          "kit content and places");

    checkKitError(work, header + "  - name: A\n    files:\n      - { name: A, source: a.bin, folder: extention }\n",
                  "6:43: folder: Failed to match against any enum values");
    checkKitError(work, header + "  - name: A\n    files:\n      - { name: A, folder: extensions }\n",
                  "6:9: Missing required property 'source'");
    checkKitError(work, header + "  - name: A\n    reboot: true\n", "4:5: Object contains a property");
    checkKitError(work, header + "  - name: A\n    restart: yes\n", "5:14: restart: Value type not permitted");
    checkKitError(work, header + "  - name: \"Caf\xC3\xA9 \xE6\x97\xA5\"\n", "4:11: \"Caf");
    checkKitError(work, "name: [Kit\n", "2:1: ");
}

} // namespace

int main(int argc, char** argv)
{
    if (argc != 2) {
        std::cerr << "usage: unit-tests WORK_FOLDER\n";
        return 2;
    }
    try {
        testMacRoman();
        testMacBinary();
        testResourceFork();
        testHfsVolume(argv[1]);
        testKit(argv[1]);
    } catch (const std::exception& e) {
        std::cerr << "FAIL unexpected error: " << e.what() << "\n";
        return 1;
    }
    std::cout << (failures ? "failed" : "all checks passed") << "\n";
    return failures ? 1 : 0;
}
