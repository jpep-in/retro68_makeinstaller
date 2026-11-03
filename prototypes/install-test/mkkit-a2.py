# SPDX-License-Identifier: GPL-3.0-or-later
"""Builds one A2 installation test case in script format 4.x: source files,
a script, and a target disk that already holds some of the files.

Usage: python3 -I mkkit-a2.py OUTDIR KIND [ARGS]
  parent         package "Kit" with sub-packages "Alpha" (copies Alpha and
                 deletes Obsolete) and "Beta"; the target holds Alpha 3.0
                 (newer), Beta 1.0 (older) and Obsolete
  shared         same files; packages "Alpha" and "Ensemble" share the Alpha
                 atom; Custom Install lists "Alpha" only when Alpha is outdated
  invc MVRS [--rule] [--no-invc]
                 Payload compared by an 'invc' code resource that reads the
                 target's 'Mvrs' 128 resource; the target's 'vers' 1 says the
                 opposite of MVRS (BCD hex, or "none" for no 'Mvrs'); --rule
                 adds a rule function that removes the package when the
                 target's 'Mvrs' cannot be read; --no-invc compares the
                 target's 'vers' 1 instead, so that only the rule protects
  infs-target VERS
                 Payload whose target spec is an 'infs' instead of an 'intf';
                 VERS is the target's 'vers' 1 (BCD hex) or "absent"
  policy TARGET [--only RULE] [--guard]
                 contract of step A0 (global, Easy and Custom frameworks)
                 for a target Payload "absent", "novers" or of version
                 TARGET (BCD hex); --only keeps one rule (1500 to 1505) in
                 the global framework; --guard checks that the resource
                 fork exists before reading it

Source files are version 2.0, created 1995-01-01; the source 'infs' carry
that date. SRC_VOLUME (environment, default "System 6.0.8") is the name of
the volume that holds them. Writes apps.txt, the source files to copy to the
root of that volume, separated by ",".
"""
import datetime, importlib.util, os, struct, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
P = os.path.dirname(os.path.dirname(HERE))
# Retro68 toolchain and Mamba checkout: RETRO68_TOOLCHAIN and MAMBA_REPO,
# beside this repository by default.
T = os.path.join(os.environ.get("RETRO68_TOOLCHAIN", os.path.join(P, "..", "Retro68-build", "toolchain")), "bin") + "/"
MAMBA = os.environ.get("MAMBA_REPO", os.path.join(P, "..", "mamba"))
TEMPLATE = "/Applications/Mini vMac/boot608.hda"
NEW = "02008000"
# deleteWhenRemoving, deleteWhenInstalling, copy, useVersProcToCompare,
# leaveAloneIfNewer, rsrcFork, dataFork: the combination of Apple's System
# 7.5 script, without rsrcForkInDataFork (no compression here).
COPY_FLAGS = 0xE093
# deleteWhenRemoving, deleteWhenInstalling, rsrcFork, dataFork, no copy.
DELETE_FLAGS = 0xC003
PACKAGE_FLAGS = 0xA000  # showsOnCustom, dontForceRestart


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


def make_file(out, name, text, date, vers=None, mvrs=None):
    """MacBinary TEXT/ttxt file named name, with a data fork and optional
    'vers' 1 and 'Mvrs' 128 resources; returns (data size, rsrc size)."""
    base = f"{out}/{name}"
    open(f"{base}.data", "wb").write(text)
    lines = []
    if vers:
        lines.append(f"data 'vers' (1) {{ $\"{vers_resource(vers).hex().upper()}\" }};")
    if mvrs:
        lines.append(f"data 'Mvrs' (128) {{ $\"{mvrs.upper()}\" }};")
    if lines:
        open(f"{base}.r", "w").write("\n".join(lines) + "\n")
        subprocess.run([T + "Rez", f"{base}.r", "-o", f"{base}.bin", "--data", f"{base}.data",
                        "-t", "TEXT", "-c", "ttxt"], check=True)
        raw = bytearray(open(f"{base}.bin", "rb").read())
    else:
        raw = bytearray(mb.macbinary(text, b"", name, b"TEXTttxt" + b"\0" * 24))
    n = name.encode("mac_roman")
    raw[1] = len(n); raw[2:65] = n.ljust(63, b"\0")
    struct.pack_into(">LL", raw, 91, date, date)
    struct.pack_into(">H", raw, 124, mb.crc_ccitt(bytes(raw[:124])))
    open(f"{base}.bin", "wb").write(raw)
    return struct.unpack_from(">ll", raw, 83)


