# 01 · References

[Français](../01-references.md) · [All notes](README.md)

These are the sources used in the study. The repository distributes no Apple or third-party files, and the tools incorporate no lines of third-party code (see the [provenance register](../../PROVENANCE.md)). In the commands throughout these notes, names in angle brackets such as `<Installer 4.0.3.bin>` and `<scripts>` stand for MacBinary files extracted from the user’s own media.

## Apple Installer development kits

| Kit | Content used | Source |
| --- | --- | --- |
| Installer 3.4 SDK | "Installer 3.4 Scripting Guide" (September 17, 1992), "ScriptCheck 3.4b2 Guide", `InstallerTypes.r` (3.3), interfaces and examples of atom actions, Installer 3.4, ScriptCheck 3.4b2, version notes | [Apple Developer CD Series, October 1992](https://discmaster.textfiles.com/browse/31883/Apple_Developer_CD_Series_October_1992_The_Hexorcist.iso/Tools%20%26%20Apps/Misc.%20Utilities/Installer%203.4) |
| Installer 4.0.3 SDK | Installer 4.0.3 and its debugging version, "Installer 4.0.3 Technical Guide", error guide, SDK overview, ScriptCheck 4.0.3 and its guide, `InstallerTypes.r` and `ScriptCheckTypes.r` 4.0.3, code extension interfaces, 22 examples (including "File Compare by Procedure" and "Install PowerMac"), InstaCompOne 1.0, Installer Debugger 4.0 | [Dev.CD Feb 95, Tool Chest](https://discmaster.textfiles.com/browse/32719/Dev.CD%20Feb%2095/Dev.CD%20Feb%2095.toast/Tool%20Chest/Developer%20Utilities/Installer%204.0.3%20SDK); text versions of documents by discmaster's "text" view |

Both kits were downloaded on 30 October 2026 by [prototypes/discmaster-fetch.py](../../prototypes/discmaster-fetch.py).

## Apple Online Documentation

- [Installer 4.0.3 release notes](https://discmaster.textfiles.com/view/32719/Dev.CD%20Feb%2095/Dev.CD%20Feb%2095.toast/Tool%20Chest/Developer%20Utilities/Installer%204.0.3%20SDK/Installer%204.0.3/%20Installer%204.0.3%20Release%20Notes).
- [Technical Note PT11, Apple's Multidisk Installer](https://leopard-adc.pepas.com/technotes/pt/pt_11.html): Installer 3.2, `cfbj` and `bjbc` script types, license.
- [Technical Note PT520, Installer Q&As](https://leopard-adc.pepas.com/technotes/pt/pt_520.html): dates, cancellation, compression.
- [Inside Macintosh, Volume IV](https://vintageapple.org/inside_o/pdf/Inside_Macintosh_Volume_IV_1986.pdf): File Manager HFS, Resource Manager, resource fork format.
- [Apple II File Type Note $E0/$0005](https://web.archive.org/web/20030514140614/http://web.pdx.edu/~heiss/technotes/ftyp/ftn.e0.0005.html) (May 1992, archived copy): Disk Copy 4.2 image format, read by MakeInstaller ([note 27](27-folders-from-images.md)).
- "Apple Directions", April 1994, p. 17: Installer 4.0 and compatibility of 3.1 to 3.4.x scripts (not reread).

## Tools

- [Retro68](https://github.com/autc04/Retro68): Rez, GCC m68k, headers, `add_application()`; files read in [Note 06](06-retro68-tools.md), [`d773197`](https://github.com/autc04/Retro68/commit/d77319746eb37be026af760c7cde461e552c3585) revision and `master` on October 31, 2026.
- [Hfsutils and libhfs](https://www.mars.org/home/rob/proj/hfs/), installed with the Retro68 toolchain.
- [Snow](https://github.com/twvd/snow), emulator used for the tests via `snow-runner` from the Mamba repository.
- [Mini vMac](https://www.gryphel.com/c/minivmac/start.html) : System 6.0.8 image used for testing.
- [discmaster.textfiles.com](https://discmaster.textfiles.com/): archive of Apple's development CDs.
- [Wi-Fi DA](https://amendhub.com/jcs/wifi_da), BlueSCSI desk accessory by joshua stein, ISC license: component of the Mamba kit, and one of the two accessories tested in [note 23](23-desk-accessories.md).

## User-supplied media

The user’s private collection supplied Installer applications and scripts from 3.0.1 to 4.0.3 (the French System 1.0–7.6.1 CD, the International 7.1 CD, Network Software Installer 1.4.5 and DaynaPORT 7.5.3), System files from 7.1 and 7.5 for compressed resource tests, System 6.0.7, 6.0.8 and 7.0.1 test images, and Plus and SE/30 ROMs. None of these files are published here. The extraction tools are `hcopy -m` for HFS volumes and, for HFS+ volumes, [prototypes/macbinary.py](../../prototypes/macbinary.py).

## Revisions

| Date | Revision |
| --- | --- |
| 31 October 2026 | Initial draft. |
| 2 November 2026 | Wi-Fi DA added (note 23). |
| 4 November 2026 | File Type Note on the Disk Copy 4.2 format (note 27). |
