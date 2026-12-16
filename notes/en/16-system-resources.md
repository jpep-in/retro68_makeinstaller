# 16 · System resources (profile P2)

[Français](../16-ressources-du-system.md) · [All notes](README.md)

Host: macOS, Apple clang 17.0.0, CMake 4.3.3, local Retro68 toolchain (GCC 12.2.0 m68k, Rez, libhfs, hfsutils). Test setup: Snow v1.5.0 via `snow-runner` from the Mamba repository (`6c3ac65` revision), launched by [snow-install.sh](../../prototypes/install-test/snow-install.sh); 4 MB Macintosh Plus, ROM `4D1F8172`, English System 6.0.8 with its Finder; French Installer 4.0.3 (System 7.5) from the user’s collection. Project revision: `086aba8` and the changes described in this note. Status: compiled and executed on the host; scripts executed in emulation; no hardware tests were run. Date: 1 November 2026. Step A7, Part One, of [ROADMAP.md](../../ROADMAP.md).

## Purpose

Profile P2 installs resources into the target System file while preserving newer resources. The Mamba network kit needs this for an Ethernet driver and AppleTalk resources. The tests here use resources written for this project. The next stage covers the Mamba kit itself.

## Requirements

Found in the files of NSI 1.4.5 and DaynaPORT Installer 7.5.3, read on copies of user images:

| Resource | File | Version location | Value |
| --- | --- | --- | --- |
| `DRVR` 62 `.ENET0` | Network Resources SCSI/Link (Dayna) | four bytes after the driver's name, at the next even byte boundary | `$01228000` (1.2.2) |
| `DRVR` 9 `.MPP`, 10 `.ATP`, 40 `.XPP`, 126 `.DSP` | AppleTalk (NSI) | same place | `$3A148000` for `.MPP` |
| `INIT` 18, `atlk` 1 and 3, `lmgr` 0, `AINI` 30, 30000 and 32000, `ltlk` 1 and 3 | AppleTalk and Network Resources (NSI) | Offset 8, indicated by the word at offset 6 | `$3A108000` for `INIT` 18 |
| `ltlk` 0, 2, 4 and 5, `iopc` 127 and 128 | Network Resources (NSI) | none | — |

AppleTalk drivers write their major version in binary (`$3A`, 58) and not in BCD as the `vers` resource of the file (`$58`): a resource version compares only to a version read the same way.

Apple scripts never compare the version of a resource: the 21 `inra` of the System 7.5 script all have a zero `invc`, and those of NSI and Dayna, in 3.4 format, do not have this field. Dayna script removes all `DRVR` named `.ENET0`, regardless of its ID, then copies the `DRVR` 62 by ID; none of the kit components owns any additional resources.

## Contract

Decided by the user on November 1, 2026, based on the A0 decision model for files ([PLAN.md](../../PLAN.md), § 3):

| Situation | Easy Install | Custom Install |
| --- | --- | --- |
| Resource absent | installed | proposed |
| Older resource | replaced | proposed |
| Same version | not reinstalled, "à jour" | Proposed for repair |
| More recent resource | retained, without message | not proposed |
| Existing resource, unreadable version | preserved, message on screen | not proposed |
| ID taken by a resource of another name | nothing is installed, message on screen | not proposed |

The user asked to keep the owned resources in the profile, although no component of the kit has one.

## Kit

One `resources` key per package ([schema](../../schema/v1/macinstaller.schema.json)):

```yaml
packages:
  - name: Test Driver
    resources:
      - { type: DRVR, id: 62, name: .MItst, source: Test Resources.bin, version: after-driver-name, by-name: true }
  - name: Test Header
    resources:
      - { type: MIhd, id: 128, source: Test Resources.bin, version: in-header }
```

- The target must have a System file in its System Folder (`special-macs:System`). The resource keeps its type, ID and name. Omitting `name` indicates an unnamed resource.
- `version` identifies the version location, either `after-driver-name` or `in-header`, as described above.
- With `by-name` the Installer first removes the existing resource of that name regardless of ID, then copies the new one, as in the Dayna script.
- InstallerScript refuses a source that does not bear the resource, a resource of another name, an unreadable version in the source, `by-name` without name, a duplicate resource.

