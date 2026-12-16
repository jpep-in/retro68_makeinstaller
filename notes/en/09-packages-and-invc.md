# 09 · Parent packages, shared atoms, version dialogs and `invc`

[Français](../09-paquets-dialogue-et-invc.md) · [All notes](README.md)

Test setup: Snow v1.5.0 via `snow-runner` from the Mamba repository (`6c3ac65` revision); 4 MB Macintosh Plus, ROM `4D1F8172`, English System 6.0.8 ("System 6.0.8" volume) for most tests; System 6.0.7 on Plus, System 6.0.8 and 7.0.1 on SE/30 for a few; French Installer 4.0.3 (System 7.5) of the corpus; Retro68 GCC 12.2.0 for 68000 code. Status: executed on the host and in emulation; no hardware tests were run. Date: 31 October 2026. Step A2 of [ROADMAP.md](../../ROADMAP.md).

## Purpose

Check the points of the protection contract that [Note 08](08-format-4.md) left open:

- a parent package that includes an older component and a newer component than the target;
- an atom shared by a masked package and a visible package;
- a removal related to a component that the Installer retains;
- the "Newer, Older or Cancel" dialog in Custom Install and its three answers;
- a real `invc` and its behavior when the target version is unreadable;
- a rule function (`checkRuleFunction`) that removes the package in this case.

## Method

[prototypes/install-test/mkkit-a2.py](../../prototypes/install-test/mkkit-a2.py) builds each case: source files, `kajr` script, 800 KB target disk "Cible" that already contains some files. The source files are in version 2.0 and created on January 1, 1995. File atoms carry the combination of flags of the System 7.5 script without compression, `deleteWhenRemoving deleteWhenInstalling copy useVersProcToCompare leaveAloneIfNewer rsrcFork dataFork` (`$E093`); the deletion atom carries `deleteWhenRemoving deleteWhenInstalling rsrcFork dataFork` without `copy` (`$C003`), as the 112 deletion atoms of this script.

[prototypes/install-test/version-functions.c](../../prototypes/install-test/version-functions.c) contains two test functions, linked by Retro68 in flat code resources (`--mac-flat`) of type `infn`, the type of examples of the SDK 4.0.3 :

- `target_version`, the `invc` function: it reads the target version in its `'Mvrs'` 128 resource and returns `$FFFFFFFF` if it does not find it;
- `payload_unreadable`, the rule function: it returns true if the target "Payload" file exists without a readable `'Mvrs'` resource.

The code does not use any global variable or literal in memory: Retro68 generates a PC-relative entry trampoline, and the disassembly shows no absolute address. The Installer calls these functions using GCC’s 68000 C calling convention (argument on the stack, result in D0).

Trials of the parent package, shared atom and i1 to i3 cases were launched by `run-cases.sh` through Mamba’s `scripts/snow-bench.sh` (exit code 2 each time, expected timeout). Under System 7, this test harness places the script in the Extensions folder, where the Installer does not look for it. The other tests therefore go through the project's own [snow-install.sh](../../prototypes/install-test/snow-install.sh), copying the image of the System, replacing the Finder with the Installer, placing the script beside it in the System Folder, copying the source files to the root and attaching the target to SCSI 1; the only Mamba binary it uses is `snow-runner` (exit code 0, timeout). `run-cases.sh` now passes through this launcher. Standard command, from the project folder:

```bash
KIT_WORK=<dossier> MKKIT=mkkit-a2.py READ="Alpha Beta Obsolete" bash prototypes/install-test/run-cases.sh \
    "<Installer 4.0.3.bin>" e "p parent"
```

`SYSTEM` (partitioned image), `MODEL=SE30` and `CLICKS` choose the System, the machine and clicks. Images: System 6.0.7 and 7.0.1 of Mamba’s test matrix (volume "Macintosh HD", hence `SRC_VOLUME="Macintosh HD"` when building each test case); SE/30 with Snow’s default memory allocation, ROM `97221136` and video ROM of Mamba’s test matrix.

## Results

### Parent package

`p`: the "Kit" package includes "Alpha" subpackages (Alpha copy and Obsolete removal) and "Beta" (Beta copy), all `showsOnCustom`. The target contains Alpha 3.0 (newer than the source), Beta 1.0 (older) and Obsolete. In Custom Install, framework 766 adds "Kit" and adds "Alpha" only if Alpha is out of date (`checkFileVersion`).

| Test | Clicks | Alpha (3.0 on target) | Beta (1.0) | Obsolete |
| --- | --- | --- | --- | --- |
| Easy Install | « Installer » | retained, without message | replaced by 2.0 | **deleted** |
| Custom Install, "Plus récent" | « Kit », « Installer », « Plus récent » | retained | replaced by 2.0 | **deleted** |
| Custom Install, "Plus ancien" | « Kit », « Installer », « Plus ancien » | **replaced by 2.0** | replaced by 2.0 | deleted |
| Custom Install, "Annuler" | « Kit », « Installer », « Annuler » | retained | retained (1.0) | retained |

