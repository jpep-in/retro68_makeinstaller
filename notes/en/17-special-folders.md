# 17 · Special folders from System 7 to Mac OS 8.1

[Français](../17-dossiers-speciaux-et-system-7.md) · [All notes](README.md)

Host: macOS, local Retro68 toolchain (Rez, libhfs, hfsutils), QEMU 11.1.0. Benches: Snow v1.5.0 via `snow-runner` from the Mamba repository (`6c3ac65` revision); SE/30 with Snow’s default memory allocation, `97221136` ROM and video ROM of Mamba’s test matrix; Macintosh Plus with 4 MB, ROM `4D1F8172`, for System 6.0.8 testing; QEMU, `q800` machine (Quadra 800, 68040) of 128 MB, `F1ACAD13` ROM, for Mac OS 8.1. French Installer 4.0.3 (System 7.5) from the user’s collection. Project revision: `431a428` and the changes described in this note. Status: executed in emulation; no hardware tests were run. Date: 1 November 2026.

## Purpose

Starting with System 7, extensions, control panels and preferences have separate folders whose names depend on the language of the System. Kits identify folders by role (`extensions`, `control-panels` and so on). InstallerScript emits `special-extn`, `special-ctrl` and similar identifiers without a `fld#` resource. We checked the resulting file locations and folder names, then repeated the System 6.0.8 tests from notes 10–16 on System 7.

## What the guide says

According to “Installing into Special Folders” in the “Installer 4.0.3 Technical Guide”, the Installer maps special folders to the System Folder on targets older than 7.0. For later versions it looks up the folder type in a `fld#` resource, searching the script, target System, Installer and active System in that order. The guide recommends omitting `fld#` from the script to respect localised folder names.

The guide to Installer 3.4 says something else: without `fld#` in the script, all special folders go to System Folder. [Note 04](04-scripts-sources-and-versions.md) reported it; it does not apply to Installer 4.0.3.

`fld#` 0 resources read in the System of the tested images:

| System | `vers` 1 | Extensions | Control Panels | Preferences | Apple Menu Items | Startup Items |
| --- | --- | --- | --- | --- | --- | --- |
| 6.0.8, 6.0.7 | Region 0 | no `fld#` | | | | |
| 7.0.1 | Region 0 | Extensions | Control Panels | Preferences | Apple Menu Items | Startup Items |
| 7.5.3 | Region 0 | Extensions | Control Panels | Preferences | Apple Menu Items | Startup Items |
| Mac OS 8.1 | `F3-8.1`, region 1 | Extensions | Tableaux de bord | Préférences | Dossier Menu Pomme | Ouverture au démarrage |
| French Installer 4.0.3 | `F1-4.0.3`, region 1 | Extensions | Tableaux de bord | Préférences | Dossier Menu Pomme | Démarrage |

The Startup Items folder name reveals which source supplied the name on a Mac OS 8.1 target. “Ouverture au démarrage” comes from the System, whereas “Démarrage” would come from the Installer.

## Bench

Images: System 7.0.1 and 7.5.3 of Mamba’s test matrix (volume "Macintosh HD"); the user’s French Mac OS 8.1 image, prepared for Basilisk II (volume "Mac HD 8", folder "Dossier Système"), copied and partitioned by `partition-image.py` from the Mamba repository with the System 6.0.8 image driver. Snow does not emulate 68040: Mac OS 8.1 is used only as a System on an inactive target, and starts on QEMU.

Tools, in [prototypes/install-test](../../prototypes/install-test/):

- [mkkit-folders.py](../../prototypes/install-test/mkkit-folders.py) builds the folder kit and its targets;
- [mkkit-p2.py](../../prototypes/install-test/mkkit-p2.py) now takes the System and Finder of its targets in a chosen image (`TARGET_SYSTEM`, `TARGET_SYSTEM_FOLDER`), keeps the `zsys` type of the System 7, and enlarges the target according to their size;
- [finder-install.sh](../../prototypes/install-test/finder-install.sh) runs a test from the System 7 Finder in Snow and unmounts the target before exiting;
- [qemu-q800.py](../../prototypes/install-test/qemu-q800.py) controls the `q800` via QMP using keystrokes and screenshots.

