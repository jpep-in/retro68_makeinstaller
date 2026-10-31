# SPDX-License-Identifier: GPL-3.0-or-later
"""Writes a MacBinary II file from a file of a mounted HFS or HFS+ volume
on macOS: data fork, resource fork (..namedfork/rsrc) and Finder info
(com.apple.FinderInfo extended attribute).

Usage: python3 -I prototypes/macbinary.py SOURCE OUTPUT.bin [NAME]

NAME is the Mac name written in the header (default: the source file name,
encoded in MacRoman). The CRC (CCITT, polynomial 0x1021) covers bytes 0 to
123 of the header, after the version bytes 122 and 123 are set.

Creation and modification dates (offsets 91 and 95) come from st_birthtime
and st_mtime, converted to seconds since 1 January 1904 without any time
zone shift: an HFS+ volume stores GMT, a classic HFS volume local time, so
the result may differ from the original HFS date by the zone offset.
"""
import os
import struct
import subprocess
import sys


def finder_info(path):
    out = subprocess.run(["xattr", "-px", "com.apple.FinderInfo", path],
                         capture_output=True, text=True).stdout
    raw = bytes.fromhex(out.replace(" ", "").replace("\n", ""))
    return raw.ljust(32, b"\0")


def crc_ccitt(data):
    crc = 0
    for b in data:
        crc ^= b << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if crc & 0x8000 else (crc << 1) & 0xFFFF
    return crc


MAC_EPOCH_OFFSET = 2082844800   # seconds from 1904-01-01 to 1970-01-01


def macbinary(data, rsrc, name, info, created=0, modified=0):
    h = bytearray(128)
    raw_name = name.encode("mac_roman")[:63]
    h[1] = len(raw_name)
    h[2:2 + len(raw_name)] = raw_name
    h[65:73] = info[:8]                 # type, creator
    h[73] = info[8] & ~0x01             # Finder flags, high byte (not "on desk")
    h[101] = info[9]                    # Finder flags, low byte
    struct.pack_into(">ll", h, 83, len(data), len(rsrc))
    struct.pack_into(">LL", h, 91, created, modified)
    h[122] = h[123] = 0x81              # MacBinary II
    struct.pack_into(">H", h, 124, crc_ccitt(h[:124]))
    pad = lambda b: b + b"\0" * (-len(b) % 128)
    return bytes(h) + pad(data) + pad(rsrc)


if __name__ == "__main__":
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    src, dst = sys.argv[1], sys.argv[2]
    name = sys.argv[3] if len(sys.argv) > 3 else os.path.basename(src)
    data = open(src, "rb").read()
    try:
        rsrc = open(src + "/..namedfork/rsrc", "rb").read()
    except OSError:
        rsrc = b""
    st = os.stat(src)
    created = int(getattr(st, "st_birthtime", st.st_mtime)) + MAC_EPOCH_OFFSET
    modified = int(st.st_mtime) + MAC_EPOCH_OFFSET
    open(dst, "wb").write(macbinary(data, rsrc, name, finder_info(src), created, modified))
