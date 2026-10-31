# SPDX-License-Identifier: GPL-3.0-or-later
"""Runs Apple's own 'dcmp' 3 decompressor (System 7.5 to 7.5.5) on a bare
68040 emulated by qemu-system-m68k, and writes the decompressed resource.

Usage: python3 -I prototypes/dcmp3-qemu.py DCMP3.bin RESOURCE.bin OUTPUT

DCMP3.bin is the raw 'dcmp' 3 resource (7,696 bytes in System 7.5);
RESOURCE.bin is the raw compressed resource, starting with $A89F6572.
Nothing of Apple's is stored by this script: both are read from the
user's own files.

Memory layout: harness at $10000, code at $20000, resource at $30000,
output at $100000, stack below $8000. The harness pushes a word for the
result, then the source pointer (resource + 18, after the header), the
destination pointer and the header pointer, calls the entry at offset $20
of the code, then writes $DEADBEEF at $7F00 and loops. QMP polls the
marker and saves the output with pmemsave. The calling convention is
inferred from the disassembly of the entry (three long parameters, Pascal
order, word result); it is an observation, not Apple documentation.
"""
import json
import os
import socket
import struct
import subprocess
import sys
import tempfile
import time

HARNESS, CODE, RES, DEST = 0x10000, 0x20000, 0x30000, 0x100000


def run(code, resource, workdir):
    ulen = struct.unpack_from(">L", resource, 8)[0]
    harness = (bytes.fromhex("4ff900008000558f")
               + b"\x2f\x3c" + struct.pack(">L", RES + 18)
               + b"\x2f\x3c" + struct.pack(">L", DEST)
               + b"\x2f\x3c" + struct.pack(">L", RES)
               + b"\x4e\xb9" + struct.pack(">L", CODE + 0x20)
               + bytes.fromhex("23fcdeadbeef00007f0060fe"))
    paths = {}
    for name, data in (("harness", harness), ("code", code), ("resource", resource)):
        paths[name] = os.path.join(workdir, name + ".bin")
        open(paths[name], "wb").write(data)
    # Unix socket paths are limited to about 100 bytes: keep it short.
    sock = os.path.join(tempfile.gettempdir(), f"dcmp3-{os.getpid()}.sock")
    qemu = subprocess.Popen(
        ["qemu-system-m68k", "-M", "virt", "-cpu", "m68040", "-m", "64M",
         "-display", "none", "-serial", "none", "-monitor", "none",
         "-qmp", f"unix:{sock},server,nowait",
         "-device", f"loader,file={paths['harness']},addr={HARNESS},force-raw=on",
         "-device", f"loader,file={paths['code']},addr={CODE},force-raw=on",
         "-device", f"loader,file={paths['resource']},addr={RES},force-raw=on",
         "-device", f"loader,addr={HARNESS},cpu-num=0"],
        stderr=subprocess.DEVNULL)
    try:
        for _ in range(100):
            if os.path.exists(sock):
                break
            time.sleep(0.05)
        s = socket.socket(socket.AF_UNIX)
        s.connect(sock)
        f = s.makefile("rw")

        def command(name, **args):
            f.write(json.dumps({"execute": name, **({"arguments": args} if args else {})}) + "\n")
            f.flush()
            while True:
                reply = json.loads(f.readline())
                if "return" in reply or "error" in reply:
                    return reply

        f.readline()
        command("qmp_capabilities")
        mark = os.path.join(workdir, "mark.bin")
        out = os.path.join(workdir, "out.bin")
        for _ in range(40):
            time.sleep(0.25)
            command("pmemsave", val=0x7F00, size=4, filename=mark)
            if open(mark, "rb").read() == bytes.fromhex("deadbeef"):
                break
        else:
            raise RuntimeError("the decompressor did not return")
        command("pmemsave", val=DEST, size=ulen, filename=out)
        command("quit")
        return open(out, "rb").read()
    finally:
        qemu.wait(timeout=5)
        if os.path.exists(sock):
            os.remove(sock)


if __name__ == "__main__":
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    with tempfile.TemporaryDirectory() as work:
        data = run(open(sys.argv[1], "rb").read(), open(sys.argv[2], "rb").read(), work)
    open(sys.argv[3], "wb").write(data)
