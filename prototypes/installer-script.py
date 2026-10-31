# Copyright (C) 2026  Jonathan Pepin
# SPDX-License-Identifier: GPL-3.0-or-later
"""Decodes and re-encodes the resources of an Apple Installer 3.x or 4.x script.

The layouts follow the Installer 3.4 Scripting Guide (Apple, 1992) and the
Installer 4.0.3 Technical Guide (Apple, 1994): packages ('inpk'), comments
('icmt', 'inpc'), source and target file specs ('infs', 'intf'), file,
resource, resource list, resmerge, folder, font family, action, audit and
boot block atoms ('infa', 'inra', 'inr#', 'inrm', 'infm', 'inff', 'inaa',
'inat', 'inbb'), rules ('inrl'), rule frameworks ('infr'), disk order
('indo'), the required Installer version ('invs'), and the 4.x support
resources ('inex', 'inpr', 'insp', 'inah', 'invc', 'inrf', 'insz'). Other
resource types are kept as raw bytes.

Usage:
  python3 -I prototypes/installer-script.py dump script.bin [TYPE...]
  python3 -I prototypes/installer-script.py roundtrip script.bin...

The script is a MacBinary file. 'roundtrip' decodes every resource of a known
type, encodes it again and compares the bytes; it exits with 1 if a resource
differs or leaves bytes unexplained.
"""
import struct
import sys

# Flag words, most significant bit first. A name is shown when its bit is
# set; None marks a reserved bit.
PACKAGE_FLAGS = ["showsOnCustom", "removable", "dontForceRestart"] + [None] * 13
OPCODE_FLAGS = ["deleteWhenRemoving", "deleteWhenInstalling", "copy", None, None, None]
FILE_ATOM_FLAGS = OPCODE_FLAGS + [None] * 5 + [
    "leaveAloneIfNewer", "keepExisting", "copyIfUpdate", "rsrcFork", "dataFork"]
FILE_ATOM1_FLAGS = OPCODE_FLAGS + [
    "ignoreLockedFile", "setFileLocked", "useVersProcToCompare", "srcNeedNotExist",
    "rsrcForkInDataFork", "leaveAloneIfNewer", "keepExisting", "copyIfUpdate", "rsrcFork", "dataFork"]
RESOURCE_ATOM_FLAGS = OPCODE_FLAGS + [None] * 3 + [
    "tgtRequired", "keepExisting", "copyIfUpdate", "ignoreProtection",
    "srcNeedNotExist", "byID", "nameMustMatch"]
RESOURCE_ATOM1_FLAGS = OPCODE_FLAGS + [None] * 2 + [
    "leaveAloneIfNewer", "tgtRequired", "keepExisting", "copyIfUpdate", "ignoreProtection",
    "srcNeedNotExist", "byID", "nameMustMatch"]
FONT_ATOM2_FLAGS = OPCODE_FLAGS + [None] * 2 + [
    "encodedFONDRsrc", "tgtRequired", "keepExisting", "copyIfUpdate", "ignoreProtection",
    "srcNeedNotExist", "byID", "nameMustMatch"]
FILE_SPEC_FLAGS = ["searchForFile", "typeCrMustMatch"] + [None] * 14
ACTION_ATOM_FLAGS = [None] * 12 + ["suspendBusyCursors", "actBefore", "actOnRemove", "actOnInstall"]
BOOT_BLOCK_FLAGS = [None] * 14 + ["changeOnInstall", "changeOnRemove"]
RULE_SET_FLAGS = ["pickAll"] + [None] * 15
EXTENDER_FLAGS = ["sendInitMessage", "sendBeforeMessage", "sendAfterMessage",
                  "sendSuccessMessage", "sendCancelMessage", "suspendBusyCursors"] + [None] * 10
PREFERENCE_FLAGS = ["useFolderTargetMode", "allowUserToSetSystemDisk", "showSelectedSizeInCustom",
                    "setupFunctionSupplied", "allowCleanInstall", "allowServerAsTarget"] + [None] * 10
RESERVED_FLAGS = [None] * 16
STYLE_FLAGS = [None] * 9 + ["extended", "condensed", "shadow", "outline", "underline", "italic", "bold"]
BOOT_BLOCK_UPDATE_FLAGS = [None] * 7 + [
    "saveBBSysName", "saveBBShellName", "saveBBDbg1Name", "saveBBDbg2Name",
    "saveBBScreenName", "saveBBHelloName", "saveBBScrapName", "maxBBCntFCBs", "maxBBCntEvts"]

