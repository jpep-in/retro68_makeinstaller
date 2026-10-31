// SPDX-License-Identifier: GPL-3.0-or-later
// For each file a package copies, the script holds a source spec, a target
// spec and a file atom that compares versions; framework 765 gathers facts
// about the target file, then the Easy Install framework (1) and the Custom
// Install framework (766) decide on the package from those facts.
#include "script.h"

#include "error.h"
#include "macbinary.h"
#include "macroman.h"
#include "resourcefork.h"

#include <cctype>
#include <cstdio>
#include <filesystem>
#include <map>
#include <memory>
#include <set>
#include <sstream>

namespace makeinstaller {

namespace {

constexpr std::uint32_t kVers = 0x76657273; // 'vers'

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
// The Installer finds that folder in the user's language, and uses the
// System Folder itself before System 7.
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

// HFS ignores case in names; ASCII is enough to catch the usual mistakes.
std::string folded(std::string name)
{
    for (char& c : name)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return name;
}

struct Source {
    std::string diskName; // on the distribution disk
    std::string prefix;   // of its #define names
    MacFile file;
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

class Writer {
public:
    Writer(const Kit& kit, const std::string& kitPath) : kit(kit), kitPath(kitPath) {}

    ScriptSource write()
    {
        for (const KitPackage& p : kit.packages) {
            if (p.files.empty() && p.removals.empty())
                throw Error(where(p.place) + "this package installs nothing");
            for (const KitFile& f : p.files)
                addTarget(f, &addSource(f));
            for (const KitFile& f : p.removals)
                addTarget(f, nullptr);
        }
        if (!kit.minSystem.empty())
            out.warnings.push_back(kitPath + ": min-system is not checked yet: the script installs on any System");

        r << "/* Installer script of the kit \"" << macRomanToUtf8(kit.name) << "\", written by InstallerScript from\n"
          << "   " << kitPath << ". Edit the kit rather than this file. */\n"
          << "#include \"InstallerScriptTypes.r\"\n";
        writeSources();
        std::size_t next = 0;
        for (std::size_t p = 0; p < kit.packages.size(); ++p)
            next = writePackage(static_cast<int>(p), next);
        writeRules();
        out.rez = r.str();
        return out;
    }

private:
    const Kit& kit;
    const std::string& kitPath;
    std::vector<std::unique_ptr<Source>> sources;
    std::map<std::string, Source*> sourceByPath;
    std::map<std::string, std::string> sourceByDiskName; // as the kit writes it
    std::vector<Target> targets;
    std::map<std::string, int> targetLines;
    std::set<std::string> sourceNames, targetNames;
    int nextRule = 1000, nextAssertion = 1000;
    std::ostringstream r;
    ScriptSource out;

