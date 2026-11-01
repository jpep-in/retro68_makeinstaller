// SPDX-License-Identifier: GPL-3.0-or-later
// The Installer script of a kit, written as Rez source for InstallerScriptTypes.r.
#pragma once

#include "kit.h"

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace makeinstaller {

struct ScriptSource {
    std::string rez;                   // UTF-8, its strings in escaped MacRoman
    std::vector<std::string> warnings; // UTF-8
    std::vector<std::pair<std::uint32_t, int>> resources; // type and ID of each resource declared
    std::vector<std::string> sourcePaths;                  // on the host, each once
};

// Reads the kit's source files and writes the script's resources, with the
// rules of the protection contract (PLAN.md, section 3). Each source file
// lies at the root of the distribution disk, which bears the kit's name,
// under the name of the file it installs. FOLDERS are where its relative
// sources are looked for (sourceFolders). Throws Error for a kit that
// profile P1 does not cover.
ScriptSource writeScriptSource(const Kit& kit, const std::string& kitPath, const std::vector<std::string>& folders);

} // namespace makeinstaller
