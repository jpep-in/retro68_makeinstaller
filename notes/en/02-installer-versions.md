# 02 · Installer versions and Installer 4 on System 6

[Français](../02-historique-versions-installer.md) · [All notes](README.md)

Evidence comes from `vers` resources on French CDs and floppies, Apple documentation and tests of Installer 4 on System 6 in emulation.

## Purpose

Choose an Installer version for MakeInstaller to target by tracing how script formats changed and which System releases shipped each version.

## Method

The survey covered the French “Systèmes 1.0->7.6.1” CD, NSI 1.4.5, DaynaPORT 7.5.3, the System 7.1.1 Pro floppies and System Update 3.0. It identified `APPL` files with creator codes `bbkr`, `bjbc`, `cfbj` or `kajr` and documents with the corresponding file types, then read resource `vers` 1.

## Versions noted

| Installer | Type and creator of scripts | Comes with | Format of the script |
| --- | --- | --- | --- |
| 3.0.1 | `cfbj` | System 6.0.7 | Easy Install uses default maps (`indm`), without rules |
| 3.1 | `cfbj` | not found | `infr` and `inrl` replace `indm` |
| 3.2 | `bjbc` | System 7.0 and 7.0.1 | rules; `invs`, `indo` |
| 3.3 | `bbkr` | not found | adds `inff` and `inaa` format 1 |
| 3.4 | `bbkr` | System 7.1, DaynaPORT 7.5.3 | same format as 3.3; recognizes 7.1 Fonts folder |
| 3.4.3 | `bbkr` | Network Software Installer 1.4.5 | same format |
| 3.4.4 | `bbkr` | 7.5.3, « Compatibilité DOS » | same format |
| 4.0 | `kajr` | 3.0 update of System 7.1 | new format; files stored in tomes |
| 4.0.3 | `kajr` | System 7.5, 7.5.1, 7.5.3, additions 7.6.1 | same format |
| 4.0.5 | `kajr` | update 7.5.5 | same format |
| 4.0.6 | `kajr` | Mac OS 7.6 and 7.6.1 | same format |

## Documented compatibility

- **Technical Note PT11** (Installer 3.2): 3.2 works from System 4.2; 3.0.1 and 3.1 used the `cfbj` Creator, which sometimes made the wrong version run; 3.2 is recommended for scripts valid under System 6.0.x and 7.0; redistribution required a license from Apple Software Licensing.
- **3.4 release notes.** Installer 3.4 reads 3.3 scripts. It fixes a 3.3 bug that replaced compressed resources with uncompressed ones, along with problems installing 7.1 from a pre-7.0 System and managing memory. Use ScriptCheck 3.4b2.
- **Read Me from NSI 1.4.5** The installer works on System 6.0.5 or later and on System 7, with Installer 3.4.3 it provides.
- **4.0.3 release notes.** Installer 4.0.3 offers to open a script even when its `invs` resource calls for an earlier Installer. Custom Install provides checkboxes for both parent and child packages. The notes give no minimum system requirements.

## Lessons learned

- The System 6.0.7 Installer 3.0.1 does not read `bjbc` or `bbkr` scripts and has no rules: it is not appropriate.
- The `bbkr` format (3.3 and 3.4.x) is the latest format documented by the 3.4 SDK and covered by the codec ([Note 03](03-script-format-and-codec.md)).
- Installer 4.0.x runs on System 6.0.8 and opens 3.4 scripts (section "Installer 4 under System 6").

## Installer 4 under System 6

This section incorporates the test originally documented in note 04 on 30 October 2026. Test setup: Snow v1.5.0 via `snow-runner` from the Mamba repository (revision `6c3ac65`), Macintosh Plus with 4 MB, ROM `4D1F8172` (Mac Plus v3), System 6.0.8 in English (test image `system608-mamba.img`, without Responder). Status: executed in emulation; no installation was launched; nothing was tested on hardware.

### Purpose

Determine whether Installer 4, whose Custom Install has checkboxes, works under System 6, and if it opens scripts in 3.4 format.

### Method

The `scripts/snow-bench.sh` script of Mamba copies a basic image, replaces the Finder with the given application and deposits the `MAMBA_EXTENSIONS` files in the System Folder. The Installer therefore starts instead of the Finder, with its script next to it. Clicks and captures are given in milliseconds of emulated time.

```bash
MAMBA_EXTENSIONS=<script.bin> MAMBA_SECONDS=75 scripts/snow-bench.sh <Installer.bin> \
    --click 406,296,40000 --drag 134,63,134,84,52000 --screenshot-at 70000
```

`--click 406,296` targets the "Continuer" button on the splash screen; `--drag 134,63,134,84` opens the "Installation standard" menu and selects the next entry, "Installation personnalisée". Applications and scripts come from the local corpus ([Note 01](01-references.md)). The files on an HFS+ volume have been converted to MacBinary by [prototypes/macbinary.py](../../prototypes/macbinary.py); a first trial failed because the version bytes at header offsets 122 and 123 were written after the CRC calculation, which the prototype corrects.

### Results

`snow-bench.sh` exit code: 2 in all cases (expected timeout when no marker is present).

| Installer | Script | Observed |
| --- | --- | --- |
| 3.4.3 (control) | NSI 1.4.5 (3.4) | "Welcome to the Network Software Installer" splash screen |
| 4.0 | update 3.0, 800 KB (4.0) | splash screen; main window: "Mise à jour système Macintosh 3.0 ne s'applique qu'aux versions 7.1, 7.1.1 et 7.1.2", "System 6.0.8" target disk, 180 KB free; Custom Install: checkbox list with one information button per package |
| 4.0.3 | System 7.5 (4.0.3) | "Bienvenue sur Système 7.5" splash screen |
| 4.0.3 | NSI 1.4.5 (3.4) | main window: "Click Install to place • AppleTalk version 58.1.4", "System 6.0.8" disk |

With 4.0.3 and the NSI script, three more launches did not go beyond the splash screen: the button stayed dimmed and the cursor remained a wristwatch, at 60, 100 and 105 s. The loading time of this 2,289-resource script varies from launch to launch under Snow.

In Mamba's NT-01 note, the 3.4 Installer of DaynaPORT had already installed the SCSI/Link driver and AppleTalk 58 on the same Plus in System 6.0.8, from a second SCSI disk.

### Lessons learned

- **Executed in emulation.** Installer 4.0 and 4.0.3 start on System 6.0.8 on a 68000 and evaluate the rules of their script (version of the System, target disk).
- **Executed in emulation.** Custom Install of Installer 4.0 features checkboxes.
- **Executed in emulation.** Installer 4.0.3 opens a 3.4 script (`bbkr`) and evaluates its rules.
- **Proposed.** A script in 3.4 format, delivered with Installer 4.0.3, would bring together a documented format and the check-box interface.

### Limitations

- Custom Install of a 3.4 script under Installer 4.0.3 was not captured.
- No installation has been launched; the behaviour of flags and rules during writing is not observed.
- System 6.0.7, the SE/30 and the actual hardware were not tested.

## Limitations

- 3.1 and 3.3 versions were not found on the available media.
- The survey covered French editions and the international release of 7.1.

## Revisions

| Date | Revision |
| --- | --- |
| 30 October 2026 | Initial draft. |
| 3 November 2026 | Former note 04, "Installer 4 under System 6", merged into it; notes renumbered. |
