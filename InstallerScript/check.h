// SPDX-License-Identifier: GPL-3.0-or-later
// Checks of a compiled script, read back from its bytes: what the Installer
// will see, whatever wrote it.
#pragma once

#include "resourcefork.h"

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace makeinstaller {

struct CheckResult {
    std::vector<std::string> errors;
    std::vector<std::string> warnings;
};

// Checks the references between the script's resources and the rules of
// profile P1 that its bytes show (PLAN.md, sections 3 and 7.3). DECLARED,
// when not empty, lists the resources the Rez source declares: each must
// be in the script, so that Rez cannot drop one silently.
CheckResult checkScript(const std::vector<Resource>& script,
                        const std::vector<std::pair<std::uint32_t, int>>& declared = {});

} // namespace makeinstaller
