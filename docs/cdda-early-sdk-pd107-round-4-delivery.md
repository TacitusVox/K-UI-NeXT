<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: early SDK pd 1.07 round 4, Godzilla and Monaco (delivery)

Built and packaged 13 December 2026 (CST; packaged 19:53 CST,
America/Chicago). **Not yet run on the console.** The independent read of the two source commits found no defect that changes a result (below).

- Spec: [cdda-early-sdk-pd107-round-4-spec.md](cdda-early-sdk-pd107-round-4-spec.md).
- Step 0, F-1's review on the model's memory:
  [evidence](evidence/cdda-early-sdk-pd107-round-4-step0/README.md). The
  stop rule did not fire: for Godzilla Generations (502) and Monaco Grand
  Prix Racing Simulation 2 (J, 753) the stage's table route at the call,
  the stage's replay and its checks, the lease's 11 checks at the return
  and the five live comparisons all pass on the model's memory.
- Build checks: [evidence/cdda-early-sdk-pd107-round-4](evidence/cdda-early-sdk-pd107-round-4/README.md).
- The round it follows: [cdda-early-sdk-pd107-round-3-delivery.md](cdda-early-sdk-pd107-round-3-delivery.md).

## What changed

K-UI only, in two source commits, each reaching only its own program.

- `11f7e07a` (Godzilla Generations, J): syMalloc 1.01's start-up call
  through the wrapper form (spec 3.3). `v101_wrapper()` in K-UI's record
  builder, under `KUI_NATIVE_PD107_DISCOVERY`. K-UI logs "Native reader:
  start-up call through a wrapper" and never stores such a record, so it
  is built again at each launch (3.7).
- `8f841f10` (Monaco Grand Prix Racing Simulation 2, J): layout rule D2
  as the pd 1.07 layout's last pass, under `KUI_NATIVE_LAYOUT_RULES`, only
  where the first form finds no root and the rules are asked (3.5); and
  Monaco's start-up row, with line 2 of the row check admitting family 7
  under `KUI_NATIVE_PD107_DISCOVERY` (3.6).
- `fb41effd` the reader-inputs record. No source change.

The CD music reader does not change: `36dda6dc085a` rebuilds
byte-identical at both source commits (check 2), and stays on the card.

New file [count]:
- K-UI: build `fb41effd8238`, 3,896,312 bytes, SHA-256
  `c7da5740ecbcf5ba8cc7576b96f0efa764d0a8dd1920a8d06a26352b792af717`,
  payload 3,896,248 bytes, CRC32 `6E9593C4`; docs/gui-lines.md's recipe
  in a clean worktree at `fb41effd`. The CART title route is kept.

