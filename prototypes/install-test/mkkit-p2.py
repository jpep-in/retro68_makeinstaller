# SPDX-License-Identifier: GPL-3.0-or-later
"""Builds the cases of the profile P2 matrix: a kit of test resources for
the System file, made into a script and a distribution disk by InstallerScript
and MakeInstaller, and per case a target disk "Cible" whose System file
already holds some of those resources.

Usage: python3 -I mkkit-p2.py BUILD INSTALLER.bin OUTDIR CASE...
       python3 -I mkkit-p2.py read IMAGE WORKDIR
BUILD is the build folder of the tools. The kit goes to OUTDIR/kit, with
dist.hda for snow-install.sh (DIST); each case to OUTDIR/CASE/cible.hda.

The kit installs, in the System file, DRVR 62 ".MItst" 2.0 and the 'STR '
it owns, replaced by name (package "Test Driver"), DRVR 61 ".MInbn" 2.0
(package "Other Driver") and 'MIhd' 128 1.5, version in its header (package
"Test Header"); then DRVR 60 ".MIpa" and 'MIhd' 129 (package "Pair A"),
DRVR 59 ".MIpb" and 'MIhd' 130 (package "Pair B"), same versions, and 'MIhd'
131 of 20 000 bytes (package "Big Header"). Cases, by what the System of the
target holds:
  absent      none of them
  older       DRVR 62 1.0 with an older 'STR ' it owns, DRVR 61 1.0, 'MIhd' 128 1.0
  same        the versions of the kit
  newer       3.0 each
  damaged     DRVR 62 of the kit's version, with seven bytes more, to repair
  mixed       DRVR 60 3.0 and 'MIhd' 129 1.0, DRVR 59 1.0 and 'MIhd' 130 3.0:
              each pair is installed, and only its atoms keep the newer one
  unreadable  each without a readable version
  taken       DRVR 62 ".Other", DRVR 61 ".Other", 'MIhd' 128 named "Foo"
  byname      DRVR 63 ".MItst" 1.0 and the 'STR ' it owns
  nosystem    no System Folder at all
  full        none of them, on a disk with 10 KB free: enough for the
              Finder's Desktop file, not for 'MIhd' 131

The System Folder of the targets holds the System and the Finder of
TARGET_SYSTEM (an image, System 6.0.8 by default), read from its blessed
folder TARGET_SYSTEM_FOLDER ("System Folder" by default); the target is 2 MB,
or 2 MB more than those two files when they need it.

'read' prints the root and the System Folder of IMAGE, then the test
resources of its System file: ID, name, attributes, size, version.
"""
import importlib.util, os, re, struct, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
P = os.path.dirname(os.path.dirname(HERE))
# Retro68 toolchain and Mamba checkout: RETRO68_TOOLCHAIN and MAMBA_REPO,
# beside this repository by default.
T = os.path.join(os.environ.get("RETRO68_TOOLCHAIN", os.path.join(P, "..", "Retro68-build", "toolchain")), "bin") + "/"
MAMBA = os.environ.get("MAMBA_REPO", os.path.join(P, "..", "mamba"))
TEMPLATE = "/Applications/Mini vMac/boot608.hda"  # System 6.0.8, and the driver of partitioned disks
TARGET_SYSTEM = os.environ.get("TARGET_SYSTEM", TEMPLATE)
TARGET_SYSTEM_FOLDER = os.environ.get("TARGET_SYSTEM_FOLDER", "System Folder")

spec = importlib.util.spec_from_file_location("mb", f"{P}/prototypes/macbinary.py")
mb = importlib.util.module_from_spec(spec)
spec.loader.exec_module(mb)


def hexbytes(data):
    return '$"' + data.hex().upper() + '"'


def driver(rid, name, version, tail=b""):
    """A 'DRVR' resource: an 18-byte header, its name, and its version at the
    next even offset, then TAIL; VERSION None leaves it out."""
    data = bytes.fromhex("4C00") + bytes(16) + bytes([len(name)]) + name.encode("mac_roman")
    if version:
        data += bytes(len(data) % 2) + bytes.fromhex(version) + tail
    return f"data 'DRVR' ({rid}, \"{name}\", sysheap, locked) {{ {hexbytes(data)} }};\n"


def owned(owner, text):
    """A 'STR ' owned by DRVR OWNER, sub-ID 0."""
    rid = 0xC000 | owner << 5
    data = bytes([len(text)]) + text.encode("mac_roman")
    return f"data 'STR ' ({rid - 0x10000}, \"owned\") {{ {hexbytes(data)} }};\n"


def header(version, word6=8, name=None, rid=128, size=14):
    """A 'MIhd' of SIZE bytes: a branch, the word at offset 6, the version at
    offset 8, a return."""
    data = bytes.fromhex("6006 0000 0000") + struct.pack(">H", word6) + bytes.fromhex(version) + bytes.fromhex("4E75")
    data += bytes(size - len(data))
    named = f', "{name}"' if name else ""
    return f"data 'MIhd' ({rid}{named}) {{ {hexbytes(data)} }};\n"


