# 22 · Installer 4.0, Plus memory, multiple scripts and disks without a System

[Français](../22-installer-4-0-memoire-et-disque-sans-system.md) · [All notes](README.md)

Host: macOS, local Retro68 toolchain (Rez, libhfs, hfsutils). Test setup from notes 16 and 17: Snow v1.5.0 via `snow-runner` from the Mamba repository, at revision `6c3ac65` plus the `--ram` option described here (not committed in this repository). Machines:
- Macintosh Plus, ROM `4D1F8172`, 1, 2 or 4 MB, in English System 6.0.8 or 6.0.7 of Mamba’s test matrix;
- SE/30 with 8 MB running English System 7.0.1.

Installers of the user corpus: French 4.0.3 (System 7.5) and French 4.0 (System Update 3.0). Project revision: `c396b07`. Status: executed in emulation; nothing has been tried on hardware. Date: November 1, 2026.

## Purpose

Section 13 of [PLAN.md](../../PLAN.md) left five questions open. Tests resolve questions 1, 4, 6 and 7. Question 8 requires a decision about kit behaviour. This note examines the alternatives and documents the chosen rule.

## Question 7: "Installer Temp" under System 6.0.7

[Note 09](09-packages-and-invc.md) had found, on a Plus in 6.0.7, an " Installer Temp" folder that remained on the target, with the file replaced. The Installer replaced the Finder, and the disk was reread without having been unmounted. Notes 16 and 17 showed that such a folder is sometimes only a deletion that remains in the volume cache.

Test: 4 MB Plus in System 6.0.7, Installer 4.0.3 launched from the Finder and A0 distribution drive, target with Payload 1.0. Install, exit, then "Shut Down", which unmounts all disks.

```bash
SYSTEM=<image de System 6.0.7> DIST=<dist.hda> SECONDS_RUN=200 bash prototypes/install-test/snow-install.sh <cas> - s \
    --double-click 472,243,45000 --double-click 119,125,58000 --click 245,285,112000 --click 406,290,118000 \
    --click 377,252,145000 --drag 185,9,185,123,160000 --screenshot-at 170000
```

Under 6.0.7, the kit disk is in (472, 243) and its window opens lower than under 6.0.8: the Installer is in (119, 125). The first passage, at the positions of 6.0.8, missed the Installer; it is the second one that counts.

Result: "L'installation a réussi", and then the shutdown screen. The reread target contains Payload 2.0 and Notes. There are neither " Installer Temp" nor "Dossier Système".

As in note 16, the earlier observation in note 09 was an artefact of the test setup.

## Question 4 · Repeating the tests with Installer 4.0

`invs` would require Installer 4.0.3. It only serves if another version 4.x fails to execute our scripts. Installer 4.0 of the corpus is of the same family (creator `kajr`, format 4): the Finder would open our scripts to it.

Test: MakeInstaller rebuilds the distribution disks with Installer 4.0 (`--installer "<Installer 4.0.bin>"`), unchanged scripts. The matrix is replayed as in note 17, on SE/30 in 7.0.1, plus one case on Plus in 6.0.8.

| Case | Result with Installer 4.0 |
| --- | --- |
| A0, Easy Install, no `vers` or Payload 1.0, 2.0 or 3.0 | As in 4.0.3, only 1.0 was replaced. The unversioned file, 2.0 and 3.0 were preserved. Notes was installed in all four cases |
| A0 contract, Custom Install: Payload 2.0 and 3.0 | repair offered and performed for 2.0; Payload missing from list for 3.0 |
| System resources (P2), Easy Install: absent, older, same, newer, mixed, unreadable, taken, byname | identical resources to those installed by 4.0.3, byte for byte; same messages (taken reread on screen) |
| P2, nosystem | same alert "Le logiciel système requis… est absent de "Cible"" |
| P2, Custom Install: damaged, newer | repair of `DRVR` 62; only packages not newer offered |
| Splash screen, package information window, `min-system` | black and white screen, full package information and message on a 6.0.7 target are displayed as with the 4.0.3 |
| Plus in 6.0.8, Payload 1.0 | Payload 2.0 and Notes Installed |

Only one difference appears. Installer 4.0 gives the installed files a date of modification at the time of installation ("2026-10-16 12:01:09" at the emulated clock), and on the replaced file the date of creation of the source (1995). 4.0.3 kept the two dates of the source for an added file, and the dates of the target for a replaced file (notes 10 and 13). Versions do not change.

Proposed decision. Omit `invs`. Both Installer versions enforce version protection. Requiring 4.0.3 through `invs` would merely prevent 4.0 from running the scripts.

## Question 6: A 1 or 2 MB Plus

**Found in the sources.** Installer 4.0.3 specifies 800 KB for both minimum and preferred memory in resource `SIZE` -1.

Test setup: `snow-runner` now takes `--ram Ko`, among the sizes that Snow admits for the model (1024, 2048 or 4096 KB for a Plus); another value is refused with the list. `snow-install.sh` passes it as it is. Verified: the MemTop system variable ($108), read back with `--dump 108,4`, is $100000, $200000 and $400000.

Test: Plus in System 6.0.8, from the Finder, without MultiFinder, Easy Install on “Cible”.

| Memory | Contract A0, Payload 1.0 | System Resources (P2), absent, 24.9 KB script |
| --- | --- | --- |
| 1 MB | Payload 2.0 and Notes Installed | the nine resources installed; "L'installation a réussi" |
| 2 MB | same | same |

Installer 4.0.3 therefore works on a 1 MB Plus with our largest script. Question closed for this bench.

## Question 1: Several scripts

