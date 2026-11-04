// SPDX-License-Identifier: GPL-3.0-or-later
// For each file a package copies, the script holds a source spec, a target
// spec and a file atom that compares versions. For each resource it puts in
// the System file, a resource atom that compares versions through an 'invc',
// and a copy of the rule function checkResource that reads the installed
// resource. Framework 765 gathers facts about the target files and
// resources, then the Easy Install framework (1) and the Custom Install
// framework (766) decide on the package from those facts. The splash
// screens, when the kit has them, are PICT resources.
//
// A desk accessory goes where the System of the target disk wants it: its
// file in the Apple Menu Items folder from System 7 on, its 'DRVR' and the
// resources it owns in the System file before; the Installer does not tell
// them apart by itself. Its package is written twice, once per System, and
// the rules pick one. Its version is read in one of the resources its
// 'DRVR' owns, which follow it into the System file.
#include "script.h"

#include "error.h"
#include "functions.h"
#include "macroman.h"
#include "resource-version.h"
#include "resourcefork.h"
#include "sources.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <map>
#include <memory>
#include <set>
#include <sstream>

namespace makeinstaller {

namespace {

constexpr std::uint32_t code(const char (&text)[5])
{
    return std::uint32_t(std::uint8_t(text[0])) << 24 | std::uint32_t(std::uint8_t(text[1])) << 16
           | std::uint32_t(std::uint8_t(text[2])) << 8 | std::uint8_t(text[3]);
}

constexpr std::uint32_t kVers = code("vers"), kDrvr = code("DRVR");
constexpr int kSystemSpec = 1; // the 'intf' of the System file
constexpr std::uint32_t kSystem7 = 0x07000000; // the first System with an Apple Menu Items folder
// IDs of a desk accessory's resources: ID + index of the desk accessory.
constexpr int kSystem6Package = 1500;   // 'inpk' of its package for System 6, beside 1000 + package index
constexpr int kDeskAccessoryAtom = 3000; // 'inra', and 'invc' with its 'infn'
constexpr int kDeskAccessoryRule = 3500; // 'infn' of checkDeskAccessory; its 'inrf's from here, three each
// IDs of a bundle's resources: ID + index of the bundle.
constexpr int kBundle = 2000;        // 'inpk', and its 'inpc' and 'TEXT'
constexpr int kSystem6Bundle = 2500; // 'inpk' of a bundle with a desk accessory, for System 6
constexpr int kBundleIcon = 1536;    // its icon family; packages' start at 1024
constexpr int kProbe = 4000;         // 'intf' of a file that is only looked for: unless-present, requires

std::string hex(std::uint32_t value)
{
    char text[11];
    std::snprintf(text, sizeof text, "0x%08X", value);
    return text;
}

// A Rez string literal. Bytes outside printable ASCII are written \0xNN, and
// so are the quote, the backslash and '?' (which could start a trigraph):
// the .r file stays plain ASCII, whatever the editor's encoding.
std::string quoted(const std::string& macRoman)
{
    std::string out = "\"";
    for (unsigned char c : macRoman) {
        if (c >= 0x20 && c < 0x7F && c != '"' && c != '\\' && c != '?')
            out += static_cast<char>(c);
        else
            out += "\\0x" + hex(c).substr(8);
    }
    return out + "\"";
}

std::string osType(std::uint32_t value)
{
    std::string text;
    for (int shift = 24; shift >= 0; shift -= 8) {
        unsigned char c = static_cast<unsigned char>(value >> shift);
        if (c < 0x20 || c >= 0x7F || c == '\'' || c == '\\')
            return hex(value);
        text += static_cast<char>(c);
    }
    return "'" + text + "'";
}

// The start of #define names for a file: "k" and the ASCII letters and digits
// of its name, with a number when another file already took it.
std::string identifier(const std::string& macRoman, std::set<std::string>& taken)
{
    std::string base = "k";
    for (unsigned char c : macRoman)
        if (c < 0x80 && std::isalnum(c))
            base += static_cast<char>(c);
    if (base.size() == 1)
        base += "File";
    std::string name = base;
    for (int n = 2; !taken.insert(name).second; ++n)
        name = base + std::to_string(n);
    return name;
}

// Target paths start with ":" for the root of the target disk, or with
// "special-" and the Folder Manager type of a folder of the System Folder.
// The Installer finds that folder under the name the target's System gives
// it (its 'fld#'), and uses the System Folder itself when that System is 6.
std::string targetPath(const KitFile& f)
{
    static const std::map<std::string, std::string> prefixes = {
        {"target-disk", ":"},
        {"system-folder", "special-macs:"},
        {"extensions", "special-extn:"},
        {"control-panels", "special-ctrl:"},
        {"preferences", "special-pref:"},
        {"apple-menu-items", "special-amnu:"},
        {"startup-items", "special-strt:"},
    };
    auto prefix = prefixes.find(f.folder);
    if (prefix == prefixes.end())
        throw Error(where(f.place) + "folder " + f.folder + " is not supported yet (outside profile P1)");
    std::string path = prefix->second + (f.path.empty() ? "" : f.path + ":") + f.name;
    if (path.size() > 255)
        throw Error(where(f.place) + "the target path is longer than 255 bytes");
    return path;
}

// The picture of a PICT file: the file less its 512-byte header. Throws
// Error for a file that holds no version 1 or 2 picture, or one larger than
// the 433 × 220 pixels of the Installer's splash screen.
std::vector<std::uint8_t> splashPicture(const KitPicture& p, const std::vector<std::string>& folders)
{
    std::vector<std::uint8_t> file = readFileBytes(sourcePath(p.source, p.place, folders));
    auto word = [&](std::size_t at) { return static_cast<std::int16_t>(file[at] << 8 | file[at + 1]); };
    // After the header: size, frame (top, left, bottom, right), version opcode.
    const bool version1 = file.size() >= 524 && word(522) == 0x1101;
    const bool version2 = file.size() >= 526 && word(522) == 0x0011 && word(524) == 0x02FF;
    if (!version1 && !version2)
        throw Error(where(p.place) + p.source + ": not a PICT file (a 512-byte header, then a picture)");
    const int height = word(518) - word(514), width = word(520) - word(516);
    if (width <= 0 || height <= 0 || width > 433 || height > 220)
        throw Error(where(p.place) + p.source + ": the picture is " + std::to_string(width) + " × "
                    + std::to_string(height) + " pixels; the Installer shows at most 433 × 220");
    return std::vector<std::uint8_t>(file.begin() + 512, file.end());
}

// The first ID of the resources that a resource owns, or -1 if it can own
// none: types DRVR, WDEF, MDEF, CDEF, PDEF and PACK, IDs 0 to 63, own the 32
// IDs from $C000 + type code * $800 + ID * $20 (Inside Macintosh I-109).
int firstOwnedID(std::uint32_t type, int id)
{
    static const std::uint32_t owners[] = {code("DRVR"), code("WDEF"), code("MDEF"),
                                           code("CDEF"), code("PDEF"), code("PACK")};
    for (int k = 0; k < 6; ++k)
        if (owners[k] == type && id >= 0 && id <= 63)
            return static_cast<std::int16_t>(0xC000 | k << 11 | id << 5);
    return -1;
}

struct Source : SourceFile {
    explicit Source(const SourceFile& f) : SourceFile(f) {}
    std::string prefix; // of its #define names
    std::uint32_t version = 0;
    int id = 0;
};

struct Target {
    const KitFile* file = nullptr;
    std::string path;
    int id = 0;
    const Source* source = nullptr; // none for a removal
    std::string prefix;             // of its assertion names
};

// A resource put in the System file. Its atoms and its copy of
// checkResource bear its ID; its 'inrf's, one per question, follow on.
struct ResourceTarget {
    const KitResource* kit = nullptr;
    const Source* source = nullptr;
    std::size_t package = 0;
    std::uint8_t attributes = 0;
    std::size_t size = 0, ownedSize = 0;
    std::uint32_t version = 0;
    VersionPlace place = VersionPlace::afterDriverName;
    std::string prefix; // of its #define and assertion names
    std::string label;  // in messages: its name, or its type and ID
    int id = 0;
};

// A desk accessory: a file for the Apple Menu Items folder whose source
// holds one 'DRVR', named with a null byte first, as desk accessories are.
// It is alone in its package.
struct DeskAccessory {
    std::size_t target = 0;  // its file, in targets
    std::size_t package = 0;
    DeskAccessoryCheck check;
    std::int16_t driverID = 0;
    std::uint8_t attributes = 0;
    std::size_t size = 0, ownedSize = 0; // of the 'DRVR' and the resources it owns
    std::string prefix;      // of its #define and assertion names
    std::string label;       // in messages: its name without the null byte
    int index = 0;
};

// The 'DRVR' of a desk accessory in FORK, or null when there is none.
// Throws Error when there are several.
const Resource* deskAccessoryDriver(const std::vector<Resource>& fork, const Place& place, const std::string& source)
{
    const Resource* found = nullptr;
    for (const Resource& r : fork) {
        if (r.type != kDrvr || r.name.empty() || r.name[0] != '\0')
            continue;
        if (found)
            throw Error(where(place) + source + " holds several desk accessories; put each in a file of its own");
        found = &r;
    }
    if (found && firstOwnedID(kDrvr, found->id) == -1)
        throw Error(where(place) + source + ": the desk accessory's 'DRVR' " + std::to_string(found->id)
                    + " is outside IDs 0 to 63, so it can own no resource");
    return found;
}

// Where the desk accessory of FORK, whose 'DRVR' is DRIVER, holds its
// version, among the resources the 'DRVR' owns: an owned 'vers', else the
// short version of the file's 'vers' 1 written once as text, as in "v1.4".
// Leaves CHECK.place at none, with a warning, when neither is found.
void locateVersion(const std::vector<Resource>& fork, const Resource& driver, DeskAccessoryCheck& check,
                   const Place& place, const std::string& source, std::vector<std::string>& warnings)
{
    const int first = firstOwnedID(kDrvr, driver.id);
    auto owned = [&](const Resource& r) { return r.id >= first && r.id < first + 32; };
    std::vector<const Resource*> versions;
    for (const Resource& r : fork)
        if (r.type == kVers && owned(r) && r.data.size() >= 4)
            versions.push_back(&r);
    if (versions.size() == 1) {
        const std::vector<std::uint8_t>& d = versions[0]->data;
        check.place = VersionPlace::ownedVers;
        check.ownedType = kVers;
        check.ownedIndex = static_cast<std::int16_t>(versions[0]->id - first);
        check.version = std::uint32_t(d[0]) << 24 | d[1] << 16 | d[2] << 8 | d[3];
    } else if (auto vers = std::find_if(fork.begin(), fork.end(),
                                        [](const Resource& r) { return r.type == kVers && r.id == 1; });
               vers != fork.end() && vers->data.size() >= 7 && vers->data.size() >= 7u + vers->data[6]) {
        // The text of 'vers' 1 must read back as its own number.
        const std::vector<std::uint8_t>& d = vers->data;
        const std::uint32_t number = std::uint32_t(d[0]) << 24 | d[1] << 16 | d[2] << 8 | d[3];
        const std::vector<std::uint8_t> text(d.begin() + 7, d.begin() + 7 + d[6]);
        int found = 0;
        if (textVersion(text.data(), static_cast<long>(text.size())) == number)
            for (const Resource& r : fork) {
                if (!owned(r) || r.type == kVers)
                    continue;
                for (auto at = std::search(r.data.begin(), r.data.end(), text.begin(), text.end()); at != r.data.end();
                     at = std::search(at + 1, r.data.end(), text.begin(), text.end())) {
                    const std::size_t offset = static_cast<std::size_t>(at - r.data.begin());
                    if (offset > 0 && (std::isdigit(r.data[offset - 1]) || r.data[offset - 1] == '.'))
                        continue;
                    if (textVersion(&*at, static_cast<long>(r.data.end() - at)) != number || offset > 0x7FFF)
                        continue;
                    ++found;
                    check.place = VersionPlace::ownedText;
                    check.ownedType = r.type;
                    check.ownedIndex = static_cast<std::int16_t>(r.id - first);
                    check.offset = static_cast<std::int16_t>(offset);
                    check.version = number;
                }
            }
        if (found > 1) {
            check = DeskAccessoryCheck{};
            warnings.push_back(where(place) + source + ": the version " + std::string(text.begin(), text.end())
                               + " is written " + std::to_string(found)
                               + " times in the resources of the desk accessory, and is taken from none:"
                               + " it is installed only where it is absent");
            return;
        }
    }
    if (check.place == VersionPlace::none)
        warnings.push_back(where(place) + source + ": no version found in the resources of the desk accessory"
                           + " (an owned 'vers', or the text of 'vers' 1): it is installed only where it is absent");
    else if (check.version == 0 || check.version == kUnreadableVersion)
        throw Error(where(place) + source + ": the desk accessory's version is " + hex(check.version)
                    + ", which leaves no room to compare");
}

class Writer {
public:
    Writer(const Kit& kit, const std::string& kitPath, const std::vector<std::string>& folders)
        : kit(kit), kitPath(kitPath), folders(folders)
    {
    }