def file_atom(target, source, sizes, flags=COPY_FLAGS, version=NEW, compare=0, description=""):
    dlen, rlen = sizes
    return {"format": 1, "flags": flags, "size": dlen + rlen, "finderFlags": 0, "target": target,
            "sources": [{"source": source, "dataSize": dlen, "rsrcSize": rlen}],
            "sourceVersion": version, "versionCompare": compare, "extender": 0,
            "description": description}


def package(name, parts, size=0):
    return {"format": 0, "flags": PACKAGE_FLAGS, "comment": 0, "size": size, "name": name, "parts": parts}


def rule(*clauses):
    return {"format": 0, "flags": 0, "clauses": list(clauses)}


def framework(*rule_ids, pick_all=False):
    return {"format": 0, "sets": [{"flags": 0x8000 if pick_all else 0,
                                   "rules": [{"id": i} for i in rule_ids]}]}


def ids(*values):
    return [{"id": v} for v in values]


def target_spec(name):
    return {"format": 0, "flags": 0, "type": "TEXT", "creator": "ttxt", "searchProc": 0, "path": ":" + name}


def source_spec(name, date):
    return {"type": "TEXT", "creator": "ttxt", "date": date, "flags": 0, "path": f"{SRC_VOLUME}:{name}"}


def write_script(out, res, code):
    """Compiles the script with Rez; code maps ('infn', ID) to a .flt file."""
    lines = []
    for (t, i), v in res.items():
        data = codec.encode(t, v)
        assert codec.decode(t, data) == v, (t, i)
        lines.append(f"data '{t}' ({i}) {{ $\"{data.hex().upper()}\" }};")
    for (t, i), path in code.items():
        lines.append(f"data '{t}' ({i}) {{ $$read(\"{path}\") }};")
    open(f"{out}/script.r", "w").write("\n".join(lines) + "\n")
    subprocess.run([T + "Rez", f"{out}/script.r", "-o", f"{out}/Kit Script.bin", "-t", "kajr", "-c", "kajr"],
                   check=True)
    raw = bytearray(open(f"{out}/Kit Script.bin", "rb").read())
    raw[1] = len(b"Kit Script"); raw[2:65] = b"Kit Script".ljust(63, b"\0")
    struct.pack_into(">H", raw, 124, mb.crc_ccitt(bytes(raw[:124])))
    open(f"{out}/Kit Script.bin", "wb").write(raw)


def write_target(out, files):
    """800K volume "Cible" holding the given MacBinary files, partitioned."""
    env = dict(os.environ, HOME=out)
    vol = f"{out}/cible.vol"
    with open(vol, "wb") as f:
        f.truncate(819200)
    subprocess.run([T + "hformat", "-l", "Cible", vol], env=env, check=True, capture_output=True)
    subprocess.run([T + "hmount", vol], env=env, check=True, capture_output=True)
    for name, path in files:
        subprocess.run([T + "hcopy", "-m", path, ":" + name], env=env, check=True)
    subprocess.run([T + "humount"], env=env, check=True)
    subprocess.run(["python3", "-I", f"{MAMBA}/scripts/partition-image.py", TEMPLATE, vol, f"{out}/cible.hda"],
                   check=True, capture_output=True)


def build_functions(out):
    """Links the two test functions of version-functions.c as flat code."""
    paths = {}
    for entry in ("target_version", "payload_unreadable"):
        path = f"{out}/{entry}.flt"
        subprocess.run([T + "m68k-apple-macos-gcc", "-m68000", "-Os", "-Wall", "-Wextra",
                        "--param=min-pagesize=0", "-ffunction-sections", "-o", path,
                        f"{HERE}/version-functions.c", "-Wl,--mac-flat", "-Wl,--gc-sections",
                        f"-Wl,-e{entry}"], check=True)
        paths[entry] = path
    return paths


