// SPDX-License-Identifier: GPL-3.0-or-later
// The script is parsed into what the checks need: the references of each
// resource, the flags and versions of file atoms, the clauses of rules.
// Only the resource types and clauses of profile P1 are known; anything
// else is refused as outside the profile.
#include "check.h"

#include "error.h"

#include <cstdio>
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
                        kInfr = osType("infr");

constexpr std::uint16_t kShowsOnCustom = 0x8000;
constexpr std::uint16_t kCopy = 0x2000, kUseVersProcToCompare = 0x0080;

// Clause keys of the Installer 4.0.3 Technical Guide that profile P1 uses.
enum Key : std::int16_t {
    kCheckFileDataForkExists = 3,
    kCheckFileRsrcForkExists = 4,
    kCheckFileContainsRsrcByID = 5,
    kCheckFileVersion = 7,
    kCheckAnyAssertion = 12,
    kAddUserDescription = 14,
    kAddPackages = 15,
    kAddAssertion = 16,
    kAddCustomItems = 22,
    kCheckAnyNonAssertion = 24,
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
    std::vector<std::int16_t> ids; // assertions or packages
};

struct Script {
    std::set<int> sources, targets, comments;
    std::map<int, Atom> atoms;
    std::map<int, Package> packages;
    std::map<int, std::vector<Clause>> rules;
    std::map<int, std::vector<std::int16_t>> frameworks; // the rules of all their sets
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
    const int versionCompare = f.id(), extender = f.id();
    if (versionCompare || extender)
        f.fail("an 'invc' or an 'inex', outside profile P1");
    f.string();
    f.end();
    return a;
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
            f.string();
            break;
        default:
            f.fail("clause key " + std::to_string(c.key) + ", outside profile P1");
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
            s.targets.insert(r.id);
        else if (r.type == kIcmt)
            s.comments.insert(r.id);
        else if (r.type == kInfa)
            s.atoms[r.id] = atom(f);
        else if (r.type == kInpk)
            s.packages[r.id] = package(f);
        else if (r.type == kInrl)
            s.rules[r.id] = rule(f);
        else if (r.type == kInfr)
            s.frameworks[r.id] = framework(f);
        else
            f.fail("resource type outside profile P1");
    }
    return s;
}

// Adds to ATOMS the atoms that package ID holds, through its sub-packages.
// PATH holds the packages being visited; returns false on a cycle.
bool collectAtoms(const Script& s, int id, std::set<int>& path, std::set<int>& atoms)
{
    if (!path.insert(id).second)
        return false;
    for (const auto& [type, part] : s.packages.at(id).parts) {
        if (type == kInfa)
            atoms.insert(part);
        else if (type == kInpk && s.packages.count(part) && !collectAtoms(s, part, path, atoms))
            return false;
    }
    path.erase(id);
    return true;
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
        for (int source : a.sources)
            if (!s.sources.count(source))
                error(name(kInfa, id) + ": its source " + name(kInfs, source) + " is missing");
        if ((a.flags & kCopy) && a.sources.empty())
            error(name(kInfa, id) + ": copies a file but has no source");
    }

    std::set<int> subPackages;
    for (const auto& [id, p] : s.packages) {
        if (p.comment && !s.comments.count(p.comment))
            error(name(kInpk, id) + ": its comment " + name(kIcmt, p.comment) + " is missing");
        for (const auto& [type, part] : p.parts) {
            if ((type == kInfa && s.atoms.count(part)) || (type == kInpk && s.packages.count(part)))
                continue;
            error(name(kInpk, id) + ": its part " + name(type, part) + " is missing or outside profile P1");
        }
        for (const auto& [type, part] : p.parts)
            if (type == kInpk)
                subPackages.insert(part);
    }

    std::set<int> added; // packages that a rule adds to Easy or Custom Install
    std::map<int, std::uint32_t> copiedVersion; // target -> version its file atom compares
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
            if (copied == copiedVersion.end())
                error(name(kInrl, id) + ": reads the version of " + name(kIntf, c.file)
                      + ", which no atom compares (profile rule 4)");
            else if (c.version != copied->second && c.version != copied->second + 1)
                error(name(kInrl, id) + ": reads version " + version(c.version) + " of " + name(kIntf, c.file)
                      + ", its atom compares " + version(copied->second) + " (profile rule 4)");
        }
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
    // package, so that hiding that package keeps the file out of reach.
    std::map<int, int> visiblePackages; // atom -> visible packages that reach it
    std::set<int> packaged;
    for (const auto& [id, p] : s.packages) {
        std::set<int> path, atoms;
        if (!collectAtoms(s, id, path, atoms)) {
            error(name(kInpk, id) + ": its sub-packages form a cycle");
            continue;
        }
        packaged.insert(atoms.begin(), atoms.end());
        if (p.flags & kShowsOnCustom)
            for (int a : atoms)
                if (s.atoms.count(a) && (s.atoms.at(a).flags & kUseVersProcToCompare))
                    ++visiblePackages[a];
    }
    for (const auto& [a, count] : visiblePackages)
        if (count > 1)
            error(name(kInfa, a) + ": compares versions but belongs to " + std::to_string(count)
                  + " visible packages (profile rule 2)");

    for (const auto& [id, p] : s.packages)
        if (!added.count(id) && !subPackages.count(id))
            warn(name(kInpk, id) + ": no rule adds it");
    for (const auto& [id, a] : s.atoms)
        if (!packaged.count(id))
            warn(name(kInfa, id) + ": in no package");
    std::set<int> used;
    for (const auto& [id, a] : s.atoms)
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
