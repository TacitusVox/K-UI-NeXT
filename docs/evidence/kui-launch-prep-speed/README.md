<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: K-UI launch preparation speed-up (build)

For [kui-launch-prep-speed-spec.md](../../kui-launch-prep-speed-spec.md) and the delivery record
[kui-launch-prep-speed-delivery.md](../../kui-launch-prep-speed-delivery.md). Built 15 December 2026 (CST) on
branch `kspeed-build`. Host checks only; no console run. No game bytes: the 426 originals were read in place
(`docs/evidence/cdda-b2-study-2026-12-05/corpus.py`, `python3 -I`); the outputs hold ids, sizes, counts, digests
and K-UI's own log lines.

## Commits

| Commit | What |
|---|---|
| `dc992ce6` | 1: the timing file appends each launch's block (no switch; timing builds only) |
| `d92673ce` | 2: the scan index, `KUI_NATIVE_SCAN_INDEX` (Makefile.dc `GUI_SCAN_INDEX ?= 1`), 74 loops converted |
| `a2ea2243` | 3: K2, one GMCACHE listing, `KUI_NATIVE_GMCACHE_LIST` (Makefile.dc `GUI_GMCACHE_LIST ?= 1`, `games_retail.o`) |
| `4d8a905e` | the reader-inputs record (`365b29e5…0410`) |
| `58dc6829` | the merge of `claude/hopeful-franklin-iw92h9` at `66da9a51` that `check_gui_lines.py` asked for (the shelved sound-memory read); one conflict, the reader-inputs record, set to `fb2e75f3…4433`. **The new K-UI's source.** |
| `4a668b1a` | branch `kspeed-control`: `dc992ce6` with the same merge (no conflict). **CONTROL's source.** |

## The K-UIs

| | Build | Bytes | SHA-256 | CRC32 | Payload | Memory |
|---|---|---:|---|---|---:|---:|
| new (`kui-runtime-58dc682931a2.kui` = `kui-boot-…`) | `58dc682931a2` | 3,914,804 | `4a09f6aa…5172b1e` | `86CB1131` | 3,914,740 | 8,282,564 |
| CONTROL (`kui-runtime-4a668b1a8459.kui` = `kui-boot-…`) | `4a668b1a8459` | 3,906,616 | `d1c92f2c…8cee5fea7c8` | `4DAD7298` | 3,906,552 | 8,274,340 |