def alpha_beta(out):
    """Source and target files of the parent and shared cases."""
    src = macdate("1995-01-01")
    sizes = {n: make_file(out, n, f"NEW {n}, version 2.0\r".encode(), src, NEW) for n in ("Alpha", "Beta")}
    os.makedirs(f"{out}/target", exist_ok=True)
    t = f"{out}/target"
    make_file(t, "Alpha", b"OLD Alpha, version 3.0 (newer)\r", macdate("1990-01-01"), "03008000")
    make_file(t, "Beta", b"OLD Beta, version 1.0 (older)\r", macdate("2000-01-01"), "01008000")
    make_file(t, "Obsolete", b"Obsolete file, removed with Alpha 2.0\r", macdate("1990-01-01"))
    write_target(out, [(n, f"{t}/{n}.bin") for n in ("Alpha", "Beta", "Obsolete")])
    res = {
        ("infs", 1000): source_spec("Alpha", src), ("infs", 1001): source_spec("Beta", src),
        ("intf", 1000): target_spec("Alpha"), ("intf", 1001): target_spec("Beta"),
        ("intf", 1002): target_spec("Obsolete"),
        ("infa", 1000): file_atom(1000, 1000, sizes["Alpha"], description="Alpha"),
        ("infa", 1001): file_atom(1001, 1001, sizes["Beta"], description="Beta"),
        ("infa", 1002): file_atom(1002, 0, (0, 0), DELETE_FLAGS, "00000000", description="Obsolete"),
        # Rule 1200 asserts 2000 when Alpha is at least version 2.0.
        ("inrl", 1200): rule({"clause": "checkFileVersion", "fileSpec": 1000, "version": NEW},
                             {"clause": "addAssertion", "assertions": ids(2000)}),
    }
    apps = [f"{out}/Alpha.bin", f"{out}/Beta.bin"]
    return res, apps, sum(map(sum, sizes.values()))


def case_parent(out):
    res, apps, size = alpha_beta(out)
    res.update({
        ("inpk", 1100): package("Alpha", [{"type": "infa", "id": 1000}, {"type": "infa", "id": 1002}]),
        ("inpk", 1101): package("Beta", [{"type": "infa", "id": 1001}]),
        ("inpk", 1000): package("Kit", [{"type": "inpk", "id": 1100}, {"type": "inpk", "id": 1101}], size),
        ("inrl", 1000): rule({"clause": "addUserDescription", "text": "Kit: Alpha 2.0, Beta 2.0\r"},
                             {"clause": "addPackages", "packages": ids(1000)}),
        ("infr", 1): framework(1000),
        # Alpha alone at the top of the list only when outdated; Kit always.
        ("inrl", 1201): rule({"clause": "checkAnyNonAssertion", "assertions": ids(2000)},
                             {"clause": "addCustomItems", "packages": ids(1100)}),
        ("inrl", 1202): rule({"clause": "addCustomItems", "packages": ids(1000)}),
        ("infr", 766): framework(1200, 1201, 1202, pick_all=True),
    })
    return res, {}, apps


def case_shared(out):
    res, apps, size = alpha_beta(out)
    res.update({
        ("inpk", 1300): package("Alpha", [{"type": "infa", "id": 1000}, {"type": "infa", "id": 1002}]),
        ("inpk", 1301): package("Ensemble", [{"type": "infa", "id": 1000}, {"type": "infa", "id": 1001}], size),
        ("inrl", 1000): rule({"clause": "addUserDescription", "text": "Ensemble: Alpha 2.0, Beta 2.0\r"},
                             {"clause": "addPackages", "packages": ids(1301)}),
        ("infr", 1): framework(1000),
        ("inrl", 1301): rule({"clause": "checkAnyNonAssertion", "assertions": ids(2000)},
                             {"clause": "addCustomItems", "packages": ids(1300)}),
        ("inrl", 1302): rule({"clause": "addCustomItems", "packages": ids(1301)}),
        ("infr", 766): framework(1200, 1301, 1302, pick_all=True),
    })
    return res, {}, apps


