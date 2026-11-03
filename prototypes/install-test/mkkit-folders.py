# SPDX-License-Identifier: GPL-3.0-or-later
"""Builds the cases of the special folder trial: a kit with one file in each
folder that a kit can name, made into a script and a distribution disk by
InstallerScript and MakeInstaller, and per case a target disk "Cible".

Usage: python3 -I mkkit-folders.py BUILD INSTALLER.bin OUTDIR CASE...
       python3 -I mkkit-folders.py read IMAGE WORKDIR
BUILD is the build folder of the tools. The kit goes to OUTDIR/kit, with
dist.hda for snow-install.sh (DIST); each case to OUTDIR/CASE/cible.hda.

The kit installs "In System Folder", "In Extensions", "In Subfolder" (in a
folder "Test Kit" of the Extensions folder), "In Control Panels", "In
Preferences", "In Apple Menu", "In Startup Items" and "On Disk", each in the
folder its name gives. Cases, by the blessed folder of the target:
  sys7        System and Finder of SYSTEM7 (an image, System 7.0.1 of the
              Mamba matrix by default, whose blessed folder is SYSTEM7_FOLDER,
              "System Folder" by default), and the special folders under the
              names its 'fld#' 0 gives
  sys7-bare   System and Finder of SYSTEM7 only
  sys7-local  the same, the 'fld#' 0 of the System giving other names, as a
              localized System would: "Extensions (cible)" and so on
  sys6        System and Finder of System 6.0.8, which has no 'fld#'

'read' lists IMAGE, its folders included.
"""
import importlib.util, os, struct, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
P = os.path.dirname(os.path.dirname(HERE))
# Retro68 toolchain and Mamba checkout: RETRO68_TOOLCHAIN and MAMBA_REPO,
# beside this repository by default.
T = os.path.join(os.environ.get("RETRO68_TOOLCHAIN", os.path.join(P, "..", "Retro68-build", "toolchain")), "bin") + "/"
MAMBA = os.environ.get("MAMBA_REPO", os.path.join(P, "..", "mamba"))
TEMPLATE = "/Applications/Mini vMac/boot608.hda"  # System 6.0.8, and the driver of partitioned disks
SYSTEM7 = os.environ.get("SYSTEM7", f"{MAMBA}/build/snow/systemes/system7.0.1.hda")
SYSTEM7_FOLDER = os.environ.get("SYSTEM7_FOLDER", "System Folder")

spec = importlib.util.spec_from_file_location("mb", f"{P}/prototypes/macbinary.py")
mb = importlib.util.module_from_spec(spec)
spec.loader.exec_module(mb)

# Kit file name, its folder, and the 'fld#' type of that folder.
FILES = [
    ("In System Folder", "system-folder", None),
    ("In Extensions", "extensions", "extn"),
    ("In Subfolder", "extensions", "extn"),
    ("In Control Panels", "control-panels", "ctrl"),
    ("In Preferences", "preferences", "pref"),
    ("In Apple Menu", "apple-menu-items", "amnu"),
    ("In Startup Items", "startup-items", "strt"),
    ("On Disk", "target-disk", None),
]
LOCAL = {"extn": "Extensions (cible)", "ctrl": "Tableaux (cible)", "pref": "Préférences (cible)",
         "amnu": "Menu (cible)", "strt": "Démarrage (cible)", "prnt": "Impressions (cible)"}
CASES = ("sys7", "sys7-bare", "sys7-local", "sys6")


def run(*args, env=None):
    return subprocess.run(list(args), env=env, check=True, capture_output=True, text=True,
                          encoding="mac_roman").stdout


def hfs(work, *args):
    """hfsutils, with its current volume kept in WORK."""
    return run(T + args[0], *args[1:], env=dict(os.environ, HOME=work))


def build_kit(build, installer, out):
    os.makedirs(out, exist_ok=True)
    lines = ["name: Folder Kit", "packages:", "  - name: Folder Test",
             "    description: One file in each folder.", "    files:"]
    for name, folder, _ in FILES:
        data = f"{name}, from the Folder Kit\r".encode("mac_roman")
        open(f"{out}/{name}.bin", "wb").write(mb.macbinary(data, b"", name, b"TEXTttxt" + bytes(24)))
        path = ", path: Test Kit" if name == "In Subfolder" else ""
        lines.append(f"      - {{ name: {name}, source: {name}.bin, folder: {folder}{path} }}")
    with open(f"{out}/kit.yaml", "w") as f:
        f.write("\n".join(lines) + "\n")
    run(f"{build}/InstallerScript", f"{out}/kit.yaml", "-o", f"{out}/Folder Kit Script.bin")
    run(f"{build}/MakeInstaller", f"{out}/kit.yaml", "--installer", installer, "--script",
        f"{out}/Folder Kit Script.bin", "-o", f"{out}/dist.hda", "--driver-from", TEMPLATE)


