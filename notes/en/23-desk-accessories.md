# 23 · Desk accessories by target System version

[Français](../23-accessoires-de-bureau.md) · [All notes](README.md)

Host: macOS, local Retro68 toolchain (Rez, libhfs, hfsutils, `m68k-apple-macos-gcc`). Test setup from notes 16 and 17: Snow v1.5.0 via `snow-runner` from the Mamba repository, revision `c1023ed`. Machines:
- 4 MB Macintosh Plus, `4D1F8172` ROM, English System 6.0.8 with the original Finder;
- SE/30 with 8 MB, English System 7.0.1.

French Installer 4.0.3 from the test collection. Revision of this repository: `5bdc897` and changes described in this note. Status: executed on the host and in emulation; nothing was tested on hardware. Date: November 2, 2026.

## Problem

Before System 7, a desk accessory is not a file: it is a `DRVR` resource of the System file, with its owned resources, that Font/DA Mover copies from a suitcase. From System 7, the suitcase itself goes into the Apple Menu Items folder. The Guide to Installer 4.0.3 describes the two installations, "Installing Desk Accessories":
- an `inra` that copies the `DRVR` by name, with target ID 0, before System 7;
- an ordinary `infa` to the Apple menu from System 7.

The Installer does not choose between the two. Test of November 1, 2026, with Note Pad's suitcase in `special-amnu`:
- **Target in 7.0.1:** the suitcase goes to Apple Menu Items;
- **Target in 6.0.8:** It is simply placed in the System Folder; the System is not modified and the Apple menu does not show Note Pad, even when starting on this disk.

The Mamba kit installs Wi-Fi DA 1.4 (joshua stein, ISC license) on both System families. The user requested on November 2, 2026:
- automatic switch, without kit key;
- a generic version reading, valid for any desk accessory.

## Where a desk accessory keeps its version

The `DRVR` of a desk accessory does not always carry a version. The Wi-Fi DA version has four null bytes after its name. THINK C reserves 32 bytes in the name, and the code starts with the `$32` offset.

When an accessory is installed in the System file, its suitcase is no longer available there. The suitcase’s `vers` 1 must stay behind because `vers` 1 in the System file identifies the System itself. Dates are unsuitable because resources have no dates and writing the System file changes its timestamps.

Resources owned by the `DRVR` (Inside Macintosh I-109) follow it into the System file regardless of which tool installs it. Their new IDs reflect the driver’s assigned ID. We examined two accessories.

| Accessory | `vers` 1 of the suitcase | Version Among Owned Resources |
| --- | --- | --- |
| Note Pad 7.0 (System 7.0.1) | none; `vers` 2 in 7.0.1 | an owned `vers` resource, -15999 (subindex 1): `$07008000` |
| Wi-Fi DA 1.4 | `$01408000`, text "1.4" | no `vers`; text "v1.4" at the beginning of `dast` -16000 (sub-index 0), version at byte 2 |

InstallerScript is looking for a version of an accessory among the resources owned by its `DRVR` in this order:

1. If there is exactly one owned `vers` resource, use its value.
2. Otherwise, search all owned resources, regardless of type, for the short version string from the suitcase’s `vers` 1.
   - Parsing the string must yield the value stored in `vers` 1.
   - It must not be preceded by a digit or a period.
   - It must appear once.
   - InstallerScript records the resource type, subindex and byte offset.
3. Otherwise, no version: a warning says the accessory will only be installed where it is absent.

The parser accepts version strings that fit the fields of a `vers` resource.
- one or two digits, a period, one digit;
- possibly a period and one digit;
- possibly `d`, `a` or `b` followed by one or two digits.

The parser rejects “1.10” and “1.4.1.2” to avoid truncating them to a lower version.

## What InstallerScript writes

**Detection.** A `files` file for `apple-menu-items` is a desk accessory when its source contains a `DRVR` whose name starts with a null byte, the mark of desk accessories. There is no new key.