def case_invc(out, mvrs, with_rule, with_invc=True):
    src = macdate("1995-01-01")
    pay = make_file(out, "Payload", b"NEW payload, version 2.0\r", src, NEW)
    notes = make_file(out, "Notes", b"Notes, always installed\r", src)
    # The target's 'vers' 1 says the opposite of its 'Mvrs' 128, so that the
    # result shows which one the Installer used.
    vers = "03008000" if mvrs != "none" and mvrs < NEW else "01008000"
    os.makedirs(f"{out}/target", exist_ok=True)
    make_file(f"{out}/target", "Payload", b"OLD payload already on the target\r", macdate("1990-01-01"),
              vers, None if mvrs == "none" else mvrs)
    write_target(out, [("Payload", f"{out}/target/Payload.bin")])
    fn = build_functions(out)
    res = {
        ("infs", 1000): source_spec("Payload", src), ("infs", 1001): source_spec("Notes", src),
        ("intf", 1000): target_spec("Payload"), ("intf", 1001): target_spec("Notes"),
        ("infa", 1000): file_atom(1000, 1000, pay, compare=128, description="Payload"),
        ("infa", 1001): file_atom(1001, 1001, notes, 0x2003, "00000000", description="Notes"),
        ("invc", 128): {"format": 0, "flags": 0, "codeType": "infn", "codeID": 128, "memory": 0,
                        "summary": "Mvrs 128 of the target"},
        ("inpk", 1000): package("Payload", [{"type": "infa", "id": 1000}], sum(pay)),
        ("inpk", 1001): package("Notes", [{"type": "infa", "id": 1001}], sum(notes)),
        ("inrl", 1000): rule({"clause": "addUserDescription", "text": "Payload 2.0 and Notes\r"},
                             {"clause": "addPackages", "packages": ids(1000, 1001)}),
        ("infr", 1): framework(1000),
    }
    code = {("infn", 128): fn["target_version"]}
    if not with_invc:
        # The atom compares the target's 'vers' 1: only the rule can keep it.
        res[("infa", 1000)]["versionCompare"] = 0
        del res[("invc", 128)]
        code = {}
    if with_rule:
        res[("inrf", 129)] = {"format": 0, "flags": 0, "codeType": "infn", "codeID": 129, "refCon": 0,
                              "memory": 0, "summary": "Payload version unreadable"}
        res[("inrl", 1100)] = rule({"clause": "checkRuleFunction", "function": 129},
                                   {"clause": "addUserDescription",
                                    "text": "Payload: version unreadable, left as it is.\r"},
                                   {"clause": "addPackages", "packages": ids(1001)})
        res[("infr", 1)] = framework(1100, 1000)
        code[("infn", 129)] = fn["payload_unreadable"]
    return res, code, [f"{out}/Payload.bin", f"{out}/Notes.bin"]


def case_infs_target(out, target_vers):
    """Payload whose target is an 'infs' (as in the 4.0 script of System
    Update 3.0) rather than an 'intf'; target_vers is the version of the file
    already on the target, or "absent"."""
    src = macdate("1995-01-01")
    pay = make_file(out, "Payload", b"NEW payload, version 2.0\r", src, NEW)
    files = []
    if target_vers != "absent":
        os.makedirs(f"{out}/target", exist_ok=True)
        make_file(f"{out}/target", "Payload", b"OLD payload already on the target\r", macdate("2000-01-01"),
                  target_vers)
        files = [("Payload", f"{out}/target/Payload.bin")]
    write_target(out, files)
    res = {
        ("infs", 1000): source_spec("Payload", src),
        ("infs", 1001): {"type": "TEXT", "creator": "ttxt", "date": 0, "flags": 0, "path": ":Payload"},
        ("infa", 1000): file_atom(1001, 1000, pay, description="Payload"),
        ("inpk", 1000): package("Payload", [{"type": "infa", "id": 1000}], sum(pay)),
        ("inrl", 1000): rule({"clause": "addUserDescription", "text": "Payload 2.0, infs target\r"},
                             {"clause": "addPackages", "packages": ids(1000)}),
        ("infr", 1): framework(1000),
    }
    return res, {}, [f"{out}/Payload.bin"]


