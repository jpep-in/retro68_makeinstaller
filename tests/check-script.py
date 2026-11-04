# SPDX-License-Identifier: GPL-3.0-or-later
"""Checks the script that InstallerScript writes for a small kit of files
(profile P1) and for one of System resources (profile P2): decodes them with
the codec of prototypes/installer-script.py and compares them with the
protection contract of PLAN.md, section 3. Also checks that kits outside
the profiles are refused, and that the checks of a compiled script catch
faulty scripts.

Usage: python3 -I tests/check-script.py INSTALLERSCRIPT REZ WORK_FOLDER
"""
import importlib.util
import os
import struct
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
spec = importlib.util.spec_from_file_location("codec", f"{ROOT}/prototypes/installer-script.py")
codec = importlib.util.module_from_spec(spec)
spec.loader.exec_module(codec)

tool, rez, work = sys.argv[1:4]
os.makedirs(work, exist_ok=True)
failures = 0


def check(ok, what):
    global failures
    if not ok:
        print("FAIL", what)
        failures += 1


def source(name, vers):
    """MacBinary TEXT file, with a 'vers' 1 resource if vers is given."""
    with open(f"{work}/{name}.txt", "w") as f:
        f.write(f"{name}\r")
    with open(f"{work}/{name}.r", "w") as f:
        if vers:
            f.write(f"data 'vers' (1) {{ $\"{vers} 0000 0332 2E30 0332 2E30\" }};\n")
    subprocess.run([rez, f"{work}/{name}.r", "--data", f"{work}/{name}.txt", "-o", f"{work}/{name}.bin",
                    "-t", "TEXT", "-c", "ttxt"], check=True)
    raw = open(f"{work}/{name}.bin", "rb").read()
    return struct.unpack_from(">llL", raw, 83)  # data size, resource size, creation date


def installer_script(kit):
    with open(f"{work}/kit.yaml", "w") as f:
        f.write(kit)
    return subprocess.run([tool, f"{work}/kit.yaml", "-o", f"{work}/Test Kit Script.bin"],
                          capture_output=True, text=True)


payload = source("Payload", "0200 8000")
notes = source("Notes", None)
ICON = bytes(range(128)) * 2  # an 'ICN#': icon, then mask
with open(f"{work}/Icons.r", "w") as f:
    f.write(f"data 'ICN#' (128) {{ $\"{ICON.hex()}\" }};\ndata 'icl4' (128) {{ $\"{bytes(512).hex()}\" }};\n")
subprocess.run([rez, f"{work}/Icons.r", "-o", f"{work}/Icons.bin", "-t", "rsrc", "-c", "RSED"], check=True)
result = installer_script("""\
name: Test Kit
packages:
  - name: Payload
    easy-install-text: Payload 2.0
    about:
      text: |
        Payload 2.0, for the test.
        Café: a second line.
      version: 2.0.1
      date: 2026-11-01
      memory-kb: 512
      icon: { source: Icons.bin, id: 128 }
    files:
      - { name: Payload, source: Payload.bin, folder: target-disk }
    remove:
      - { name: Old Payload, folder: extensions }
  - name: Notes
    restart: true
    files:
      - { name: Notes, source: Notes.bin, folder: control-panels, subfolder: Sub Folder }
""")
check(result.returncode == 0, f"kit accepted: {result.stderr}")
check("Notes.bin has no 'vers' 1 resource" in result.stderr, "warning for a source without 'vers'")

script = f"{work}/Test Kit Script.bin"
raw = open(script, "rb").read()
check(raw[2:2 + raw[1]] == b"Test Kit Script" and raw[65:73] == b"kajrkajr", "script name, type and creator")
res = {(t, i): codec.decode(t, d) for t, i, _, _, d in codec.resources(script)}

check(res[("infs", 1000)]["path"] == "Test Kit:Payload" and res[("infs", 1000)]["date"] == payload[2],
      "source spec of Payload")
check(res[("infs", 1001)]["path"] == "Test Kit:Notes", "source spec of Notes")
check([res[("intf", i)]["path"] for i in (1000, 1001, 1002)]
      == [":Payload", "special-extn:Old Payload", "special-ctrl:Sub Folder:Notes"], "target paths")
copy = res[("infa", 1000)]
check(copy["flags"] == 0xE093 and copy["sourceVersion"] == "02008000" and copy["target"] == 1000
      and copy["sources"] == [{"source": 1000, "dataSize": payload[0], "rsrcSize": payload[1]}],
      "file atom of Payload")
check(res[("infa", 1001)]["flags"] == 0xC003 and res[("infa", 1001)]["sources"] == [], "removal atom")
check(res[("infa", 1002)]["sourceVersion"] == "00000000", "a source without 'vers' counts as version 0")
check(res[("inpk", 1000)]["flags"] == 0xA000 and res[("inpk", 1000)]["size"] == sum(payload[:2])
      and res[("inpk", 1000)]["parts"] == [{"type": "infa", "id": 1000}, {"type": "infa", "id": 1001}],
      "package Payload holds its copy and its removal")
check(res[("inpk", 1001)]["flags"] == 0x8000, "restart: the package forces a restart")
check(res[("inpk", 1000)]["comment"] == 1000 and res[("inpk", 1001)]["comment"] == 0,
      "only the package with about has a comment")
check(res[("inpc", 1000)] == {"format": 1, "date": 3876336000, "version": "02018000", "ram": 524288, "icon": 1024,
                              "text": 1000}, f"package comment: {res[('inpc', 1000)]}")
raw_res = {(t, i): d for t, i, _, _, d in codec.resources(script)}
check(raw_res[("TEXT", 1000)] == "Payload 2.0, for the test.\rCafé: a second line.".encode("mac_roman"),
      "comment text in MacRoman, lines ended by CR, without the last newline")
