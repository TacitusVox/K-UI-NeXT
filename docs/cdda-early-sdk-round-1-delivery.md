<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: early SDK round 1, syInt 1.05's table and pd 1.09's driver (delivery)

Built, read and packaged 12 December 2026 (CST). **Delivered; not run on
a console. No result yet.**

- Study: [cdda-early-sdk-study.md](cdda-early-sdk-study.md).
- Spec: [cdda-early-sdk-spec.md](cdda-early-sdk-spec.md).
- Build checks: [evidence/cdda-early-sdk-round-1](evidence/cdda-early-sdk-round-1/README.md).
- The owner's words: "package it on Opus medium when it's done".

## What changed

Two parts, one behaviour change (spec 2): K-UI and the CD music reader
both learn pd 1.09's controller driver as family 4, and the reader learns
syInt 1.05's loop-built table. Both must be copied; either alone opens
nothing. Every other reader keeps its bytes.

- Commits:
  - `2e92c839` the reader's side (spec 3.1, 3.2's header, 3.5 to 3.8),
    switch `TOY_EARLY_SDK`. With it off the reader is `87b0cf7e4123`
    byte for byte.
  - `c0f17b54` K-UI's side (spec 3.3, 3.4): pd 1.09 discovery and
    layout, the gate, the family-4 record, admission and key. Only for
    a reader that publishes bit 29, only with Virtual VMU Off, and only
    where today's driver and layout check fails. Logs
    "Native reader: controller pd 1.09".
  - `daa1ec03` the reader-inputs record; `e2508fc4` the build evidence.
- New K-UI [count]: build `daa1ec0316e1`, 3,876,580 bytes, SHA-256
  `c68262f3509a04b893ebc52abf97984390c18b63e4c23483f3f57ed3176dacec`,
  payload CRC32 `4703A32C`; `boot.kui` and `runtime.kui` identical.
  Built by `evidence/cdda-early-sdk-round-1/gui.sh` in a clean worktree
  at `daa1ec03`. `check_gui_lines.py`: pass.
- New reader [count]: build `2e92c839c1aa`, 366,120 bytes, SHA-256
  `2fa4d805807f88316d35b7fa9492612622e71b3c95e0d31545d1eb309a702865`,
  payload CRC32 `0AFE03D3`. Built by `evidence/cdda-early-sdk-round-1/build.sh`:
  `87b0cf7e4123`'s recipe plus `TOY_EARLY_SDK=1`.
- Room [count]: stage +1,068 bytes, stage end `8CED55A8` → `8CED59E8`;
  worker +672 bytes, 3,940 free to its stack (was 4,612).
- Newly admitted (spec 2): Wetrix+ (E) and (U), Super Speed Racing (J),
  CART Flag to Flag (U), Pro Yakyuu 923 and 927 (J), the Demolition
  Racer demo (U). The other 24 pd 1.09 programs stay refused.

## Checks

From the build record [program, count]; outputs in the evidence folder.

| # | Kind | Result |
|---|---|---|
| inputs | original-backed | 426 programs, equal to the corpus list |
| 1 | original-backed, production code | Pass with one correction (below). Switch off, and on without bit 29: 426 of 426 rows equal the base. With bit 29: the spec's 7 gain an admitted family-4 record |
| 2 | original-backed | Pass. Discovery resolves in the 31 pd 1.09 programs and none of the other 395; the layout binds in 24; the four refusals apply in 31 of 31 |
| 3 | original-backed | Pass. `early_family()` equals the base in 426 of 426 without the switch; 1 in the 31 with it |
| 4 | linked | Pass. `TOY_EARLY_SDK=0` gives `971504bf…a702a701`; the other readers and the 24 CE recipes do not differ |
| 5 | original-backed | Pass, 9 of 9: the 7 install at 2 mod 4; POD SpeedZone and KOF Dream Match 1999 keep today's words and patch |
| 6 | authored model | Pass. Both tails on `tests/sh4_mini.py` in the linked worker |
| 7 | authored model | Pass. 3,580 checks; families 1 to 3 unchanged |
| 8 | linked | Pass, known failures only. VGA, TV 60, low keep, port split; `runtime_package verify`; K-UI's production admission of this exact reader (122 cases); `--verify-gui`; `check_gui_lines.py` |

Known failures, each also at the base and not repaired: the witness
test at its old statement (now line 149); the page-relocate test's line
135; the route re-bind test with its built-in sizes.
`make test-toy-test-switches` was not run: the spec does not name it.

### Where the spec was wrong