def case_policy(out, target, only=None, guard=False):
    """Contract of step A0 for one file: the global framework (765) gathers
    assertions about the target Payload; Easy Install adds it only when absent
    or older, with a message otherwise; Custom Install lists it unless the
    target is strictly newer or present without 'vers' 1. target is
    "absent", "novers", or the version of the target (BCD hex)."""
    src = macdate("1995-01-01")
    pay = make_file(out, "Payload", b"NEW payload, version 2.0\r", src, NEW)
    notes = make_file(out, "Notes", b"Notes, always installed\r", src)
    files = []
    if target != "absent":
        os.makedirs(f"{out}/target", exist_ok=True)
        make_file(f"{out}/target", "Payload", b"OLD payload already on the target\r", macdate("2000-01-01"),
                  None if target == "novers" else target)
        files = [("Payload", f"{out}/target/Payload.bin")]
    write_target(out, files)
    newer = f"{int(NEW, 16) + 1:08X}"
    has_vers, exists, is_newer, up_to_date, no_vers = 3001, 3002, 3003, 3004, 3005
    res = {
        ("infs", 1000): source_spec("Payload", src), ("infs", 1001): source_spec("Notes", src),
        ("intf", 1000): target_spec("Payload"), ("intf", 1001): target_spec("Notes"),
        ("infa", 1000): file_atom(1000, 1000, pay, description="Payload"),
        ("infa", 1001): file_atom(1001, 1001, notes, 0x2003, "00000000", description="Notes"),
        ("inpk", 1000): package("Payload", [{"type": "infa", "id": 1000}], sum(pay)),
        ("inpk", 1001): package("Notes", [{"type": "infa", "id": 1001}], sum(notes)),
        # Global framework: facts about the target, in order.
        ("inrl", 1500): rule({"clause": "checkFileContainsRsrcByID", "fileSpec": 1000, "type": "vers", "id": 1},
                             {"clause": "addAssertion", "assertions": ids(has_vers)}),
        ("inrl", 1501): rule({"clause": "checkFileDataForkExists", "fileSpec": 1000},
                             {"clause": "addAssertion", "assertions": ids(exists)}),
        ("inrl", 1502): rule({"clause": "checkFileRsrcForkExists", "fileSpec": 1000},
                             {"clause": "addAssertion", "assertions": ids(exists)}),
        ("inrl", 1503): rule({"clause": "checkFileVersion", "fileSpec": 1000, "version": newer},
                             {"clause": "addAssertion", "assertions": ids(is_newer)}),
        ("inrl", 1504): rule({"clause": "checkFileVersion", "fileSpec": 1000, "version": NEW},
                             {"clause": "addAssertion", "assertions": ids(up_to_date)}),
        ("inrl", 1505): rule({"clause": "checkAnyAssertion", "assertions": ids(exists)},
                             {"clause": "checkAnyNonAssertion", "assertions": ids(has_vers)},
                             {"clause": "addAssertion", "assertions": ids(no_vers)}),
        ("infr", 765): framework(1500, 1501, 1502, 1503, 1504, 1505, pick_all=True),
        # Easy Install: the first rule that fires.
        ("inrl", 1600): rule({"clause": "checkAnyAssertion", "assertions": ids(no_vers)},
                             {"clause": "addUserDescription",
                              "text": "Payload is present without a version: left as it is.\r"},
                             {"clause": "addPackages", "packages": ids(1001)}),
        ("inrl", 1601): rule({"clause": "checkAnyAssertion", "assertions": ids(up_to_date)},
                             {"clause": "addUserDescription", "text": "Payload is up to date.\r"},
                             {"clause": "addPackages", "packages": ids(1001)}),
        ("inrl", 1602): rule({"clause": "addUserDescription", "text": "Payload 2.0 and Notes\r"},
                             {"clause": "addPackages", "packages": ids(1000, 1001)}),
        ("infr", 1): framework(1600, 1601, 1602),
        # Custom Install: Payload unless strictly newer or without 'vers'.
        ("inrl", 1700): rule({"clause": "checkAnyNonAssertion", "assertions": ids(is_newer)},
                             {"clause": "checkAnyNonAssertion", "assertions": ids(no_vers)},
                             {"clause": "addCustomItems", "packages": ids(1000)}),
        ("inrl", 1701): rule({"clause": "addCustomItems", "packages": ids(1001)}),
        ("infr", 766): framework(1700, 1701, pick_all=True),
    }
    if guard:
        # checkFileContainsRsrcByID and checkFileVersion create an empty
        # resource fork on a target that has none (note 10): a rule stops at
        # its first false clause, so checkFileRsrcForkExists goes first.
        for i in (1500, 1503, 1504):
            res[("inrl", i)]["clauses"].insert(0, {"clause": "checkFileRsrcForkExists", "fileSpec": 1000})
    if only:
        # Global framework reduced to one rule, to see which clause touches
        # the target file.
        res[("infr", 765)] = framework(only, pick_all=True)
    return res, {}, [f"{out}/Payload.bin", f"{out}/Notes.bin"]


if __name__ == "__main__":
    out, kind = sys.argv[1], sys.argv[2]
    SRC_VOLUME = os.environ.get("SRC_VOLUME", "System 6.0.8")
    os.makedirs(out, exist_ok=True)
    if kind == "parent":
        res, code, apps = case_parent(out)
    elif kind == "shared":
        res, code, apps = case_shared(out)
    elif kind == "invc":
        res, code, apps = case_invc(out, sys.argv[3], "--rule" in sys.argv[4:], "--no-invc" not in sys.argv[4:])
    elif kind == "infs-target":
        res, code, apps = case_infs_target(out, sys.argv[3])
    elif kind == "policy":
        res, code, apps = case_policy(out, sys.argv[3],
                                      int(sys.argv[sys.argv.index("--only") + 1]) if "--only" in sys.argv else None,
                                      "--guard" in sys.argv)
    else:
        sys.exit(f"unknown case kind: {kind}")
    write_script(out, res, code)
    open(f"{out}/apps.txt", "w").write(",".join(apps))
    print("built", out, kind, " ".join(sys.argv[3:]))