check(raw_res[("ICN#", 1024)] == ICON and raw_res[("icl4", 1024)] == bytes(512) and ("ICON", 1024) not in raw_res,
      "the icon family of the source, at ID 1024")

check([(s["flags"], len(s["rules"])) for s in res[("infr", 765)]["sets"]] == [(0x8000, 13)],
      "framework 765: the target's System, then six rules per copied file")
check([(s["flags"], len(s["rules"])) for s in res[("infr", 1)]["sets"]] == [(0, 3), (0, 4), (0, 1)],
      "Easy Install: one set per package, Notes going in the System Folder, then the message")
system_rules = {i: v["clauses"] for (t, i), v in res.items() if t == "inrl"}
notes_first = system_rules[res[("infr", 1)]["sets"][1]["rules"][0]["id"]]
note = system_rules[res[("infr", 1)]["sets"][2]["rules"][0]["id"]]
check([c["clause"] for c in notes_first] == ["checkAnyNonAssertion"]
      and [c["clause"] for c in note] == ["checkAnyNonAssertion", "addUserDescription"]
      and note[1]["text"] == "The selected disk has no installed System: Notes cannot be installed.\r",
      "Notes is left out silently on a disk without a System, the message after the packages")
check(res[("intf", 1)]["path"] == "special-macs:System", "the System file of the target, for that fact")
check([(s["flags"], len(s["rules"])) for s in res[("infr", 766)]["sets"]] == [(0x8000, 2)],
      "Custom Install: one rule per package")

rules = {i: v["clauses"] for (t, i), v in res.items() if t == "inrl"}
newer = [c["version"] for r in rules.values() for c in r if c["clause"] == "checkFileVersion"]
check(sorted(newer) == ["00000000", "00000001", "02008000", "02008001"], "up to date, and strictly newer")
custom = rules[res[("infr", 766)]["sets"][0]["rules"][0]["id"]]
check([c["clause"] for c in custom] == ["checkAnyNonAssertion", "checkAnyNonAssertion", "addCustomItems"]
      and custom[-1]["packages"] == [{"id": 1000}], "Custom Install lists Payload unless newer or without 'vers'")
for i, clauses in rules.items():
    guarded = set()
    for c in clauses:
        if c["clause"] == "checkFileRsrcForkExists":
            guarded.add(c["fileSpec"])
        if c["clause"] in ("checkFileVersion", "checkFileContainsRsrcByID"):
            check(c["fileSpec"] in guarded, f"rule {i}: resource fork read without checkFileRsrcForkExists before")
        if "fileSpec" in c:
            check(("intf", c["fileSpec"]) in res, f"rule {i}: file spec {c['fileSpec']} exists")

ABOUT = "files: [{ name: A, source: Payload.bin, folder: target-disk }]\n    "
for what, kit, message in [
    ("application folder", "files: [{ name: A, source: Payload.bin, folder: application }]", "Failed to match against any enum values"),
    ("missing source", "files: [{ name: A, source: Absent.bin, folder: target-disk }]", "Absent.bin: not found in"),
    ("same target twice", "files: [{ name: A, source: Payload.bin, folder: target-disk },"
                          " { name: a, source: Payload.bin, folder: target-disk }]", "already installed"),
    ("same name on the distribution disk", "files: [{ name: A, source: Payload.bin, folder: target-disk },"
                                           " { name: a, source: Notes.bin, folder: extensions }]",
     "Notes.bin and Payload.bin would both be"),
    ("empty package", "easy-install-text: nothing", "installs nothing"),
    ("day that does not exist", ABOUT + "about: { text: T, date: 2026-02-29 }", "2026-02-29: not a day from 1904 to 2039"),
    ("version of three digits", ABOUT + "about: { text: T, version: 100.0 }", "version: Failed to match regex"),
    ("icon absent from its source", ABOUT + "about: { text: T, icon: { source: Icons.bin, id: 129 } }",
     "Icons.bin holds no 'ICN#', 'icl4', 'icl8' or 'ICON' 129"),
    ("empty text", ABOUT + "about: { text: \"\" }", "text"),
]:
    result = installer_script(f"name: Test Kit\npackages:\n  - name: P\n    {kit}\n")
    check(result.returncode == 3 and message in result.stderr, f"{what} refused: {result.stderr.strip()}")

result = subprocess.run([tool, "--check", script], capture_output=True, text=True)
check(result.returncode == 0, f"the script passes --check: {result.stderr}")

# min-system: the version of the target's System, when there is one, and the
# message that dims the Install button when it is older.
result = installer_script("name: Test Kit\nmin-system: \"6.0.8\"\npackages:\n  - name: P\n"
                          "    files: [{ name: Payload, source: Payload.bin, folder: target-disk }]\n")
check(result.returncode == 0 and "min-system" not in result.stderr, f"min-system kit, no warning: {result.stderr}")
res = {(t, i): codec.decode(t, d) for t, i, _, _, d in codec.resources(script)}
rules = {i: [c["clause"] for c in v["clauses"]] for (t, i), v in res.items() if t == "inrl"}
clauses = {i: v["clauses"] for (t, i), v in res.items() if t == "inrl"}
check(res[("intf", 1)]["path"] == "special-macs:System", "the System file of the target")
first = [r["id"] for r in res[("infr", 765)]["sets"][0]["rules"][:2]]
check([rules[i] for i in first] == [["checkFileRsrcForkExists", "addAssertion"],
                                    ["checkFileRsrcForkExists", "checkFileVersion", "addAssertion"]]
      and clauses[first[1]][1]["fileSpec"] == 1 and clauses[first[1]][1]["version"] == "06088000",
      "facts: a System on the target, and of version 6.0.8 or later")