Room [count]: `runtime.kui` +24 bytes (code +2,264 bytes, into the first
segment's alignment gap); under the spec's 4 KiB stop rule. Reader: 0.

## Checks

Step 0 and the spec's checks 1 to 8, with `runtime_package verify`,
`--verify-gui`, `check_gui_lines.py` and the ZIP's extract-and-verify.
All pass; details in the build record. In short:
- 1: the base reader and K-UI rebuild to their recorded bytes.
- 2: at each source commit the reader rebuilds `36dda6dc085a`'s bytes;
  the three shared files preprocess equal to `98e7183e`'s.
- 3: the host cases of section 4; `run_native_exit_rules.sh` in all eight
  states at each commit.
- 4: commit 1 changes only 502, commit 2 also 753: UNSUPPORTED → READY,
  not stored, with the spec's record digests and log lines; every other
  row equal; READY 180 → 182; the CART title route's admission on
  `be05b52800ec`'s bytes, 140 cases.
- 5: every other reader keeps its bytes, the CART lease reader included.
- 6: the stage's replay accepts both records, and 583's and 868's.
- 7, 8: the witness pins as at the base; room.

## The independent read

Run 13 December 2026 by a separate agent at high effort, read-only,
over the source diffs of `11f7e07a` and `8f841f10` (its checkout had no
`.deps`, and it did not have the commits' tests) against the spec and the
base `6df66120` (the same source as `98e7183e`). **No defect that changes
a result.** Low notes, none fixed this round:

1. **The helper goes by distance only**
   (`kui_vmu_native_heap_call_is_wrapper()`, `include/kui/vmu_native_heap.h`).
   A wrapper-form record whose caller's JSR sat 2 to 16 bytes after the
   slot's load, just past the wrapper, would get no line and be stored.
   That is the spec's own definition (3.3, "K-UI's helper"); in Godzilla
   the call comes before the load, and no row of the 426 changes.
   Closing it is a spec change.
2. **Condition 3 accepts an RTS with any delay slot** (`v101_wrapper()`
   step 3), where the tail rule asks for RTS then NOP. As the prototype
   and the spec's wording ("an RTS and its delay slot"); nothing falls
   through either way.
3. **A comment overstates the check:** step 5 and 6's comment says no
   word may name "the two halfwords before" the entry; the code refuses
   entry-2 only, as the tail rule does. Entry-4 is the RTS or a zero
   halfword.
4. **Test gaps** (none hides a defect found): no JSR within 16 bytes; two
   loads of the naming word; a MOVA reaching the slot; two starts giving
   different pairs; the helper at 16 and 17 bytes. Commit 2's plumbing
   (the rules through `kui_vmu_native_discover_layout_pd107()` and
   `discover()`) has no host unit test; the 426 run (753) covers it.
5. It saw that, with commit 1's source alone, the base cache test's
   direct family-7 fixture reads as a wrapper and fails at its store
   check (line 2309). Commit 1's test change gives that fixture a call 8
   bytes after its load (build record, "Where the spec was read"); the
   runner passes in all eight states at both commits.

Checked with no finding, by its reading: conditions 1, 2 and 4 to 9 as
written; every read of the whole-image scans inside the image, the
table's end overflow caught by `span`, aliases compared by physical
address; the store rule (direct family-7 records stored as before); the
log order; D2 only where the first form found no root and the rules ask
for D1 and D2; Monaco's row against the spec's values, under the switch;
the switches set on K-UI objects only. It ran the eight-state runner on
the source diffs (states off to early pass; pd107 stops at note 5, since
it had not the commits' tests) and preprocessed the three files without
the discovery switch: none of the new code appears. Not checked by it:
the commits' tests and the witness test, the 426 comparison, the reader's
bytes, room.

## Delivered

- `KUI-CD-Music-pd107r4-13DEC2026-1953-CST-fb41effd8238.zip`,
  11,475,555 bytes, SHA-256
  `b08811c7f4dab34c86c28325a3c02345e4ec1ba632dc57b34943b827b0524213`.

| Path | Status | Build | Bytes | SHA-256 | CRC32 |
|---|---|---|---:|---|---|
| `KUI/boot.kui` | changed | `fb41effd8238` | 3,896,312 | `c7da5740…2af717`[^h] | `6E9593C4` |
| `KUI/runtime.kui` | changed, identical | `fb41effd8238` | 3,896,312 | as above | `6E9593C4` |
| `KUI/SURVEY/STREAM.TXT` | changed, blank, 100 slots, ID `D2CD195C1495D094F739066F356B785F` | | 154,112 | `98a05416…34c06293` | |
| `CONTROL/KUI/boot.kui`, `CONTROL/KUI/runtime.kui` | control, the accepted K-UI | `98e7183e1f40` | 3,896,288 | `b4fb080b…a41f3bd` | `1A03FAF3` |

[^h]: Full: `c7da5740ecbcf5ba8cc7576b96f0efa764d0a8dd1920a8d06a26352b792af717`.

- Retained, not in the archive: `KUI/apps/games/retail-native-cdda.kui`
  (the CD music reader `36dda6dc085a`, 368,584 bytes, SHA-256
  `9aab6ad6…6b6115d1`, CRC32 `E09EB6B7`; listed as retained in the
  inventory), `KUI/apps/games/retail-native-cdda-cart.kui` (the CART lease
  reader `be05b52800ec`), every other reader, adapter and helper under
  `KUI/apps`, the Windows CE and Smash Pack modules, banks and selection
  records, settings, virtual VMU cards, saves and games.
- No KUP, no updater catalog entry, no bank, no activation record, no
  user data.
- `gui-lines.json` `installed` is now `fb41effd8238`. The README's first
  step: confirm the Diagnostics page's first line names `fb41effd8238`.
- Verified: extracted to a fresh folder, `sha256sum -c SHA256SUMS.txt`
  all OK, no extra file; every file's size and SHA-256 equal to
  `INVENTORY.json`; `boot.kui` = `runtime.kui`
  (`evidence/cdda-early-sdk-pd107-round-4/package-verify.txt`).
- Packager: `evidence/cdda-early-sdk-pd107-round-4/package.py`; copies
  of README, INVENTORY and SHA256SUMS there as `package-*`.

## The run

Background loading New (X), CD music On, Virtual VMU Off; a cold CD boot
from the copied root before each disc (not Restart K-UI). Bring back
`KUI/SURVEY/STREAM.TXT`.

| Run | Disc | Before | Look for |
|---|---|---|---|
| 1 | Godzilla Generations (J), if at hand | Refused | Starts, the pad works; music for a few minutes, past the first loading screen, into a stage if it can |
| 2 | Monaco Grand Prix Racing Simulation 2 (J), if at hand | Refused | The same, into a race; note dry rings and the report's re-binds |

- **No controls.** AGENTS.md (13 December): the change reaches only the
  two named programs, and host checks show every other program's route
  and record (check 4) and every reader's bytes (checks 2 and 5)
  unchanged.
- **The discs:** whether the owner has them is not known. A disc not at
  hand is not run, and the record will say so.
- The reading table is the spec's section 7 and the archive's README.

## Console result, 14 December 2026

The owner's run, two slots in `KUI/SURVEY/STREAM.TXT`
([file and decode](evidence/cdda-early-sdk-pd107-round-4/console-2026-12-14/),
SHA-256 `f2e27adb…0defd42786`), both from reader `36dda6dc085a`. Only K-UI
`fb41effd8238` admits these two, so it is the K-UI that ran [console,
code]. The owner: "Appears to have worked", and earlier "Monaco worked,
though".

| Slot | Program | CRC-32 | CD music | Game's PLAY / PAUSE | Drive at the save | Dry |
|---|---|---|---:|---|---|---:|
| 0 | Monaco Grand Prix Racing Simulation 2 (J), T17701M (753) | `67EE1F51` | 60.5 s | 2 / 1 | playing | 0 |
| 1 | Godzilla Generations (J), HDR-0004 (502) | `34014C5F` | 122.6 s | 3 / 3 | paused | 0 |

- [console] Both started under the new K-UI and played with CD music. No
  stop page. No play refused or lost; no stream not begun; card blocks
  rebuilt 6.4% (Monaco); no read-ahead window given up.
- [console] Monaco: the serial route was bound again 2 times, with no
  refusal, so a second set-up (as the US version's) is likely and the
  re-bind held on pd 1.07's table [inference]. It streamed without a
  spare timer (73 streams), as Monaco (US) and (PAL) do, and still ran
  0 rings dry.
- [console] Godzilla: 85 streams with the game's spare TMU1.
- Not reported by the owner: pad, where the console went at the end;
  the games' own exit is still not exercised.
- Godzilla Generations: Maximum Impact (J) is a different program, not
  in the 426 corpus: K-UI refused its CD music. Not part of this round.

## Accepted, 14 December 2026

The owner: "Yes accept it, and start the F-1 study on Opus max". K-UI
`fb41effd8238` is accepted with the CD music reader `36dda6dc085a`
([accepted-progress.md](accepted-progress.md)).

## Not established

- Any console behaviour. The spec's section 10 stands.
- Repeat-launch time: neither record is stored, so each launch builds it
  again. Not measured.
- The stage-end and route re-bind linked tests: not run (the reader is
  unchanged); the spec's checks do not name them.
