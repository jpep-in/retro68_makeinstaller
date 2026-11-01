// SPDX-License-Identifier: GPL-3.0-or-later
#include "kit.h"

#include "error.h"
#include "macroman.h"

#include <cctype>
#include <sstream>
#include <valijson/adapters/yaml_cpp_adapter.hpp>
#include <valijson/schema.hpp>
#include <valijson/schema_parser.hpp>
#include <valijson/validator.hpp>
#include <yaml-cpp/yaml.h>

namespace makeinstaller {

extern const char* const kKitSchema; // schema/macinstaller.schema.json, built in by CMake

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
                         entry["folder"].as<std::string>(), optional(file, entry["path"]), placeOf(file, entry)});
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
        r.version = entry["version"].as<std::string>();
        r.byName = entry["by-name"] && entry["by-name"].as<bool>();
        if (r.byName && r.name.empty())
            throw Error(where(r.place) + "by-name needs the resource's name");
        resources.push_back(r);
    }
    return resources;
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
    if (const YAML::Node splash = doc["splash"]) {
        const YAML::Node bw = splash["black-and-white"], color = splash["color"];
        kit.splash = {bw.as<std::string>(), placeOf(path, bw)};
        if (color)
            kit.colorSplash = {color.as<std::string>(), placeOf(path, color)};
    }
    for (const YAML::Node& p : doc["packages"]) {
        KitPackage package;
        package.name = macRoman(path, p["name"]);
        package.description = optional(path, p["description"]);
        package.restart = p["restart"] && p["restart"].as<bool>();
        package.files = kitFiles(path, p["files"]);
        package.removals = kitFiles(path, p["remove"]);
        package.resources = kitResources(path, p["resources"]);
        package.place = placeOf(path, p);
        kit.packages.push_back(package);
    }
    return kit;
}

} // namespace makeinstaller