**Refusal.** InstallerScript refuses:
- a suitcase containing multiple accessories;
- a `DRVR` with an ID outside 0–63, which cannot own resources;
- an accessory that shares its package with another file, deletion or resource.

`shortcut:` an accessory alone in its package prevents an atom from belonging to the two visible packages described below, which the profile 2 rule prohibits. This limit will have to be lifted if a kit needs an accessory and other files in the same package.

**Two packages per accessory.**

| Resource | Role |
| --- | --- |
| `inpk` 1000 + n | the package for System 7: the `infa` of the file in `special-amnu`, compared by `useVersProcToCompare` with the `invc` 3000 + i |
| `inpk` 1500 + n | the package for System 6: an `inra` 3000 + i, with `deleteWhenInstalling`, `copy`, `leaveAloneIfNewer` and `tgtRequired`, by name (without `byID`), Target ID 0, compared by the same `invc`; it forces restart |
| `infn` 3000 + i, `invc` 3000 + i | a copy of `deskAccessoryVersion` |
| `infn` 3500 + i, `inrf` 3500 + 3i to 3502 + 3i | a copy of `checkDeskAccessory` and its three questions: unreadable, more recent, current version |

Both codes carry the same block of parameters, signed `'MIda'`. It contains:
- the source version;
- the type, subindex and offset of the owned resource that carries the version;
- Version location: owned `vers`, text, or none;
- the name of the `DRVR`;
- file name.

**The two 68000 functions** ([functions/resource-functions.c](../../functions/resource-functions.c)) :

- `deskAccessoryVersion`, the `invc` of the two atoms. The guide says that at its call, the current resource file is the target file: the System for the `inra`, the suitcase for the `infa`.
  - The function reads `CurMap`, then requests the name, volume and folder of this file by `PBGetFCBInfo`.
  - It opens a separate read-only access path to the resource fork without using the Resource Manager.
  - It finds the `DRVR` by name, computes the first owned resource ID from the driver’s actual ID and reads the version.
  - An unreadable version gives `$FFFFFFFF`, which the Installer treats as unsigned: the target is kept, as for System resources ([Note 16](16-system-resources.md)).
- `checkDeskAccessory`, the rule function. It opens the target system and reads its `vers` 1.
  - **From `$07000000` onward**, the function looks up the `amnu` folder name in the target System’s `fld#` 0, following the Installer’s search order ([note 17](17-special-folders.md)). It opens the accessory’s suitcase in that folder.
  - **Before `$07000000`:** The function reads the System itself.
  - A file of this name without the accessory counts as an unreadable version.

**Rules.**
- The 765 framework sets `kTargetSystem7`, by `checkFileVersion` on `special-macs:System` to `$07000000` (Rule 4 admits this reading, as for `min-system`), then the three facts of each accessory.
- In Easy Install, the set of an accessory says, in the order: no System, unreadable version, "à jour". It then adds the package 1000 + n if `kTargetSystem7`, otherwise the package 1500 + n.
- In Custom Install, two exclusive rules list one or the other package, if the accessory is neither newer nor unreadable.
- `--check` verifies both functions byte for byte outside their parameter blocks. For rule 4 it checks that each copy of `checkDeskAccessory` uses the same parameter block as the `invc` of a copy atom and compares the same version.

Contract for a desk accessory, modeled in § 3 of the plan:

| Situation | Easy Install | Custom Install |
| --- | --- | --- |
| Absent | installed in the right place | Proposed |
| Older version | replaced | Proposed |
| Same version | « à jour » | Proposed for repair |
| Newer version | retained, "à jour" | not proposed |
| Accessory present, version unreadable or missing | preserved, message on screen | not proposed |

## Host tests

`ctest --test-dir build` passes: 5 out of 5 tests.

