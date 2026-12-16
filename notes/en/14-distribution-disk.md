# 14 · Distribution disk

[Français](../14-disque-de-distribution.md) · [All notes](README.md)

Host: macOS, Apple clang 17.0.0, CMake 4.3.3, local Retro68 toolchain (Rez, libhfs, hfsutils). Test setup: Snow v1.5.0 via `snow-runner` from the Mamba repository (`6c3ac65` revision), launched by [snow-install.sh](../../prototypes/install-test/snow-install.sh); 4 MB Macintosh Plus, ROM `4D1F8172`, English System 6.0.8 with its Finder; French Installer 4.0.3 (System 7.5) from the user’s collection. Project revision: `d2d320e` and the changes described in this note. Status: compiled and executed on the host; generated disks tested in emulation; no hardware tests were run. Date: 31 October 2026. Step A5 of [ROADMAP.md](../../ROADMAP.md).

## Purpose

Assemble the disk we distribute: an HFS volume that bears the name of the kit and contains the Apple Installer, the script written by InstallerScript and the kit files. Then install from this disk as a user would: open the disk in the Finder, double-click the Installer.

## MakeInstaller

```bash
MakeInstaller kit.yaml --installer <Installer 4.0.3.bin> --script "Mon Kit Script.bin" -o "Mon Kit.dsk" [--size 800K]
MakeInstaller kit.yaml --installer <Installer 4.0.3.bin> --script "Mon Kit Script.bin" -o "Mon Kit.hda" --driver-from <image partitionnée>
```

[MakeInstaller/main.cpp](../../MakeInstaller/main.cpp) follows these steps:

1. It reads the kit and its source files, by the same function as InstallerScript ([InstallerScript/sources.cpp](../../InstallerScript/sources.cpp)): each source is at the root of the disk, under the name of the first file it installs.
2. It checks the Installer (type `APPL`, creator `kajr`) and the script (type and creator `kajr`, checks from [note 13](13-script-generation.md)).
3. It matches the script to the kit. Each source must have an `infs` with path `<nom du kit>:<nom>` and matching type, creator and creation date. Every `infs` must resolve to a file. On a mismatch MakeInstaller asks the user to regenerate the script with InstallerScript and exits with code 2.
4. It rejects duplicate names, ignoring case. The Installer, script and source files share the root directory.
5. It clears the Finder flags `hasBeenInited` and `isOnDesk`. These describe the original copy. On the new disk the Finder should read the files’ bundles and position their icons.
6. It formats the volume on a temporary image and writes the files in it by the common layer ([Note 11](11-macbinary-hfs.md)); forks and dates are copied as they are.
7. It rereads each file and compares it to what has been written.
8. For an `.hda` image it copies the Driver Descriptor Map, partition map and driver partition from the image specified by `--driver-from`. It replaces the `Apple_HFS` partition with the new volume, adjusts the sizes and reads the partition back using libhfs.
9. It renames the temporary image: a failed build leaves no disk.

Without `--size`, the volume takes the smallest size that contains the files, at least 800 KB. The estimate starts from the sum of the forks, plus an eighth and 64 KB, and grows by a quarter as long as libhfs reports a full volume. With `--size`, too small a size is an error, never a size change.

[tests/check-disk.py](../../tests/check-disk.py) checks the disks independently of MakeInstaller using hfsutils:

- names, types and creators of the three files;
- volume of 800 K;
- `hasBeenInited` and `isOnDesk` erased on a fake Installer that carried them;
- Map and partition of an `.hda` built on a synthetic model image, with the volume instead of the `Apple_HFS` partition.

It also checks that a 900 KB file gives a larger volume in automatic size. Four cases are refused without leaving a file:

- the same file with `--size 800K`;
- a mock Installer that does not have the `kajr` Creator;
- a kit file named as Installer;
- a source whose creator changed after script generation.

The flag check fails as expected if MakeInstaller leaves the flags set. `ctest`: 4 tests out of 4 successful.

## Testing in Snow from the Finder

[mkkit-yaml.py](../../prototypes/install-test/mkkit-yaml.py) builds the files and target of the `policy` case of note 10. With `DIST_INSTALLER`, it also calls MakeInstaller, which writes the `dist.hda` distribution drive with the System 6.0.8 image driver. The kit is called "Payload Kit".

