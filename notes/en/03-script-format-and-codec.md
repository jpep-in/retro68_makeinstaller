# 03 · Version 3.x script format and codec

[Français](../03-format-scripts-3x-codec.md) · [All notes](README.md)

Status: Run on the host (macOS, Python 3). No script produced by the codec has yet been launched in the Installer.

## Purpose

Verify that the layouts described by the "Installer 3.4 Scripting Guide" and `InstallerTypes.r` correspond exactly to the actual scripts, before writing Rez definitions and tools that produce them.

## Sources

- "Installer 3.4 Scripting Guide", Apple, September 17, 1992, 62 pages ([Note 01](01-references.md)).
- `InstallerTypes.r` delivered with the SDK 3.4: this is the 3.3 version of the file ("PROJECT: Installer 3.3"). The 3.4 version notes indicate that the 3.3 and 3.4 scripts are identical (type and creator `bbkr`) and that the 3.3 documentation remains valid.
- Apple’s headers served as references. The codec contains no lines from them.

## Method

[prototypes/installer-script.py](../../prototypes/installer-script.py) reads the resource fork of a MacBinary file, decodes each resource of a documented type into named fields, reencodes it and compares bytes. A resource is declared unexplained if a byte remains after decoding, if a padding byte is not zero or if a variant key is unknown. Other types are retained as is.

```bash
python3 -I prototypes/installer-script.py roundtrip <scripts>/*.bin
python3 -I prototypes/installer-script.py dump "<script NSI 1.4.5.bin>" inpk infa
```

## Resource layouts

All values are big-endian. An even-aligned Pascal string has a trailing zero byte when its character count is even. This accounts for the length byte and places the next field at an even address. Flags occupy 16-bit words, most significant bit first.

| Type | Fields |
| --- | --- |
| `inpk` | format (0), flags, comment ID `icmt`, size, name (even-aligned Pascal string), number of parts, then for each part a type (4 bytes) and an ID |
| `icmt` | date, version (4 bytes), icon ID, text (even-aligned Pascal string) |
| `infs` | type, creator, creation date, flags, path (even-aligned Pascal string) |
| `infa` | format (0), flags, target `infs`, source `infs`, size, description |
| `inra` | format (0), flags, `infs` target, `infs` source, resource type, source ID, target ID, size, description, resource name |
| `inff` | header, then whole family (key 1) or list of font strikes (key 2), description, family name |
| `inaa` | format (0 or 1), flags, code type and ID, refCon, description |
| `inat` | format (0), `infs` target, selector, value |
| `inbb` | format (0), flags, key value (-1, 1 to 16, 18, 19), description |
| `inrl` | format (0), flags, number of clauses, then each clause: key (-2 to 21) and its parameters |
| `infr` | format (0), number of sets, then flags (`pickFirst`/`pickAll`) and rule ID list |
| `indo` | format (0), disk name list |
| `invs` | format (0), version (4 bytes), short version (simple Pascal string) |

Bits of flags, most significant to least significant:

| Resource | Bits |
| --- | --- |
| `inpk` | 15 `showsOnCustom`, 14 `removable`, 13 `dontForceRestart` |
| `infa` | 15 `deleteWhenRemoving`, 14 `deleteWhenInstalling`, 13 `copy`, 12 to 5 reserved, 4 `leaveAloneIfNewer`, 3 `keepExisting`, 2 `copyIfUpdate`, 1 `rsrcFork`, 0 `dataFork` |
| `inra` | 15 to 13 as `infa`, 12 to 7 reserved, 6 `tgtRequired`, 5 `keepExisting`, 4 `copyIfUpdate`, 3 `ignoreProtection`, 2 `srcNeedNotExist`, 1 `byID`, 0 `nameMustMatch` |
| `infs` | 15 `searchForFile`, 14 `typeCrMustMatch` |

