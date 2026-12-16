# 24 · Package bundles and Easy Install selection

[Français](../24-ensembles-de-paquets.md) · [All notes](README.md)

Host: macOS, local Retro68 toolchain. [note 23](23-desk-accessories.md) bench: Snow v1.5.0 via `snow-runner` from the Mamba repository, `c1023ed` revision. Machines:
- Macintosh Plus with 4 MB, English System 6.0.8 with the original Finder;
- SE/30 with 8 MB, English System 7.0.1.

**US Installer 4.0.3** from the 4.0.3 SDK ("Installer 4.0.3" file, `vers` 1 in 4.0.3, region 0). Repository revision: `c2a50be` and changes described in this note. Status: executed on the host and in emulation; nothing was tested on hardware. Date: November 2, 2026.

## Requirements

Mamba's complete installer offers three choices, decided by the user on November 2, 2026:
- Mamba for BlueSCSI Wi-Fi, default;
- Mamba for another Ethernet card;
- each component alone.

Installer 4.0.3 offers two modes. The kit maps the choices to them as follows.
- Custom Install lists **bundles** above individual packages.
- The kit specifies **which bundle Easy Install installs**.

Apple System 7.5 scripts already list such bundles, for example "Minimal System for this Macintosh".

## Kit keys

```yaml
easy-install: Everything          # optional: Easy Install only installs this bundle
bundles:                          # optional: at the top of Custom Install
  - name: Everything
    description: Everything: Readme, Wi-Fi and Note Pad.  # first line of Easy Install
    about: { text: ... }          # information window, as for a package
    packages: [Wi-Fi, Note Pad, Readme]
```

InstallerScript refuses:
- a bundle that names an absent package, or a name shared by several packages;
- a bundle that bears the name of a package or other bundle;
- a package named twice in a bundle;
- an `easy-install` key that does not name any bundle.

Without `easy-install`, Easy Install still includes all packages.

## What InstallerScript writes

**Packages.**
- Each bundle is a visible `inpk` with ID 2000 + i that references the atoms (`infa`, `inra`) of its member packages.
- Its size is the sum of the member packages’ sizes.
- The bundle requires a restart if any of its packages does.
- Its information window uses an `inpc` and a `TEXT` of 2000 + i, with an icon in 1536 + i.
- A bundle that contains a desk accessory is written twice, like the accessory package: 2000 + i for System 7 and 2500 + i for System 6.

**Custom Install.**
- The rules of the bundles come before the rules of the packages.
- The bundle rule combines the conditions of its packages and removes duplicates. The Installer lists the bundle only if every package is eligible. A newer component, a missing or unreadable version on an existing component, or the absence of a required System hides the bundle.
- With an accessory, two exclusive rules choose the variant according to `kTargetSystem7`.

**Easy Install.**
- With `easy-install`, only packages in the selected bundle retain their rule sets. The rules themselves are unchanged.
- The bundle description comes first, in its own group.

**Revised profile rule 2.** Previously, a version-protected atom could belong to only one visible package. Otherwise, hiding the package for a newer component left another path to that component. A bundle necessarily shares the atoms of its packages. The revised rule allows this under the following conditions.

> A protected atom can belong to several visible packages if there is a package, its own, that meets three conditions:
> - the assertions that hide the atom’s own package in framework 766 must also hide every other package containing the atom;
> - no Easy Install rules add these other packages;
> - each is added by at least one rule in framework 766.

`--check` verifies this in the compiled script. For a package added by several rules in framework 766, it retains the intersection of their negative assertions.

This satisfies the protection rules in section 3 of the plan: a more recent component on the target masks its package and each bundle that contains it. The other packages remain offered one by one.

## Host tests

`ctest --test-dir build`: 5 of 5 tests. The `disk` test fails about once in 25, unrelated to this change; it passed on the next three runs.

The `script` test checks:
- the parts of the bundles and their variant for System 6;
- the information window of a bundle;
- the order of the custom list: first bundles, variants for System 6 included;
- the four conditions of the "Both" package;
- Easy Install limited to the bundle, with its description first;
- `--check` ;
- four invalid kits rejected;
- a rejected wrong script, where Easy Install adds a bundle (Rule 2).

The previous wrong case, an atom in two visible packages, one of which is not added by any rule, remains refused.

## Tests under Snow

Kit "Bundle Test", outside the repository:
- **packages:** Wi-Fi (Wi-Fi DA 1.4), Note Pad (7.0), and two text files at the root, Readme and Extra, in version 1.0;
- **Bundles:** "Everything" (Wi-Fi, Note Pad, Readme), the entire Easy Install, and "Readme and Extra".

We used the commands from note 23. On 6.0.8, with six files on the disk, the Installer is the third icon; it is opened by `--double-click 255,141,55000 --double-click 267,168,58000`. Under 7.0.1, it is opened by `INSTX=166 INSTY=92`. Each `snow-runner` invocation returned 0.

| Case | Machine, target | Screen | Target after |
| --- | --- | --- | --- |
| Custom Install, first item selected | Plus, new 6.0.8 | "Everything" with its "i" button, "Readme and Extra", then Wi-Fi, Note Pad, Readme, Extra; size 50 K (capture) | Wi-Fi and Note Pad in the System (`DRVR` 22 and 21), Readme at the root |
| Custom Install, first item selected | SE/30, new 7.0.1 | same list | Wi-Fi and Note Pad in Apple Menu Items, Readme at the root |
| Custom Install, first item selected | SE/30, 7.0.1 where Wi-Fi 1.5 is installed | "Readme and Extra", Note Pad, Readme, Extra: Hidden "Everything" and Wi-Fi (capture) | Readme and Extra; 1.5 Wi-Fi kept |
| Easy Install | Plus, new 6.0.8 | description of the bundle, then Wi-Fi, Note Pad (see below) | Wi-Fi, Note Pad and Readme; not Extra |
| Easy Install, description changed | Plus, new 6.0.8 | "Everything: Readme, Wi-Fi and Note Pad.", Wi-Fi, Note Pad, Readme (capture) | not read |

**Easy Install text.** With the description “Everything: Wi-Fi, Note Pad and Readme”, the separate “Readme” line was missing even though Readme was installed. The description ended with “Readme” followed by a carriage return, exactly matching the missing line. Changing the description restored the line. This single emulation test suggests that Installer 4.0.3 skips text already present in the display area, including the trailing carriage return. The schema documents this behaviour.

![Custom Install under System 6.0.8: bundles appear first, followed by individual packages.](../captures/24-liste-personnalisee-608.png)

*Custom Install under System 6.0.8: bundles appear first, followed by individual packages.*

![Custom Install under System 7.0.1, Wi-Fi 1.5 on target: the bundle that contains Wi-Fi and the Wi-Fi package are not listed.](../captures/24-ensemble-masque-701.png)

*Custom Install under System 7.0.1, Wi-Fi 1.5 on target: the bundle that contains Wi-Fi and the Wi-Fi package are not listed.*

![Easy Install shows only the "Everything" bundle, with its description first.](../captures/24-installation-standard-608.png)

*Easy Install shows only the "Everything" bundle, with its description first.*

## Limitations

- **Hiding an entire bundle.** A single newer component on the target hides the entire bundle. Users can still install the remaining packages individually. The Installer cannot remove an atom from a package based on the target.
- **Not tested:**
  - a bundle with System resources or deletions;
  - System 6.0.7, 7.5.3 and 8.1;
  - physical hardware.
- **Test coverage.** For the modified description we checked only the Easy Install screen.

## Revisions

| Date | Revision |
| --- | --- |
| 2 November 2026 | Initial draft. |