easy = [[r["id"] for r in s["rules"]] for s in res[("infr", 1)]["sets"]]
error = ["checkAnyAssertion", "checkAnyNonAssertion", "reportVolError"]
check(len(easy[0]) == 1 and rules[easy[0][0]] == error
      and clauses[easy[0][0]][2]["text"] == "The selected disk named '^0' has a System earlier than 6.0.8. This software cannot be installed on this disk."
      " Please click Switch Disk to choose a different disk.\r",
      "Easy Install: the message when the System is too old")
check(rules[easy[1][0]] == ["checkAnyAssertion", "checkAnyNonAssertion"], "Easy Install: then no package")
check(rules[res[("infr", 766)]["sets"][0]["rules"][0]["id"]] == error, "Custom Install: the same message")
result = subprocess.run([tool, "--check", script], capture_output=True, text=True)
check(result.returncode == 0 and not result.stderr, f"the min-system script passes --check: {result.stderr}")
result = installer_script("name: Test Kit\nmin-system: \"7.10\"\npackages:\n  - name: P\n"
                          "    files: [{ name: Payload, source: Payload.bin, folder: target-disk }]\n")
check(result.returncode == 3 and "min-system: Failed to match regex" in result.stderr,
      f"a version that 'vers' cannot hold refused: {result.stderr.strip()}")


def pict(width, height, version=1):
    """A PICT file: a 512-byte header, then an empty picture of that size."""
    opcodes = b"\x11\x01\xff" if version == 1 else b"\x00\x11\x02\xff\x0c\x00" + bytes(24) + b"\x00\xff"
    body = struct.pack(">hhhhh", 10 + len(opcodes), 0, 0, height, width) + opcodes
    return bytes(512) + body


# Splash screens: the two PICTs the Installer looks for, the files less their header.
for name, data in [("Splash.pict", pict(433, 220)), ("Color.pict", pict(300, 200, 2)),
                   ("Big.pict", pict(434, 100)), ("Text.pict", bytes(600))]:
    with open(f"{work}/{name}", "wb") as f:
        f.write(data)
SPLASH = "name: Test Kit\n{}packages:\n  - name: P\n    files: [{{ name: Payload, source: Payload.bin, folder: target-disk }}]\n"
result = installer_script(SPLASH.format("splash: { black-and-white: Splash.pict, color: Color.pict }\n"))
check(result.returncode == 0, f"kit with splash screens accepted: {result.stderr}")
pictures = {(i, name): (attributes, data) for t, i, attributes, name, data in codec.resources(script) if t == "PICT"}
check(pictures == {(1025, "Splash Screen"): (0, pict(433, 220)[512:]),
                   (1026, "Color Splash Screen"): (0, pict(300, 200, 2)[512:])}, "the two splash screens")
result = subprocess.run([tool, "--check", script], capture_output=True, text=True)
check(result.returncode == 0 and not result.stderr, f"the script with splash screens passes --check: {result.stderr}")
for what, splash, message in [
    ("picture too large", "{ black-and-white: Big.pict }", "the picture is 434 × 100 pixels"),
    ("file that is not a PICT", "{ black-and-white: Text.pict }", "Text.pict: not a PICT file"),
    ("missing picture", "{ black-and-white: Absent.pict }", "Absent.pict: not found in"),
    ("color only", "{ color: Color.pict }", "black-and-white"),
]:
    result = installer_script(SPLASH.format(f"splash: {splash}\n"))
    check(result.returncode == 3 and message in result.stderr, f"{what} refused: {result.stderr.strip()}")

# The checks of the compiled script, on a small script written by hand and
# on faulty variants of it.
GOOD = """#include "InstallerScriptTypes.r"
resource 'infs' (1000) { 'TEXT', 'ttxt', 0, 0, "Kit:A" };
resource 'intf' (1000) { format0 { 0, 'TEXT', 'ttxt', 0, ":A" } };
resource 'infa' (1000) { format1 { copy | useVersProcToCompare | rsrcFork | dataFork, 10, 0, 1000,
    { 1000, 5, 5 }, 0x02008000, 0, 0, "A" } };
resource 'inpk' (1000) { showsOnCustom | dontForceRestart, 0, 10, "A", { 'infa', 1000 } };
resource 'inrl' (1000) { 0, { checkFileRsrcForkExists { 1000 }, checkFileVersion { 1000, 0x02008001 },
    addAssertion { { 1 } } } };
resource 'inrl' (1001) { 0, { addPackages { { 1000 } } } };
resource 'inrl' (1002) { 0, { checkAnyNonAssertion { { 1 } }, addCustomItems { { 1000 } } } };
resource 'infr' (765) { { pickAll, { 1000 } } };
resource 'infr' (1) { { pickFirst, { 1001 } } };
resource 'infr' (766) { { pickAll, { 1002 } } };
"""
def system_check(path):
    """GOOD, and a global rule that reads the version of the file at PATH."""
    return (GOOD.replace("resource 'infr' (765) { { pickAll, { 1000 } } };",
                         "resource 'infr' (765) { { pickAll, { 1000; 1003 } } };")
            + f"resource 'intf' (1) {{ format0 {{ 0, 'zsys', 'MACS', 0, \"{path}\" }} }};\n"
            + "resource 'inrl' (1003) { 0, { checkFileRsrcForkExists { 1 }, checkFileVersion { 1, 0x06088000 },\n"
            + "    reportVolError { \"Too old.\" } } };\n")


