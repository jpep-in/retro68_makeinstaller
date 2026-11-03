# SPDX-License-Identifier: GPL-3.0-or-later
"""Builds one installation test case in script format 4.x: a payload with a
'vers' 1 resource, a script whose file atom compares versions, and a target
disk.

Usage: python3 -I mkkit4.py OUTDIR TARGET [TARGET_VERS TARGET_DATE] [--custom]
  TARGET       absent | vers | novers
  TARGET_VERS  version of the existing target file, as BCD hex (e.g. 03008000)
  TARGET_DATE  creation date of the existing target file (YYYY-MM-DD)
  --custom     add a Custom Install framework (766) that lists the package
               only when the target is absent or older than the payload

The payload is version 2.0 (02008000), created 1995-01-01; the source 'infs'
carries that real date. SRC_VOLUME (environment, default "System 6.0.8") is
the name of the volume that holds the payload.
"""
import datetime, importlib.util, os, struct, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
P = os.path.dirname(os.path.dirname(HERE))
# Retro68 toolchain and Mamba checkout: RETRO68_TOOLCHAIN and MAMBA_REPO,
# beside this repository by default.
T = os.path.join(os.environ.get("RETRO68_TOOLCHAIN", os.path.join(P, "..", "Retro68-build", "toolchain")), "bin") + "/"
MAMBA = os.environ.get("MAMBA_REPO", os.path.join(P, "..", "mamba"))
TEMPLATE = "/Applications/Mini vMac/boot608.hda"
PAYLOAD_VERS = "02008000"