    ScriptSource write()
    {
        std::set<std::string> fileSources, menuSources;
        for (const KitPackage& p : kit.packages)
            for (const KitFile& f : p.files)
                (f.folder == "apple-menu-items" ? menuSources : fileSources)
                    .insert(sourcePath(f.source, f.place, folders));
        for (const SourceFile& f : readSources(kit, folders)) {
            // A desk accessory's version is not its 'vers' 1.
            const bool deskAccessory =
                menuSources.count(f.path) && deskAccessoryDriver(readResources(f.file.rsrc), f.place, f.source);
            addSource(f, fileSources.count(f.path) > 0 || (menuSources.count(f.path) && !deskAccessory));
            out.sourcePaths.push_back(f.path);
        }
        for (std::size_t p = 0; p < kit.packages.size(); ++p) {
            const KitPackage& package = kit.packages[p];
            if (package.files.empty() && package.removals.empty() && package.resources.empty())
                throw Error(where(package.place) + "this package installs nothing");
            for (const KitFile& f : package.files) {
                addTarget(f, sourceByPath.at(sourcePath(f.source, f.place, folders)));
                if (f.folder == "apple-menu-items")
                    addDeskAccessory(targets.size() - 1, p);
            }
            for (const KitFile& f : package.removals)
                addTarget(f, nullptr);
            for (const KitResource& k : package.resources)
                addResource(k, p);
        }

        r << "/* Installer script of the kit \"" << macRomanToUtf8(kit.name) << "\", written by InstallerScript from\n"
          << "   " << kitPath << ". Edit the kit rather than this file. */\n"
          << "#include \"InstallerScriptTypes.r\"\n";
        writeSources();
        if (!resources.empty() || !deskAccessories.empty() || checksSystem())
            resource("intf", kSystemSpec) << "{ format0 { 0, 'zsys', 'MACS', 0, \"special-macs:System\" } };\n";
        for (const KitPackage& package : kit.packages)
            for (const KitFile& f : package.unlessPresent)
                probe(f);
        for (const KitRequirement& q : kit.requirements)
            probe(q.file);
        if (!probes.empty())
            r << "\n/* Files that are only looked for on the target disk. */\n";
        for (const auto& [id, path] : probes)
            resource("intf", id) << "{ format0 { 0, 0, 0, 0, " << quoted(path) << " } };\n";
        std::size_t next = 0;
        for (std::size_t p = 0; p < kit.packages.size(); ++p)
            next = writePackage(static_cast<int>(p), next);
        for (std::size_t b = 0; b < kit.bundles.size(); ++b)
            writeBundle(static_cast<int>(b));
        writeFunctions();
        writeRules();
        writeSplash();
        out.rez = r.str();
        return out;
    }

private:
    const Kit& kit;
    const std::string& kitPath;
    const std::vector<std::string>& folders;
    std::vector<std::unique_ptr<Source>> sources;
    std::map<std::string, const Source*> sourceByPath;
    std::vector<Target> targets;
    std::vector<ResourceTarget> resources;
    std::vector<DeskAccessory> deskAccessories;
    // Per package, its 'inpk' parts and size, as written; for a desk
    // accessory, also those of its package for System 6.
    struct Contents {
        std::string parts, size, system6Parts, system6Size;
        bool restart = false;
    };
    std::vector<Contents> contents;
    std::map<std::string, int> targetLines;
    std::map<int, std::string> probes; // 'intf' ID -> path, of the files only looked for
    std::set<std::string> sourceNames, targetNames;
    int nextRule = 1000, nextAssertion = 1000;
    std::ostringstream r;
    ScriptSource out;