COMMENTED = GOOD.replace("dontForceRestart, 0, 10,", "dontForceRestart, 1000, 10,")
COMMENT = "resource 'inpc' (1000) { format1 { 0, 0, 0, 1024, 1000 } };\n"
TEXT = "data 'TEXT' (1000) { \"Text\" };\n"
PARENT = "resource 'inpk' (1001) { showsOnCustom, 0, 10, \"Kit\", { 'inpk', 1000 } };\n"
SHARED = "resource 'inpk' (1001) { showsOnCustom, 0, 10, \"Other\", { 'infa', 1000 } };\n"
for what, text, message in [
    ("valid script", GOOD, None),
    ("resource fork read unguarded", GOOD.replace("checkFileRsrcForkExists { 1000 }, ", ""), "profile rule 5"),
    ("visible sub-package", GOOD + PARENT, "yet shown on Custom Install (profile rule 1)"),
    ("atom in two visible packages", GOOD + SHARED, "belongs to 2 visible packages, and none of them"),
    ("rule reads another version", GOOD.replace("0x02008001", "0x01008000"), "(profile rule 4)"),
    ("missing target", GOOD.replace("0, 1000,\n", "0, 2000,\n"), "its target 'intf' 2000 is missing"),
    ("missing framework", GOOD.replace("resource 'infr' (766)", "resource 'infr' (767)"), "'infr' 766: missing"),
    ("package cycle", GOOD.replace("{ 'infa', 1000 }", "{ 'infa', 1000; 'inpk', 1000 }"), "form a cycle"),
    ("version of the System", system_check("special-macs:System"), None),
    ("version of a file no atom touches", system_check(":Other"), None),
    ("version of a file an atom deletes, not compares",
     system_check(":Other") + "resource 'infa' (1001) { format1 { deleteWhenRemoving | deleteWhenInstalling | rsrcFork"
     " | dataFork, 0, 0, 1, { }, 0, 0, 0, \"Other\" } };\n", "which no atom compares (profile rule 4)"),
    ("package comment", COMMENTED + COMMENT + TEXT + "data 'ICN#' (1024) { $\"00\" };\n", None),
    ("package comment without its text", COMMENTED + COMMENT, "its text 'TEXT' 1000 is missing"),
    ("package comment without its icon", COMMENTED + COMMENT + TEXT, "no 'ICN#', 'icl4', 'icl8' or 'ICON' 1024"),
    ("icon below ID 1024", COMMENTED + COMMENT + TEXT + "data 'ICN#' (128) { $\"00\" };\n", "below ID 1024"),
    ("missing package comment", COMMENTED, "its comment, 'inpc' or 'icmt' 1000, is missing"),
    ("splash screen", GOOD + "data 'PICT' (1025, \"Splash Screen\") { $\"0000\" };\n", None),
    ("other picture", GOOD + "data 'PICT' (1025, \"Logo\") { $\"0000\" };\n", "a PICT other than"),
    ("splash screen of a low ID", GOOD + "data 'PICT' (128, \"Splash Screen\") { $\"0000\" };\n", "ID above 1024"),
]:
    with open(f"{work}/hand.r", "w") as f:
        f.write(text)
    subprocess.run([rez, f"{work}/hand.r", "-I", f"{ROOT}/RIncludes", "-o", f"{work}/hand.bin"], check=True)
    result = subprocess.run([tool, "--check", f"{work}/hand.bin"], capture_output=True, text=True)
    if message is None:
        check(result.returncode == 0 and not result.stderr, f"{what} passes: {result.stderr.strip()}")
    else:
        check(result.returncode == 2 and message in result.stderr, f"{what} refused: {result.stderr.strip()}")

# Profile P2: a driver with a resource it owns, replaced by name, and a code
# resource with a version in its header, both for the System file.
with open(f"{work}/Test Resources.r", "w") as f:
    f.write("""\
data 'DRVR' (62, ".MItst", sysheap, locked) {
    $"4C00 0000 0000 0000 0000 0000 0000 0000 0000 062E 4D49 7473 7400 0200 8000"
};
data 'STR ' (-14400, "owned") { $"05" "owned" };
data 'MIhd' (128) { $"6006 0000 0000 0008 0150 8000 4E75" };
data 'DRVR' (63, ".Short") { $"4C00 0000 0000 0000 0000 0000 0000 0000 0000 062E 5368 6F72 7400" };
""")
subprocess.run([rez, f"{work}/Test Resources.r", "-o", f"{work}/Test Resources.bin", "-t", "rsrc", "-c", "RSED"],
               check=True)
P2 = """\
name: Test Kit
packages:
  - name: Test Driver
    resources:
      - { type: DRVR, id: 62, name: .MItst, source: Test Resources.bin, version-at: after-driver-name, replace-by-name: true }
  - name: Test Header
    resources:
      - { type: MIhd, id: 128, source: Test Resources.bin, version-at: in-header }
"""
result = installer_script(P2)
check(result.returncode == 0 and "2 resources" in result.stdout, f"P2 kit accepted: {result.stderr}")
res = {(t, i): codec.decode(t, d) for t, i, _, _, d in codec.resources(script)}
check(res[("intf", 1)]["path"] == "special-macs:System" and res[("intf", 1)]["flags"] == 0,
      "the System file, whatever its type and creator")
drvr = res[("inra", 2000)]
check(drvr["flags"] == 0x20C3 and drvr["size"] == 30 + 6 and drvr["target"] == 1 and drvr["type"] == "DRVR"
      and drvr["targetID"] == 62 and drvr["attributes"] == 0x50 and drvr["name"] == ".MItst"
      and drvr["parts"] == [{"source": 1000, "type": "DRVR", "id": 62, "size": 30, "name": ".MItst"}]
      and drvr["sourceVersion"] == "02008000" and drvr["versionCompare"] == 1,
      "resource atom of the driver: by ID, with the resource it owns, version after its name")
check(res[("inra", 3000)]["flags"] == 0x4049 and res[("inra", 3000)]["name"] == ".MItst"
      and res[("inra", 3000)]["targetID"] == 0, "the driver of that name removed first, whatever its ID")
