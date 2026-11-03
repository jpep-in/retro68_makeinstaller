# SPDX-License-Identifier: GPL-3.0-or-later
"""Reads files of a target disk after a run (partitioned image).

Usage: python3 -I readtarget.py IMAGE WORKDIR [NAME...]
Prints the listing of the root, then for each named file (Payload by
default) its data fork, creation and modification dates, and the first four
bytes of its 'vers' 1 and 'Mvrs' 128 resources.
"""
import datetime, os, struct, subprocess, sys

P = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
# Retro68 toolchain and Mamba checkout: RETRO68_TOOLCHAIN and MAMBA_REPO,
# beside this repository by default.
T = os.path.join(os.environ.get("RETRO68_TOOLCHAIN", os.path.join(P, "..", "Retro68-build", "toolchain")), "bin") + "/"
img, work = sys.argv[1], sys.argv[2]
names = sys.argv[3:] or ["Payload"]
env = dict(os.environ, HOME=work)
r = subprocess.run([T + "hmount", img, "1"], env=env, capture_output=True)
if r.returncode:
    sys.exit("cannot mount: " + r.stderr.decode())
ls = subprocess.run([T + "hls", "-la"], env=env, capture_output=True).stdout.decode("mac_roman")
print(ls.strip())
day = lambda t: (datetime.datetime(1904, 1, 1) + datetime.timedelta(seconds=t)).isoformat(" ")


def resource(rsrc, rtype, rid):
    """First four bytes of a resource, as hex, or "none"."""
    if len(rsrc) < 16:
        return "none"
    doff, moff = struct.unpack_from(">ll", rsrc)
    tlist = struct.unpack_from(">h", rsrc, moff + 24)[0]
    for t in range(struct.unpack_from(">h", rsrc, moff + tlist)[0] + 1):
        rt, n, ref = struct.unpack_from(">4shh", rsrc, moff + tlist + 2 + 8 * t)
        for r in range(n + 1):
            i, noff, attr = struct.unpack_from(">hhL", rsrc, moff + tlist + ref + 12 * r)
            if rt == rtype and i == rid:
                o = doff + (attr & 0xFFFFFF)
                return rsrc[o + 4:o + 8].hex()
    return "none"


for name in names:
    mbin = subprocess.run([T + "hcopy", "-m", ":" + name, "-"], env=env, capture_output=True).stdout
    if len(mbin) < 128:
        print(f"{name}: absent")
        continue
    dl, rl = struct.unpack_from(">ll", mbin, 83)
    c, m = struct.unpack_from(">LL", mbin, 91)
    rsrc = mbin[128 + ((dl + 127) // 128) * 128:][:rl]
    print(f"{name}: {mbin[128:128 + dl].decode('mac_roman').strip()!r}")
    print(f"    created {day(c)}, modified {day(m)}, vers 1 {resource(rsrc, b'vers', 1)},"
          f" Mvrs 128 {resource(rsrc, b'Mvrs', 128)}")
subprocess.run([T + "humount"], env=env)
