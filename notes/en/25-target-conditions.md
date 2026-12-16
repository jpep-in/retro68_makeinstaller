# 25 · Required files and package exclusions

[Français](../25-conditions-sur-la-cible.md) · [All notes](README.md)

Host: macOS, local Retro68 toolchain. Test setup from notes 23 and 24: Snow v1.5.0 via `snow-runner` from the Mamba repository, `c1023ed` revision. Machines:
- Macintosh Plus with 4 MB, English System 6.0.8;
- SE/30 with 8 MB, English System 7.0.1.

US Installer 4.0.3 from the SDK. Repository revision `c2a50be` plus the bundles from note 24 and the changes described here. Tested on the host and in emulation on 2 November 2026. No hardware tests were run.

## Requirements

The Mamba kit installs Mamba, MacTCP, EtherTalk Phase 2, the Ethernet shell, the DaynaPORT driver and Wi-Fi DA. It leaves AppleTalk and the Network control panel to Apple's Network Software Installers: their update is done by Apple code that updates the System's `ROv#` lists. Two conditions were missing, decided with the user on November 2, 2026:

- **Skip a component when a replacement is present.** The kit must skip MacTCP and EtherTalk on systems using Open Transport. Its TCP/IP control panel shares MacTCP’s type and creator (`cdev`/`ztcp`), and AppleTalk shares Network’s (`cdev`/`atdv`). System 7.5.3 through 7.5.5 can run with or without Open Transport, so detection relies on files such as “Open Transport Library” in Extensions.
- **Require a file before installing anything.** On System 6, MacTCP needs AppleTalk 58 to use Ethernet. If it is missing, stop and ask the user to install AppleTalk first.

## Kit keys

```yaml
requires:                                  # before any installation
  - name: AppleTalk
    folder: system-folder
    version: "58.0"                        # its 'vers' 1 must be at least this version
    before-system: "7.0"                   # checked only under an older System
    message: System 6 needs AppleTalk 58 first ...
packages:
  - name: MacTCP
    unless-present:                        # the package is discarded if one of these files exists
      - { name: Open Transport Library, folder: extensions }
```

## What InstallerScript writes

**Files checked but never installed.** A file of `requires` or `unless-present` has an `intf` of 4000 + i, without type or creator, written once per path.

**Facts of framework 765.**
- `kProbe<ID>Present`: the file has a data fork or a resource fork.
- For each `before-system` threshold, `checkFileVersion` on `special-macs:System` sets `kTargetSystemFrom<version>`.
- For each requirement, `checkFileRsrcForkExists` followed by `checkFileVersion` on the file sets `kRequirement<n>Met`.

**Unmet requirement.** The rule matches when the target has a System, its version is below the specified threshold (if any), and the requirement is unmet.
- In Easy Install, a first set displays the message by `reportVolError`, which disables Install, like `min-system` (note 21). Each package starts with a silent rule on the same condition.
- In Custom Install, the same rule with message comes first.

**File that excludes a package.**
- Easy Install: "X is left out: Y is on the target disk."
- In Custom Install, the package is not listed. Therefore, the assertion is added to the package conditions, and also to the bundles that contain it (note 24).

**Revised profile rule 4.** Previously, `--check` rejected version checks on any file whose version no atom compared, except the target System. It now rejects these checks only if an atom copies or deletes the file without comparing its version. Checking a file that no atom modifies poses no risk to that file. The rule still ensures that the rule adding a package reads the same version as its atoms.

## Host tests

`ctest --test-dir build`: the `script` test passes. The `disk` test still fails about once out of 25, unrelated to this change.

The `script` test checks:
- the two `intf`s searched;
- the message of the requirement at the top of Easy Install;
- the silent rule then the "left out" rule of the package;
- the requirement and package visibility in Custom Install;
- reading versions in framework 765;
- `--check`.

Rule 4 :
- a file that no atom touches is now accepted;
- a file that an atom deletes, without comparing its version, remains refused.

## Tests under Snow

We attached the Mamba kit disk at SCSI ID 2, launched the Installer from the Finder, clicked “Continue” on the splash screen and used “Switch Disk” to select the target for Easy Install.

| Target | Screen | Target after |
| --- | --- | --- |
| Plus, 6.0.8 new, no AppleTalk file | "System 6 needs AppleTalk 58 first: install it with Network Software Installer 1.4.5, then run this Installer again.", Install disabled | Unmodified |
| Plus, 6.0.8 with AppleTalk 58.0 (DaynaPORT 7.5.3 already installed) | "Mamba for BlueSCSI Wi-Fi", MacTCP and DaynaPORT driver "up to date" | Mamba, EtherTalk 2.5.6, shell 127.2, Wi-Fi in `DRVR` 21 |
| SE/30, 7.0.1 without Open Transport | same bundle. The requirement applies only before 7.0 | Mamba, EtherTalk 2.5.6, shell, Wi-Fi in Apple Menu Items |

Mamba’s network tests passed on both targets using the copy of Mamba installed by the Installer.

## Limitations

- **`unless-present` not tested on Snow with Open Transport present** : only the generated script was checked on the host.
- **A requirement is for a version of `vers` 1.** A file without `vers` 1 never satisfies it.
- **Messages are written in English** like the rest of the kit.

## Revisions

| Date | Revision |
| --- | --- |
| 2 November 2026 | Initial draft. |
