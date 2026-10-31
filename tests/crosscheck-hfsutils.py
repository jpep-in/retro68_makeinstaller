# SPDX-License-Identifier: GPL-3.0-or-later
"""Cross-checks the HFS layer against hfsutils, an independent MacBinary
reader and writer built on the same libhfs, in both directions:

  1. hfs-roundtrip writes a volume, hcopy -m extracts each file, and the
     extracted MacBinary must equal its source;
  2. hformat and hcopy -m write a volume, and hfs-roundtrip check must read
     each file equal to its source.

Usage: python3 -I tests/crosscheck-hfsutils.py TOOLCHAIN BUILD WORK FILE.bin...
TOOLCHAIN is the Retro68 toolchain (bin/hcopy...), BUILD the CMake build
folder (hfs-roundtrip), WORK an empty work folder. Files whose Mac names
clash (HFS ignores case) go to separate volumes.
"""
import os, subprocess, sys

toolchain, build, work, files = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4:]
tool = os.path.join(build, "hfs-roundtrip")
os.makedirs(work, exist_ok=True)
env = dict(os.environ, HOME=work)  # hfsutils keeps its current volume in $HOME/.hcwd


def hfs(*args):
    subprocess.run([os.path.join(toolchain, "bin", args[0]).encode(), *args[1:]], env=env, check=True,
                   capture_output=True)


def mac_name(path):
    header = open(path, "rb").read(128)
    return header[2:2 + header[1]]


def crc16(data):
    crc = 0
    for byte in data:
        crc ^= byte << 8
        for _ in range(8):
            crc = (crc << 1 ^ 0x1021 if crc & 0x8000 else crc << 1) & 0xFFFF
    return crc


def as_hcopy_writes(path, k):
    """The source as hcopy -m stores it: it clears hasBeenInited ($0100),
    as MacBinary II recommends, where hfs-roundtrip keeps every flag."""
    b = bytearray(open(path, "rb").read())
    b[73] &= ~0x01
    b[124:126] = crc16(b[:124]).to_bytes(2, "big")
    expected = os.path.join(work, f"expected-{k}.bin")
    open(expected, "wb").write(b)
    return expected


groups = []
for path in files:
    key = mac_name(path).decode("mac_roman").lower()
    group = next((g for g in groups if key not in g), None)
    if group is None:
        group = {}
        groups.append(group)
    group[key] = path

failures = 0
for i, group in enumerate(groups):
    paths = list(group.values())
    kilobytes = max(800, sum(os.path.getsize(p) for p in paths) * 5 // 4 // 1024 + 400)  # libhfs minimum: 800K

    ours = os.path.join(work, f"ours-{i}.dsk")
    result = subprocess.run([tool, "write", ours, str(kilobytes), f"Ours {i}", *paths])
    failures += result.returncode != 0
    hfs("hmount", ours)
    for k, path in enumerate(paths):
        extracted = os.path.join(work, f"extracted-{i}-{k}.bin")
        hfs("hcopy", "-m", b":" + mac_name(path), extracted)
        print("hcopy reads ours:", end=" ", flush=True)
        failures += subprocess.run([tool, "same", path, extracted]).returncode != 0
    hfs("humount")

    theirs = os.path.join(work, f"theirs-{i}.dsk")
    with open(theirs, "wb") as f:
        f.truncate(kilobytes * 1024)
    hfs("hformat", "-l", f"Theirs {i}", theirs)
    for path in paths:
        hfs("hcopy", "-m", path, b":" + mac_name(path))
    hfs("humount")
    print("ours reads hcopy:")
    expected = [as_hcopy_writes(p, f"{i}-{k}") for k, p in enumerate(paths)]
    failures += subprocess.run([tool, "check", theirs, *expected]).returncode != 0

print(f"{len(files)} files, {len(groups)} volume pairs, {failures} failure(s)")
sys.exit(1 if failures else 0)