    void addSource(const SourceFile& f, bool installed)
    {
        auto s = std::make_unique<Source>(f);
        if (auto vers = findResource(s->file.rsrc, kVers, 1); vers && vers->size() >= 4)
            s->version = std::uint32_t((*vers)[0]) << 24 | (*vers)[1] << 16 | (*vers)[2] << 8 | (*vers)[3];
        else if (installed)
            out.warnings.push_back(where(f.place) + f.source + " has no 'vers' 1 resource: \""
                                   + macRomanToUtf8(f.diskName) + "\" is installed only where it is absent");
        if (s->version == 0xFFFFFFFF)
            throw Error(where(f.place) + f.source + ": version $FFFFFFFF leaves no room for a newer one");
        s->prefix = identifier(f.diskName, sourceNames);
        s->id = 1000 + static_cast<int>(sources.size());
        sourceByPath[f.path] = s.get();
        sources.push_back(std::move(s));
    }

    void addTarget(const KitFile& f, const Source* source)
    {
        Target t;
        t.file = &f;
        t.path = targetPath(f);
        t.id = 1000 + static_cast<int>(targets.size());
        t.source = source;
        if (source)
            t.prefix = identifier(f.name, targetNames);
        if (auto [first, added] = targetLines.emplace(folded(t.path), f.place.line); !added)
            throw Error(where(f.place) + "\"" + macRomanToUtf8(t.path) + "\" is already installed or removed on line "
                        + std::to_string(first->second));
        targets.push_back(t);
    }

    // The 'intf' of a file that the script only looks for, written once per path.
    int probe(const KitFile& f)
    {
        const std::string path = targetPath(f);
        for (const auto& [id, known] : probes)
            if (folded(known) == folded(path))
                return id;
        const int id = kProbe + static_cast<int>(probes.size());
        probes[id] = path;
        return id;
    }

    // The assertion that file F, only looked for, is on the target disk.
    std::string present(const KitFile& f) { return "kProbe" + std::to_string(probe(f)) + "Present"; }

    // The conditions under which requirement K is not met on the target disk:
    // there is a System, older than its when-system-before bound if it has one,
    // and the file is missing or older.
    std::vector<std::string> requirementMissing(std::size_t k) const
    {
        const KitRequirement& q = kit.requirements[k];
        std::vector<std::string> clauses = {"checkAnyAssertion { { kTargetSystem } }"};
        if (q.beforeSystem)
            clauses.push_back("checkAnyNonAssertion { { kTargetSystemFrom" + hex(q.beforeSystem).substr(2) + " } }");
        clauses.push_back("checkAnyNonAssertion { { kRequirement" + std::to_string(k) + "Met } }");
        return clauses;
    }

    std::vector<std::string> requirementError(std::size_t k) const
    {
        std::vector<std::string> clauses = requirementMissing(k);
        clauses.push_back("reportVolError { " + quoted(kit.requirements[k].message + "\r") + " }");
        return clauses;
    }

    // Makes the file targets[TARGET] a desk accessory when its source holds one.
    void addDeskAccessory(std::size_t target, std::size_t package)
    {
        const Target& t = targets[target];
        const KitFile& f = *t.file;
        const std::vector<Resource> fork = readResources(t.source->file.rsrc);
        const Resource* driver = deskAccessoryDriver(fork, f.place, f.source);
        if (!driver)
            return;
        const KitPackage& p = kit.packages[package];
        if (p.files.size() != 1 || !p.removals.empty() || !p.resources.empty())
            throw Error(where(f.place) + f.source + " is a desk accessory, which goes in a package of its own:"
                        + " it is installed in the System file or in the Apple Menu Items folder, as the System wants");
        DeskAccessory d;
        d.target = target;
        d.package = package;
        locateVersion(fork, *driver, d.check, f.place, f.source, out.warnings);
        d.check.name = driver->name;
        d.check.file = f.name;
        d.driverID = driver->id;
        d.attributes = driver->attributes;
        d.size = driver->data.size();
        const int first = firstOwnedID(kDrvr, driver->id);
        for (const Resource& r : fork)
            if (r.id >= first && r.id < first + 32)
                d.ownedSize += r.data.size();
        d.label = driver->name.substr(1);
        d.prefix = t.prefix + "DA";
        d.index = static_cast<int>(deskAccessories.size());
        deskAccessories.push_back(d);
    }

    // The desk accessory whose file is targets[TARGET], or null.
    const DeskAccessory* deskAccessoryOfTarget(std::size_t target) const
    {
        for (const DeskAccessory& d : deskAccessories)
            if (d.target == target)
                return &d;
        return nullptr;
    }

    // The desk accessory of package INDEX, or null.
    const DeskAccessory* deskAccessoryOfPackage(std::size_t index) const
    {
        for (const DeskAccessory& d : deskAccessories)
            if (d.package == index)
                return &d;
        return nullptr;
    }

    void addResource(const KitResource& k, std::size_t package)
    {
        ResourceTarget t;
        t.kit = &k;
        t.source = sourceByPath.at(sourcePath(k.source, k.place, folders));
        t.package = package;
        t.label = k.name.empty() ? osType(k.type) + " " + std::to_string(k.id) : k.name;
        t.place = k.version == "in-header" ? VersionPlace::inHeader : VersionPlace::afterDriverName;
        for (const ResourceTarget& other : resources)
            if (other.kit->type == k.type && other.kit->id == k.id)
                throw Error(where(k.place) + osType(k.type) + " " + std::to_string(k.id)
                            + " is already installed on line " + std::to_string(other.kit->place.line));
        const std::vector<Resource> fork = readResources(t.source->file.rsrc);
        const Resource* found = nullptr;
        for (const Resource& candidate : fork)
            if (candidate.type == k.type && candidate.id == k.id)
                found = &candidate;
        if (!found)
            throw Error(where(k.place) + k.source + " holds no " + osType(k.type) + " " + std::to_string(k.id));
        if (found->name != k.name)
            throw Error(where(k.place) + k.source + ": " + osType(k.type) + " " + std::to_string(k.id) + " is named \""
                        + macRomanToUtf8(found->name) + "\", not \"" + macRomanToUtf8(k.name) + "\"");
        t.attributes = found->attributes;
        t.size = found->data.size();
        if (const int owned = firstOwnedID(k.type, k.id); owned != -1)
            for (const Resource& candidate : fork)
                if (candidate.id >= owned && candidate.id < owned + 32)
                    t.ownedSize += candidate.data.size();
        t.version = resourceVersion(found->data.data(), static_cast<long>(found->data.size()),
                                    static_cast<short>(t.place));
        if (t.version == kUnreadableVersion)
            throw Error(where(k.place) + k.source + ": the version of " + osType(k.type) + " " + std::to_string(k.id)
                        + " cannot be read " + (t.place == VersionPlace::inHeader ? "in its header" : "after its name"));
        std::string typeText;
        for (int shift = 24; shift >= 0; shift -= 8)
            typeText += static_cast<char>(k.type >> shift);
        t.prefix = identifier(typeText + std::to_string(k.id), targetNames);
        t.id = 2000 + static_cast<int>(resources.size());
        resources.push_back(t);
    }