A file that only contains resources keeps the name of its MacBinary header on the distribution disk.

## Script

For each resource the `.r` file defines three constants giving its size, the combined size of its owned resources and its source version. For a `DRVR`, `WDEF`, `MDEF`, `CDEF`, `PDEF` or `PACK` with ID 0–63, the owned IDs start at `$C000 + type code × $800 + ID × $20` and end at that base `+ 31` (Inside Macintosh I-109). The Installer copies them with their owner and includes their sizes in the atom size.

| Script resource | Role |
| --- | --- |
| `intf` 1 | `special-macs:System`, without type or creator control (`ZSYS` under System 6, `zsys` under System 7) |
| `inra` 2000 et seq. | copy by ID: `copy`, `leaveAloneIfNewer`, `tgtRequired`, `byID`, and `nameMustMatch` when the resource has a name; source version; `invc` 1 or 2 according to the version location |
| `inra` 3000 et seq. | for `by-name`: remove the resource by name, with the empty source part of Apple deletions (`deleteWhenInstalling`, `tgtRequired`, `ignoreProtection`, `nameMustMatch`, without `byID`) |
| `invc` 1 and 2, `infn` 1 and 2 | `driverVersion` and `headerVersion` version functions |
| `infn` 2000 et seq. | one copy of `checkResource` per resource |
| `inrf` 2000 et seq. | four per resource, to its copy of `checkResource`; refCon gives the question: 1 ID taken, 2 unreadable version, 3 more recent, 4 up to date |

A package that carries resources forces the restart (`forceRestart`), which the Installer only asks if the active System is the target.

Framework 765 records four facts per resource using `checkRuleFunction`. Easy Install checks the entire package in order. It stops at a file without `vers`, an ID conflict, an unreadable version or a package whose components are all current or newer. It reports conflicts, unreadable versions and up-to-date packages. Next it silently skips the entire package if a resource selected by name is newer on the target, even if another component is older. Deleting by name would otherwise defeat the copy atom’s protection. For a resource selected only by ID, the atom preserves the newer resource while allowing other components to be updated. Custom Install hides the package if any resource is newer, has an unreadable version or has a conflicting ID.

## 68000 code

[functions/resource-functions.c](../../functions/resource-functions.c) implements the callbacks. The platform-independent code in [functions/resource-version.h](../../functions/resource-version.h) also builds in the host tests.

- `driverVersion` and `headerVersion`, version functions: they read the target resource through Installer callbacks (`GetTargetDataEOF`, `SetTargetDataPos`, `ReadTargetData`, selectors 25, 23 and 34), as the guide specifies for a resource atom, and return `$FFFFFFFF` when the version is not read;
- `checkResource`, rule function: it opens the resource fork of the "System" file of the blessed folder of the target (`PBHGetVInfo`, `PBHOpenRF`) and reads its resource map through the File Manager, without touching the open files of the Resource Manager, including the active System; it searches for the resource by ID and, for `by-name`, by name.

A rule function only receives a refCon; what it needs to look for is written in its code: a block of parameters, signed `'MIrc'` and declared `volatile` so that the compiler does not use the values it sees. InstallerScript writes a copy of the code per resource, its block filled.

Compilation by the Project CMake, with the Retro68 GCC: `-mpcrel` makes all references to the code and constants relative to the PC, so that the code can run wherever the Installer loads it; `-ffixed-d2` reserves D2 because callbacks compiled with Apple’s C compiler may overwrite it; `-ffunction-sections` and `--gc-sections` only keep the linked point of entry (`-e`). The code is integrated with InstallerScript in the form of byte arrays, such as the schema. Sizes: 490 bytes for each version function, 2,086 for `checkResource`. Disassembly shows no absolute address; System calls are `_Read`, `_HGetVInfo`, `_HOpenRF` and `_Close` traps.

## Compiled script checks

`--check` and the publication of a script now refuse, in addition to the checks of the P1 profile:

