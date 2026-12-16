# 04 · Scripts, source files and versions

[Français](../04-script-sources-et-versions.md) · [All notes](README.md)

Status: found in the documentation ("Installer 3.4 Scripting Guide"); items marked "To be checked" were not tested.

## The Installer is generic

The same application is used for all products: System 7.1, NSI and DaynaPORT use Installer 3.4, each with its own script. The script is a separate document, type and creator `bbkr` for 3.3 and 3.4, `kajr` for 4.x. Opening the script launches the Installer. The message provided by `invs` invites us to open "l'application Installer qui est dans le même dossier que ce document". On the DaynaPORT image, the Installer and "DaynaPORT Script" are side by side.

- **To be checked** : how the Installer launched alone chooses its script (document `bbkr` from the same folder, probably). Under Snow, a script placed in the System Folder next to the Installer is found ([Note 02](02-installer-versions.md)).
- The guide recommends running the Installer instead of the script, otherwise the Finder can open another copy of the Installer.
- The Installer refuses to install on the volume from which it was launched.

## Source files

Each source specification (`infs`) gives a complete path that starts with the name of the disk, e.g. `Network Software Installer:AppleTalk Files:AppleTalk`. When the Installer needs a disk, it looks in order:

1. on its own disk, removing the name of the disk from the path (backup copies may have another name);
2. a folder bearing the name of the disk, at the same HFS level as the Installer;
3. a folder bearing the name of the disk, at the root of the volume of the Installer;
4. If the file is still missing, the Installer requests the floppy disk.

Files assigned to the same disk must be kept together. The Installer’s disk is always read first, and its contents are checked before deletion or copying. The `indo` resource sets the order in which the Installer requests disks.

**Date of creation.** If the date field of a source `infs` is nonzero, the file’s creation date must match it exactly. The same field is used to compare `leaveAloneIfNewer` in 3.x format: a date of 0 removes protection against the replacement of a newer file ([note 07](07-first-installations.md)). A generator must write the actual date of the copied file on the image, as ScriptCheck did (value 1 in the field).

**Name of the source disk.** Executed in emulation: a source path whose disk name differs from the volume of the Installer is not searched at the root of this volume; the Installer requests the disk. The disk name must be that of the volume of the image, or that of a folder placed next to the Installer ([note 07](07-first-installations.md)).

## Target files and special folders

The target path is relative to the target disk: `:fichier` for root, `special-macs:…` for System Folder. Special folders defined: `macs` (System Folder), `prnt`, `strt`, `amnu`, `extn`, `pref`, `ctrl`, `font` (7.1). Installer creates missing folders. According to the guide to Installer 3.4, in the absence of an `fld#` resource in the script, it maps all special folders to the System Folder, which is suitable for System 6. Installer 4.0.3 takes the names in the target System, and only returns to the System Folder for a target prior to System 7 ([note 17](17-special-folders.md)).

## Presence, absence and versions

| Need | Mechanism |
| --- | --- |
| Component present or absent | clauses `checkFileDataForkExists`, `checkFileRsrcForkExists`, `checkFileContainsRsrcByID`; flags `keepExisting` (do not touch an existing file) and `copyIfUpdate` (only if it exists) |
| Do not overwrite a newer version | `checkFileVersion` clause (reads the `vers` resource; false if missing); `leaveAloneIfNewer` flag: Easy Install file is not copied, Custom Install "Newer, Older or Cancel" dialog is displayed |
| Version of the System | `checkFileVersion` on the System file specification; guide gives example of 6.0.5 or more recent |
| Removal of a former component | `deleteWhenInstalling` flag without `copy` (NSI deletes old "ADSP" file) |

- In format 3.x, `leaveAloneIfNewer` compares creation dates. See `useSrcCrDateToCompare` in the 4.0.3 Technical Guide and the emulation tests with 3.4.3 and 4.0.3 in [note 07](07-first-installations.md). Format 4 also supports comparison using resource `vers` 1 (`useVersProcToCompare`).
- Installed file names depend on the language of the System: NSI tests the Network control panel version under 22 names (`special-ctrl:Réseau`, `Netzwerk`, `Netwerk`...).
- The Technical Guide 4.0.3 also describes version comparison functions (`invc`).

## Revisions

| Date | Revision |
| --- | --- |
| 30 October 2026 | Initial draft. |
| 31 October 2026 | Date of `infs`: 0 removes protection; `leaveAloneIfNewer` criterion established; source disk name; localized names. |
| 1 November 2026 | Special folders: the `fld#`-free rule is that of Installer 3.4; reference to Note 17 for Installer 4.0.3. |
