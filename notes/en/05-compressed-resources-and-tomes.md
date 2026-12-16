# 05 · Compressed resources and tomes

[Français](../05-ressources-compressees-et-tomes.md) · [All notes](README.md)

Status: Tests ran on the host and under QEMU. Tome decompression failed.

## Compressed resources

System 7.0 to 7.5.5 and Apple system scripts contain compressed resources. Observed: they start with `A8 9F 65 72`, followed by a header length (`$0012`), a header version (8 or 9), an attribute byte (1), and then the four-byte decompressed length.

- **Version 8** (7.0.1 and 7.1 system scripts): working buffer byte, expansion buffer byte, two-byte decompressor ID (0: `dcmp` 0), 2 bytes unused. Undecoded.
- **Version 9** : two-byte decompressor ID, then 4 bytes of parameters.
  - `dcmp` 2 (System 7.0 to 7.1): one unused word, table size minus one, one byte of flags (bit 0: stream-specific table, bit 1: marked data). Decoded by [prototypes/dcmp2.py](../../prototypes/dcmp2.py). In the marked data, each flag byte describes eight items, most significant bit first. A set bit selects a one-byte index into the word table. A clear bit indicates a literal word. Streams without their own table use 512 bytes at offset `$D6` in the System 7.1 `dcmp` 2 resource; the offset was found by comparing the result with the uncompressed `.MPP` of 7.5.3.
  - `dcmp` 3 (System 7.5 to 7.5.5): an LZ and Huffman decompressor in 7,696 bytes of 68000 code. [prototypes/dcmp3-qemu.py](../../prototypes/dcmp3-qemu.py) runs the original Apple code on a bare 68040 emulated by `qemu-system-m68k`. The disassembly indicates an entry point at offset `$20`, a one-word result and three long parameters in Pascal order (source = resource + 18, destination, resource header).

Validation: the `.MPP` name must reappear at the `$12` offset of the uncompressed driver, followed by a version and its string. Reverified results on the corpus: `.MPP` of 7.1 → 57.0.4, 7.5 → 58.1.3.

For MakeInstaller, these decompressors are only used to read Apple files; the scripts and files produced need not be compressed.

## Installer 4 tomes

Installers of 7.5, 7.5.1, 7.5.3, 7.5.5 and 7.6 store their files in `idcp` and `kakc` ("Installation 2ème partie", "Tome d'installation"...) archives. Observed in "Installation 6ème partie" of 7.5:

- header: `6B 63 00 01 00 00 00 10 00 00 07 FA 00 00 80 00`, then a likely number of entries (`$24`);
- Each 128-byte file entry starts at `$80 × k`. The name is a Pascal string at `+$2A`, followed by the type at `+$4A`, creator at `+$4E` and dates. Each fork has a length, offset, compressed size and checksum. The resource fork fields start at `+$70`.
- Example: EtherTalk Phase 2 (`adev`/`et20`), 15,250-byte resource fork, `$4D67` offset, 7,589 bytes compressed.

The data do not decompress with `dcmp` 3 (test under QEMU). The 4.0.3 SDK contains InstaCompOne, the compression and disk-splitting tool; its guide is to be read before any other attempt.

## Revisions

| Date | Revision |
| --- | --- |
| 30 October 2026 | Initial draft. |
