# 18 · Format 4 script resource inventory

[Français](../18-inventaire-du-format-4.md) · [All notes](README.md)

Sources: `InstallerTypes.r` 4.0.3 and "Installer 4.0.3 Technical Guide", SDK 4.0.3 ([Note 01](01-references.md)); scripts written by InstallerScript at `0b780dd` revision for three test kits (contract A0, System resources, special folders). Bench for the splash screen: Snow v1.5.0, SE/30, System 7.0.1, French Installer 4.0.3, as in [note 17](17-special-folders.md). Status: found in the sources, executed on the host; the splash screen was observed in emulation. Date: 1 November 2026.

## Purpose

Identify all that a script in Installer 4.0.3 can contain: the 25 types that `InstallerTypes.r` 4.0.3 describes, the resources that the guide describes without a template (`incd`, splash and help PICT resources, `infn` code), and the 29 rule clauses. For each: its role, what InstallerScript writes, and the YAML key that produces it. The goal is to choose what it would be worth adding.

The roles are summarized according to the guide. What InstallerScript writes has been noted in the `.r` files it produces (option `--rez`) for the three test kits: 10 resource types out of 25, and 11 clauses out of 29.

## What InstallerScript writes, key by key

| Kit key | Written resources |
| --- | --- |
| `name` | name of the distribution disk, where each `infs` designates its source (`<nom>:<fichier>`); the title of the Installer window is the name of the script file, given by `-o` or `SCRIPT` of `add_installer()` |
| `packages[]` | one `inpk` per package; its rules in `inrl` (`addPackages` for Easy Install, `addCustomItems` for Custom Install) |
| `bundles[]`, `easy-install` | one visible `inpk` per bundle with its packages’ atoms and an information window. Bundle `addCustomItems` rules run first. Easy Install can be limited to one bundle ([note 24](24-bundles.md)) |
| `packages[].name` | name of the `inpk`, displayed in the Custom Install list |
| `packages[].description` | `addUserDescription` clause: text of Easy Install frame; otherwise, the package name |
| `packages[].restart` | `inpk` reboot flag; set also for a package that has `resources` |
| `packages[].files[]` | `infa` (copy, compared by `vers` resource 1), `intf` (target) and `infs` (source); `checkFileVersion`, `checkFileRsrcForkExists`, `checkFileContainsRsrcByID`, `checkFileDataForkExists` clauses. For a desk accessory, two packages, one `infa` and one `inra` by name compared by an `invc`, a rule function ([note 23](23-desk-accessories.md)) |
| `files[].folder`, `files[].path` | `intf` path: `:` for root, `special-xxxx` for a special folder inside the System Folder, then `path` |
| `packages[].remove[]` | an `infa` deletion and its `intf` |
| `packages[].resources[]` | an `inra` format 1, its `infs`; an `invc` and an `inrf` rule function for `checkRuleFunction`, with their `infn` code ([Note 16](16-system-resources.md)) |
| `min-system` | from [note 21](21-minimum-system-version.md): the `intf` of the target system, two facts of framework 765 (`checkFileVersion`) and `reportVolError` in standard and custom installations |
| none | `infr` 765, 1 and 766 and all `inrl`: the contract rules, derived from the kit |

## Inventory by category

“Yes” indicates that InstallerScript generates the resource. “No” indicates that no kit key generates it.

### Presentation and dialogue

| Resource | Role | InstallerScript |
| --- | --- | --- |
| PICT named "Splash Screen", ID greater than 1024 | splash screen shown at launch, with an OK button; 220 × 433 pixels at most; text must be drawn in the image | yes since [note 19](19-splash-screen.md) : `splash.black-and-white` |
| PICT named "Color Splash Screen" | color version of the splash screen, used from 16 colors or gray levels | yes since note 19: `splash.color` |
| `inpr` 300 | preferences: choice of a disk ("Lecteur") or folder ("Choisir un dossier"); system disk change; size selected in Custom Install; initialization function that recommends target disk, folder and system disk; clean installation; AppleShare volumes; help pages; name of the proposed folder | no: the Installer takes its own `inpr` 305 |
| Help page PICT | "Aide" button pages: a graphical part and a text part, each in black and white and 8 bits, listed in the `inpr` | No: both pages of the Installer |
| `icmt` | package comment, old format: date, version, icon and text, shown for the item selected in Custom Install | no (type is in our Rez types); `inpc` replaces it |
| `inpc` | package comment, new format: date, version, memory required, icon, and a description `TEXT` resource | yes since [note 20](20-package-information.md) : `packages[].about` |

The French Installer 4.0.3 file contains `inpr` 305. It allows disk selection and changes to the system disk, displays the size of the selection, specifies no initialisation function, lists two help pages (PICT 301 and 311, 302 and 312) and suggests the “Applications” folder.

### Rules

| Resource | Role | InstallerScript |
| --- | --- | --- |
| `infr` | framework: ordered list of rules, evaluated all (`pickAll`) or up to the first true (`pickFirst`); 765 global, 1 for Easy Install, 766 for Custom Install | Yes, the three |
| `inrl` | rule: a series of clauses, conditions and actions; the rule stops at the first false clause | Yes, 11 clauses (table below) |

