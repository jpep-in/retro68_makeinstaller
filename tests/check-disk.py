# SPDX-License-Identifier: GPL-3.0-or-later
"""Checks the distribution disks that MakeInstaller writes: reads them back
with hfsutils, independent of libhfs as MakeInstaller calls it, checks the
layout that a kit's "disk" key sets and the folders it fills from disk
images in each format, and checks that a stale script, a file too large for
a fixed size, a file that is not the Installer, two files of one name, an
incomplete layout, a file named after its volume and a file that is not an
image are refused.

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


def macbinary(name, data, file_type, creator, vers=None, resources=""):
    """A MacBinary file written by Rez, with a 'vers' 1 resource if given,
    and the resources that the Rez text RESOURCES describes."""
    with open(f"{work}/{name}.data", "wb") as f:
        f.write(data)
    with open(f"{work}/{name}.r", "w") as f:
        if vers:
            f.write(f"data 'vers' (1) {{ $\"{vers} 0000 0332 2E30 0332 2E30\" }};\n")
        f.write(resources)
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


def finder_info(image):
    """Finder information of every file and folder, read from the catalog
    B-tree directly, since hfsutils does not show icon positions: path from
    the root (":" for the root itself) -> (flags, (v, h), window rectangle
    and view for a folder, or None for a file). Enough for the small
    volumes of this test: the catalog lies in its first extent."""
    disk = open(image, "rb").read()
    mdb = disk[1024:1536]
    block_size, first_block = struct.unpack_from(">L", mdb, 0x14)[0], struct.unpack_from(">H", mdb, 0x1C)[0]
    start = first_block * 512 + struct.unpack_from(">H", mdb, 0x96)[0] * block_size
    node = lambda n: disk[start + n * 512:start + (n + 1) * 512]
    leaf = struct.unpack_from(">L", node(0), 14 + 10)[0]  # bthFNode
    names, info = {}, {}
    while leaf:
        data = node(leaf)
        for k in range(struct.unpack_from(">H", data, 10)[0]):
            at = struct.unpack_from(">H", data, 510 - 2 * k)[0]
            parent = struct.unpack_from(">L", data, at + 2)[0]
            name = data[at + 7:at + 7 + data[at + 6]].decode("mac_roman")
            rec = at + 1 + data[at] + (1 + data[at]) % 2  # key, padded to a word
            if data[rec] == 1:  # folder: DInfo at 22
                folder_id = struct.unpack_from(">L", data, rec + 6)[0]
                names[folder_id] = (parent, name)
                rect = struct.unpack_from(">4h", data, rec + 22)
                flags, v, h, view = struct.unpack_from(">HhhH", data, rec + 30)
                info[(parent, name)] = (flags, (v, h), rect, view)
            elif data[rec] == 2:  # file: FInfo at 4
                flags, v, h = struct.unpack_from(">Hhh", data, rec + 12)
                info[(parent, name)] = (flags, (v, h), None, None)
        leaf = struct.unpack_from(">L", data, 0)[0]  # fLink

    def path(parent, name):
        return name if parent == 2 else path(*names[parent]) + ":" + name
    return {path(p, n) if p != 1 else ":": v for (p, n), v in info.items()}


def kit(text, name="kit.yaml"):
    with open(f"{work}/{name}", "w") as f:
        f.write(text)
    return f"{work}/{name}"


# A bundle, as the real Installer has, without the Finder's hasBundle flag.
macbinary("Installer", b"not really the Installer", "APPL", "kajr", resources="data 'BNDL' (128) { $\"6B616A72 0000 0000\" };\n")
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
# The two volumes differ only by their dates, written a second apart at times.
check(hda[:2] == b"ER" and hda[1024 + 1024:1024 + 1026] == b"BD"
      and len(hda) - 1024 == os.path.getsize(f"{work}/disk.dsk"),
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

# Layout: the kit's files in a folder, a text document, an empty folder,
# and the icons in two rows.
with open(f"{work}/Read Me.txt", "w", encoding="utf-8") as f:
    f.write("Caf\u00e9\nsecond line\n")
LAID = kit("""\
name: Test Kit
packages:
  - name: Payload
    files: [{ name: Payload, source: Payload.bin, folder: target-disk }]
disk:
  packages-folder: Files
  documents: [{ name: Read Me, source: Read Me.txt }]
  folders: [{ name: Extras }]
  icons:
    - [Installer, Laid Script, Read Me]
    - [Extras, Files]