Test: The folder kit disk receives a second script ("Kit Script", contract A0) next to "Folder Kit Script". The Installer is launched from its icon, on SE/30 in 7.0.1.

- An alert appears: "Le programme Installation a détecté 2 scripts sur le disque "Folder Kit". Ouvrez le script d'installation désiré.", with "Quitter" and "Choisir" (capture).
- "Choisir" opens the standard opening dialog on this disk, which lists both scripts (capture).
- The chosen script then opens as usual.

This is what the guide describes. A double-click on a script opens it directly. MakeInstaller puts only one script per disk: the question only touches the user who gathers several. Question closed.

![When two scripts are present, the Installer asks which one to open.](../captures/22-deux-scripts.png)

*When two scripts are present, the Installer asks which one to open.*

![Opening dialog, after "Choisir".](../captures/22-choisir-un-script.png)

*Opening dialog, after "Choisir".*

## Question 8: where to install

### What's happening today

- At launch, the Installer offers the boot disk, then the SCSI 0 disk, then the others; “Lecteur” cycles through them (notes 09 and 14).
- It installs without difficulty in the active System.
  - **System resources:** the Installer works on a copy and needs space for a complete System file, then restarts; on the next boot, "Installer Cleanup" removes the old System (notes 16 and 17).
  - **Start disk:** under 7.5.3, it first quits other applications (note 17).
  - The risk of writing in the running system is therefore supported by the Installer itself.
- **Executed in emulation.** On a disk **without a System**, the Installer accepts an extension kit. It creates “Dossier Système” using its own language and puts all files directly inside, including extensions, as on System 6. This is just an ordinary folder. Extensions placed there will never load.

### Which scenarios are useful?

| Case | Example | Helpful? |
| --- | --- | --- |
| Whatever the disk | an application, documents | yes: current behaviour |
| The System Folder must exist | extensions, control panels, system resources | **yes** : without it, the Installer creates an unnecessary "Dossier Système" as noted above. System resources already require it (`tgtRequired`, note 16); files destined for special folders do not |
| Only the boot disk | a kit whose rules choose according to the machine that runs (`checkGestalt`: model, processor, card) | sometimes: installed elsewhere, it would be suitable for the machine of the moment, not for the one that will start this disk. Mamba's rules choose according to the system of the target, not according to the machine: not applicable for this kit |
| Never the boot disk | a component that the Installer does not know how to replace while in use | Rarely with Installer 4: it can replace open files and the active System. The need came from Installer 3.x, which could not update the active System |
| The Installer must run from its own disk | Apple System 6 updates: Start on "Installation" disk, then install on hard disk | not for us: we need a bootable distribution disk, which MakeInstaller does not. Interest was a clean start, without extension |
| Not on a diskette | a kit too large, or reserved for hard drives | possible, by `checkTgtVolSize`, and without code; free space is already verified by the Installer |

### Decision

The user chose automatic detection of packages requiring a System. This adds no kit key. The script does not implement the narrower policies of requiring or excluding the startup disk, requiring the Installer to run from its own disk or excluding floppies.

A package needs a system on the target when one of its files is installed outside the root (`folder` other than `target-disk`), or when it has resources for the system. The decision is taken package by package: a root application is still installed on a data drive. InstallerScript writes:
- in the global framework 765, the fact `kTargetSystem`, already used by `min-system` (note 21): the target has a System file, read by `checkFileRsrcForkExists` on `special-macs:System`;
- in Easy Install, at the top of each package concerned, the "no `kTargetSystem`" rule, with the "<paquet> goes in the System Folder, which the target disk lacks: <paquet> is left out." message;
- in Custom Install, the `kTargetSystem` condition before adding the package to the list.

As with up-to-date files and files without versions, `addUserDescription` displays the message. The “Installer” button remains available for other packages. Resource atoms already had `tgtRequired`, which stopped installation later with an alert. The new rule excludes those packages on the selection screen.

`tests/check-script.py` checks the fact and rules, on the file kit (Notes, in the control panels) and on the resource kit. `ctest`: 5 tests out of 5 successful.

Executed in emulation, SE/30 in System 7.0.1, from the Finder:

| Kit, target | Screen | Target after |
| --- | --- | --- |
| "Mixed Kit" (Payload to root, an extension), disk without System | "Payload 2.0" and "Extension goes in the System Folder, which the target disk lacks: Extension is left out." (capture) | Payload alone, no "Dossier Système" |
| same kit, Custom Install | Payload alone in the list | Payload alone |
| same kit, target in System 7.0.1 | « Payload 2.0 », « An extension » | Payload, and extension in Extensions |
| Note 17 folder kit, System-free disk | message alone; "Installer" does nothing | Nothing written |

![On a disk without a System, the Installer skips the extension package and installs the other package.](../captures/22-sans-system.png)

*On a disk without a System, the Installer skips the extension package and installs the other package.*

## Limitations

- Installer 4.0: one run per case, on SE/30 in 7.0.1 especially; one case on Plus. Other versions 4.x (4.0.1, 4.0.2) have not been tested: the corpus does not have them.
- Memory: Plus in 6.0.8 only, without MultiFinder; no 1 MB trial on System 7, or hardware.
- Question 7: One run under 6.0.7; the language of Finder in this image has not been reread.
- Question 8: Only the System Folder rule is made; it is tested under 7.0.1 only. Restricted cases remain a study.

## Revisions

| Date | Revision |
| --- | --- |
| 1 November 2026 | Initial draft. |
| 1 November 2026 | Question 8: System Folder user selected rule, made and tested; no `destination` key. |
| 3 November 2026 | Title: the subject matter of the note rather than "Questions ouvertes". |
