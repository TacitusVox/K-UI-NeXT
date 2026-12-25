<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: room round 2, three worker buffers share one block (delivery)

Built and packaged 12 December 2026 (CST). Run on the console the same
day: all four games played and saved their reports
([Console result](#console-result-12-december-2026)). **Accepted by the
owner 12 December.**

- Spec: [cdda-room-round-2-spec.md](cdda-room-round-2-spec.md), written
  9 December against reader `116aa23527c4`; re-based here on the
  accepted reader `5e4a7842d3c6`.
- Build checks: [evidence/cdda-room-round-2-build](evidence/cdda-room-round-2-build/README.md).
- The owner's words: "Build room round 2 on Opus High and package it,
  please" and "Yes, run the independent read before packaging".

## What changed

One file: the CD music reader. K-UI stays `70cec325e38a`; every other
reader keeps its bytes.

- Commits: `99d6c6eb` (switch `TOY_CDDA_SHARE`, needs `TOY_CDDA_SLIM=1`:
  the worker's chain copy `captured` and arm's `protected_ranges` become
  members of the report's 4 KiB union `issued_chain_storage`;
  `src/loader/vmu_native_passive.c` and the Makefile only), `03841c42`
  (tests only: `tests/test_toy_cdda_share_linked.py` with `--self-test`)
  and `1c2ef776` (the reader-inputs record).
- The new reader [count]: build `99d6c6eb6b93`, 364,140 bytes, SHA-256
  `81a6e354487ccfff277b1e975f68922da288633afa01b2b17b399fca444ee1fd`,
  payload CRC32 `066693A1`. Kept as
  `evidence/cdda-room-round-2-build/retail-native-cdda-99d6c6eb6b93.kui`.
- Recipe: `5e4a7842d3c6`'s plus `TOY_CDDA_SHARE=1`.
- The worker's room [count]: variables 0x3DC0 → 0x2BC0, their end
  AC110840 → AC10F640; **free below the stack 4 → 4,612 bytes.** Code,
  read-only data, data and the stack (1,984 bytes) unchanged. Stage end
  8CED5228, unchanged.

## Checks

From the build record [program, count]:
- **Premises re-checked on today's source** before any code: the lives
  of the three buffers (spec points 1–7) hold, and none of the code added
  since 9 December (route re-bind, fixed wait, game stack, low keep, TMU2,
  heap and driver restart) uses them.
- Passed:
  - switch off at label `5e4a7842d3c6` gives `75f02bbc…4f2a9650`, before
    and after commit 1;
  - both low readers, the VMU profile, the small worker, the auxiliary
    and its fix-up table identical; `stage.bin` differs only inside the
    worker's carried image and table;
  - the linked workers, function by function: 178 functions at the same
    addresses and sizes; only 5 literal words name a different symbol
    (`chain` 3, arm 1, `protect_range` 1), all now into the block; 245
    literals moved with their variables (−0x200 or −0x1200);
  - the new linked check and its self-test (24 doctored readings
    refused); `toy-wire-linked-check`'s remaining steps by hand, as in
    the TMU2 round;
  - `stack_depth.py`: worst path 1,608, output identical to
    `5e4a7842d3c6`'s;
  - tv60, memory_fit, low_keep, hook put-back, distribution;
  - VGA: `check_native_test_vga.py`, `make test-game-vga` (64 profiles);
  - `check_gui_lines.py --installed-has 7b22fd20`; K-UI `70cec325e38a`'s
    production admission (122 cases); `runtime_package.py verify`;
  - `readers.sh 9d64fca4 03841c42`: four readers identical, 0 of 24
    Windows CE builds differ;
  - on the supplied programs: start 4/4, routine 10/10; heap, placement,
    exit rules, launch cache and hints pass.
- Known failures with the same text: `test_toy_cdda_page_relocate.c:135`;
  `test_toy_route_rebind_linked.py` with its built-in sizes (passes
  given 30,656, 2,688 and 8CED5228).
- **`make test-toy-test-switches` fails, before this change too:** it
  already fails at `9d64fca4`, naming the same six files. This change
  leaves `vmu_native_passive.c`'s switch-off fingerprints identical. Why
  the recorded fingerprints no longer match is not studied.
- Not run: 9 of the restart test's 12 cases (the US Unreal Tournament
  `UTDC.BIN` is not in the bundle; its 2.01 control needs another build);
  switch-off runs of the program tests; a count-by-count comparison with
  E1's host tests; mutation tests (the owner's word of 8 December).
