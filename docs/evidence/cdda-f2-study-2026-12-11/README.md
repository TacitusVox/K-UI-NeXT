<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: the F-2 study (the reader through a program hand-over)

For [`docs/cdda-f2-handover-spec.md`](../../cdda-f2-handover-spec.md),
11 December 2026 (CST). Host only. Nothing here ran on a console.

No game bytes are in this folder. It holds scripts, ids, titles, file
names, sizes, addresses, hashes and group letters. The owner's programs
were read in place and never copied. A strings look at three launchers
was made in the session; its output is program text and was not kept.

| File | What it is |
|---|---|
| `tables.txt` | The scripts' outputs, sections A to D |
| `inventory_scan.py` | Reads each bundle's `startup-info.json` (the disc's file list) and the corpus record. Writes one row a disc to a scratch file: the boot file, whether `GINSU.INI`, `GINXFER.BIN` and `GINRESET.BIN` are in the root, and the program-like files of 64 KiB or more |
| `launchers.py` | Section A: the counts, the launcher-shaped discs, the discs that keep the transfer program, and the menu and demo discs |
| `handover_today.py` | Section B: what K-UI's launch check says today for the hand-over discs |
| `SHA256SUMS` | Checksums of the files above and of this README |

## Sections of `tables.txt`

- **A.** The 426 file lists. A disc has the launcher shape when its root
  holds `GINSU.INI` and its boot file is under 600,000 bytes. The size
  line is this study's own cut, to sort the lists; no code uses it.
- **B.** The groups are those of
  `docs/evidence/cdda-groups-b-d-after-e1/groups.py`, on the stored
  production run of the F-1 study (K-UI `1ea24df141e9`'s rule set).
  "Admitted" means a record and no pool refusal. The track map is a
  separate check: it refuses Rogue Spear whatever this table says.
- **C.** The two low readers of the installed CD music reader
  `2169b7ca8619`, from the linked files of round 3's build recipe
  (`docs/evidence/cdda-bd-round/build.sh`), with `sh-elf-size -A`.
- **D.** The US Unreal Tournament game program on the host, with the F-1
  evidence's tools (`../cdda-f1-study-2026-12-11/`): `g3_prod` is K-UI's
  production launch check; `g3_rows` writes the record file; `admits` is
  K-UI's reader-admission check against the installed reader's packaged
  bytes; `stage_replay` runs that reader's stage checks, built on the
  host from the source, on the record. The stack pointer given to
  `stage_replay` was the boot stack, not a modelled one.
  - D5 describes the disc's `GINSU.INI`: the file names and the track
    number it gives. Its text is not copied.
  - D6 is the disc's identities: CRC32 and SHA-256 of the bundle's
    `IP.BIN` and boot file and of the owner's `UTDC.BIN`, made with
    `python3 -I` (zlib and hashlib), beside the console's own launch
    record of 6 December for the same disc.
  - D7 is a search of the installed reader's packaged bytes for the
    32 bytes of `UTDC.BIN`'s SHA-256.

## Running it again

From the repository root. `BUNDLE` is the unpacked CD-audio bundle of
20 November (the folder with `library.json` and `games/`). `OUT` is a
scratch folder. `RUN.json` is `runs/prod.json` of the F-1 evidence's
`rerun.sh`. `UTDC.BIN` is the owner's US game program.

```bash
python3 -I docs/evidence/cdda-f2-study-2026-12-11/inventory_scan.py BUNDLE/games docs/evidence/cd-audio-corpus-2026-11-20/games.json OUT/inventory.json
```

```bash
python3 -I docs/evidence/cdda-f2-study-2026-12-11/launchers.py OUT/inventory.json RUN.json docs/evidence/cdda-groups-b-d-after-e1
```

```bash
python3 -I docs/evidence/cdda-f2-study-2026-12-11/handover_today.py RUN.json docs/evidence/cdda-groups-b-d-after-e1
```

Section D, with the tools `rerun.sh` builds into its scratch folder `F1`:

```bash
F1/g3_prod UTDC.BIN 1ff 8ced3728
```

```bash
F1/g3_rows UTDC.BIN 1ff 8ced3728 OUT/utus
```

```bash
F1/admits docs/evidence/cdda-bd-round/retail-native-cdda-2169b7ca8619.kui OUT/utus.wire
```

```bash
F1/stage_replay UTDC.BIN OUT/utus.wire OUT/utus.digest 8ced3728 8c00f400
```

## Limits

- Section A reads file lists only. Whether a program-like file is a
  program was not checked.
- The second programs of the discs (the game behind a launcher, the
  parts of a menu disc) are not on hand, except the US Unreal Tournament
  game program. No other second program was read.
- No independent review was run.
