/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The version of Hello: the script compares it with the copy on the target
   disk, and never replaces a newer one. */
#include "MacTypes.r"

resource 'vers' (1) {
    0x01, 0x00, release, 0x00, verUS,
    "1.0",
    "1.0, the example of retro68_makeinstaller"
};
