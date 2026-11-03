#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Runs one installation case under Snow, without the Mamba bench scripts:
# copies a partitioned System image, replaces its Finder by the Installer,
# puts the script beside it in the System Folder (where the Installer looks
# for its document, under System 6 and System 7 alike), copies the source
# files to the root, attaches the case's target disk at SCSI ID 1, and boots.
#
# Usage: snow-install.sh CASE_DIR INSTALLER.bin TAG [snow-runner options...]
# CASE_DIR holds "Kit Script.bin", cible.hda and apps.txt (or Payload.bin),
# as written by mkkit*.py. The run and its screenshots go to CASE_DIR/run-TAG;
# the target disk after the run is CASE_DIR/run-TAG/scsi1.img.
# Variables: RETRO68_TOOLCHAIN and MAMBA_REPO (beside this repository by
# default), SYSTEM (partitioned System image), ROM, MODEL (Plus or SE30),
# SECONDS_RUN (110), DATETIME. With DIST, a distribution disk made by
# MakeInstaller, the System keeps its Finder and nothing is copied to it:
# DIST is attached at SCSI ID 2, and the clicks open the Installer from it.
set -euo pipefail
CASE="$1"; INSTALLER="$2"; TAG="$3"; shift 3
HERE="$(cd "$(dirname "$0")" && pwd)"
T="${RETRO68_TOOLCHAIN:-$HERE/../../../Retro68-build/toolchain}/bin"
MAMBA="${MAMBA_REPO:-$HERE/../../../mamba}"
RUNNER="$MAMBA/build/snow-runner/release/snow-runner"
ROMS="$HOME/Documents/MacEmulator/ROMs/Old_World_Mac_Roms"
SYSTEM="${SYSTEM:-/Applications/Mini vMac/boot608.hda}"
MODEL="${MODEL:-Plus}"
model=()
if [ "$MODEL" = SE30 ]; then
    ROM="${ROM:-$ROMS/256KB ROMs/1988-09 - 97221136 - Mac II FDHD & IIx & IIcx.ROM}"
    model=(--model SE30 --video-rom "$MAMBA/build/snow/systemes/se30-video.rom")
fi
ROM="${ROM:-$ROMS/128KB ROMs/1986-03 - 4D1F8172 - MacPlus v3.ROM}"

run="$CASE/run-$TAG"
mkdir -p "$run"
disk="$run/boot.img"
cp "$SYSTEM" "$disk"
# hfsutils keeps its current volume in $HOME/.hcwd: one per run folder.
hfs() { HOME="$run" "$T/$@"; }
dist=()
hfs hmount "$disk" >/dev/null
hfs hdel ":System Folder:Responder" 2>/dev/null || true # it would ask for the Mac's name
if [ -n "${DIST:-}" ]; then
    dist=(--hdd "2=$DIST")
else
    hfs hrename ":System Folder:Finder" ":System Folder:Finder.orig"
    hfs hcopy -m "$INSTALLER" ":System Folder:Finder"
    hfs hcopy -m "$CASE/Kit Script.bin" ":System Folder:"
    apps="$CASE/Payload.bin"
    [ -f "$CASE/apps.txt" ] && apps="$(cat "$CASE/apps.txt")"
    IFS=',' read -r -a files <<< "$apps"
    for f in "${files[@]}"; do
        hfs hcopy -m "$f" ":"
    done
fi
hfs humount
status=0
"$RUNNER" --rom "$ROM" ${model[@]+"${model[@]}"} --hdd "0=$disk" --hdd "1=$CASE/cible.hda" ${dist[@]+"${dist[@]}"} \
    --work-dir "$run" \
    --datetime "${DATETIME:-2026-10-16 12:00:00}" --seconds "${SECONDS_RUN:-110}" \
    --screenshot "$run/screen.png" "$@" > "$run/runner.log" 2>&1 || status=$?
echo "snow-runner exit $status"