From the build record (15 points; README there). None opens a launch
that the spec did not intend. The ones that matter for the round:
- **Check 1: 13 rows differ, not 7.** The other 6 are pd 1.09
  programs: Star Gladiator 2 (2 discs), Plasma Sword (2 discs), and
  Pro Yakyuu Team de Asobou 922 and 924. They stay refused. Only their
  refusal text changes: with bit 29 and Virtual VMU Off, K-UI now refuses
  them by its pool rules (the record overlaps the stage, or the pool is
  too small) instead of "SDK not recognized". No launch refused today
  starts.
- The gate's literal is the manager cell; the lock cell is the DMA
  start routine's load before its `TAS.B`.
- The submit's alignment: exactly 2 mod 4 for family 4, 0 for
  families 1 to 3.
- With the switch off the helpers are macros of today's expressions, so
  the reader keeps `87b0cf7e4123`'s bytes.
- A family-4 record with a layout rule, syMalloc 2.01 or a start row is
  not stored, rather than given a combined key.

### The independent read

One read on Opus at high effort, of the commits against the spec. All
four of its questions hold. Findings:
1. Not confirmed in the programs: `mgr+0x10AC` as bank^phase,
   `mgr+0x10BC == 0`, and `0xFB8` at phase 1. If one is wrong, the
   result is a transfer-check page, `context_reject` `0x40+i`, at
   `vmu_native_passive.c:2412`.
2. Low: with the new reader and Virtual VMU Off, up to two failed
   repeat-file opens on a launch with no cache record.
3. Low, defensive: admission does not itself require Virtual VMU Off;
   no producer of such a record exists.

Nits: 4 extra instructions per submit for families 1 to 3; the pd 1.09
submit flag is set before the validations; `source_buffers` protects 52
of the 140-byte pd 1.09 wrapper; one stale comment.

## Delivered

- `KUI-CD-Music-Early-SDK-12DEC2026-1930-CST-daa1ec0316e1-2e92c839c1aa.zip`,
  11,852,289 bytes, SHA-256
  `24e44b172f56555bcb1eb4ad427443a267ef40c4f2981370b63f9664532ae37e`.

| Path | Status | Build | Bytes | SHA-256 | CRC32 |
|---|---|---|---:|---|---|
| `KUI/boot.kui`, `KUI/runtime.kui` | changed, identical | `daa1ec0316e1` | 3,876,580 | `c68262f3…3176dacec` | `4703A32C` |
| `KUI/apps/games/retail-native-cdda.kui` | changed | `2e92c839c1aa` | 366,120 | `2fa4d805…9a702865` | `0AFE03D3` |
| `KUI/SURVEY/STREAM.TXT` | changed, blank, 100 slots, ID `61D7A3B57C0C349DC0394FBFCF575429` | | 154,112 | `df43cde3…2e7f38e4` | |
| `CONTROL/KUI/boot.kui`, `CONTROL/KUI/runtime.kui` | to go back | `70cec325e38a` | 3,866,924 | `890b5942…d1ce60ae0d` | `2CDA6D64` |
| `CONTROL/KUI/apps/games/retail-native-cdda.kui` | to go back | `87b0cf7e4123` | 365,052 | `971504bf…a702a701` | `941D4D47` |

- Retained, not in the archive: every other reader, adapter and helper
  under `KUI/apps`, the Windows CE and Smash Pack modules, banks and
  selection records, settings, virtual VMU cards, saves and games.
- No KUP, no updater catalog entry, no bank, no activation record, no
  user data.
- CONTROL bytes: K-UI `70cec325e38a` from
  `evidence/cdda-f1-f2-round-1/kui-runtime-70cec325e38a.kui`, equal to
  `gui-lines.json`'s installed record and that archive's SHA256SUMS; the
  reader from `evidence/cdda-stream-ports-round-1`. Nothing rebuilt.
- Verified: extracted to a fresh folder, every file's SHA-256 equal to
  `SHA256SUMS.txt` and `INVENTORY.json`; `runtime_package verify` on
  both K-UI pairs and both readers (`package-verify.txt`).
- Packager: `evidence/cdda-early-sdk-round-1/package.py`; copies of
  README, INVENTORY and SHA256SUMS there as `package-*`.
- K-UI `daa1ec0316e1` recorded as `installed` in
  [gui-lines.json](gui-lines.json).

## The round

Spec 7. Background loading New (X), CD music On, Virtual VMU Off; a cold
boot each time; the report saved at the end of each run. The owner
checks the Diagnostics first line names `daa1ec0316e1` first.
- Run 1: Wetrix+ (E or U). Run 2: Super Speed Racing (J) or CART Flag
  to Flag (U), a race.
