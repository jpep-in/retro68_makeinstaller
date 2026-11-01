# SPDX-License-Identifier: GPL-3.0-or-later
"""Checks the distribution disks that MakeInstaller writes: reads them back
with hfsutils, independent of libhfs as MakeInstaller calls it, and checks
that a stale script, a file too large for a fixed size, a file that is not
the Installer, and two files of one name are refused.

Usage: python3 -I tests/check-disk.py INSTALLERSCRIPT MAKEINSTALLER REZ WORK_FOLDER
hfsutils (hmount, hls, hcopy) is looked for beside REZ.
"""
import importlib.util
import os
import struct
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
spec = importlib.util.spec_from_file_location("macbinary", f"{ROOT}/prototypes/macbinary.py")
mb = importlib.util.module_from_spec(spec)
spec.loader.exec_module(mb)

tool, maker, rez, work = sys.argv[1:5]
hfsutils = os.path.dirname(rez)
os.makedirs(work, exist_ok=True)
env = dict(os.environ, HOME=work)  # hfsutils keeps its current volume in $HOME/.hcwd
failures = 0


def check(ok, what):
    global failures
    if not ok:
        print("FAIL", what)
        failures += 1


def macbinary(name, data, file_type, creator, vers=None):
    """A MacBinary file written by Rez, with a 'vers' 1 resource if given."""
    with open(f"{work}/{name}.data", "wb") as f:
        f.write(data)
    with open(f"{work}/{name}.r", "w") as f:
        if vers:
            f.write(f"data 'vers' (1) {{ $\"{vers} 0000 0332 2E30 0332 2E30\" }};\n")
    subprocess.run([rez, f"{work}/{name}.r", "--data", f"{work}/{name}.data", "-o", f"{work}/{name}.bin",
                    "-t", file_type, "-c", creator], check=True)


def run(*args):
    return subprocess.run(list(args), capture_output=True, text=True)


def listing(image, partition):
    """Name, type/creator and Finder flags of each file at the root, by hfsutils."""
    subprocess.run([f"{hfsutils}/hmount", image, str(partition)], env=env, check=True, capture_output=True)
    names = run_env(f"{hfsutils}/hls", "-1")
    files = {}
    for name in names:
        raw = subprocess.run([f"{hfsutils}/hcopy", "-m", f":{name}", "-"], env=env, capture_output=True).stdout
        files[name] = (raw[65:73].decode("mac_roman"), raw[73], struct.unpack_from(">ll", raw, 83))
    subprocess.run([f"{hfsutils}/humount"], env=env, check=True)
    return files


def run_env(*args):
    return subprocess.run(list(args), env=env, capture_output=True, text=True, check=True).stdout.split("\n")[:-1]


def kit(text, name="kit.yaml"):
    with open(f"{work}/{name}", "w") as f:
        f.write(text)
    return f"{work}/{name}"


macbinary("Installer", b"not really the Installer", "APPL", "kajr")
raw = bytearray(open(f"{work}/Installer.bin", "rb").read())
raw[73] |= 0x01   # hasBeenInited, as on a disk a Finder has seen
raw[101] |= 0x01  # isOnDesk
struct.pack_into(">H", raw, 124, mb.crc_ccitt(bytes(raw[:124])))
open(f"{work}/Installer.bin", "wb").write(raw)
macbinary("Payload", b"Payload\r", "TEXT", "ttxt", "0200 8000")
macbinary("Big", b"\0" * 900000, "TEXT", "ttxt", "0100 8000")
KIT = kit("""\
name: Test Kit
packages:
  - name: Payload
    files: [{ name: Payload, source: Payload.bin, folder: target-disk }]
""")
check(run(tool, KIT, "-o", f"{work}/Kit Script.bin").returncode == 0, "script written")
SCRIPT = f"{work}/Kit Script.bin"

# A partitioned image to take the driver from: Driver Descriptor Map, one
# map entry for an Apple_HFS partition at block 2, one block of volume.
template = bytearray(3 * 512)
template[0:2] = b"ER"
struct.pack_into(">2sxxLLL", template, 512, b"PM", 1, 2, 1)
template[512 + 48:512 + 57] = b"Apple_HFS"
open(f"{work}/template.hda", "wb").write(template)

