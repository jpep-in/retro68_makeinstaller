// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <stdexcept>

namespace makeinstaller {

// Error in an input or an operation, with a message for the user.
struct Error : std::runtime_error {
    using std::runtime_error::runtime_error;
};

} // namespace makeinstaller
