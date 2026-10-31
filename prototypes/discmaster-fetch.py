# SPDX-License-Identifier: GPL-3.0-or-later
"""Downloads a folder of the discmaster.textfiles.com archive, recursively,
keeping each file as the archive serves it ("/file/" links: MacBinary for
files with a resource fork, raw data otherwise).

Usage: python3 -I prototypes/discmaster-fetch.py "/ID/CD path/folder" DESTINATION

The path is the part after /browse/ in the archive's URL, decoded. Entries
already present in DESTINATION are skipped; entries the archive cannot
serve are reported and skipped. Text versions of documents can be read
with the "?text" view of an entry (see the notes).
"""
import html
import os
import re
import sys
import urllib.error
import urllib.parse
import urllib.request

SITE = "https://discmaster.textfiles.com"


def get(kind, path):
    req = urllib.request.Request(SITE + "/" + kind + urllib.parse.quote(path),
                                 headers={"User-Agent": "Mozilla/5.0"})
    with urllib.request.urlopen(req, timeout=60) as r:
        return r.read(), r.headers.get("Content-Type", "")


def children(path):
    page = get("browse", path)[0].decode("utf-8", "replace")
    found = set()
    for m in re.finditer(r'href="/(browse|view)(/[^"?]*)"', page):
        p = html.unescape(m.group(2))
        if p.startswith(path + "/") and "/" not in p[len(path) + 1:]:
            found.add(p)
    return sorted(found)


def walk(root, path, dest):
    try:
        kids = children(path)
    except urllib.error.HTTPError as e:
        print(f"skipped (HTTP {e.code}): {path[len(root) + 1:]}")
        return
    for child in kids:
        rel = child[len(root) + 1:]
        out = os.path.join(dest, rel)
        if os.path.exists(out):
            continue
        try:
            data, ctype = get("file", child)
        except urllib.error.HTTPError as e:
            if e.code == 404:        # a folder has no /file/ form
                walk(root, child, dest)
                continue
            raise
        os.makedirs(os.path.dirname(out), exist_ok=True)
        open(out, "wb").write(data)
        print(f"{len(data):9} {rel}")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    walk(sys.argv[1], sys.argv[1], sys.argv[2])