- an `inra` that copies without `leaveAloneIfNewer`, or whose `invc` does not call one of the two version functions of the tool, compared byte for byte;
- an `inrf` whose code is not a copy of `checkResource` (identical outside the block), or whose question is unknown;
- Rule 4: the block of a copy of `checkResource` must read the resource (type, ID, name), the place and version that an `inra` copies and compares;
- Rule 2 also includes `inra`s that compare their version.

## Host tests

| Test | Checks |
| --- | --- |
| `unit-tests` | read version after driver names of even and odd length, in a header, and refuse too short resources; search by ID and name in a fork built by test, empty fork, truncated fork; block of `checkResource` written then reread, modified code refused; names and attributes read by common layer |
| `templates` | `inra` format 1, `invc` and `inrf` compiled by `InstallerScriptTypes.r` identical to codec bytes; the 21 `inra` of the System 7.5 script recompiled identically |
| `script` | resource kit: atoms, sizes with the owned resource, `invc`, `inrf`, frameworks; six invalid kits rejected; seven wrong variants of the script rejected by `--check` |

`ctest`: 5 tests out of 5. The distribution disk of the test kit is written by MakeInstaller without changing the tool.

## Tests under Snow

### Method

[mkkit-p2.py](../../prototypes/install-test/mkkit-p2.py) builds the test kit, its script and its distribution disk by InstallerScript and MakeInstaller, and then a 2 MB "Cible" target per case. The kit has six packages, all of which are resources for the System:

| Package | Resources (version of source) |
| --- | --- |
| Test Driver | `DRVR` 62 `.MItst` 2.0, replaced by name, and the `'STR '` -14400 it owns |
| Other Driver | `DRVR` 61 `.MInbn` 2.0 |
| Test Header | `'MIhd'` 128 1.5, header version, nameless |
| Pair A | `DRVR` 60 `.MIpa` 2.0 and `'MIhd'` 129 1.5 |
| Pair B | `DRVR` 59 `.MIpb` 2.0 and `'MIhd'` 130 1.5 |
| Big Header | `'MIhd'` 131 1.5, 20,000 bytes |

Each target carries a blessed System Folder with the System and Finder of the user's System 6.0.8 image copied to each build; `Rez -a` adds the case resources, then the MacBinary header regains the Finder flags and the original System dates. Commands, from the project folder:

```bash
python3 -I prototypes/install-test/mkkit-p2.py build "<Installer 4.0.3.bin>" <dossier> \
    absent older same newer damaged mixed unreadable taken byname nosystem full
DIST=<dossier>/kit/dist.hda SECONDS_RUN=170 bash prototypes/install-test/snow-install.sh <dossier>/<cas> "<Installer 4.0.3.bin>" s \
    --double-click 471,180,42000 --double-click 134,155,55000 --screenshot-at 100000 --click 245,285,105000 \
    --screenshot-at 112000 --click 406,290,115000 --screenshot-at 130000 --screenshot-at 138000 \
    --click 377,252,140000 --screenshot-at 165000
python3 -I prototypes/install-test/mkkit-p2.py read <dossier>/<cas>/run-s/scsi1.img <dossier>/<cas>/run-s
```

The Finder opens the kit disk, then launches the Installer; "Lecteur" selects “Cible”, "Installer" installs, "Quitter" closes. In Custom Install (`SECONDS_RUN=180`), after "Lecteur": `--drag 134,63,134,84,110000 --screenshot-at 118000 --click 38,98,120000 --screenshot-at 124000 --click 406,290,126000 --screenshot-at 145000 --click 377,252,155000 --screenshot-at 170000`, which goes through Custom Install and checks the first package of the list. On the boot disk (`SECONDS_RUN=240`, target read back from `scsi0.img`), without "Lecteur": `--click 406,290,105000 --screenshot-at 125000 --screenshot-at 145000 --click 377,252,150000 --screenshot-at 175000 --screenshot-at 235000`. Each `snow-runner` invocation returned 0 at timeout.

### Debugging

Three deviations appeared in the first run and were corrected before the following matrix:

