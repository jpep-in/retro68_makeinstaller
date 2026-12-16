# 06 · Retro68 tools, disk images and naming

[Français](../06-retro68-outils-et-nommage.md) · [All notes](README.md)

Status: found in Retro68 sources (local clone, last `83b9c8d2c5` commit of 20 November 2025).

## Host languages and tools

- Retro68-specific host tools are in C++17 with Boost, compiled during the native phase. Only `Rez` and `ResInfo` executables are installed. Neither `RezLib` nor `ResourceFiles` are exported. `libhfs.a` and `hfs.h` are installed in the toolchain. No Retro68-specific Python tool (the 51 Python files tracked are in `gcc/`); Bash to build the toolchain; Ruby in the Multiversal submodule; `hdisk.pl` comes from hfsutils.
- Installed tools (excluding compilers and hfsutils): `Rez`, `ResInfo`, `ConvertObj`, `Elf2Mac`, `MakePEF`, `MakeImport`, `ConvertDiskImage`, `LaunchAPPL`.
- Libraries: `RezLib` (parser and compiler for `.r` files, Boost.Wave, Bison); `ResourceFiles` (reading and writing of MacBinary, AppleSingle, AppleDouble, native and Basilisk files; writing but not reading `.dsk` images via libhfs). Its representation keeps only type, creator, decoded resources and data fork: name, dates, flags of the Finder and original bytes of the resource fork are lost to rewriting; the MacBinary writer takes the current time even when `SOURCE_DATE_EPOCH` is set (observed in `ResourceFile.cc`, lines 78-97). Rez accepts two statements of the same type and ID without a message and only keeps the second one; it copies UTF-8 bytes from strings as they are, but accepts `\0x8E` and `\$8E` escape sequences (executed on host, October 31, 2026).
- Rez templates: `libretro/Retro68APPL.r`, `RetroPPCAPPL.r`, `RetroCarbonAPPL.r`, `Retro68.r`.
- `ConvertDiskImage` converts an existing image (Disk Copy, ADC decompression) to a raw image; it does not create a volume.

## Writing a disk image

`add_application()` ([cmake/add_application.cmake](https://github.com/autc04/Retro68/blob/master/cmake/add_application.cmake)) calls Rez with `-o nom.bin` and `--cc nom.dsk --cc nom.APPL --cc %nom.ad`, and then declares target `nom_APPL`. `--cc` writes other representations of the same file, chosen by the extension.

For `.dsk`, `ResourceFile::write()` ([ResourceFiles/ResourceFile.cc](https://github.com/autc04/Retro68/blob/master/ResourceFiles/ResourceFile.cc)):

1. calculates the size: the two forks plus 20 kB, rounded up to a multiple of 800 KB;
2. formats the volume with `hfs_format`, named after the file name without extension (27 characters maximum);
3. creates a single file at the root by `hfs_create`, with type and creator, and writes both forks.

No folders, no multiple files, no dates, no Finder flags.

Rez processes `--copy` inputs before other inputs. A comment in `add_application.cmake` warns that this can preserve the wrong `SIZE` resource.

## Naming

- Verb followed by its object, in CamelCase, for the tools that produce: `MakePEF`, `MakeImport`, `ConvertObj`, `LaunchAPPL`.
- Short name for an iconic tool: `Rez`, `ResInfo`, `Elf2Mac`.
- Prefix `Retro`/`Retro68` for project-specific tools.
- CMake: `add_<chose>()` in `cmake/<nom>.cmake`.

Names selected for this project: `InstallerScript` (generator of script resources, as in Rez), `MakeInstaller` (full package), `add_installer()` (CMake), `InstallerScriptTypes.r` (Rez definitions), and `RetroInstaller` for a possible standalone installation assistant.

## Revisions

| Date | Revision |
| --- | --- |
| 30 October 2026 | Initial draft. |
| 31 October 2026 | Corrections after rereading: Python in `gcc/`, no support for reading `.dsk` images, limits of `ResourceFiles` and Rez. |
