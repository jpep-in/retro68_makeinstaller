# 20 · Package information

[Français](../20-fiche-d-un-paquet.md) · [All notes](README.md)

Host: macOS, local Retro68 toolchain (Rez, libhfs, hfsutils). [note 17](17-special-folders.md) test setup with Snow v1.5.0, 4 MB Macintosh Plus in System 6.0.8 and SE/30 in System 7.0.1, both in English, from the Finder. French Installer 4.0.3 (System 7.5) from the user’s collection, retrieved from a previously built distribution disk. Project revision: `1131309` and the changes described in this note. Status: compiled and executed on the host; package information windows tested in emulation; no hardware tests were run. Date: 1 November 2026.

## Purpose

In Custom Install, the Installer can show an information window for each package: an icon, size, memory required, version, date and text. Without it, the item in the list has only its box and name. A kit can now supply these details (`packages[].about`).

## What the sources say

The `inpk` comment field refers to an `inpc` resource, or the old `icmt`. According to "Installer 4.0.3 Technical Guide":
- the `inpc` format 1 has a date (seconds since 1904), a version, the required memory, the ID of an icon and that of a `TEXT` resource of no more than 32 KB, without style;
- `icmt` contains the text directly and has no memory field;
- the version is written in decimal (100 for 1.0) or as in a `vers` resource;
- the icon comes from an icon family in the script (ICON, ICN#, icl4 or icl8) with an ID of at least 1024.

The scripts of the corpus, including those of Installer 4 (System 7.5, System Update 3.0), use only the `icmt`, with a decimal version and an ICON icon, sometimes icl8.

## Observed behaviour

The first test used a handwritten script: one `inpc` for one package, one `icmt` for the other. Executed in emulation (SE/30, System 7.0.1):

- A small "i" button appears to the right of each item that has a comment, and only of those;
- the button opens a modal window: icon at the top left, package name, size, memory, version, date, then text in a scrolling area, and an OK button activated by Return;
- the size is that of the `inpk`, in KB: "zéro Ko" for a package of less than 1 KB;
- the memory of the `inpc` is counted in bytes: 524 288 is displayed "512 Ko"; the `icmt` displays "n/a";
- a version in `vers` (`$02008000`) format is displayed, "2.0", a decimal version (100) "1.0";
- the date follows the format of the System: "Sun, Nov 1, 2026" under these English Systems;
- a field at 0 is displayed "n/a"; an icon at 0 leaves the default icon, a Macintosh;
- A single ICN# is sufficient: neither ICON nor icl4 nor icl8 are necessary.

## Kit

```yaml
packages:
  - name: Payload
    about:
      text: |                               # Mandatory
        Payload 2.0 installe le fichier Payload à la racine du disque cible.

        Une version plus récente déjà présente est conservée.
      version: 2.0                          # optional: 1 or 2 digits, then up to 2 digits.
      date: 2026-11-01                      # Optional
      memory: 512                           # optional, in KB
      icon: { source: Icons.bin, id: 128 }  # Optional
```

- `text` is converted to MacRoman. Each line ending becomes a CR and the final CR is removed. It has 1 to 32,000 characters.
- `version` becomes a final `vers` release: 2.0.1 gives `$02018000`.
- `date` counts seconds since the start of 1904 up to local midnight on the specified day. Invalid dates and dates outside 1904–2039 are rejected, for example `2026-02-29: not a day from 1904 to 2039`.
- `memory` is multiplied by 1,024.
- `icon` refers to a MacBinary file, searched as a source (often the application itself), and the ID of its family of icons. The ICN#, icl4, icl8 and ICON of this ID are copied; if there is none: `Icons.bin holds no 'ICN#', 'icl4', 'icl8' or 'ICON' 129`.

An absent field is 0, and the Installer displays "n/a".

## Script

InstallerScript writes a format 1 `inpc` and a `TEXT` resource with the same ID as the `inpk` (starting at 1000). The icon family ID is 1024 plus the package index. The `inpc` format supports longer text and a memory requirement, unlike `icmt`. The project adds `inpc` to `InstallerScriptTypes.r` and lists the icon files in the dependency file. The demonstration script begins as follows.

```c
resource 'inpk' (1000) {
    showsOnCustom | dontForceRestart, 1000, kPayloadDataSize + kPayloadRsrcSize,
    "Payload", { 'infa', 1000 } };
resource 'inpc' (1000) { format1 { 0xE70C3180, 0x02008000, 524288, 1024, 1000 } };
data 'TEXT' (1000) {
    "Payload 2.0 installe le fichier Payload \0x88 la racine du disque ci"
    …
};
data 'ICN#' (1024) { /* icon, ICN# */
```

The compiled script checker now accepts `inpc`, `TEXT` and icons, and checks that:
- each comment on a package exists, `inpc` or `icmt`;
- each `inpc` has its text, and its icon when it is not 0;
- each icon has an ID of 1024 or more.

## Host tests

- `tests/check-templates.py`: an `inpc` vector compiled with our types gives the bytes of the codec. No sample script contained an `inpc`, so the layout relies on the guide and the successful display test in emulation.
- `tests/check-script.py`, for a package with all information fields:
  - the comment reference in its `inpk` and the fields of its `inpc`;
  - the text in MacRoman with its CR;
  - the ICN# and icl4 copied at 1024;
  - No comment for the other package.
- Denied by `check-script.py`: A day that does not exist, a three-digit version, an icon missing from its source, an empty text. Control also refuses a textless `inpc`, an iconless `inpc`, an icon of ID 128 and a missing comment.
- `ctest`: 5 tests out of 5 successful.

## Demonstration in emulation

The "Payload Kit" kit of the A0 contract receives two information windows:
- **Payload:** full package information, with an accented French text and an ICN# made for the trial;
- **Notes:** text alone.

InstallerScript and MakeInstaller build the distribution disk. With Payload 1.0 on the target, Custom Install lists both packages with an “i” button beside each one (first screenshot). For each package we clicked the button, captured the information window and pressed Return to close it.

| Machine, System | Payload information | Notes information |
| --- | --- | --- |
| SE/30, 7.0.1 | test icon; size "zéro Ko"; memory "512 Ko"; version "2.0"; date "Sun, Nov 1, 2026"; text accented intact, two paragraphs (second capture) | default icon; memory, version and date "n/a"; text |
| Plus, 6.0.8 | identical | identical |

Exit codes: 0 for each `snow-runner`, at timeout.

![Custom Install: one "i" button for each package with an information window.](../captures/20-liste-personnalisee.png)

*Custom Install: one "i" button for each package with an information window.*

![The Payload package information window, on SE/30 in System 7.0.1.](../captures/20-fiche-du-paquet.png)

*The Payload package information window, on SE/30 in System 7.0.1.*

## Limitations

- Black and white icons only on the screen: the icl4 and icl8 are copied, but the information window was not tested on a colour display. Under QEMU, controlled on the keyboard, the "i" button is not accessible.
- No French System was tested, so the French date format remains unverified.
- Final release version only: no alpha, no beta, no development.
- Not tested: a text close to 32,000 characters, the `icmt` produced by the tool (it does not produce one), Mac OS 8.1 and hardware.
- Each case ran once.

## Revisions

| Date | Revision |
| --- | --- |
| 1 November 2026 | Initial draft. |
