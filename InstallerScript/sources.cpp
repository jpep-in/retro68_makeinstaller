// SPDX-License-Identifier: GPL-3.0-or-later
#include "sources.h"

#include "error.h"
#include "macroman.h"

#include <cctype>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>

namespace makeinstaller {

std::string folded(std::string name)
{
    for (char& c : name)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return name;
}

std::vector<std::string> sourceFolders(const std::string& kitPath, const std::vector<std::string>& folders)
{
    if (!folders.empty())
        return folders;
    const std::string folder = std::filesystem::path(kitPath).parent_path().string();
    return {folder.empty() ? "." : folder};
}

std::string sourcePath(const std::string& source, const Place& place, const std::vector<std::string>& folders)
{
    if (std::filesystem::path(source).is_absolute())
        return std::filesystem::path(source).lexically_normal().string();
    std::string searched;
    for (const std::string& folder : folders) {
        const std::filesystem::path path = (std::filesystem::path(folder) / source).lexically_normal();
        if (std::filesystem::exists(path))
            return path.string();
        searched += (searched.empty() ? "" : ", ") + folder;
    }
    throw Error(where(place) + source + ": not found in " + searched);
}

std::vector<SourceFile> readSources(const Kit& kit, const std::vector<std::string>& folders)
{
    std::vector<SourceFile> sources;
    std::set<std::string> paths;
    std::map<std::string, std::string> byDiskName; // folded name -> source, as the kit writes it
    // DISK_NAME is empty for a file that only holds resources.
    auto add = [&](const std::string& source, const std::string& diskName, const Place& place) {
        SourceFile s{source, sourcePath(source, place, folders), diskName, {}, place};
        if (!paths.insert(s.path).second)
            return;
        try {
            s.file = readMacBinary(readFileBytes(s.path));
        } catch (const Error& e) {
            throw Error(where(place) + source + ": " + e.what());
        }
        if (s.diskName.empty())
            s.diskName = s.file.name;
        if (auto [other, added] = byDiskName.emplace(folded(s.diskName), source); !added)
            throw Error(where(place) + source + " and " + other->second + " would both be \""
                        + macRomanToUtf8(s.diskName) + "\" on the distribution disk");
        sources.push_back(std::move(s));
    };
    for (const KitPackage& p : kit.packages) {
        for (const KitFile& f : p.files)
            add(f.source, f.name, f.place);
        for (const KitResource& r : p.resources)
            add(r.source, "", r.place);
    }
    return sources;
}

std::string diskPath(const Kit& kit, const SourceFile& source)
{
    return kit.name + ":" + (kit.disk.packagesFolder.empty() ? "" : kit.disk.packagesFolder + ":") + source.diskName;
}

// shortcut: only spaces and '#' are escaped; escape '$' and '\' as well
// when a path needs them.
void writeDepfile(const std::string& path, const std::string& target, const std::vector<std::string>& inputs)
{
    auto escaped = [](const std::string& name) {
        std::string e;
        for (char c : name) {
            if (c == ' ' || c == '#')
                e += '\\';
            e += c;
        }
        return e;
    };
    std::ofstream depfile(path, std::ios::binary);
    depfile << escaped(target) << ":";
    for (const std::string& input : inputs)
        depfile << " \\\n  " << escaped(input);
    depfile << "\n";
    if (depfile.close(), !depfile)
        throw Error(path + ": cannot write");
}

} // namespace makeinstaller
