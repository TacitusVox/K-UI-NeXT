# Early SDK round 1: build evidence

12 December 2026, 19:15 CST (America/Chicago). Host and linked evidence
only. No console test has run. The spec is
[docs/cdda-early-sdk-spec.md](../../cdda-early-sdk-spec.md). Check 9, the
one independent read, is a separate agent's work and is not recorded here.

The originals were read in place with `python3 -I`, by scripts kept here,
outside the game folders. No program, disc data or save is in this folder.
The JSON outputs hold ids, addresses, counts, flags, SHA-256 values and a
few 16-bit literal values the spec itself names (the layout's offsets).

## Commits

| Commit | What it holds |
|---|---|
| `2e92c839c1aa` | The reader's side: spec 3.1, 3.2's header, 3.5 to 3.8. With `TOY_EARLY_SDK=0` the CD music reader keeps `87b0cf7e4123`'s bytes |
| `c0f17b54d131` | K-UI's side: spec 3.3 and 3.4, with host tests and the witness statement |
| `daa1ec0316e1` | The reader-inputs record: `reader_inputs_sha256` `b9e1b9449cb52635c54121ae8d68b9a092412c54f7d8d98a39ecf7d65da55589` from `tools/stage_distribution.py --print-reader-inputs` at `c0f17b54` |
| this one | This folder |

## The two modules

| Module | Build | SHA-256 | Payload |
|---|---|---|---|
| `retail-native-cdda-2e92c839c1aa.kui` (the CD music reader) | `2e92c839c1aa` | `2fa4d805807f88316d35b7fa9492612622e71b3c95e0d31545d1eb309a702865` | 366,120 bytes; payload 366,056, CRC32 `0AFE03D3` (`runtime-package-verify.txt`) |
| `kui-runtime-daa1ec0316e1.kui` and `kui-boot-daa1ec0316e1.kui` (K-UI) | `daa1ec0316e1` | `c68262f3509a04b893ebc52abf97984390c18b63e4c23483f3f57ed3176dacec`, the two files identical | 3,876,580 bytes; payload 3,876,516, CRC32 `4703A32C` (`outputs/gui/gui-verify.log`) |

The reader was built by `build.sh` in a clean worktree at `c0f17b54`
(K-UI's commit changes no reader byte: the same label at `2e92c839` and
at `c0f17b54` gives the same module). K-UI was built by `gui.sh` in a
clean worktree at `daa1ec03`:
`bash tools/build_distribution_gui.sh --candidate`, then
`python3 tools/runtime_package.py build build/kui-runtime.elf runtime.kui --build-id daa1ec0316e1`,
and `boot.kui` is a copy of `runtime.kui`.

## Room (spec 3.11)

`outputs/room.txt`. Against `87b0cf7e4123`'s build:
- stage: `stage.bin` 356,796 to 357,864 bytes (+1,068; `.text` +288,
  `.rodata` +780); stage end `8CED55A8` to `8CED59E8` (+1,088). Under
  the 4 KiB stop.
- worker: `native-worker.bin` 51,840 to 52,512 (+672; `.text` +672,
  `.rodata` −24, `.data` +4); free to the stack 4,612 to 3,940 bytes
  (672 used). Under the 1 KiB stop.

## Checks (spec 5)

| # | Kind | Result | Output |
|---|---|---|---|
| inputs | original-backed | The study's `inputs.py`: 426 programs, 426 equal to the corpus list; the output equals the study's `inputs.txt` | `outputs/inputs.txt` |
| 1 | original-backed, production code | PASS, with one correction (below). Switch off and switch on without bit 29: 426 of 426 rows equal to the base, record digests included. With bit 29: exactly the spec's 7 gain an admitted record, family 4, replay and encode true, pools as the spec's table. The other 24 pd 1.09 programs are refused as `landing.json` says: B 9, C 6, E 9. Every record the harness wrote (13) is refused by the decoder built without the switch at `schema()`, with the family check false | `check1.sh`, `check1_wires.py`, `old_decode.c`, `check1_compare.py`; `outputs/check1-compare.txt`, `check1.log`, `check1-*.json` |
| 2 | original-backed | PASS. Discovery resolves in the 31 pd 1.09 programs and in none of the other 395. Its roles equal `driver.json`'s in 31 of 31. The entry and constructor word literals are today's less 8 in 31 of 31. The layout binds in 24; the 7 that do not have 0 or 2 roots in `layout.json`. Each of the four refusals applies in 31 of 31 and leaves no record: window word 0 (not found), `10EC` −3, second server −2 (ambiguous), consumer word −3 | `pd109_run.c`, `check2_compare.py`; `outputs/check2-*` |
| 3 | original-backed | PASS. Without the switch, `early_family()` equals the base build in 426 of 426 (−1 41, 0 256, 1 129), and agrees with `sci.json`. With it, 1 in the 31 and the same as without it in the other 395. Both refusals give −1 in 31 of 31 | `sci_run.c`, `check3_compare.py`; `outputs/check3-*` |
| 4 | linked | PASS. `TOY_EARLY_SDK=0` at label `87b0cf7e4123` gives `971504bf…a702a701`, the accepted bytes. The other readers' bytes are equal before and after (B and A for all four), and the 24 CE recipes do not differ. `test_native_compact_background_profile.py` passes | `outputs/check4-switch-off.txt`, `check4-readers.txt`, `check4-compact-profile.txt` |
| 5 | original-backed | PASS, 9 of 9. For the 7 the submit is at 2 mod 4, the family-4 words pass, and the encoder gives `D001 402B 0009 lo hi 0009`, which loads the hook. For POD SpeedZone (US, pd 1.50) and KOF Dream Match 1999 (US, pd 1.46): today's words and today's patch. All 31 family-4 programs pass the words | `check5.sh`, `install_run.c`; `outputs/check5-install.txt` |
| 6 | authored model | PASS. Both tails on `tests/sh4_mini.py` in the new reader's linked worker | `outputs/check6-7-early-sdk-host-tests.txt` |
| 7 | authored model | PASS. 3,580 checks: family 4 accepted on 8 images and refused on 16 at the other layout. The existing live, peripherals and stress tests pass unchanged with the switch off; the live test also with it on | `outputs/check6-7-early-sdk-host-tests.txt`, `check7-families-1-3.txt` |
| 8 | linked | PASS, except the known failures below. `make test-game-vga`, `test-game-tv60`, `test-game-low-keep`, `test-game-port-split` pass. The VGA catalog and handoff in the new module pass (`vga-new.txt`). `tests/test_stage_tv60.py`, `test_stage_memory_fit.py`, `test_stage_low_keep.py` pass at stage end `8CED59E8`. `runtime_package.py verify` passes on both modules. K-UI's production admission passes for the exact new reader (122 cases) and the synthetic one, and `--verify-gui` passes against every staged module. `check_gui_lines.py` passes at `daa1ec0316e1`. The witness test fails at its old statement (now line 149) as the base fails at line 121; no earlier statement fails. Its four pins that hold at the base still hold, and the layout step's text still hashes to `23f5ba56…f28f9b7d` | `standing.sh`, `gui.sh`, `witness_pins.py`; `outputs/check8-*`, `outputs/gui/` |

The switches' reach in K-UI's build (`outputs/check8-switch-reach.txt`):
all 263 K-UI compiles carry `KUI_NATIVE_EARLY_SDK=1`; the discovery switch
is on exactly the four objects the spec names; the admission switch on
`games_retail.c` only. `exit-rules-host` reruns
`tests/run_native_exit_rules.sh` in the clean worktree, its "early" state
included (`outputs/gui/exit-rules-host.log`).

## Known failures seen

These were failing before this round and are not repaired:
- `tests/test_games_native_witness.py` at its old statement, now line 149
  (line 121 at the base).
- `toy-wire-linked-check` stops at `tests/test_toy_cdda_page_relocate.c:135`.
  The target's remaining steps then run by hand and pass
  (`outputs/check8-linked-check-after-relocate.log`).
- `tests/test_toy_route_rebind_linked.py` with its built-in sizes fails
  (30,688 and `8CED4FC8`). Given `30656 2688 8ced59e8`, it passes.

`make test-toy-test-switches` was not run: the spec's checks do not name
it.

## Where the spec was wrong

Each time the reading that changes least was taken.

1. **The gate's literal.** The spec's field table says `lock_cell` is
   "the gate's literal". In the programs, the gate's literal is the
   manager cell. The lock cell is the DMA start routine's load before its
   `TAS.B` (as 3.3 item 2 says), and the same cell in the three later lock
   loads. The values equal `driver.json`'s in 31 of 31.
2. **The submit's alignment.** 3.6 says the arm "takes 2 mod 4" for
   family 4. The code requires exactly 2 mod 4 for family 4 and 0 for
   families 1 to 3. All 31 pd 1.09 submits are at 2 mod 4.
3. **Today's values with the switch off.** The helpers of 3.2 are macros
   of today's expressions when the switch is off, not functions, so the
   reader keeps `87b0cf7e4123`'s bytes (check 4).
4. **The coherence gate.** 3.5 keeps the install predicate as pinned. The
   gate is skipped at the stage's call site for family 4. The two early
   tests in the coherence code take `kui_vmu_native_cached_lock()`, which
   among families 1 to 3 is true for family 2 alone, as today's test. The
   gun flag's blocked span is 0 where
   the family has no gun (`kui_vmu_native_has_gun()`), 4 as today
   elsewhere.
5. **Two mutation tests.** `tests/test_toy_cdda_card_mutations.py` and
   `tests/test_toy_cdda_survey_sites.py` hold the early-policy line's
   text. They follow the helper's new name; the spec did not list them.
6. **The hook tails' stack.** Check 6 compares the stack at and above SP.
   The word below SP is the tails' scratch for R2, today's too, and is
   dead at the resume.
7. **The layout wrapper's place.** The public
   `kui_vmu_native_discover_layout_pd109()` calls `layout_arguments()`, so
   it sits after that function. It is still before
   `bool kui_vmu_native_layout_discover(`, and the pinned text does not
   move (check 8).
8. **The repeat key.** `native_repeat_key_text()` takes the family-4 text
   as a new argument. A wrapper with the old signature passes false, so
   every other caller is unchanged.
9. **What K-UI stores.** The spec says a family-4 record has no layout
   rule, no syMalloc 2.01 and no start row (true in the 426, check 1). A
   family-4 record that has any of them is not stored, rather than given a
   combined key.
10. **The witness statement's place.** The new statement sits before the
    old line 121, as the spec asks. The old statement therefore moves to
    line 149.
11. **The admission switch in host tests.** The "early" state of
    `run_native_exit_rules.sh` sets `KUI_NATIVE_EARLY_SDK=1` and the
    discovery switch, not `KUI_NATIVE_EARLY_SDK_ALLOWED`. The cache test
    sets that value itself, as a variable, to test both answers.
12. **Check 1's "every other row equal".** Thirteen rows differ, not 7.
    The other 6 are the C programs: Star Gladiator 2 (2 discs) and Plasma
    Sword (2) now get a record that overlaps the stage, and Pro Yakyuu
    Team de Asobou 922 and 924 one whose pool is too small. K-UI refuses
    all 6 by the pool rules, as `landing.json` predicts (C 6). With bit 29
    and Virtual VMU Off their refusal is now the pool refusal instead of
    the SDK refusal. No launch that is refused today starts.
13. **driver.json's entries.** For 455 (CART), `driver.json` lists a null
    candidate beside the entry. Check 2 compares the non-null ones.
14. **sci.json's result.** `sci.json` does not record `early_family()`'s
    result. Check 3 compares against a build of the base's code, and
    checks `sci.json` by its parts (no stub gives 0; one stub with the
    reviewed initializer and its parts true gives 1).
15. **Families 1 to 3 with the switch on.** The peripherals and stress
    tests include `vmu_native_passive.c`. With the switch on it reads the
    worker's new data word `kui_vmu_native_passive_submit_pd109`, which
    these unchanged tests do not define. They are built with the switch
    off, as their targets build them.

## Not established

- Any console behaviour. No console test has run. Whether the 7 start,
  keep their pad, and play their music is the console round's question
  (spec 7).
- The independent read (check 9). A separate agent does it.
- The entry, wrapper and API code of pd 1.09 were found by their calls
  and are not hashed (spec 10).
- Whether pd 1.09 needs more than pd 1.46's early-server policy (spec 10).
- The 24 CE recipes and the other readers are checked by their bytes only.
- No object comparison against the installed K-UI was made; the spec does
  not name one.
- `docs/gui-lines.json` is not updated: this K-UI is not delivered yet.
  (Updated in the delivery's commit: [delivery](../../cdda-early-sdk-round-1-delivery.md).)