# Field kinds: integers, an OSType, a Pascal string padded to an even length
# ('pstr'), a plain Pascal string ('pstr1'), a four-byte 'vers'-style version,
# a flag word (('flags', names)), and counted lists (('list', count kind,
# fields)).
LONG_LIST = ("list", "u16", [("value", "s32")])
INT_LIST = ("list", "u16", [("id", "s16")])
PART_SPEC = [("type", "ostype"), ("id", "s16")]
CODE_REF = [("codeType", "ostype"), ("codeID", "s16")]


def flags(names):
    return ("flags", names)


# Resources without a format word.
PLAIN = {
    "icmt": [("date", "u32"), ("version", "u32"), ("icon", "s16"), ("text", "pstr")],
    "infs": [("type", "ostype"), ("creator", "ostype"), ("date", "u32"),
             ("flags", flags(FILE_SPEC_FLAGS)), ("path", "pstr")],
}

# Resources that start with a format word: fields after it, by format.
FORMATTED = {
    "inpk": {0: [("flags", flags(PACKAGE_FLAGS)), ("comment", "s16"), ("size", "u32"),
                 ("name", "pstr"), ("parts", ("list", "u16", PART_SPEC))]},
    "inpc": {1: [("date", "u32"), ("version", "version"), ("ram", "u32"), ("icon", "s16"),
                 ("text", "s16")]},
    "intf": {0: [("flags", flags(FILE_SPEC_FLAGS)), ("type", "ostype"), ("creator", "ostype"),
                 ("searchProc", "s16"), ("path", "pstr")],
             1: [("flags", flags(FILE_SPEC_FLAGS)), ("type", "ostype"), ("creator", "ostype"),
                 ("finderFlags", "u16"), ("created", "u32"), ("modified", "u32"),
                 ("searchProc", "s16"), ("path", "pstr")]},
    "infa": {0: [("flags", flags(FILE_ATOM_FLAGS)), ("target", "s16"), ("source", "s16"),
                 ("size", "u32"), ("description", "pstr")],
             1: [("flags", flags(FILE_ATOM1_FLAGS)), ("size", "u32"), ("finderFlags", "u16"),
                 ("target", "s16"),
                 ("sources", ("list", "s16", [("source", "s16"), ("dataSize", "u32"),
                                              ("rsrcSize", "u32")])),
                 ("sourceVersion", "version"), ("versionCompare", "s16"), ("extender", "s16"),
                 ("description", "pstr")]},
    "inra": {0: [("flags", flags(RESOURCE_ATOM_FLAGS)), ("target", "s16"), ("source", "s16"),
                 ("type", "ostype"), ("sourceID", "s16"), ("targetID", "s16"), ("size", "u32"),
                 ("description", "pstr"), ("name", "pstr")],
             1: [("flags", flags(RESOURCE_ATOM1_FLAGS)), ("size", "u32"), ("target", "s16"),
                 ("type", "ostype"), ("targetID", "s16"), ("attributes", "u16"), ("name", "pstr"),
                 ("parts", ("list", "s16", [("source", "s16"), ("type", "ostype"), ("id", "s16"),
                                            ("size", "u32"), ("name", "pstr")])),
                 ("sourceVersion", "version"), ("versionCompare", "s16"), ("extender", "s16"),
                 ("description", "pstr")]},
    "inr#": {0: [("resources", ("list", "s16", [
        ("id", "s16"), ("flags", flags(RESOURCE_ATOM1_FLAGS)), ("size", "u32"), ("target", "s16"),
        ("source", "s16"), ("type", "ostype"), ("resourceID", "s16"), ("attributes", "u16"),
        ("sourceVersion", "version"), ("versionCompare", "s16"), ("extender", "s16"),
        ("targetSize", "u32")]))]},
    "inrm": {0: [("flags", flags(RESERVED_FLAGS)), ("size", "u32"), ("target", "s16"),
                 ("source", "s16"), ("description", "pstr")]},
    "infm": {0: [("flags", flags(RESERVED_FLAGS)), ("size", "u32"), ("target", "s16"),
                 ("source", "s16"), ("description", "pstr")]},
    "inaa": {0: [("flags", flags(ACTION_ATOM_FLAGS))] + CODE_REF + [("refCon", "s32"),
                 ("description", "pstr")],
             1: [("flags", flags(ACTION_ATOM_FLAGS))] + CODE_REF + [("refCon", "s32"),
                 ("description", "pstr")],
             2: [("flags", flags(ACTION_ATOM_FLAGS))] + CODE_REF + [("refCon", "s32"),
                 ("memory", "u32"), ("description", "pstr")]},
    "inat": {0: [("target", "s16"), ("selector", "ostype"), ("value", "u32")]},
    "inex": {0: [("flags", flags(EXTENDER_FLAGS))] + CODE_REF + [("refCon", "s32"),
                 ("memory", "u32"), ("description", "pstr")]},
    "infr": {0: [("sets", ("list", "u16", [("flags", flags(RULE_SET_FLAGS)), ("rules", INT_LIST)]))]},
    "indo": {0: [("disks", ("list", "s16", [("name", "pstr")]))],
             1: [("disks", ("list", "s16", [("diskType", "s16"), ("name", "pstr")]))]},
    "invs": {0: [("version", "version"), ("shortVersion", "pstr1")]},
    "inpr": {0: [("flags", flags(PREFERENCE_FLAGS))] + CODE_REF + [
        ("helpPages", ("list", "u16", [("bwPicture", "s16"), ("bwText", "s16"),
                                       ("colorPicture", "s16"), ("colorText", "s16")])),
        ("defaultFolder", "pstr")]},
    "insp": {0: [("flags", flags(RESERVED_FLAGS))] + CODE_REF + [("refCon", "s32"),
                 ("memory", "u32"), ("summary", "pstr")]},
    "inah": {0: [("flags", flags(RESERVED_FLAGS))] + CODE_REF + [("memory", "u32"),
                 ("summary", "pstr")]},
    "invc": {0: [("flags", flags(RESERVED_FLAGS))] + CODE_REF + [("memory", "u32"),
                 ("summary", "pstr")]},
    "inrf": {0: [("flags", flags(RESERVED_FLAGS))] + CODE_REF + [("refCon", "s32"),
                 ("memory", "u32"), ("summary", "pstr")]},
    "insz": {0: [("heapSize", "u32")]},
}