""", "laid.yaml")
check(run(tool, LAID, "-o", f"{work}/Laid Script.bin", "--rez", f"{work}/Laid Script.r").returncode == 0,
      "script of the laid-out kit written")
check('"Test Kit:Files:Payload"' in open(f"{work}/Laid Script.r", encoding="utf-8").read(),
      "the script looks for the kit's file in its folder")
result = run(maker, LAID, "--installer", f"{work}/Installer.bin", "--script", f"{work}/Laid Script.bin",
             "-o", f"{work}/laid.dsk")
check(result.returncode == 0, f"laid-out disk written: {result.stderr}")
subprocess.run([f"{hfsutils}/hmount", f"{work}/laid.dsk"], env=env, check=True, capture_output=True)
root = run_env(f"{hfsutils}/hls", "-1F")
check(sorted(root) == ["Extras:", "Files:", "Installer*", "Laid Script", "Read Me"], f"root of the laid-out disk: {root}")
check(run_env(f"{hfsutils}/hls", "-1", ":Files") == ["Payload"], "the kit's file in its folder")
readme = subprocess.run([f"{hfsutils}/hcopy", "-m", ":Read Me", "-"], env=env, capture_output=True).stdout
text = "Café\rsecond line\r".encode("mac_roman")
check(readme[65:73] == b"TEXTttxt" and readme[128:128 + len(text)] == text and readme[83:87] == struct.pack(">l", len(text)),
      "the text document in MacRoman with CR line ends, for TeachText")
subprocess.run([f"{hfsutils}/humount"], env=env, check=True)
finder = finder_info(f"{work}/laid.dsk")
placed = {p: finder[p][:2] for p in ("Installer", "Read Me", "Files", "Files:Payload")}
check(placed == {"Installer": (0x2100, (14, 50)), "Read Me": (0x0100, (14, 310)),
                 "Files": (0x0100, (86, 180)), "Files:Payload": (0x0100, (14, 50))},
      f"icons in their rows, hasBeenInited set, and hasBundle for a file with a 'BNDL': {placed}")
root, files = finder[":"][2], finder["Files"][2]
check(root[3] - root[1] == 2 * 50 + 2 * 130 + 32 + 15 and root[2] - root[0] == 14 + 72 + 32 + 28 + 20 + 15,
      f"the root window fits two rows of three icons: {root}")
check(files[3] - files[1] == 2 * 50 + 32 + 15 and files[0] > root[0], f"the folder's window fits its one icon: {files}")
views = {p: finder[p][3] for p in (":", "Files", "Extras")}
check(views == {":": 0x0100, "Files": 0x0100, "Extras": 0x0100}, f"every folder opens by icon: {views}")

for text, message in (("    - [Extras, Files, Nothing]\n", 'nothing at the root of the disk is named "Nothing"'),
                      ("    - [Extras]\n", '"Files" lies at the root but has no place in a row')):
    source = open(LAID, encoding="utf-8").read().replace("    - [Extras, Files]\n", text)
    bad = kit(source, "bad-layout.yaml")
    result = run(maker, bad, "--installer", f"{work}/Installer.bin", "--script", f"{work}/Laid Script.bin",
                 "-o", f"{work}/x.dsk")
    check(result.returncode == 3 and message in result.stderr, f"layout refused ({message}): {result.stderr.strip()}")

# A folder filled from a disk image: another installer's disk, written here
# by MakeInstaller, whose script bears the volume's name, plus a Desktop file.
OTHER = kit("""\
name: Other Installer
packages:
  - name: Payload
    files: [{ name: Payload, source: Payload.bin, folder: target-disk }]
disk:
  packages-folder: Other Files
  documents: [{ name: Read Me, source: Read Me.txt }]
  icons: [[Installer, Other Installer, Read Me, Other Files]]
""", "other.yaml")
check(run(tool, OTHER, "-o", f"{work}/Other Installer.bin").returncode == 0, "script of the other installer written")
result = run(maker, OTHER, "--installer", f"{work}/Installer.bin", "--script", f"{work}/Other Installer.bin",
             "-o", f"{work}/other.dsk")
check(result.returncode == 0, f"other installer's disk written: {result.stderr}")
with open(f"{work}/Desktop", "wb") as f:
    f.write(b"desktop")
subprocess.run([f"{hfsutils}/hmount", f"{work}/other.dsk"], env=env, check=True, capture_output=True)
subprocess.run([f"{hfsutils}/hcopy", "-r", f"{work}/Desktop", ":Desktop"], env=env, check=True)
subprocess.run([f"{hfsutils}/humount"], env=env, check=True)

# The same volume as Disk Copy 4.2, MacBinary and partitioned images.
volume = open(f"{work}/other.dsk", "rb").read()
header = bytearray(84)
header[0] = 15
header[1:16] = b"Other Installer"
struct.pack_into(">LLLLBBH", header, 64, len(volume), 0, 0, 0, 3, 0x22, 0x0100)
open(f"{work}/other.image", "wb").write(bytes(header) + volume)
open(f"{work}/other.image.bin", "wb").write(mb.macbinary(bytes(header) + volume, b"", "other.image",
                                                         b"dImgdCpy\0\0"))
open(f"{work}/other.hda", "wb").write(bytes(template[:1024]) + volume)
hda = bytearray(open(f"{work}/other.hda", "rb").read())
struct.pack_into(">L", hda, 512 + 12, len(volume) // 512)
open(f"{work}/other.hda", "wb").write(hda)

FILLED_KIT = """\
name: Test Kit
packages:
  - name: Payload
    files: [{ name: Payload, source: Payload.bin, folder: target-disk }]