- `unit-tests`: read version text, accepted and rejected cases; owned `vers`; first owned ID; `'MIda'` blocks written and then rereaded, modified code refused, one function taken for the other refused.
- `script`: kit of two accessories built by Rez, one with text version in an owned `'STR '` and the other with `vers` owned. The test checks:
  - atoms, both packages and flags;
  - blocks in codes and number of rules;
  - the two exclusive rules in Custom Install;
  - `--check`.

  It also checks warnings (written twice, no version) and refusals (accessory with another file, two accessories in one suitcase). Three wrong variants of the script are refused by `--check`: different atom version, `invc` of another code, unknown question.

## Tests under Snow

"DA Test" trial kit of two packages, "Wi-Fi" (Wi-Fi DA 1.4) and "Note Pad" (Note Pad 7.0 suitcase from System 7.0.1). Two copies of Wi-Fi DA, 1.3 and 1.5, are used in older and more recent cases. They differ from the original only by `vers` 1 and the text of `dast`. The files remain out of the repository.

Run these commands from this repository. `$K` is the folder of a case that contains `cible.hda`:
- 6.0.8 target: volume “Cible” with a 6.0.8 System Folder and Alarm Clock as `DRVR` 12;
- target 7.0.1: volume "Cible" of notes 17 and 22.

```bash
build/InstallerScript kit.yaml -o "DA Test Script.bin"
build/MakeInstaller kit.yaml --installer "$INSTALLER_403" --script "DA Test Script.bin" -o dist.hda \
    --driver-from boot608.hda
# Plus running 6.0.8, Easy Install on Cible
DIST=dist.hda SECONDS_RUN=200 bash prototypes/install-test/snow-install.sh "$K" - s \
    --double-click 471,180,42000 --double-click 192,146,55000 --double-click 204,175,58000 \
    --screenshot-at 100000 --click 245,285,112000 --screenshot-at 115000 --click 406,290,118000 \
    --screenshot-at 135000 --click 377,252,145000 --drag 185,9,185,123,160000 --screenshot-at 170000
# SE/30 running 7.0.1, Easy Install followed by Custom Install
INSTX=40 INSTY=92 bash prototypes/install-test/finder-install.sh "$K" dist.hda s std
INSTX=40 INSTY=92 bash prototypes/install-test/finder-install.sh "$K" dist.hda s custom
```

Under 6.0.8 the kit window opens at one of two heights. Early runs used one double-click, at `204,170` or `192,146`. In three runs the click landed on the icon label and started editing the name instead of opening the Installer. We repeated those runs. The final sequence double-clicks at both locations. Whichever misses the icon lands in empty space.

For Custom Install under 6.0.8, the next clicks after "Lecteur" are:

```text
--drag 134,63,134,84,116000 --click 38,98,124000 --click 406,290,130000 --click 377,252,160000
```

It passes in Custom Install and ticks the first package.

Each `snow-runner` invocation returned 0 at timeout. We used hfsutils to inspect Snow’s copy of the target only after Shut Down on 6.0.8 or Put Away on 7.0.1. We then copied the System file to MacBinary and examined its resource map.