```bash
python3 -I prototypes/install-test/mkkit-folders.py build "<Installer 4.0.3.bin>" <dossier> sys7 sys7-bare sys7-local sys6
SYSTEM7=<image de Mac OS 8.1> SYSTEM7_FOLDER="Dossier Système" \
    python3 -I prototypes/install-test/mkkit-folders.py build "<Installer 4.0.3.bin>" <dossier> sys7 sys7-bare
TARGET_SYSTEM=<image de System 7.0.1> python3 -I prototypes/install-test/mkkit-p2.py build "<Installer 4.0.3.bin>" <dossier> \
    absent older same newer damaged mixed unreadable taken byname nosystem full
bash prototypes/install-test/finder-install.sh <dossier>/<cas> <dossier>/kit/dist.hda s std
python3 -I prototypes/install-test/mkkit-folders.py read <dossier>/<cas>/run-s/scsi1.img <dossier>/<cas>/run-s
```

Under 7.0.1, the Finder opens the kit disk with a double-click at 25 s, then launches the Installer; "Lecteur" selects “Cible”, "Installer" installs, "Quitter" closes; finally the test selects “Cible”, presses ⌘Y (Put Away) and confirms. The Installer icon position depends on the kit: `INSTX=40 INSTY=92` for A0 contract kits and resources. Under 7.5.3: `SYSTEM=<image de System 7.5.3> OPEN=keys T0=70000 KITY=210 CIBY=157`. The `custom` mode switches to Custom Install and ticks the first package; `boot` mode installs on the boot disk and ends with "Shut Down".

Under QEMU, the disks are copies; the 8.1 system starts in about 60 seconds:

```bash
python3 -I prototypes/install-test/qemu-q800.py <dossier> "<ROM du Quadra 800>" 0=<copie de os81.hda> 2=<copie de dist.hda> -- \
    62:type:folder 64:key:meta_l-o 80:type:o 82:key:shift-tab 86:key:meta_l-o 100:shot:c100 102:key:ret \
    112:shot:c112 114:key:kp_enter 125:shot:c125 130:key:power 135:key:ret 160:quit
```

Type “folder” and press ⌘O to open the kit disk. Type “o” to select “On Disk”, then press ⇧Tab to select the previous item, the Installer. Press ⌘O to launch it, Return to install and keypad Enter to close the final alert. Press the power key followed by Return to shut down the Macintosh and stop QEMU. For the resource kit, use `62:type:test` and `80:type:i`, then keypad Enter on “Redémarrer”.

Each `snow-runner` exits with code 0, at timeout; QEMU with code 0, after shutdown.

### Debugging

| Observed | Cause, established by a test | Next |
| --- | --- | --- |
| System 7.0.1 showed an empty " Installer Temp" folder on each target after “Quitter” and the return to the Finder | Unmounting “Cible” with ⌘Y before stopping the emulator left no folder. The volume cache still held the deletion in the original run | `finder-install.sh` unmounts “Cible” or shuts down the Macintosh when testing the startup disk |
| With Hello still running, ⌘Y could not unmount “Cible” (“items that are in use”) | Clicking the desktop under System 7 brings the Finder forward instead of sending the click to Hello | Close Hello with a keystroke |
| On 7.5.3 a double-click selected the kit disk without opening it. ⌘O also failed at 47 s | Cause unknown. ⌘O worked at 70 s | Use `OPEN=keys` at 70 s |
| Under 8.1, "instal" typed in the kit window selects "On Disk" | not established: only the last key appears to count in the window, while "folder" selects the kit disk on the desktop | “o”, then ⇧Tab |
| Under 8.1, Return does not close alert "L'installation a réussi" | not established; keypad Enter dismisses it | `kp_enter` |
| "Pr√©f√©rences" folders created by `mkkit-folders.py` on a target in 8.1 | the accented names went to hfsutils in UTF-8 | names passed in MacRoman |