### Packages

| Resource | Role | InstallerScript |
| --- | --- | --- |
| `inpk` | package: name, presence in custom list, restart, possible deletion, size, comment (`icmt` or `inpc`), list of atoms and subpackages | Yes, without comment or sub-package |

### Atoms: what is copied or deleted

| Resource | Role | InstallerScript |
| --- | --- | --- |
| `infa` | file: copy or delete; comparison by date, by `vers` or by `invc` function; source distributed over multiple disks; decompression by `inex` extension; custom folder icon | yes: copy compared by `vers` 1, deletion |
| `inra` | resource in a file: copy or delete, by ID or name; comparison by `invc` function | yes, format 1 |
| `inr#` | compact list of resource atoms of the same type and ID in the source and target, without search by name or distributed source | No; `resources[]` covers the need |
| `inff` | font: copy of font families (FOND and sizes), placed in the System before 7.1 and in the Fonts folder from 7.1 onwards | No; `folder: fonts` is refused |
| `inrm` | ResMerge: copy all resources from one file to another, without comparison | No |
| `infm` | folder: copy a whole folder, or create an empty folder, without version comparison | no; `path` creates intermediate folders |
| `inaa` | action: code called before or after installation or removal | No |
| `inat` | audit: writes after installation a record (`audt` resource) to a target file, which a subsequent installation rereads by the audit clauses | No |
| `inbb` | boot blocks: write the volume’s boot blocks from a `boot` resource, or change one of their parameters (names of the System and Finder, heap sizes...) | No |

### File specifications

| Resource | Role | InstallerScript |
| --- | --- | --- |
| `intf` | target file: path from root, or `special-xxxx`, or `folder-user` (user-selected folder); Finder flags and dates to set; `insp` search procedure | yes: root and `special-xxxx` |
| `infs` | source file: `<disque>:<fichier>`, type, creator, creation date; multiple source disks | yes |

### Code provided by script

| Resource | Role | InstallerScript |
| --- | --- | --- |
| `infn` (or another type, at the choice of script) | code resource identified by the resources below | yes, [functions](../../functions/) functions |
| `invc` | `infa` or `inra` Atom Version Comparison Function | yes, for `inra`, and for `infa` of a desk accessory |
| `inrf` | rule function, called by the `checkRuleFunction` clause with a `refCon` | Yes, `checkResource` and `checkDeskAccessory` |
| `insp` | target file search procedure, wherever it is on disk | No |
| `inex` | extension of atom: replaces or completes the copy, especially to decompress | No |
| `inah` | action manager: code called by the debugging version of the Installer (replaced files, rule result, failure) | No |
| initialization function, designated by the `inpr` | recommends target disk, folder and system disk, before rules | No |

### Resources of the script itself

| Resource | Role | InstallerScript |
| --- | --- | --- |
| `invs` | version of the Installer required: otherwise an alert requires the correct version; Installer 4.0.3 opens a lower version script, after a warning | No |
| `insz` (ID 1) | Subheap size where Installer loads script; recommended beyond 10 KB; ScriptCheck calculates it | No: ScriptCheck formula not found ([note 21](21-minimum-system-version.md)) |
| `incd` | script creation date, to find the sources when the disk was copied to an AppleShare server; ScriptCheck adds it | No |
| `indo` | order in which source disks are requested | no ; a kit fits on one disk |

The scripts produced for the tests weigh 1,726 bytes (contract A0, two files), 4,962 bytes (eight files) and 24,864 bytes (system resources, six packages and 146 rules): the last exceeds the threshold of `insz`.

## Rule clauses

A condition clause returns true or false. An action clause updates the display or lists and always returns true.