def resource_fork(raw):
    dlen, rlen = struct.unpack_from(">II", raw, 83)
    return raw[128 + (dlen + 127) // 128 * 128:][:rlen]


def folder_names(system):
    """Folder type to name, from the 'fld#' 0 of a System file in MacBinary."""
    rsrc = resource_fork(open(system, "rb").read())
    doff, moff = struct.unpack_from(">II", rsrc)
    tlist = struct.unpack_from(">H", rsrc, moff + 24)[0]
    for t in range(struct.unpack_from(">h", rsrc, moff + tlist)[0] + 1):
        rtype, n, ref = struct.unpack_from(">4shH", rsrc, moff + tlist + 2 + 8 * t)
        for k in range(n + 1):
            rid, _, attr = struct.unpack_from(">hHL", rsrc, moff + tlist + ref + 12 * k)
            if rtype == b"fld#" and rid == 0:
                at = doff + (attr & 0xFFFFFF)
                data = rsrc[at + 4:at + 4 + struct.unpack_from(">I", rsrc, at)[0]]
                names, p = {}, 0
                # Each entry: type, version word, a zero byte, the name as a
                # Pascal string, then a pad byte to an even length.
                while p + 8 <= len(data):
                    names[data[p:p + 4].decode("mac_roman")] = data[p + 8:p + 8 + data[p + 7]].decode("mac_roman")
                    p += 8 + data[p + 7]
                    p += p & 1
                return names
    return {}


def localized(work, system):
    """SYSTEM with its 'fld#' 0 replaced by one giving the LOCAL names. Rez
    keeps the resources but not the type and Finder flags and dates of the
    file, which come back from the original."""
    data = b""
    for ftype in folder_names(system):
        name = LOCAL.get(ftype, ftype).encode("mac_roman")
        data += ftype.encode("mac_roman") + bytes(3) + bytes([len(name)]) + name + bytes(len(name) % 2)
    with open(f"{work}/fld.r", "w") as f:
        f.write(f"data 'fld#' (0, sysheap, purgeable) {{ $\"{data.hex().upper()}\" }};\n")
    original = open(system, "rb").read()
    out = f"{work}/System-local.bin"
    open(out, "wb").write(original)
    run(T + "Rez", f"{work}/fld.r", "-a", "-o", out)
    raw = bytearray(open(out, "rb").read())
    raw[65:75], raw[91:99], raw[101] = original[65:75], original[91:99], original[101]
    struct.pack_into(">H", raw, 124, mb.crc_ccitt(raw[:124]))
    open(out, "wb").write(raw)
    return out


def system_files(work, image, tag, folder="System Folder"):
    """System and Finder of the blessed FOLDER of IMAGE, in MacBinary, read
    from a copy of IMAGE, which hfsutils could otherwise write to."""
    with open(image, "rb") as src, open(f"{work}/image.hda", "wb") as dst:
        dst.write(src.read())
    hfs(work, "hmount", f"{work}/image.hda")
    path = b":" + folder.encode("mac_roman") + b":"  # hfsutils takes MacRoman names
    hfs(work, "hcopy", "-m", path + b"System", f"{work}/System-{tag}.bin")
    hfs(work, "hcopy", "-m", path + b"Finder", f"{work}/Finder-{tag}.bin")
    hfs(work, "humount")
    os.remove(f"{work}/image.hda")
    return f"{work}/System-{tag}.bin", f"{work}/Finder-{tag}.bin"


def build_case(case, out):
    os.makedirs(out, exist_ok=True)
    if case == "sys6":
        system, finder = system_files(out, TEMPLATE, case)
    else:
        system, finder = system_files(out, SYSTEM7, case, SYSTEM7_FOLDER)
    if case == "sys7-local":
        system = localized(out, system)
    # Room for the System and the Finder, and 1 MB more.
    size = (os.path.getsize(system) + os.path.getsize(finder)) // 1048576 * 1048576 + 2 * 1048576
    vol = f"{out}/cible.vol"
    with open(vol, "wb") as f:
        f.truncate(size)
    hfs(out, "hformat", "-l", "Cible", vol)
    hfs(out, "hmount", vol)
    hfs(out, "hmkdir", ":System Folder")
    hfs(out, "hcopy", "-m", system, ":System Folder:System")
    hfs(out, "hcopy", "-m", finder, ":System Folder:Finder")
    hfs(out, "hattrib", "-b", ":System Folder")
    if case == "sys7":
        names = folder_names(system)
        for ftype in sorted({t for _, _, t in FILES if t}):
            hfs(out, "hmkdir", b":System Folder:" + names[ftype].encode("mac_roman"))
    hfs(out, "humount")
    run("python3", "-I", f"{MAMBA}/scripts/partition-image.py", TEMPLATE, vol, f"{out}/cible.hda")
    print(f"{case}: {size // 1024} KB, folders {folder_names(system) or 'none'}")


def read(image, work):
    hfs(work, "hmount", image, "1")
    print(hfs(work, "hls", "-laR", ":").rstrip())
    hfs(work, "humount")


if __name__ == "__main__":
    if len(sys.argv) == 4 and sys.argv[1] == "read":
        read(sys.argv[2], sys.argv[3])
    elif len(sys.argv) >= 5 and all(case in CASES for case in sys.argv[4:]):
        build, installer, outdir = sys.argv[1:4]
        build_kit(build, installer, f"{outdir}/kit")
        for case in sys.argv[4:]:
            build_case(case, f"{outdir}/{case}")
    else:
        sys.exit(__doc__)