    void writeSources()
    {
        r << "\n/* Source files, " << (kit.disk.packagesFolder.empty() ? "at the root" : "in the folder \"" + macRomanToUtf8(kit.disk.packagesFolder) + "\"")
          << " of the distribution disk \"" << macRomanToUtf8(kit.name)
          << "\": fork sizes,\n   creation date, and version from their 'vers' 1 resource (0 without one). */\n";
        for (const auto& s : sources)
            r << "#define " << s->prefix << "DataSize " << s->file.data.size() << "\n"
              << "#define " << s->prefix << "RsrcSize " << s->file.rsrc.size() << "\n"
              << "#define " << s->prefix << "Created " << hex(s->file.created) << "\n"
              << "#define " << s->prefix << "Version " << hex(s->version) << "\n";
        if (!resources.empty())
            r << "\n/* Resources for the System file: size, size of the resources it owns,\n"
                 "   and version, read where the kit says. */\n";
        for (const ResourceTarget& t : resources)
            r << "#define " << t.prefix << "Size " << t.size << "\n"
              << "#define " << t.prefix << "OwnedSize " << t.ownedSize << "\n"
              << "#define " << t.prefix << "Version " << hex(t.version) << "\n";
        if (!deskAccessories.empty())
            r << "\n/* Desk accessories: size of the 'DRVR', size of the resources it owns,\n"
                 "   and version, read in one of them (0 when none holds it). */\n";
        for (const DeskAccessory& d : deskAccessories)
            r << "#define " << d.prefix << "Size " << d.size << "\n"
              << "#define " << d.prefix << "OwnedSize " << d.ownedSize << "\n"
              << "#define " << d.prefix << "Version " << hex(d.check.version) << "\n";
        r << "\n";
        for (const auto& s : sources)
            resource("infs", s->id) << "{ " << osType(s->file.type) << ", " << osType(s->file.creator)
              << ", " << s->prefix << "Created, 0, " << quoted(diskPath(kit, *s)) << " };\n";
    }

    // The package's targets are targets[first...]: its copies, then its
    // removals; its resources follow them. Returns the index of the next
    // package's first target.
    std::size_t writePackage(int index, std::size_t first)
    {
        const KitPackage& p = kit.packages[index];
        const std::size_t end = first + p.files.size() + p.removals.size();
        r << "\n/* Package \"" << macRomanToUtf8(p.name) << "\" */\n";
        std::string size, parts;
        auto part = [&](const char* type, int id) {
            parts += std::string(parts.empty() ? "" : "; ") + "'" + type + "', " + std::to_string(id);
        };
        for (std::size_t k = first; k < end; ++k) {
            const Target& t = targets[k];
            const Source* s = t.source;
            resource("intf", t.id) << "{ format0 { 0, " << (s ? osType(s->file.type) : "0") << ", "
              << (s ? osType(s->file.creator) : "0") << ", 0, " << quoted(t.path) << " } };\n";
            if (s) {
                // A desk accessory's version is read by its own 'invc'.
                const DeskAccessory* d = deskAccessoryOfTarget(k);
                const std::string forks = s->prefix + "DataSize + " + s->prefix + "RsrcSize";
                resource("infa", t.id) << "{ format1 {\n"
                  << "    deleteWhenRemoving | deleteWhenInstalling | copy | useVersProcToCompare | leaveAloneIfNewer\n"
                  << "        | rsrcFork | dataFork,\n"
                  << "    " << forks << ", 0, " << t.id << ",\n"
                  << "    { " << s->id << ", " << s->prefix << "DataSize, " << s->prefix << "RsrcSize },\n"
                  << "    " << (d ? d->prefix : s->prefix) << "Version, " << (d ? kDeskAccessoryAtom + d->index : 0)
                  << ", 0, " << quoted(t.file->name) << " } };\n";
                size += (size.empty() ? "" : " + ") + forks;
            } else {
                resource("infa", t.id) << "{ format1 {\n"
                  << "    deleteWhenRemoving | deleteWhenInstalling | rsrcFork | dataFork, 0, 0, " << t.id << ", { },\n"
                  << "    0, 0, 0, " << quoted(t.file->name) << " } };\n";
            }
            part("infa", t.id);
        }
        for (const ResourceTarget& t : resources) {
            if (t.package != static_cast<std::size_t>(index))
                continue;
            const KitResource& k = *t.kit;
            const std::string type = osType(k.type), sizes = t.prefix + "Size + " + t.prefix + "OwnedSize";
            if (k.byName) {
                // As Apple's scripts delete by name: one empty source piece.
                resource("inra", t.id + 1000) << "{ format1 {\n"
                  << "    deleteWhenInstalling | tgtRequired | ignoreProtection | nameMustMatch, 0, " << kSystemSpec
                  << ", " << type << ", 0, 0, " << quoted(k.name) << ",\n"
                  << "    { 0, '    ', 0, 0, \"\" }, 0, 0, 0, " << quoted(k.name) << " } };\n";
                part("inra", t.id + 1000);
            }
            // The Installer 4.0.3 finds a script damaged when nameMustMatch asks for no name.
            resource("inra", t.id) << "{ format1 {\n"
              << "    copy | leaveAloneIfNewer | tgtRequired | byID" << (k.name.empty() ? "" : " | nameMustMatch")
              << ",\n"
              << "    " << sizes << ", " << kSystemSpec << ", " << type << ", " << k.id << ", 0x"
              << hex(t.attributes).substr(8) << ", " << quoted(k.name) << ",\n"
              << "    { " << t.source->id << ", " << type << ", " << k.id << ", " << t.prefix << "Size, " << quoted(k.name)
              << " },\n"
              << "    " << t.prefix << "Version, " << static_cast<int>(t.place) << ", 0, " << quoted(t.label) << " } };\n";
            part("inra", t.id);
            size += (size.empty() ? "" : " + ") + sizes;
        }
        // A package that changes the System asks for a restart when that System is the active one.
        const bool restart = p.restart || std::any_of(resources.begin(), resources.end(), [&](const ResourceTarget& t) {
                                 return t.package == static_cast<std::size_t>(index);
                             });
        const bool about = !p.about.text.empty();
        resource("inpk", 1000 + index) << "{\n"
          << "    showsOnCustom" << (restart ? "" : " | dontForceRestart") << ", " << (about ? 1000 + index : 0) << ", "
          << (size.empty() ? "0" : size) << ",\n    " << quoted(p.name) << ", { " << parts << " } };\n";
        contents.push_back({parts, size.empty() ? "0" : size, "", "", restart});
        if (const DeskAccessory* d = deskAccessoryOfPackage(index))
            writeSystem6Package(*d, about);
        if (about) {
            // Without a version in the kit, the window shows the one the
            // package installs: its first file's 'vers' 1, or else its
            // first resource's.
            // A version in binary rather than BCD, such as Apple's Ethernet
            // shell 127.2 ($7F), would show wrong: left out.
            auto bcd = [](std::uint32_t v) {
                return (v >> 28 & 0xF) <= 9 && (v >> 24 & 0xF) <= 9 && (v >> 20 & 0xF) <= 9 && (v >> 16 & 0xF) <= 9;
            };
            KitAbout shown = p.about;
            if (!shown.version && !p.files.empty() && targets[first].source && bcd(targets[first].source->version))
                shown.version = targets[first].source->version;
            for (const ResourceTarget& t : resources)
                if (!shown.version && t.package == static_cast<std::size_t>(index) && bcd(t.version))
                    shown.version = t.version;
            writeAbout(shown, 1000 + index, 1024 + index);
        }
        return end;
    }