CASES = {
    "absent": "",
    "older": driver(62, ".MItst", "01008000") + owned(62, "owned 1.0") + driver(61, ".MInbn", "01008000")
             + header("01008000"),
    "same": driver(62, ".MItst", "02008000") + owned(62, "owned 2.0") + driver(61, ".MInbn", "02008000")
            + header("01508000"),
    "newer": driver(62, ".MItst", "03008000") + owned(62, "owned 3.0") + driver(61, ".MInbn", "03008000")
             + header("03008000"),
    "damaged": driver(62, ".MItst", "02008000", b"damaged") + owned(62, "owned 2.0"),
    "mixed": driver(60, ".MIpa", "03008000") + header("01008000", rid=129) + driver(59, ".MIpb", "01008000")
             + header("03008000", rid=130),
    "unreadable": driver(62, ".MItst", None) + driver(61, ".MInbn", None) + header("03008000", word6=10),
    "taken": driver(62, ".Other", "01008000") + driver(61, ".Other", "01008000") + header("01008000", name="Foo"),
    "byname": driver(63, ".MItst", "01008000") + owned(63, "owned 63"),
    "nosystem": None,
    "full": "",
}

KIT = """\
name: Test Kit
packages:
  - name: Test Driver
    description: Test Driver 2.0
    resources:
      - { type: DRVR, id: 62, name: .MItst, source: Test Resources.bin, version: after-driver-name, by-name: true }
  - name: Other Driver
    description: Other Driver 2.0
    resources:
      - { type: DRVR, id: 61, name: .MInbn, source: Test Resources.bin, version: after-driver-name }
  - name: Test Header
    description: Test Header 1.5
    resources:
      - { type: MIhd, id: 128, source: Test Resources.bin, version: in-header }
  - name: Pair A
    description: Pair A 2.0
    resources:
      - { type: DRVR, id: 60, name: .MIpa, source: Test Resources.bin, version: after-driver-name }
      - { type: MIhd, id: 129, source: Test Resources.bin, version: in-header }
  - name: Pair B
    description: Pair B 2.0
    resources:
      - { type: DRVR, id: 59, name: .MIpb, source: Test Resources.bin, version: after-driver-name }
      - { type: MIhd, id: 130, source: Test Resources.bin, version: in-header }
  - name: Big Header
    description: Big Header 1.5
    resources:
      - { type: MIhd, id: 131, source: Test Resources.bin, version: in-header }
"""


def run(*args, env=None):
    return subprocess.run(list(args), env=env, check=True, capture_output=True, text=True,
                          encoding="mac_roman").stdout


def hfs(work, *args):
    """hfsutils, with its current volume kept in WORK."""
    return run(T + args[0], *args[1:], env=dict(os.environ, HOME=work))


def build_kit(build, installer, out):
    os.makedirs(out, exist_ok=True)
    with open(f"{out}/Test Resources.r", "w") as f:
        f.write(driver(62, ".MItst", "02008000") + owned(62, "owned 2.0") + driver(61, ".MInbn", "02008000")
                + header("01508000") + driver(60, ".MIpa", "02008000") + header("01508000", rid=129)
                + driver(59, ".MIpb", "02008000") + header("01508000", rid=130)
                + header("01508000", rid=131, size=20000))
    run(T + "Rez", f"{out}/Test Resources.r", "-o", f"{out}/Test Resources.bin", "-t", "rsrc", "-c", "RSED")
    with open(f"{out}/kit.yaml", "w") as f:
        f.write(KIT)
    run(f"{build}/InstallerScript", f"{out}/kit.yaml", "-o", f"{out}/Test Kit Script.bin")
    run(f"{build}/MakeInstaller", f"{out}/kit.yaml", "--installer", installer, "--script",
        f"{out}/Test Kit Script.bin", "-o", f"{out}/dist.hda", "--driver-from", TEMPLATE)


def system_with(work, resources):
    """The System file of TARGET_SYSTEM, in MacBinary, with RESOURCES (Rez
    source) added; Rez keeps the resources but not the type ('ZSYS' before
    System 7, 'zsys' after), Finder flags and dates, which come back from the
    original. Read from a copy of the image, which hfsutils could otherwise
    write to."""
    with open(TARGET_SYSTEM, "rb") as src, open(f"{work}/template.hda", "wb") as dst:
        dst.write(src.read())
    hfs(work, "hmount", f"{work}/template.hda")
    path = b":" + TARGET_SYSTEM_FOLDER.encode("mac_roman") + b":"  # hfsutils takes MacRoman names
    hfs(work, "hcopy", "-m", path + b"System", f"{work}/System.bin")
    hfs(work, "hcopy", "-m", path + b"Finder", f"{work}/Finder.bin")
    hfs(work, "humount")
    if resources:
        original = open(f"{work}/System.bin", "rb").read()
        with open(f"{work}/add.r", "w") as f:
            f.write(resources)
        run(T + "Rez", f"{work}/add.r", "-a", "-o", f"{work}/System.bin", "-t", "ZSYS", "-c", "MACS")
        raw = bytearray(open(f"{work}/System.bin", "rb").read())
        raw[65:74], raw[101], raw[91:99] = original[65:74], original[101], original[91:99]
        struct.pack_into(">H", raw, 124, mb.crc_ccitt(raw[:124]))
        open(f"{work}/System.bin", "wb").write(raw)
    return f"{work}/System.bin"