## Special folders

The kit has a package of eight files: "In System Folder" (`system-folder`), "In Extensions" and "In Subfolder" (`extensions`, the second with `path: Test Kit`), "In Control Panels", "In Preferences", "In Apple Menu", "In Startup Items", and "On Disk" (`target-disk`).

| Startup System | Target | Folders before installation | Result |
| --- | --- | --- | --- |
| 7.0.1, SE/30 | System 7.0.1 | System folders | each file in its folder; "Test Kit" created in Extensions |
| 7.0.1 | System 7.0.1 | none | folders created under the English names of the target System, not under the French names of the Installer |
| 7.0.1 | System 7.0.1 whose `fld#` gives other names: "Extensions (cible)", "Tableaux (cible)"... | none | folders created under these names |
| 7.0.1 | Mac OS 8.1 French | System folders | each file in its French folder |
| 7.0.1 | Mac OS 8.1 French | none | « Dossier Menu Pomme », **« Ouverture au démarrage »**, "Préférences", "Tableaux de bord" and "Extensions" created |
| 7.0.1 | System 6.0.8 | — | all files in System Folder, and "Test Kit" also |
| 6.0.8, Plus | System 7.0.1 | System folders | each file in its folder |
| 6.0.8, Plus | System 6.0.8 | — | all in the System Folder |
| 7.0.1 | startup disk | System folders | each file in its folder; no restart requested |
| 7.5.3, SE/30 | System 7.5.3, with or without folders | | each file in its folder, created as required under its English name |
| 7.5.3 | startup disk | System folders | alert: the installation on the boot disk asks to leave the other applications (capture); "Continuer", then each file in its folder |
| Mac OS 8.1, `q800` | startup disk | System folders | Finder quits without warning; each file in its French folder (capture) |

"On Disk" is at the root in any case. Once the volume is removed or the Macintosh is turned off, no target keeps " Installer Temp".

![Under 7.5.3, the Installer asks the user to quit other applications before writing to the boot disk.](../captures/17-autres-applications.png)

*Under 7.5.3, the Installer asks the user to quit other applications before writing to the boot disk.*

![Installer 4.0.3 in French Mac OS 8.1 on the boot disk.](../captures/17-installer-mac-os-8.png)

*Installer 4.0.3 in French Mac OS 8.1 on the boot disk.*

## Files (contract A0)

Case of [mkkit-yaml.py](../../prototypes/install-test/mkkit-yaml.py), "Payload Kit" kit, targets without a System:

| Target | 7.0.1, standard | 7.0.1, custom | 7.5.3, standard |
| --- | --- | --- | --- |
| absent | Payload 2.0 and Notes Installed | | |
| without `vers` | Payload intact, without resource fork or changed date; Notes installed | | |
| Payload 1.0 | Payload 2.0 installed; Notes installed | | same |
| Payload 2.0 | Payload intact ; Notes installed | Payload proposed and checked: reinstalled | |
| Payload 3.0 | Payload 3.0 intact; Notes installed | Payload missing from list, Notes only | same |

As under 6.0.8 (notes 10 and 13), the replaced file keeps the target dates.

## Example `hello`

The example of [note 15](15-add-installer.md), rebuilt at the `431a428` revision, is installed in 7.0.1 on an empty target. The re-read target contains "Hello Folder" and Hello (`APPL`/`MIex`, resource fork of 12,586 bytes), without " Installer Temp". Hello, launched from “Cible”, displays its window.

## System resources (P2 profile)

The [Note 16](16-system-resources.md) kit on targets with the System Folder with the System and Finder of each version:

| Case | 7.0.1 | 7.5.3 | Mac OS 8.1, inactive target |
| --- | --- | --- | --- |
| absent, older, same, newer, mixed, unreadable, taken, byname | resources as under 6.0.8; messages rereaded for Same, Unreadable and Taken, the same | absent, newer, mixed: resources as under 6.0.8 | absent, newer, mixed: resources as under 6.0.8 |
| nosystem | "Le logiciel système requis… est absent de "Cible"", nothing written | | |
| full | "23 Ko requis, 0 Ko disponibles", nothing written | | |
| Damaged, customized | `DRVR` 62 repaired, 30 bytes | | |
| newer, custom | Pair A, Pair B and Big Header only; 3.0 retained | | |