disk:
  folders:
    - name: Copy
      source: SOURCE
      renamed-files: [{ from: Other Installer, name: Other Script }]
  icons: [[Installer, Filled Script, Payload], [Copy]]
"""
FILLED = kit(FILLED_KIT.replace("SOURCE", "other.dsk"), "filled.yaml")
check(run(tool, FILLED, "-o", f"{work}/Filled Script.bin").returncode == 0, "script of the filled kit written")
for source in ("other.dsk", "other.image", "other.image.bin", "other.hda"):
    filled = kit(FILLED_KIT.replace("SOURCE", source), "filled.yaml")
    result = run(maker, filled, "--installer", f"{work}/Installer.bin", "--script", f"{work}/Filled Script.bin",
                 "-o", f"{work}/filled.dsk", "--sources", work, "--depfile", f"{work}/filled.d")
    check(result.returncode == 0, f"folder filled from {source}: {result.stderr}")
    finder = finder_info(f"{work}/filled.dsk")
    inside = sorted(p for p in finder if p.startswith("Copy:"))
    check(inside == ["Copy:Installer", "Copy:Other Installer", "Copy:Other Installer:Other Files",
                     "Copy:Other Installer:Other Files:Payload", "Copy:Other Script", "Copy:Read Me"],
          f"{source}: root files in the folder, renamed, Desktop file left out, folders under the volume's name: {inside}")
    placed = {p: finder[p][1] for p in ("Copy:Installer", "Copy:Other Script", "Copy:Read Me", "Copy:Other Installer")}
    check(placed == {"Copy:Installer": (14, 50), "Copy:Other Script": (14, 180), "Copy:Read Me": (14, 310),
                     "Copy:Other Installer": (86, 50)},
          f"{source}: Installer, script and Read Me first, the folder of the sources last: {placed}")
    deep = finder["Copy:Other Installer:Other Files:Payload"]
    check(deep[:2] == (0x0100, (14, 50)), f"{source}: a deeper file keeps its Finder information: {deep[:2]}")
    copy = finder["Copy"][2]
    check(copy[3] - copy[1] == 2 * 50 + 2 * 130 + 32 + 15 and copy[2] - copy[0] == 14 + 72 + 32 + 28 + 20 + 15
          and copy[2] <= 338, f"{source}: the folder's window fits its two rows: {copy}")
    check(all(finder[p][3] == 0x0100 for p in finder if finder[p][2] is not None), f"{source}: every folder opens by icon")
depfile = open(f"{work}/filled.d", encoding="utf-8").read()
check("other.hda" in depfile and "Installer.bin" in depfile and "Payload.bin" in depfile,
      f"the depfile names the image, the Installer and the sources: {depfile}")

dsk = FILLED_KIT.replace("SOURCE", "other.dsk")
for source, message in ((dsk.replace("      renamed-files: [{ from: Other Installer, name: Other Script }]\n", ""), "bears the volume's name"),
                        (dsk.replace("name: Other Script }]", "name: Other Script }, { from: Nobody, name: X }]"),
                         "names no file at the root"),
                        (dsk.replace("name: Other Script }]", "name: Other Script }, { from: Other Files, name: X }]"),
                         "is a folder of other.dsk: what it holds is looked for by its path"),
                        (dsk.replace("name: Other Script }]", "name: Other Script }, { from: Other Installer, name: X }]"),
                         "is renamed twice"),
                        (FILLED_KIT.replace("SOURCE", "Payload.bin"), "not an HFS disk image")):
    bad = kit(source, "bad-filled.yaml")
    result = run(maker, bad, "--installer", f"{work}/Installer.bin", "--script", f"{work}/Filled Script.bin",
                 "-o", f"{work}/x.dsk", "--sources", work)
    check(result.returncode == 3 and message in result.stderr, f"folder refused ({message}): {result.stderr.strip()}")

macbinary("Payload", b"Payload, rebuilt\r", "TEXT", "tttt", "0200 8000")  # another creator than in the script
result = run(maker, KIT, "--installer", f"{work}/Installer.bin", "--script", SCRIPT, "-o", f"{work}/x.dsk")
check(result.returncode == 2 and "changed since the script was written" in result.stderr,
      f"stale script refused: {result.stderr}")

print("failed" if failures else "all checks passed")
sys.exit(1 if failures else 0)
