# SPDX-License-Identifier: GPL-3.0-or-later
"""Builds one case of the A0 policy (note 10) from a YAML kit: the same
source files (Payload 2.0 with 'vers' 1, Notes without), a kit that installs
them, its script written by InstallerScript, and a target disk.

Usage: python3 -I mkkit-yaml.py OUTDIR TARGET
  TARGET  "absent", "novers", or the version of the target Payload (BCD hex)

INSTALLERSCRIPT (environment) is the tool, build/InstallerScript by default.
The kit bears the name of the volume that holds the sources, SRC_VOLUME
("System 6.0.8" by default). Writes apps.txt, as mkkit-a2.py does. With
DIST_INSTALLER, Apple's Installer, MakeInstaller (MAKEINSTALLER, next to
InstallerScript by default) also writes the distribution disk dist.hda, with
the driver of the System image TEMPLATE.
"""
import importlib.util
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
spec = importlib.util.spec_from_file_location("mkkit_a2", f"{HERE}/mkkit-a2.py")
a2 = importlib.util.module_from_spec(spec)
spec.loader.exec_module(a2)

tool = os.environ.get("INSTALLERSCRIPT", f"{a2.P}/build/InstallerScript")
volume = os.environ.get("SRC_VOLUME", "System 6.0.8")
out, target = sys.argv[1], sys.argv[2]
os.makedirs(out, exist_ok=True)

src = a2.macdate("1995-01-01")
a2.make_file(out, "Payload", b"NEW payload, version 2.0\r", src, a2.NEW)
a2.make_file(out, "Notes", b"Notes, installed where absent\r", src)
files = []
if target != "absent":
    os.makedirs(f"{out}/target", exist_ok=True)
    a2.make_file(f"{out}/target", "Payload", b"OLD payload already on the target\r", a2.macdate("2000-01-01"),
                 None if target == "novers" else target)
    files = [("Payload", f"{out}/target/Payload.bin")]
a2.write_target(out, files)

with open(f"{out}/kit.yaml", "w") as f:
    f.write(f"""\
name: {volume}
packages:
  - name: Payload
    description: Payload 2.0
    files: [{{ name: Payload, source: Payload.bin, folder: target-disk }}]
  - name: Notes
    files: [{{ name: Notes, source: Notes.bin, folder: target-disk }}]
""")
subprocess.run([tool, f"{out}/kit.yaml", "-o", f"{out}/Kit Script.bin"], check=True)
with open(f"{out}/apps.txt", "w") as f:
    f.write(f"{out}/Payload.bin,{out}/Notes.bin")
if "DIST_INSTALLER" in os.environ:
    maker = os.environ.get("MAKEINSTALLER", os.path.join(os.path.dirname(tool), "MakeInstaller"))
    subprocess.run([maker, f"{out}/kit.yaml", "--installer", os.environ["DIST_INSTALLER"],
                    "--script", f"{out}/Kit Script.bin", "-o", f"{out}/dist.hda", "--driver-from", a2.TEMPLATE],
                   check=True)
print("built", out, target)
