# 11 · MacBinary II and HFS volumes

[Français](../11-couche-fichier-macbinary-hfs.md) · [All notes](README.md)

Host: macOS, Apple clang 17.0.0, CMake 4.3.3, libhfs from the Retro68 toolchain built from the `83b9c8d2c5` revision. Status: compiled and executed on the host; nothing was tested in emulation or on hardware. Date: October 31, 2026. Step A3 of [ROADMAP.md](../../ROADMAP.md).

## Purpose

The C++17 file layer must reject invalid MacBinary II input and round-trip valid files through an HFS volume using libhfs. It must preserve both forks, type, creator, Finder flags, icon position, lock state and raw dates.

## Code

| File | Role |
| --- | --- |
| [common/macbinary.h](../../common/macbinary.h), [.cpp](../../common/macbinary.cpp) | `MacFile` ; read MacBinary II or III (zero bytes, name length, header CRC, forks within file limits); write MacBinary II |
| [common/macroman.h](../../common/macroman.h), [.cpp](../../common/macroman.cpp) | UTF-8 to MacRoman conversion and HFS name validation (1–31 bytes, up to 27 for a volume name, no colons) |
| [common/hfsvolume.h](../../common/hfsvolume.h), [.cpp](../../common/hfsvolume.cpp) | formatting an image, writing and reading a file at the volume root |
| [tests/unit-tests.cpp](../../tests/unit-tests.cpp) | layer test, launched by CTest |
| [tests/hfs-roundtrip.cpp](../../tests/hfs-roundtrip.cpp) | verification tool: `write`, `check`, `same` |
| [tests/crosscheck-hfsutils.py](../../tests/crosscheck-hfsutils.py) | cross-check with hfsutils |

Choice:

- **Raw dates.** libhfs converts HFS dates to Unix time by subtracting the host's time zone offset, calculated with the current daylight saving setting for all dates (`calctzdiff`, `data.c`). The process sets `TZ=UTC0` before any call to libhfs: the offset becomes zero and the HFS value passes as is.
- **Type and creator** are installed by `hfs_setattr` after writing forks, with dates and locking: `hfs_create` takes them as C strings that a null byte would cut, and closing the file returns the date of modification to the current time.
- **Failed to write** (full volume, name taken): the partial file is deleted.
- **Names.** All name comparisons use the case-insensitive libhfs catalog comparison. There is no separate bytewise comparison. The code rejects decomposed Unicode names (see `shortcut:`).

## Building and testing

```bash
cmake -S . -B build -DRETRO68_TOOLCHAIN=<toolchain Retro68>
cmake --build build && ctest --test-dir build --output-on-failure
```

The build produced no warnings (`-Wall -Wextra -Wpedantic`). The single `ctest` test passed.

The test checks:

- MacRoman: conversion of "Système", round trip of all 255 nonzero bytes, refusal of a non-MacRoman character, a broken UTF-8 sequence, a 32-character name, or a name containing a colon;
- MacBinary round trips with fork lengths of 0, 1, 127, 128, 129 and 100,000 bytes. Invalid CRCs, a nonzero byte at offset 74 and truncated files must be rejected.
- 800 KB volume: five files (empty forks, data fork alone, a 513-byte resource fork alone, two forks of 100,000 and 511 bytes, a 31-character name with accents), dates 0, `$FFFFFFFF`, winter and summer, `$FFFF` flags, negative position, zero type, locked file; writing, unmounting, remounting read-only, equality of each field; refusal of "EMPTY" next to "Empty"; refusal of a file larger than volume, without partial file left;
- raw dates in the image itself: `$A5A5A5A5` and `$5A5A5A5A` must be in the catalog.

An independent check exposed a blind spot. Without the UTC setting, the round trip still passed under `TZ=Europe/Paris` because libhfs reversed its own conversion on readback. The dates on disk were wrong. Checking the raw bytes caught both errors. Restoring the UTC setting made the test pass.

## Independent check with hfsutils

hfsutils (`hformat`, `hcopy -m`) reads and writes the MacBinary with its own code, on the same libhfs. The 19 MacBinary files of the user’s collection (eight Installers, eight scripts, three System files and System Supplements, up to 1.1 MB of resources) go in both directions:

```bash
python3 -I tests/crosscheck-hfsutils.py <toolchain Retro68> build <dossier vide> <corpus>/*/*.bin
```

| Direction | Result |
| --- | --- |
| `hfs-roundtrip write`, reread by us | 19 identical files |
| `hfs-roundtrip write`, extraction by `hcopy -m` | 19 identical files, field by field |
| `hformat` and `hcopy -m`, read by `hfs-roundtrip check` | 19 identical files, `hasBeenInited` apart |

Six pairs of volumes: files with the same Macintosh name (six "Installation", two "System"...) go on separate volumes. Exit code: 0.

By copying to the volume, `hcopy -m` erases the `hasBeenInited` flag (`$0100`), as MacBinary II recommends so that the Finder will replace the icon; this was the case with four files (Installation of DaynaPORT and NSI, two scripts). Our copy keeps all flags; the choice of flags to erase belongs to MakeInstaller (Step A5). For this direction of the test the script clears that flag in the expected result before comparing.

## Lessons learned

- **Executed on the host.** The forks and catalog information of a MacBinary II file pass over an HFS volume and return without loss, as verified byte for byte and with an independent reader.
- **Executed on the host.** A libhfs round trip hides time zone shifts. Using UTC eliminates the shift. Verification requires inspecting the bytes on disk or using a second tool.
- **Executed on the host.** Hfsutils erases `hasBeenInited` by copying.

## Limitations

- Files at root only: folders will come with MakeInstaller (A5), along with partitioned images and the choice of flags to erase.
- MacBinary I refused (no CRC); the Get Info comment of MacBinary is not copied.
- Volume of at least 800 KB: libhfs refuses to format smaller.
- The creation and backup dates of the volume are set to the current time.
- No volume produced here has yet been mounted by an emulated Macintosh.

## Revisions

| Date | Revision |
| --- | --- |
| 31 October 2026 | Initial draft. |