# Rule clauses ('inrl'), by key; 22 and later need Installer 4.x.
CLAUSES = {
    -2: ("alwaysFalse", []),
    -1: ("alwaysTrue", []),
    1: ("checkGestalt", [("selector", "ostype"), ("values", LONG_LIST)]),
    2: ("checkMinMemory", [("megabytes", "s32")]),
    3: ("checkFileDataForkExists", [("fileSpec", "s16")]),
    4: ("checkFileRsrcForkExists", [("fileSpec", "s16")]),
    5: ("checkFileContainsRsrcByID", [("fileSpec", "s16"), ("type", "ostype"), ("id", "s16")]),
    6: ("checkFileContainsRsrcByName", [("fileSpec", "s16"), ("type", "ostype"), ("name", "pstr")]),
    7: ("checkFileVersion", [("fileSpec", "s16"), ("version", "version")]),
    8: ("checkFileCountryCode", [("fileSpec", "s16"), ("region", "s16")]),
    9: ("checkTgtVolSize", [("minimum", "s32"), ("maximum", "s32")]),
    10: ("checkUserFunction", [("type", "ostype"), ("id", "s16"), ("refCon", "s32")]),
    11: ("checkAllAssertions", [("assertions", INT_LIST)]),
    12: ("checkAnyAssertion", [("assertions", INT_LIST)]),
    13: ("checkMoreThanOneAssertion", [("assertions", INT_LIST)]),
    14: ("addUserDescription", [("text", "pstr")]),
    15: ("addPackages", [("packages", INT_LIST)]),
    16: ("addAssertion", [("assertions", INT_LIST)]),
    17: ("reportVolError", [("text", "pstr")]),
    18: ("reportSysError", [("text", "pstr")]),
    19: ("addAuditRec", [("fileSpec", "s16"), ("selector", "ostype"), ("value", "u32")]),
    20: ("checkAuditRec", [("fileSpec", "s16"), ("selector", "ostype"), ("value", "u32")]),
    21: ("checkAnyAuditRec", [("fileSpec", "s16"), ("selector", "ostype"), ("values", LONG_LIST)]),
    22: ("addCustomItems", [("packages", INT_LIST)]),
    23: ("checkAllNonAssertions", [("assertions", INT_LIST)]),
    24: ("checkAnyNonAssertion", [("assertions", INT_LIST)]),
    25: ("clearAssertions", [("assertions", INT_LIST)]),
    26: ("checkRuleFunction", [("function", "s16")]),
    27: ("checkGestaltAttributes", [("selector", "ostype"), ("mask", "u32")]),
}