| No | Clause | Role | InstallerScript |
| --- | --- | --- | --- |
| -2 | `alwaysFalse` | condition always false | No |
| -1 | `alwaysTrue` | condition always true | No |
| 1 | `checkGestalt` | Gestalt selector value: active system version, machine, processor... | No |
| 2 | `checkMinMemory` | minimum physical memory, in MB | No |
| 3 | `checkFileDataForkExists` | the file has a data fork | yes |
| 4 | `checkFileRsrcForkExists` | the file has a resource fork; guard against creating an empty fork ([Note 10](10-protection-rules.md)) | yes |
| 5 | `checkFileContainsRsrcByID` | the file contains one resource, by type and ID | yes |
| 6 | `checkFileContainsRsrcByName` | the file contains one resource, by type and name | No |
| 7 | `checkFileVersion` | version of the file, read in its `vers` 1 | yes |
| 8 | `checkFileCountryCode` | `vers` region code of a file: distinguishes localized versions | No |
| 9 | `checkTgtVolSize` | Target volume size: diskette, HD diskette, hard disk | No |
| 10 | `checkUserFunction` | rule function of the old format | No |
| 11 | `checkAllAssertions` | all the assertions in the list are set | No |
| 12 | `checkAnyAssertion` | at least one is set | yes |
| 13 | `checkMoreThanOneAssertion` | more than one is set | No |
| 14 | `addUserDescription` | adds text to Easy Install frame | yes |
| 15 | `addPackages` | add packages to Easy Install | yes |
| 16 | `addAssertion` | set assertions | yes |
| 17 | `reportVolError` | error message on the target volume (no System, too small disk...): warning icon, grey "Installer" button, "Lecteur" remains possible | yes, for `min-system` |
| 18 | `reportSysError` | error message on the active machine or system: hardware not supported, fatal error | No |
| 19 | `addAuditRec` | add an audit record to write | No |
| 20 | `checkAuditRec` | an audit record has a given value | No |
| 21 | `checkAnyAuditRec` | its value is in a list | No |
| 22 | `addCustomItems` | add packages to the Custom Install list | yes |
| 23 | `checkAllNonAssertions` | none of the listed assertions are set | No |
| 24 | `checkAnyNonAssertion` | at least one is unset | yes |
| 25 | `clearAssertions` | clear assertions | No |
| 26 | `checkRuleFunction` | calls an `inrf` rule function | yes |
| 27 | `checkGestaltAttributes` | bits of a Gestalt selector | No |

## Splash screen

**Update.** A kit can now supply a splash screen ([note 19](19-splash-screen.md)). Without one, the French Installer has no PICT named “Splash Screen” and InstallerScript generates none. In emulation on an SE/30 running System 7.0.1, screenshots taken once per second after double-clicking the Installer on the kit disk showed the Finder at 54 s and “Installation standard” at 55 s. A splash screen would have waited for a click on OK, so it could not have appeared and disappeared between screenshots.

To have one, simply put in the script a PICT named "Splash Screen" ID greater than 1024, and if necessary its color version. The Installer displays the picture with an OK button, calls the optional initialisation function and evaluates the rules. The guide does not contain any separate text: any text should be drawn in the image, preferably in bitmap, as only the Geneva 9 and 12 fonts, Chicago 12 and Monaco 9 are sure to be present.

A kit already controls the Easy Install text (`description`, by `addUserDescription`) and the names of the custom list. Other visible texts are:
- InstallerScript messages ("… is up to date.", unreadable version, taken ID), which it writes by the same clause;
- help pages (PICT listed by the `inpr`);
- package comments (`icmt`, `inpc`).

## Further work

Nothing has been decided:

| Need | Resources | Kit key possible |
| --- | --- | --- |
| ~~Splash screen~~ | PICT "Splash Screen" and "Color Splash Screen" | implemented via `splash` ([note 19](19-splash-screen.md)) |
| ~~Package information in Custom Install~~ | `inpc` and its `TEXT` | implemented via `packages[].about` ([note 20](20-package-information.md)) |
| ~~Minimum System version~~ (question 9 of [PLAN.md](../../PLAN.md)) | `checkGestalt` on `sysv` and `reportSysError` for the active System, or `checkFileVersion` on `special-macs:System` and `reportVolError` for the target | implemented via `min-system` on the target System ([note 21](21-minimum-system-version.md)) |
| minimum memory | `checkMinMemory` and `reportSysError` | `min-memory` |
| Recommended destination (question 8 of [PLAN.md](../../PLAN.md)) | `inpr` 300 and initialization function | to be studied |
| application in a folder chosen by the user | `inpr` 300 in folder mode, `intf` in `folder-user` | `folder: application`, already in the schema |
| fonts | `inff`, `special-font` | `folder: fonts`, already in the schema |
| own help pages | PICT and `inpr` 300 | `help` |
| scripts over 10 KB | `insz` | none; formula not found ([note 21](21-minimum-system-version.md)) |
| Control of the version of the Installer | `invs` | none |

## Limitations

- The roles come from the guide; only those that InstallerScript writes have been tried (notes 08 to 17). The splash screen, `inpr`, package comments and unused clauses have not been tried.
- The inventory follows `InstallerTypes.r` 4.0.3 and the 4.0.3 guide; the resources specific to Apple scripts that the guide does not describe (`CCRD`, `SGBL`... [Note 03](03-script-format-and-codec.md)) are not included.
- The inventory of generated resources is based on three kits covering all InstallerScript keys except `restart`, `remove` and `min-system`. For those three the table follows the InstallerScript source.

## Revisions

| Date | Revision |
| --- | --- |
| 1 November 2026 | Initial draft. |
| 1 November 2026 | Supported splash screen (note 19). |
| 1 November 2026 | Package information vian `inpc` (note 20). |
| 1 November 2026 | `min-system` verified by `checkFileVersion` and `reportVolError`; `insz` studied, unwritten (note 21). |
| 2 November 2026 | Desk accessories: `invc` of an `infa`, `inra` by name, `checkDeskAccessory` (note 23). |
| 2 November 2026 | Package sets (note 24). |
| 2 November 2026 | Required file and file that discards a package (note 25). |