    Source& addSource(const KitFile& f)
    {
        const std::string path =
            (std::filesystem::path(kitPath).parent_path() / f.source).lexically_normal().string();
        if (Source* known = sourceByPath[path])
            return *known;
        auto s = std::make_unique<Source>();
        try {
            s->file = readMacBinary(readFileBytes(path));
        } catch (const Error& e) {
            throw Error(where(f.place) + f.source + ": " + e.what());
        }
        s->diskName = f.name;
        auto [other, added] = sourceByDiskName.emplace(folded(f.name), f.source);
        if (!added)
            throw Error(where(f.place) + f.source + " and " + other->second + " would both be \""
                        + macRomanToUtf8(f.name) + "\" on the distribution disk");
        if (auto vers = findResource(s->file.rsrc, kVers, 1); vers && vers->size() >= 4)
            s->version = std::uint32_t((*vers)[0]) << 24 | (*vers)[1] << 16 | (*vers)[2] << 8 | (*vers)[3];
        else
            out.warnings.push_back(where(f.place) + f.source + " has no 'vers' 1 resource: \""
                                   + macRomanToUtf8(f.name) + "\" is installed only where it is absent");
        if (s->version == 0xFFFFFFFF)
            throw Error(where(f.place) + f.source + ": version $FFFFFFFF leaves no room for a newer one");
        s->prefix = identifier(f.name, sourceNames);
        s->id = 1000 + static_cast<int>(sources.size());
        sources.push_back(std::move(s));
        return *(sourceByPath[path] = sources.back().get());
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

    void writeSources()
    {
        r << "\n/* Source files, at the root of the distribution disk \"" << macRomanToUtf8(kit.name)
          << "\": fork sizes,\n   creation date, and version from their 'vers' 1 resource (0 without one). */\n";
        for (const auto& s : sources)
            r << "#define " << s->prefix << "DataSize " << s->file.data.size() << "\n"
              << "#define " << s->prefix << "RsrcSize " << s->file.rsrc.size() << "\n"
              << "#define " << s->prefix << "Created " << hex(s->file.created) << "\n"
              << "#define " << s->prefix << "Version " << hex(s->version) << "\n";
        r << "\n";
        for (const auto& s : sources)
            resource("infs", s->id) << "{ " << osType(s->file.type) << ", " << osType(s->file.creator)
              << ", " << s->prefix << "Created, 0, " << quoted(kit.name + ":" + s->diskName) << " };\n";
    }

    // The package's targets are targets[first...]: its copies, then its
    // removals. Returns the index of the next package's first target.
    std::size_t writePackage(int index, std::size_t first)
    {
        const KitPackage& p = kit.packages[index];
        const std::size_t end = first + p.files.size() + p.removals.size();
        r << "\n/* Package \"" << macRomanToUtf8(p.name) << "\" */\n";
        std::string size, parts;
        for (std::size_t k = first; k < end; ++k) {
            const Target& t = targets[k];
            const Source* s = t.source;
            resource("intf", t.id) << "{ format0 { 0, " << (s ? osType(s->file.type) : "0") << ", "
              << (s ? osType(s->file.creator) : "0") << ", 0, " << quoted(t.path) << " } };\n";
            if (s) {
                const std::string forks = s->prefix + "DataSize + " + s->prefix + "RsrcSize";
                resource("infa", t.id) << "{ format1 {\n"
                  << "    deleteWhenRemoving | deleteWhenInstalling | copy | useVersProcToCompare | leaveAloneIfNewer\n"
                  << "        | rsrcFork | dataFork,\n"
                  << "    " << forks << ", 0, " << t.id << ",\n"
                  << "    { " << s->id << ", " << s->prefix << "DataSize, " << s->prefix << "RsrcSize },\n"
                  << "    " << s->prefix << "Version, 0, 0, " << quoted(t.file->name) << " } };\n";
                size += (size.empty() ? "" : " + ") + forks;
            } else {
                resource("infa", t.id) << "{ format1 {\n"
                  << "    deleteWhenRemoving | deleteWhenInstalling | rsrcFork | dataFork, 0, 0, " << t.id << ", { },\n"
                  << "    0, 0, 0, " << quoted(t.file->name) << " } };\n";
            }
            parts += std::string(parts.empty() ? "" : "; ") + "'infa', " + std::to_string(t.id);
        }
        resource("inpk", 1000 + index) << "{\n"
          << "    showsOnCustom" << (p.restart ? "" : " | dontForceRestart") << ", 0, " << (size.empty() ? "0" : size)
          << ",\n    " << quoted(p.name) << ", { " << parts << " } };\n";
        return end;
    }

    // Starts a resource, and keeps it for the check that Rez kept them all.
    std::ostream& resource(const char (&type)[5], int id)
    {
        out.resources.push_back({std::uint32_t(type[0]) << 24 | type[1] << 16 | type[2] << 8 | type[3], id});
        return r << "resource '" << type << "' (" << id << ") ";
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
        for (const Target& t : targets) {
            if (!t.source)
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
        if (!global.empty())
            framework(765, "pickAll", {global});

        r << "\n/* Easy Install (framework 1): a set per package, whose first rule that\n"
             "   holds decides. A package is left out if one of its files is there\n"
             "   without a version, or if all are up to date. */\n";
        std::vector<std::vector<int>> easy;
        std::size_t first = 0;
        for (std::size_t p = 0; p < kit.packages.size(); ++p) {
            const KitPackage& package = kit.packages[p];
            const std::size_t end = first + package.files.size();
            std::vector<int> set;
            std::vector<std::string> upToDate;
            for (std::size_t k = first; k < end; ++k) {
                const Target& t = targets[k];
                set.push_back(rule({"checkAnyAssertion { { " + t.prefix + "NoVers } }",
                                    text(t.file->name + " is present without a version: " + package.name
                                             + " is left as it is.",
                                         package.place)}));
                upToDate.push_back("checkAnyAssertion { { " + t.prefix + "UpToDate } }");
            }
            if (!upToDate.empty()) {
                upToDate.push_back(text(package.name + " is up to date.", package.place));
                set.push_back(rule(upToDate));
            }
            set.push_back(rule({text(package.description.empty() ? package.name : package.description, package.place),
                                "addPackages { { " + std::to_string(1000 + p) + " } }"}));
            easy.push_back(set);
            first = end + package.removals.size();
        }
        framework(1, "pickFirst", easy);

        r << "\n/* Custom Install (framework 766): a package is listed unless one of its\n"
             "   files is newer on the target disk, or there without a version. */\n";
        std::vector<int> custom;
        first = 0;
        for (std::size_t p = 0; p < kit.packages.size(); ++p) {
            const KitPackage& package = kit.packages[p];
            std::vector<std::string> clauses;
            for (std::size_t k = first; k < first + package.files.size(); ++k) {
                clauses.push_back("checkAnyNonAssertion { { " + targets[k].prefix + "Newer } }");
                clauses.push_back("checkAnyNonAssertion { { " + targets[k].prefix + "NoVers } }");
            }
            clauses.push_back("addCustomItems { { " + std::to_string(1000 + p) + " } }");
            custom.push_back(rule(clauses));
            first += package.files.size() + package.removals.size();
        }
        framework(766, "pickAll", {custom});
    }
};

} // namespace

ScriptSource writeScriptSource(const Kit& kit, const std::string& kitPath)
{
    return Writer(kit, kitPath).write();
}

} // namespace makeinstaller