check(res[("inra", 2001)]["sourceVersion"] == "01508000" and res[("inra", 2001)]["versionCompare"] == 2
      and res[("inra", 2001)]["flags"] == 0x20C2,
      "resource atom of the header resource: version at offset 8, no name to match")
check(res[("inpk", 1000)]["flags"] == 0x8000 and res[("inpk", 1000)]["parts"]
      == [{"type": "inra", "id": 3000}, {"type": "inra", "id": 2000}], "a package of resources forces a restart")
check([(res[("invc", i)]["codeType"], res[("invc", i)]["codeID"]) for i in (1, 2)] == [("infn", 1), ("infn", 2)],
      "the two version functions")
check([(res[("inrf", i)]["codeID"], res[("inrf", i)]["refCon"]) for i in range(2000, 2008)]
      == [(2000, 1), (2000, 2), (2000, 3), (2000, 4), (2001, 1), (2001, 2), (2001, 3), (2001, 4)],
      "four questions to each copy of checkResource")
check([len(s["rules"]) for s in res[("infr", 765)]["sets"]] == [9],
      "framework 765: the target's System, then four facts per resource")
check([len(s["rules"]) for s in res[("infr", 1)]["sets"]] == [1, 6, 5],
      "Easy Install: the volume error, then per package no System, taken, unreadable, up to date,"
      " newer for a resource replaced by name, add")
rules = {i: v["clauses"] for (t, i), v in res.items() if t == "inrl"}
volume_error = rules[res[("infr", 1)]["sets"][0]["rules"][0]["id"]]
check([c["clause"] for c in volume_error] == ["checkAnyNonAssertion", "reportVolError"]
      and "has no installed System. This software cannot be installed on this disk." in volume_error[1]["text"]
      and [c["clause"] for c in rules[res[("infr", 1)]["sets"][1]["rules"][0]["id"]]] == ["checkAnyNonAssertion"],
      "every package needs a System: one volume error, and each package left out silently")
custom = rules[res[("infr", 766)]["sets"][0]["rules"][0]["id"]]
check([c["clause"] for c in custom] == ["checkAnyAssertion"] + ["checkAnyNonAssertion"] * 3 + ["addCustomItems"],
      "Custom Install lists the driver if the target has a System, unless newer, unreadable or its ID taken")
result = subprocess.run([tool, "--check", script], capture_output=True, text=True)
check(result.returncode == 0 and not result.stderr, f"the P2 script passes --check: {result.stderr}")

for what, kit, message in [
    ("resource absent from its source", "{ type: DRVR, id: 61, source: Test Resources.bin, version-at: in-header }",
     "holds no 'DRVR' 61"),
    ("resource of another name", "{ type: DRVR, id: 62, name: .Other, source: Test Resources.bin,"
                                 " version-at: after-driver-name }", "is named \".MItst\", not \".Other\""),
    ("version that cannot be read", "{ type: DRVR, id: 63, name: .Short, source: Test Resources.bin,"
                                    " version-at: after-driver-name }", "cannot be read after its name"),
    ("by name without a name", "{ type: MIhd, id: 128, source: Test Resources.bin, version-at: in-header,"
                               " replace-by-name: true }", "replace-by-name needs the resource's name"),
    ("type of three characters", "{ type: DRV, id: 62, source: Test Resources.bin, version-at: in-header }",
     "type: Failed to match regex"),
    ("same resource twice", "{ type: MIhd, id: 128, source: Test Resources.bin, version-at: in-header },"
                            " { type: MIhd, id: 128, source: Test Resources.bin, version-at: in-header }",
     "'MIhd' 128 is already installed"),
]:
    result = installer_script(f"name: Test Kit\npackages:\n  - name: P\n    resources: [{kit}]\n")
    check(result.returncode == 3 and message in result.stderr, f"{what} refused: {result.stderr.strip()}")

# Faulty variants of the P2 script, from its Rez source.
installer_script(P2)
GOOD = open(f"{work}/Test Kit Script.r").read()
for what, text, message in [
    ("valid P2 script", GOOD, None),
    ("atom that compares another version", GOOD.replace("kDRVR62Version, 1, 0,", "0x02008001, 1, 0,"),
     "(profile rule 4)"),
    ("atom that reads the version elsewhere", GOOD.replace("kDRVR62Version, 1, 0,", "kDRVR62Version, 2, 0,"),
     "(profile rule 4)"),
    ("copy without version protection", GOOD.replace("copy | leaveAloneIfNewer | tgtRequired | byID | nameMustMatch,\n"
                                                     "    kDRVR62", "copy | tgtRequired | byID | nameMustMatch,\n"
                                                                    "    kDRVR62"), "outside profile P2"),
    ("version function of other code", GOOD.replace("resource 'invc' (1) { 'infn', 1,", "resource 'invc' (1) { 'infn', 2000,"),
     "not one of this tool's version functions"),
    ("unknown question", GOOD.replace("resource 'inrf' (2001) { 'infn', 2000, 2,", "resource 'inrf' (2001) { 'infn', 2000, 5,"),
     "question 5 is unknown"),
    ("rule function missing", GOOD.replace("checkRuleFunction { 2000 }", "checkRuleFunction { 1999 }"),
     "calls 'inrf' 1999, which is missing"),
]:
    with open(f"{work}/hand.r", "w") as f:
        f.write(text)
    subprocess.run([rez, f"{work}/hand.r", "-I", f"{ROOT}/RIncludes", "-o", f"{work}/hand.bin"], check=True)
    result = subprocess.run([tool, "--check", f"{work}/hand.bin"], capture_output=True, text=True)
    if message is None:
        check(result.returncode == 0 and not result.stderr, f"{what} passes: {result.stderr.strip()}")
    else:
        check(result.returncode == 2 and message in result.stderr, f"{what} refused: {result.stderr.strip()}")