Built by `rebuild.sh` (`tools/build_distribution_gui.sh --candidate`, then `tools/runtime_package.py` with the
commit's ID) from a clean `build/` in a clean worktree.

## Before and after the merge

The checks below ran on `4d8a905eaea2` (new) and `dc992ce6b025` (CONTROL), before the line moved. After the merge
both K-UIs were rebuilt and compared with those builds (`outputs/merge/`):

- `objects_compare.sh`: every K-UI object (273 CONTROL, 274 new) is byte-identical with debug sections removed,
  except `main-runtime.o`, `games_library.o` and `games_retail.o`, which differ only in the build label
  (0 bytes after masking it). So the merge reaches no K-UI object; `retail_gd.c` and `retail_async.c` change
  nothing in K-UI. The pre-merge CONTROL was rebuilt at `dc992ce6` for this and gave `a95f4ae5…` again.
- `label_compare.py`: the label sits at the same four places. New K-UI: the ELF's allocated sections, entry, LOAD
  segments and all 6,758 symbols (names, addresses, sizes) are equal; the only other bytes are 20 in `.text`,
  which are the label's own characters in `main-runtime.o`'s literal words, and the package header's CRC32.
  CONTROL: sections, segments and sizes equal; 43 read-only symbols after `8C287659` sit 4 bytes lower, because
  the linker now merges the string "59" into the new label's tail (`control-rodata-shift.txt`). Nothing else.
- So the 426, shadow, mutation, K2, fixture, readers and count results below carry over to the merged builds.
  Rerun after the merge: the switch-off identity, `check_gui_lines.py`, the route test with both packaged readers
  on both K-UIs, the room, and the readers' bytes.

## Checks

| Check | Result | Output |
|---|---|---|
| 1. The 426, index off vs on, CD music `713ffc33dbcf` and Virtual VMU On, first and repeat | 0 rows differ (result, record, log lines, names asked in order, stored keys, card files). READY 195 (CD), 79 (VMU); 1018, 1019, 169 UNSUPPORTED. Index built on 425 of 426 (731 stops before a scan); median 149,721 entries, max 659,450 | `check1-2-index-426.txt`, `426-*-off.jsonl` |
| 2. Shadow, both routes | 0 failures | `check1-2-index-426.txt` |
| 3. Mutations | each caught. On the 426 subset by the shadow (drop, extra, odd, class, last, reverse, stale) or the comparison (parity, offset: 10 rows each). The first-step mutation is not seen on the 426 (no scan has a class position at its first step); `make test-native-scan-index` catches it (15/15) | `check3-mutations.txt` |
| 4. Fixtures | `make test-native-scan-index` (both variants) and `make test-games-native-cache-k2` pass; the launch check with K-UI's switches 155,377 checks (K2 off) and 159,474 (on) | `gui/launch-preparation.log` |
| 5. K2, the 426, two launches, listing off vs on (index on) | 0 rows differ; names asked identical in order; card opens and record bytes identical; f_stat calls fewer by exactly the names skipped. CD: 5,049 names skipped on first launches (all 426), 3,308 on repeat launches (327); 187 repeat hits read the same bytes. VMU On: no listing | `check5-k2-426.txt`, `426-*-index-k2.jsonl` |
| 6. Timing file | `tests/test_smash_launch_timing.py` passes | `gui/launch-preparation.log` |
| 7. Readers | before the merge (9a423df9 to 4d8a905e) and across it (4d8a905e to 58dc6829): `2169b7ca8619` recipe = its packaged bytes, the duals and the physical root equal, 24 Windows CE recipes 0 differ, the S5 recipe at its delivered commit gives `713ffc33dbcf`'s packaged bytes, the CART recipe gives `be05b52800ec`'s. The merge changes reader inputs only for the sound-memory read (`retail_gd.c`, `retail_async.c`, `native_gd_sound.*`, the stage and trace hooks, the toy-suite makefile); the CD music recipe at the merge is that shelved reader, not built here: the archive carries S5's packaged `713ffc33dbcf` | `check7-readers.txt`, `merge/check7-readers.txt` |
| 8. Delivery | switch-off identity (both switches off = CONTROL, before and after the merge); `check_gui_lines.py` PASS at `58dc682931a2`; production admission of `713ffc33dbcf` and `be05b52800ec` on both K-UIs' trees (140 cases each); `--verify-gui`; VGA; boot = runtime | `check-switch-off.txt`, `merge/`, `gui/` |
| Room | see below | `room.txt`, `merge/room.txt` |
| Counts | see below | `counts.txt`, `after-*.jsonl` |

## Room (the owner accepted the second 8 KiB step, 15 December 2026)

Round 3's crossing rule ([cdda-f1-later-round-3-room.md](../../cdda-f1-later-round-3-room.md) 5), applied to
`8C220000`: the second segment must start at `8C222000`, one more 8 KiB step; the three LOAD segments keep
their sections and order; `runtime.kui` grows by 8,192 bytes plus the read-only and data growth. Met:

- CONTROL: `.text` 8C010000 to 8C21E960; LOAD 8C010000 [.text], 8C220000 [.init .fini .rodata .eh_frame],
  8C3C8240 [.ctors .dtors .data .got .bss].
- New: `.text` 8C010000 to 8C2202E0 (+6,528 bytes); LOAD 8C010000 [.text], **8C222000** [.init .fini .rodata
  .eh_frame], 8C3CA23C [.ctors .dtors .data .got .bss]. Read-only and data −4 bytes; `runtime.kui` +8,188 =
  8,192 − 4.
- Room left: code below 8C222000 7,456 bytes; payload 279,564 of 4 MiB; memory 106,044 of 8 MiB.
- Growth per object: `native_scan_index.o` 1,920, `vmu_native_layout.o` 1,200, `vmu_native_heap.o` 964,
  `games_retail.o` 772 (K2, the index attach and detach, the metric), `vmu_native_exit.o` 528,
  `vmu_native_discovery.o` 392, `vmu_native_program.o` 336, `vmu_native_patch.o` 232, pd 1.09 100, pd 1.07 72,
  `disc_vmu_launcher.o` 20.

## Counts after [count]

`kspeed_count_after.sh` (the spec's `kspeed_count.sh` with `native_scan_index.c`, the index's open and the total),
on the delivered source with K-UI's switches, against the spec's recorded before counts. Host x86-64 -O2,
callgrind inclusive instructions, one first launch per program. The scan sum is the program builder, the program
extent, the start-row extent and the zero-tail check. Every row's answer is unchanged.

| Route | Program | Scans before (M) | After (M) | Index build and open (M) |
|---|---|---:|---:|---:|
| CD music | Vigilante 8 PAL (1399) | 1,238 | 273 | 146 |
| CD music | Star Wars Demolition PAL (1232) | 919 | 217 | 154 |
| CD music | Dave Mirra PAL (206) | 611 | 262 | 166 |
| CD music | F1 Racing Championship (425) | 509 | 198 | 111 |
| CD music | Suzuki Alstare PAL (1284) | 128 | 91 | 55 |
| CD music | Ms. Pac-Man (765) | 322 | 158 | 70 |
| VMU On | Vigilante 8 PAL (1399) | 639 | 183 | 146 |
| VMU On | Dave Mirra PAL (206) | 276 | 187 | 166 |
| VMU On | F1 Racing Championship (425) | 197 | 131 | 110 |
| VMU On | Shadow Man (1112) | 184 | 141 | 85 |
| VMU On | ChuChu Rocket! (155) | 157 | 127 | 83 |
| VMU On | Ms. Pac-Man (765) | 194 | 85 | 70 |

The index's build costs about three times the spec's prototype (146 M on V8 against 48 M), and it is built at its
first use, inside the program extent. So `detail.program_extent` grows (V8: 34 M to 149 M) while
`detail.sdk_discovery` falls (V8: 1,084 M to 97 M). The README's times come from these counts [estimate]: V8
about 10 to 12 s to the reader in Part B against 21 to 22 s; Star Wars Demolition about 7 to 8 s shorter; Dave
Mirra's refusal about 1 s sooner (the spec's 11.5 said about 2 s).

