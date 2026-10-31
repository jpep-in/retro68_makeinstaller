# SPDX-License-Identifier: GPL-3.0-or-later
"""Decompresses a resource compressed with Apple's 'dcmp' 2 (header
$A89F6572, header version 9, dcmp ID 2), as found in System 7.0 to 7.1.

Usage: python3 -I prototypes/dcmp2.py FILE.bin TYPE ID [TABLE.bin]

FILE.bin is a MacBinary file. Streams whose flags do not include a custom
table need the 256-word default table of 'dcmp' 2: 512 bytes taken at
offset $D6 of the 'dcmp' 2 resource of System 7.1 (TABLE.bin). The output
is written to stdout.

Stream layout as observed (not documented by Apple): after the 18-byte
header, the parameters are an unused word, the table size minus one and a
flag byte; bit 0 = custom table follows, bit 1 = tagged. Tagged data is a
sequence of tag bytes; each bit, most significant first, selects either a
table word (one index byte) or a literal word (two bytes). An odd final
byte is copied as is.
"""
import struct
import sys


def resource(path, rtype, rid):
    raw = open(path, "rb").read()
    dlen, rlen = struct.unpack_from(">ll", raw, 83)
    rsrc = raw[128 + ((dlen + 127) // 128) * 128:][:rlen]
    doff, moff = struct.unpack_from(">ll", rsrc)
    tlist = struct.unpack_from(">h", rsrc, moff + 24)[0]
    for t in range(struct.unpack_from(">h", rsrc, moff + tlist)[0] + 1):
        rt, n, ref = struct.unpack_from(">4shh", rsrc, moff + tlist + 2 + 8 * t)
        if rt != rtype.encode("mac_roman"):
            continue
        for r in range(n + 1):
            i, noff, attr = struct.unpack_from(">hhL", rsrc, moff + tlist + ref + 12 * r)
            if i == rid:
                o = doff + (attr & 0xFFFFFF)
                return rsrc[o + 4:o + 4 + struct.unpack_from(">l", rsrc, o)[0]]
    raise KeyError(f"'{rtype}' {rid}")


def dcmp2(d, default_table=None):
    assert d[:4] == bytes.fromhex("a89f6572"), "not a compressed resource"
    hlen, version, attr, ulen = struct.unpack_from(">HBBL", d, 4)
    dcmp_id, _, count_m1, flags = struct.unpack_from(">hHBB", d, 12)
    assert version == 9 and dcmp_id == 2, (version, dcmp_id)
    p = hlen
    if flags & 1:
        table = [d[p + 2 * k:p + 2 * k + 2] for k in range(count_m1 + 1)]
        p += 2 * (count_m1 + 1)
    else:
        assert default_table, "default table needed"
        table = [default_table[2 * k:2 * k + 2] for k in range(256)]
    out = bytearray()
    even = ulen - (ulen & 1)
    if flags & 2:
        while len(out) < even:
            tag = d[p]
            p += 1
            for bit in range(7, -1, -1):
                if len(out) >= even:
                    break
                if tag >> bit & 1:
                    out += table[d[p]]
                    p += 1
                else:
                    out += d[p:p + 2]
                    p += 2
    else:
        while len(out) < even:
            out += table[d[p]]
            p += 1
    if ulen & 1:
        out += d[p:p + 1]
    return bytes(out[:ulen])


if __name__ == "__main__":
    if len(sys.argv) < 4:
        sys.exit(__doc__)
    table = open(sys.argv[4], "rb").read() if len(sys.argv) > 4 else None
    sys.stdout.buffer.write(dcmp2(resource(sys.argv[1], sys.argv[2], int(sys.argv[3])), table))
