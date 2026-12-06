# CD music: handoff note, 5 December 2026

For whoever continues this thread. Read `AGENTS.md` first (the two standing
requests at its end govern every step), then this page, then the pages it
links. Branch: `claude/hopeful-franklin-iw92h9`. Everything is committed and
pushed. Nothing is half-built.

## Where it stands

- **On the owner's card:** K-UI and CD music reader `f178e0bc09d5`
  (round 1), confirmed by Diagnostics. Going back: the archive's `CONTROL/`
  (reader `0b7ba38f8142`, K-UI `8e1161da2808`). Since then the CD music
  reader is the leftover-clear reader `da41b0f76480` (it fixed Kanon;
  Monaco still restarts), after the third exit diagnostic
  `c6cac9e5d0d9`. Then the low-area check with the put-back, reader
  `e224d4a93bf9`: one Monaco launch, no page, the same restart (the
  hook's own code is overwritten before Monaco calls it; item 2). Its
  `CONTROL/` puts back `da41b0f76480`. The fix, putting the reader back at
  the hook, is reader `a33a7ad36e7e`: on the console it fixed Monaco and
  kept Kanon and Toy Commander (item 2). Whether the owner keeps it on the
  card or goes back to `CONTROL/` was not said.
- **Checkpoint:** round 1's K-UI and CD music reader, kept with a restore
  archive (GitHub refused a tag from this session):
  [cdda-checkpoint-round-1.md](cdda-checkpoint-round-1.md).
- **Round 1's record:** [cdda-b2-round-1.md](cdda-b2-round-1.md); console
  reading in `evidence/cdda-b2-round-1/console-2026-12-05/reading.txt`.
- **The plan and what is left:** [cdda-coverage-plan.md](cdda-coverage-plan.md).
- **Scoreboard of accepted work:** [accepted-progress.md](accepted-progress.md).

## Round 1's result in one table

| Rule | Discs run | Starts and runs | Soft reset caught |
|---|---|---|---|
| a | Tennis, Seimataisen, Gundam, Kanon, Monaco | 3 of 5 | yes (Tennis) |
| b | Close To | yes | yes |
| c | Giga Wing PAL, J, U | yes | yes (J) |
| d | Toy Racer | yes, 1 dropout in 160 s | not tried |
| e | F1 World Grand Prix T3001M V2.002 | yes, plays | yes |
| f | Boku Doraemon | yes | yes |

The known games and the US Toy Commander's route hold. No rule is
withdrawn.

## Open items, in the order I would take them

1. **Kanon (rule a) leaves by itself right at the start.** The reader's
   page with code `0x100` means the game reached a hooked exit with no
   error. The exit routine is at `0x8C05DDE4`; the program calls it from
   seven places (literals at `0x8C0179E8`, `0x8C01DA34`, `0x8C01EE1C`,
   `0x8C01F0CC`, `0x8C01F38C`, `0x8C03E3D0`, `0x8C04030C`); two follow a
   test by the routine at `0x8C040584`. Not known: which one runs, what
   it tests. **With CD music Off** the installed standalone New reader
   (`e5af01888606`) shows its "RET" page at the start too: Kanon left by
   the firmware's menu return there as well; last read 10 sectors at LBA
   288,060, inside TITLE.PAK. So the exit rule is not the cause.
   Diagnosis, free checks and a diagnostic reader's spec:
   [cdda-kanon-monaco-diagnosis.md](cdda-kanon-monaco-diagnosis.md).
   Since then: the third diagnostic found the cause (a length word Kanon
   never sets, holding K-UI's leftover memory), and the next reader is
   designed, built and delivered (reader `da41b0f76480`); on the console
   it fixed Kanon. Monaco still fails, now after the bootstrap screen:
   [cdda-leftover-memory-clear.md](cdda-leftover-memory-clear.md).
2. **Monaco Grand Prix PAL (rule a) restarts before the bootstrap
   screen.** Its launch record is on the card, so the reader's first
   stage had begun. Program 2,092,772 bytes, the largest of the 14.
   **With CD music Off** the bootstrap screen comes, then the picture
   distorts and stays black: a different failure point. Free checks
   first (same page); no reader change proposed yet. Since then, the
   study (same page, "Monaco: the study"): any crash or unhandled
   interrupt after Monaco's SDK set-up leaves through the firmware's
   system return, which is the silent restart. Only the CD music reader
   runs inside Monaco's start-up (its lease, at the heap initializer).
   The event that fires is not known; a diagnostic is described there,
   not built. Later still (same page, "Monaco: the start-up stack reaches
   the low reader"): Monaco's step 5 takes a second 16 KiB frame, so its
   calls' frames are written over the CD music reader's serial entry and
   division helper (`8C0072E4`–`8C0073E7`) before the hook; their first
   use after the hook would restart the console [static, not yet seen on
   the console]. The study's "read only" for step 5 and "ruled out: the
   stack" are withdrawn. The diagnostic is now built with the put-back
   the owner asked for (reader `e224d4a93bf9`, same page, "The low-area
   check as built"). On the console it showed nothing and Monaco
   restarted. The cause (same page, "The low-area check's result,
   Monaco"): step 5 reads the system settings from the flash with its 16
   KiB stack frame as the work buffer, `8C0073E0`–`8C00B3DF`, and fills it
   with 0xFF. That overwrites the reader's heap hook (`8C0073E8`) and
   everything above it before Monaco calls the hook, so the check never
   ran. The earlier "those 16 KiB are not written" is withdrawn. Four fix
   directions are listed there. The owner chose the first: put the reader
   back at the heap hook, for every lease game. Its spec:
   [cdda-hook-putback.md](cdda-hook-putback.md). Built at the owner's word
   as reader `a33a7ad36e7e` and delivered as a module-only ZIP (same page,
   "As built"). **On the console it fixed Monaco** (same page, "Console
   result"): the put-back line, then Monaco plays, its picture about a third
   low as Giga Wing PAL's; Kanon and Toy Commander play as before. The
   low picture: each game's own 50 Hz choice on a TV cable (Monaco forces
   it); a 60 Hz fix would be a new patch kind, the owner's decision:
   [pal-50hz-on-tv.md](pal-50hz-on-tv.md).
3. **The soft reset page in this test build** has no way out but the
   power switch. That is the build's page for a caught exit, not a fault.
   Round 1's README wrongly promised report pages there. If the owner
   wants a restart from that page, it is a small reader change of its
   own; ask first.
4. **Boku no Tennis Jinsei is silent:** no two stream ports free, the
   cause already in the plan (Bangai-O's group; a study).
5. Then the plan's Stage 1 and 2 items as listed there.

Closed: Giga Wing PAL's low picture (the game's own 50/60 Hz choice); the
F1 refusal (the owner had launched V1.011, which is still refused by
design; the library has three F1 discs).

## Working rules that cost the owner usage when broken

- Do only the step asked and what its spec names. Ask before any further
  build, sweep, rerun or review, with what it answers and what it costs.
- Recommend model, effort and ultracode at every step. Studies and
  diagnoses of a failed console result: strongest model, max. Builds from
  a written spec: high. Packaging, records, reading a clean result:
  medium or low. Ultracode off unless the question is broad.
- A README for the owner names what is needed back in its first lines,
  and names a disc by product number **and version** when the library
  has more than one.
- Manual-copy ZIPs; a K-UI delivery carries identical `boot.kui` and
  `runtime.kui`; run `tools/check_gui_lines.py` first and record the
  delivered K-UI in `docs/gui-lines.json`.
- The owner's game programs are never committed. In this session they
  were read in place from a scratch folder that a new session will not
  have; a study of Kanon or Monaco needs the owner's two startup bundles
  (or the ten `CD-audio-NN.zip` parts) uploaded again.

## Build recipes (round 1)

- Reader: `make -f Makefile.vmu-native-toy-suite $(cat docs/evidence/cdda-edc-study-2026-12-05/switches.txt) TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 BUILD_ID=<12 hex> BUILD=build/<dir> build/<dir>/retail-toy-test-105.kui`
- K-UI: `bash tools/build_distribution_gui.sh --candidate`, then
  `python3 tools/runtime_package.py build build/kui-runtime.elf runtime.kui --build-id <12 hex>`.
- Packaging and its checks: `docs/evidence/cdda-b2-round-1/package.py`.
- The next round's `CONTROL/` files are
  `docs/evidence/cdda-b2-round-1/kui-runtime-f178e0bc09d5.kui` and
  `retail-native-cdda-f178e0bc09d5.kui`.