Installation in the active system, which requires a restart:

| System | Before installation | After "Redémarrer" | After shutdown |
| --- | --- | --- | --- |
| 6.0.8, Plus, lightened copy of note 16 | — | two ROM startups in the log; Finder | the nine resources; neither "Installer Temp" nor "Installer Cleanup" |
| 7.0.1, SE/30 | no alerts | two ROM startups; Finder | same |
| 7.5.3, SE/30 | alert "autres applications", "Continuer" | two ROM startups; Finder | same |
| Mac OS 8.1, `q800` | Finder quits without warning; "Redémarrer" (capture) | Mac OS startup screen, Finder | same |

![Under Mac OS 8.1, the installation of resources in the active system requires a restart.](../captures/17-mac-os-8-redemarrer.png)

*Under Mac OS 8.1, the installation of resources in the active system requires a restart.*

## "Installer Temp" and "Installer Cleanup"

In note 16, the old System in “Installer Temp” and the “Installer Cleanup” file appeared to survive even a second boot under 6.0.8. Those runs stopped the emulator without unmounting the disk. We repeated the test with the same reduced System 6.0.8 image and chose “Shut Down” after restarting. Both items were gone. “Installer Cleanup” runs at the next startup, but the volume cache may retain its writes until unmount. The same applies from 7.0.1 through Mac OS 8.1.

## Lessons learned

- **Executed in emulation.** From System 7.0.1 to Mac OS 8.1, Installer 4.0.3 places a file with a `special-xxxx` path in the corresponding special folder on the target. On a System 6 target it uses the System Folder. Even when running under 6.0.8 the Installer used the separate folders on a 7.0.1 target.
- **Executed in emulation.** The name of a folder comes from the `fld#` of the target system: an absent folder is created under this name, the Installer folder is not used. A script without `fld#`, like those of InstallerScript, is therefore used for localized systems.
- **Executed in emulation.** The contracts for files (A0) and System resources (P2) give the same results under 7.0.1, 7.5.3 and Mac OS 8.1 as under 6.0.8.
- **Executed in emulation.** Before writing to the startup disk the Installer closes other applications. It asks first on 7.5.3 and quits the Finder without warning on Mac OS 8.1. No alert appeared on 7.0.1.
- **Executed in emulation.** After installation in the active system and restarting, "Installer Cleanup" removes "Installer Temp" and withdraws itself from 6.0.8 to Mac OS 8.1. The contrary finding of note 16 came from the bench.
- **Executed in emulation.** Under emulation, a target is re-read only after unmounting the volume or shutting down the Macintosh: under System 7, quitting the Installer alone is insufficient.

## Limitations

- System 7.1 has not been tested: the user has found it unnecessary.
- Tests on 7.5.3 and Mac OS 8.1 omitted Custom Install and the unreadable, taken, byname, nosystem and full cases. A0 coverage was limited to two cases on 7.5.3. Mac OS 8.1 booted only under QEMU, using the keyboard. We did not test the mouse.
- The localized target "(cible)" is simulated by a rewritten `fld#`; only Mac OS 8.1 is a real localized system. No French System 7 has been tested.
- The application that causes the 7.5.3 alert is not established; the image displays a Stickies note on startup.
- `special-font`, `special-prnt` and 7.5 and 8 ("Shutdown Items", "Launcher Items"...) folders are not offered by the schema and have not been tested.
- The space required for an installation in the active system was only measured under 6.0.8 (note 16): the starting disks of these tests had a lot of space.
- Each case ran once, with clicks or keys at fixed moments; each result was checked by rereading the disk after it was unmounted or the Macintosh was shut down.

## Revisions

| Date | Revision |
| --- | --- |
| 1 November 2026 | Initial draft. |