- Deviations from the spec: `chain` has 3 changed literals, not 2 (the
  third is `captured+0xC`); the fix-up table's values move with their
  variables, not only its hash words; `entry_asm.o` differs as well (it
  carries the same image); one provisional build before commit 1, not
  delivered.

### The spec's finding

A seventh user of the block: `toy_report_pause`, at +0x800 (the
controller buffers). It is called only from `report`, so the lives still
never overlap. The 9 December study missed it because objdump names only
words at an object's start. The new check finds users by address range.

### The independent read

One read of `99d6c6eb` and `03841c42` on Opus at high effort, from the
source and the linked builds, not from the build record. **Nothing that
would misbehave on a console.** Its points:
- The change matches the spec. The block is 0x1000 bytes at AC10D460,
  32-byte aligned; its alignment still comes from the controller
  workspace's members. The `#error` is stricter than the spec (it also
  needs suite mode). Nits.
- Its own word-by-word scan of the linked worker finds the same seven
  users of the block, and no word in the auxiliary in that range. The
  lives hold: arm refuses a second arm and runs before the hooks;
  `chain` is reached only from the submit and completion hooks; every
  caller of `fail` sits under a hook or entry that raises the mask to 15;
  the card write uses the block only for the report's own context.
  `toy_report_pause` is safe.
- No DMA, cache or stale-data hazard: `chain` refuses a game receive
  buffer inside the lease; the block is reached uncached; the report
  fills its text with spaces first.
- **Coverage, low:** the new check does not follow who calls `fail`, or
  who calls submit and completion, back to the masked entries. The read
  checked those by hand for this build; a future unmasked caller of
  `fail` would not be caught. Its self-test exercises the verdict, not
  the parser. Nits.
- Not checked by the read: running anything; whether game code inside
  the restart path can lower the interrupt mask, or an NMI or exception
  during the report. With SHARE, a later `chain` would overwrite the
  report's text; before, it would not have.

## Delivered

`KUI-CD-Music-Room-2-12DEC2026-0858-CST-99d6c6eb6b93.zip`: 438,716 bytes,
SHA-256 `9656420e2f8ad0c1224458a003239bb91b8d80cbdbe061f717e9221004f3111f`.
Kept outside Git at `build/room2/delivery/out/`.

| File | Build | Bytes | SHA-256 | Payload CRC32 |
|---|---|---|---|---|
| `KUI/apps/games/retail-native-cdda.kui` | `99d6c6eb6b93` | 364,140 | `81a6e354…444ee1fd` | `066693A1` |
| `KUI/SURVEY/STREAM.TXT` (blank, 100 slots, ID `4F26E19B7894E4CAB43430AB41F418B6`) | | 154,112 | `9b22cc70…b8ac18b8` | |
| `CONTROL/KUI/apps/games/retail-native-cdda.kui` | `5e4a7842d3c6` | 364,140 | `75f02bbc…4f2a9650` | `38C335E8` |

- README, inventory and sums: `package-README.txt`,
  `package-INVENTORY.json`, `package-SHA256SUMS.txt` in the evidence
  folder; the script is `package.py`, the README's source
  `README.template.txt`. The ZIP was unpacked and every sum holds.
- The README asks the owner to confirm the Diagnostics first line,
  `Running K-UI 3.0 RC1 SD runtime build 70cec325e38a`, as always, and
  asks for no photo of it.
- **Not in it:** K-UI, other readers, KUPs, banks, selection records,
  settings, saves, games. `docs/gui-lines.json` is unchanged.

## The round asked for

Background loading New, CD music On, Virtual VMU Off, a cold boot before
each disc, the report saved while the music plays: POD SpeedZone (US), a
race; KOF Dream Match 1999 (US), a match; Toy Commander (PAL), a few
minutes; optionally Ms. Pac-Man Maze Madness (US). Controls only: nothing
is expected to change. The spec's "What counts as a pass" and "What
follows" apply, with `CONTROL/` now `5e4a7842d3c6`.

## Console result, 12 December 2026