| Case | Machine, target | Screen | Target after |
| --- | --- | --- | --- |
| clean installation | Plus, 6.0.8 | « Wi-Fi », « Note Pad » | Note Pad in `DRVR` 21, Wi-Fi in `DRVR` 22: source ID 12 is already used by Alarm Clock, which remains intact. Owned resources renumbered starting at -15712 and -15680 (`dast`, `STR#`, `DLOG`, `DITL`, `MENU`, `PICT`, `DATA`, `vers` -15711 from Note Pad, icons, `BNDL`, `FREF`); `vers` 1, `FREF` 128 and `wifi` 0 from the suitcase were not copied. No suitcase in the System Folder |
| clean installation | SE/30, 7.0.1 | on the boot disk, before "Lecteur": "Wi-Fi", "Note Pad is up to date." (the `vers` owned by the Note Pad of this system, read in its Apple Menu Items); on “Cible”: "Wi-Fi", "Note Pad" | both suitcases in Apple Menu Items, System unchanged |
| reinstallation | Plus, 6.0.8 | "Wi-Fi is up to date.", "Note Pad is up to date." (capture) | unchanged |
| reinstallation | SE/30, 7.0.1 | both "up to date" | unchanged |
| 1.3 installed, then 1.4 kit | Plus, 6.0.8 | « Wi-Fi », « Note Pad » | a single Wi-Fi `DRVR` at 1.4. The old driver and its `dast` were removed |
| 1.3 installed, then 1.4 kit | SE/30, 7.0.1 | « Wi-Fi », « Note Pad » | suitcase 1.4 |
| 1.5 installed, then 1.4 kit | Plus, 6.0.8 | « Wi-Fi is up to date. », « Note Pad » | Wi-Fi 1.5 kept; Note Pad added |
| 1.5 installed, then 1.4 kit | SE/30, 7.0.1 | « Wi-Fi is up to date. », « Note Pad » | 1.5 suitcase preserved; Note Pad added |
| Custom Install, Wi-Fi checked | Plus, 6.0.8 | "Wi-Fi" and "Note Pad" listed once; space required 42 KB, `DRVR` and its resources (capture) | Wi-Fi in the System only |
| Custom Install, Wi-Fi checked | SE/30, 7.0.1 | listed once; space required 43 KB, suitcase | Wi-Fi in Apple Menu Items only |

The target lacked boot blocks, so we transferred the System file from the clean installation to a copy of the 6.0.8 startup disk, replacing the System file on that copy. After startup, Note Pad and Wi-Fi appeared in the Apple menu (screenshot). Selecting Wi-Fi opened its menu and a window reporting “No Device Found” because Snow lacks BlueSCSI. This confirms that the accessory found its resources under their new IDs.

![Easy Install under System 6.0.8, on a target where both accessories are already installed.](../captures/23-a-jour-608.png)

*Easy Install under System 6.0.8, on a target where both accessories are already installed.*

![Custom Install under System 6.0.8: each accessory listed once, in the package for System 6.](../captures/23-personnalisee-608.png)

*Custom Install under System 6.0.8: each accessory listed once, in the package for System 6.*

![System 6.0.8 Apple menu after installation: Note Pad and Wi-Fi, renumbered as 21 and 22.](../captures/23-menu-pomme-608.png)

*System 6.0.8 Apple menu after installation: Note Pad and Wi-Fi, renumbered as 21 and 22.*

## Lessons learned

- **Found in emulation.** Installer 4.0.3 renumbers an accessory copied by name with the Target ID 0, its own resources included, as the guide announces. On the original System 6.0.8, where the ID 12 is taken, nothing is overwritten.
- **Found in emulation.** With `deleteWhenInstalling`, the same name accessory and its owned resources are deleted before copying: no resources from the old version remain.
- **Found in emulation.** The version read in an owned resource works after renumbering, in the System as in the suitcase, and on the active boot disk.

## Limitations

- Not tested:
  - System 6.0.7 ;
  - System 7.5.3 and Mac OS 8.1;
  - Installer 4.0;
  - a target in System 7 installed from a Macintosh started in System 6;
  - an accessory already present under another name;
  - physical hardware.
- **Newer version under System 6.** The rules rule out the package, so that the `inra` has never run on a newer accessory. It is not known if `deleteWhenInstalling` would then prevail over `leaveAloneIfNewer`; the case is not reached by any path of the script.
- **Method checked on two accessories only.** It assumes that the version stays at the same location across releases of the accessory. If the author moves or rewrites it otherwise, it becomes unreadable and the accessory installed is retained.
- **Accessory only in its package** (see `shortcut:` above).
- **Bench.** The double-click on the Installer under 6.0.8 depends on the position of the disk window.

## Revisions

| Date | Revision |
| --- | --- |
| 2 November 2026 | Initial draft. |
