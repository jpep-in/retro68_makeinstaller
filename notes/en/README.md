# Technical notes

[Français](../README.md) · [Project README](../../README.md)

These notes describe the investigations and tests behind MakeInstaller and how to reproduce them. Each note distinguishes findings from source material, host tests, emulation and tests on real hardware. The dates and revision histories refer to the original French notes. French labels and volume names are retained where they identify items in the test environment.

The tests on 30 October 2026 used the Mamba repository at revision `6c3ac65`, its Snow test harness and the local Retro68 toolchain. Since note 09, the installation tests have used their own launcher, [snow-install.sh](../../prototypes/install-test/snow-install.sh). They still use Mamba’s `snow-runner` binary, SE/30 video ROM and System 6.0.7 and 7.0.1 disk images.

| Note | Scope |
| --- | --- |
| [01 · References](01-references.md) | Apple Installer SDKs, documentation, tools and user-supplied media |
| [02 · Installer versions and Installer 4 on System 6](02-installer-versions.md) | Versions 3.0.1–4.0.6, file types and script compatibility. Snow tests of Custom Install checkboxes with Installer 3.4.3, 4.0 and 4.0.3 on a Plus running System 6.0.8 |
| [03 · Version 3.x script format and codec](03-script-format-and-codec.md) | Script resource layouts and byte-for-byte round trips with eight real scripts |
| [04 · Scripts, source files and versions](04-scripts-sources-and-versions.md) | How the Installer finds scripts and files, resolves special folders and compares versions |
| [05 · Compressed resources and tomes](05-compressed-resources-and-tomes.md) | `dcmp` 0, 2 and 3, decompression under QEMU and the partially decoded structure of Installer 4 tomes |
| [06 · Retro68 tools, disk images and naming](06-retro68-tools.md) | Host tools, how Rez writes `.dsk` images, languages and naming conventions |
| [07 · First installations and date comparisons](07-first-installations.md) | Installation under Snow and the effect of creation dates on file replacement |
| [08 · Format 4 codec, installation and version comparisons](08-format-4.md) | Script round trips, version checks and package visibility in Easy Install and Custom Install |
| [09 · Parent packages, shared atoms, version dialogs and `invc`](09-packages-and-invc.md) | Alternative paths to a component, downgrade prompts, deletions and unreadable versions |
| [10 · A0 protection rules for equal versions and missing `vers` resources](10-protection-rules.md) | Repair in Custom Install, protection of unversioned files and the global framework |
| [11 · MacBinary II and HFS volumes](11-macbinary-hfs.md) | The shared file layer, round trips and independent checks with hfsutils |
| [12 · Validating YAML kits with JSON Schema](12-yaml-schema.md) | Format choice, CLion completion, kit schema, yaml-cpp parsing and valijson diagnostics with line and column numbers |
| [13 · Script generation](13-script-generation.md) | Checking Rez types against Apple scripts and replaying the A0 protection tests in Snow |
| [14 · Distribution disk](14-distribution-disk.md) | How MakeInstaller checks the volume and script before publishing the image, partitioned disks and installation from the Finder in Snow |
| [15 · The CMake `add_installer()` function and example](15-add-installer.md) | Source lookup, dependency files, incremental Make and Ninja builds and running the installed sample application in Snow |
| [16 · System resources (profile P2)](16-system-resources.md) | Network component versions, protection rules, `inra`, 68000 functions built with Retro68 and Snow tests on inactive and startup disks |
| [17 · Special folders from System 7 to Mac OS 8.1](17-special-folders.md) | The target System’s `fld#` resource, Installer Cleanup and unmounting before inspection. Tests on System 7.0.1, 7.5.3 and Mac OS 8.1 (QEMU `q800`) |
| [18 · Format 4 script resource inventory](18-format-4-inventory.md) | The 25 types in `InstallerTypes.r` 4.0.3, splash and help pictures, `incd`, the 29 rule clauses and their mapping to kit keys |
| [19 · Splash screen](19-splash-screen.md) | The `splash` key, monochrome and colour PICT files, examples and tests on a Plus, an SE/30 and Mac OS 8.1 |
| [20 · Package information](20-package-information.md) | The `packages[].about` key, `inpc`, `TEXT`, icons and the Custom Install information window on System 6.0.8 and 7.0.1 |
| [21 · Minimum System version and `insz`](21-minimum-system-version.md) | Checking `min-system` with `checkFileVersion` and `reportVolError` on three System versions and a disk without a System. The `insz` formula remains unknown |
| [22 · Installer 4.0, Plus memory, multiple scripts and disks without a System](22-installer-4-memory-and-targets.md) | Installer 4.0 versus 4.0.3, 1 MB and 2 MB Plus configurations, Installer Temp on 6.0.7, two scripts and System Folder requirements |
| [23 · Desk accessories by target System version](23-desk-accessories.md) | Installing a `DRVR` by name into the System on System 6 or a suitcase in Apple Menu Items on System 7, reading owned resources and renumbering IDs |
| [24 · Package bundles and Easy Install selection](24-bundles.md) | The `bundles` and `easy-install` keys, hiding bundles with newer components, revised rule 2 and omitting duplicate lines in Easy Install |
| [25 · Required files and package exclusions](25-target-conditions.md) | How `requires` disables Install and `unless-present` excludes a package for Open Transport. Revised rule 4 and tests with Mamba |
| [26 · Disk layout, grouped messages and package details](26-disk-layout-and-messages.md) | The `disk` key, icon positions, `hasBundle`, Easy Install messages, `label`, `^0` and version and icon sources |
| [27 · Folders from disk images, optional add_installer(), schema v1 and renamed keys](27-folders-from-images.md) | The `packages-folder`, `folders`, `source` and `renamed-files` keys, eight renames, supported image formats, dependency tracking, `DISKS`, tool discovery and the Mamba disk comparison |
