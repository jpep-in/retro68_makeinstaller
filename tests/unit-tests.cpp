// SPDX-License-Identifier: GPL-3.0-or-later
// Checks of the common layer and of kit loading. Usage: unit-tests WORK_FOLDER
#include "error.h"
#include "functions.h"
#include "hfsvolume.h"
#include "kit.h"
#include "macbinary.h"
#include "macroman.h"
#include "resource-version.h"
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

// A fork holding RESOURCES: header, data, then the map, with the types in
// the order they first appear, their references and the names.
std::vector<std::uint8_t> forkOf(const std::vector<Resource>& resources)
{
    std::vector<std::uint8_t> fork(16);
    auto put = [&](std::size_t at, std::uint32_t value, int size) {
        if (fork.size() < at + size)
            fork.resize(at + size);
        for (int k = 0; k < size; ++k)
            fork[at + k] = static_cast<std::uint8_t>(value >> (8 * (size - 1 - k)));
    };
    std::vector<std::uint32_t> types;
    std::vector<std::size_t> dataAt; // from the start of the data
    for (const Resource& r : resources) {
        if (std::find(types.begin(), types.end(), r.type) == types.end())
            types.push_back(r.type);
        dataAt.push_back(fork.size() - 16);
        put(fork.size(), r.data.size(), 4);
        fork.insert(fork.end(), r.data.begin(), r.data.end());
    }
    const std::size_t map = fork.size(), typeList = map + 28;
    std::size_t ref = typeList + 2 + 8 * types.size();
    std::string names;
    put(0, 16, 4);
    put(4, map, 4);
    put(map + 24, 28, 2);
    put(typeList, static_cast<std::uint32_t>(types.size() - 1), 2); // count minus one: $FFFF for none
    for (std::size_t t = 0; t < types.size(); ++t) {
        const std::size_t first = ref;
        for (std::size_t k = 0; k < resources.size(); ++k) {
            const Resource& r = resources[k];
            if (r.type != types[t])
                continue;
            put(ref, static_cast<std::uint16_t>(r.id), 2);
            put(ref + 2, r.name.empty() ? 0xFFFF : names.size(), 2);
            if (!r.name.empty())
                names += static_cast<char>(r.name.size()) + r.name;
            put(ref + 4, std::uint32_t(r.attributes) << 24 | dataAt[k], 4);
            put(ref + 8, 0, 4);
            ref += 12;
        }
        put(typeList + 2 + 8 * t, types[t], 4);
        put(typeList + 6 + 8 * t, (ref - first) / 12 - 1, 2);
        put(typeList + 8 + 8 * t, first - typeList, 2);
    }
    put(map + 26, ref - map, 2);
    fork.insert(fork.end(), names.begin(), names.end());
    return fork;
}

void testResourceFork()
{
    const std::uint32_t vers = 0x76657273;
    const std::vector<std::uint8_t> data = {0x02, 0x00, 0x80, 0x00, 0x00, 0x00};
    std::vector<std::uint8_t> fork = forkOf({{vers, 1, data, ""}});
    check(findResource(fork, vers, 1) == data, "resource found");
    const std::vector<Resource> named = readResources(forkOf({{vers, 1, data, ""}, {vers, 2, {}, "Second", 0x50}}));
    check(named.size() == 2 && named[0].name.empty() && named[1].name == "Second" && named[1].attributes == 0x50
              && named[1].data.empty(),
          "names and attributes read");
    check(!findResource(fork, vers, 2) && !findResource(fork, 0x54455854, 1), "other ID or type not found");
    check(!findResource({}, vers, 1), "empty fork holds nothing");
    checkThrows([&] { findResource(std::vector<std::uint8_t>(fork.begin(), fork.end() - 10), vers, 1); },
                "truncated map");
    fork[19] = 0xFF; // data length past the end
    checkThrows([&] { findResource(fork, vers, 1); }, "data past the end");
}

// A fork, read through the callback of findForkResource.
short readVector(void* context, long position, void* buffer, long count)
{
    const auto& fork = *static_cast<const std::vector<std::uint8_t>*>(context);
    if (position < 0 || count < 0 || fork.size() < static_cast<std::size_t>(position + count))
        return 1;
    std::copy(fork.begin() + position, fork.begin() + position + count, static_cast<std::uint8_t*>(buffer));
    return 0;
}

