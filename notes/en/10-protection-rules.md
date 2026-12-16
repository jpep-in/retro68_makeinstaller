# 10 · A0 protection rules for equal versions and missing `vers` resources

[Français](../10-contrat-a0-meme-version-et-sans-vers.md) · [All notes](README.md)

Test setup: Snow v1.5.0 via `snow-runner` from the Mamba repository (`6c3ac65` revision), launched by [snow-install.sh](../../prototypes/install-test/snow-install.sh); 4 MB Macintosh Plus ROM `4D1F8172`, System 6.0.8 in English ("System 6.0.8" volume); French Installer 4.0.3 (System 7.5) from the test collection. Status: executed on the host and in emulation; nothing was tested on hardware. Date: 31 Oct 2026. Step A0 of [ROADMAP.md](../../ROADMAP.md).

## Purpose

On October 31, 2026, the user decided the two cases that [Note 09](09-packages-and-invc.md) left open:

- In Custom Install, a component of the same version is offered for repair; only a strictly newer component is hidden;
- If a file lacks a `vers` resource, leave it untouched, omit the package and display a message.

These tests check that the built-in clauses of Installer 4.0.3 implement both decisions without custom code in Easy Install and Custom Install.

## Method

[mkkit-a2.py](../../prototypes/install-test/mkkit-a2.py) `policy` case: two packages, "Payload" (source version 2.0, atom `$E093` compared with `vers` 1) and "Notes" (without version, always proposed). The target contains, as appropriate, a “Payload” file containing “OLD…”, dated 2000, with or without `vers`.

The global framework 765, evaluated before the other two, gathers the facts about the target, in order:

| Rule | Clauses | Assertion |
| --- | --- | --- |
| 1500 | `checkFileContainsRsrcByID` (`'vers'` 1) | 3001, `vers` present |
| 1501 | `checkFileDataForkExists` | 3002, file present |
| 1502 | `checkFileRsrcForkExists` | 3002 |
| 1503 | `checkFileVersion` `$02008001` (source plus one) | 3003, strictly more recent |
| 1504 | `checkFileVersion` `$02008000` | 3004, up to date |
| 1505 | `checkAnyAssertion` 3002, `checkAnyNonAssertion` 3001 | 3005, present without `vers` |

Easy Install (framework 1, `pickFirst`): if 3005, message "Payload is present without a version: left as it is." and Notes alone; otherwise if 3004, message "Payload is up to date." and Notes alone; otherwise Payload and Notes. Custom Install (framework 766, `pickAll`): Payload if no 3003 or 3005, then Notes.

Each trial captures the screen of Easy Install, switches to Custom Install, captures the list, ticks the first checkbox, clicks on "Installer", then on "Quitter":

```bash
KIT_WORK=<dossier> MKKIT=mkkit-a2.py READ="Payload Notes" \
CLICKS="--screenshot-at 62000 --drag 134,63,134,84,64000 --screenshot-at 72000 --click 38,98,74000 --screenshot-at 76000 --click 406,290,78000 --screenshot-at 90000 --click 377,252,96000 --screenshot-at 106000" \
bash prototypes/install-test/run-cases.sh "<Installer 4.0.3.bin>" c \
    "a0 policy absent" "a1 policy 02008000" "a2 policy 03008000" "a3 policy novers" "a4 policy 01008000"
```

`snow-runner` exit code: 0 each time (timeout).

## Results

| Case | Payload on target | Easy Install screen | Custom List | After Custom Install of the first checkbox |
| --- | --- | --- | --- | --- |
| a0 | absent | « Payload 2.0 and Notes » | Payload, Notes | Payload 2.0 installed |
| a1 | `vers` 2.0, "OLD" content | « Payload is up to date. » | Payload, Notes | Reinstalled Payload ("NEW" content), without dialog |
| a2 | `vers` 3.0 | « Payload is up to date. » | Notes | Notes installed, Payload 3.0 intact |
| a3 | without `vers`, without resource fork | « Payload is present without a version: left as it is. » | Notes | Notes installed, content of Payload intact; **resource fork created** (see below) |
| a4 | `vers` 1.0 | « Payload 2.0 and Notes » | Payload, Notes | Payload replaced by 2.0 |

### Resource fork created by the rules

In case a3 the contents of Payload were intact, but the file had gained a 286-byte resource fork containing an empty resource map. Its modification time was 12:00:48 in emulated time, before the first click, during rule evaluation. To isolate the clause responsible, each run used just one rule in the global framework (`--only`) and the same initial target without `vers` or a resource fork. These runs used Easy Install only and clicked “Quitter” in the main window at 64 s.

```bash
KIT_WORK=<dossier> MKKIT=mkkit-a2.py SECONDS_RUN=90 CLICKS="--screenshot-at 60000 --click 406,253,64000 --screenshot-at 75000" \
bash prototypes/install-test/run-cases.sh "<Installer 4.0.3.bin>" q \
    "g1500 policy novers --only 1500" "g1501 policy novers --only 1501" ...
```

| Rule alone | Clause | Payload after trial |
| --- | --- | --- |
| all (a3) | — | 286-byte resource fork created, modification date changed |
| 1500 | `checkFileContainsRsrcByID` | **fork created, date changed** |
| 1501 | `checkFileDataForkExists` | intact |
| 1502 | `checkFileRsrcForkExists` | intact |
| 1503 | `checkFileVersion` | **fork created, date changed** |
| all, target absent (z0) | — | no file created |

The first runs timed out without clicking “Quitter”. They appeared to leave the disk unchanged because the writes were still in the volume cache. For these trials we inspected the image only after the Installer had quit.

With `--guard`, rules 1500, 1503 and 1504 begin with `checkFileRsrcForkExists`; a rule ends with its first false clause:

| Case | Target | Observed |
| --- | --- | --- |
| h3 | without `vers` or resource fork | intact (size, dates); message "present without a version" (capture below) |
| h1 | `vers` 2.0 | proposed and re-installed, as a1 |
| h2 | `vers` 3.0 | hidden, only Notes installed, as a2 |

![Case h3: file without `vers` left as is, Easy Install message.](../captures/10-sans-vers-intact.png)

*Case h3: file without `vers` left as is, Easy Install message.*

## Lessons learned

- **Executed in emulation.** Evaluating `checkFileContainsRsrcByID` or `checkFileVersion` on an existing file without a resource fork creates an empty fork and changes the modification date, even before installation. Neither clause creates a missing file. Checking `checkFileRsrcForkExists` first prevents this change.
- **Executed in emulation.** Both decisions are written with the standard clauses: no code is required for a file that is versioned in `vers` 1.
- **Executed in emulation.** The Installer evaluates global framework 765 first. Frameworks 1 and 766 can both use its assertions.
- **Executed in emulation.** `checkFileVersion` compares all four version bytes. A target at `$02008000` falls below `$02008001` (a1), while `$03008000` exceeds it (a2). Setting the threshold to the source version plus one therefore tests for a strictly newer target.
- **Executed in emulation.** Custom Install reinstalls a matching version without prompting. The dialog in note 09 appears only when the installed version is newer.

## Limitations

- One file, Plus in System 6.0.8 only.
- Untested clauses on a file without resource fork: `checkFileRsrcForkExists` after another clause, `checkFileCountryCode`, `checkFileContainsRsrcByName`; they are also assumed to be able to create the fork, and the profile applies the same guard to them.
- Locked file or write-protected volume not tested.
- `checkFileDataForkExists` has only been tried on files whose data fork is not empty.

## Revisions

| Date | Revision |
| --- | --- |
| 31 October 2026 | Initial draft. |
