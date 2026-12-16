# 15 · The CMake `add_installer()` function and example

[Français](../15-add-installer-et-exemple.md) · [All notes](README.md)

Host: macOS, Apple clang 17.0.0, CMake 4.3.3, GNU Make 3.81, Ninja 1.13.1, local Retro68 toolchain (GCC 12.2.0 m68k, Rez, libhfs, hfsutils). Test setup: Snow v1.5.0 via `snow-runner` from the Mamba repository (`6c3ac65` revision), launched by [snow-install.sh](../../prototypes/install-test/snow-install.sh); 4 MB Macintosh Plus, ROM `4D1F8172`, English System 6.0.8 with its Finder; French Installer 4.0.3 (System 7.5) from the user’s collection. Project revision: `60b03af` and the changes described in this note. Status: compiled and executed on the host; example installed and launched in emulation; no hardware tests were run. Date: 1 November 2026. Step A6 of [ROADMAP.md](../../ROADMAP.md).

## Purpose

Integrate InstallerScript and MakeInstaller into a Retro68 project. A single command builds the application, script and distribution disks. Subsequent builds should update only the outputs whose inputs changed. A sample application written for this project demonstrates the process without including Apple files in the repository.

## `add_installer()`

[cmake/add_installer.cmake](../../cmake/add_installer.cmake) :

```cmake
include(add_installer)
add_installer(<nom>
    KIT <kit.yaml>
    [SCRIPT <nom de fichier>]   # Default "<name> Script.bin"
    [SIZE <taille>]             # fixed volume size, e.g. 800K
    [SOURCES <dossier>...]      # current binary folder, then kit folder, default
    [DEPENDS <cible>...])       # targets that build sources, such as <application>_APPL
```

The `<nom>_INSTALLER` target writes in the current binary folder:

1. the script, by InstallerScript, with its `.r` (`<nom>.r`) and a dependency file (`<nom>.d`);
2. `<nom>.dsk`, by MakeInstaller, if the Installer is configured;
3. `<nom>.hda`, on the same script, if the image that gives the driver is configured as well.

Apple files and user images belong to the machine that builds, not to the project: these are cache variables.

| Variable | Role |
| --- | --- |
| `APPLE_INSTALLER` | Installer 4.0.3 in MacBinary; without it, the script alone is written, with a message |
| `MAKEINSTALLER_DRIVER_FROM` | Partitioned image supplying the driver for the `.hda`; without it, no `.hda` |
| `MAKEINSTALLER_TOOLS` | Directory containing InstallerScript and MakeInstaller, usually this project’s build directory; the tools are searched by `find_program`, first there |
| `MAKEINSTALLER_STRICT` | refuses configuration without `APPLE_INSTALLER`, for continuous integration that has to produce disks |

Configuration errors: unknown or empty argument, `KIT` missing, unobtainable tools, `APPLE_INSTALLER` absent or of any other type and creator than `APPL` and `kajr`, driver image absent or without Driver Descriptor Map. The function requests CMake 3.20, first version that accepts `DEPFILE` with Makefile generators.

## Sources and dependencies

The sources of a kit were searched next to the kit. The Retro68 projects are produced in the binary folder, while the kit remains in the sources. The two tools therefore accept `--sources <dossier>`, repeated: a relative source is searched in each of these folders, in order, and next to the kit when the option is missing. A source not found gives `kit.yaml:9:9: Hello.bin: not found in <dossiers>`. The search is the same function for both tools ([InstallerScript/sources.cpp](../../InstallerScript/sources.cpp)): the script and the disk refer to the same files.

InstallerScript also writes, with `--depfile`, a Make rule listing the script’s dependencies: the kit, `InstallerScriptTypes.r` and each source. CMake transmits it to Make and Ninja. The kit remains the only source list, and `add_installer()` does not have to repeat it. The example, in a folder whose name has space:

```make
<build>/hello\ build/Hello\ Kit\ Script.bin: \
  <dépôt>/examples/hello/kit.yaml \
  <dépôt>/RIncludes/InstallerScriptTypes.r \
  <build>/hello\ build/Hello.bin
```

Disks depend on the script, Installer, MakeInstaller and driver image. A modified source rewrites the script, and the script rewrites the disks.

## Example

[examples/hello](../../examples/hello/) contains `Hello`, a sample application written for the project. It opens a window that says where it comes from, then closes on a click or a key. Its `vers` 1 resource is 1.0, and its creator is `MIex`. Its kit installs it in a folder named "Hello Folder" at the root of the target disk:

```cmake
add_application(Hello hello.c hello.r CREATOR MIex)
add_installer(HelloKit KIT kit.yaml SCRIPT "Hello Kit Script.bin" DEPENDS Hello_APPL)
```

