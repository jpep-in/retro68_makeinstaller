# SPDX-License-Identifier: GPL-3.0-or-later
"""Checks the script that InstallerScript writes for a small kit: decodes
it with the codec of prototypes/installer-script.py and compares it with the
protection contract of PLAN.md, section 3. Also checks that kits outside
profile P1 are refused.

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
result = installer_script("""\
name: Test Kit
packages:
  - name: Payload
    description: Payload 2.0
    files:
      - { name: Payload, source: Payload.bin, folder: target-disk }
    remove:
      - { name: Old Payload, folder: extensions }
  - name: Notes
    restart: true
    files:
      - { name: Notes, source: Notes.bin, folder: control-panels, path: Sub Folder }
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

check([(s["flags"], len(s["rules"])) for s in res[("infr", 765)]["sets"]] == [(0x8000, 12)],
      "framework 765: six rules per copied file")
check([(s["flags"], len(s["rules"])) for s in res[("infr", 1)]["sets"]] == [(0, 3), (0, 3)],
      "Easy Install: one set per package")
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

for what, kit, message in [
    ("application folder", "files: [{ name: A, source: Payload.bin, folder: application }]", "not supported yet"),
    ("missing source", "files: [{ name: A, source: Absent.bin, folder: target-disk }]", "Absent.bin"),
    ("same target twice", "files: [{ name: A, source: Payload.bin, folder: target-disk },"
                          " { name: a, source: Payload.bin, folder: target-disk }]", "already installed"),
    ("same name on the distribution disk", "files: [{ name: A, source: Payload.bin, folder: target-disk },"
                                           " { name: a, source: Notes.bin, folder: extensions }]",
     "Notes.bin and Payload.bin would both be"),
    ("empty package", "description: nothing", "installs nothing"),
]:
    result = installer_script(f"name: Test Kit\npackages:\n  - name: P\n    {kit}\n")
    check(result.returncode == 3 and message in result.stderr, f"{what} refused: {result.stderr.strip()}")

print("failed" if failures else "all checks passed")
sys.exit(1 if failures else 0)