# Boot block atom values ('inbb'), by key.
BOOT_BLOCK_VALUES = {
    -1: ("bbUpdate", [("source", "s16"), ("updateFlags", flags(BOOT_BLOCK_UPDATE_FLAGS))]),
    1: ("bbID", [("value", "s16")]), 2: ("bbEntry", [("value", "s32")]),
    3: ("bbVersion", [("value", "s16")]), 4: ("bbPageFlags", [("value", "s16")]),
    5: ("bbSysName", [("value", "pstr")]), 6: ("bbShellName", [("value", "pstr")]),
    7: ("bbDbg1Name", [("value", "pstr")]), 8: ("bbDbg2Name", [("value", "pstr")]),
    9: ("bbScreenName", [("value", "pstr")]), 10: ("bbHelloName", [("value", "pstr")]),
    11: ("bbScrapName", [("value", "pstr")]), 12: ("bbCntFCBs", [("value", "s16")]),
    13: ("bbCntEvts", [("value", "s16")]), 14: ("bb128KSHeap", [("value", "s32")]),
    15: ("bb256KSHeap", [("value", "s32")]), 16: ("bbSysHeapSize", [("value", "s32")]),
    18: ("bbSysHeapExtra", [("value", "s32")]), 19: ("bbSysHeapFract", [("value", "s32")]),
}

FONT_PIECE = [("fileSpec", "s16"), ("type", "ostype"), ("id", "s16"), ("size", "u32"), ("name", "pstr")]
FONT_STRIKE = [("size", "s16"), ("style", flags(STYLE_FLAGS)), ("type", "ostype"),
               ("attributes", "s16"), ("pieces", ("list", "s16", FONT_PIECE))]


def font_head(fmt):
    names = FONT_ATOM2_FLAGS if fmt == 2 else RESOURCE_ATOM_FLAGS
    return [("flags", flags(names)), ("target", "s16"), ("source", "s16"),
            ("attributes", "u16"), ("size", "u32"), ("fondID", "s16")]


SIMPLE = {"u16": ">H", "s16": ">h", "u32": ">L", "s32": ">l"}


class Unexplained(Exception):
    """The bytes do not follow the documented layout."""


class Reader:
    def __init__(self, data):
        self.data, self.pos = data, 0

    def take(self, n):
        if self.pos + n > len(self.data):
            raise Unexplained(f"needs {n} bytes at offset {self.pos}, {len(self.data)} available")
        chunk = self.data[self.pos:self.pos + n]
        self.pos += n
        return chunk

    def field(self, kind):
        if isinstance(kind, tuple):
            if kind[0] == "flags":
                return self.field("u16")
            return [self.fields(kind[2]) for _ in range(self.field(kind[1]))]
        if kind in SIMPLE:
            fmt = SIMPLE[kind]
            return struct.unpack(fmt, self.take(struct.calcsize(fmt)))[0]
        if kind == "ostype":
            return self.take(4).decode("mac_roman")
        if kind == "version":
            return self.take(4).hex()
        if kind in ("pstr", "pstr1"):
            length = self.take(1)[0]
            text = self.take(length).decode("mac_roman")
            if kind == "pstr" and length % 2 == 0 and self.take(1) != b"\0":
                raise Unexplained(f"non-zero pad byte at offset {self.pos - 1}")
            return text
        raise ValueError(kind)

    def fields(self, schema):
        return {name: self.field(kind) for name, kind in schema}


