# 21 · Minimum System version and `insz`

[Français](../21-version-minimale-du-system.md) · [All notes](README.md)

Host: macOS, local Retro68 toolchain (Rez, libhfs, hfsutils). [note 17](17-special-folders.md) Test setup: Snow v1.5.0, SE/30 in English System 7.0.1, from the Finder. French Installer 4.0.3 (System 7.5) from the user’s collection. Project revision: `b604efd` and the changes described in this note. Status: compiled and executed on the host; verification performed in emulation; no hardware tests were run. Date: 1 November 2026.

## Purpose

The kit already declared its Minimum System (`min-system`), but the script did not enforce it. InstallerScript issued only a warning ([note 13](13-script-generation.md), question 9 of [PLAN.md](../../PLAN.md)). The Mamba kit will put resources in the System: older, incompatible targets must be rejected. The same pass reviews `insz`, which the guide recommends for scripts over 10 KB ([note 18](18-format-4-inventory.md)).

## Which System to check

`checkGestalt` on the `sysv` selector reads the active System. `checkFileVersion` on `special-macs:System` reads the `vers` 1 resource of the target System. Note 17 has established that it is the target System that decides the installation: started in 6.0.8, the Installer fills a target in 7.0.1. Therefore, the target System is being checked.

A target without a System remains accepted: a kit can install an application on a data drive.

## Script

`min-system: "6.0.8"` becomes a final `vers` release, `$06088000`. The schema only accepts one version that `vers` can carry: one or two digits followed by up to two single-digit components, each preceded by a period. InstallerScript adds to the script:

- the `intf` 1 of the target System, `special-macs:System`, already written for System resources;
- in the global framework 765, two facts:
  - `kTargetSystem`: The System has a resource fork, so it exists;
  - `kTargetSystemFits`: its version is that or more recent, read by `checkFileVersion` after the `checkFileRsrcForkExists` guard;
- in Easy Install, a first set of rules: if `kTargetSystem` and not `kTargetSystemFits`, the `reportVolError` clause displays "<kit> needs System 6.0.8 or later on the target disk.";
- The first rule in each package’s rule set tests the same condition without taking any action. If it matches, evaluation of that set stops without adding the package.
- in Custom Install, the same rule with `reportVolError`.

According to the guide, `reportVolError` shows a warning icon and dims the "Installer" button, without preventing changing the disk. The guide recommends calling it from the Easy Install or Custom Install framework rather than the global, where it does not always grey the button.

The "min-system is not checked yet" warning disappears. The compiled script checker accepts `reportVolError`. Its rule 4 still refuses to read the version of a file that no atom compares, except that of the target system, recognized on the path of its `intf`.

## Host tests

`tests/check-script.py`, on a kit that requires 6.0.8:
- the `intf` of the System, the two facts and the read version;
- the message and its rule, in both Easy Install and Custom Install;
- the silent rule at the head of each package;
- the absence of a warning, and the `--check` control passed.

A version like `"7.10"` is refused by the schema. Two handwritten scripts test the scope of the rule 4 exception. Reading the System version passes. Reading the version of another file without a corresponding atom fails. `ctest`: 5 tests out of 5 successful.

## Emulation test

The "Payload Kit" kit of the A0 contract, with `min-system: "6.0.8"`, passes through InstallerScript and MakeInstaller. The Installer is launched from the distribution disk, as in note 17. The targets carry the System and Finder of each image, or nothing.

| Target | Easy Install | Result |
| --- | --- | --- |
| System 6.0.7 | warning icon and the only "Payload Kit needs System 6.0.8 or later on the target disk." message; grey "Installer" (capture) | Nothing written |
| System 6.0.7, Custom Install | the same message instead of the list; "Installer" grayed | Nothing written |
| System 6.0.8 | « Payload 2.0 », « Notes » | Payload and Notes installed |
| System 7.0.1 | « Payload 2.0 », « Notes » | Payload and Notes installed |
| no System | « Payload 2.0 », « Notes » | Payload and Notes installed |

Each `snow-runner` invocation returned 0 at timeout.

![System 6.0.7 target for a kit that requests 6.0.8: the message, and the dimmed Install button.](../captures/21-system-trop-ancien.png)

*System 6.0.7 target for a kit that requests 6.0.8: the message, and the dimmed Install button.*

## `insz`

Found in the sources: `insz` 1 gives in bytes the size of the subheap where the Installer loads the resources of the script. Without it, the Installer overestimates, which can require a larger partition. ScriptCheck calculates it on a list of script types, without the guide giving the formula.

The two 4.x scripts of the corpus bear one:

| Script | `insz` | Resources of the types counted | Sum of their sizes | Difference per resource |
| --- | --- | --- | --- | --- |
| System 7.5 French | 250 076 | 1 592 | 147 304 | 64.6 bytes |
| System Update 3.0 French | 16 488 | 132 | 7 396 | 68.9 bytes |

No fixed header size of 8, 12 or 16 bytes per block with four-byte alignment explains both results. The formula remains unknown. Underestimating the size could exhaust memory. Without `insz`, the Installer's estimate was sufficient for the 24.9 KB script of Note 16 on a 4 MB Plus. Proposed decision: do not write `insz` until the formula is known or measured.

## Limitations

- The read version is the `vers` 1 of the System file. An update that does not change it, like a "Tune-Up", is not distinguished.
- The active system is not verified: a kit with a system-dependent component running during the installation would require `checkGestalt`.
- Tested only on an SE/30 running System 7.0.1, once per case. Texts of the message, in English as well as other messages of InstallerScript, are not localized.
- `insz`: only two scripts, without ScriptCheck to compare.

## Revisions

| Date | Revision |
| --- | --- |
| 1 November 2026 | Initial draft. |