# Desk accessories: one whose version is text in a resource its 'DRVR'
# owns, as "v1.2", one with an owned 'vers', and faulty ones. A desk
# accessory 'DRVR' 12 owns the IDs from -16000 to -15969.
DA_HEADER = "0400 0000 016A 0000 0000 0000 0000 0000 0000"


def desk_accessory(name, resources):
    """MacBinary desk accessory file of the 'DRVR's and other resources given in Rez."""
    with open(f"{work}/{name}.r", "w") as f:
        f.write(resources)
    subprocess.run([rez, f"{work}/{name}.r", "-o", f"{work}/{name}.bin", "-t", "dfil", "-c", "DMOV"], check=True)


def driver(label, id=12):
    text = label.encode("mac_roman").hex()
    return (f"data 'DRVR' ({id}, \"\\0x00{label}\", purgeable) {{ $\"{DA_HEADER} {len(label) + 1:02X}00 {text} 0000\" }};\n")


VERS12 = "data 'vers' (1) { $\"0120 8000 0000 0331 2E32 0331 2E32\" };\n"
desk_accessory("Text", driver("Text DA") + VERS12 + "data 'STR ' (-16000) { $\"09\" \"v1.2\\0x0DText\" };\n"
               + "data 'FREF' (128) { $\"6466 696C 0000 00\" };\n")
desk_accessory("Owned", driver("Vers DA") + "data 'vers' (-15999) { $\"0300 8000 0000 0333 2E30 0333 2E30\" };\n")
desk_accessory("Twice", driver("Twice DA") + VERS12 + "data 'STR ' (-16000) { $\"0B\" \"1.2 and 1.2\" };\n")
desk_accessory("Bare", driver("Bare DA"))
desk_accessory("Pair", driver("One DA") + driver("Two DA", 13))
DA_KIT = """\
name: Test Kit
packages:
  - name: Text DA
    files: [{ name: Text DA, source: Text.bin, folder: apple-menu-items }]
  - name: Vers DA
    files: [{ name: Vers DA, source: Owned.bin, folder: apple-menu-items }]
"""
result = installer_script(DA_KIT)
check(result.returncode == 0 and not result.stderr, f"desk accessory kit accepted, without warning: {result.stderr}")
res = {(t, i): codec.decode(t, d) for t, i, _, _, d in codec.resources(script)}
raw_res = {(t, i): d for t, i, _, _, d in codec.resources(script)}
check(res[("intf", 1000)]["path"] == "special-amnu:Text DA" and res[("infa", 1000)]["sourceVersion"] == "01208000"
      and res[("infa", 1000)]["versionCompare"] == 3000, "System 7: the file in Apple Menu Items, compared by its 'invc'")
check(res[("infa", 1001)]["sourceVersion"] == "03008000" and res[("infa", 1001)]["versionCompare"] == 3001,
      "the version of an owned 'vers'")
da = res[("inra", 3000)]
check(da["flags"] == 0x60C0 and da["target"] == 1 and da["type"] == "DRVR" and da["targetID"] == 0
      and da["name"] == "\0Text DA" and da["parts"][0]["source"] == 1000 and da["parts"][0]["id"] == 12
      and da["sourceVersion"] == "01208000" and da["versionCompare"] == 3000,
      f"System 6: the 'DRVR' by name, given a free ID, the old one deleted: {da}")
check(res[("inpk", 1000)]["parts"] == [{"type": "infa", "id": 1000}] and res[("inpk", 1000)]["flags"] == 0xA000
      and res[("inpk", 1500)]["parts"] == [{"type": "inra", "id": 3000}] and res[("inpk", 1500)]["flags"] == 0x8000,
      "two packages per desk accessory, the one for System 6 forcing a restart")
check([(res[("invc", i)]["codeID"]) for i in (3000, 3001)] == [3000, 3001]
      and [(res[("inrf", i)]["codeID"], res[("inrf", i)]["refCon"]) for i in range(3500, 3506)]
      == [(3500, 1), (3500, 2), (3500, 3), (3501, 1), (3501, 2), (3501, 3)],
      "per desk accessory, a version function and three questions to its rule function")
for code, block in [(3000, "01208000" + b"STR ".hex() + "0000" + "0002" + "0004"),
                    (3500, "01208000" + b"STR ".hex() + "0000" + "0002" + "0004"),
                    (3001, "03008000" + b"vers".hex() + "0001" + "0000" + "0003")]:
    data = raw_res[("infn", code)]
    at = data.find(b"MIda")
    check(at >= 0 and data[at + 4:at + 18].hex() == block
          and data[at + 18:at + 27] == b"\x08\0" + (b"Text DA" if code != 3001 else b"Vers DA"),
          f"'infn' {code}: where the version is, and the desk accessory's name")
check([len(s["rules"]) for s in res[("infr", 765)]["sets"]] == [8],
      "framework 765: the target's System, whether it is 7, three facts per desk accessory")
check([len(s["rules"]) for s in res[("infr", 1)]["sets"]] == [1, 5, 5],
      "Easy Install: the volume error, then no System, unreadable, up to date, the package for System 7,"
      " else the one for System 6")
rules = {i: v["clauses"] for (t, i), v in res.items() if t == "inrl"}
custom = [[c["clause"] for c in rules[r["id"]]] for r in res[("infr", 766)]["sets"][0]["rules"]]
check(custom[:2] == [["checkAnyAssertion"] + ["checkAnyNonAssertion"] * 3 + ["addCustomItems"],
                     ["checkAnyAssertion"] + ["checkAnyNonAssertion"] * 2 + ["checkAnyAssertion", "addCustomItems"]],
      f"Custom Install lists one of the two packages: {custom[:2]}")
result = subprocess.run([tool, "--check", script], capture_output=True, text=True)
check(result.returncode == 0 and not result.stderr, f"the desk accessory script passes --check: {result.stderr}")

