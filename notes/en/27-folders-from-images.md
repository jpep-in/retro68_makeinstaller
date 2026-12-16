# 27 · Folders from disk images, optional add_installer(), schema v1 and renamed keys

[Français](../27-dossier-rempli-depuis-une-image.md) · [All notes](README.md)

Host: macOS 27.2, Apple clang 17.0.0, CMake 4.3.3, local Retro68 toolchain (Rez, libhfs, hfsutils). Status: executed on the host (`ctest`, 5 out of 5 tests); Mamba disk built by CMake and compared file by file with the disk tested in emulation ([Mamba’s NT-06](https://github.com/jpep-in/mamba/blob/main/docs/fr/notes/nt-06-installing-the-network-stack.md)); the new disk has not been tested under emulation or on hardware. Date: 4 November 2026.

## Requirements

The disk of the Mamba installer contains, next to its own Installer, the two diskettes of Apple's Network Software Installer, each in a folder. MakeInstaller could only create empty folders: two Mamba scripts, `make-installer.sh` and `add-nsi-folder.py`, filled these folders using hfsutils afterwards, and then edited the catalog for the layout of the icons. Mamba therefore did not employ `add_installer()`, for three reasons:

- MakeInstaller did not copy the contents of a disk image to a folder, and a second CMake rule cannot modify MakeInstaller’s output in place, since two rules cannot write the same file;
- `add_installer()` stopped the configuration when InstallerScript or MakeInstaller was missing, while most of those building Mamba did not have the tools or components of the installer;
- projects had to locate a checkout of this repository for the CMake module as well as locate the tools.

## Syntax

The syntax was decided with the user on November 4, 2026. In the kit, `source` always designates a file from the build host, searched in the `--sources` folders; the other `disk` keys describe the distribution disk. The `folder` key, which designated the package file folder, was easy to confuse with `folders`; it becomes `packages-folder`. Each `folders` entry becomes an object:

```yaml
disk:
  packages-folder: Installer Files
  folders:
    - name: NSI 1.4.5 for System 6
      source: Network Software Installer 1.4.5.img
    - name: NSI 1.5.1 for System 7
      source: Network Software Installer 1.5.1.img
      renamed-files:
        - { from: Network Software Installer, name: NSI 1.5.1 Script }
    - name: Extras
```

A folder without `source` remains empty. The old form, a list of names, is refused by the schema: only the Mamba kit used it, and nothing was published.

## Reading the image

MakeInstaller detects the format from the file contents, in this order:

| Format | Recognized by | Volume read |
| --- | --- | --- |
| MacBinary | valid header, CRC included | the data fork, examined in turn |
| Disk Copy 4.2 | word `$0100` at byte 82, and 84 bytes of header plus data size (byte 64) and tag size (byte 68) equal to file size | data bytes |
| Partitioned image | Driver Descriptor Map `ER` on byte 0 | the first partition `Apple_HFS` |
| Raw HFS image | signature `BD` on byte 1024 | the entire file |

MakeInstaller writes the volume to a temporary file, mounts it read-only with libhfs and deletes the temporary file afterwards. It never opens the user’s original file for writing. Any other file is refused by the "not an HFS disk image (raw, Disk Copy 4.2, partitioned, or one of these in MacBinary); an archive must be expanded first" message. The project does not decode StuffIt, DiskDoubler, or Disk Copy 6 images.

## Copy

Apple's diskette scripts designate their sources by the name of their volume, e.g. "Network Software Installer:AppleTalk Files:AppleTalk". Outside the diskette, Installer searches for them in a folder of that name next to it ([Note 02](02-installer-versions.md)). MakeInstaller therefore copies:

- files from the volume root in the folder, except Finder Desktop files ("Desktop", "Desktop DB", "Desktop DF");
- the folders of the volume root, and everything they contain, in a subfolder that bears the volume name.

A root file that bears the volume name, such as the NSI 1.5.1 script, would take the name of this subfolder: MakeInstaller refuses it with the "bears the volume's name, which the folder of its sources takes: give it another name with rename" message. The `renamed-files` key renames a root file: `from` is its name on the volume, `name` its name in the folder, as `name` designates the name on the disk everywhere in the kit. Only the files on the root can be renamed: what is in the subfolder is searched by its path, by the script copied with it, and Installer finds a script next to it by its type, not by its name. MakeInstaller rejects a `from` that matches no root file ("names no file at the root of …"), a `from` that designates a folder ("is a folder of …: what it holds is looked for by its path, by the script copied with it") and a repeated `from` ("is renamed twice"). Two identical names in the folder are refused as two files of the same name on the disk.

The copied files keep their forks, type, creator, dates and information from Finder, except `isOnDesk`. The copied folders keep the position of their icon and window. libhfs does not keep the view of a folder: each folder opens by icon, like the other folders on the disk.

## Layout

With `icons`, MakeInstaller arranges the top level of an imported folder in rows of three. The Installer comes first, followed by the script (type `kajr` or `bbkr`), the Read Me, the remaining files in name order and finally the sources folder. The window fits the rows. The sources folder inherits the original volume’s root window settings. On the 342-line Macintosh Plus screen, MakeInstaller shifts windows it sizes upwards as needed to keep their bottom edges before line 338, without moving the top edge above line 40. Windows retained from a floppy keep Apple’s original dimensions even when taller than the screen.

With the extra files, the catalog may span more than one extent. To set icon view, MakeInstaller now follows the three extents in the master directory block (Inside Macintosh: Files, 2-61 to 2-75).

## Dependency file and add_installer()

Like InstallerScript, MakeInstaller now accepts `--depfile`. It lists the kit, Installer, script, driver for an `.hda`, source files, documents and disk images as dependencies. `add_installer()` passes a dependency file to CMake for each disk. Changes to documents or images now trigger a rebuild, as changes to the script, Installer or tools already did.

`add_installer()` changes on three points:

- Without InstallerScript or MakeInstaller, it announces "not found, no installer", does not create a target, and the configuration continues; `MAKEINSTALLER_STRICT` makes an error, as for the absence of `APPLE_INSTALLER`;
- the `DISKS` argument selects the disks (`dsk`, `hda` or both); without it, the `.dsk`, and the `.hda` with `MAKEINSTALLER_DRIVER_FROM`; `DISKS hda` without driver image is refused;
- the build copies the module alongside the tools: a project adds `MAKEINSTALLER_TOOLS` to `CMAKE_MODULE_PATH` and includes `add_installer` with `OPTIONAL`.

## Schema version

The schema moved to `schema/v1/`, with `$id` at its raw address on GitHub and the 1.0 version in its `$comment`, as provided in milestone A8. A minor version adds an optional key; a major version, which tightens a pattern or removes, renames or makes a key mandatory, would go to `schema/v2/`. CMake reads the version in the schema, and InstallerScript displays it in its user message: "Kits follow version 1.0 of the kit schema."

## Renamed keys

On 4 November 2026, following a review of ambiguous schema keys before publication, the user chose the eight renames below and `renamed-files`. These changes are part of version 1.0. Earlier notes retain the names used in their tests.

| Old key | Key | Reason |
| --- | --- | --- |
| `resources[].version` | `version-at` | the value is the place where the version is read, while `version` is elsewhere a number |
| `packages[].description`, `bundles[].description` | `easy-install-text` | this is Easy Install line; `about.text` describes the package |
| `easy-install` | `easy-install-bundle` | the value is a bundle name |
| `requires[].version` | `min-version` | a minimum version, such as `min-system` |
| `requires[].before-system` | `when-system-before` | a target system condition, not an installation order |
| `path` (file, requirements, exclusions, deletions) | `subfolder` | folders related to the `folder` entry, not a full path |
| `resources[].by-name` | `replace-by-name` | says what the name does |
| `about.memory` | `memory-kb` | unit in name |
| `folder: application`, `folder: fonts` | withdrawn | values accepted by the schema and rejected by InstallerScript; they will return in minor version |

The Mamba kit, written in the old syntax and the new one, gives a script identical byte for byte: InstallerScript of the `71070f8` revision on the old kit, InstallerScript of this revision on the new one. Their Rez sources only differ by the kit path and by the header comment, which names `easy-install-bundle` and `easy-install-text`.

## Tests

The commands are `cmake --build build` and then `ctest --test-dir build --output-on-failure`, in this repository; result: 5 tests out of 5.

- `tests/check-disk.py` uses MakeInstaller to create an “Other Installer” disk whose script has the volume’s name, then adds a Desktop file. The test populates a “Copy” folder and renames the script using four input formats (raw, Disk Copy 4.2, MacBinary and partitioned). It checks that root files appear in “Copy”, the script is renamed, Desktop is omitted and folders appear under “Copy:Other Installer”. The Installer, script and Read Me occupy the first row and the subfolder the second. A nested file keeps its `hasBeenInited` flag and position. The window fits two rows, every folder opens in icon view and the dependency file lists the image, Installer and source. Rejected cases include leaving the volume name on the script, a `renamed-files` entry naming a missing file, a `renamed-files` entry naming a folder, renaming the same file twice and supplying a MacBinary file that contains no disk image.
- `tests/check-cmake.py` checks that `DISKS hda` requires a driver image and produces only an `.hda` when supplied. It also checks both disks without `DISKS`, disk dependencies, configuration without the tools (no target or output), failure in strict mode and inclusion of the module from the tools directory.
- The disk test used to compare the volumes of successively generated `.hda` and `.dsk` images byte for byte. Builds crossing a one-second boundary produced different volume timestamps and failed. The test now compares the map, signature and size and reads the files back with hfsutils.

**Mamba's kit.** The Mamba kit takes the new syntax, and its `CMakeLists.txt` calls `add_installer(MambaInstaller … SIZE 4M DISKS hda …)` instead of the two scripts. `cmake --build build/retro68` writes `MambaInstaller.hda`: ""Mamba Installer", 243 files, 4096K volume". Compared to the disk that `make-installer.sh` had written on November 3, 2026, tried on Snow and checked by the user:

| Item | Result |
| --- | --- |
| File and folder paths | identical, 243 files |
| Forks, type, creator, sizes and dates (MacBinary copies per hfsutils) | identical, except Mamba and script, rebuilt since a more recent revision |
| Positions, flags and windows on the first level of each folder, root window | identical |
| Deeper diskette files and folders | Apple’s positions and window settings preserved where hfsutils had lost them |

This disk has not been re-launched under emulation: Apple's Installer reads paths, forks, types, creators and dates, which have not changed.

**Host build.** On the evening of November 3, 2026, an update of the Command Line Tools repointed `MacOSX.sdk` to the 27.2 SDK. The `c++` of Xcode does not read its `.tbd` files and, due to lack of recognized SDK, compiles for a version of macOS prior to 26.0, where valijson does not find `std::from_chars` for floating-point numbers. The build directory was reconfigured with `-DCMAKE_OSX_SYSROOT=/Library/Developer/CommandLineTools/SDKs/MacOSX26.5.sdk -DCMAKE_OSX_DEPLOYMENT_TARGET=26.0`; the project has not changed.

## Limitations

- Archives (`.sit`, `.sea`, `.dmg`) are not decompressed.
- The view of a copied folder is replaced by the icon view, because of lack of access to the `frView` field by libhfs before writing.
- A folder populated from an image cannot also contain extra documents. A future minor version could add support for that key.
- The Mamba disk written by CMake was checked only in comparison to the disk tested on Snow.

## Revisions

| Date | Revision |
| --- | --- |
| 4 November 2026 | Initial draft. |
| 4 November 2026 | `renamed-files` key instead of `rename`; eight keys renamed and two `folder` values removed before publication. |
