# Test 93: the CD music reader plays under AUDIO64's standalone builds

Status: packaged 29 November 2026 15:41 CST, delivered to the owner and run
on the console the same evening (Console result): the PAL Toy Commander
played its CD music under AUDIO64, but the game took channel 62 for its
own sounds seven times in 17 minutes, and each time the music stayed off
until the next track; the ring also ran dry 15 times. A module-only round: the CD music reader at
`KUI/apps/games/retail-native-cdda.kui`, build `77d257cadb52`, for the
installed K-UI `8e1161da2808` (Test 91's). A test module, manual copy only,
not an accepted component.

**The order.** The Test 92 record planned the EDC-failure rule as Test 93
and the timer-register rule as Test 94, with AUDIO64 after them. After
Test 92's console result I recommended taking AUDIO64 next, "unless you'd
rather keep the original order"; the owner sent the results and did not
object. AUDIO64 therefore takes Test 93, and the two rules follow it under
new numbers. Their content is unchanged (`cdda-normal-use-plan.md`).

## Baseline

- **K-UI:** `8e1161da2808`, delivered in Test 91 and named by the owner's
  launch reports of 29 November 2026 (`gui-lines.json`, installed).
  `tools/check_gui_lines.py --installed-has 72ffad13` passes on this
  source: it carries the CD music reader's route.
- **The CD music reader:** Test 92's (`cdda-background-test-92.md`,
  `cca6e3320613`, `649f1c61...f791`), console-run on 29 November 2026:
  nothing heard or measured changed against Test 91.
- **The source:** `77d257ca` (the change `da1efed6`, its reader inputs
  `77d257ca`), on Test 92's record `a6cc9692`. Main is `31279870`, already
  merged.