def load(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    return m


codec = load("codec", f"{P}/prototypes/installer-script.py")
mb = load("mb", f"{P}/prototypes/macbinary.py")


def macdate(s):
    d = datetime.datetime.strptime(s, "%Y-%m-%d")
    return int((d - datetime.datetime(1904, 1, 1)).total_seconds())


def vers_resource(bcd):
    """'vers' 1 data: version, stage, release, region, short and long strings."""
    major = int(bcd[0:2], 16)
    short = f"{major >> 4}{major & 15}".lstrip("0") + f".{int(bcd[2], 16)}"
    s = short.encode()
    return bytes.fromhex(bcd) + b"\0\0" + bytes([len(s)]) + s + bytes([len(s)]) + s


def make_file(out, name, text, bcd, date):
    """MacBinary TEXT/ttxt file with a data fork and, if bcd, a 'vers' 1 resource."""
    data_path = f"{out}/{name}.data"
    open(data_path, "wb").write(text)
    if bcd:
        open(f"{out}/{name}.r", "w").write(f"data 'vers' (1) {{ $\"{vers_resource(bcd).hex().upper()}\" }};\n")
        subprocess.run([T + "Rez", f"{out}/{name}.r", "-o", f"{out}/{name}.bin", "--data", data_path,
                        "-t", "TEXT", "-c", "ttxt"], check=True)
        raw = bytearray(open(f"{out}/{name}.bin", "rb").read())
    else:
        raw = bytearray(mb.macbinary(text, b"", name, b"TEXTttxt" + b"\0" * 24))
    raw[1] = len(b"Payload"); raw[2:65] = b"Payload".ljust(63, b"\0")
    struct.pack_into(">LL", raw, 91, date, date)
    struct.pack_into(">H", raw, 124, mb.crc_ccitt(bytes(raw[:124])))
    open(f"{out}/{name}.bin", "wb").write(raw)
    dlen, rlen = struct.unpack_from(">ll", raw, 83)
    return dlen, rlen


args = [a for a in sys.argv[1:] if a != "--custom"]
custom = "--custom" in sys.argv
out, target = args[0], args[1]
tgt_vers = args[2] if len(args) > 2 else None
tgt_date = args[3] if len(args) > 3 else "1990-01-01"
src_volume = os.environ.get("SRC_VOLUME", "System 6.0.8")
os.makedirs(out, exist_ok=True)
env = dict(os.environ, HOME=out)

pay_date = macdate("1995-01-01")
dlen, rlen = make_file(out, "Payload", b"NEW payload, version 2.0\r", PAYLOAD_VERS, pay_date)

res = {
    ("infs", 1000): {"type": "TEXT", "creator": "ttxt", "date": pay_date, "flags": 0,
                     "path": src_volume + ":Payload"},
    ("intf", 1001): {"format": 0, "flags": 0, "type": "TEXT", "creator": "ttxt", "searchProc": 0,
                     "path": ":Payload"},
    # copy, useVersProcToCompare, leaveAloneIfNewer, rsrcFork, dataFork
    ("infa", 1000): {"format": 1, "flags": 0x2093, "size": dlen + rlen, "finderFlags": 0,
                     "target": 1001, "sources": [{"source": 1000, "dataSize": dlen, "rsrcSize": rlen}],
                     "sourceVersion": PAYLOAD_VERS, "versionCompare": 0, "extender": 0,
                     "description": "Payload"},
    ("inpk", 1000): {"format": 0, "flags": 0xA000, "comment": 0, "size": dlen + rlen,
                     "name": "Payload", "parts": [{"type": "infa", "id": 1000}]},
    ("inrl", 1000): {"format": 0, "flags": 0, "clauses": [
        {"clause": "addUserDescription", "text": "Payload 2.0 (format 4)\r"},
        {"clause": "addPackages", "packages": [{"id": 1000}]}]},
    ("infr", 1): {"format": 0, "sets": [{"flags": 0, "rules": [{"id": 1000}]}]},
}
if custom:
    # Rule 1100 asserts 2000 when the target is at least version 2.0; rule
    # 1101 lists the package only when that assertion is absent.
    res[("inrl", 1100)] = {"format": 0, "flags": 0, "clauses": [
        {"clause": "checkFileVersion", "fileSpec": 1001, "version": PAYLOAD_VERS},
        {"clause": "addAssertion", "assertions": [{"id": 2000}]}]}
    res[("inrl", 1101)] = {"format": 0, "flags": 0, "clauses": [
        {"clause": "checkAnyNonAssertion", "assertions": [{"id": 2000}]},
        {"clause": "addCustomItems", "packages": [{"id": 1000}]}]}
    res[("infr", 766)] = {"format": 0, "sets": [{"flags": 0x8000, "rules": [{"id": 1100}, {"id": 1101}]}]}

lines = []
for (t, i), v in res.items():
    data = codec.encode(t, v)
    assert codec.decode(t, data) == v, (t, i)
    lines.append(f"data '{t}' ({i}) {{ $\"{data.hex().upper()}\" }};")
open(f"{out}/script.r", "w").write("\n".join(lines) + "\n")
subprocess.run([T + "Rez", f"{out}/script.r", "-o", f"{out}/Kit Script.bin", "-t", "kajr", "-c", "kajr"], check=True)
raw = bytearray(open(f"{out}/Kit Script.bin", "rb").read())
raw[1] = len(b"Kit Script"); raw[2:65] = b"Kit Script".ljust(63, b"\0")
struct.pack_into(">H", raw, 124, mb.crc_ccitt(bytes(raw[:124])))
open(f"{out}/Kit Script.bin", "wb").write(raw)

vol = f"{out}/cible.vol"
with open(vol, "wb") as f:
    f.truncate(819200)
subprocess.run([T + "hformat", "-l", "Cible", vol], env=env, check=True, capture_output=True)
if target != "absent":
    make_file(out, "Old", b"OLD file already on the target\r", tgt_vers if target == "vers" else None,
              macdate(tgt_date))
    subprocess.run([T + "hmount", vol], env=env, check=True, capture_output=True)
    subprocess.run([T + "hcopy", "-m", f"{out}/Old.bin", ":Payload"], env=env, check=True)
    subprocess.run([T + "humount"], env=env, check=True)
subprocess.run(["python3", "-I", f"{MAMBA}/scripts/partition-image.py", TEMPLATE, vol, f"{out}/cible.hda"],
               check=True, capture_output=True)
print("built", out, "target", target, tgt_vers or "", tgt_date if target != "absent" else "",
      "custom" if custom else "")