## Deviations recorded here

- The shadow checks, at each visited position, that a position passing the loop's first test is in its classes
  and that the index yields exactly the class positions in order; with the on/off comparison of the 426 this
  stands for the spec's "runs both ways and asserts the same state".
- K2 has a test seam `NATIVE_REPEAT_SKIPPED` (a no-op in K-UI) and sets a bit for a directory named like a
  record (its read then fails as today). The map's allocation failure (no map: today's I/O) is not exercised.
- The merge, its rebuild and the 4-byte rodata shift in CONTROL, above.

## Files

| File | What |
|---|---|
| `kspeed_route.c`, `kspeed_route.sh` | the 426 harness (S3's `s23_route.c` with the VMU route, log and card digests, the shadow count, `SCAN_MUTATION`, the index size and K2's card counts) |
| `cmp_on_off.py`, `cmp_k2.py` | checks 1, 2 and 5's comparisons |
| `gui.sh` | the pre-merge K-UI build and delivery checks |
| `rebuild.sh`, `objects_compare.sh`, `label_compare.py` | the post-merge rebuild and comparisons |
| `kui_build.sh` | the switch-off build |
| `readers.sh` | check 7 |
| `kspeed_count_after.sh`, `count_table.py` | the after counts |
| `room.sh`, `mapobj.py` | room |
| `package.py`, `README.template.txt` | the archive; `package-*` are its README, INVENTORY and SHA256SUMS; `outputs/package-verify.txt` its check |
