// SPDX-License-Identifier: GPL-3.0-or-later
// The script is parsed into what the checks need: the references of each
// resource, the flags and versions of file and resource atoms, the clauses
// of rules, the code of the functions. Only the resource types and clauses
// of profiles P1 and P2, desk accessories, the splash screens and the
// package comments are known; anything else is refused as outside the
// profile.
#include "check.h"

#include "error.h"
#include "functions.h"

#include <algorithm>
#include <cstdio>
#include <iterator>
#include <map>
#include <set>

namespace makeinstaller {

namespace {

constexpr std::uint32_t osType(const char (&text)[5])
{
    return std::uint32_t(std::uint8_t(text[0])) << 24 | std::uint32_t(std::uint8_t(text[1])) << 16
           | std::uint32_t(std::uint8_t(text[2])) << 8 | std::uint8_t(text[3]);
}

constexpr std::uint32_t kInfs = osType("infs"), kIntf = osType("intf"), kInfa = osType("infa"),
                        kInpk = osType("inpk"), kIcmt = osType("icmt"), kInrl = osType("inrl"),
                        kInfr = osType("infr"), kInra = osType("inra"), kInvc = osType("invc"),
                        kInrf = osType("inrf"), kInfn = osType("infn"), kPict = osType("PICT"),
                        kInpc = osType("inpc"), kText = osType("TEXT");
// The icon family of a package comment.
constexpr std::uint32_t kIconTypes[] = {osType("ICN#"), osType("icl4"), osType("icl8"), osType("ICON")};

constexpr std::uint16_t kShowsOnCustom = 0x8000;
constexpr std::uint16_t kCopy = 0x2000, kUseVersProcToCompare = 0x0080, kLeaveAloneIfNewer = 0x0080;

// Clause keys of the Installer 4.0.3 Technical Guide that profiles P1 and P2 use.
enum Key : std::int16_t {
    kCheckFileDataForkExists = 3,
    kCheckFileRsrcForkExists = 4,
    kCheckFileContainsRsrcByID = 5,
    kCheckFileVersion = 7,
    kCheckAnyAssertion = 12,
    kAddUserDescription = 14,
    kAddPackages = 15,
    kAddAssertion = 16,
    kReportVolError = 17,
    kAddCustomItems = 22,
    kCheckAnyNonAssertion = 24,
    kCheckRuleFunction = 26,
};

std::string name(std::uint32_t type, int id)
{
    std::string text = "'";
    for (int shift = 24; shift >= 0; shift -= 8)
        text += static_cast<char>(type >> shift);
    return text + "' " + std::to_string(id);
}

std::string version(std::uint32_t value)
{
    char text[10];
    std::snprintf(text, sizeof text, "$%08X", value);
    return text;
}

// Big-endian fields read in order: running past the end of the resource,
// or leaving bytes unread, means that it is malformed.
class Fields {
public:
    explicit Fields(const Resource& r) : r(r) {}

    std::uint32_t get(int size)
    {
        skip(size);
        std::uint32_t value = 0;
        for (std::size_t k = at - size; k < at; ++k)
            value = value << 8 | r.data[k];
        return value;
    }

    std::int16_t id() { return static_cast<std::int16_t>(get(2)); }

    std::vector<std::int16_t> ids()
    {
        std::vector<std::int16_t> list(get(2));
        for (std::int16_t& i : list)
            i = id();
        return list;
    }

    // A Pascal string padded to an even length.
    std::string string()
    {
        const std::size_t length = get(1), start = at;
        skip(length % 2 ? length : length + 1);
        return std::string(r.data.begin() + start, r.data.begin() + start + length);
    }

    void skip(std::size_t n)
    {
        if (r.data.size() - at < n)
            fail("too short for its fields");
        at += n;
    }

    void end()
    {
        if (at != r.data.size())
            fail("bytes left after its fields");
    }