Custom Install initially shows only “Kit”, collapsed. Expanding it reveals “Alpha” and “Beta” with checkboxes. The rule that identifies Alpha as up to date keeps it off the top level, but the Installer still lists it under its parent, as described in the Technical Guide (line 1671).

!["Kit" package unfolded: "Alpha" appears despite the rule that judges it up to date.](../captures/09-kit-deplie.png)

*"Kit" package unfolded: "Alpha" appears despite the rule that judges it up to date.*

After "Installer", the Installer displays a dialog before writing. It names the file and disk, says the present version is more recent, and offers three buttons: "Plus récent" keeps the file, "Plus ancien" replaces it, "Annuler" leaves the disk intact. "Annuler" is the default button.

![Dialog "Plus récent, Plus ancien, Annuler", displayed before writing.](../captures/09-dialogue-plus-recent.png)

*Dialog "Plus récent, Plus ancien, Annuler", displayed before writing.*

After replacement, Beta still has the old file’s creation and modification dates (2000), as in notes 07 and 08. Successful runs ended with “L'installation a réussi”. After “Annuler”, the Installer reported a cancellation and an unchanged disk. Reading the disk back confirmed this.

### Shared atom

`s` case: same files. The "Alpha" package (Alpha copy and Obsolete removal) and the "Ensemble" package (Alpha and Beta copy) share the Alpha atom. The 766 framework adds "Ensemble" and only adds "Alpha" if Alpha is out of date.

The custom list shows only "Ensemble": the "Alpha" package is hidden. After "Ensemble" and then "Installer", the same dialog appears for Alpha, reached by the shared atom. With "Plus récent": Alpha retained (3.0), Beta replaced by 2.0, Obsolete preserved, since no selected package removes it.

### `invc` and rule function

Case `i`: "Payload" (source version 2.0) is compared by `invc` 128, which refers to the `infn` 128 code resource; "Notes", without version, is still installed. The `vers` 1 resource of the target says the opposite of its `'Mvrs'` 128 resource, so that the result shows which resource the Installer read. Easy Install.

| Case | Target `vers` 1 | Target `'Mvrs'` 128 | Value given by `invc` | If `vers` decides | Observed |
| --- | --- | --- | --- | --- | --- |
| i1 | 3.0 | 1.0 | `$01008000` | retained | **replaced** |
| i2 | 1.0 | 3.0 | `$03008000` | replaced | **retained** |
| i3 | 1.0 | absent | `$FFFFFFFF` (error) | replaced | **retained** |

Notes is installed in all three cases, and no alerts appear.

With `--rule`, Easy Install framework starts with the 1100 rule: `checkRuleFunction` calls `inrf` 129 (code resource `infn` 129); if it returns true, the rule displays a message and only adds "Notes". Otherwise, the 1000 rule adds "Payload" and "Notes".

| Case | Target | Comparison of the atom | Easy Install screen | Observed |
| --- | --- | --- | --- | --- |
| i4 | `vers` 1.0, without `'Mvrs'` | `invc` 128 | "Payload: version unreadable, left as it is." (capture below) | Payload retained, Notes installed |
| i5 | `vers` 1.0, without `'Mvrs'` | `vers` 1 (without `invc`), which would treat the target as older | same message | **Payload retained**, Notes installed |

![Case i4: message of the rule function in the Easy Install screen.](../captures/09-regle-version-illisible.png)

*Case i4: message of the rule function in the Easy Install screen.*

The i5 case isolates the rule: without it, the atom would have replaced the target, as in the case v3 of note 08.

### Target `infs`

`q3` case: the "Payload" atom designates an `infs` of `:Payload` path and date 0 as the 4.0 script of the 3.0 update instead of an `intf`. Easy Install, target created in 2000.

| Case | Existing target | Observed |
| --- | --- | --- |
| q3a | none | installed, `vers` 2.0 |
| q3b | `vers` 3.0 | retained |
| q3c | `vers` 1.0 | replaced by 2.0, despite its more recent date |

Installer 4.0.3 accepts a target `infs` and compares the version in the same way as with an `intf`.

### Reinstallation on this and other Macintosh models and System versions

These tests go through the project-specific launcher ([snow-install.sh](../../prototypes/install-test/snow-install.sh), see "Method"). Easy Install of the `p` case, unless indicated.

| Test | Machine, System | Observed |
| --- | --- | --- |
| Reinstallation (target: disk left by the first Easy Install) | Plus, 6.0.8 | successful without warning; Alpha 3.0 retained, Beta 2.0 in place (at equal versions the atom writes an identical file, see note 08, case v4), the removal atom of an already absent Obsolete causes no error |
| Easy Install | SE/30, 6.0.8 | identical to Plus |
| Easy Install | Plus, 6.0.7 | same result on Alpha, Beta and Obsolete; but the Installer created “Dossier Système” on the target and left an “Installer Temp” folder inside, with the old Beta and Obsolete (see below) |
| Easy Install | SE/30, 7.0.1 | the Installer offers the "Macintosh HD" boot disk as a destination, not "Cible"; "Installer" gives an alert: the "Alpha" source file of this disk would be overwritten, the installation cannot continue (capture below). Nothing is written. |
| Easy Install, "Lecteur" to choose "Cible" | SE/30, 7.0.1 | identical to Plus in 6.0.8; no "Installer Temp" remaining |
| Cases i1 and i3 (`invc`), "Lecteur" | SE/30, 7.0.1 | i1 replaced, i3 retained, Notes installed: as on the Plus |

