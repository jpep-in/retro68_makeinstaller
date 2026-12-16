# retro68_makeinstaller

[Français](README.fr.md)

Build classic Macintosh installers for [Retro68](https://github.com/autc04/Retro68) applications on System 6, System 7 and later. Describe what to install in a YAML kit.

`InstallerScript` generates the script for Apple’s Installer. `MakeInstaller` packages the Installer, script and files into a disk image. The CMake function `add_installer()` integrates both steps into your build.

![Easy Install for Hello 1.0 in the US Installer on a Macintosh Plus](notes/captures/15-hello-installer-en.png)

[The Hello example](examples/hello/) in the US edition of Installer 4.0.3 on System 6.0.8, emulated in Snow. [Test procedure](notes/en/15-add-installer.md).

[Developer guide](#developer-guide) · [Technical notes](notes/en/README.md) · [Roadmap](ROADMAP.md) and [technical plan](PLAN.md) (both in French)

## Repository content

| Folder | Contents |
| --- | --- |
| [notes](notes/en/README.md) | studies and trials already carried out, with their method and limits; sources and links in [note 01](notes/en/01-references.md) |
| [common](common/), [tests](tests/) | shared layer of the tools in C++17 (MacBinary II, MacRoman, HFS volumes through libhfs) and its tests |
| [InstallerScript](InstallerScript/), [schema](schema/) | kits in YAML: reading, validation against their JSON Schema, Installer script written in Rez then compiled |
| [RIncludes](RIncludes/) | Rez types of the script resources, checked against the bytes of Apple's scripts |
| [functions](functions/) | 68000 code of the scripts, compiled by Retro68 during the build and built into InstallerScript: reading the version of a System resource or of a desk accessory |
| [MakeInstaller](MakeInstaller/) | distribution disk of a kit: Installer, script and files on an HFS volume, as a `.dsk` or a partitioned `.hda` image |
| [cmake](cmake/), [examples](examples/) | the CMake function `add_installer()` for Retro68 projects; `hello`, an application and its kit, from the build to the installation; `sample`, a kit that shows the keys of the schema |
| [prototypes](prototypes/) | Python study tools: script codec, MacBinary, `dcmp` 2 and 3 decompression, download from discmaster, installation bench under Snow (`install-test/`, with `invc` and rule functions in C for Retro68) |

## Developer guide

This guide describes how to build an installer for the files of a Retro68 project. Each section refers to the note that establishes the behaviour it describes.

### Requirements

Building the tools requires an installed Retro68 toolchain, which provides `Rez`, `libhfs` and the `m68k-apple-macos-gcc` compiler for the 68000 functions of the scripts. It also requires the yaml-cpp and valijson libraries, which read and validate the kits, and Python 3 for the tests. The repository does not contain Apple's Installer: the developer supplies Installer 4.0.3 in MacBinary. A `.hda` image, for a BlueSCSI or for Snow, also requires a partitioned image whose SCSI driver MakeInstaller copies.

```bash
brew install yaml-cpp valijson
cmake -S . -B build -DRETRO68_TOOLCHAIN=<Retro68 toolchain>
cmake --build build && ctest --test-dir build --output-on-failure
```

The build places `InstallerScript` and `MakeInstaller` in the `build` folder.

### Kit description

A kit is a YAML file validated by the JSON Schema [schema/v1/macinstaller.schema.json](schema/v1/macinstaller.schema.json). InstallerScript validates each kit against this schema before writing the script, and reports each error with its line and column. The editor uses the same schema: with the line `# yaml-language-server: $schema=…` at the top of the kit, CLion and Visual Studio Code (with Red Hat's YAML extension) complete the keys, show their description on hover and underline invalid values while typing ([note 12](notes/en/12-yaml-schema.md)).

The schema is versioned, and the tools print the version they follow (`InstallerScript` without arguments). The folder `schema/v1/` holds version 1.x. A minor version adds an optional key, and every kit written for version 1 stays valid; a major version, which tightens a pattern or removes, renames or requires a key, goes into `schema/v2/`, beside `v1`. A kit outside this repository names the schema by its address:

```yaml
# yaml-language-server: $schema=https://raw.githubusercontent.com/jpep-in/retro68_makeinstaller/main/schema/v1/macinstaller.schema.json
```

The kit of [examples/hello](examples/hello/kit.yaml) installs an application in a folder at the root of the target disk:

```yaml
# yaml-language-server: $schema=../../schema/v1/macinstaller.schema.json
name: Hello Kit
packages:
  - name: Hello
    easy-install-text: Hello 1.0, an application built with Retro68.
    files:
      - { name: Hello, source: Hello.bin, folder: target-disk, subfolder: Hello Folder }
```

The `name` key gives the name of the distribution disk, on which the script looks for its sources. The [examples/sample](examples/sample/kit.yaml) kit shows all the keys.

### Packages and files

Each package is a checkbox of Custom Install. It has a name, the line it shows in Easy Install, the list of the files it copies and, where needed, resources to place in the System, files to delete and an information window. A file is described by its name on the target, its source in MacBinary, its destination folder and, if needed, subfolders of that folder, separated by colons:

```yaml
packages:
  - name: Tools
    easy-install-text: My Tools 1.2
    restart: true                       # asks for a restart after installing
    files:
      - { name: My Tools, source: MyTools.bin, folder: control-panels }
      - { name: Tools Help, source: Help.bin, folder: target-disk, subfolder: My Tools:Help }
    remove:                             # deleted when the package is installed
      - { name: My Tools (old), folder: control-panels }
```

The destination folders are `target-disk`, the root of the target, `system-folder`, `extensions`, `control-panels`, `preferences`, `apple-menu-items` and `startup-items`. The Installer places each file in the special folder of the target's System, under the name that the language of that System gives it. Under System 6, all these folders are the System Folder ([note 17](notes/en/17-special-folders.md)). In every key of the kit, `folder` names a folder of the target disk; `subfolder` is always relative to it.

The `remove` key deletes files when the package is installed, for example an older version saved under another name. The `restart` key asks for a restart after the installation, when the package changes the active System Folder.

### System resources

A package can place resources in the System of the target. Each resource is described by its type, its ID, its name, its source and the location of its version:

```yaml
packages:
  - name: My Driver
    resources:
      - type: DRVR
        id: 62
        name: .ENET0
        source: MyDriver.bin
        version-at: after-driver-name   # the version follows the driver's name
        replace-by-name: true           # replaces the installed .ENET0, whatever its ID
```

The `version-at` key says where the resource holds its version: `after-driver-name` reads it after the name of a `DRVR`, `in-header` in the header of a code resource in AppleTalk's format. With `replace-by-name`, the installation replaces the resource of the same name, whatever its ID ([note 16](notes/en/16-system-resources.md)).

### Desk accessories

InstallerScript recognizes a desk accessory in a file for `apple-menu-items` that contains a `DRVR` whose name starts with a null byte:

```yaml
packages:
  - name: Clock DA
    files:
      - { name: Clock, source: Clock DA.bin, folder: apple-menu-items }
```

The Installer then places the accessory in the System before System 7, with the resources it owns, and in the Apple Menu Items folder from System 7 on. A desk accessory must be alone in its package ([note 23](notes/en/23-desk-accessories.md)).

### Protection of existing components

The installer never replaces a component newer than the kit's. This rule is the contract of section 3 of [PLAN.md](PLAN.md), checked in [note 10](notes/en/10-protection-rules.md). A file already on the target is replaced only if its `vers` 1 resource is older than the source's; a newer file, or one without `vers`, stays in place. The same rule applies to System resources, on the version read at the location that the `version-at` key gives. A source without a `vers` 1 resource is installed only where it is missing, and InstallerScript reports it with a warning. Each delivered file must therefore carry a `vers` 1 resource, and its version must advance with each release.

### Easy Install and Custom Install

Easy Install shows one line per installed package: its `easy-install-text`, or its name if the kit gives none. An empty text adds no line; it suits a package that another package's line already covers. The window shows about six lines; beyond them, the Installer ends the list with "and other software.". Bundles (`bundles`) group packages under a name and appear at the top of Custom Install, and the `easy-install-bundle` key names the bundle that Easy Install installs; a bundle's `easy-install-text` opens the window:

```yaml
easy-install-bundle: Everything
packages:
  - { name: My App, easy-install-text: "• My App version 1.0", files: [...] }
  - { name: My Driver, easy-install-text: "• My Driver version 2.1", resources: [...] }
  - { name: Driver Shell, easy-install-text: "", resources: [...] }    # no line
bundles:
  - name: Everything
    easy-install-text: Click Install to place  # opens the list of Easy Install
    packages: [My App, My Driver, Driver Shell]
```

Apple's scripts open the list with the sentence "Click Install to place", followed by one bullet per item; the example follows this layout ([note 24](notes/en/24-bundles.md)).

### Information window of a package

The `about` key creates the window that the "i" button opens in Custom Install:

```yaml
packages:
  - name: My App
    about:
      text: |
        My App shows the time. Open it from the Apple menu.
      version: "1.0"             # otherwise, the version of the first installed file
      date: 2026-11-01
      memory-kb: 64
      icon: { source: MyApp.bin, id: 128 }   # the file's icon, in colour if it has one
```

The window shows the kit's text, and the version, date, memory and icon when the kit gives them. Without a version in the kit, it shows the version of the first file that the package installs. The `icon` key copies the `ICN#`, `icl4` and `icl8` of the source file ([note 20](notes/en/20-package-information.md), [note 26](notes/en/26-disk-layout-and-messages.md)).

### Conditions on the target disk

The `min-system` key sets the oldest accepted System version. On an older target, the Installer shows a message and dims the Install button ([note 21](notes/en/21-minimum-system-version.md)):

```yaml
min-system: "6.0.7"
```

The `requires` key demands a file, at the `min-version` or later, before anything is installed. Its `message` tells the user which component to install first, and the `when-system-before` key limits the requirement to Systems older than a version. In this message, the Installer replaces `^0` with the name of the target disk; it does not do so in the lines of Easy Install:

```yaml
requires:
  - name: AppleTalk
    folder: system-folder
    min-version: "58.0"
    when-system-before: "7.0"           # checked under System 6 only
    message: "The selected disk named '^0' needs AppleTalk 58 first."
```

The `unless-present` key leaves a package out when a file is present on the target, for example a component that another component replaces. The `label` key gives the name under which the message refers to that file ([note 25](notes/en/25-target-conditions.md)):

```yaml
packages:
  - name: MacTCP
    unless-present:
      - { name: Open Transport Library, folder: extensions, label: Open Transport }
```

InstallerScript writes only one message per reason for leaving packages out, after the lines of the packages, and it leaves out an already installed package without a message.

### Splash screen

The `splash` key declares the screen that the Installer shows when it opens:

```yaml
splash:
  black-and-white: Splash.pict          # at most 433 × 220 pixels
  color: Splash colour.pict             # on screens of 16 colours or more
```

The black-and-white picture is a PICT preceded by the 512-byte header that drawing programs and ImageMagick write. The colour picture, optional, replaces it on screens of 16 colours or more; the colours of the system palette give the best result. Any text must be drawn in the picture ([note 19](notes/en/19-splash-screen.md)).

### Distribution disk

MakeInstaller writes an HFS volume named after the kit that contains the Installer, the script and the sources. It produces a `.dsk` image, or a partitioned `.hda` image when the `--driver-from` option gives it a driver, then reads the volume back before publishing it ([note 14](notes/en/14-distribution-disk.md)). The `disk` key organizes this volume ([note 26](notes/en/26-disk-layout-and-messages.md), [note 27](notes/en/27-folders-from-images.md)):

```yaml
disk:
  packages-folder: Installer Files           # folder of the packages' files
  documents: [{ name: Read Me, source: Read Me.txt }]
  folders:
    - name: Extras                            # an empty folder
    - name: NSI 1.4.5 for System 6            # filled from a disk image
      source: Network Software Installer 1.4.5.img
    - name: NSI 1.5.1 for System 7
      source: Network Software Installer 1.5.1.img
      renamed-files:
        - { from: Network Software Installer, name: NSI 1.5.1 Script }
  icons:                                      # rows of icons in the disk's window
    - [Installer, Hello Kit Script, Read Me]
    - [NSI 1.4.5 for System 6, NSI 1.5.1 for System 7, Installer Files]
    - [Extras]
```

In the kit, `source` always names a file of the build machine, looked for in the `--sources` folders; the other keys of `disk` describe the distribution disk, on which the Installer finds its files when it runs. The `packages-folder` key places the files of the packages in a folder at the root, where the script looks for them. A `.txt` document in UTF-8 becomes a TeachText document in MacRoman; any other document is read as MacBinary.

A folder of the `folders` key is empty, or holds the volume of a disk image: a raw HFS image (`.img`, `.dsk`), a Disk Copy 4.2 image, a partitioned image (`.hda`, its first HFS partition), or one of these in MacBinary. MakeInstaller recognizes the format from the file's content, not from its extension, and refuses an archive, which must be expanded first. The files at the root of the volume go into the folder, the Finder's Desktop files left out, and the folders of the volume go into a subfolder that bears the volume's name. This is how another installer runs from the folder: Apple's Installer looks for its sources on a disk with that name, or in a folder of that name beside it. A file that bears the volume's name, such as the script of Network Software Installer 1.5.1, would take the name of that subfolder. The `renamed-files` key gives a file at the root of the volume another name: `from` is its name on the volume, `name` its name in the folder, as `name` is the name on the disk everywhere in the kit. Only these files can be renamed: what lies in the subfolder is looked for by its path, by the script copied with it. The copied files keep their dates and their Finder information, which a script checks.

The `icons` key arranges the icons of the root, from top to bottom and from left to right, and every item of the root must appear in it. These names are the names on the disk: the Installer keeps the name of its MacBinary header, "Installer" for Apple's, whatever the name of the file given to `--installer`, and the script takes the name of its file without the `.bin` extension. The windows open by icon, sized to their rows. The files of the packages are arranged three per row in their folder; in a folder filled from an image, the Installer, the script and the Read Me come first, and the subfolder of the sources last.

### Command-line build

```bash
build/InstallerScript kit.yaml -o "Hello Kit Script.bin" --sources <folder of the sources>
build/InstallerScript --check "Hello Kit Script.bin"
build/MakeInstaller kit.yaml --installer "Installer 4.0.3.bin" --script "Hello Kit Script.bin" \
    -o "Hello Kit.dsk" --sources <folder of the sources> [--size 800K] [--depfile <file>]
build/MakeInstaller ... -o "Hello Kit.hda" --driver-from <partitioned image>
```

Both tools look for relative sources in each `--sources` folder, in order, and otherwise beside the kit. InstallerScript writes the Rez source of the script beside the script, or where `--rez` says. The `--check` option checks an existing script against the rules of [note 13](notes/en/13-script-generation.md). Without `--size`, MakeInstaller gives the volume the smallest size that holds the files, with a minimum of 800 KB.

InstallerScript exits with code 0 on success, 1 if Rez fails, 2 if the script breaks its rules and 3 if an input is invalid. MakeInstaller exits with code 0 on success, 2 if the script no longer matches the kit or its sources and 3 if an input is invalid.

### CMake integration

The `add_installer()` function ties InstallerScript and MakeInstaller to the build of a Retro68 project:

```cmake
list(APPEND CMAKE_MODULE_PATH <retro68_makeinstaller>/cmake)
include(add_installer)
add_application(Hello hello.c hello.r CREATOR MIex)
add_installer(HelloKit KIT kit.yaml SCRIPT "Hello Kit Script.bin" DEPENDS Hello_APPL)
```

The path of Apple's Installer, like the path of the tools, is a CMake cache variable that belongs to the build machine, never to the project. The following configuration builds the Hello example with both disks:

```bash
cmake -S examples/hello -B build-hello \
    -DCMAKE_TOOLCHAIN_FILE=<Retro68 toolchain>/m68k-apple-macos/cmake/retro68.toolchain.cmake \
    -DMAKEINSTALLER_TOOLS=$PWD/build \
    -DAPPLE_INSTALLER="$HOME/Mac/Installer 4.0.3.bin" \
    -DMAKEINSTALLER_DRIVER_FROM="$HOME/Mac/boot608.hda"
cmake --build build-hello
```

The `HelloKit_INSTALLER` target then writes the script, then `HelloKit.dsk` and `HelloKit.hda`, in the build folder. The `DISKS` argument chooses the disks, such as `DISKS hda` for a partitioned image alone. Each output is written again when a file it is made from changes: the kit, a source, a document or an image of the disk, the Installer or a tool. Without `APPLE_INSTALLER`, the target writes the script only; without InstallerScript and MakeInstaller, there is no target, and the configuration goes on. The `MAKEINSTALLER_STRICT` option turns both cases into configuration errors ([note 15](notes/en/15-add-installer.md), [note 27](notes/en/27-folders-from-images.md)).

The build folder of the tools holds a copy of the module. A project whose installer is optional, because most of the people who build it have neither the tools nor the files it installs, includes it from there:

```cmake
list(APPEND CMAKE_MODULE_PATH "${MAKEINSTALLER_TOOLS}")
include(add_installer OPTIONAL RESULT_VARIABLE have_add_installer)
if(have_add_installer)
    add_installer(MyKit KIT installer/kit.yaml SIZE 4M DISKS hda DEPENDS MyApp_APPL)
endif()
```

### Verification

An installer is checked by opening the Installer from the Finder, with the distribution disk attached beside the target disk. The bench in [prototypes/install-test](prototypes/install-test/) automates this trial under Snow; its method is described in notes 07 to 10. The target disk must be read back only after it is unmounted or the Macintosh is shut down, because its last writes may stay in the volume's cache. When a package depends on the presence of Open Transport, the trial also covers a target that has it.

## License

The project’s code and documentation are licensed under the [GNU GPL version 3 or later](LICENSE) (`GPL-3.0-or-later`).

You supply Apple’s Installer. The [provenance register](PROVENANCE.md) (in French) documents the sources of the files and screenshots.