```bash
cmake -S examples/hello -B build-hello \
    -DCMAKE_TOOLCHAIN_FILE=<toolchain Retro68>/m68k-apple-macos/cmake/retro68.toolchain.cmake \
    -DMAKEINSTALLER_TOOLS=build [-DAPPLE_INSTALLER=<Installer 4.0.3.bin>] [-DMAKEINSTALLER_DRIVER_FROM=<image partitionnée>]
cmake --build build-hello
```

## Host tests

[tests/check-cmake.py](../../tests/check-cmake.py) copies the module and the example under a folder whose name contains a space, as well as both tools, so that they can be modified. A mock Installer of type `APPL` and creator `kajr` replaces Apple's, and a synthetic image gives the driver. The test checks:

- **configuration errors** including strict mode without an Installer, an Installer of the wrong type, a missing Installer file, an image without a Driver Descriptor Map and an unknown argument
- **without the Installer:** the configuration succeeds with a message, and the build writes the script, no disk;
- **two kits** in one project built in parallel (`-j 4`);
- **builds of the example**  with Make, then with Ninja:

| Build | Files rewritten, expected and observed |
| --- | --- |
| clean | `Hello.bin`, `Hello Kit Script.bin`, `HelloKit.dsk` (819 200 bytes), `HelloKit.hda` |
| second, unchanged | none |
| `hello.c` modified | the four |
| `kit.yaml` modified | the script and both disks |
| MakeInstaller modified | both disks |
| InstallerScript modified | the script and both disks |

`ctest`: 5 tests out of 5 successful, in a clean build directory, without compilation warning; the `cmake` test lasts 16 s.

Retests: The test fails with both generators when `DEPFILE` is removed from the module (a modified application no longer rewrites the script) and when InstallerScript is removed from the script’s dependencies.

**Bug found.** The original check used `file(READ … OFFSET 65 LIMIT 8)` to read the type and creator. In this mode CMake reads lines and appends a newline if the next byte is `$0A`. The mock Installer lacked that byte and passed. Apple’s Installer had it and failed. The module now reads the bytes in hexadecimal. The mock Installer now includes a newline in its data fork so the test catches the original bug.

## Test on Snow

The example is built with the Corpus Installer and System 6.0.8 image driver; the target is an empty "Cible" volume of 800 KB, partitioned by `mkkit-a2.py`:

```bash
cmake -S examples/hello -B <build> -DCMAKE_TOOLCHAIN_FILE=<toolchain Retro68>/m68k-apple-macos/cmake/retro68.toolchain.cmake \
    -DMAKEINSTALLER_TOOLS=build -DAPPLE_INSTALLER="<Installer 4.0.3.bin>" -DMAKEINSTALLER_DRIVER_FROM=<image du System 6.0.8>
cmake --build <build>
python3 -I -c 'import importlib.util as u
s = u.spec_from_file_location("a2", "prototypes/install-test/mkkit-a2.py"); a2 = u.module_from_spec(s); s.loader.exec_module(a2)
a2.write_target("<dossier>", [])'
DIST=<build>/HelloKit.hda SECONDS_RUN=95 bash prototypes/install-test/snow-install.sh <dossier> "<Installer 4.0.3.bin>" d \
    --double-click 471,180,42000 --double-click 258,148,55000 --screenshot-at 100000 --click 245,285,105000 \
    --screenshot-at 112000 --click 406,290,115000 --screenshot-at 130000 --click 377,252,140000 \
    --double-click 471,120,150000 --double-click 110,110,165000 --screenshot-at 178000 \
    --double-click 120,128,190000 --screenshot-at 205000
```

`snow-runner` exit code: 0. The table gives times in emulated seconds.

| Time | Action | Finding |
| --- | --- | --- |
| 42 s | double-click on "Hello Kit" disk | window : Hello, Hello Kit Script, Installation |
| 55 s | double-click on "Installation" | 100 s, Easy Install: "Hello 1.0, an application built with Retro68.", destination "System 6.0.8" |
| 105 s | click on "Lecteur" | “Cible” selected as the destination |
| 115 s | click on "Installer" | at 130 s, "L'installation a réussi" |
| 140 s | click on "Quitter" | back to Finder |
| 150 s, 165 s | Double-click on “Cible”, then on "Hello Folder" | 178 s, the folder contains Hello |
| 190 s | double-click on Hello | 205 s, Hello window |

The target disk, read back after the test, contains the "Desktop" file of the Finder and the "Hello Folder" folder, where Hello (`APPL`/`MIex`, resource fork of 12,586 bytes, empty data fork) is located. There is no "Installer Temp" file. Creation and modification dates are those of the source. The resource fork is the same as `Hello.bin`, except 30 bytes between positions 48 and 125. These bytes are located in the system header area (bytes 16 to 127), where the name, type and creator of the file are read after installation. It is unclear whether the Installer or the Resource Manager wrote these bytes.