    // A bundle: the parts of its packages in one package, listed in Custom
    // Install. With a desk accessory, written twice, as that package is.
    void writeBundle(int index)
    {
        const KitBundle& b = kit.bundles[index];
        r << "\n/* Bundle \"" << macRomanToUtf8(b.name) << "\" */\n";
        const bool about = !b.about.text.empty();
        auto write = [&](int id, bool system6) {
            std::string parts, size;
            bool restart = system6;
            for (std::size_t p : b.packages) {
                const Contents& c = contents[p];
                const bool variant = system6 && deskAccessoryOfPackage(p);
                parts += (parts.empty() ? "" : "; ") + (variant ? c.system6Parts : c.parts);
                size += (size.empty() ? "" : " + ") + (variant ? c.system6Size : c.size);
                restart = restart || c.restart;
            }
            resource("inpk", id) << "{\n"
              << "    showsOnCustom" << (restart ? "" : " | dontForceRestart") << ", " << (about ? kBundle + index : 0)
              << ", " << size << ",\n    " << quoted(b.name) << ", { " << parts << " } };\n";
        };
        write(kBundle + index, false);
        if (bundleHasDeskAccessory(index))
            write(kSystem6Bundle + index, true);
        if (about)
            writeAbout(b.about, kBundle + index, kBundleIcon + index);
    }

    bool bundleHasDeskAccessory(int index) const
    {
        const KitBundle& b = kit.bundles[index];
        return std::any_of(b.packages.begin(), b.packages.end(), [&](std::size_t p) { return deskAccessoryOfPackage(p); });
    }

    // The package of desk accessory D for a System before 7: its 'DRVR',
    // found by name, goes in the System file, with the resources it owns.
    // The Installer gives it a free ID and renumbers those resources
    // (Installer 4.0.3 Technical Guide, "Installing Desk Accessories"); it
    // first deletes the desk accessory of that name, owned resources too.
    void writeSystem6Package(const DeskAccessory& d, bool about)
    {
        const int index = static_cast<int>(d.package), atom = kDeskAccessoryAtom + d.index;
        const std::string sizes = d.prefix + "Size + " + d.prefix + "OwnedSize";
        const Source* s = targets[d.target].source;
        resource("inra", atom) << "{ format1 {\n"
          << "    deleteWhenInstalling | copy | leaveAloneIfNewer | tgtRequired,\n"
          << "    " << sizes << ", " << kSystemSpec << ", 'DRVR', 0, 0x" << hex(d.attributes).substr(8) << ", "
          << quoted(d.check.name) << ",\n"
          << "    { " << s->id << ", 'DRVR', " << d.driverID << ", " << d.prefix << "Size, " << quoted(d.check.name)
          << " },\n"
          << "    " << d.prefix << "Version, " << atom << ", 0, " << quoted(d.label) << " } };\n";
        resource("inpk", kSystem6Package + index) << "{\n"
          << "    showsOnCustom, " << (about ? 1000 + index : 0) << ", " << sizes << ",\n    "
          << quoted(kit.packages[index].name) << ", { 'inra', " << atom << " } };\n";
        contents[index].system6Parts = "'inra', " + std::to_string(atom);
        contents[index].system6Size = sizes;
    }

    // An information window: its 'inpc' and the 'TEXT' it names, both of ID
    // ID, and the icon family copied from the kit's source, if any, at ICON.
    // The Installer looks for icons of ID 1024 or more.
    void writeAbout(const KitAbout& a, int id, int iconID)
    {
        const int icon = a.iconSource.empty() ? 0 : iconID;
        resource("inpc", id) << "{ format1 { " << hex(a.date) << ", " << hex(a.version) << ", " << a.memory << ", "
          << icon << ", " << id << " } };\n";
        out.resources.push_back({code("TEXT"), id});
        r << "data 'TEXT' (" << id << ") {\n";
        for (std::size_t line = 0; line < a.text.size(); line += 64)
            r << "    " << quoted(a.text.substr(line, 64)) << "\n";
        r << "};\n";
        if (!icon)
            return;
        const std::string path = sourcePath(a.iconSource, a.iconPlace, folders);
        std::vector<Resource> fork;
        try {
            fork = readResources(readMacBinary(readFileBytes(path)).rsrc);
        } catch (const Error& e) {
            throw Error(where(a.iconPlace) + a.iconSource + ": " + e.what());
        }
        static const char kIconTypes[4][5] = {"ICN#", "icl4", "icl8", "ICON"};
        bool found = false;
        for (const Resource& res : fork)
            for (const auto& type : kIconTypes)
                if (res.type == code(type) && res.id == a.iconID) {
                    hexResource(type, icon, "", res.data, std::string("icon, ") + type);
                    found = true;
                }
        if (!found)
            throw Error(where(a.iconPlace) + a.iconSource + " holds no 'ICN#', 'icl4', 'icl8' or 'ICON' "
                        + std::to_string(a.iconID));
        if (std::find(out.sourcePaths.begin(), out.sourcePaths.end(), path) == out.sourcePaths.end())
            out.sourcePaths.push_back(path);
    }

    // Starts a resource, and keeps it for the check that Rez kept them all.
    std::ostream& resource(const char (&type)[5], int id)
    {
        out.resources.push_back({code(type), id});
        return r << "resource '" << type << "' (" << id << ") ";
    }

    // A resource in hexadecimal, named NAME unless it is empty; COMMENT is
    // plain ASCII.
    void hexResource(const char (&type)[5], int id, const std::string& name, const std::vector<std::uint8_t>& bytes,
                     const std::string& comment)
    {
        out.resources.push_back({code(type), id});
        r << "data '" << type << "' (" << id << (name.empty() ? "" : ", " + quoted(name)) << ") { /* " << comment
          << " */\n";
        char byte[3];
        for (std::size_t line = 0; line < bytes.size(); line += 32) {
            r << "    $\"";
            for (std::size_t k = line; k < bytes.size() && k < line + 32; ++k) {
                std::snprintf(byte, sizeof byte, "%02X", bytes[k]);
                r << (k > line && k % 2 == 0 ? " " : "") << byte;
            }
            r << "\"\n";
        }
        r << "};\n";
    }

    // The 'invc' functions that the resource atoms name, and a copy of
    // checkResource per resource with its 'inrf's, one per question.
    void writeFunctions()
    {
        writeDeskAccessoryFunctions();
        if (resources.empty())
            return;
        r << "\n/* Code resources, compiled by Retro68 from functions/ of retro68_makeinstaller.\n"
             "   'invc' 1 reads the version after a driver's name, 'invc' 2 at offset 8\n"
             "   of a code resource header; the 'inrf's ask checkResource about one\n"
             "   resource of the System: 1 its ID holds another, 2 its version cannot be\n"
             "   read, 3 it is newer, 4 it is up to date. */\n";
        for (VersionPlace place : {VersionPlace::afterDriverName, VersionPlace::inHeader}) {
            const int id = static_cast<int>(place);
            if (std::none_of(resources.begin(), resources.end(),
                             [&](const ResourceTarget& t) { return t.place == place; }))
                continue;
            const bool driver = place == VersionPlace::afterDriverName;
            const Code& function = driver ? kDriverVersionCode : kHeaderVersionCode;
            hexResource("infn", id, "", std::vector<std::uint8_t>(function.bytes, function.bytes + function.size),
                        driver ? "driverVersion" : "headerVersion");
            resource("invc", id) << "{ 'infn', " << id << ", 0, "
              << (driver ? "\"Version after a driver's name\"" : "\"Version in a code resource header\"") << " };\n";
        }
        for (const ResourceTarget& t : resources) {
            ResourceCheck check;
            check.type = t.kit->type;
            check.id = t.kit->id;
            check.place = t.place;
            check.byName = t.kit->byName;
            check.version = t.version;
            check.name = t.kit->name;
            hexResource("infn", t.id, "", checkResourceCode(check), "checkResource, " + t.prefix.substr(1));
            for (int question = 1; question <= 4; ++question)
                resource("inrf", questionID(t, question)) << "{ 'infn', " << t.id << ", " << question << ", 0, "
                  << quoted(t.label) << " };\n";
        }
    }