for what, source, message in [("version written twice", "Twice.bin", "is written 2 times"),
                              ("no version", "Bare.bin", "no version found")]:
    result = installer_script(f"name: Test Kit\npackages:\n  - name: P\n"
                              f"    files: [{{ name: DA, source: {source}, folder: apple-menu-items }}]\n")
    check(result.returncode == 0 and message in result.stderr and "installed only where it is absent" in result.stderr,
          f"{what}: a warning: {result.stderr.strip()}")
for what, files, message in [
    ("desk accessory with another file", "{ name: DA, source: Text.bin, folder: apple-menu-items },"
                                         " { name: Payload, source: Payload.bin, folder: target-disk }",
     "goes in a package of its own"),
    ("two desk accessories in a file", "{ name: DA, source: Pair.bin, folder: apple-menu-items }",
     "holds several desk accessories"),
]:
    result = installer_script(f"name: Test Kit\npackages:\n  - name: P\n    files: [{files}]\n")
    check(result.returncode == 3 and message in result.stderr, f"{what} refused: {result.stderr.strip()}")

installer_script(DA_KIT)
GOOD = open(f"{work}/Test Kit Script.r").read()
for what, text, message in [
    ("valid desk accessory script", GOOD, None),
    ("atoms that compare another version", GOOD.replace("kTextDADAVersion, 3000, 0,", "0x01208001, 3000, 0,"),
     "(profile rule 4)"),
    ("version function of other code", GOOD.replace("resource 'invc' (3000) { 'infn', 3000,",
                                                    "resource 'invc' (3000) { 'infn', 3500,"),
     "not one of this tool's version functions"),
    ("unknown question", GOOD.replace("resource 'inrf' (3500) { 'infn', 3500, 1,",
                                      "resource 'inrf' (3500) { 'infn', 3500, 4,"), "question 4 is unknown"),
]:
    with open(f"{work}/hand.r", "w") as f:
        f.write(text)
    subprocess.run([rez, f"{work}/hand.r", "-I", f"{ROOT}/RIncludes", "-o", f"{work}/hand.bin"], check=True)
    result = subprocess.run([tool, "--check", f"{work}/hand.bin"], capture_output=True, text=True)
    if message is None:
        check(result.returncode == 0 and not result.stderr, f"{what} passes: {result.stderr.strip()}")
    else:
        check(result.returncode == 2 and message in result.stderr, f"{what} refused: {result.stderr.strip()}")

# Bundles: named sets of packages, listed first in Custom Install; one of
# them is what Easy Install installs. A bundle with a desk accessory is
# written twice, as the desk accessory's package is.
BUNDLE_KIT = """\
name: Test Kit
easy-install-bundle: With DA
packages:
  - name: Payload
    files: [{ name: Payload, source: Payload.bin, folder: target-disk }]
  - name: Notes
    files: [{ name: Notes, source: Notes.bin, folder: control-panels }]
  - name: Text DA
    files: [{ name: Text DA, source: Text.bin, folder: apple-menu-items }]
bundles:
  - name: Both
    packages: [Payload, Notes]
  - name: With DA
    easy-install-text: Payload and the desk accessory
    about: { text: What the bundle holds. }
    packages: [Payload, Text DA]
"""
result = installer_script(BUNDLE_KIT)
check(result.returncode == 0, f"bundle kit accepted: {result.stderr}")
res = {(t, i): codec.decode(t, d) for t, i, _, _, d in codec.resources(script)}
parts = lambda i: [(x["type"], x["id"]) for x in res[("inpk", i)]["parts"]]
check(parts(2000) == parts(1000) + parts(1001) and res[("inpk", 2000)]["name"] == "Both",
      "a bundle holds the parts of its packages")
check(parts(2001) == parts(1000) + parts(1002) and parts(2501) == parts(1000) + parts(1502)
      and res[("inpk", 2501)]["flags"] == 0x8000 and res[("inpk", 2001)]["comment"] == 2001
      and res[("inpc", 2001)]["text"] == 2001,
      "a bundle with a desk accessory, for System 7 and for System 6, with its information window")
rules = {i: v["clauses"] for (t, i), v in res.items() if t == "inrl"}
added = [[x["id"] for c in rules[r["id"]] if c["clause"] == "addCustomItems" for x in c["packages"]]
         for r in res[("infr", 766)]["sets"][0]["rules"]]
check(added == [[2000], [2501], [2001], [1000], [1001], [1502], [1002]], f"Custom Install lists the bundles first: {added}")
both = [c for c in rules[res[("infr", 766)]["sets"][0]["rules"][0]["id"]] if c["clause"] == "checkAnyNonAssertion"]
check(len(both) == 4, "a bundle is hidden when one of its packages would be")
easy = res[("infr", 1)]["sets"]
easy_added = [x["id"] for st in easy for r in st["rules"] for c in rules[r["id"]] if c["clause"] == "addPackages"
              for x in c["packages"]]
check(len(easy) == 4 and len(easy[0]["rules"]) == 1 and sorted(easy_added) == [1000, 1002, 1502],
      f"Easy Install: the bundle's description, its packages only, then the message for a disk without a System:"
      f" {easy_added}")
result = subprocess.run([tool, "--check", script], capture_output=True, text=True)
check(result.returncode == 0 and not result.stderr, f"the bundle script passes --check: {result.stderr}")

for what, change, message in [
    ("bundle of an unknown package", ("packages: [Payload, Notes]", "packages: [Payload, Other]"),
     'no package, or several, is named "Other"'),
    ("bundle named as a package", ("  - name: Both", "  - name: Notes"), "is already the name of a package"),
    ("package twice in a bundle", ("packages: [Payload, Notes]", "packages: [Payload, Payload]"),
     "is already in this bundle"),
    ("unknown easy-install bundle", ("easy-install-bundle: With DA", "easy-install-bundle: Other"), 'no bundle is named "Other"'),
]:
    result = installer_script(BUNDLE_KIT.replace(*change))
    check(result.returncode == 3 and message in result.stderr, f"{what} refused: {result.stderr.strip()}")