- **The K-UI's route:** CD music On with Background loading New (X) and
  Virtual VMU Off takes this reader, except for the two executables bound
  to their adapters by size and CRC32 (`native_cdda_compat.h`): the US
  Toy Commander (`MK-57020`, the owner's) keeps `cdda-toy-raw.kui`, and
  MDK2 its own. The PAL Toy Commander (`MK-5102050`) has the same
  program size and another CRC, so it already takes this reader; with
  Tests 91 and 92 it would have played without music.

## The change

One behaviour change, behind a new switch `TOY_CDDA_AUDIO64=1` (commit
`da1efed6`; it requires `TOY_CDDA_SPARE=1`). Test 93's recipe is Test 92's
with it. Everything sits under `KUI_TOY_CDDA_AUDIO64` in
`src/loader/toy_cdda_output.c`, by the design of Test 90's reading
(`docs/evidence/cdda-background-test-90/console-2026-11-28/reading.md`, §4)
as corrected by a second, independent host reading (below).

- **Admission** (`family_of`): AUDIO64 1.80 builds a to g and 1.90 builds
  b to h become family 5. ARMCOM 1.69 (version bytes 01 60) has no family:
  reason 1 (no admitted driver).
- **Proof** (`records`): header word 0xE0 must be aligned, with 0x104 ≤ E0
  < 0xB000, and the ports' base word at E0−4 must be `00800000`, which the
  start-up writes (0 in the image). The MIDI/DA hybrids share the version
  bytes and write `00801800` there: refused, reason 4 (PROOF) with a new
  detail 2. Ports 62 and 63's playing bytes come from the word at E0+60; a
  byte other than 0 means the game is using that channel (TAKE, reason 6).
- **The ring** (`place`): 0xD000..0xFFFF, from the end of the command
  history (header word 0xD4 = 0xC800, and its 2 KiB) to the DSP ring at
  0x10000: 12,224 ADPCM frames a plane, with the usual guard lines.
- **The driver's stops** (the RUN loop): AUDIO64 stops a port (0x94, or
  every port of a group stop's masks, 0x9D) by writing the channel's first
  register from its own template, key and loop bits clear, so that the
  channel no longer names the ring. A channel of ours found keyed off
  while both playing bytes are 0 is therefore a drop, and is keyed on
  again from where the drive stands. A drop a second or more into its
  ring does not count against the play's eight restarts; earlier ones
  still do, and the ninth ends the play's output (reason 7). A channel
  keyed on with another address is a TAKE, as before.
- **The clock:** AUDIO64 keeps no count of the chip's time in every build,
  so the ring's clock is TMU0 × 882/15,625, corrected by the console's
  measured ratio (TMU0 2,483 parts in a million slow against the chip,
  Test 87). The driver's word 0x18C (one per interrupt) is read for the
  report only, in AT. Because TMU0 is no witness of the chip, the writer
  keeps 2,048 frames less ahead than the ring holds (`DRIFT_FRAMES`): at
  most 224 ms ahead, with 53 ms of drift room (about 89 minutes at 10 parts
  in a million off the ratio). Each key-on re-anchors the clock.
- **Rule F1** (`cdda-normal-use-plan.md`): no read of the chip comes
  behind a card visit in the same heartbeat. Under AUDIO64 the key-on that
  a prime fill completes, and a ring begun again for bytes lost in a fill,
  wait for the start of the next heartbeat. MANATEE's paths are as before.
- **The report:** label TEST 93. Under the switch the `CD W` row reads
  `CD W BL AH CU` (TB, Test 89's timer study, is left out); O ST's family
  5 is AUDIO64 and reason 4's detail 2 its hybrid. `tools/toy_cdda_report.py`
  names AUDIO64's builds and derives TMU0's ratio from AT where the driver
  counts interrupts.

### The second reading

The helper that wrote the change first read the 24 AUDIO64-lineage images
again on its own scripts over `tools/manatee_read.py`'s model, in place in
the session's scratchpad. Only hashes and addresses were recorded; no
driver bytes are in the repository, tests or logs.

Confirmed in all 18 standalone builds, 1.80d.2 among them:
- Start-up needs cleared memory: it reads before writing at 0xB014,
  0xB400/2, 0xBF00–01, 0xBF80, 0xBF94, 0xC200–03, 0xC280–83 and
  0xC288–8B, and the routines that would set 0xC200/0xC280 and clear
  0xB000–0xFFFF are never called.
- Its chip writes: mixers 0x2040/0x2044, every channel's +0x20 (no
  register 0), SCILV, timer A 0xD4, the DSP ring at 0x10000 (0x2804 =
  0x6020), and SCIEB 48 (1.80a.3–1.80c.1), 40 (1.80c.2–1.80e.1) or 0
  (from 1.80g.3); no timer B, timer C or MSLC write.
- The header words E0/E8 as §4's table; D4 = 0xC800 in all 18. The FIQ
  adds 1 at 0x18C on every interrupt.
- 0xD000–0xFFFF stays untouched by start-up, 3,000,000 idle instructions
  and the interrupts, and by every host command code (0x01–0x3F,
  0x80–0xAF) with three parameter sets: 333 commands an image, over all
  24 images.
- The poll serves a port only while its playing byte is 0xFF. With 62/63
  keyed and their bytes 0, the driver writes neither channel nor MSLC.

Corrected or added:
- §4's "masks and DSP header words" in 0xD000–0xFFFF are values (DSP
  coefficients and microprogram fields), not addresses.
- The group stop writes the driver's template, not the channel's own
  register: the stopped channel then no longer names our ring, which Test
  85's rule would have read as "channel taken". The design depends on
  this.
- The ring's place is one constant in every build, not derived from D4.
- SCIEB 0x48 (the first four builds) also enables MIDI-in, which counts at
  0x18C too (the report only).
- With open-loop TMU0, Test 85's fill target would leave only 305 frames
  before a slow chip laps the writer: hence `DRIFT_FRAMES`.

### Room

| | Test 92 | Test 93 |
|---|---|---|
| Worker text | 49,044 | 49,236 |
| Worker bss | 24,416 | 24,384 |
| Worker free (stack limit minus bss end) | 256 | 96 |
| Module bytes | 349,068 | 349,228 |