With `DIST`, `snow-install.sh` keeps the Finder of the System, does not copy anything to the boot disk and plugs the distribution disk into SCSI 2. The target is SCSI 1. Only the AppleTalk Responder is removed, as before, because it requests the name of the Macintosh at startup.

```bash
SRC_VOLUME="Payload Kit" DIST_INSTALLER="<Installer 4.0.3.bin>" \
    python3 -I prototypes/install-test/mkkit-yaml.py <dossier>/d4 01008000
DIST=<dossier>/d4/dist.hda SECONDS_RUN=60 bash prototypes/install-test/snow-install.sh <dossier>/d4 "<Installer 4.0.3.bin>" e \
    --double-click 471,180,42000 --double-click 128,148,55000 --screenshot-at 100000 --click 245,285,105000 \
    --screenshot-at 112000 --click 406,290,115000 --screenshot-at 130000 --click 377,252,140000 --screenshot-at 165000
python3 -I prototypes/install-test/readtarget.py <dossier>/d4/run-e/scsi1.img <dossier>/d4/run-e Payload Notes
```

The following times are in emulated seconds.

| Time | Action |
| --- | --- |
| 42 s | double-click on "Payload Kit" disk icon |
| 55 s | double-click on the Installer, named "Installation" |
| 100 s | Install window opened on script |
| 105 s | click on "Lecteur" to switch to “Cible” |
| 115 s | click on "Installer" (Easy Install) |
| 140 s | click on "Quitter" |

Two cases were launched in parallel: d4, target with Payload 1.0, and d2, target with Payload 3.0. `snow-runner` exit code: 0 for each.

| Finding | d4 | d2 |
| --- | --- | --- |
| Disk window | Installation, Kit Script, Notes, Payload; icons of Installer and its document | same |
| Proposed destination | the boot disk, "System 6.0.8"; “Cible” after a click on "Lecteur" | same |
| Easy Install screen, on “Cible” | « Payload 2.0 », « Notes » | « Payload is up to date. », « Notes » |
| End | "L'installation a réussi", then back to Finder | same |
| Payload on target | replaced by 2.0 | 3.0 intact |
| Notes on the target | installed | installed |

On the target, the only other file is the "Desktop" file of the Finder; there is no "Installer Temp" folder.

![The distribution disk window in Finder, after installation (case d4).](../captures/14-disque-de-distribution.png)

*The distribution disk window in Finder, after installation (case d4).*

![The Installer, launched from the distribution disk, after selecting “Cible” (case d2, Payload 3.0 on target).](../captures/14-destination-cible.png)

*The Installer, launched from the distribution disk, after selecting “Cible” (case d2, Payload 3.0 on target).*

## Lessons learned

- **Executed in emulation.** Launched by double-clicking from the distribution disk, Installer 4.0.3 opens the script next to it and finds the source of the kit on this disk, by its name. The result is that of notes 10 and 13.
- **Executed in emulation.** The Finder reads the bundles of the new disk: the Installer and its script have their icons. The test copy of the Installer did not carry `hasBeenInited` (flags `$2040`): the erasure of this flag is checked only on the host.
- **Executed in emulation.** Under System 6.0.8 launched with its Finder, the Installer offers the boot disk. When the Installer replaced the Finder, it offered “Cible”. The user chooses the destination with "Lecteur".
- **Executed on the host.** The disk is reread file by file, before being published. hfsutils reads the same files, types, creators and flags.

## Limitations

- Root sources only: MakeInstaller does not create a folder.
- The `.dsk` of 800 KB was not tested as a diskette. Snow inserts a diskette from the start, and the Plus ROM ejects a diskette without a System. Later inserting it requires text on the modem port, which the Installer does not write. Nor has the 1440 KB image been tested.
- Only one driver tested, that of the image of the System 6.0.8; the partitions that follow `Apple_HFS` in the model image remain in the map as it is.
- Plus in System 6.0.8 only; neither SE/30, System 6.0.7 nor 7.0.1 were tested with these disks.
- Only one script on the disk: the Installer’s choice between several scripts ([PLAN.md](../../PLAN.md), question 1) was not tried.
- Automatic sizing uses trial and error without calculating the space required for the libhfs B-trees.
- Rez timestamps the compiled script, so two builds produce different bytes on disk.

## Revisions

| Date | Revision |
| --- | --- |
| 31 October 2026 | Initial draft. |