| Observed | Cause, established by a test | Next |
| --- | --- | --- |
| "Le logiciel système requis pour cette installation est absent de "Cible"", with a System in a blessed folder | the folder had no Finder: the same disk with the Finder passes | targets carry the Finder, as a real System Folder |
| "Le script "" est endommagé" click on "Installer" | `inra` of `'MIhd'` 128, nameless, with `nameMustMatch`: “Other Driver” alone installs successfully. “Test Header” alone fails but succeeds without `nameMustMatch` | InstallerScript only sets `nameMustMatch` for a named resource |
| Target absent from desktop, no useful click | without a single free block, the Finder does not mount the disk because it cannot write its Desktop file | "disque plein" case leaves 10 KB free, and the kit carries a 20 KB resource |

The first run also placed the "plus récente, remplacée par nom" rule before the "à jour" rule: "Test Driver" did not say anything when the other packages said they were up to date. The order was reversed.

### Easy Install on inactive target

| Case | Target before installation | Screen, then "Installer" | Target after |
| --- | --- | --- | --- |
| absent | no test resource | the six descriptions | the nine resources, including the owned resource and the resource of 20 KB |
| older | `DRVR` 62, 61, `'MIhd'` 128 in 1.0, owned resource "owned 1.0" | the six descriptions | all to the version of the kit, owned resource "owned 2.0" |
| same | Kit versions | "… is up to date." for the three packages present, descriptions of the other three | the first three unchanged, the other three installed |
| newer | the same in 3.0 | "… is up to date." for the three packages present | retained 3.0, other packages installed |
| mixed | `DRVR` 60 3.0 and `'MIhd'` 129 1.0; `DRVR` 59 1.0 and `'MIhd'` 130 3.0 | the six descriptions | **`DRVR` 60 3.0 retained**, `'MIhd'` 129 in 1.5; `DRVR` 59 in 2.0, **`'MIhd'` 130 3.0 retained** ; no dialogue |
| unreadable | `DRVR` 62 and 61 without version, `'MIhd'` 128 without header | three "… without a readable version: … is left as it is." messages (capture) | the three unchanged, the other packages installed |
| taken | `DRVR` 62 and 61 named `.Other`, `'MIhd'` 128 named "Foo" | three "Another … is in the System: … is left out." messages (capture) | the three unchanged, the other packages installed |
| byname | `DRVR` 63 `.MItst` 1.0 and the `'STR '` -14368 it owns | the six descriptions | `DRVR` 63 and `'STR '` -14368 removed; `DRVR` 62 2.0 and `'STR '` -14400 placed |
| nosystem | no System Folder | the six descriptions; "Installer": "Le logiciel système requis pour cette installation est absent de "Cible"" | Nothing is written |
| full | no resource, 10 KB free | the six descriptions; "Installer": installation impossible due to lack of space, "23 Ko requis, 0 Ko disponibles" (capture) | Nothing is written |

After each installation, "Quitter" returns to Finder; no "Installer Temp" folder remains on “Cible”.

![Case taken. Three packages are excluded because their resource IDs are in use.](../captures/16-id-pris.png)

*Case taken. Three packages are excluded because their resource IDs are in use.*

![Case unreadable. Three packages remain unchanged because their versions cannot be read.](../captures/16-version-illisible.png)

*Case unreadable. Three packages remain unchanged because their versions cannot be read.*

![Case full. The Installer detects insufficient disk space before writing anything.](../captures/16-disque-plein.png)

*Case full. The Installer detects insufficient disk space before writing anything.*

### Custom Install

| Case | List | Checked package, then "Installer" | Target after |
| --- | --- | --- | --- |
| Damaged: `DRVR` 62 2.0, 37 bytes instead of 30 | the six packages, including "Test Driver" | « Test Driver » | `DRVR` 62 repaired: 30 bytes, version 2.0 |
| newer | "Pair A", "Pair B", "Big Header" only (capture) | « Pair A » | 3.0 retained, `DRVR` 60 and `'MIhd'` 129 placed |