Files in `evidence/cdda-room-round-2-build/console-2026-12-12/`
(`STREAM.TXT`, `survey-read.txt`, `report-decoded.txt`,
`owner-notes.txt`). The owner: "Everything seemed to work well", with
two notes (below).

Four slots, each with a saved report, all build `99d6c6eb6b93`, no ring
run dry, no play refused or lost, first error 0000 [console]:

| Slot | Game | Music | Read again /s | Overruns /s | Rebuilt |
|---|---|---|---:|---:|---:|
| 000 | POD SpeedZone (US) | 62.6 s | 0.35 | 1.01 | 6.3% |
| 001 | KOF Dream Match 1999 (US) | 67.5 s | 0.22 | 0.93 | 6.5% |
| 002 | Toy Commander (PAL) | 84.4 s | 3.71 | 28.4 | 9.1% |
| 003 | Ms. Pac-Man Maze Madness (US) | 45.3 s | 0.33 | 1.21 | 6.5% |

[count: 22, 15, 313 and 15 blocks read again; 63, 63, 2,398 and 55
overruns inside a run.]

- **POD and KOF** are at or below their earlier rates (spec table:
  POD 0.63, 2.52, 6.45%; KOF 0.40, 1.84, 6.52%).
- **Toy Commander** played 84.4 s with none dry and holds slots 62 and 63
  reserved, but its card rates are above its last sessions (8 December,
  Fix A: 2.71, 17.1, 7.9%; 7 December: 2.32, 14.72, 8.05%). SHARE does
  not touch the card's code; the worker has changed in several rounds
  since 8 December. The spec's rule applies: one run with `CONTROL/`
  before any conclusion. Not run. [count, inference]
- **POD's loading:** the owner hears shorter loads than before. Which
  round did it is not established from this report.
- **Ms. Pac-Man:** music on entering the level, then silent on the next
  screen until a pause and unpause. The third time a silence is reported
  in this game (E1's run, round 3). The report at the save shows the
  output playing, no silence reason, no ring dry and the mixers at 0F;
  it was saved after the music came back, so it does not show the
  silence. This is the roadmap's round 5 measurement, which needed the
  room this round frees. [console, record]

### Accepted, 12 December 2026

The owner: "Yes accept it". `99d6c6eb6b93` is the accepted CD music
reader and supersedes `5e4a7842d3c6`
([accepted-progress](accepted-progress.md)).

### Toy Commander on `CONTROL/`, 12 December 2026

The owner ran Toy Commander (PAL) once more on `5e4a7842d3c6`
(`evidence/cdda-room-round-2-build/console-2026-12-12-control/`, slot
004). The owner: "The gameplay seemed slightly more sluggish. If all
that's different are the numbers and nothing is actually going wrong,
I'd prefer the build over the control".

| Reader | Music | Dry | Read again /s | Overruns /s | Rebuilt | Reader's time | Programmed reads |
|---|---|---:|---:|---:|---:|---:|---:|
| `99d6c6eb6b93` (slot 002) | 84.4 s | 0 | 3.71 | 28.4 | 9.1% | 5,125 ms (6.1%) | 385 ms |
| `5e4a7842d3c6` (slot 004) | 89.3 s | 0 | 2.07 | 12.3 | 7.8% | 5,224 ms (5.8%) | 228 ms |

[count: 313 and 185 blocks read again; 2,398 and 1,100 overruns; the
time in the audio's visits over the music's length.]

- Both played with none dry, no error, slots 62 and 63 reserved.
- The card's retry counts are higher on the new reader in this one pair
  of runs. Its share of the console's time differs by about 0.3 of a
  point (6.1% against 5.8%), and the visits are the same size (0.32 and
  0.31 ms). [count]
- SHARE leaves every instruction of the card's code as it was; only
  variables moved, all reached uncached [build]. One run each cannot
  tell a cause from the scene played. Not established; no further run
  asked for.
- The owner prefers the new reader; it stays the accepted one.

## Not established

- Whether Toy Commander's higher card retry counts on `99d6c6eb6b93`
  (one run each, above) come from the change or from the scene played.
- What silences Ms. Pac-Man's music between screens.
- Why `make test-toy-test-switches` fails before this change.
- The read's two open points: unmasked game code in the restart path,
  and an NMI or exception during the report.