// The code that the version functions and checkResource run on the
// Macintosh (functions/resource-version.h), here on the host.
void testResourceVersion()
{
    auto version = [](const std::vector<std::uint8_t>& data, short where) {
        return resourceVersion(data.data(), static_cast<long>(data.size()), where);
    };
    auto driver = [](const std::string& name, std::vector<std::uint8_t> after) {
        std::vector<std::uint8_t> d(18);
        d.push_back(static_cast<std::uint8_t>(name.size()));
        d.insert(d.end(), name.begin(), name.end());
        d.insert(d.end(), after.begin(), after.end());
        return d;
    };
    check(version(driver(".MItst", {0, 2, 0, 0x80, 0}), kVersionAfterDriverName) == 0x02008000,
          "version after an even-length driver name, past the pad byte");
    check(version(driver(".MPP", {0x20, 0x3A, 0x14, 0x80, 0}), kVersionAfterDriverName) == 0x3A148000,
          "version after a driver name of four characters");
    check(version(driver(".ENET", {1, 0x22, 0x80, 0}), kVersionAfterDriverName) == 0x01228000,
          "version right after an odd-length driver name");
    check(version(driver(".ENET", {1, 0x22, 0x80}), kVersionAfterDriverName) == kUnreadableVersion,
          "driver too short for its version");
    check(version(std::vector<std::uint8_t>(18), kVersionAfterDriverName) == kUnreadableVersion,
          "driver without a name");
    const std::vector<std::uint8_t> header = {0x60, 0x06, 0, 0, 0, 0, 0, 8, 1, 0x50, 0x80, 0, 0x4E, 0x75};
    check(version(header, kVersionInHeader) == 0x01508000, "version in a code resource header");
    std::vector<std::uint8_t> other = header;
    other[7] = 10;
    check(version(other, kVersionInHeader) == kUnreadableVersion, "header whose word at offset 6 is not 8");
    check(version({header.begin(), header.begin() + 11}, kVersionInHeader) == kUnreadableVersion,
          "header too short for its version");
    check(version(header, 0) == kUnreadableVersion, "unknown place");

    const std::uint32_t drvr = 0x44525652, str = 0x53545220;
    std::vector<std::uint8_t> fork = forkOf({{drvr, 62, driver(".MItst", {0, 2, 0, 0x80, 0}), ".MItst", 0x50},
                                             {str, -14400, {5, 'o', 'w', 'n', 'e', 'd'}, "owned"},
                                             {drvr, 63, {1, 2, 3}, ".Other"}});
    const unsigned char other63[] = {6, '.', 'O', 't', 'h', 'e', 'r'}, absent[] = {4, '.', 'N', 'o', 'n'};
    ForkResource found;
    check(findForkResource(readVector, &fork, drvr, 62, nullptr, &found) == 1 && found.id == 62
              && std::string(found.name + 1, found.name + 1 + found.name[0]) == ".MItst" && found.dataSize == 30
              && fork[found.dataPosition + 26] == 2,
          "resource of the fork found by ID");
    check(findForkResource(readVector, &fork, drvr, 0, other63, &found) == 1 && found.id == 63 && found.dataSize == 3,
          "resource of the fork found by name");
    check(findForkResource(readVector, &fork, drvr, 64, nullptr, &found) == 0
              && findForkResource(readVector, &fork, drvr, 0, absent, &found) == 0
              && findForkResource(readVector, &fork, 0x494E4954, 62, nullptr, &found) == 0,
          "other ID, name or type not found");
    std::vector<std::uint8_t> empty = forkOf({});
    check(findForkResource(readVector, &empty, drvr, 62, nullptr, &found) == 0, "empty fork holds nothing");
    std::vector<std::uint8_t> truncated(fork.begin(), fork.end() - 20);
    check(findForkResource(readVector, &truncated, drvr, 0, other63, &found) == -1, "truncated fork");

    ResourceCheck c;
    c.type = drvr;
    c.id = 62;
    c.place = VersionPlace::afterDriverName;
    c.byName = true;
    c.version = 0x02008000;
    c.name = ".MItst";
    std::vector<std::uint8_t> code = checkResourceCode(c);
    std::optional<ResourceCheck> back = readResourceCheck(code);
    check(back && back->type == c.type && back->id == 62 && back->place == c.place && back->byName
              && back->version == c.version && back->name == c.name,
          "parameter block of checkResource written and read back");
    code[code.size() / 4] ^= 1;
    check(!readResourceCheck(code), "changed code is not checkResource");
    check(!readResourceCheck({kDriverVersionCode.bytes, kDriverVersionCode.bytes + kDriverVersionCode.size}),
          "driverVersion is not checkResource");

    // A desk accessory's version, written as text in a resource its 'DRVR' owns.
    auto text = [](const std::string& s) {
        return textVersion(reinterpret_cast<const unsigned char*>(s.data()), static_cast<long>(s.size()));
    };
    check(text("1.4\rDesk") == 0x01408000 && text("1.4") == 0x01408000, "version 1.4 in text");
    check(text("12.3.4 ") == 0x12348000 && text("7.0b12,") == 0x07006012 && text("1.0d3") == 0x01002003
              && text("2.1a1") == 0x02104001,
          "two-digit major, fix, development, alpha and beta stages in text");
    check(text("1.10") == kUnreadableVersion && text("1.4.1.2") == kUnreadableVersion
              && text("123.4") == kUnreadableVersion && text("v1.4") == kUnreadableVersion
              && text("1.") == kUnreadableVersion && text("") == kUnreadableVersion,
          "text that 'vers' cannot hold, or that is not a version, is unreadable");
    const unsigned char vers[] = {7, 0, 0x80, 0};
    check(ownedVersion(vers, 4, kVersionOwnedVers) == 0x07008000 && ownedVersion(vers, 3, kVersionOwnedVers) == kUnreadableVersion
              && ownedVersion(vers, 4, 0) == kUnreadableVersion,
          "version of an owned 'vers'");
    check(firstDriverOwnedID(12) == -16000 && firstDriverOwnedID(22) == -15680 && firstDriverOwnedID(64) == 0
              && firstDriverOwnedID(-1) == 0,
          "IDs owned by a 'DRVR'");

    DeskAccessoryCheck da;
    da.version = 0x01408000;
    da.ownedType = 0x64617374; // 'dast'
    da.ownedIndex = 0;
    da.offset = 2;
    da.place = VersionPlace::ownedText;
    da.name = std::string("\0Wi-Fi", 6);
    da.file = "Wi-Fi";
    for (const Code* function : {&kDeskAccessoryVersionCode, &kCheckDeskAccessoryCode}) {
        std::vector<std::uint8_t> daCode = deskAccessoryCode(*function, da);
        std::optional<DeskAccessoryCheck> daBack = readDeskAccessoryCheck(*function, daCode);
        check(daBack && *daBack == da, "parameter block of a desk accessory function written and read back");
        daCode[daCode.size() / 4] ^= 1;
        check(!readDeskAccessoryCheck(*function, daCode), "changed code is not the desk accessory function");
    }
    check(!readDeskAccessoryCheck(kCheckDeskAccessoryCode, deskAccessoryCode(kDeskAccessoryVersionCode, da)),
          "deskAccessoryVersion is not checkDeskAccessory");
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
                   header + "  - name: Mon Extension\n    restart: true\n    files:\n"
                            "      - { name: Mon Extension, source: MonExtension.bin, folder: extensions, subfolder: \"Mon Dossier:Sous\" }\n"
                            "    remove:\n      - { name: Ancienne Extension, folder: extensions }\n",
                   &kit)
              .empty(),
          "valid kit loads");
    check(kit.packages.size() == 1 && kit.packages[0].restart && kit.packages[0].files[0].path == "Mon Dossier:Sous"
              && kit.packages[0].removals[0].name == "Ancienne Extension" && kit.packages[0].files[0].place.line == 7,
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
        testResourceVersion();
        testHfsVolume(argv[1]);
        testKit(argv[1]);
    } catch (const std::exception& e) {
        std::cerr << "FAIL unexpected error: " << e.what() << "\n";
        return 1;
    }
    std::cout << (failures ? "failed" : "all checks passed") << "\n";
    return failures ? 1 : 0;
}