To make room, under the switch only: Test 89's read-only study of the
chip's timers B and C (two reads a look before the fill, feeding only the
report's TB; Test 90 answered its question) and the never-read
`prime_ticks` come out. The stack limit stays at 0xac111400; the
auxiliary, both residents, `worker.bin` and the SD profile keep the bytes
of the build without the switch. The output's stack bound is 300 bytes;
the auxiliary's 1,040/1,096 of 1,776, as in Test 92. The report at its
widest is 989 of its 1,012 bytes.

### Scope

No K-UI source, no installed reader recipe and no other Toy suite recipe
changes. The earlier recipes build byte-identically (Verification). The
suite number for the sounding builds moves from 92 to 93
(`retail-toy-test-93.kui`). Under MANATEE and NAMIHEI the module differs
from Test 92 only by the two timer reads left out (and TB); Rule F1 is
not applied to MANATEE, whose key-on still reads behind its prime fill as
in Test 92.

## Console test

The decision it answers: does the CD music reader play Toy Commander's
music under AUDIO64 1.80d.2, without cost to the game's sounds, movies,
saves or launch, and how often does the driver stop the music's channels?
A regression is answered by going back to Test 92's file, not by another
change.

- Control first: Test 92's own file, the owner's PAL Toy Commander, three
  minutes (opening movie, menus, the first mission). No CD music is
  expected (reason 1: no admitted driver). This is also the first console
  launch of the PAL Toy Commander on the CD music reader.
- Then Test 93: the PAL Toy Commander for 20 to 30 minutes (the title, the
  movie, two missions, a pause or two, a VMU save and load), a repeat
  launch of two minutes, Toy Racer (two drivers: AUDIO64 1.90h.2 and a
  MANATEE) or else Shadowman (1.80g.3) if the owner has them, and Mr.
  Driller for three minutes (MANATEE, nothing should change). Virtual VMU
  Off, Background loading New (X), CD music On, a real VMU in port A.
- Check executable on the PAL Toy Commander: Diagnostics names the CD
  music reader, its build and payload CRC32.

What the report answers:
1. `CD O ST`: family 5, version word `00645001`, the ring at `0x00D000`
   of 12,224 frames, channels 62/63, running; and whether the music plays
   from the title through play.
2. Movies as smooth as with the control.
3. DRP, RST, TK and reasons 6/7 a session, and whether a re-key after a
   pause, a mission or a movie is heard.
4. Any guard line lost over 20 to 30 minutes (LOST, reason 5 detail 3):
   whether the game writes into 0xD000–0xFFFF.
5. AT/TM: one count per 44 frames for 1.80d.2, and the ratio the report
   tool derives; underruns or drift on long tracks.
6. The game's sounds, saves and loads.
7. Launch timing for the first and repeat launch (`launch-timing.txt`).

For Toy Racer or Shadowman: the same admission with AT at 0 (from 1.80g.3
the driver asks for no interrupt; TMU0 alone clocks the ring), and which
driver runs where a game carries two.

## Console result

The owner's files of 29 November 2026 (18:12 to 19:07 CST), in
`docs/evidence/cdda-background-test-93/console-2026-11-29/`: `STREAM.TXT`
(5 of 100 slots, ID `17EA5561...45CF`), the four timing files (`T93/`),
`last-launch-a.txt` and `-b.txt`, and the K-UI's problem report
`REPORT-000003/` of the Toy Racer launch. `listing.txt` and `reports.txt`
are `tools/toy_survey.py read` and `tools/toy_cdda_report.py` over the
report file. Every launch names K-UI `8e1161da2808` and the CD music
reader at `retail-native-cdda.kui`, Background loading New (X), CD music
On, Virtual VMU Off, the SCI microSD card. The owner's words: "Toy Racer
failed to run but I did play Shadowman", and "I'm not sure if the music in
Toy Commander just naturally quit or it stopped replaying but it did quit
during missions."

