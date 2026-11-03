#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Runs one case under Snow from the real Finder of System 7 or later, the
# distribution disk DIST at SCSI ID 2 (snow-install.sh does the rest): opens
# the kit disk and the Installer, then installs on Cible ("std": one click on
# Lecteur), on the boot disk ("boot"), or the first package of the Custom list
# on Cible ("custom"); "none" only opens the Installer. Ends by flushing the
# target, whose last changes System 7 otherwise keeps in its cache: Put Away
# of Cible, or Shut Down for the boot disk.
#
# Usage: finder-install.sh CASE_DIR DIST TAG MODE [snow-runner options...]
# Variables: SYSTEM (system7.0.1.hda of MAMBA_REPO by default), MODEL (SE30
# by default), SECONDS_RUN; T0 (desktop ready,
# in emulated ms); OPEN=keys opens by selection and Command-O, then by typing
# "Instal" in the kit window (the Finder of 7.5.3 misses a double-click on a
# new disk); KITX/KITY (kit disk icon), INSTX/INSTY (Installer icon),
# CIBX/CIBY (Cible icon), SHUTY (Shut Down item of the Special menu).
set -euo pipefail
case_dir="$1"; dist="$2"; tag="$3"; mode="$4"; shift 4
HERE="$(cd "$(dirname "$0")" && pwd)"
: "${SYSTEM:=${MAMBA_REPO:-$HERE/../../../mamba}/build/snow/systemes/system7.0.1.hda}"
: "${MODEL:=SE30}"
t0="${T0:-25000}"
open_kit=(--double-click "${KITX:-472},${KITY:-262},$t0" --double-click "${INSTX:-292},${INSTY:-192},$((t0 + 15000))")
if [ "${OPEN:-}" = keys ]; then
    open_kit=(--click "${KITX:-472},${KITY:-262},$t0" --keys "$((t0 + 2000)),{cmd-o}" --keys "$((t0 + 15000)),Instal"
              --keys "$((t0 + 17000)),{cmd-o}")
fi
t=$((t0 + 37000))            # Installer window up
put_away() {                 # select Cible, Command-Y, OK; $1: when
    echo --click "${CIBX:-472},${CIBY:-208},$1" --keys "$(($1 + 2000)),{cmd-y}" --click "400,159,$(($1 + 8000))" \
         --screenshot-at "$(($1 + 16000))"
}
case "$mode" in
std)    clicks=(--screenshot-at $((t - 4000)) --click 245,285,$t --screenshot-at $((t + 4000)) --click 406,290,$((t + 6000))
                --screenshot-at $((t + 18000)) --screenshot-at $((t + 28000)) --click 377,252,$((t + 33000))
                --screenshot-at $((t + 43000)) $(put_away $((t + 50000)))) ;;
custom) clicks=(--screenshot-at $((t - 4000)) --click 245,285,$t --drag 134,63,134,84,$((t + 4000))
                --screenshot-at $((t + 10000)) --click 38,98,$((t + 12000)) --screenshot-at $((t + 15000))
                --click 406,290,$((t + 17000)) --screenshot-at $((t + 30000)) --click 377,252,$((t + 38000))
                --screenshot-at $((t + 48000)) $(put_away $((t + 52000)))) ;;
boot)   clicks=(--screenshot-at $((t - 4000)) --click 406,290,$t --screenshot-at $((t + 12000)) --screenshot-at $((t + 22000))
                --screenshot-at $((t + 32000)) --click 377,252,$((t + 35000)) --screenshot-at $((t + 45000))
                --drag 232,9,232,${SHUTY:-140},$((t + 50000)) --screenshot-at $((t + 50450))
                --screenshot-at $((t + 60000))) ;;
none)   clicks=() ;;
*)      echo "unknown mode $mode" >&2; exit 2 ;;
esac
# With DIST, snow-install.sh does not use its Installer argument: the
# Installer is on the distribution disk.
SYSTEM="$SYSTEM" MODEL="$MODEL" DIST="$dist" SECONDS_RUN="${SECONDS_RUN:-170}" \
    bash "$HERE/snow-install.sh" "$case_dir" - "$tag" "${open_kit[@]}" "${clicks[@]}" "$@"
