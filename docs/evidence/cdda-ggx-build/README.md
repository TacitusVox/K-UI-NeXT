# Guilty Gear X (Japan): CD music

Why and how: [the study, section 5](../../cdda-unknown-sound-driver-study.md#5-build-spec-guilty-gear-x). Built 27 December 2026 (UTC).
All checks below ran on a PC. **Console, 27 December 2026: it plays, but the fights have no music;** cause and fix [below](#the-console-round-27-december-2026).

| | |
|---|---|
| ZIP | `KUI-CD-Music-Guilty-Gear-X-26DEC2026-2302-CST-4608641b5551.zip`, 12,304,973 bytes, SHA-256 `32bd96e26bdf81f0fb1b94832f85674c53ab21faef76af36d501175ea825dd01` |
| `KUI/boot.kui` = `KUI/runtime.kui` | build `4608641b5551`, 4,117,896 bytes (+272 against `5ea69e1572cb`) |
| `retail-native-cdda-ggx.kui` | new file, build `a0cc89187fe1`, 377,728 bytes, CRC-32 `5A7C30F2`; 768 bytes free beside the game |
| Every other reader | not in the ZIP, not changed |
| To go back | K-UI `5ea69e1572cb`, in the ZIP. It does not name the new file, which may stay |

## Source, one change each

| Commit | What |
|---|---|
| `39d3b761` | Six controller lists for this program |
| `71764e94` | The reader's place, 8CF72000 to 8CFB9000 |
| `faa87325` | 51 values that free the place and the music's two channels |
| `44164d09` | Music beside the sound driver AICADRV |
| `deb7ff2e` | A play by addresses takes their low 24 bits |
| `a0cc8918` | The reader's recipe, `recipes/ggx` |
| `362bef40` | K-UI's route to the file |
| `16297314`, `4608641b` | The reader-inputs record; the thirteen-list reader keeps its bytes (below) |

**One difference from the spec:** the recipe has `TOY_CDDA_AT_ONCE=1`, the re-read at once that Fire Pro Wrestling D needed. It costs 64 bytes. The page
that names a refused disc call does not fit and is left out.

## Checks

- **Every other reader:** all 49 delivered or accepted before rebuild to their bytes ([list](results/other-readers.txt)), and so do the 24 Windows CE recipes
  ([list](results/windows-ce.txt)). **This check caught a fault of this round:** `39d3b761` had changed the machine code of the reader for thirteen
  controller lists, with the same meaning. `4608641b` puts the old code back.
- **The new reader against round B1's recipe under one label:** only the music worker and the start-up part differ ([parts](results/same-parts.txt)).
- **The study's trials on the real source** instead of its trial copies: the launch record, the controllers and the interrupt check on the game's own memory
  ([record](results/record.txt), `record_real.sh`), and the sound on the driver as the game starts it ([sound](results/sound.txt), `sound_real.py`). Same answers.
- **K-UI's launch check on the real program:** refused without the route; with it ready, and replayed at the next launch. The sample disc stays refused.
  Nine other programs that are here answer as before, byte for byte ([answers](results/launch-answers.txt)).
- **All discs with a reader of their own** get the right file, unaltered, and refuse a wrong or missing one ([59 routes](results/trial-routes.txt)). Only this disc is new.
- **The linked reader:** the stack, the buffers, the stage's rows ([linked](results/linked.txt)). K-UI: [kui.txt](results/kui.txt).
- **Host tests, all passed:** the output worker's drive, run, survey, FAD24 and AICADRV tests, the survey's mutation check, `test-game-vga`, the route test on six
  real programs, and every part of `test-shared-game-launch` that was left. Two of those had stood wrong since earlier rounds and are corrected in the
  tests alone: the count of switches in the refusal texts, and the pin of the controller search, which South Park Rally's row had moved.
- **The long ones, passed:** the output worker's own test with the new switches off and on (2,765,533,138 checks each), the 25 exit-rule states, and the
  Python suite: 1,827 tests in twelve parts, 141 skipped. Nine tests in it could not run at first, because small helper programs were not built in this
  container; built and run again, they pass.

## The independent read

One reader, before delivery. **Nothing that blocks a console test, no change found for any other program,** no code changed after it. What it found:

1. If the 51 values were not applied, the reader would still start, and the game would write over it. No way there was found with the original disc: K-UI and the
   start-up part both check it. `MEMORY FIT: NOT APPLIED` on the screen means that the rest of that run says nothing.
2. The report's survey line names no family for this driver. The output line does (8).
3. The music's place in sound memory starts 20 bytes above the fullest set of sounds the study listed. The character screen is where to listen.

## Not checked

- The game with all 426 programs of the library: they are not in this container. Every other reader's bytes and the nine programs here stand for them.
- Four sound tests that read the games' own driver files (`toy-cdda-output-driver-check` and the three `-audio64-*` checks): those files are not here.
- `toy-cdda-output-mutation-check` and `toy-cdda-report-tool-test` fail, on the source before this round in the same way: the first no longer builds, the
  second wants an older wording. `tests/test_toy_route_rebind_linked.py` is pinned to a reader of 11 December and refuses every newer one.
- A real fight, the character screen and a saved profile being loaded: their files are not here.

`package.py OUT KUI_RUNTIME` makes the ZIP; [its README](package-README.txt), [inventory](package-INVENTORY.json) and [sums](package-SHA256SUMS.txt).

## The console round, 27 December 2026

The owner, on K-UI `4608641b5551`: "The Taikenban wouldn't boot at all. Music works in the Guilty Gear X main menu, but the fights are without music."

**Guilty Gear X.** The report (slot 75) shows what works and what does not [console]:

- The 51 values, the place, the controllers and the music request are right: the reader took one play by tracks and three by addresses and refused none. Track 6 was
  "playing", and the card delivered 100 blocks of music.
- The music's clock ran wild: 21 heartbeats of the output in the whole run, two restarts, two buffers run dry, and 98 turns of the clock. One turn takes 92 minutes.
- **Cause** [program]: the main loop calls `8C08AD90` in every frame (`8C0763E6`). It stops timer 0, sets its rate and reload value again, **sets its count back to
  the start** and lets it go. The reader keeps its time by timer 0. Each frame its clock jumps back, so its work is almost never due.
- The study had said that the game leaves this timer alone. That was wrong: it had read the library's own start, not this routine.
- The main menu's music is probably the game's own, from sound memory, and not CD music [inference; the report does not say].

**The fix** (built the same day: [record](../cdda-ggx-clock-build/README.md)): two more values in the game's row, 51 to 53. In `8C08AD90`, at `8C08ADAA` `2520` becomes `0009` (the timer is not stopped) and at `8C08ADBE`
`2262` becomes `0009` (its count is not set back). The call stays, because the routine also turns the interrupts on.

- **Why the game does not miss it** [program]: it only ever measures times between two readings (`8C08B090`, `8C08B0A0`, `8C08B0C0`, and the graphics library), and that works from any
  start.
- **What it takes:** a new reader file and, because K-UI knows the reader by its bytes, a new K-UI. No other reader and no other game changes.
- **To check in that round:** the routine run in a model with the two values, and every other place in the program that writes the timers. Another cause behind this one is possible;
  the report cannot show it while the clock is wrong.

**The sample disc (Taikenban, 6107937)** stopped at K-UI's "preparation failed". That is expected: it has no values of its own yet, and comes after the full game plays.