    // Per desk accessory, a copy of deskAccessoryVersion, the 'invc' of its
    // two atoms, and a copy of checkDeskAccessory with its 'inrf's.
    void writeDeskAccessoryFunctions()
    {
        if (deskAccessories.empty())
            return;
        r << "\n/* Code resources of the desk accessories, compiled by Retro68 from functions/\n"
             "   of retro68_makeinstaller. deskAccessoryVersion reads the version of a\n"
             "   desk accessory in the target file, the System or its own; the 'inrf's ask\n"
             "   checkDeskAccessory, which looks where the target's System wants it: 1 its\n"
             "   version cannot be read, 2 it is newer, 3 it is up to date. */\n";
        for (const DeskAccessory& d : deskAccessories) {
            const int atom = kDeskAccessoryAtom + d.index, rule = kDeskAccessoryRule + d.index;
            hexResource("infn", atom, "", deskAccessoryCode(kDeskAccessoryVersionCode, d.check),
                        "deskAccessoryVersion, " + d.prefix.substr(1));
            resource("invc", atom) << "{ 'infn', " << atom << ", 0, " << quoted("Version of " + d.label) << " };\n";
            hexResource("infn", rule, "", deskAccessoryCode(kCheckDeskAccessoryCode, d.check),
                        "checkDeskAccessory, " + d.prefix.substr(1));
            for (int question = 1; question <= 3; ++question)
                resource("inrf", deskAccessoryQuestionID(d, question))
                    << "{ 'infn', " << rule << ", " << question << ", 0, " << quoted(d.label) << " };\n";
        }
    }

    static int deskAccessoryQuestionID(const DeskAccessory& d, int question)
    {
        return kDeskAccessoryRule + 3 * d.index + question - 1;
    }

    // The Installer shows the PICT named "Splash Screen", ID above 1024, when
    // it opens, or the one named "Color Splash Screen" on a screen of 16
    // colors or more (Installer 4.0.3 Technical Guide, "Adding a Splash Screen").
    void writeSplash()
    {
        if (kit.splash.source.empty())
            return;
        r << "\n/* Splash screen. */\n";
        hexResource("PICT", 1025, "Splash Screen", splashPicture(kit.splash, folders), "black and white");
        out.sourcePaths.push_back(sourcePath(kit.splash.source, kit.splash.place, folders));
        if (kit.colorSplash.source.empty())
            return;
        hexResource("PICT", 1026, "Color Splash Screen", splashPicture(kit.colorSplash, folders), "color");
        out.sourcePaths.push_back(sourcePath(kit.colorSplash.source, kit.colorSplash.place, folders));
    }

    static int questionID(const ResourceTarget& t, int question)
    {
        return 2000 + 4 * (t.id - 2000) + question - 1;
    }

    // One rule; its clauses, one per line, end with commas but the last.
    int rule(const std::vector<std::string>& clauses)
    {
        const int id = nextRule++;
        resource("inrl", id) << "{ 0, {\n";
        for (std::size_t k = 0; k < clauses.size(); ++k)
            r << "    " << clauses[k] << (k + 1 < clauses.size() ? ",\n" : "\n");
        r << "} };\n";
        return id;
    }

    std::string text(const std::string& macRoman, const Place& place)
    {
        if (macRoman.size() > 254)
            throw Error(where(place) + "text longer than 254 bytes for the Installer's screen");
        return "addUserDescription { " + quoted(macRoman + "\r") + " }";
    }

    // A package that puts a file in the System Folder, or a resource in the
    // System, needs a System on the target disk: without one, the Installer
    // would make a System Folder of its own, which nothing starts up from.
    bool needsSystem(std::size_t index) const
    {
        const KitPackage& p = kit.packages[index];
        return std::any_of(p.files.begin(), p.files.end(), [](const KitFile& f) { return f.folder != "target-disk"; })
               || std::any_of(resources.begin(), resources.end(),
                              [&](const ResourceTarget& t) { return t.package == index; });
    }

    // Whether the script needs the fact that the target disk has a System.
    bool checksSystem() const
    {
        if (kit.minSystemVersion || !kit.requirements.empty())
            return true;
        for (std::size_t p = 0; p < kit.packages.size(); ++p)
            if (needsSystem(p))
                return true;
        return false;
    }

    // The two conditions under which the System of the target disk is too
    // old for the kit: there is one, and it is not min-system or later.
    static std::vector<std::string> systemTooOld()
    {
        return {"checkAnyAssertion { { kTargetSystem } }", "checkAnyNonAssertion { { kTargetSystemFits } }"};
    }

    // reportVolError shows its text in the Installer's message area and dims
    // the Install button, in the Easy or Custom framework that runs it.
    std::vector<std::string> systemError() const
    {
        std::vector<std::string> clauses = systemTooOld();
        clauses.push_back("reportVolError { "
                          + quoted("The selected disk named '^0' has a System earlier than " + kit.minSystem
                                 + ". This software cannot be installed on this disk. Please click Switch Disk to choose"
                                   " a different disk.\r")
                          + " }");
        return clauses;
    }

    // "A", "A and B", "A, B and C": the names of packages P.
    std::string names(const std::vector<std::size_t>& p) const
    {
        std::string text;
        for (std::size_t k = 0; k < p.size(); ++k)
            text += (k == 0 ? "" : k + 1 == p.size() ? " and " : ", ") + kit.packages[p[k]].name;
        return text;
    }

    static std::string list(const std::vector<int>& ids)
    {
        std::string text;
        for (int id : ids)
            text += (text.empty() ? "" : "; ") + std::to_string(id);
        return "{ " + text + " }";
    }

    void framework(int id, const std::string& pick, const std::vector<std::vector<int>>& sets)
    {
        resource("infr", id) << "{ {";
        for (std::size_t k = 0; k < sets.size(); ++k)
            r << (k ? ";" : "") << "\n    " << pick << ", " << list(sets[k]);
        r << "\n} };\n";
    }

