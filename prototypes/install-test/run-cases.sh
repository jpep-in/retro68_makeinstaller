#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Usage: run-cases.sh INSTALLER.bin TAG "case ARGS..."...
# ARGS are those of mkkit.py (default) or of the generator named by MKKIT.
# Builds each case (if missing), installs with the given Installer under Snow
# (snow-install.sh), then prints what the target disk holds. READ names the
# target files to print (Payload by default); CLICKS replaces the default
# clicks; SYSTEM, MODEL, SECONDS_RUN and DATETIME go to snow-install.sh.
# Each run is kept in CASE/run-TAG (screenshots ecran-MS.png, target disk
# scsi1.img); screenshots are also copied to KIT_WORK/shots.
set -u
K="${KIT_WORK:?set KIT_WORK to a work folder}"; HERE="$(cd "$(dirname "$0")" && pwd)"
INSTALLER="$1"; TAG="$2"; shift 2
CLICKS="${CLICKS:---click 406,290,55000 --screenshot-at 85000 --click 377,252,92000 --screenshot-at 105000}"
for spec in "$@"; do
    set -- $spec
    c="$1"; shift
    [ -f "$K/$c/cible.hda" ] || python3 -I "$HERE/${MKKIT:-mkkit.py}" "$K/$c" "$@" | tail -1
    bash "$HERE/snow-install.sh" "$K/$c" "$INSTALLER" "$TAG" $CLICKS
    echo "== $c ($TAG)"
    mkdir -p "$K/shots"
    for f in "$K/$c/run-$TAG"/ecran-*.png; do [ -f "$f" ] && cp "$f" "$K/shots/$c-$TAG-$(basename "$f")"; done
    python3 -I "$HERE/readtarget.py" "$K/$c/run-$TAG/scsi1.img" "$K/$c/run-$TAG" ${READ:-Payload}
done