def free_bytes(work):
    return int(re.search(r"has (\d+) bytes free", hfs(work, "hvol")).group(1))


def build_case(case, out):
    os.makedirs(out, exist_ok=True)
    system = system_with(out, CASES[case] or "")
    megabytes = (os.path.getsize(system) + os.path.getsize(f"{out}/Finder.bin")) // (1 << 20) + 2
    vol = f"{out}/cible.vol"
    with open(vol, "wb") as f:
        f.truncate(max(2, megabytes) << 20)
    hfs(out, "hformat", "-l", "Cible", vol)
    if CASES[case] is not None:
        hfs(out, "hmount", vol)
        hfs(out, "hmkdir", ":System Folder")
        hfs(out, "hcopy", "-m", system, ":System Folder:System")
        hfs(out, "hcopy", "-m", f"{out}/Finder.bin", ":System Folder:Finder")
        hfs(out, "hattrib", "-b", ":System Folder")
    else:
        hfs(out, "hmount", vol)
    if case == "full":
        # A filler that leaves 10 KB, one block less each try.
        size = free_bytes(out) - 10240
        while size > 0:
            with open(f"{out}/filler", "wb") as f:
                f.truncate(size)
            if subprocess.run([T + "hcopy", "-r", f"{out}/filler", ":Filler"], env=dict(os.environ, HOME=out),
                              capture_output=True).returncode == 0:
                break
            size -= 512
        print(f"{case}: {free_bytes(out)} bytes free")
    hfs(out, "humount")
    run("python3", "-I", f"{MAMBA}/scripts/partition-image.py", TEMPLATE, vol, f"{out}/cible.hda")


def version_of(rtype, data):
    if rtype == "DRVR":
        if len(data) < 19:
            return "unreadable"
        at = (19 + data[18] + 1) & ~1
    elif rtype == "MIhd":
        if len(data) < 8 or data[6:8] != b"\0\x08":
            return "unreadable"
        at = 8
    else:
        return data[1:1 + data[0]].decode("mac_roman")  # the text of a 'STR '
    return data[at:at + 4].hex() if len(data) >= at + 4 else "unreadable"


def read(image, work):
    hfs(work, "hmount", image, "1")
    print(hfs(work, "hls", "-la").rstrip())
    listing = subprocess.run([T + "hls", "-la", ":System Folder"], env=dict(os.environ, HOME=work),
                             capture_output=True, text=True, encoding="mac_roman")
    if listing.returncode:
        print("no System Folder")
        hfs(work, "humount")
        return
    print(":System Folder:\n" + listing.stdout.rstrip())
    raw = subprocess.run([T + "hcopy", "-m", ":System Folder:System", "-"], env=dict(os.environ, HOME=work),
                         capture_output=True).stdout
    hfs(work, "humount")
    if not raw:
        print("no System file")
        return
    dlen, rlen = struct.unpack_from(">II", raw, 83)
    rsrc = raw[128 + (dlen + 127) // 128 * 128:][:rlen]
    doff, moff = struct.unpack_from(">II", rsrc)
    tlist, nlist = struct.unpack_from(">HH", rsrc, moff + 24)
    print("System resources of the test:")
    for t in range(struct.unpack_from(">h", rsrc, moff + tlist)[0] + 1):
        rtype, n, ref = struct.unpack_from(">4shH", rsrc, moff + tlist + 2 + 8 * t)
        rtype = rtype.decode("mac_roman")
        for k in range(n + 1):
            rid, noff, attr = struct.unpack_from(">hHL", rsrc, moff + tlist + ref + 12 * k)
            tested = rtype == "DRVR" and 59 <= rid <= 63 or rtype == "MIhd" or rtype == "STR " and -14500 < rid < -14000
            if not tested:
                continue
            name = "" if noff == 0xFFFF else rsrc[moff + nlist + noff + 1:moff + nlist + noff + 1
                                                   + rsrc[moff + nlist + noff]].decode("mac_roman")
            at = doff + (attr & 0xFFFFFF)
            data = rsrc[at + 4:at + 4 + struct.unpack_from(">I", rsrc, at)[0]]
            print(f"  '{rtype}' {rid} {name!r} attributes ${attr >> 24:02X} size {len(data)}"
                  f" version {version_of(rtype, data)}")


if __name__ == "__main__":
    if len(sys.argv) == 4 and sys.argv[1] == "read":
        read(sys.argv[2], sys.argv[3])
    elif len(sys.argv) >= 5:
        build, installer, outdir = sys.argv[1:4]
        build_kit(build, installer, f"{outdir}/kit")
        for case in sys.argv[4:]:
            build_case(case, f"{outdir}/{case}")
    else:
        sys.exit(__doc__)
