# SPDX-License-Identifier: GPL-3.0-or-later
"""Checks RIncludes/InstallerScriptTypes.r: every resource written with
these types must compile to the bytes that the codec of
prototypes/installer-script.py gives, itself checked on Apple's scripts.

Usage: python3 -I tests/check-templates.py REZ WORK_FOLDER [SCRIPT.bin...]
Without scripts, compiles synthetic vectors that cover every type, format
and clause. With scripts (MacBinary), also rewrites each of their resources
of these types in Rez, compiles them and compares the bytes.
"""
import importlib.util
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
spec = importlib.util.spec_from_file_location("codec", f"{ROOT}/prototypes/installer-script.py")
codec = importlib.util.module_from_spec(spec)
spec.loader.exec_module(codec)

TYPES = ("infs", "intf", "infa", "inra", "inpk", "icmt", "inpc", "inrl", "infr", "invc", "inrf")


def string(text):
    """Rez string literal; bytes outside plain ASCII written as \\0xNN."""
    out = ""
    for b in text.encode("mac_roman"):
        out += chr(b) if 0x20 <= b < 0x7F and chr(b) not in '"\\?' else f"\\0x{b:02X}"
    return f'"{out}"'


def ostype(text):
    return f"0x{int.from_bytes(text.encode('mac_roman'), 'big'):08X}"


def field(kind, value):
    if isinstance(kind, tuple):
        if kind[0] == "flags":
            return str(value)
        return "{ " + "; ".join(fields(kind[2], item) for item in value) + " }"
    if kind == "ostype":
        return ostype(value)
    if kind == "version":
        return "0x" + value
    if kind in ("pstr", "pstr1"):
        return string(value)
    return str(value)


def fields(schema, value):
    return ", ".join(field(kind, value[name]) for name, kind in schema)


def body(rtype, value):
    """Resource body in the syntax of InstallerScriptTypes.r."""
    if rtype in ("infs", "icmt"):
        return fields(codec.PLAIN[rtype], value)
    if rtype in ("inpk", "infr"):
        return fields(codec.FORMATTED[rtype][0], value)
    if rtype in ("invc", "inrf"):  # format and flags are fixed at 0
        return fields(codec.FORMATTED[rtype][0][1:], value)
    if rtype == "inrl":
        keys = {name: key for key, (name, _) in codec.CLAUSES.items()}
        clauses = [f"{c['clause']} {{ {fields(codec.CLAUSES[keys[c['clause']]][1], c)} }}" for c in value["clauses"]]
        return f"{value['flags']}, {{ " + ", ".join(clauses) + " }"
    return f"format{value['format']} {{ {fields(codec.FORMATTED[rtype][value['format']], value)} }}"


