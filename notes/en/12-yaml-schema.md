# 12 · Validating YAML kits with JSON Schema

[Français](../12-kit-yaml-et-schema.md) · [All notes](README.md)

Host: macOS, CLion 2025.3.1; Apple clang 17.0.0, CMake 4.3.3; yaml-cpp 0.9.0 and valijson 1.1.3 installed by Homebrew. Status: compiled and executed on the host; the user tested completion in CLion. Date: 31 Oct 2026. Step A4 of [ROADMAP.md](../../ROADMAP.md), first part.

## Purpose

Describe what to install without writing a `.r` script, assigning resource IDs or specifying rules by hand. The editor should provide completion and validation without an extra plug-in. InstallerScript should validate the kit against the same schema.

## Choice of format

| Format | Completion and help in CLion without a plug-in | File refers to its schema | Parser |
| --- | --- | --- | --- |
| Project-specific language | No | — | requires a new parser |
| XML + XSD | yes | yes | libxml2, delivered with macOS, which also validates |
| JSON + JSON Schema | yes | yes (`$schema`) | requires a parser; no comments |
| TOML + JSON Schema | yes | no : configure the association in the IDE | requires a parser |
| **YAML + JSON Schema** | **yes** | **yes** : `# yaml-language-server: $schema=…` | yaml-cpp and valijson |

In CLion 2025.3.1 the bundled YAML and TOML plugins use JSON Schema for completion and help. The JSON plugin recognises the YAML comments `# yaml-language-server: $schema=…` and `# $schema: …`. We found no equivalent TOML directive. After testing the example in CLion the user chose YAML for its wider use today compared with XML. Updating CLion restored the missing `name` suggestion for new list items.

## Schema and example

- [schema/v1/macinstaller.schema.json](../../schema/v1/macinstaller.schema.json) (JSON Schema draft-07): kit name, minimum System version, packages; for each package, description, restart, files to copy (Macintosh name, MacBinary source, folder, subfolders) and files to delete. The folder is selected from a closed list (`extensions`, `control-panels`, `application`...). Each field carries a description, displayed as help by the editor. Versions are strings: an unquoted `7.0` is reported.
- [examples/sample/kit.yaml](../../examples/sample/kit.yaml): an example kit.

## Reading and Validation

[InstallerScript/kit.cpp](../../InstallerScript/kit.cpp) parses the kit with yaml-cpp. At build time the tool embeds the same schema the editor uses. The validator, valijson, reports paths as JSON Pointers. The tool maps each path to the offending value’s location (`fichier:ligne:colonne`, meaning file, line and column). It uses the same location information when a name or text cannot be converted to MacRoman.

Implementation details:

- The valijson YAML adapter treats scalars as text. Validation uses weak type constraints, which accept `true` and `false` as booleans and refuse `yes`, as YAML 1.2;
- valijson also reports each enclosing object and list ("Failed to validate item #0 in array"); only the first error in the chain is kept.

```bash
brew install yaml-cpp valijson
cmake -S . -B build -DRETRO68_TOOLCHAIN=<toolchain Retro68>
cmake --build build && ctest --test-dir build --output-on-failure
build/InstallerScript examples/sample/kit.yaml
```

CMake finds Homebrew packages without additional options. Compilation without warning; `ctest`: 1 test out of 1 successful.

| Fault in kit | Message |
| --- | --- |
| `folder: extention` | `kit.yaml:6:43: folder: Failed to match against any enum values.` |
| `source` absent | `kit.yaml:6:9: Missing required property 'source'.` |
| unknown key `reboot` | `kit.yaml:4:5: Object contains a property that could not be validated … 'reboot'.` |
| `restart: yes` | `kit.yaml:5:14: restart: Value type not permitted by 'type' constraint.` |
| name with Japanese character | `kit.yaml:4:11: "Café 日" has a character that MacRoman cannot represent` |
| broken YAML syntax | `kit.yaml:2:1: end of sequence flow not found` |

These cases are checked by the unit test, with the expected line and column. A deliberately false column in the test causes it to fail. The expected columns were calculated separately, on the text of the kit.

## Lessons learned

- **Found on the host.** CLion completes, documents and checks a YAML kit from the schema in its first comment, without extension.
- **Executed on the host.** The same schema, embedded in InstallerScript, refuses the same errors, with their location in the file.
- **Executed on the host.** The two added dependencies (yaml-cpp, MIT; valijson, BSD-2) install through Homebrew and CMake finds them without configuration.

## Limitations

- Initially InstallerScript only read and validated kits. It now generates scripts that enforce the protection rules ([note 13](13-script-generation.md)) and requires `-o SCRIPT.bin`.
- The messages are those of valijson, in technical English; the list of permitted values is not recalled (the editor shows it).
- An unquoted `7.0` is accepted by the tool as the `7.0` text, while the editor reports it.
- Unverified yaml-cpp and valijson Linux packages; VS Code requests the YAML Red Hat extension.

## Revisions

| Date | Revision |
| --- | --- |
| 31 October 2026 | Initial draft. |
| 31 October 2026 | Note 13: InstallerScript now writes the script and requests `-o`. |
| 4 November 2026 | Schema moved to `schema/v1/`, version 1.0. |