installer_script(BUNDLE_KIT)
GOOD = open(f"{work}/Test Kit Script.r").read()
for what, text, message in [
    ("valid bundle script", GOOD, None),
    ("Easy Install adding a bundle", GOOD.replace("addPackages { { 1000 } }", "addPackages { { 2000 } }"),
     "(profile rule 2)"),
]:
    with open(f"{work}/hand.r", "w") as f:
        f.write(text)
    subprocess.run([rez, f"{work}/hand.r", "-I", f"{ROOT}/RIncludes", "-o", f"{work}/hand.bin"], check=True)
    result = subprocess.run([tool, "--check", f"{work}/hand.bin"], capture_output=True, text=True)
    if message is None:
        check(result.returncode == 0 and not result.stderr, f"{what} passes: {result.stderr.strip()}")
    else:
        check(result.returncode == 2 and message in result.stderr, f"{what} refused: {result.stderr.strip()}")

# requires: a file the target must hold before anything is installed, here
# below System 7 only; unless-present: a file that leaves a package out.
CONDITION_KIT = """\
name: Test Kit
requires:
  - { name: AppleTalk, folder: system-folder, min-version: "58.0", when-system-before: "7.0", message: Run the network installer first. }
packages:
  - name: Payload
    unless-present: [{ name: Open Transport Library, folder: extensions, label: Open Transport }]
    files: [{ name: Payload, source: Payload.bin, folder: target-disk }]
"""
result = installer_script(CONDITION_KIT)
check(result.returncode == 0, f"kit with conditions accepted: {result.stderr}")
res = {(t, i): codec.decode(t, d) for t, i, _, _, d in codec.resources(script)}
rules = {i: v["clauses"] for (t, i), v in res.items() if t == "inrl"}
check(res[("intf", 4000)]["path"] == "special-extn:Open Transport Library"
      and res[("intf", 4001)]["path"] == "special-macs:AppleTalk", "the two files only looked for")
clauses = lambda r: [c["clause"] for c in rules[r["id"]]]
easy = res[("infr", 1)]["sets"]
check(clauses(easy[0]["rules"][0]) == ["checkAnyAssertion", "checkAnyNonAssertion", "checkAnyNonAssertion", "reportVolError"]
      and rules[easy[0]["rules"][0]["id"]][3]["text"] == "Run the network installer first.\r",
      f"Easy Install: the requirement's message first: {clauses(easy[0]['rules'][0])}")
check(clauses(easy[1]["rules"][0]) == ["checkAnyAssertion", "checkAnyNonAssertion", "checkAnyNonAssertion"]
      and clauses(easy[1]["rules"][1]) == ["checkAnyAssertion"]
      and clauses(easy[-1]["rules"][-1]) == ["checkAnyAssertion", "addUserDescription"]
      and rules[easy[-1]["rules"][-1]["id"]][1]["text"] == "The selected disk has Open Transport: Payload is not installed.\r",
      "the package stops on the requirement, then on the file that leaves it out, named by its label")
custom = res[("infr", 766)]["sets"][0]["rules"]
check(clauses(custom[0])[-1] == "reportVolError" and clauses(custom[1]).count("checkAnyNonAssertion") == 3,
      "Custom Install: the requirement's message, and the package hidden by the file")
global_rules = [rules[r["id"]] for r in res[("infr", 765)]["sets"][0]["rules"]]
check(any(c["clause"] == "checkFileVersion" and c.get("fileSpec") == 4001 for g in global_rules for c in g)
      and any(c["clause"] == "checkFileVersion" and c.get("fileSpec") == 1 and c.get("version") == "07008000"
              for g in global_rules for c in g),
      "framework 765 reads the required file's version, and the System bound")
result = subprocess.run([tool, "--check", script], capture_output=True, text=True)
check(result.returncode == 0 and not result.stderr, f"the conditions script passes --check: {result.stderr}")

# Two packages that one file leaves out share one message, on the first;
# an empty easy-install-text adds no line.
result = installer_script("""\
name: Test Kit
packages:
  - name: One
    about: { text: What One holds. }
    unless-present: [{ name: Open Transport Library, folder: extensions, label: Open Transport }]
    files: [{ name: Payload, source: Payload.bin, folder: target-disk }]
  - name: Two
    easy-install-text: ""
    unless-present: [{ name: Open Transport Library, folder: extensions }]
    files: [{ name: Notes, source: Notes.bin, folder: target-disk }]
""")
check(result.returncode == 0, f"kit with a shared condition accepted: {result.stderr}")
res = {(t, i): codec.decode(t, d) for t, i, _, _, d in codec.resources(script)}
rules = {i: v["clauses"] for (t, i), v in res.items() if t == "inrl"}
easy = res[("infr", 1)]["sets"]
texts = [[c.get("text") for c in rules[r["id"]] if c["clause"] == "addUserDescription"] for s in easy for r in s["rules"]]
flat = [x for tx in texts for x in tx]
check(texts[-1] == ["The selected disk has Open Transport: One and Two are not installed.\r"]
      and sum("not installed" in x for x in flat) == 1,
      f"one message for both packages, after their lines: {texts}")
check(flat.count("One\r") == 1 and "Two\r" not in flat, f"One's line, none for Two: {texts}")
check(res[("inpc", 1000)]["version"] == "02008000",
      f"without a version in the kit, the window shows the file's 'vers' 1: {res[('inpc', 1000)]}")

print("failed" if failures else "all checks passed")
sys.exit(1 if failures else 0)