    void writeRules()
    {
        r << "\n/* Facts about each copied file on the target disk (framework 765, run\n"
             "   first). checkFileRsrcForkExists comes before every clause that reads the\n"
             "   resource fork: without it, the Installer gives a file that has none an\n"
             "   empty one. Newer means strictly newer than the source. */\n";
        std::vector<int> global;
        if (checksSystem()) {
            // The System of the target disk, if there is one, and for
            // min-system whether it is that version or later.
            const std::string system = std::to_string(kSystemSpec), guard = "checkFileRsrcForkExists { " + system + " }";
            r << "#define kTargetSystem " << nextAssertion++ << "\n";
            global.push_back(rule({guard, "addAssertion { { kTargetSystem } }"}));
            if (kit.minSystemVersion) {
                r << "#define kTargetSystemFits " << nextAssertion++ << "\n";
                global.push_back(rule({guard, "checkFileVersion { " + system + ", " + hex(kit.minSystemVersion) + " }",
                                       "addAssertion { { kTargetSystemFits } }"}));
            }
            // Where desk accessories go: the Apple Menu Items folder from System 7 on.
            if (!deskAccessories.empty()) {
                r << "#define kTargetSystem7 " << nextAssertion++ << "\n";
                global.push_back(rule({guard, "checkFileVersion { " + system + ", " + hex(kSystem7) + " }",
                                       "addAssertion { { kTargetSystem7 } }"}));
            }
            // The System bounds of the requirements, once each.
            std::set<std::uint32_t> bounds;
            for (const KitRequirement& q : kit.requirements)
                if (q.beforeSystem && bounds.insert(q.beforeSystem).second) {
                    const std::string fact = "kTargetSystemFrom" + hex(q.beforeSystem).substr(2);
                    r << "#define " << fact << " " << nextAssertion++ << "\n";
                    global.push_back(rule({guard, "checkFileVersion { " + system + ", " + hex(q.beforeSystem) + " }",
                                           "addAssertion { { " + fact + " } }"}));
                }
        }
        // Files only looked for: present, and for a requirement, at its version or later.
        for (const auto& [id, path] : probes) {
            const std::string spec = std::to_string(id), fact = "kProbe" + spec + "Present";
            r << "#define " << fact << " " << nextAssertion++ << "\n";
            global.push_back(rule({"checkFileDataForkExists { " + spec + " }", "addAssertion { { " + fact + " } }"}));
            global.push_back(rule({"checkFileRsrcForkExists { " + spec + " }", "addAssertion { { " + fact + " } }"}));
        }
        for (std::size_t k = 0; k < kit.requirements.size(); ++k) {
            const std::string spec = std::to_string(probe(kit.requirements[k].file)),
                              fact = "kRequirement" + std::to_string(k) + "Met";
            r << "#define " << fact << " " << nextAssertion++ << "\n";
            global.push_back(rule({"checkFileRsrcForkExists { " + spec + " }",
                                   "checkFileVersion { " + spec + ", " + hex(kit.requirements[k].version) + " }",
                                   "addAssertion { { " + fact + " } }"}));
        }
        for (std::size_t k = 0; k < targets.size(); ++k) {
            const Target& t = targets[k];
            if (!t.source || deskAccessoryOfTarget(k))
                continue;
            const std::string spec = std::to_string(t.id), version = t.source->prefix + "Version";
            for (const char* fact : {"HasVers", "Present", "Newer", "UpToDate", "NoVers"})
                r << "#define " << t.prefix << fact << " " << nextAssertion++ << "\n";
            const std::string guard = "checkFileRsrcForkExists { " + spec + " }";
            auto assert = [&](const char* fact) { return "addAssertion { { " + t.prefix + fact + " } }"; };
            global.push_back(rule({guard, "checkFileContainsRsrcByID { " + spec + ", 'vers', 1 }", assert("HasVers")}));
            global.push_back(rule({"checkFileDataForkExists { " + spec + " }", assert("Present")}));
            global.push_back(rule({guard, assert("Present")}));
            global.push_back(rule({guard, "checkFileVersion { " + spec + ", " + version + " + 1 }", assert("Newer")}));
            global.push_back(rule({guard, "checkFileVersion { " + spec + ", " + version + " }", assert("UpToDate")}));
            global.push_back(rule({"checkAnyAssertion { { " + t.prefix + "Present } }",
                                   "checkAnyNonAssertion { { " + t.prefix + "HasVers } }", assert("NoVers")}));
        }
        if (!resources.empty())
            r << "\n/* Facts about each resource in the System file of the target disk, from\n"
                 "   checkResource, which reads that file without the Resource Manager. */\n";
        for (const ResourceTarget& t : resources) {
            static const char* const facts[] = {"Taken", "Unreadable", "Newer", "UpToDate"};
            for (int question = 1; question <= 4; ++question) {
                r << "#define " << t.prefix << facts[question - 1] << " " << nextAssertion++ << "\n";
                global.push_back(rule({"checkRuleFunction { " + std::to_string(questionID(t, question)) + " }",
                                       "addAssertion { { " + t.prefix + facts[question - 1] + " } }"}));
            }
        }
        if (!deskAccessories.empty())
            r << "\n/* Facts about each desk accessory on the target disk, from\n"
                 "   checkDeskAccessory, which reads it without the Resource Manager. */\n";
        for (const DeskAccessory& d : deskAccessories) {
            static const char* const facts[] = {"Unreadable", "Newer", "UpToDate"};
            for (int question = 1; question <= 3; ++question) {
                r << "#define " << d.prefix << facts[question - 1] << " " << nextAssertion++ << "\n";
                global.push_back(rule({"checkRuleFunction { " + std::to_string(deskAccessoryQuestionID(d, question)) + " }",
                                       "addAssertion { { " + d.prefix + facts[question - 1] + " } }"}));
            }
        }
        if (!global.empty())
            framework(765, "pickAll", {global});

        r << "\n/* Easy Install (framework 1): a set per package, whose first rule that\n"
             "   holds decides. A package is left out if it goes in the System Folder\n"
             "   of a disk that has none, if a file leaves it out, if one of its files\n"
             "   is there without a version, if one of its resources is unreadable, if\n"
             "   another resource holds its ID, if all are up to date (silently), or if\n"
             "   a resource replaced by name is newer. The packages that one cause\n"
             "   leaves out share one message, after the packages' lines; when every\n"
             "   package needs a System, a disk without one gets the volume error.\n"
             "   A desk accessory's package is the one for System 7 on a target with\n"
             "   System 7 or later, else the one for System 6. With an\n"
             "   easy-install-bundle, only its packages, after its easy-install-text. */\n";
        std::vector<std::vector<int>> easy;
        // A System too old for the kit, or a requirement not met: its message alone, and no package.
        if (kit.minSystemVersion)
            easy.push_back({rule(systemError())});
        for (std::size_t k = 0; k < kit.requirements.size(); ++k)
            easy.push_back({rule(requirementError(k))});
        const KitBundle* easyBundle = kit.easyInstall < 0 ? nullptr : &kit.bundles[kit.easyInstall];
        std::vector<std::size_t> easyPackages;
        for (std::size_t p = 0; p < kit.packages.size(); ++p)
            if (!easyBundle || std::find(easyBundle->packages.begin(), easyBundle->packages.end(), p)
                                   != easyBundle->packages.end())
                easyPackages.push_back(p);

        // The Installer puts the disk's name for "^0" in reportVolError only,
        // not in addUserDescription: the lines say "the selected disk".
        // One message per cause, after the lines of the packages: for the
        // packages that need a System, then for those that each file leaves
        // out. Each package is left out silently.
        std::vector<std::vector<std::string>> notes; // the clauses of each message's rule
        std::vector<std::size_t> needing;
        for (std::size_t p : easyPackages)
            if (needsSystem(p))
                needing.push_back(p);
        const bool allNeedSystem = !easyPackages.empty() && needing.size() == easyPackages.size();
        if (allNeedSystem)
            easy.push_back({rule({"checkAnyNonAssertion { { kTargetSystem } }",
                                  "reportVolError { " + quoted("The selected disk named '^0' has no installed System. This software cannot be "
                                                               "installed on this disk. Please click Switch Disk to choose "
                                                               "a different disk.\r") + " }"})});
        else if (!needing.empty())
            notes.push_back({"checkAnyNonAssertion { { kTargetSystem } }",
                             text("The selected disk has no installed System: " + names(needing) + " cannot be installed.",
                                  kit.packages[needing.front()].place)});
        std::map<std::string, std::vector<std::size_t>> leftOutBy; // assertion of a file, packages
        std::map<std::string, std::string> fileLabel;
        for (std::size_t p : easyPackages)
            for (const KitFile& f : kit.packages[p].unlessPresent) {
                leftOutBy[present(f)].push_back(p);
                std::string& label = fileLabel[present(f)];
                if (label.empty() || !f.label.empty())
                    label = f.label.empty() ? f.name : f.label;
            }
        for (const auto& [assertion, packages] : leftOutBy)
            notes.push_back({"checkAnyAssertion { { " + assertion + " } }",
                             text("The selected disk has " + fileLabel[assertion] + ": " + names(packages)
                                      + (packages.size() == 1 ? " is" : " are") + " not installed.",
                                  kit.packages[packages.front()].place)});

        if (easyBundle && !easyBundle->description.empty())
            easy.push_back({rule({text(easyBundle->description, easyBundle->place)})});
        std::size_t first = 0;
        for (std::size_t p = 0; p < kit.packages.size(); ++p) {
            const KitPackage& package = kit.packages[p];
            const std::size_t end = first + package.files.size();
            if (easyBundle && std::find(easyBundle->packages.begin(), easyBundle->packages.end(), p)
                                  == easyBundle->packages.end()) {
                first = end + package.removals.size();
                continue;
            }
            std::vector<int> set;
            if (kit.minSystemVersion)
                set.push_back(rule(systemTooOld()));
            for (std::size_t k = 0; k < kit.requirements.size(); ++k)
                set.push_back(rule(requirementMissing(k)));
            // Left out silently: the cause's message comes after the packages.
            if (needsSystem(p))
                set.push_back(rule({"checkAnyNonAssertion { { kTargetSystem } }"}));
            for (const KitFile& f : package.unlessPresent)
                set.push_back(rule({"checkAnyAssertion { { " + present(f) + " } }"}));
            std::vector<std::string> upToDate, newerByName;
            for (std::size_t k = first; k < end; ++k) {
                const Target& t = targets[k];
                if (const DeskAccessory* d = deskAccessoryOfTarget(k)) {
                    set.push_back(rule({"checkAnyAssertion { { " + d->prefix + "Unreadable } }",
                                        text("The version of " + d->label + " on the selected disk cannot be determined. "
                                                 + package.name + " is not replaced.",
                                             package.place)}));
                    upToDate.push_back("checkAnyAssertion { { " + d->prefix + "UpToDate } }");
                    continue;
                }
                set.push_back(rule({"checkAnyAssertion { { " + t.prefix + "NoVers } }",
                                    text("The version of " + t.file->name + " on the selected disk cannot be determined. " + package.name
                                             + " is not replaced.",
                                         package.place)}));
                upToDate.push_back("checkAnyAssertion { { " + t.prefix + "UpToDate } }");
            }
            for (const ResourceTarget& t : resources) {
                if (t.package != p)
                    continue;
                set.push_back(rule({"checkAnyAssertion { { " + t.prefix + "Taken } }",
                                    text("The System on the selected disk already uses " + osType(t.kit->type) + " "
                                             + std::to_string(t.kit->id) + ". " + package.name + " cannot be installed.",
                                         package.place)}));
                set.push_back(rule({"checkAnyAssertion { { " + t.prefix + "Unreadable } }",
                                    text("The version of " + t.label + " in the System cannot be determined. " + package.name
                                             + " is not replaced.",
                                         package.place)}));
                if (t.kit->byName)
                    newerByName.push_back("checkAnyAssertion { { " + t.prefix + "Newer } }");
                upToDate.push_back("checkAnyAssertion { { " + t.prefix + "UpToDate } }");
            }
            // Already installed: left out silently, as Apple's scripts do.
            if (!upToDate.empty())
                set.push_back(rule(upToDate));
            // The removal by name would take a newer resource away, while the
            // atoms keep the other newer ones: the package is left out, silently.
            for (const std::string& clause : newerByName)
                set.push_back(rule({clause}));
            // An empty description adds no line.
            std::vector<std::string> line;
            if (package.listed)
                line.push_back(text(package.description.empty() ? package.name : package.description, package.place));
            auto adding = [&](int id) {
                std::vector<std::string> clauses = line;
                clauses.push_back("addPackages { { " + std::to_string(id) + " } }");
                return clauses;
            };
            if (deskAccessoryOfPackage(p)) {
                std::vector<std::string> clauses = adding(1000 + static_cast<int>(p));
                clauses.insert(clauses.begin(), "checkAnyAssertion { { kTargetSystem7 } }");
                set.push_back(rule(clauses));
            }
            set.push_back(rule(adding((deskAccessoryOfPackage(p) ? kSystem6Package : 1000) + static_cast<int>(p))));
            easy.push_back(set);
            first = end + package.removals.size();
        }
        // Each message, unless a System too old or a requirement stops everything.
        for (const std::vector<std::string>& note : notes) {
            std::vector<int> set;
            if (kit.minSystemVersion)
                set.push_back(rule(systemTooOld()));
            for (std::size_t k = 0; k < kit.requirements.size(); ++k)
                set.push_back(rule(requirementMissing(k)));
            set.push_back(rule(note));
            easy.push_back(set);
        }
        framework(1, "pickFirst", easy);

        r << "\n/* Custom Install (framework 766): a package is listed unless one of its\n"
             "   files is newer on the target disk, or there without a version, or one\n"
             "   of its resources is newer, unreadable, or its ID holds another, or it\n"
             "   goes in the System Folder of a disk that has none. For a desk accessory,\n"
             "   one of its two packages, as the target's System wants. A bundle comes\n"
             "   first, listed unless one of its packages would not be. */\n";
        std::vector<int> custom;
        if (kit.minSystemVersion)
            custom.push_back(rule(systemError()));
        for (std::size_t k = 0; k < kit.requirements.size(); ++k)
            custom.push_back(rule(requirementError(k)));
        // Each package's conditions, but the one on the target's System 7.
        std::vector<std::vector<std::string>> conditions;
        first = 0;
        for (std::size_t p = 0; p < kit.packages.size(); ++p) {
            const KitPackage& package = kit.packages[p];
            std::vector<std::string> clauses;
            if (needsSystem(p))
                clauses.push_back("checkAnyAssertion { { kTargetSystem } }");
            for (std::size_t k = first; k < first + package.files.size(); ++k) {
                if (const DeskAccessory* d = deskAccessoryOfTarget(k)) {
                    for (const char* fact : {"Newer", "Unreadable"})
                        clauses.push_back("checkAnyNonAssertion { { " + d->prefix + fact + " } }");
                    continue;
                }
                clauses.push_back("checkAnyNonAssertion { { " + targets[k].prefix + "Newer } }");
                clauses.push_back("checkAnyNonAssertion { { " + targets[k].prefix + "NoVers } }");
            }
            for (const ResourceTarget& t : resources)
                if (t.package == p)
                    for (const char* fact : {"Newer", "Unreadable", "Taken"})
                        clauses.push_back("checkAnyNonAssertion { { " + t.prefix + fact + " } }");
            for (const KitFile& f : package.unlessPresent)
                clauses.push_back("checkAnyNonAssertion { { " + present(f) + " } }");
            conditions.push_back(clauses);
            first += package.files.size() + package.removals.size();
        }
        // Lists package ID under CLAUSES; with a desk accessory, ID or its
        // variant for System 6, as the target's System wants.
        auto list = [&](std::vector<std::string> clauses, int id, int system6) {
            if (system6) {
                std::vector<std::string> before7 = clauses;
                clauses.push_back("checkAnyAssertion { { kTargetSystem7 } }");
                before7.push_back("checkAnyNonAssertion { { kTargetSystem7 } }");
                before7.push_back("addCustomItems { { " + std::to_string(system6) + " } }");
                custom.push_back(rule(before7));
            }
            clauses.push_back("addCustomItems { { " + std::to_string(id) + " } }");
            custom.push_back(rule(clauses));
        };
        for (std::size_t b = 0; b < kit.bundles.size(); ++b) {
            std::vector<std::string> clauses;
            for (std::size_t p : kit.bundles[b].packages)
                for (const std::string& clause : conditions[p])
                    if (std::find(clauses.begin(), clauses.end(), clause) == clauses.end())
                        clauses.push_back(clause);
            list(clauses, kBundle + static_cast<int>(b),
                 bundleHasDeskAccessory(static_cast<int>(b)) ? kSystem6Bundle + static_cast<int>(b) : 0);
        }
        for (std::size_t p = 0; p < kit.packages.size(); ++p)
            list(conditions[p], 1000 + static_cast<int>(p),
                 deskAccessoryOfPackage(p) ? kSystem6Package + static_cast<int>(p) : 0);
        framework(766, "pickAll", {custom});
    }
};

} // namespace

ScriptSource writeScriptSource(const Kit& kit, const std::string& kitPath, const std::vector<std::string>& folders)
{
    return Writer(kit, kitPath, folders).write();
}

} // namespace makeinstaller
