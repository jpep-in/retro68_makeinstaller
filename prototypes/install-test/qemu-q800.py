# SPDX-License-Identifier: GPL-3.0-or-later
"""Runs a Quadra 800 under QEMU (machine q800, 68040), for the Systems that
Snow cannot start, such as Mac OS 8.1: SCSI disks, keys and screen captures
at fixed wall-clock times, through QMP. No mouse: the Finder and the
Installer are driven by keyboard.

Usage: python3 -I qemu-q800.py WORKDIR ROM ID=IMAGE... -- STEP...
IMAGE is a partitioned image, used in place: pass copies. STEP is
SECONDS:ACTION[:ARG], with ACTION one of
  shot NAME     capture the screen to WORKDIR/NAME.png
  type TEXT     type lowercase letters, digits and spaces
  key COMBO     press QEMU qcodes together, "-" separated: meta_l-o (Command-O),
                shift-tab, ret, kp_enter, power
  quit          stop QEMU
QEMU stops by itself when Mac OS shuts the Macintosh down; the steps after
that are not run.
"""
import json, os, socket, subprocess, sys, time

if "--" not in sys.argv or len(sys.argv) < 5:
    sys.exit(__doc__)
work, rom = sys.argv[1], sys.argv[2]
split = sys.argv.index("--")
disks, steps = sys.argv[3:split], sys.argv[split + 1:]
os.makedirs(work, exist_ok=True)
sock_path = f"/tmp/qemu-q800-{os.getpid()}.sock"  # a Unix socket path must be short
args = ["qemu-system-m68k", "-M", "q800", "-m", "128", "-bios", rom, "-display", "none",
        "-rtc", "base=2026-10-16T12:00:00", "-qmp", f"unix:{sock_path},server=on,wait=off"]
for d in disks:
    sid, image = d.split("=", 1)
    args += ["-drive", f"file={image},format=raw,if=none,id=hd{sid}",
             "-device", f"scsi-hd,scsi-id={sid},drive=hd{sid}"]
qemu = subprocess.Popen(args, stdout=open(f"{work}/qemu.log", "w"), stderr=subprocess.STDOUT)
start = time.time()
for _ in range(50):
    try:
        s = socket.socket(socket.AF_UNIX)
        s.connect(sock_path)
        break
    except OSError:
        time.sleep(0.1)
qmp_file = s.makefile("rw")
qmp_file.readline()  # greeting


def qmp(command, **arguments):
    qmp_file.write(json.dumps({"execute": command, "arguments": arguments}) + "\n")
    qmp_file.flush()
    while True:  # skip events
        reply = json.loads(qmp_file.readline())
        if "return" in reply or "error" in reply:
            return reply


qmp("qmp_capabilities")
for step in steps:
    at, action, *rest = step.split(":", 2)
    arg = rest[0] if rest else ""
    time.sleep(max(0, float(at) - (time.time() - start)))
    if qemu.poll() is not None:
        print(f"{time.time() - start:6.1f} QEMU stopped before {step}")
        break
    if action == "shot":
        reply = qmp("screendump", filename=f"{work}/{arg}.png", format="png")
    elif action == "type":
        for c in arg:
            reply = qmp("send-key", keys=[{"type": "qcode", "data": "spc" if c == " " else c}])
            time.sleep(0.05)
    elif action == "key":
        reply = qmp("send-key", keys=[{"type": "qcode", "data": k} for k in arg.split("-")])
    elif action == "quit":
        reply = qmp("quit")
    else:
        sys.exit(f"unknown action in {step}")
    print(f"{time.time() - start:6.1f} {step} {reply.get('error', '')}", flush=True)
try:
    qemu.wait(timeout=30)
except subprocess.TimeoutExpired:
    qemu.kill()
if os.path.exists(sock_path):
    os.unlink(sock_path)
print(f"QEMU exit {qemu.returncode}")