class Writer:
    def __init__(self):
        self.out = bytearray()

    def field(self, kind, value):
        if isinstance(kind, tuple):
            if kind[0] == "flags":
                self.field("u16", value)
            else:
                self.field(kind[1], len(value))
                for item in value:
                    self.fields(kind[2], item)
        elif kind in SIMPLE:
            self.out += struct.pack(SIMPLE[kind], value)
        elif kind == "ostype":
            self.out += value.encode("mac_roman")
        elif kind == "version":
            self.out += bytes.fromhex(value)
        elif kind in ("pstr", "pstr1"):
            raw = value.encode("mac_roman")
            self.out += bytes([len(raw)]) + raw
            if kind == "pstr" and len(raw) % 2 == 0:
                self.out += b"\0"
        else:
            raise ValueError(kind)

    def fields(self, schema, values):
        for name, kind in schema:
            self.field(kind, values[name])


def schema(rtype, fmt=None):
    """Returns the fields of a type (after its format word, if any), or None."""
    if rtype in PLAIN:
        return PLAIN[rtype]
    if rtype in FORMATTED:
        return FORMATTED[rtype].get(fmt)
    if rtype == "inff":
        return font_head(fmt)
    return None


def decode(rtype, data):
    """Returns the fields of a resource as a dict, or None for an unknown type."""
    if data[:4] == b"\xa8\x9f\x65\x72" and (rtype in PLAIN or rtype in FORMATTED
                                            or rtype in ("inrl", "inbb", "inff")):
        raise Unexplained("compressed resource (Resource Manager compression)")
    r = Reader(data)
    if rtype in PLAIN:
        value = r.fields(PLAIN[rtype])
    elif rtype in FORMATTED:
        fmt = r.field("s16")
        if fmt not in FORMATTED[rtype]:
            raise Unexplained(f"format {fmt}")
        value = {"format": fmt, **r.fields(FORMATTED[rtype][fmt])}
    elif rtype == "inrl":
        value = {"format": r.field("s16"), "flags": r.field("u16"), "clauses": []}
        if value["format"] != 0:
            raise Unexplained(f"format {value['format']}")
        for _ in range(r.field("u16")):
            key = r.field("s16")
            if key not in CLAUSES:
                raise Unexplained(f"unknown clause key {key}")
            value["clauses"].append({"clause": CLAUSES[key][0], **r.fields(CLAUSES[key][1])})
    elif rtype == "inbb":
        value = {"format": r.field("s16"), "flags": r.field("u16")}
        if value["format"] != 0:
            raise Unexplained(f"format {value['format']}")
        key = r.field("s16")
        if key not in BOOT_BLOCK_VALUES:
            raise Unexplained(f"unknown boot block key {key}")
        value["value"] = {"key": BOOT_BLOCK_VALUES[key][0], **r.fields(BOOT_BLOCK_VALUES[key][1])}
        value["description"] = r.field("pstr")
    elif rtype == "inff":
        fmt = r.field("s16")
        if fmt not in (0, 1, 2):
            raise Unexplained(f"format {fmt}")
        value = {"format": fmt, **r.fields(font_head(fmt))}
        key = r.field("s16")
        if key == 1:
            value["members"] = "entireFamily"
        elif key == 2:
            value["members"] = [r.fields(FONT_STRIKE) for _ in range(r.field("u16"))]
        else:
            raise Unexplained(f"unknown font family key {key}")
        if fmt >= 1:
            value["extender"] = r.field("s16")
        value["description"], value["family"] = r.field("pstr"), r.field("pstr")
    else:
        return None
    if r.pos != len(data):
        raise Unexplained(f"{len(data) - r.pos} bytes left over")
    return value


def encode(rtype, value):
    w = Writer()
    if rtype in PLAIN:
        w.fields(PLAIN[rtype], value)
    elif rtype in FORMATTED:
        w.field("s16", value["format"])
        w.fields(FORMATTED[rtype][value["format"]], value)
    elif rtype == "inrl":
        keys = {name: key for key, (name, _) in CLAUSES.items()}
        w.field("s16", value["format"]); w.field("u16", value["flags"])
        w.field("u16", len(value["clauses"]))
        for clause in value["clauses"]:
            key = keys[clause["clause"]]
            w.field("s16", key); w.fields(CLAUSES[key][1], clause)
    elif rtype == "inbb":
        keys = {name: key for key, (name, _) in BOOT_BLOCK_VALUES.items()}
        w.field("s16", value["format"]); w.field("u16", value["flags"])
        key = keys[value["value"]["key"]]
        w.field("s16", key); w.fields(BOOT_BLOCK_VALUES[key][1], value["value"])
        w.field("pstr", value["description"])
    elif rtype == "inff":
        w.field("s16", value["format"])
        w.fields(font_head(value["format"]), value)
        if value["members"] == "entireFamily":
            w.field("s16", 1)
        else:
            w.field("s16", 2); w.field("u16", len(value["members"]))
            for strike in value["members"]:
                w.fields(FONT_STRIKE, strike)
        if value["format"] >= 1:
            w.field("s16", value["extender"])
        w.field("pstr", value["description"]); w.field("pstr", value["family"])
    else:
        raise ValueError(rtype)
    return bytes(w.out)


