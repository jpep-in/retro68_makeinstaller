# 19 · Splash screen

[Français](../19-ecran-d-accueil.md) · [All notes](README.md)

Host: macOS, local Retro68 toolchain (Rez, libhfs, hfsutils), ImageMagick 7.1.2, QEMU 11.1.0. [note 17](17-special-folders.md) test setup with Snow v1.5.0, 4 MB Macintosh Plus in System 6.0.8 and SE/30 in System 7.0.1; QEMU `q800` running French Mac OS 8.1 with a 640 × 480 display set to 256 colours. French Installer 4.0.3 (System 7.5) from the user’s collection. Project revision: `0b780dd` and the changes described in this note. Status: compiled and executed on the host; splash screens tested in emulation; no hardware tests were run. Date: 1 November 2026.

## Purpose

Without a splash screen, the Installer opens directly on Easy Install ([note 18](18-format-4-inventory.md)). A kit can now supply a monochrome splash screen and an optional colour version.

## What the guide says

The “Adding a Splash Screen” section of the “Installer 4.0.3 Technical Guide” specifies a PICT named “Splash Screen” with an ID greater than 1024. The Installer displays it at launch with a dismiss button. On displays with at least 16 colours or shades of grey, a PICT named “Color Splash Screen” takes precedence. The maximum dimensions are 433 × 220 pixels. The guide recommends the system palette and suggests rendering text as a bitmap unless it uses Geneva 9 or 12, Chicago 12 or Monaco 9. Only these fonts are guaranteed to be available.

Splash screens in the sample scripts:

| Script | Black and white | Colour |
| --- | --- | --- |
| System 6.0.7 French | 500, 417 × 214, PICT version 1 | — |
| System 7.0.1 and 7.1 French | 500, compressed | 501, compressed |
| System Update 3.0 French | 1025, 333 × 198, version 2 | 1024, 335 × 198, version 2 |
| System 7.5 French | 1500, 338 × 200, version 1 | 1501, 338 × 200, version 2 |
| NSI 1.4.5 | 1025, 358 × 215, version 1 | 1026, 358 × 215, version 2 |
| DaynaPORT 7.5.3 | 128, 374 × 220, version 2 | — |

Some Apple resource IDs fall outside the documented range. The Installer looks up the pictures by name. All have zero attributes. DaynaPORT uses a bitmap showing the installer name, supported cards, logo and copyright. NSI uses QuickDraw text opcodes and system fonts to introduce the software, Easy Install and Custom Install. Only the icons differ between its monochrome and colour versions. Neither splash screen is included in this repository.

## Kit

```yaml
splash:
  black-and-white: Splash.pict
  color: Splash color.pict    # optional
```

Each value names a PICT file with the 512-byte header written by drawing applications and ImageMagick. InstallerScript looks for it in the `--sources` directories or beside the kit. When `splash` is present, `black-and-white` is required. The schema rejects `color` alone because the guide always pairs the images.

Supplying PICT files avoids conversion inside InstallerScript. These ImageMagick commands convert a PNG.

```bash
magick Splash.png -monochrome Splash.pict
magick "Splash color.png" -colors 256 "Splash color.pict"
```

ImageMagick writes version 2 PICT files containing a PixMap even for monochrome images. In emulation, QuickDraw on the Plus running System 6.0.8 displayed them successfully.

## Script

InstallerScript writes the file, minus its header, in PICT 1025 "Splash Screen" and 1026 "Color Splash Screen", null attributes. It refuses, with the line and column of the kit:

- a file without image after the header (opcode version 1 or 2 missing): `Text.pict: not a PICT file (a 512-byte header, then a picture)`;
- an image larger than 433 × 220, measured on its frame: `Big.pict: the picture is 434 × 100 pixels; the Installer shows at most 433 × 220`.

The dependency file (`--depfile`) lists the image files, and `add_installer()` rewrites the script when one changes. The compiled script checker accepts a PICT named "Splash Screen" or "Color Splash Screen", with an ID greater than 1024; it refuses any other PICT, like any other type outside the profiles. MakeInstaller, which applies this control to the script, therefore accepts it.

`tests/check-script.py` covers these cases: a kit with the two images (content, name, ID and attributes reread in the script, `--check` successful); a too large image, a file that is not a PICT, an absent image, `color` alone; three handwritten scripts for control (accepted splash screen, other rejected PICT, ID 128 refused). `ctest`: 5 tests out of 5 successful.

## Emulation tests

The folder kit in note 17, with two images of 433 × 220 made by ImageMagick (`-monochrome`, then `-colors 64`), passes through InstallerScript and MakeInstaller. The Installer is launched from the distribution disk, as in note 17.

| Machine, System | Screen | After dismissal |
| --- | --- | --- |
| Plus, 6.0.8, black and white screen | black and white image at 95 s, 40 s after double click, dimmed “Continuer…” button and wristwatch cursor during loading. Button enabled at 105 s (capture) | « Installation standard » |
| SE/30, 7.0.1, black and white screen | black and white image at 58 s, 18 s after double click | « Installation standard » |
| Quadra 800 (QEMU), Mac OS 8.1, 256 colors | color image (capture); Enter closes the screen | « Installation standard » |

A second kit takes the two images of NSI, a PICT version 1 made of text and its color version. InstallerScript accepts them, and the Installer displays them on the SE/30 running 7.0.1 and Mac OS 8.1.

Exit codes: 0 for each `snow-runner`, at timeout; 0 for QEMU.

![Monochrome splash screen, on a Plus in System 6.0.8.](../captures/19-accueil-noir-et-blanc.png)

*Monochrome splash screen, on a Plus in System 6.0.8.*

![Colour splash screen under Mac OS 8.1.](../captures/19-accueil-couleur.png)

*Colour splash screen under Mac OS 8.1.*

## Lessons learned

- **Executed in emulation.** A PICT named "Splash Screen" displays a splash screen, with a "Continuer…" button, from System 6.0.8 to Mac OS 8.1; "Color Splash Screen" replaces it on a color screen. On a Plus, the screen covers the loading of the Installer: the button only activates at the end.
- **Executed in emulation.** ImageMagick's PICT version 2 is also displayed on a Plus running System 6.0.8: InstallerScript does not need to convert images.
- **Found in the sources.** Retro68 does not have a tool that converts an image to PICT, and its Rez rejects the `read` statement; InstallerScript therefore writes the images as hexadecimal data.

## Limitations

- PICT images only, by decision of the user: a PNG passes through ImageMagick, with the above commands, or by another tool.
- Not tested: `color` without `black-and-white`, which the schema rejects; a screen of 16 colors; System 6.0.7, 7.5.3 and hardware.
- Size validation uses the PICT frame. A larger picture scaled down to fit the frame passes this check.
- Each case ran once.

## Revisions

| Date | Revision |
| --- | --- |
| 1 November 2026 | Initial draft. |