Three preliminary runs established the click coordinates. On the first run, double-clicking the Installer’s position from note 14 launched Hello from the distribution disk. The Finder sorts new icons alphabetically, placing Hello before Installation. This also confirmed that Hello runs directly from that disk.

![The "Hello Folder" folder created by Installer on “Cible”, with Hello.](../captures/15-dossier-installe.png)

*The "Hello Folder" folder created by Installer on “Cible”, with Hello.*

![Hello, launched from “Cible” after installation.](../captures/15-hello-installe.png)

*Hello, launched from “Cible” after installation.*

## Lessons learned

- **Executed on the host.** A clean build of the example produces the application, script and both disks. A second build does not rewrite anything, and every change rewrites what depends on it, with Make as with Ninja. The script is built and validated without any Apple file.
- **Executed in emulation.** The disk built by `add_installer()` installs an application built by Retro68, and this application runs from the target. The Installer creates the folder given by `path`, which had not yet been tested.
- **Executed in emulation.** After installation, the system area of the resource fork header differs from the source. Resources, forks and dates are retained.
- **Executed on the host.** A CMake check must read binary bytes in hexadecimal.

## Limitations

- The tools are not yet installed. A project finds the module by `CMAKE_MODULE_PATH`, as the example, and the tools by `MAKEINSTALLER_TOOLS`. The installation in the toolchain is attached to step A8.
- The dependency file only escapes spaces and `#`: a path that contains `$` or `\` is not supported.
- The name of the disks is `<nom>.dsk` and `<nom>.hda`, with no option to change it.
- Each rebuild of the application gives it a new creation date, which Rez assigns to it. The script and disks are therefore rewritten each time.
- Make and Ninja generators only; Xcode has not been tried.
- Only one case on Snow, one installation on an empty target. Version cases, older or more recent on the target, are based on the same rules and were tested in notes 10, 13 and 14.
- Plus in System 6.0.8 only; clicks at fixed moments, verified by captures and rereading of the target.

## Hello in both editions of the Installer, 17 December 2026

The aim was to capture the same Hello kit in the French and US editions of Installer 4.0.3 before installation. The kit text stays in English. The host was macOS with Retro68 (m68k GCC 12.2.0) and project revision `d40d56b`. Mamba’s `snow-runner` ran Snow 1.6.0 (`85608d8`) with a 4 MB Macintosh Plus, ROM `4D1F8172` and US System 6.0.8.

Run the commands below twice from the repository root with the host tools built in `build`. Set `I` to the absolute path of the corresponding MacBinary file for each run. Use `TAG=fr` for the French Installer from System 7.5 and `TAG=us` for the US Installer from the Mamba kit.

```bash
set -e
D=$(mktemp -d /private/tmp/"hello-$TAG.XXXXXX")
cmake -S examples/hello -B "$D/hello" \
    -DCMAKE_TOOLCHAIN_FILE="$PWD/../Retro68-build/toolchain/m68k-apple-macos/cmake/retro68.toolchain.cmake" \
    -DMAKEINSTALLER_TOOLS="$PWD/build" \
    -DAPPLE_INSTALLER="$I" \
    -DMAKEINSTALLER_DRIVER_FROM="/Applications/Mini vMac/boot608.hda" \
    -DMAKEINSTALLER_STRICT=ON
cmake --build "$D/hello"
python3 -I -c 'import importlib.util as u, sys
s = u.spec_from_file_location("a2", "prototypes/install-test/mkkit-a2.py"); a2 = u.module_from_spec(s); s.loader.exec_module(a2)
a2.write_target(sys.argv[1], [])' "$D"
env DIST="$D/hello/HelloKit.hda" SECONDS_RUN=65 bash prototypes/install-test/snow-install.sh "$D" "$I" "$TAG" \
    --double-click 471,180,42000 --double-click 258,148,55000 \
    --screenshot-at 100000 --click 245,285,105000 --screenshot-at 112000
```

Both builds, target preparation and both emulation runs exited with status 0. At 100 seconds of emulated time, the [French edition](../captures/15-hello-installer-fr.png) showed “Installation standard” and the [US edition](../captures/15-hello-installer-en.png) showed “Easy Install”, as expected. These are the screenshots used in the two READMEs.

Snow logged `Illegal instruction at PC $00400594` at startup in both runs. The cause was not investigated. Both runs stopped before clicking Install. No target was read back and no physical Macintosh was tested.

## Revisions

| Date | Revision |
| --- | --- |
| 1 November 2026 | Initial draft. |
| 17 December 2026 | Captured Hello in the French and US editions of Installer 4.0.3. |
