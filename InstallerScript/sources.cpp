// SPDX-License-Identifier: GPL-3.0-or-later
#include "sources.h"

#include "error.h"
#include "macroman.h"

#include <cctype>
#include <filesystem>
#include <map>
#include <set>

namespace makeinstaller {

std::string folded(std::string name)
{
    for (char& c : name)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return name;
}

std::string sourcePath(const KitFile& f, const std::string& kitPath)
{
    return (std::filesystem::path(kitPath).parent_path() / f.source).lexically_normal().string();
}

std::vector<SourceFile> readSources(const Kit& kit, const std::string& kitPath)
{
    std::vector<SourceFile> sources;
    std::set<std::string> paths;
    std::map<std::string, std::string> byDiskName; // folded name -> source, as the kit writes it
    for (const KitPackage& p : kit.packages)
        for (const KitFile& f : p.files) {
            SourceFile s{f.source, sourcePath(f, kitPath), f.name, {}, f.place};
            if (!paths.insert(s.path).second)
                continue;
            if (auto [other, added] = byDiskName.emplace(folded(f.name), f.source); !added)
                throw Error(where(f.place) + f.source + " and " + other->second + " would both be \""
                            + macRomanToUtf8(f.name) + "\" on the distribution disk");
            try {
                s.file = readMacBinary(readFileBytes(s.path));
            } catch (const Error& e) {
                throw Error(where(f.place) + f.source + ": " + e.what());
            }
            sources.push_back(std::move(s));
        }
    return sources;
}

} // namespace makeinstaller