| Slot | Game | File | Music | What the output did |
|---|---|---|---|---|
| 000 | PAL Toy Commander (`MK-5102050`) | control, `cca6e3320613` | none, as expected | silent: no admitted driver (1.80d seen); 3 plays, 8 pauses |
| 001 | PAL Toy Commander, 1,030 s | Test 93 | 483 s of music | 24 key-ons; 15 rings run dry and begun again; 7 channels taken; at the save off, reason 6 (channel taken), detail 1 |
| 002 | PAL Toy Commander again | Test 93 | 18 s | 1 key-on, then channel 62 taken (detail 1) for the rest of the play |
| 003 | Shadowman (US, `T-8106N`) | Test 93 | the game made no CD play | nothing to do: no play, no driver looked at |
| 004 | Mr. Driller | Test 93 | 77 s | MANATEE 2, playing; 3 key-ons, no restart: as Test 92 |

What the slots show:
1. **AUDIO64 works on the console.** The output admitted 1.80d (version
   word `00645001`, family 5), placed its ring at `0x00D000` with 12,224
   frames a plane, keyed channels 62 and 63, and played 483 s of the
   game's CD music in slot 001.
2. **No guard line was lost** (LOST 0 in both Test 93 sessions): over 17
   minutes the game wrote nothing into 0xD000–0xFFFF.
3. **The driver never stopped the music's channels** (DRP 0): the group
   stop's re-key was not needed in these sessions.
4. **The music stops when the game takes channel 62.** Seven times in
   slot 001 and once in slot 002 (18 s into the music) the game's driver
   played a sound on port 62: its playing byte was not 0 (detail 1, port
   62 alone). The output then keys off 63, leaves 62 to the game and
   stays silent for the rest of that play, until the game pauses the CD or
   plays another track. This is the music the owner heard quit during
   missions. Test 90's 196 surveys of the US Toy Commander had found both
   ports free; in play the game uses 62. Two plays also ended on their
   own (repeat byte 0), which is the game's own choice.
5. **The ring ran dry 15 times** in slot 001 (UND 15, RST 15, the least
   lead 0 frames, also a second and more into a ring): short breaks, the
   music started again each time. The looks were close together (the
   longest gap 16.9 ms), so the ring went dry for want of audio from the
   card, not for want of looks. Toy Commander's card work was heavier
   than Mr. Driller's: 7.2% of blocks rebuilt and 5.7 re-reads a second of
   music (163,742 blocks, 2,751 read again, 3.4 s of programmed reads),
   against Mr. Driller's 6.4% and 0.18.
6. **The clock.** AUDIO64 1.80d counted one interrupt for 44 frames, as
   read on the host: by it TMU0 ran −2,469 ± 2 parts in a million against
   the sound chip over 1,030 s (slot 001) and −2,427 ± 111 over 18 s (slot
   002); Mr. Driller's MANATEE count gave −2,465 ± 104. The output's fixed
   −2,483 leaves 14 parts in a million, which uses 14 ms of the 53 ms of
   drift room in 1,030 s without a key-on.
7. **Mr. Driller is as in Test 92:** 6.4% rebuilt, 0.18 re-reads a second,
   the least lead 108 ms, no restart.
8. **Shadowman** (US, AUDIO64 1.80g.3 by the corpus) issued no CD play in
   its session, so it answers nothing about the later builds. Its
   standing-stream rule acted 166 times (SS `A6`), against 1 to 5 in the
   other sessions.
9. **Toy Racer** was refused before launch, by the K-UI: "Native reader:
   SDK not recognized; the stage would stop", then "Only standalone New can
   take this game, but it has no CD music. Set CD music Off". This is the
   CD music reader's reach (the corpus routes Toy Racer to the standalone
   reader), not this change; the refusal and its reason are Test 91's.
10. **Launch timing** (`launch-timing.txt`, K-UI action to handoff): the
   control 6,242 ms, Test 93's first launch 6,547 ms, the repeat 5,072 ms
   (the saved proof, 87 ms instead of 1,207), Shadowman 6,967 ms. Module
   load and verify are the same for both files (396–398 and 340–382 ms);
   the first launch's extra 305 ms are in the K-UI's own phases (file
   cleanup 409 ms against 210, proof and metadata). Bootstrap to game was
   not timed.
