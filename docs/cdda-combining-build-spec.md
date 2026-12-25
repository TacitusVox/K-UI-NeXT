<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: the combining build (spec)

Written 15 December 2026 (CST). Docs only: nothing built, nothing measured.
Base: `claude/hopeful-franklin-iw92h9` at `94930b2e`.

## 1. Answer in short

- K-UI: **no new K-UI.** The installed `58dc682931a2` already carries every
  K-UI piece, round 2b's rows included [code: git ancestry].
- Reader: the installed S5 reader `713ffc33dbcf` already carries every
  **accepted** reader piece [code: ancestry; recipe flags].
- The one piece it lacks is round 2b's reader side (`TOY_HEAP_DIRECT`,
  bit 22). **Round 2b is delivered and run, not accepted** [record]. So:
  - if the owner accepts Cool Boarders Burrrn 169 on round 2b's run, the
    combining build is **one reader-only build**: S5's recipe plus
    `TOY_HEAP_DIRECT=1`;
  - if not, **there is nothing to build**: the installed pair
    (`58dc682931a2`, `713ffc33dbcf`) is the combined build.

## 2. Inventory

"In K-UI" means an ancestor of `58dc6829`; "in reader" means an ancestor
of `713ffc33` and its flag in S5's recipe
(`docs/evidence/cdda-s5-cached-route-bind/build.sh`) [code].

| Piece | Status | Commit(s) | Module, switch | In installed K-UI `58dc682931a2` | In installed reader `713ffc33dbcf` |
|---|---|---|---|---|---|
| F-1 later round 1 | accepted | `005d600b`, `e3690f64` | reader `TOY_ZERO_TAIL=1`; K-UI `KUI_NATIVE_ZERO_TAIL*` | yes | yes |
| Round 1b | accepted | `ccc4bb8a`, `8eec1e9b` | reader `TOY_EARLY_P2_FORM2=1`; K-UI rows | yes | yes |
| Round 2 | accepted | `76ed0379`, `31305dc9` | reader `TOY_HEAP_CALL=1`; K-UI `KUI_NATIVE_HEAP_RESTART_CALL*` | yes | yes |
| Round 3 | accepted | `40a75f06`, `24e67e82` | reader `TOY_LATE_ROUTE=1`; K-UI `KUI_NATIVE_LATE_ROUTE*` | yes | yes |
| A1 | accepted | `75805fbd` | reader `TOY_DISC_CHECK_PASS=1` | n/a | yes |
| S1 | accepted | `84b6a23b`, `7da1cf88` | reader `TOY_ZERO_TAIL_CACHED=1` | n/a | yes |
| S2 | accepted | `5e555cf7` line | K-UI (`KUI_NATIVE_ZERO_TAIL_MARKS`) | yes | n/a |
| S5 | accepted | `713ffc33` | reader `TOY_ROUTE_BIND_CACHED=1` | n/a | yes (it is S5) |
| Launch-prep speed-up | accepted | `dc992ce6`, `d92673ce`, `a2ea2243`, `58dc6829` | K-UI `GUI_SCAN_INDEX=1`, `GUI_GMCACHE_LIST=1` | yes (it is it) | n/a |
| Round 2b, K-UI side | **delivered, run, not accepted** | `9d30e915` | K-UI `KUI_NATIVE_HEAP_RESTART_DIRECT*` (rows 1018, 1019, 169) | yes | n/a |
| Round 2b, reader side | **delivered, run, not accepted** | `18320d3c` | reader `TOY_HEAP_DIRECT=1`, word bit 22 | n/a | **source yes, switch off** (word `0xFF8003FF`, no bit 22) |
| Sound-memory read | failed on the console, shelved | `75d195c7` | reader `TOY_GD_SOUND_READ` | source only (no K-UI object) | not in its lineage; stays **off** |
| CART lease reader | accepted | `be05b528` | own module `be05b52800ec` | — | separate module, retained |