result = run(maker, KIT, "--installer", f"{work}/Installer.bin", "--script", SCRIPT, "-o", f"{work}/disk.dsk")
check(result.returncode == 0, f"disk written: {result.stderr}")
check(os.path.getsize(f"{work}/disk.dsk") == 819200 and not os.path.exists(f"{work}/disk.dsk.partial"),
      "800K volume, no partial file left")
files = listing(f"{work}/disk.dsk", 0)
check(sorted(files) == ["Installer", "Kit Script", "Payload"], f"files at the root: {sorted(files)}")
check(files.get("Payload", ("",))[0] == "TEXTttxt" and files.get("Kit Script", ("",))[0] == "kajrkajr",
      "types and creators")
check(all(flags & 0x01 == 0 for _, flags, _ in files.values()), "hasBeenInited cleared")
check(files.get("Installer", ("", 0, (0, 0)))[2][0] == len(b"not really the Installer"), "data fork of the Installer")

result = run(maker, KIT, "--installer", f"{work}/Installer.bin", "--script", SCRIPT, "-o", f"{work}/disk.hda",
             "--driver-from", f"{work}/template.hda")
check(result.returncode == 0, f"partitioned disk written: {result.stderr}")
hda = open(f"{work}/disk.hda", "rb").read()
check(hda[:2] == b"ER" and hda[1024:] == open(f"{work}/disk.dsk", "rb").read(),
      "map of the template, then the volume at its Apple_HFS partition")
check(struct.unpack_from(">L", hda, 4)[0] == 2 + 1600
      and struct.unpack_from(">L", hda, 512 + 12)[0] == struct.unpack_from(">L", hda, 512 + 84)[0] == 1600,
      "disk and partition sizes follow the volume")
check(sorted(listing(f"{work}/disk.hda", 1)) == ["Installer", "Kit Script", "Payload"], "partition read back")

BIG = kit("""\
name: Test Kit
packages:
  - name: Big
    files: [{ name: Big, source: Big.bin, folder: target-disk }]
""", "big.yaml")
check(run(tool, BIG, "-o", f"{work}/Big Script.bin").returncode == 0, "script of the large kit written")
result = run(maker, BIG, "--installer", f"{work}/Installer.bin", "--script", f"{work}/Big Script.bin",
             "-o", f"{work}/big.dsk")
check(result.returncode == 0 and os.path.getsize(f"{work}/big.dsk") > 819200, f"automatic size grows: {result.stderr}")
result = run(maker, BIG, "--installer", f"{work}/Installer.bin", "--script", f"{work}/Big Script.bin",
             "-o", f"{work}/big800.dsk", "--size", "800K")
check(result.returncode == 3 and "do not fit on a disk of 800K" in result.stderr
      and not os.path.exists(f"{work}/big800.dsk") and not os.path.exists(f"{work}/big800.dsk.partial"),
      f"fixed size too small refused, nothing left: {result.stderr.strip()}")

result = run(maker, KIT, "--installer", f"{work}/Payload.bin", "--script", SCRIPT, "-o", f"{work}/x.dsk")
check(result.returncode == 3 and "not Apple's Installer" in result.stderr, f"wrong Installer refused: {result.stderr}")
SAME = kit("""\
name: Test Kit
packages:
  - name: Payload
    files: [{ name: Installer, source: Payload.bin, folder: target-disk }]
""", "same.yaml")
run(tool, SAME, "-o", f"{work}/Same Script.bin")
result = run(maker, SAME, "--installer", f"{work}/Installer.bin", "--script", f"{work}/Same Script.bin",
             "-o", f"{work}/x.dsk")
check(result.returncode == 3 and "two files would be named \"Installer\"" in result.stderr,
      f"name taken by the Installer refused: {result.stderr}")

macbinary("Payload", b"Payload, rebuilt\r", "TEXT", "tttt", "0200 8000")  # another creator than in the script
result = run(maker, KIT, "--installer", f"{work}/Installer.bin", "--script", SCRIPT, "-o", f"{work}/x.dsk")
check(result.returncode == 2 and "changed since the script was written" in result.stderr,
      f"stale script refused: {result.stderr}")

print("failed" if failures else "all checks passed")
sys.exit(1 if failures else 0)
