# SPDX-License-Identifier: GPL-3.0-or-later
"""Builds one installation test case: payload, Installer 3.4 script, target disk.

Usage: python3 -I mkkit.py OUTDIR SRC_DATE TARGET_STATE [TARGET_DATE]
  SRC_DATE      creation date written in the source 'infs' (YYYY-MM-DD, or 0)
  TARGET_STATE  empty | existing
  TARGET_DATE   creation date of the existing target file (YYYY-MM-DD)

The payload's own creation date (MacBinary header) is always 1995-01-01.
"""
import datetime, importlib.util, os, struct, subprocess, sys

P = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
# Retro68 toolchain and Mamba checkout: RETRO68_TOOLCHAIN and MAMBA_REPO,
# beside this repository by default.
T = os.path.join(os.environ.get("RETRO68_TOOLCHAIN", os.path.join(P, "..", "Retro68-build", "toolchain")), "bin") + "/"
MAMBA = os.environ.get("MAMBA_REPO", os.path.join(P, "..", "mamba"))
TEMPLATE = "/Applications/Mini vMac/boot608.hda"


def load(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    return m


codec = load("codec", f"{P}/prototypes/installer-script.py")
mb = load("mb", f"{P}/prototypes/macbinary.py")


def macdate(s):
    if s == "0":
        return 0
    d = datetime.datetime.strptime(s, "%Y-%m-%d")
    return int((d - datetime.datetime(1904, 1, 1)).total_seconds())


out, src_date, state = sys.argv[1], sys.argv[2], sys.argv[3]
SRC_VOLUME = os.environ.get("SRC_VOLUME", "System 6.0.8")
tgt_date = sys.argv[4] if len(sys.argv) > 4 else "1990-01-01"
os.makedirs(out, exist_ok=True)
env = dict(os.environ, HOME=out)

# Payload: TEXT/ttxt, data fork only, payload creation date 1995-01-01.
new_text = b"NEW payload installed by the Installer\r"
pay_date = macdate("1995-01-01")
open(f"{out}/Payload.bin", "wb").write(
    mb.macbinary(new_text, b"", "Payload", b"TEXTttxt" + b"\0" * 24, pay_date, pay_date))

# Script resources.
res = {
    ("infs", 1000): {"type": "TEXT", "creator": "ttxt", "date": macdate(src_date), "flags": 0,
                     "path": SRC_VOLUME + ":Payload"},
    ("infs", 1001): {"type": "TEXT", "creator": "ttxt", "date": 0, "flags": 0, "path": ":Payload"},
    ("infa", 1000): {"format": 0, "flags": 0x2013, "target": 1001, "source": 1000,
                     "size": len(new_text), "description": "Payload"},
    ("inpk", 1000): {"format": 0, "flags": 0xA000, "comment": 0, "size": len(new_text),
                     "name": "Payload", "parts": [{"type": "infa", "id": 1000}]},
    ("inrl", 1000): {"format": 0, "flags": 0, "clauses": [
        {"clause": "addUserDescription", "text": "Payload test\r"},
        {"clause": "addPackages", "packages": [{"id": 1000}]}]},
    ("infr", 1): {"format": 0, "sets": [{"flags": 0, "rules": [{"id": 1000}]}]},
}
lines = []
for (t, i), v in res.items():
    data = codec.encode(t, v)
    assert codec.decode(t, data) == v
    lines.append(f"data '{t}' ({i}) {{ $\"{data.hex().upper()}\" }};")
open(f"{out}/script.r", "w").write("\n".join(lines) + "\n")
subprocess.run([T + "Rez", f"{out}/script.r", "-o", f"{out}/Kit Script.bin", "-t", "bbkr", "-c", "bbkr"], check=True)
# Give the script its Mac name in the MacBinary header (hcopy -m uses it).
raw = bytearray(open(f"{out}/Kit Script.bin", "rb").read())
name = b"Kit Script"
raw[1] = len(name); raw[2:65] = name.ljust(63, b"\0")
struct.pack_into(">H", raw, 124, mb.crc_ccitt(bytes(raw[:124])))
open(f"{out}/Kit Script.bin", "wb").write(raw)

# Target volume "Cible", 800 KB, optionally with an existing older/newer file.
vol = f"{out}/cible.vol"
with open(vol, "wb") as f:
    f.truncate(819200)
subprocess.run([T + "hformat", "-l", "Cible", vol], env=env, check=True, capture_output=True)
if state == "existing":
    d = macdate(tgt_date)
    open(f"{out}/Old.bin", "wb").write(
        mb.macbinary(b"OLD file already on the target\r", b"", "Payload", b"TEXTttxt" + b"\0" * 24, d, d))
    subprocess.run([T + "hmount", vol], env=env, check=True, capture_output=True)
    subprocess.run([T + "hcopy", "-m", f"{out}/Old.bin", ":Payload"], env=env, check=True)
    subprocess.run([T + "humount"], env=env, check=True)
subprocess.run(["python3", "-I", f"{MAMBA}/scripts/partition-image.py", TEMPLATE, vol, f"{out}/cible.hda"], check=True)
print("built", out, "src_date", src_date, "target", state, tgt_date if state == "existing" else "")