Round 2b's status [record]: `accepted-progress.md` has no round 2b entry;
`gui-lines.json` says "not yet accepted". Its run of 14 December
(`evidence/cdda-f1-later-round-2b/console-2026-12-14/README.md`): Roadsters
×2 stopped after the bootstrap (now shelved); Cool Boarders Burrrn 169
(Taikenban) played menus and a run, with `CD HR N 0` (the heap restart
did not run) and 0 PLAY (no CD music taken).

**Gaps** [code]:
1. Round 2b's reader side: in the S5 reader's source, but its recipe lacks
   `TOY_HEAP_DIRECT=1`. That is the only gap.
2. No other gap. A1, S1 and every F-1 round are in S5's lineage and recipe.
   S2, round 2b's rows and the speed-up are in `58dc682931a2`.

## 3. Recipe (only if the owner accepts 169)

One reader, built from the head of `claude/hopeful-franklin-iw92h9` after
this spec, through `docs/evidence/cdda-stream-ports-round-1/build.sh`
with S5's flags `TOY_CDDA_SHARE TOY_PORT_SPLIT TOY_EARLY_SDK TOY_PD107
TOY_PD107_RAM_END TOY_ZERO_TAIL TOY_HEAP_CALL TOY_EARLY_P2_FORM2
TOY_LATE_ROUTE TOY_DISC_CHECK_PASS TOY_ZERO_TAIL_CACHED
TOY_ROUTE_BIND_CACHED` all `=1`, plus `TOY_HEAP_DIRECT=1`;
`TOY_GD_SOUND_READ` left at its default 0 (the recipe record must not list
it). Label: the build's source commit (one reader-inputs record commit; no
source change). Expected word `0xFFC003FF`. Only role changed:
`KUI/apps/games/retail-native-cdda.kui`. K-UI `58dc682931a2` is not rebuilt
and not shipped; the CART reader `be05b52800ec` stays on the card. The
Makefile has no guard between `TOY_HEAP_DIRECT` and the S1/S5 flags
(`Makefile.vmu-native-toy-suite` 1444-1499) [code]. Reader-only ZIP, so
`python3 tools/check_gui_lines.py --installed-has 9d30e915` (an ancestor of
`58dc6829` [code]).

**Roadsters side effect** [inference from code and record]: with bit 22,
K-UI `58dc682931a2` admits 1018 and 1019 again, and both stop after the
bootstrap as on 14 December. The README tells the owner not to launch
Roadsters with CD music On. Refusing them instead needs a K-UI change (open
question 2).

## 4. Room

Additive deltas from the round records [estimate; sites disjoint per S5
spec 12, record]: A1 base stage end `8CED8188`; 2b +0x400, S1 +0xA0, S5
+0x280.

| Item | Predicted | Stop rule |
|---|---|---|
| stage end | `8CED88A8` | none hard; check 6 rerun at the actual end |
| `stage.bin` | 369,828 (2b 369,016 + S1 160 + S5 652) | 370,024 (2b's stop) |
| worker | 53,056 (2b's) | 53,184 (2b's stop) |
| low resident, aux, front page, low hook | unchanged (sound read off) | any change: stop |
| file | about 378,084 bytes | — |

Stop and ask if `stage.bin` is above 370,024, or if the sum of deltas
differs from 1,852 by more than 32 bytes.

## 5. Host checks (reuse; no new scripts)

0. Step 0 at the head: `check_gui_lines.py` and `--installed-has 9d30e915`;
   S5's recipe (label `713ffc33dbcf`) rebuilds `74aeedca…4a15f369`; round
   2b's (label `9d30e9155a1e`) rebuilds `ed8915b1…d03c`; the CART recipe
   rebuilds `be05b52800ec`'s packaged bytes.
1. The build (section 3); recipe record lists `TOY_HEAP_DIRECT=1`, not
   `TOY_GD_SOUND_READ`; word `0xFFC003FF`.
2. Unchanged modules keep their bytes: S5's `check7.sh`.
3. Round 2b's `heap_tests.sh` and S5's `check3-existing.sh` on the combined
   tree.
4. Stage check at the new end: S5's `check6.sh` (198 READY records, same
   answers as at `8CED8188`).
5. Route with the packaged reader on `58dc682931a2`'s tree: production
   admission (S5's `check5-kui.sh`, 140 cases), and
   `docs/evidence/kui-launch-prep-speed/kspeed_route.sh` with
   `MODULE=<new reader>` on 206 (Dave Mirra PAL), Rippin' Riders, 1018, 1019, 169, 1284, 1399,
   1232: 1018/1019/169 READY, the rest equal to `426-cd-index-k2.jsonl`.
   **The 426 sweep is skipped**: K-UI is unchanged, and round 2b's own 426
   moved only those three [record].
6. VGA: `make test-game-vga`; handoff and catalog in the packaged stage.
7. Room: round 2b's and S5's `room.sh`, section 4's stop rules.
8. One independent read (recipe, inventory, ZIP).

## 6. Console run (one cold launch each; no videos)

CD music On, Background loading New (X), Virtual VMU Off, as the baselines.
The owner checks the Diagnostics first line reads `58dc682931a2`. Bring
back `launch-timing.txt` and `KUI/SURVEY/STREAM.TXT`, with a line per game.
Photos only of a stop page.

| # | Game | Why | Expect | Baseline |
|---|---|---|---|---|
| 1 | Cool Boarders Burrrn (J, Taikenban, 6107174, `85E4B587`) | the change: bit 22 admits 169 | admitted, title and a run | round 2b, 14 Dec |
| 2 | Dave Mirra Freestyle BMX (PAL) | A1, S1, S5 together on the moved stage | `COLD 40 CCR 00000000` about 2 s; `total.action_to_ready` about 11 s; game with music | launch-prep Part B (11.3 s), S5 run |
| C | Rippin' Riders (US), control | round 2b's code sits in the heap-call entry and hooks its call rows use | plays as before | rounds 2 and 2b |

Three launches, one control. All play: accept the combined reader. 169
refused: stop (word or K-UI row). Dave Mirra slow on COLD 40, or the
control changes: stop and compare against `713ffc33dbcf`.

## 7. Not measured

- Whether the DIRECT32 heap restart ever runs on a console (`CD HR N` was
  0 for 169); whether 169 has CD music to play (0 PLAY on 14 December).
- Roadsters: admitted and known to stop (shelved).
- Every other accepted title on the combined reader: host checks 2, 4, 5
  only.
- Whether S1/S5's cached scopes engage on 169 [inference: round 2b's
  programs read `0x105` at the heap call, so S5 does not].
- Virtual VMU On, repeat launches, saves, the games' own exit.

## 8. Effort

| Step | Effort | Ultracode |
|---|---|---|
| Build, checks 0-7, ZIP | high | off |
| Independent read | high | off |
| Recording the console result | medium | off |
| A stop whose page does not show the cause | max (Fable only with the owner's go-ahead) | off |

## 9. Open questions for the owner

1. Accept Cool Boarders Burrrn 169 on round 2b's 14 December run? Yes:
   build section 3. No: nothing to build; the installed pair is the
   combined build.
2. Roadsters: accept that it is admitted and stops (README note), or a
   K-UI that withdraws rows 1018 and 1019 (a K-UI change: new K-UI, the
   426 sweep, more cost)? Recommended: the README note.
3. Run the console round, or accept on host checks alone (S5 spec 12 left
   that to the owner)?

## Decision (15 December 2026)

The owner: "Installed pair is it". No build. The installed K-UI `58dc682931a2` with reader `713ffc33dbcf` is
recorded as the combined build in [accepted-progress.md](accepted-progress.md). Round 2b's reader switch stays
off; Cool Boarders 169 stays refused.

