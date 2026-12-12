<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: TMU2 set back before the game, round 1 (delivery)

Built and packaged 11 December 2026 (CST). Run on the console the same
night: all three runs without a fault
([Console result](#console-result-11-12-december-2026)). **Accepted by the
owner 12 December**; MagForce Racing (E) counts as playable.

- Spec: [cdda-tmu2-reset-spec.md](cdda-tmu2-reset-spec.md).
- The cause: [MagForce title study](cdda-magforce-title-demo-study.md).
- Which programs read TMU2 the same way:
  [cdda-tmu2-reload-count.md](cdda-tmu2-reload-count.md).
- Build checks: [evidence/cdda-tmu2-reset-round-1](evidence/cdda-tmu2-reset-round-1/README.md).
- The owner's words: "Yes, build it on Opus high and run the count".

## What changed

One file: the CD music reader. K-UI stays `70cec325e38a`; every other
reader keeps its bytes.

- Commits: `5e4a7842` (switch `TOY_TMU2_RESET`; stage only: just before
  the game's bootstrap 2, the stage writes FFFFFFFF to TCOR2,
  `FFD80020`, and then to TCNT2, `FFD80024`; TCR2, TSTR and the other
  timers stay as found; test `tests/test_stage_tmu2_reset.py`) and
  `1685edd3` (the reader-inputs record).
- The new reader [count]: build `5e4a7842d3c6`, 364,140 bytes, SHA-256
  `75f02bbcea9395e1fc3e6707a7fa278deea3d80619d85dbb21a7aec84f2a9650`,
  payload CRC32 `38C335E8`. Kept as
  `evidence/cdda-tmu2-reset-round-1/retail-native-cdda-5e4a7842d3c6.kui`.
- Recipe: `4cb9553b3834`'s plus `TOY_TMU2_RESET=1`.
- The stage still ends at 8CED5228. `_kui_retail_stage_main` grew from
  7,160 to 7,172 bytes. The auxiliary is unchanged. [count]
- The linked stage, read in the main session [program]:

      8CE06E04  mov.l  ...,r2       ! FFD80020
      8CE06E06  mov    #-1,r1
      8CE06E08  mov.l  r1,@r2       TCOR2
      8CE06E0A  mov.l  r1,@(4,r2)   TCNT2
      8CE06E0C  mov.l  ...,r1       ! 8CE21EF0 _kui_retail_bootstrap_enter
      8CE06E0E  jsr    @r1

  The two calls just before it are display lines. The bootstrap entry
  has this one caller.

## Checks

From the build record [program, count]:
- Passed:
  - the new test, six checks: no store to TCR2 (FFD80028) in either
    build; no store to TCOR2 or TCNT2 with the switch off; in
    `_kui_retail_stage_main`, FFFFFFFF to TCOR2 at 8CE06E08 and to TCNT2
    at 8CE06E0A, then bootstrap 2 at 8CE06E0E with no call between;
    FFD80020 is a literal once, used by the stores only (TCNT2 is a
    displacement from it), and not in the switch-off build; the other
    timer literals are the same set in both builds; the images the
    stage carries hold the same timer words in both builds;
  - switch off gives `4cb9553b3834`'s bytes (`6b6f3400…3770182f`)
    before and after the change, from the same toy-suite-config file;
  - `readers.sh f9d86500 5e4a7842`: control `2169b7ca8619`, dual
    `f8807cb16561`, Test 84 dual `4abc63b0cc58` and the physical root
    identical; 0 of 24 Windows CE builds differ;
  - `parts_in_module.py`: both low readers (five copies) and the
    worker's image differ in the label only, the worker's record in its
    hash words only, the auxiliary identical; the stage differs by
    design;
  - `check_gui_lines.py --installed-has 7b22fd20`; K-UI
    `70cec325e38a`'s production admission (`make
    test-games-native-cdda-route`, 122 cases) and
    `runtime_package.py verify`;
  - VGA: `check_native_test_vga.py` and `make test-game-vga` (64
    profiles);
  - standing tests: tv60, memory_fit, low_keep, distribution (after
    commit 2); `stack_depth.py` output identical to `4cb9553b3834`'s.
- Known failures with the same text: `toy-wire-linked-check` at
  `test_toy_cdda_page_relocate.c:135` (the remaining steps pass by hand;
  its message now names Makefile line 1362, was 1352);
  `test_toy_route_rebind_linked.py` with its built-in sizes (passes given
  30,656, 2,688 and 8CED5228).
- Not run:
  - **placement of the 426 programs** (spec 4.4). The stage end did not
    move, and that end is the harness's only stage input, so both runs
    would have had the same inputs. `4cb9553b3834`'s round placed the
    426 at 8CED5228. The round-3 harness binary had also been deleted
    with the scratch clean-up. [inference]
  - `test_stage_hook_putback.py` and `test_native_top_stack.py` (they
    carry mutation cases; this change touches neither the put-back nor
    the top stack);
  - `test_toy_wire_report.c:423` and the report tool's slot rows;
  - mutation tests (the owner's word of 8 December); no allocator run
    (spec 4.4).
- **Deviation:** one provisional build with `BUILD_ID=aaaaaaaaaaaa`, not
  delivered, was used to read the disassembly and write the new test.
  No existing test file was changed.
- **The read:** as spec 4 asks, no review agent. The main session read
  the commit's diff against the spec, the linked instructions above, the
  file's hash and its runtime header, and the build record.

### Where the spec was wrong

The build found three statements in the spec that do not hold as
written. None changes the design.
- **4.2, the other timer literals.** The spec expected the card reader's
  TSTR and TMU1 registers. The card reader is not in the stage's own
  code. The three words, FFD80004, FFD8001C and FFD80028, are the
  constants of the timer-dispatch match in `src/core/vmu_native_layout.c`
  (`timers`), compared against a game's literals, never stored to.
- **2.4, "No stage code names TMU2's registers today".** FFD80028 is
  TCR2 and is named as one of those constants. What holds: no stage code
  writes TMU2's registers before this change.
- **4.2, "not in OFF's stage at all".** stage.bin carries other parts'
  images. The auxiliary's image holds FFD80020 (and FFD80028) in a
  table, identical in both builds. The test applies the check to the
  stage's own code and requires the carried images' timer words to be
  the same in both builds.

## Delivered

`KUI-CD-Music-TMU2-Reset-Round-1-11DEC2026-2334-CST-5e4a7842d3c6.zip`:
439,093 bytes, SHA-256
`787a48aa47b70659867019f3ae598573ccfebe400b0a85b34d136b2fdc4333be`.
Kept outside Git at `build/tmu2-reset-round-1/delivery/out/`.

| File | Build | Bytes | SHA-256 | Payload CRC32 |
|---|---|---|---|---|
| `KUI/apps/games/retail-native-cdda.kui` | `5e4a7842d3c6` | 364,140 | `75f02bbc…4f2a9650` | `38C335E8` |
| `KUI/SURVEY/STREAM.TXT` (blank, 100 slots, ID `259D6E4C19B230B96349F191E714773B`) | | 154,112 | `9d409396…c5c9e7ca` | |
| `CONTROL/KUI/apps/games/retail-native-cdda.kui` | `4cb9553b3834` | 364,140 | `6b6f3400…3770182f` | `AE6C8BF6` |

- README, inventory and sums: `package-README.txt`,
  `package-INVENTORY.json`, `package-SHA256SUMS.txt` in the evidence
  folder; the script is `package.py`, the README's source
  `README.template.txt`. The ZIP was unpacked, every sum holds, and the
  three files match the evidence copies.
- A first packaging at 23:32 CST, with the same report ID, was replaced
  two minutes later to rewrap three README lines and reword one. It was
  not sent.
- The README asks the owner to confirm the Diagnostics first line,
  `Running K-UI 3.0 RC1 SD runtime build 70cec325e38a`, as always, and
  asks for no photo of it. For a stop page it asks for a photo or the
  PHASE and DETAIL lines.
- **Not in it:** K-UI, other readers, KUPs, banks, selection records,
  settings, saves, games. `docs/gui-lines.json` is unchanged.

## The round asked for

Background loading New, CD music On, Virtual VMU Off, a cold boot before
each disc:
1. KOF Dream Match 1999 (US): the control, a match.
2. MagForce Racing (PAL): "press start" left untouched, with a rough
   count of how long it stays before the demo (expected about a minute;
   under a second before this fix); the two screens before the title,
   about 3 s each, if noticed; then Start, the menu and a race with
   music.
3. EOS (PAL): the menu and a race; anything different from its run of
   9 December.

The spec's section 5 put MagForce first and allowed "at most one more CD
music disc, chosen from the count". KOF runs first, as in every earlier
round. EOS is the one more disc: of the 14 CD music discs the count
puts with MagForce, only MagForce (E) and EOS (E) launch with CD music
On today. [count, record]

How the result will be read (README and spec 5):
- "Press start" stays about a minute: the cause was right and the fix
  works.
- The demo again within a second or two: the diagnosis or the write is
  wrong. Diagnose before anything else is built.
- KOF changed: the change reaches more than TMU2.
- EOS worse than on 9 December: stop using this reader and report.

## Console result, 11-12 December 2026

Files in `evidence/cdda-tmu2-reset-round-1/console-2026-12-12/`
(`STREAM.TXT`, `survey-read.txt`, `report-decoded.txt`,
`owner-notes.txt`). The owner: "Magforce worked that time without
issues. Strange. No games had issues that round".

Three slots, each with a saved report, all build `5e4a7842d3c6`
[console]:

| Slot | Game | Music | Dry | First error | TMU2 control at the first stream |
|---|---|---|---|---|---|
| 000 | KOF Dream Match 1999 (US) | 47.8 s | 0 | 0000 | `0020` |
| 001 | MagForce Racing (E) | 44.1 s | 0 | 0000 | `0020` |
| 002 | EOS (E) | 57.0 s | 0 | 0000 | `0022` |

- **MagForce's TMU2 no longer underflows.** On `4cb9553b3834` its
  control read `0120` at the first stream (UNF set: K-UI's one-second
  reload had run out). Here it reads `0020`: no underflow since the
  game started. Counting down from FFFFFFFF takes about 5.7 minutes.
  This is what the fix predicts. [console, inference]
- The owner reports no issue in MagForce, so the instant demo is taken
  as gone. How long "press start" stayed was not stated. [record]
- EOS sets TMU2's clock itself (`0022`, no UNF) and played as on
  9 December by the owner's account. KOF as before. The reader took
  TMU1 in all three, as designed.

### Accepted, 12 December 2026

The owner: "Yes accept it and count magforce as playable".
`5e4a7842d3c6` is the accepted CD music reader and supersedes
`4cb9553b3834` ([accepted-progress](accepted-progress.md)). MagForce
Racing (E) moves from "within reach" to playable.

## Not established

- How long MagForce's title waited, in seconds.
- What a console's boot ROM leaves in TMU2 (the study did not examine
  it).
- Whether any CD music game relied on K-UI's one-second reload. None is
  known. [count]
- MagForce with CD music Off, and the US disc: this round does not
  change them.
- The other 12 CD music discs and the 9 other programs that read TMU2
  like MagForce: refused today, or launched only on readers this round
  does not change (MagForce US runs with CD music Off). A fix in every
  reader, or at K-UI's hand-over, is a lead only.
- MagForce's race and lap times on the same clock: not traced.
- Placement of the 426 programs was not rerun (above).