11. **The movies** were as smooth as with the control, in the owner's
   words the next day: "Movies were just as smooth. They played great."
   Not reported: the game's own sounds, and the VMU save and load.
12. **The card's New reader is a test file.** The problem report's module
   headers show `KUI/apps/games/retail-native-dual.kui` at build
   `43d9c8be4c02`, payload 348,812 bytes: Test 90's no-sound test module
   (348,876 bytes as a file), not the owner's own reader `f8807cb16561`.
   The README's check names it. It does not touch this round's launches
   (CD music On takes `retail-native-cdda.kui`), but every Background New
   launch with CD music Off uses it.

**Next.** The take is the change to make first: under AUDIO64, a channel
the game has taken is the music's again once the game's sound on it has
ended (its playing byte back to 0, as the driver leaves a one-shot it has
finished, Test 90's reading), and the music starts again from where the CD
has reached, instead of staying off until the next track. Its report
would count the returns and how long the game held a channel. If the game
holds them often, the step after it is to mark the music's two ports as
playing in the driver's table, as the adapters have the driver play their
music, so that the game's own choice of port passes them by. The dry
rings come after that.

## Known limits

- Host and linked results, not a console result. The model ran each
  image's own start-up and group stop, but no game's commands and no SDK
  INIT; the start-up memory is host-prepared.
- Not read by this build: SCIEB and the E8 cursor words, which the reading
  proposed reading beside the playing bytes. AT carries 0x18C.
- A group stop costs the ring's lead: the music comes back from where the
  drive stands, after a break of a fraction of a second (within 100 ms of
  the model's time). Nine stops within a second of their key-on in one
  play end that play's output (reason 7).
- The clock is open-loop: a ratio more than about 10 parts in a million
  off the console's, over a piece longer than about 89 minutes without a
  key-on, would lap the writer.
- The five MIDI/DA hybrids are refused and ARMCOM 1.69 has no family.
- The US Toy Commander keeps its adapter: moving it to this reader is a
  K-UI change for a later round. The K-UI's log line "CD music reader:
  music plays with MANATEE or NAMIHEI drivers only" is now out of date;
  the K-UI is not changed in this round.
- The worker has 96 free bytes; the auxiliary has no spare code room
  (Test 92).
- `tests/test_asm_audit.py` fails as at `eb9662c8`: it flags
  `src/apps/games_retail.c:46` and `:131`, from Main, outside this change.
- The control's stop in Test 92's round (Test 91's file) stays unexplained
  (`cdda-background-test-92.md`, Console result, item 4).

## Verification

On a clean checkout of `77d257ca` (`tools/verify93.sh` of the session's
scratchpad, from Test 92's; `docs/evidence/cdda-background-test-93/summary-module.txt`),
the Test 93 recipe with `BUILD_ID=77d257cadb52`:

- The module builds, 349,228 bytes; the worker keeps 96 free bytes; two
  builds from nothing are byte-identical (`e24ff6b4...28d5`).
- Pass: `toy-wire-linked-check`, `toy-cdda-parts-check`,
  `toy-wire-package-test`, `toy-wire-save-host-test`, `toy-wire-host-tests`,
  `toy-wire-integration-host-test`, `toy-cdda-drive-host-test`,
  `toy-survey-mixed-pad-host-test`, `toy-cdda-card-host-test`,
  `toy-cdda-card-quiet-check`, `toy-cdda-window-host-test`, and
  `toy-cdda-output-host-test` in six ways: the five before, with Test 92's
  own run's counts (1,701,712,379 / 1,689,080,258 / 2,391,167,656 /
  1,672,211,304 / 1,662,789,012 checks), and way 1111, every scenario
  with AUDIO64 compiled in and its six new ones (2,720,894,385 checks).
- With the owner's sound-driver files, read in place and never copied:
  - `toy-cdda-output-audio64-check` (new): the output as delivered over
    each AUDIO64-lineage image's own start-up memory and its own group
    stop. 24 images, none absent: 18 admitted (1.80d.2 among them), 6
    refused (the five MIDI/DA hybrids by PROOF 2, ARMCOM by DRIVER).
  - `toy-cdda-output-driver-check`: every line as in Test 92's own run but
    the 15 MANATEE 2 images' looks, 6,973 for 6,972. The model charges a
    bus tick a read, and the switch removes two reads a look; the helper
    reproduced both directions (Test 92's source without those two reads
    gives Test 93's lines, and Test 93's without the switch Test 92's).
  - `toy-cdda-manatee-read`: identical to Test 92's run.
- `tools/check_native_test_vga.py` on the module the package carries
  (identical to `retail-maple-observe.kui`), `make test-game-vga`,
  `make test-toy-test-switches`.
- `tests/test_asm_audit.py` fails as at `eb9662c8` (Known limits).
- Test 92's recipe without the switch, at Test 92's build ID, against Test
  92's delivered parts: the auxiliary, both residents, `worker.bin` and the
  SD profile identical; `native-worker.bin` differs in one byte (the suite
  number's digit, `2` to `3`), its relocations in the 36 bytes of their
  hash, the stage in 37 (the digit and that record).
- The switch on against off, both at Test 92's build ID: the auxiliary
  (code and relocations), both residents, `worker.bin` and the SD profile
  identical; only the worker, its relocations and the stage differ.
- Byte-identical to the builds before the change (`abcb2fac`'s): the
  installed reader (`f8807cb16561`, `9dc59fc4...7fd0`), Test 83
  (`06fbddcc...78dc`), Test 84 (`a629ed21...89ed`) and the no-sound build
  (`43d9c8be4c02`, `05e0a519...6b5c`).
- `config/distribution.json`'s reader inputs (`d9dac2e7...77f7`) match
  `--print-reader-inputs` on the branch after the rebase onto `a6cc9692`.
- The installed K-UI's admission, compiled from its own sources at
  `8e1161da2808`, admits the packaged module and the control as the CD
  music reader (`owner-admission.log`). `check_gui_lines.py --installed-has
  72ffad13` passes (`check-gui-lines.txt`).
- The helper that wrote the change also ran the suite on its own tree, with
  27 of 27 deliberate defects of AUDIO64's code caught by the tests
  (`tests/test_toy_cdda_output_mutations.py`, way 1111); not run again
  here.

## Package

`KUI-CD-Music-Reader-Test-93-29NOV2026-1541-CST-77d257c.zip`, 420,230
bytes, SHA-256 `dff73b01557832678515aba7598f23c45fbc673d45d6bf54fa964d155766dabb`.
Its README, inventory and checksums are in
`docs/evidence/cdda-background-test-93/` with the module.

| Path | Bytes | Build | Payload CRC32 | SHA-256 |
|---|---|---|---|---|
| `KUI/apps/games/retail-native-cdda.kui` (replaced) | 349,228 | `77d257cadb52` | `F6D22CE8` | `e24ff6b4b542ae2bfb4d5f63d866c8a7e6dcea1e2b14c8daa206367be2fd28d5` |
| `KUI/SURVEY/STREAM.TXT` (replaced; blank, 100 slots, ID `17EA55612810BC35A0B0564F9B8745CF`) | 154,112 | | | `e69be0a3948e3bc98b5420201b47daf8b86f186f7c96fd2059f1120febaa7395` |
| `CONTROL/KUI/apps/games/retail-native-cdda.kui` (Test 92's, first launch only) | 349,068 | `cca6e3320613` | `4D1EE58B` | `649f1c6184b1d1cf4a95eff53cd7cc4a04641a55a4fb36a428d8e222665ef791` |

Recipe: Test 92's with `TOY_CDDA_AUDIO64=1`, `BUILD_ID=77d257cadb52`,
target `retail-toy-test-93.kui`, packaged as `retail-native-cdda.kui` (the
inventory has the whole line). Retained: the K-UI `8e1161da2808`, the
owner's `retail-native-dual.kui`, the adapters (the US Toy Commander's
`cdda-toy-raw.kui` among them) and everything else. No K-UI, updater
package, game data or user data.