![Custom Install on the newer target: the three more recent packages are not available.](../captures/16-personnalisee-plus-recente.png)

*Custom Install on the newer target: the three more recent packages are not available.*

### Startup disk

The target is the "System 6.0.8" boot disk, which the Installer offers on its own; its System does not carry any test resources.

| Disk | Screen after "Installer" | Result |
| --- | --- | --- |
| original image, 458 KB free | installation impossible due to lack of space, "458 Ko disponibles", "599 Ko sont nécessaires" (capture) | Nothing is written |
| copy without LaserWriter drivers, Personal LaserWriter SC, LQ AppleTalk ImageWriter and LQ ImageWriter, 872 KB free | "L'installation a réussi. Faites redémarrer votre Macintosh…", single "Redémarrer" button (capture) | restart: the emulator log shows a second start of the ROM, the Finder returns; the nine resources are in the System |

After restarting, the System Folder carries an "Installer Temp" folder, which contains the old System, and an "Installer Cleanup" file of type `INIT` and creator `kajr`. A second boot of the same copy, 90 seconds until Finder, leaves them in place.

**Correction.** These runs stopped the emulator without unmounting the disk. When we repeated the test and chose “Shut Down” after restarting, neither “Installer Temp” nor “Installer Cleanup” remained. The cleanup writes made at startup had stayed in the volume cache ([note 17](17-special-folders.md)).

![The startup disk needs enough free space for a full copy of the System file.](../captures/16-demarrage-place.png)

*The startup disk needs enough free space for a full copy of the System file.*

![Successful installation on the startup disk requires a restart.](../captures/16-demarrage-redemarrer.png)

*Successful installation on the startup disk requires a restart.*

## Lessons learned

- **Executed in emulation.** An `inra` format 1 copies a resource into the System of an inactive target and boot disk, with its owned resources; it also replaces those of an older version.
- **Executed in emulation.** Both version functions, which call `ReadTargetData`, keep a more recent resource at the atom level, without dialogue, even when the rule added the package (mixed case).
- **Executed in emulation.** `checkResource` locates the active or inactive target System through the volume’s blessed folder. It detects current versions, unreadable versions and ID conflicts. Easy Install skips the package and displays the corresponding message. Custom Install hides packages with newer components and allows repairs at equal versions.
- **Executed in emulation.** The deletion by name, followed by the copy of the resource of the same name, is accepted by Installer 4.0.3; deleting the resource also removes its owned resources.
- **Executed in emulation.** Installer 4.0.3 reports a damaged script when an `inra` requests a nameless resource by `nameMustMatch`.
- **Executed in emulation.** If the System or its accompanying Finder is missing, `tgtRequired` stops installation with an alert before any write. Insufficient disk space also stops installation before writing.
- **Executed in emulation.** To change the active System, the Installer requires space for an entire System (599 KB for a 575 KB system) and restarts the Macintosh; "Installer Cleanup" then removes "Installer Temp" on startup (revised by [note 17](17-special-folders.md)).

## Limitations

- Plus and System 6.0.8 only: neither System 7, where the System is of type `zsys` and cleaning of "Installer Temp" may differ, neither SE/30, nor hardware. System 7.0.1, 7.5.3 and Mac OS 8.1 are tested in [note 17](17-special-folders.md).
- Test resources only: no actual components, neither Dayna's driver nor AppleTalk; this is the next part of A7, with the manifest of the Mamba kit.
- Not tested: a package with a newer name-based resource and another older component (the package is left out, without a message); Custom Install of the unreadable and taken cases; a present but unreadable system for `checkResource`; a protected resource (`resProtected`).
- The content of "Installer Temp" was only reread at the first level.
- Each case ran once, with clicks at fixed moments; each result was checked by rereading the target after quitting the Installer.

## Revisions

| Date | Revision |
| --- | --- |
| 1 November 2026 | Initial draft. |
| 1 November 2026 | Corrected the “Installer Temp” and “Installer Cleanup” observation. The test harness had stopped without unmounting the disk (note 17). |
| 4 November 2026 | Schema moved to `schema/v1/`, version 1.0. |