def vectors():
    """One resource of each type and format, and every clause, with odd and
    even strings, negative IDs and the largest unsigned values."""
    clauses = []
    for key, (name, schema) in codec.CLAUSES.items():
        c = {"clause": name}
        for fname, kind in schema:
            if kind == "ostype":
                c[fname] = "vers"
            elif kind == "version":
                c[fname] = "02008001"
            elif kind == "pstr":
                c[fname] = "Café\r" if key % 2 else "even"
            elif isinstance(kind, tuple):
                c[fname] = [{kind[2][0][0]: v} for v in ((-1, 2, 70000) if kind is codec.LONG_LIST else (-3, 4))]
            else:
                c[fname] = -key if kind.startswith("s") else 0xFFFFFFFF if kind == "u32" else key
        clauses.append(c)
    return [
        ("infs", 1000, {"type": "TEXT", "creator": "ttxt", "date": 0xFFFFFFFF, "flags": 0x4000,
                        "path": "System 6.0.8:Payload"}),
        ("infs", -2, {"type": "\0\0\0\0", "creator": "????", "date": 0, "flags": 0, "path": ""}),
        ("intf", 1000, {"format": 0, "flags": 0, "type": "TEXT", "creator": "ttxt", "searchProc": 0,
                        "path": "special-extn:Odd"}),
        ("intf", 1001, {"format": 1, "flags": 0x8000, "type": "INIT", "creator": "Mmba", "finderFlags": 0x0100,
                        "created": 1, "modified": 0xFFFFFFFF, "searchProc": -1, "path": ":Even"}),
        ("infa", 1000, {"format": 0, "flags": 0x2013, "target": 1000, "source": -1, "size": 0xFFFFFFFF,
                        "description": "File atom"}),
        ("infa", 1001, {"format": 1, "flags": 0xE093, "size": 12, "finderFlags": 0, "target": 1001,
                        "sources": [{"source": 1000, "dataSize": 5, "rsrcSize": 7},
                                    {"source": 1001, "dataSize": 0, "rsrcSize": 0xFFFFFFFF}],
                        "sourceVersion": "02008000", "versionCompare": 128, "extender": 0,
                        "description": "Été"}),
        ("infa", 1002, {"format": 1, "flags": 0xC003, "size": 0, "finderFlags": 0, "target": 1002,
                        "sources": [], "sourceVersion": "00000000", "versionCompare": 0, "extender": 0,
                        "description": ""}),
        ("inra", 2000, {"format": 1, "flags": 0x20C3, "size": 36, "target": 1, "type": "DRVR", "targetID": 62,
                        "attributes": 0x50, "name": ".MItst",
                        "parts": [{"source": 1000, "type": "DRVR", "id": 62, "size": 30, "name": ".MItst"},
                                  {"source": -1, "type": "part", "id": -2, "size": 0xFFFFFFFF, "name": "Even"}],
                        "sourceVersion": "02008000", "versionCompare": 1, "extender": 0, "description": "Odd"}),
        ("inra", 3000, {"format": 1, "flags": 0x4049, "size": 0, "target": 1, "type": "DRVR", "targetID": 0,
                        "attributes": 0, "name": "", "parts": [{"source": 0, "type": "    ", "id": 0, "size": 0,
                                                                "name": ""}],
                        "sourceVersion": "00000000", "versionCompare": 0, "extender": -3, "description": ""}),
        ("invc", 1, {"format": 0, "flags": 0, "codeType": "infn", "codeID": 1, "memory": 0, "summary": "Version"}),
        ("inrf", 2003, {"format": 0, "flags": 0, "codeType": "infn", "codeID": -2000, "refCon": -4,
                        "memory": 0xFFFFFFFF, "summary": "Odd"}),
        ("inpk", 1000, {"format": 0, "flags": 0xA000, "comment": 0, "size": 12, "name": "Payload",
                        "parts": [{"type": "infa", "id": 1000}, {"type": "inpk", "id": -5}]}),
        ("inpk", 1001, {"format": 0, "flags": 0, "comment": 128, "size": 0, "name": "Pack", "parts": []}),
        ("icmt", 128, {"date": 2871763200, "version": 0x02008000, "icon": -16455, "text": "Comment"}),
        ("inpc", 1000, {"format": 1, "date": 0xFFFFFFFF, "version": "02018000", "ram": 524288, "icon": 1024,
                        "text": -1000}),
        ("inrl", 1000, {"format": 0, "flags": 0, "clauses": clauses}),
        ("inrl", 1001, {"format": 0, "flags": 0xFFFF, "clauses": []}),
        # Not an empty list after a full one of the same name: Retro68's Rez
        # gives the empty one the count of the last full one.
        ("infr", 765, {"format": 0, "sets": [{"flags": 0x8000, "rules": [{"id": 1000}, {"id": 1001}]},
                                             {"flags": 0, "rules": [{"id": -1}]}]}),
    ]


def check(name, resources, rez, work):
    """Compiles the resources with Rez and compares them to the codec's bytes."""
    source = f"{work}/{name}.r"
    with open(source, "w", encoding="latin-1") as f:
        f.write('#include "InstallerScriptTypes.r"\n')
        for rtype, rid, value in resources:
            f.write(f"resource '{rtype}' ({rid}) {{ {body(rtype, value)} }};\n")
    out = f"{work}/{name}.bin"
    subprocess.run([rez, source, "-I", f"{ROOT}/RIncludes", "-o", out], check=True)
    compiled = {(t, i): data for t, i, _, _, data in codec.resources(out)}
    failed = 0
    for rtype, rid, value in resources:
        if compiled.get((rtype, rid)) != codec.encode(rtype, value):
            print(f"{name}: '{rtype}' {rid} differs")
            failed += 1
    counts = {}
    for rtype, _, _ in resources:
        counts[rtype] = counts.get(rtype, 0) + 1
    print(f"{name}: {len(resources) - failed} of {len(resources)} identical",
          " ".join(f"{t}={n}" for t, n in sorted(counts.items())))
    return failed


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    rez, work = sys.argv[1], sys.argv[2]
    os.makedirs(work, exist_ok=True)
    failed = check("vectors", vectors(), rez, work)
    for n, path in enumerate(sys.argv[3:]):
        resources, compressed, other = [], 0, 0
        for t, i, _, _, data in codec.resources(path):
            if t not in TYPES:
                continue
            try:
                value = codec.decode(t, data)
            except codec.Unexplained:  # compressed by Apple: no layout to compare
                compressed += 1
                continue
            if t == "inra" and value["format"] != 1:
                other += 1  # format 0, of 3.x scripts, which profile P2 does not write
            elif t in ("invc", "inrf") and value["flags"]:
                other += 1  # flags reserved by Apple
            else:
                resources.append((t, i, value))
        print(os.path.basename(path) + (f" ({compressed} compressed resources left out)" if compressed else "")
              + (f" ({other} resources of other formats left out)" if other else ""))
        failed += check(f"script{n}", resources, rez, work)
    sys.exit(1 if failed else 0)


main()
