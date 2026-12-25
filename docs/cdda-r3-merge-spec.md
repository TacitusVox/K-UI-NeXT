# Merging the three R3 trial readers

The owner, 19 December 2026: "spec and build the merge of the three R3
trial readers into one maintained reader". This spec covers the source,
recipes, K-UI routing, host checks and console runs. Facts marked
[code] were read in this tree or on ChatGPT's `cdda-r3/*` branches;
[console] facts are the owner's 18 December runs
([cdda-ab-r3-port.md](cdda-ab-r3-port.md)).

## 1. What the three trial readers are [code]

Each was built from its own R3 branch. Against this tree, which already
holds R3's K-UI and reader headers (`7c7b3055`), each adds very little:

| Trial reader | Its own change | Recipe beyond the E1b line |
|---|---|---|
| A `1523735084fd` | MagForce Racing US port-split row (2 edits), `cdda-r3/A-reader` 88627460, 15237350 | `TOY_VIVA_START=1 TOY_DIRECT_TAIL=1` |
| B `65376f42d237` | `src/loader/native_exit_j_memory.inc`: UEFA EU's second arena, Rush 2049 EU beta's moved work buffers and its NTSC start-up; three hooks in the stage | `TOY_EXIT_J=1` |
| compact `1ad3ccc4bb61` | `TOY_EXP_LEASE`: the 0x37000 lease with an Expendable US/PAL allowlist in place of CART's | `TOY_DIRECT_TAIL=1 TOY_CART_LEASE=1 TOY_EXP_LEASE=1` |

`TOY_EXIT_J`, `TOY_EXP_LEASE` and the two hooks' stage code are not in
this tree's `Makefile.vmu-native-toy-suite` or stage yet; the headers
they use are.

## 2. Why the result is two files, not one [code, console]

