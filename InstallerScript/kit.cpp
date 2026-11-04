// SPDX-License-Identifier: GPL-3.0-or-later
#include "kit.h"

#include "error.h"
#include "macroman.h"

#include <algorithm>
#include <cctype>
#include <map>
#include <set>
#include <sstream>
#include <valijson/adapters/yaml_cpp_adapter.hpp>
#include <valijson/schema.hpp>
#include <valijson/schema_parser.hpp>
#include <valijson/validator.hpp>
#include <yaml-cpp/yaml.h>

namespace makeinstaller {

extern const char* const kKitSchema; // schema/v1/macinstaller.schema.json, built in by CMake

std::string where(const Place& p)
{
    return p.file + ":" + std::to_string(p.line) + ":" + std::to_string(p.column) + ": ";
}

namespace {

Place placeOf(const std::string& file, const YAML::Node& node)
{
    return {file, node.Mark().line + 1, node.Mark().column + 1};
}

// The node a JSON Pointer names ("/packages/1/files/0/folder"), or the
// deepest one that exists: a missing key is reported on its object.
YAML::Node nodeAt(const YAML::Node& root, const std::string& pointer)
{
    std::istringstream tokens(pointer);
    std::string token;
    std::getline(tokens, token, '/'); // empty part before the leading slash
    YAML::Node node = root;
    // Kit keys never hold '/' or '~', the characters JSON Pointer escapes.
    while (std::getline(tokens, token, '/')) {
        const YAML::Node& parent = node; // the const operator[] never adds a key
        YAML::Node next = parent.IsSequence() ? parent[std::stoul(token)] : parent[token];
        if (!next.IsDefined())
            break;
        node.reset(next); // rebinds; assigning would overwrite the document
    }
    return node;
}

std::string macRoman(const std::string& file, const YAML::Node& node)
{
    try {
        return utf8ToMacRoman(node.as<std::string>());
    } catch (const Error& e) {
        throw Error(where(placeOf(file, node)) + e.what());
    }
}

std::string optional(const std::string& file, const YAML::Node& node)
{
    return node ? macRoman(file, node) : std::string();
}

std::vector<KitFile> kitFiles(const std::string& file, const YAML::Node& list)
{
    std::vector<KitFile> files;
    for (const YAML::Node& entry : list)
        files.push_back({macRoman(file, entry["name"]), entry["source"] ? entry["source"].as<std::string>() : "",
                         entry["folder"].as<std::string>(), optional(file, entry["subfolder"]), placeOf(file, entry),
                         optional(file, entry["label"])});
    return files;
}

std::vector<KitResource> kitResources(const std::string& file, const YAML::Node& list)
{
    std::vector<KitResource> resources;
    for (const YAML::Node& entry : list) {
        KitResource r;
        r.place = placeOf(file, entry);
        const std::string type = macRoman(file, entry["type"]);
        if (type.size() != 4)
            throw Error(where(placeOf(file, entry["type"])) + "a resource type is four MacRoman characters");
        for (unsigned char c : type)
            r.type = r.type << 8 | c;
        r.id = static_cast<std::int16_t>(entry["id"].as<int>());
        r.name = optional(file, entry["name"]);
        r.source = entry["source"].as<std::string>();
        r.version = entry["version-at"].as<std::string>();
        r.byName = entry["replace-by-name"] && entry["replace-by-name"].as<bool>();
        if (r.byName && r.name.empty())
            throw Error(where(r.place) + "replace-by-name needs the resource's name");
        resources.push_back(r);
    }
    return resources;
}

// "2.0.1" as in a 'vers' resource: major in BCD, minor and bug fix in one
// byte, final release. The schema allows only such numbers.
std::uint32_t versVersion(const std::string& text)
{
    std::istringstream in(text);
    int major = 0, minor = 0, fix = 0;
    char dot;
    in >> major;
    if (in >> dot >> minor)
        in >> dot >> fix;
    return std::uint32_t((major / 10) << 4 | major % 10) << 24 | std::uint32_t(minor << 4 | fix) << 16 | 0x8000;
}

bool isLeap(int year)
{
    return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
}

// "2026-11-01" as seconds since 1904 at midnight: the Macintosh clock keeps
// local time. Throws Error for a day that does not exist or that the clock
// cannot hold.
std::uint32_t macDate(const std::string& file, const YAML::Node& node)
{
    const std::string text = node.as<std::string>();
    const int y = std::stoi(text.substr(0, 4)), m = std::stoi(text.substr(5, 2)), d = std::stoi(text.substr(8, 2));
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (y < 1904 || y > 2039 || m < 1 || m > 12 || d < 1 || d > days[m - 1] + (m == 2 && isLeap(y)))
        throw Error(where(placeOf(file, node)) + text + ": not a day from 1904 to 2039");
    std::uint32_t count = d - 1;
    for (int year = 1904; year < y; ++year)
        count += isLeap(year) ? 366 : 365;
    for (int month = 1; month < m; ++month)
        count += days[month - 1] + (month == 2 && isLeap(y));
    return count * 86400;
}

KitAbout kitAbout(const std::string& file, const YAML::Node& about)
{
    KitAbout a;
    if (!about)
        return a;
    // Lines end with CR on the Macintosh; a YAML block ends with a newline.
    for (char c : macRoman(file, about["text"]))
        a.text += c == '\n' ? '\r' : c;
    while (!a.text.empty() && a.text.back() == '\r')
        a.text.pop_back();
    if (a.text.empty() || a.text.size() > 32000)
        throw Error(where(placeOf(file, about["text"])) + "the text holds 1 to 32 000 characters");
    if (about["version"])
        a.version = versVersion(about["version"].as<std::string>());
    if (about["date"])
        a.date = macDate(file, about["date"]);
    if (about["memory-kb"])
        a.memory = about["memory-kb"].as<std::uint32_t>() * 1024;
    if (const YAML::Node icon = about["icon"]) {
        a.iconSource = icon["source"].as<std::string>();
        a.iconID = static_cast<std::int16_t>(icon["id"].as<int>());
        a.iconPlace = placeOf(file, icon);
    }
    return a;
}

} // namespace

Kit loadKit(const std::string& path)
{
    YAML::Node doc;
    try {
        doc = YAML::LoadFile(path);
    } catch (const YAML::BadFile&) {
        throw Error(path + ": cannot open");
    } catch (const YAML::Exception& e) {
        throw Error(where({path, e.mark.line + 1, e.mark.column + 1}) + e.msg);
    }

    valijson::Schema schema;
    valijson::SchemaParser().populateSchema(valijson::adapters::YamlCppAdapter(YAML::Load(kKitSchema)), schema);
    // The YAML adapter sees every value as text; weak types let "true" be a boolean.
    valijson::Validator validator(valijson::Validator::kWeakTypes);
    valijson::ValidationResults results;
    if (!validator.validate(schema, valijson::adapters::YamlCppAdapter(doc), &results)) {
        std::string message;
        valijson::ValidationResults::Error e;
        while (results.popError(e)) {
            // valijson also reports every enclosing object and array; the
            // first error of the chain is the one to fix.
            if (e.description.rfind("Failed to validate", 0) == 0)
                continue;
            std::string key = e.jsonPointer.substr(e.jsonPointer.rfind('/') + 1);
            message += (message.empty() ? "" : "\n") + where(placeOf(path, nodeAt(doc, e.jsonPointer)))
                       + (key.empty() || std::isdigit(static_cast<unsigned char>(key[0])) ? "" : key + ": ")
                       + e.description;
        }
        throw Error(message);
    }

    // The schema has checked the shape: every required key is here.
    Kit kit;
    kit.name = macRoman(path, doc["name"]);
    kit.minSystem = doc["min-system"] ? doc["min-system"].as<std::string>() : "";
    if (!kit.minSystem.empty())
        kit.minSystemVersion = versVersion(kit.minSystem);
    if (const YAML::Node splash = doc["splash"]) {
        const YAML::Node bw = splash["black-and-white"], color = splash["color"];
        kit.splash = {bw.as<std::string>(), placeOf(path, bw)};
        if (color)
            kit.colorSplash = {color.as<std::string>(), placeOf(path, color)};
    }
    for (const YAML::Node& p : doc["packages"]) {
        KitPackage package;
        package.name = macRoman(path, p["name"]);
        package.description = optional(path, p["easy-install-text"]);
        package.listed = !p["easy-install-text"] || !package.description.empty();
        package.about = kitAbout(path, p["about"]);
        package.restart = p["restart"] && p["restart"].as<bool>();
        package.files = kitFiles(path, p["files"]);
        package.removals = kitFiles(path, p["remove"]);
        package.unlessPresent = kitFiles(path, p["unless-present"]);
        package.resources = kitResources(path, p["resources"]);
        package.place = placeOf(path, p);
        kit.packages.push_back(package);
    }

    // Bundles name packages; every name of the Custom Install list is told apart.
    std::map<std::string, std::size_t> packageIndex;
    std::set<std::string> listed;
    for (std::size_t k = 0; k < kit.packages.size(); ++k)
        if (!listed.insert(kit.packages[k].name).second)
            packageIndex.erase(kit.packages[k].name); // ambiguous for a bundle
        else
            packageIndex[kit.packages[k].name] = k;
    for (const YAML::Node& b : doc["bundles"]) {
        KitBundle bundle;
        bundle.name = macRoman(path, b["name"]);
        bundle.description = optional(path, b["easy-install-text"]);
        bundle.about = kitAbout(path, b["about"]);
        bundle.place = placeOf(path, b);
        if (!listed.insert(bundle.name).second)
            throw Error(where(bundle.place) + "\"" + macRomanToUtf8(bundle.name)
                        + "\" is already the name of a package or a bundle");
        for (const YAML::Node& name : b["packages"]) {
            auto found = packageIndex.find(macRoman(path, name));
            if (found == packageIndex.end())
                throw Error(where(placeOf(path, name)) + "no package, or several, is named \""
                            + name.as<std::string>() + "\"");
            if (std::find(bundle.packages.begin(), bundle.packages.end(), found->second) != bundle.packages.end())
                throw Error(where(placeOf(path, name)) + "\"" + name.as<std::string>() + "\" is already in this bundle");
            bundle.packages.push_back(found->second);
        }
        kit.bundles.push_back(bundle);
    }
    for (const YAML::Node& r : doc["requires"]) {
        KitRequirement requirement;
        requirement.place = placeOf(path, r);
        requirement.file = {macRoman(path, r["name"]), "", r["folder"].as<std::string>(), optional(path, r["subfolder"]),
                            requirement.place, ""};
        requirement.version = versVersion(r["min-version"].as<std::string>());
        if (r["when-system-before"])
            requirement.beforeSystem = versVersion(r["when-system-before"].as<std::string>());
        requirement.message = macRoman(path, r["message"]);
        kit.requirements.push_back(requirement);
    }
    if (const YAML::Node easy = doc["easy-install-bundle"]) {
        const std::string name = macRoman(path, easy);
        for (std::size_t k = 0; k < kit.bundles.size(); ++k)
            if (kit.bundles[k].name == name)
                kit.easyInstall = static_cast<int>(k);
        if (kit.easyInstall < 0)
            throw Error(where(placeOf(path, easy)) + "no bundle is named \"" + easy.as<std::string>() + "\"");
    }
    if (const YAML::Node disk = doc["disk"]) {
        kit.disk.place = placeOf(path, disk);
        kit.disk.packagesFolder = optional(path, disk["packages-folder"]);
        for (const YAML::Node& d : disk["documents"])
            kit.disk.documents.push_back({macRoman(path, d["name"]), d["source"].as<std::string>(), placeOf(path, d)});
        for (const YAML::Node& f : disk["folders"]) {
            KitDiskFolder folder{macRoman(path, f["name"]), f["source"] ? f["source"].as<std::string>() : "", {}, placeOf(path, f)};
            for (const YAML::Node& r : f["renamed-files"])
                if (!folder.rename.emplace(macRoman(path, r["from"]), macRoman(path, r["name"])).second)
                    throw Error(where(placeOf(path, r)) + "renamed-files: \"" + r["from"].as<std::string>()
                                + "\" is renamed twice");
            kit.disk.folders.push_back(folder);
        }
        for (const YAML::Node& row : disk["icons"]) {
            kit.disk.icons.emplace_back();
            for (const YAML::Node& name : row)
                kit.disk.icons.back().push_back(macRoman(path, name));
        }
    }
    return kit;
}

} // namespace makeinstaller