`inrl` rule clauses, by key: -2 `alwaysFalse`, -1 `alwaysTrue`, 1 `checkGestalt`, 2 `checkMinMemory`, 3 `checkFileDataForkExists`, 4 `checkFileRsrcForkExists`, 5 `checkFileContainsRsrcByID`, 6 `checkFileContainsRsrcByName`, 7 `checkFileVersion`, 8 `checkFileCountryCode`, 9 `checkTgtVolSize`, 10 `checkUserFunction`, 11 `checkAllAssertions`, 12 `checkAnyAssertion`, 13 `checkMoreThanOneAssertion`, 14 `addUserDescription`, 15 `addPackages`, 16 `addAssertion`, 17 `reportVolError`, 18 `reportSysError`, 19 `addAuditRec`, 20 `checkAuditRec`, 21 `checkAnyAuditRec`.

## Results

The codec returned exit code 0 for scripts containing neither compressed resources nor format 4 resources.

| Script (test corpus) | Installer | Identical resources after re-encoding | Not decoded |
| --- | --- | --- | --- |
| System 6.0.7 FR | 3.0.1 | 465 : `icmt` 36, `inbb` 1, `infa` 44, `infs` 68, `inpk` 67, `inra` 249 | 0 |
| System 7.0.1 FR | 3.2 | 1,516 | 0 ; 42 `inpk` compressed |
| System 7.1 FR | 3.4 | 1,623, of which 12 `inff` | 0 ; 44 `inpk` compressed |
| DaynaPORT 7.5.3 | 3.4 | 210 | 0 |
| NSI 1.4.5 | 3.4.3 | 2,289 of which 702 `inrl` and 533 `inpk` | 0 |
| Compatibilité DOS (7.5.3) FR | 3.4.4 | 58 | 0 |
| Update 3.0 FR, 800 KB | 4.0 | 121 (131 with codec extended to 4, [Note 08](08-format-4.md)) | 8 `infa` (0 with format 4) |
| System 7.5 FR | 4.0.3 | 896 (1,523 in format 4, note 08) | 325 `infa`, 21 `inra`, 9 `inff`, 1 `inaa`, 5 `inrl` (keys 22 and 24); 0 with format 4 |

Preserved unchanged: `incd`, `inor`, `infn` (user function code, presumably), `indm` (default maps for Installer 3.0.1), `fld#`, and resources specific to Apple scripts not described by the guide (`CCRD`, `CHKA`, `CHKD`, `CHKE`, `CHKT`, `CNTY`, `FFMP`, `FIXR`, `FROV`, `IMap`, `SGBL`, `SYST`, `TRTR`, `TSTD`, `TSTE`, `TSTT`, `UPDE`). The 4.0.3 script adds `intf`, `inpr`, `inex`, `insz`, `inr#`, `exfn`.

## Lessons learned

- **Executed on the host.** From Installer 3.0.1 to 3.4.4, the layouts of the shared resource types are the same; versions add types (rules in 3.1, `invs` and `indo`, `inff` and `inaa` format 1 in 3.3).
- **Executed on the host.** Apple system scripts compress part of their packages (see [Note 05](05-compressed-resources-and-tomes.md)); a script written for our needs does not have to be.
- **Found in the decoding.** NSI rules use `checkFileVersion` to compare versions against target file specifications: Network 3.0.2 (`03 02 80 00`), EtherTalk Phase 2 2.5.6 (`02 56 80 00`).
- **Executed on the host.** The 4.0 format changes atoms (`infa` and `inra` format 1, `inaa` format 2, `inff` format 2) and adds clause keys (22, 24) and requires the 4.0.3 Technical Guide.

## Limitations

- `incd`, `inor`, `infn` and Apple script resources are not documented.
- The identical reencoding proves the consistency of the codec with the scripts read, not that the Installer accepts a new script.
- The decoding of resources compressed by `dcmp` 0 is not implemented.

## Revisions

| Date | Revision |
| --- | --- |
| 30 October 2026 | Initial draft based on tests with the script collection. |
| 31 October 2026 | Format 4 decoded by extended codec (note 08). |