![System 7.0.1: Conflict alert, source file would be overwritten.](../captures/09-conflit-disque-source.png)

*System 7.0.1: Conflict alert, source file would be overwritten.*

On System 6 the Installer selects “Cible” immediately. On 7.0.1 it offers the startup disk. In this setup the Installer replaces the Finder, so quitting shuts down the Macintosh on 7.0.1 and relaunches the Installer on 6.0.7 with MultiFinder.

### "Installer Temp" folder

Installer 4.0.3 does not remove directly the files it replaces or erases: it moves them into an "Installer Temp" folder, whose name starts with a space, placed in a "Dossier Système" folder that it creates on the target if it does not have one. The name of this folder comes from French Installer even under the English System 6.0.8.

| Test | Status of target at end |
| --- | --- |
| Plus, 6.0.8, stop on success dialogue, without "Quitter" | "Dossier Système: Installer Temp" contains the old Beta and Obsolete |
| Plus, 6.0.8, « Quitter » | both folders gone |
| Plus, 6.0.7 with MultiFinder, "Quitter", then 100 s waiting | folders still present; MultiFinder restarted the Installer |
| SE/30, 7.0.1, « Quitter » | both folders gone |

Cleanup normally runs when the Installer quits. Under 6.0.7, it did not take place on this bench; the test does not say if this is the case when the Installer is launched from the Finder.

## Lessons learned

- **Executed in emulation.** In Easy Install, `leaveAloneIfNewer` with version comparison keeps a newer file without a message, regardless of the path that leads to the atom: parent package, shared atom. Apple's flag combination, which adds `deleteWhenInstalling` to `copy`, does not remove the newer target.
- **Executed in emulation.** A deletion runs even when the Installer retains the component to which it is linked: Obsolete disappears while Alpha remains in 3.0. A deletion related to the update of a component must therefore belong to a package that the rules only add if the component will actually be replaced.
- **Executed in emulation.** In Custom Install, masking a package does not hide its atoms: a subpackage `showsOnCustom` appears under its parent despite the rule, and a shared atom is reached by the other package. In both cases, the Installer asks the question before writing; "Annuler" is the default choice and leaves the disk intact, but "Plus ancien" downgrades the file.
- **Executed in emulation.** An `invc` linked by Retro68 in the `infn` flat resource is called by Installer 4.0.3 on Plus (System 6.0.8) and on SE/30 (System 7.0.1); the comparison uses its return value in place of the target’s `vers` 1 resource. The Installer compares versions as unsigned integers: `$FFFFFFFF` in the event of an error retains the target, unlike the 0 requested by the Technical Guide.
- **Executed in emulation.** An `infn` rule function called by `checkRuleFunction` can remove a package and display a message in the Easy Install screen; it protects the target even when the atom alone would have replaced it (case i5).
- **Executed in emulation.** A target `infs` behaves like an `intf` under Installer 4.0.3 (question 3 of the plan).
- **Executed in emulation.** Reinstalling to an already up-to-date target does not cause any errors; a removal whose target is missing is ignored.
- **Executed in emulation.** On System 7.0.1, the Installer offers the boot disk and refuses to install a file that would also be its source.
- **Executed in emulation.** The replaced or deleted files pass through "Installer Temp", in a "Dossier Système" created on the target as needed, until the Installer quits.

## Limitations

- Screenshots and clicks come from fixed moments; each result has been checked by rereading the target disk, but an unexpected intermediate screen could go unnoticed between two screenshots.
- No System resource, no `inra`, no restart (`forceRestart` is only valid if the active System is on target): Step A7.
- The leftover "Installer Temp" folder under 6.0.7 was seen only with the Installer instead of the Finder; no test from the Finder, or on hardware.
- Memory: the 4 MB Plus; the SE/30 with Snow’s default memory allocation. System 7.1 not tested (no image), or 6.0.7 on SE/30.
- `invs` missing from all scripts; `useSrcCrDateToCompare` mode in format 4 not tested.

## Revisions

| Date | Revision |
| --- | --- |
| 31 October 2026 | Initial draft. |
| 1 November 2026 | The System 6.0.7 and 7.0.1 images from Mamba were previously described as French. Both System files have region code 0 (United States) in `vers` 1. The 7.0.1 Finder has English menus ([note 17](17-special-folders.md)). Only the Installer is French. The 6.0.7 Finder was not rechecked. |
| 1 November 2026 | "Installer Temp" under 6.0.7: the folder was gone after launching from the Finder and inspecting the disk after shutdown. The earlier result was specific to the test setup ([note 22](22-installer-4-memory-and-targets.md)). |