def resources(path):
    """Yields (type, ID, attributes, name, data) for each resource of a MacBinary file (IM I-128)."""
    raw = open(path, "rb").read()
    dlen, rlen = struct.unpack_from(">ll", raw, 83)
    rsrc = raw[128 + ((dlen + 127) // 128) * 128:][:rlen]
    doff, moff = struct.unpack_from(">ll", rsrc)
    tlist, nlist = struct.unpack_from(">hh", rsrc, moff + 24)
    for t in range(struct.unpack_from(">h", rsrc, moff + tlist)[0] + 1):
        rtype, n, ref = struct.unpack_from(">4shh", rsrc, moff + tlist + 2 + 8 * t)
        for r in range(n + 1):
            rid, noff, attr = struct.unpack_from(">hhL", rsrc, moff + tlist + ref + 12 * r)
            o = doff + (attr & 0xFFFFFF)
            size = struct.unpack_from(">l", rsrc, o)[0]
            name = ""
            if noff != -1:
                p = moff + nlist + noff
                name = rsrc[p + 1:p + 1 + rsrc[p]].decode("mac_roman")
            yield rtype.decode("mac_roman"), rid, attr >> 24, name, rsrc[o + 4:o + 4 + size]


def flag_names(word, names):
    return [n for bit, n in enumerate(names) if n and word & (0x8000 >> bit)]


def show(value, fields, indent="  "):
    """Formats decoded fields, naming the bits of flag words."""
    names = {name: kind[1] for name, kind in fields or []
             if isinstance(kind, tuple) and kind[0] == "flags"}
    lines = []
    for key, v in value.items():
        if isinstance(v, list) and v and isinstance(v[0], dict):
            lines.append(f"{indent}{key}:")
            for item in v:
                lines.append(f"{indent}  - " + ", ".join(f"{k}={x!r}" for k, x in item.items()))
        elif key in names and isinstance(v, int):
            lines.append(f"{indent}{key}: ${v:04X} {' '.join(flag_names(v, names[key]))}")
        else:
            lines.append(f"{indent}{key}: {v!r}")
    return lines


def dump(path, only):
    for rtype, rid, attr, name, data in resources(path):
        if only and rtype not in only:
            continue
        try:
            value = decode(rtype, data)
        except Unexplained as e:
            print(f"'{rtype}' {rid} {name!r}: not decoded ({e})")
            continue
        if value is None:
            continue
        print(f"'{rtype}' {rid}" + (f" {name!r}" if name else ""))
        print("\n".join(show(value, schema(rtype, value.get("format")))))


def roundtrip(paths):
    failed = False
    for path in paths:
        counts, raw = {}, {}
        for rtype, rid, attr, name, data in resources(path):
            try:
                value = decode(rtype, data)
            except Unexplained as e:
                print(f"{path}: '{rtype}' {rid}: {e}")
                failed = True
                continue
            if value is None:
                raw[rtype] = raw.get(rtype, 0) + 1
                continue
            if encode(rtype, value) != data:
                print(f"{path}: '{rtype}' {rid}: re-encoded bytes differ")
                failed = True
                continue
            counts[rtype] = counts.get(rtype, 0) + 1
        print(f"{path}: identical " + " ".join(f"{t}={n}" for t, n in sorted(counts.items())))
        print(f"{path}: kept raw " + " ".join(f"{t}={n}" for t, n in sorted(raw.items())))
    return 1 if failed else 0


if __name__ == "__main__":
    if len(sys.argv) >= 3 and sys.argv[1] == "dump":
        dump(sys.argv[2], sys.argv[3:])
    elif len(sys.argv) >= 3 and sys.argv[1] == "roundtrip":
        sys.exit(roundtrip(sys.argv[2:]))
    else:
        sys.exit(__doc__)