    [[noreturn]] void fail(const std::string& why) const { throw Error(name(r.type, r.id) + ": " + why); }

private:
    const Resource& r;
    std::size_t at = 0;
};

struct Atom {
    std::uint16_t flags = 0;
    std::int16_t target = 0;
    std::vector<std::int16_t> sources;
    std::uint32_t version = 0;
    std::int16_t versionCompare = 0; // 'invc', 0 for the 'vers' 1 of the target
};

// A resource atom: the resource it puts in or takes from its target file.
struct ResourceAtom : Atom {
    std::uint32_t type = 0;
    std::int16_t id = 0;
    std::string name;
};

struct Package {
    std::uint16_t flags = 0;
    std::int16_t comment = 0;
    std::vector<std::pair<std::uint32_t, std::int16_t>> parts;
};

struct Clause {
    std::int16_t key = 0;
    std::int16_t file = 0; // target file spec, for the clauses that test a file
    std::uint32_t version = 0;
    std::vector<std::int16_t> ids; // assertions or packages, or the 'inrf'
};

// An 'invc' or an 'inrf': the code resource it calls.
struct Function {
    std::uint32_t codeType = 0;
    std::int16_t codeID = 0;
    std::int32_t refCon = 0;
};

// An 'inpc': the icon and 'TEXT' it names.
struct PackageComment {
    std::int16_t icon = 0;
    std::int16_t text = 0;
};

struct Script {
    std::set<int> sources, comments, texts, icons;
    std::map<int, std::string> targets; // 'intf': its path
    std::map<int, PackageComment> packageComments;
    std::map<int, Atom> atoms;
    std::map<int, ResourceAtom> resourceAtoms;
    std::map<int, Package> packages;
    std::map<int, std::vector<Clause>> rules;
    std::map<int, std::vector<std::int16_t>> frameworks; // the rules of all their sets
    std::map<int, Function> versionFunctions, ruleFunctions;
    std::map<int, std::vector<std::uint8_t>> code;
};

Atom atom(Fields& f)
{
    if (f.id() != 1)
        f.fail("format other than 1, outside profile P1");
    Atom a;
    a.flags = static_cast<std::uint16_t>(f.get(2));
    f.skip(6); // size, Finder flags
    a.target = f.id();
    const int count = f.id();
    for (int k = 0; k < count; ++k) {
        a.sources.push_back(f.id());
        f.skip(8); // fork sizes
    }
    a.version = f.get(4);
    a.versionCompare = f.id(); // checked against desk accessories later
    if (f.id())
        f.fail("an 'inex', outside profile P1");
    f.string();
    f.end();
    return a;
}

ResourceAtom resourceAtom(Fields& f)
{
    if (f.id() != 1)
        f.fail("format other than 1, outside profile P2");
    ResourceAtom a;
    a.flags = static_cast<std::uint16_t>(f.get(2));
    f.skip(4); // size
    a.target = f.id();
    a.type = f.get(4);
    a.id = f.id();
    f.skip(2); // attributes
    a.name = f.string();
    const int count = f.id();
    for (int k = 0; k < count; ++k) {
        if (const std::int16_t source = f.id())
            a.sources.push_back(source); // 0 in the empty piece of a deletion
        f.skip(10); // type, ID, size
        f.string();
    }
    a.version = f.get(4);
    a.versionCompare = f.id();
    if (f.id())
        f.fail("an 'inex', outside profile P2");
    f.string();
    f.end();
    return a;
}

Function function(Fields& f, bool refCon)
{
    if (f.id() != 0)
        f.fail("format other than 0");
    f.skip(2); // flags
    Function fn;
    fn.codeType = f.get(4);
    fn.codeID = f.id();
    if (refCon)
        fn.refCon = static_cast<std::int32_t>(f.get(4));
    f.skip(4); // memory
    f.string();
    f.end();
    return fn;
}

Package package(Fields& f)
{
    if (f.id() != 0)
        f.fail("format other than 0");
    Package p;
    p.flags = static_cast<std::uint16_t>(f.get(2));
    p.comment = f.id();
    f.skip(4); // size
    f.string();
    const int count = f.get(2);
    for (int k = 0; k < count; ++k) {
        const std::uint32_t type = f.get(4);
        p.parts.push_back({type, f.id()});
    }
    f.end();
    return p;
}

// The path of an 'intf', format 0 or 1.
std::string targetPath(Fields& f)
{
    const int format = f.id();
    if (format != 0 && format != 1)
        f.fail("format other than 0 or 1");
    f.skip(10); // flags, type, creator
    if (format == 1)
        f.skip(10); // Finder flags, creation and modification dates
    f.skip(2); // search procedure
    std::string path = f.string();
    f.end();
    return path;
}

PackageComment packageComment(Fields& f)
{
    if (f.id() != 1)
        f.fail("format other than 1");
    f.skip(12); // date, version, memory
    PackageComment c;
    c.icon = f.id();
    c.text = f.id();
    f.end();
    return c;
}

std::vector<Clause> rule(Fields& f)
{
    if (f.id() != 0)
        f.fail("format other than 0");
    f.skip(2); // flags
    std::vector<Clause> clauses(f.get(2));
    for (Clause& c : clauses) {
        switch (c.key = f.id()) {
        case kCheckFileDataForkExists:
        case kCheckFileRsrcForkExists:
            c.file = f.id();
            break;
        case kCheckFileContainsRsrcByID:
            c.file = f.id();
            f.skip(6); // resource type and ID
            break;
        case kCheckFileVersion:
            c.file = f.id();
            c.version = f.get(4);
            break;
        case kCheckAnyAssertion:
        case kCheckAnyNonAssertion:
        case kAddAssertion:
        case kAddPackages:
        case kAddCustomItems:
            c.ids = f.ids();
            break;
        case kAddUserDescription:
        case kReportVolError:
            f.string();
            break;
        case kCheckRuleFunction:
            c.ids = {f.id()};
            break;
        default:
            f.fail("clause key " + std::to_string(c.key) + ", outside profiles P1 and P2");
        }
    }
    f.end();
    return clauses;
}

std::vector<std::int16_t> framework(Fields& f)
{
    if (f.id() != 0)
        f.fail("format other than 0");
    std::vector<std::int16_t> rules;
    const int sets = f.get(2);
    for (int k = 0; k < sets; ++k) {
        f.skip(2); // pickFirst or pickAll
        for (std::int16_t id : f.ids())
            rules.push_back(id);
    }
    f.end();
    return rules;
}

Script parse(const std::vector<Resource>& resources)
{
    Script s;
    for (const Resource& r : resources) {
        Fields f(r);
        if (r.type == kInfs)
            s.sources.insert(r.id);
        else if (r.type == kIntf)
            s.targets[r.id] = targetPath(f);
        else if (r.type == kIcmt)
            s.comments.insert(r.id);
        else if (r.type == kInpc)
            s.packageComments[r.id] = packageComment(f);
        else if (r.type == kText)
            s.texts.insert(r.id);
        else if (std::find(std::begin(kIconTypes), std::end(kIconTypes), r.type) != std::end(kIconTypes)) {
            if (r.id < 1024)
                f.fail("an icon of a package comment below ID 1024, which the Installer keeps for itself");
            s.icons.insert(r.id);
        } else if (r.type == kInfa)
            s.atoms[r.id] = atom(f);
        else if (r.type == kInra)
            s.resourceAtoms[r.id] = resourceAtom(f);
        else if (r.type == kInpk)
            s.packages[r.id] = package(f);
        else if (r.type == kInrl)
            s.rules[r.id] = rule(f);
        else if (r.type == kInfr)
            s.frameworks[r.id] = framework(f);
        else if (r.type == kInvc)
            s.versionFunctions[r.id] = function(f, false);
        else if (r.type == kInrf)
            s.ruleFunctions[r.id] = function(f, true);
        else if (r.type == kInfn)
            s.code[r.id] = r.data;
        else if (r.type == kPict) {
            // Its name and ID make a PICT a splash screen; the picture itself is not read.
            if ((r.name != "Splash Screen" && r.name != "Color Splash Screen") || r.id <= 1024)
                f.fail("a PICT other than \"Splash Screen\" or \"Color Splash Screen\", ID above 1024");
        } else
            f.fail("resource type outside profiles P1 and P2");
    }
    return s;
}

// Adds to ATOMS the atoms that package ID holds, through its sub-packages,
// as their type and ID. PATH holds the packages being visited; returns
// false on a cycle.
bool collectAtoms(const Script& s, int id, std::set<int>& path, std::set<std::pair<std::uint32_t, int>>& atoms)
{
    if (!path.insert(id).second)
        return false;
    for (const auto& [type, part] : s.packages.at(id).parts) {
        if (type == kInfa || type == kInra)
            atoms.insert({type, part});
        else if (type == kInpk && s.packages.count(part) && !collectAtoms(s, part, path, atoms))
            return false;
    }
    path.erase(id);
    return true;
}

// The place where the code of 'invc' ID reads a version, or 0 when it is
// not one of this tool's version functions.
int versionPlace(const Script& s, int id)
{
    auto fn = s.versionFunctions.find(id);
    if (fn == s.versionFunctions.end() || fn->second.codeType != kInfn || !s.code.count(fn->second.codeID))
        return 0;
    const std::vector<std::uint8_t>& bytes = s.code.at(fn->second.codeID);
    for (const auto& [code, place] : {std::pair{&kDriverVersionCode, VersionPlace::afterDriverName},
                                      std::pair{&kHeaderVersionCode, VersionPlace::inHeader}})
        if (bytes == std::vector<std::uint8_t>(code->bytes, code->bytes + code->size))
            return static_cast<int>(place);
    return 0;
}

// What the code of 'invc' ID looks for, when it is a copy of this tool's
// deskAccessoryVersion.
std::optional<DeskAccessoryCheck> deskAccessoryVersion(const Script& s, int id)
{
    auto fn = s.versionFunctions.find(id);
    if (fn == s.versionFunctions.end() || fn->second.codeType != kInfn || !s.code.count(fn->second.codeID))
        return std::nullopt;
    return readDeskAccessoryCheck(kDeskAccessoryVersionCode, s.code.at(fn->second.codeID));
}

} // namespace

std::vector<SourceSpec> readSourceSpecs(const std::vector<Resource>& script)
{
    std::vector<SourceSpec> specs;
    for (const Resource& r : script) {
        if (r.type != kInfs)
            continue;
        Fields f(r);
        SourceSpec s;
        s.id = r.id;
        s.type = f.get(4);
        s.creator = f.get(4);
        s.created = f.get(4);
        f.skip(2); // flags
        s.path = f.string();
        f.end();
        specs.push_back(s);
    }
    return specs;
}

CheckResult checkScript(const std::vector<Resource>& resources,
                        const std::vector<std::pair<std::uint32_t, int>>& declared)
{
    CheckResult result;
    auto error = [&](const std::string& text) { result.errors.push_back(text); };
    auto warn = [&](const std::string& text) { result.warnings.push_back(text); };

    // Rez keeps the last of two resources with the same type and ID, and
    // gives no message.
    std::set<std::pair<std::uint32_t, int>> present, seen;
    for (const Resource& r : resources)
        present.insert({r.type, r.id});
    for (const auto& d : declared) {
        if (!seen.insert(d).second)
            error(name(d.first, d.second) + ": declared twice in the Rez source");
        else if (!present.count(d))
            error(name(d.first, d.second) + ": declared in the Rez source, missing from the compiled script");
    }

    Script s;
    try {
        s = parse(resources);
    } catch (const Error& e) {
        error(e.what());
        return result;
    }

    for (int id : {1, 766})
        if (!s.frameworks.count(id))
            error(name(kInfr, id) + ": missing");

    for (const auto& [id, a] : s.atoms) {
        if (!s.targets.count(a.target))
            error(name(kInfa, id) + ": its target " + name(kIntf, a.target) + " is missing");
        if (a.versionCompare && !deskAccessoryVersion(s, a.versionCompare))
            error(name(kInfa, id) + ": its " + name(kInvc, a.versionCompare)
                  + " is not this tool's version function of a desk accessory, outside profile P1");
        for (int source : a.sources)
            if (!s.sources.count(source))
                error(name(kInfa, id) + ": its source " + name(kInfs, source) + " is missing");
        if ((a.flags & kCopy) && a.sources.empty())
            error(name(kInfa, id) + ": copies a file but has no source");
    }

    // Profile P2: a resource is copied only over an older one, whose version
    // one of this tool's 'invc' functions reads.
    for (const auto& [id, a] : s.resourceAtoms) {
        if (!s.targets.count(a.target))
            error(name(kInra, id) + ": its target " + name(kIntf, a.target) + " is missing");
        for (int source : a.sources)
            if (!s.sources.count(source))
                error(name(kInra, id) + ": its source " + name(kInfs, source) + " is missing");
        if (!(a.flags & kCopy))
            continue;
        if (a.sources.empty())
            error(name(kInra, id) + ": copies a resource but has no source");
        if (!(a.flags & kLeaveAloneIfNewer)
            || (!versionPlace(s, a.versionCompare) && !deskAccessoryVersion(s, a.versionCompare)))
            error(name(kInra, id) + ": copies a resource without comparing its version through this tool's "
                  "'invc' functions, outside profile P2");
    }
    for (const auto& [id, fn] : s.versionFunctions)
        if (!versionPlace(s, id) && !deskAccessoryVersion(s, id))
            error(name(kInvc, id) + ": its code is not one of this tool's version functions");
    std::map<int, ResourceCheck> checks; // 'inrf' -> what its copy of checkResource tests
    std::map<int, DeskAccessoryCheck> deskAccessories; // 'inrf' -> what its copy of checkDeskAccessory looks for
    for (const auto& [id, fn] : s.ruleFunctions) {
        auto bytes = s.code.find(fn.codeID);
        if (fn.codeType != kInfn || bytes == s.code.end()) {
            error(name(kInrf, id) + ": its code is not one of this tool's rule functions");
        } else if (auto check = readResourceCheck(bytes->second)) {
            if (fn.refCon < 1 || fn.refCon > 4)
                error(name(kInrf, id) + ": question " + std::to_string(fn.refCon) + " is unknown to checkResource");
            else
                checks[id] = *check;
        } else if (auto deskAccessory = readDeskAccessoryCheck(kCheckDeskAccessoryCode, bytes->second)) {
            if (fn.refCon < 1 || fn.refCon > 3)
                error(name(kInrf, id) + ": question " + std::to_string(fn.refCon)
                      + " is unknown to checkDeskAccessory");
            else
                deskAccessories[id] = *deskAccessory;
        } else {
            error(name(kInrf, id) + ": its code is not one of this tool's rule functions");
        }
    }

    for (const auto& [id, c] : s.packageComments) {
        if (!s.texts.count(c.text))
            error(name(kInpc, id) + ": its text " + name(kText, c.text) + " is missing");
        if (c.icon && !s.icons.count(c.icon))
            error(name(kInpc, id) + ": no 'ICN#', 'icl4', 'icl8' or 'ICON' " + std::to_string(c.icon) + " for its icon");
    }

    std::set<int> subPackages;
    for (const auto& [id, p] : s.packages) {
        // Its comment ID names an 'inpc' or an 'icmt' (Installer 4.0.3 Technical Guide).
        if (p.comment && !s.comments.count(p.comment) && !s.packageComments.count(p.comment))
            error(name(kInpk, id) + ": its comment, 'inpc' or 'icmt' " + std::to_string(p.comment) + ", is missing");
        for (const auto& [type, part] : p.parts) {
            if ((type == kInfa && s.atoms.count(part)) || (type == kInra && s.resourceAtoms.count(part))
                || (type == kInpk && s.packages.count(part)))
                continue;
            error(name(kInpk, id) + ": its part " + name(type, part) + " is missing or outside profiles P1 and P2");
        }
        for (const auto& [type, part] : p.parts)
            if (type == kInpk)
                subPackages.insert(part);
    }

    std::set<int> added; // packages that a rule adds to Easy or Custom Install
    std::map<int, std::uint32_t> copiedVersion; // target -> version its file atom compares
    std::set<int> atomTargets;                  // targets that some atom copies or deletes
    for (const auto& [id, a] : s.atoms)
        atomTargets.insert(a.target);
    for (const auto& [id, a] : s.atoms)
        if ((a.flags & kCopy) && (a.flags & kUseVersProcToCompare))
            copiedVersion[a.target] = a.version;
    for (const auto& [id, clauses] : s.rules) {
        std::set<int> guarded;
        for (const Clause& c : clauses) {
            if (c.key == kAddPackages || c.key == kAddCustomItems) {
                for (int p : c.ids) {
                    if (!s.packages.count(p))
                        error(name(kInrl, id) + ": adds " + name(kInpk, p) + ", which is missing");
                    added.insert(p);
                }
            }
            if (c.key == kCheckRuleFunction) {
                if (!s.ruleFunctions.count(c.ids[0]))
                    error(name(kInrl, id) + ": calls " + name(kInrf, c.ids[0]) + ", which is missing");
                continue;
            }
            if (c.key > kCheckFileVersion)
                continue; // the other clauses do not test a file
            if (!s.targets.count(c.file))
                error(name(kInrl, id) + ": tests " + name(kIntf, c.file) + ", which is missing");
            if (c.key == kCheckFileRsrcForkExists)
                guarded.insert(c.file);
            if ((c.key == kCheckFileVersion || c.key == kCheckFileContainsRsrcByID) && !guarded.count(c.file))
                error(name(kInrl, id) + ": reads the resource fork of " + name(kIntf, c.file)
                      + " without checkFileRsrcForkExists before it (profile rule 5)");
            if (c.key != kCheckFileVersion)
                continue;
            auto copied = copiedVersion.find(c.file);
            if (copied == copiedVersion.end()) {
                // A file that no atom touches, such as the target's System for
                // min-system or a required file, protects nothing by its version.
                if (atomTargets.count(c.file))
                    error(name(kInrl, id) + ": reads the version of " + name(kIntf, c.file)
                          + ", which no atom compares (profile rule 4)");
            }
            else if (c.version != copied->second && c.version != copied->second + 1)
                error(name(kInrl, id) + ": reads version " + version(c.version) + " of " + name(kIntf, c.file)
                      + ", its atom compares " + version(copied->second) + " (profile rule 4)");
        }
    }

    // Profile rule 4 for resources: checkResource reads the resource that a
    // copy atom puts in, where its 'invc' reads, and against the same version.
    for (const auto& [id, check] : checks) {
        bool matched = false;
        for (const auto& [atomID, a] : s.resourceAtoms)
            matched = matched
                      || ((a.flags & kCopy) && a.type == check.type && a.id == check.id && a.name == check.name
                          && a.version == check.version
                          && versionPlace(s, a.versionCompare) == static_cast<int>(check.place));
        if (!matched)
            error(name(kInrf, id) + ": checks " + name(check.type, check.id) + " version " + version(check.version)
                  + ", which no resource atom copies and compares so (profile rule 4)");
    }

    // The same for a desk accessory: checkDeskAccessory looks for what the
    // 'invc' of a copying atom reads, against the version that atom compares.
    for (const auto& [id, looked] : deskAccessories) {
        const DeskAccessoryCheck& check = looked;
        bool matched = false;
        auto compares = [&](const Atom& a) {
            const auto read = deskAccessoryVersion(s, a.versionCompare);
            return (a.flags & kCopy) && read && *read == check && a.version == check.version;
        };
        for (const auto& [atomID, a] : s.atoms)
            matched = matched || compares(a);
        for (const auto& [atomID, a] : s.resourceAtoms)
            matched = matched || compares(a);
        if (!matched)
            error(name(kInrf, id) + ": checks a desk accessory at version " + version(check.version)
                  + ", which no atom copies and compares so (profile rule 4)");
    }

    std::set<int> framed;
    for (const auto& [id, rules] : s.frameworks)
        for (int r : rules) {
            if (!s.rules.count(r))
                error(name(kInfr, id) + ": its rule " + name(kInrl, r) + " is missing");
            framed.insert(r);
        }

    // Profile rule 1: the Custom Install list is flat.
    for (int id : subPackages) {
        if (s.packages.count(id) && (s.packages.at(id).flags & kShowsOnCustom))
            error(name(kInpk, id) + ": part of another package, yet shown on Custom Install (profile rule 1)");
        if (added.count(id))
            error(name(kInpk, id) + ": part of another package, yet added by a rule (profile rule 1)");
    }

    // Profile rule 2: an atom that compares versions belongs to one visible
    // package, so that hiding that package keeps it out of reach.
    std::map<std::pair<std::uint32_t, int>, int> visiblePackages; // atom -> visible packages that reach it
    std::set<std::pair<std::uint32_t, int>> packaged;
    for (const auto& [id, p] : s.packages) {
        std::set<int> path;
        std::set<std::pair<std::uint32_t, int>> atoms;
        if (!collectAtoms(s, id, path, atoms)) {
            error(name(kInpk, id) + ": its sub-packages form a cycle");
            continue;
        }
        packaged.insert(atoms.begin(), atoms.end());
        if (p.flags & kShowsOnCustom)
            for (const auto& a : atoms)
                if ((a.first == kInfa && s.atoms.count(a.second)
                     && (s.atoms.at(a.second).flags & kUseVersProcToCompare))
                    || (a.first == kInra && s.resourceAtoms.count(a.second)
                        && (s.resourceAtoms.at(a.second).flags & kLeaveAloneIfNewer)))
                    ++visiblePackages[a];
    }
    // Revised for bundles: an atom may belong to several visible packages
    // when one of them, its own, is hidden from Custom Install by conditions
    // that also hide each of the others, and Easy Install adds none of the
    // others. Hiding the component then hides every way to it.
    std::map<int, std::set<int>> hiddenBy; // visible package -> assertions whose presence hides it in Custom Install
    std::map<int, int> customRules;        // visible package -> rules of framework 766 that add it
    std::set<int> easyAdded;               // packages that rules of framework 1 add
    for (int framework : {766, 1}) {
        auto f = s.frameworks.find(framework);
        if (f == s.frameworks.end())
            continue;
        for (int ruleID : f->second) {
            auto clauses = s.rules.find(ruleID);
            if (clauses == s.rules.end())
                continue;
            std::set<int> hiding;
            for (const Clause& c : clauses->second)
                if (c.key == kCheckAnyNonAssertion)
                    hiding.insert(c.ids.begin(), c.ids.end());
            for (const Clause& c : clauses->second) {
                if (framework == 1 && c.key == kAddPackages)
                    easyAdded.insert(c.ids.begin(), c.ids.end());
                if (framework != 766 || c.key != kAddCustomItems)
                    continue;
                for (int p : c.ids) {
                    // Hidden only by what hides it under every rule that adds it.
                    std::set<int>& hidden = hiddenBy[p];
                    if (customRules[p]++ == 0) {
                        hidden = hiding;
                    } else {
                        std::set<int> both;
                        std::set_intersection(hidden.begin(), hidden.end(), hiding.begin(), hiding.end(),
                                              std::inserter(both, both.end()));
                        hidden = both;
                    }
                }
            }
        }
    }
    std::map<std::pair<std::uint32_t, int>, std::vector<int>> holders; // atom -> visible packages that reach it
    for (const auto& [id, p] : s.packages) {
        if (!(p.flags & kShowsOnCustom))
            continue;
        std::set<int> path;
        std::set<std::pair<std::uint32_t, int>> atoms;
        if (collectAtoms(s, id, path, atoms))
            for (const auto& a : atoms)
                if (visiblePackages.count(a))
                    holders[a].push_back(id);
    }
    for (const auto& [a, packages] : holders) {
        if (packages.size() < 2)
            continue;
        // A package that no rule of framework 766 adds tells nothing of when it is hidden.
        bool covered = false;
        for (int own : packages) {
            bool hidesAll = true;
            for (int other : packages)
                if (other != own
                    && (easyAdded.count(other)
                        || !std::includes(hiddenBy[other].begin(), hiddenBy[other].end(), hiddenBy[own].begin(),
                                          hiddenBy[own].end())))
                    hidesAll = false;
            covered = covered || hidesAll;
        }
        if (!covered || std::any_of(packages.begin(), packages.end(), [&](int p) { return customRules[p] == 0; }))
            error(name(a.first, a.second) + ": compares versions but belongs to " + std::to_string(packages.size())
                  + " visible packages, and none of them, once hidden, hides the others (profile rule 2)");
    }

    for (const auto& [id, p] : s.packages)
        if (!added.count(id) && !subPackages.count(id))
            warn(name(kInpk, id) + ": no rule adds it");
    for (const auto& [id, a] : s.atoms)
        if (!packaged.count({kInfa, id}))
            warn(name(kInfa, id) + ": in no package");
    for (const auto& [id, a] : s.resourceAtoms)
        if (!packaged.count({kInra, id}))
            warn(name(kInra, id) + ": in no package");
    std::set<int> used;
    for (const auto& [id, a] : s.atoms)
        used.insert(a.sources.begin(), a.sources.end());
    for (const auto& [id, a] : s.resourceAtoms)
        used.insert(a.sources.begin(), a.sources.end());
    for (int id : s.sources)
        if (!used.count(id))
            warn(name(kInfs, id) + ": no atom copies it");
    for (const auto& [id, clauses] : s.rules)
        if (!framed.count(id))
            warn(name(kInrl, id) + ": in no framework");
    return result;
}

} // namespace makeinstaller