- Run 3, optional: Pro Yakyuu 923 or 927 (J), else the Demolition Racer
  demo (U): start and pad only.
- Controls: C1 KOF Dream Match 1999 (US), C2 POD SpeedZone (US), C3 Toy
  Commander (PAL), as before.
- Bring back `KUI/SURVEY/STREAM.TXT`. What each result means: spec 7's
  result table; a transfer-check page at the first controller read
  points first at the read's finding 1.

## Not established

- Any console behaviour. Whether the 7 start, keep their pad and play
  their music is the round's question.
- The read's finding 1: three manager values not confirmed in the
  programs.
- Everything under "Not established" in the spec and the build record
  stands.

## Console result, 12 December 2026

The owner ran the round with K-UI `daa1ec0316e1` (Diagnostics log line
1) and reader `2e92c839c1aa` (every slot and the stop page). Evidence:
[console-2026-12-12/](evidence/cdda-early-sdk-round-1/console-2026-12-12/)
(STREAM.TXT ID `61D7A3B57C0C349DC0394FBFCF575429`, 3 of 100 slots; the
Diagnostics log; both decoded). The owner's photo of the stop page is
not committed; its text is copied below.

| Run | Disc | Result |
|---|---|---|
| 1 | Wetrix+ (U, T8111N) | **Plays with music** [console]. 99.8 s heard, 0 rings dry; MANATEE 1.01.3B on ports 61 and 62; 7.0% of blocks rebuilt, 464 overruns (4.6 a second) |
| 2 | CART Flag to Flag (U, MK-51007) | **Stops before the game**, twice (slots 1 and 2). Page: phase 0A, detail 07; SDK SUBMIT 8C074E92, INITIALIZER 8C091748, SLOT 8C01E20C, ALLOCATE 8C0917F6, ENTRY HEAP 8C366420 / 00C99BE0, ALLOCATED PAYLOAD 0C366440, ORIGINAL RETURN 8C01E158 |
| 3 | Motto Pro Yakyuu Team o Tsukurou (J, HDR-0092) | Not one of the round's discs (run 3 named 923 and 927). K-UI refused it before launch: "SDK pool 512 KiB cannot spare the 284 KiB lease", exit rule family 12. It plays with CD music Off [owner] |
| C1-C3 | Controls | Run later the same evening, same STREAM.TXT (slots 3-5; [evidence](evidence/cdda-early-sdk-round-1/console-2026-12-12-controls/)). All three play, 0 rings dry: KOF Dream Match 1999 (US) 130.4 s, 6.5% rebuilt, 1.7 overruns a second; POD SpeedZone (US) 87.8 s, 6.3%, 0.8; Toy Commander (PAL) 139.0 s, 9.3%, 26.5 a second and 3.0 blocks read again a second (stream ports round: 7.6%, 11.8, 2.1) |

**CART's stop [code].** Phase 0A detail 07 is
`vmu_native_sdk_sci_route_stage.inc:110`: the stage's table route
returned −1 (refused), not 0 (not found). K-UI's family-4 record
replayed, so the driver side reached the stage. On the host the table
rule gives 1 for CART's file (build check 3). What is left is one of
the live comparisons in `kui_native_sdk_sci_route_discover`
(`src/core/native_sdk_sci_route.c:164-185`): the INTEVT stub at
VBR+0x600, the common handler, the default handler, or the ERI and RXI
entries at VBR+0x25C and 0x260.

**The lead [record].** The F-1 study's start-order model
(`evidence/cdda-f1-study-2026-12-11/start-order.jsonl`) found that at
the memory set-up call the image in memory no longer equals the file
for CART (455) and Super Speed Racing (1280), and does for both
Wetrix+ discs. The early-SDK study carried that flag in `tally.txt`
("live=file False") but did not name it as a risk. Which words change,
and whether they fall in the compared code, is not established.
Super Speed Racing was not run; it is expected to stop the same way
[inference].

**Not established.** Which comparison fails; why the image changes;
Super Speed Racing; whether Toy Commander's higher overrun count is this build or run-to-run spread (one run each); the one-track discs.

## Accepted, 12 December 2026

The owner: "Yes accept it, and build the CART fix". Reader
`2e92c839c1aa` and K-UI `daa1ec0316e1` are the accepted pair
([accepted-progress.md](accepted-progress.md)). CART's stop is
diagnosed in [cdda-early-sdk-cart-spec.md](cdda-early-sdk-cart-spec.md);
its fix is a reader-only round.