The lease size is fixed when a reader is built. Expendable needs the
small 0x37000 lease (about 10 KiB to spare, [R3's limits](cdda-ab-r3-port.md#known-limits-from-r3s-records));
every other CD music game uses the 0x47000 lease. CART and Super Speed
Racing already have their own small-lease reader for the same reason.
One file for both leases would need the lease chosen per game at run
time, a new mechanism with no precedent here. It is not part of this
round.

So the merge makes:

1. **The standard reader** (`KUI/apps/games/retail-native-cdda.kui`)
   takes A's MagForce row and B's memory work. It replaces `d485bb93f67b`
   for every CD music game on the 0x47000 lease, and serves MH2 J,
   MagForce US, UEFA EU and Rush 2049 EU beta as well.
2. **The Expendable reader** (`KUI/apps/games/retail-native-cdda-exp.kui`,
   the path R3's K-UI already names) is the compact reader rebuilt from
   this tree. It must come out byte-identical to `1ad3ccc4bb61`, the
   reader that played Expendable US and Millennium Soldier EU on 18
   December [console]. Its bytes, and so its console result, carry over.
3. The CART reader `be05b52800ec` is not touched.

The trial files `-a3`, `-b3` and `-exp3` are then unused. The owner may
delete them.

## 3. What the standard reader leaves out

- **No direct tail (`TOY_DIRECT_TAIL`).** It publishes bit 19, which lets
  K-UI admit the three DIRECT32 programs (Expendable J and US, Millennium
  Soldier E) on that reader. Expendable J does not fit even the small
  lease; the other two take the Expendable reader. The standard reader
  must not publish it. MH2 J does not need it: its only use in reader A
  was to carry MH2's port-split row (`45d8fcdb`).
  *Corrected 25 December 2026:* it misses by 160 bytes. Changing one number
  in two places makes it fit ([study](cdda-large-programs-study.md)).
- **No Viva start (`TOY_VIVA_START`).** Viva Rock Vegas is on hold (race-
  start reset unexplained). Without bit 20, K-UI keeps refusing Viva PAL
  (READER_TOO_OLD), as today.

## 4. Source changes

One behaviour change per commit. Each switch defaults to off, so no
existing recipe changes bytes.

**Commit 1, reader: the merged switches.**
- `Makefile.vmu-native-toy-suite`: port `TOY_EXIT_J` from `cdda-r3/B-reader`
  (requires `TOY_EARLY_P2_FORM3=1`; sets `-DKUI_NATIVE_EXIT_J=1` on FLAGS and
  NATIVE_FLAGS) and `TOY_EXP_LEASE` from `cdda-r3/A-compact` (requires
  `TOY_CART_LEASE=1` and `TOY_DIRECT_TAIL=1`). Add `TOY_R3_ROWS`:
  `-DKUI_NATIVE_R3_ROWS=1` on FLAGS, the stage that compiles the
  port-split catalog. Record each in `toy-suite-config`.
- `src/loader/native_exit_j_memory.inc`: B's file as is. The stage's three
  hooks as in B: the include after `native_allocate_bottom`,
  `native_uefa_prepare(&lease)` after `native_budget_publish`, and
  `native_rush_prepare()` after `native_preclear_prepare()`. Keep this
  tree's direct-tail lines, which B's older base lacked.
- The stage's `KUI_TOY_EXP_LEASE` blocks as in A-compact (header include,
  the allowlist check in place of CART's).
- `include/kui/game_port_split_catalog.inc`: MH2 J's row under
  `KUI_NATIVE_DIRECT_TAIL || KUI_NATIVE_R3_ROWS`; MagForce US's row (A's
  two edits) under `KUI_NATIVE_R3_ROWS` only, so the Expendable reader
  stays as built.
- Tests: the port-split host and linked tests learn the ninth row under
  the new switch; their counts without it stay 7/30 (standard) and 8/31
  (direct tail).

**Commit 2, K-UI: route by reader, not by trial file.**
- Drop `src/apps/games_cdda_trials.inc` and every `trial` branch in
  `src/apps/games_retail.c`.
- Expendable US and Millennium Soldier EU: as CART's route, the program's
  size (`kui_native_exp_lease_size`), then its CRC-32
  (`kui_native_exp_lease_program`), set `cdda_exp` and the Expendable
  path. The existing pin on that file stays (`1ad3ccc4bb61`, 378,720
  bytes, CRC `87521BD2`, direct tail published).
- The Expendable route keeps R3's two refusals, renamed: the whole-program
  check must be complete and READY ("Expendable reader: SDK check
  incomplete..."), and the program's checksum must be one of the two.
- MH2 J, MagForce US, UEFA EU and Rush beta take the standard path and
  its ordinary admission, as every other game does.
- `include/kui/games_retail.h` stays unchanged unless needed (it is a
  reader input).

## 5. Recipes and builds

- The E1b line: `docs/evidence/cdda-ab-r3-port/outputs/reader-builds.txt`
  (`build.sh` with `TOY_CDDA_SHARE TOY_PORT_SPLIT TOY_EARLY_SDK TOY_PD107
  TOY_PD107_RAM_END TOY_ZERO_TAIL TOY_HEAP_CALL TOY_EARLY_P2_FORM2
  TOY_LATE_ROUTE TOY_DISC_CHECK_PASS TOY_ZERO_TAIL_CACHED
  TOY_ROUTE_BIND_CACHED TOY_EARLY_P2_FORM3`, all 1).
- Standard reader: the E1b line plus `TOY_EXIT_J=1 TOY_R3_ROWS=1`, labelled
  with commit 1's id. Expected published word `0xFFA407FF` (d485's plus
  bits 10 and 18), as reader B.
- Expendable reader: the E1b line plus `TOY_DIRECT_TAIL=1 TOY_CART_LEASE=1
  TOY_EXP_LEASE=1`, label `1ad3ccc4bb61`.
- K-UI: `docs/evidence/cdda-group-e-round-1/kui_build.sh` at commit 2.

## 6. Host checks

1. The E1b recipe at commit 1 rebuilds `d485bb93f67b` byte for byte
   (`a721a646…51a2`).
2. The Expendable recipe at commit 1 rebuilds the compact reader byte for
   byte (`4d968122…3c36`). If it does not, stop and report: the
   Expendable reader would then need its own console run.
3. The standard reader builds; its VGA handoff check passes; its published
   word is `0xFFA407FF`; the port-split linked test gives 9 rows.
4. Step 0 over the 426 (`../evidence/cdda-group-e-round-1b-port/step0b.sh`,
   R3's `FORM3_DEF`) at commit 2 with the new standard reader, against the
   R3 port's `std` run: the same decisions and records, apart from what
   the exit J bits change (expected: none, as reader B's run showed).
5. The reader-inputs record moves; record the new digest. Checks 1 and 2
   show the accepted readers still rebuild.
6. `check_gui_lines.py` PASS; K-UI build; `verify-gui`; the
   disc-handoff, native-cache and CD music route tests.
7. A host check that the two R3 memory hooks return at once for every
   program but their own (size and SHA-256 test first): read from the
   code, and covered by step 0's unchanged decisions.

Not planned: a review pass, or a rerun of R3's original-backed models
(ChatGPT's results).

## 7. Console runs

Settings as before (Background New (X), CD music On, RAM patches Off,
Virtual VMU Off). One launch each:

| Run | Game | Reader | Why |
|---|---|---|---|
| 1 | Marionette Handler 2 J | new standard | A's game, now on the merged reader |
| 2 | UEFA Dream Soccer EU | new standard | B's arena |
| 3 | Rush 2049 EU beta | new standard | B's moved buffers |
| 4 | Expendable US | Expendable (same bytes) | the new route in K-UI |
| C | Re-Volt US | new standard | the one control: every accepted game moves to the new standard reader |

MagForce US is not run (the owner has the EU disc). Millennium Soldier EU
takes Expendable's route and reader.

## 8. Built and delivered (18 December 2026, host checks only)

Commits: reader `78b9fec6`, relay pin `0ac24002`, K-UI route
`d2f05a9b`, reader-inputs record `a95d2975`. Evidence:
[docs/evidence/cdda-r3-merge](evidence/cdda-r3-merge/README.md).

| Check | Result |
|---|---|
| 1 | The E1b recipe rebuilds `d485bb93f67b` byte for byte |
| 2 | The Expendable recipe rebuilds the compact reader byte for byte |
| 3 | Standard reader `78b9fec622e6`: 380,096 bytes, payload CRC32 `cba66e0a`, word `0xFFA407FF`, VGA PASS, port split 9 profiles / 33 edits |
| 4 | Step 0: 426 programs, 200 READY, 0 changed against R3's `std` and `B` runs |
| 5 | Reader-inputs digest `bd7bc294…0bde2` |
| 6 | gui lines PASS; K-UI `a95d29752500` (payload CRC32 `c634826a`); verify-gui 1,556; handoff, cache (150,093), CD music route (144) and witness PASS |
| 7 | Read from the code; check 4 unchanged |

Delivered as `KUI-CD-Music-R3-merge-18DEC2026-1817-CST-a95d29752500.zip`
(6,368,249 bytes, SHA-256 `99f8a274…e842`), report file ID
`D12816641FD6C2192A3EDCEF3D5D715F`. Console runs as in section 7. Not
run: a review pass and `make test-shared-game-launch`.

## 9. Console result, 19 December 2026

[console, owner] "Everything worked." K-UI `a95d29752500`. Report file:
[evidence/cdda-r3-merge/console-19dec/](evidence/cdda-r3-merge/console-19dec/).

| Run | Game | Reader (report) | BOOTCRC | CD blocks | Underruns |
|---|---|---|---|---|---|
| 1 | Marionette Handler 2 J | `78b9fec622e6` | `0C19FAEA` | 184,373 | 0 |
| 2 | UEFA Dream Soccer EU | `78b9fec622e6` | `8F9E3F5F` | 12,332 | 0 |
| 3 | Rush 2049 EU beta | `78b9fec622e6` | `4567201C` | 0 | 0 |
| 4 | Expendable US | `1ad3ccc4bb61` | `593BB9E7` | 4,937 | 0 |
| C | Re-Volt US (control) | `78b9fec622e6` | `070F7850` | 19,735 | 1 (1 restart) |

- Every run used the reader the merge routes it to. The merge is
  accepted: `78b9fec622e6` is the CD music reader and `1ad3ccc4bb61` the
  Expendable reader. The trial files `-a3`, `-b3` and `-exp3` can be
  deleted from the card.
- Rush 2049 beta asks for no CD audio in the time played, as on reader B
  last round.
- Re-Volt's one underrun and restart match its 18 December run on `d485`.
- The owner's B-at-splash silence was a delay, not a stop: the menu music
  started late, and each action pushed it later. Fixed in
  [docs/kui-splash-music.md](kui-splash-music.md).
