# Test 92: the CD music reader ends a stream that stands still

Status: packaged 29 November 2026 10:31 CST, delivered to the owner and run
on the console the same afternoon (Console result): nothing heard or
measured changed, and the rule acted 0 to 2 times a game. One stop of the
control (Test 91's file) is recorded, unexplained. A module-only round: the CD music reader at
`KUI/apps/games/retail-native-cdda.kui`, build `cca6e3320613`, for the
installed K-UI `8e1161da2808` (Test 91's). A test module, manual copy only,
not an accepted component.

This is the first of the three rounds the owner chose on 29 November 2026
before AUDIO64 ("Let's go in the order you recommend"): this standing-stream
rule, then the EDC-failure rule (Test 93) and the timer-register rule
(Test 94), then AUDIO64 so that Toy Commander's music plays through the CD
music reader. (After this round's result AUDIO64 took Test 93, and the two
rules follow it: `cdda-background-test-93.md`, The order.)

## Baseline

- **K-UI:** `8e1161da2808`, delivered in Test 91 and named by the owner's
  launch reports of 29 November 2026 (`gui-lines.json`, installed).
  `tools/check_gui_lines.py --installed-has 72ffad13` passes: it carries
  the CD music reader's route.
- **The CD music reader:** Test 91's (`cdda-background-test-91.md`,
  `8e1161da2808`, `4b2a9d7c...65cd`), console-run on 29 November 2026:
  music in Mr. Driller, KOF and Tetsuman, the card's blocks rebuilt 6.4%
  in Mr. Driller (as Test 89's control), KOF 6.0% with 9.9 re-reads a
  second.
- **The source:** `eb9662c8`, Main `31279870` merged (no newer Main).

## The change

One behaviour change, behind a new switch `TOY_WIRE_STAND=1` (commit
`0453d8ab`); Test 92's recipe is Test 91's with it.

After the game's last consecutive read a read-ahead window fills and its
card stream stands still, stopped for room (`KUI_WIRE_FULL`), until a read
elsewhere, a command that is no read, INIT, RESET, an abort, an error or a
loan. All that time the card is inside its read command (CMD18), the
resident keeps the SCI's level, DMA channel 1 holds the stream's addresses
and the stream's timer channel its level and the reader's callback
(`toy-wire-stream-test-77.md`, Known limits 1; `fmv-stream-reader-plan.md`).

- **The rule** (`src/loader/toy_wire_ahead.inc`, `toy_wire_stand`): a
  window's stream that has stood still for half a second, with no sector
  served from its window meanwhile, is ended by the window's own way out
  (`toy_ahead_clear`: the stream halted, which gives the channel and the
  timer back as they were found; CMD12; the SCI's level given back), and
  the window is kept with its verified sectors and its cursor. A read that
  follows on is served from them, and the pump behind it opens a stream at
  the window's next block with one CMD18, as behind any stream stopped
  inside a window. A read beyond the window opens a stream as before.
- **What counts as standing:** a stream that is on, in an open window, in
  `KUI_WIRE_FULL`. A new stand begins at every stop for room and at every
  read the window serves. It is timed with TMU0 from the first visit that
  sees it; with no valid clock nothing is timed.
- **Where it is checked:** at every pump (the game's calls), behind the
  reading, and at every heartbeat TICK visit to the auxiliary
  (`native_readahead_aux.c`, after `toy_cdda_fill`). The worker makes a
  TICK visit at each controller frame, and the CD music adds its own while
  it plays, so a stream that stands with no call of the game's is still
  ended. Every visit runs with interrupts blocked and none re-enters
  another (`native_readahead_aux_entry.S`).
- **When it may act:** only with no command or read of the game's in
  progress (`engine.active`, `executing`, `pending`) and the port without
  fault. In an interrupt's visit the stream is halted at once and the
  card's CMD12 waits for the next foreground look, as for the YIELD; a CMD12
  that has not finished is taken up by the next look.
- **The threshold, 390,625 ticks (0.5 s):** a stand begins only once sixty
  sectors are read ahead and the ring is full, so a game that reads on
  within half a second of that pays nothing, and no pattern of reads pays
  more than one stop and one read command in any half second.
- **Unchanged:** the audio's card visits, the YIELD, the quarter-second
  wait-loop rule (`TOY_WIRE_STAY`) and every existing ending.
- **The report:** label TEST 92. With the switch the low reader's row
  reads `SD BLK PIO OVR CRC DECL SS`; SS counts each stand ended, once
  (each is also one of the window's CLOSE stops). PT names the switch
  (`2000`). At its widest the report is 1,001 of its 1,012 bytes (1,008
  with SS at eight digits).

### Room

| | Test 91 | Test 92 |
|---|---|---|
| Worker free (stack limit minus bss end) | 256 | 256 |
| Auxiliary spare code room | 288 | 0 |
| `native-ra-aux.bin` | 26,592 | 26,880 |
| Auxiliary stack bound (deepest / with gate, of 1,776) | 996 / 1,052 | 1,040 / 1,096 |

The auxiliary's spare code room is used up: the next change to the
auxiliary (Tests 93 and 94, AUDIO64) must first make room.

### Scope

No K-UI source, no installed reader recipe and no other Toy suite recipe
changes. The earlier recipes build byte-identically (Verification). Labels
and the suite number move from 91 to 92 (`retail-toy-test-92.kui`).

## Console test

The decision it answers: does ending standing streams change what the
owner hears or sees, the card's repairs, or the launch times? Expected: no
change; SS above nought shows that the rule acted. A regression is
answered by going back to Test 91's file, not by another change.

- Control first: Test 91's own file, Mr. Driller, three minutes.
- Then Test 92: Mr. Driller (the same part, then a repeat launch), KOF,
  Tetsuman (to a save on the VMU), ChuChu Rocket if there is time; Virtual
  VMU Off, Background loading New (X), CD music On; the same raw-track
  images, card and cable as Test 91.
- Check executable on Mr. Driller: Diagnostics names the CD music reader,
  its build and payload CRC32.

## Console result

The owner's runs of 29 November 2026 (about 13:20 to 13:50 by the K-UI's
clock), with the files from the card in
`docs/evidence/cdda-background-test-92/console-2026-11-29/`:
`KUI/SURVEY/STREAM.TXT` (6 of its hundred slots used, SHA-256
`6d158d7f...1235`; it carries Test 91's blank ID 29337F04..., so Test 91's
blank file was copied rather than this round's, which changes nothing: every
slot names its build), the six timing files of `/T92`, both last-launch
records, the tool's listing and the reports spelled out (`reports.txt`).
The owner's words: "I did ChuChu rocket as well. Oh the first time I
launched the control with Mr. Driller, it crashed. I couldn't repeat the
issue." And: "Only thing different about the first time is I turned virtual
VMU off in the menu before launching it. On second launch the Virtual VMU
was already off."

Every timing file and launch record names K-UI `8e1161da2808`; the launch
records name the CD music reader `cca6e3320613`, payload CRC32 `4D1EE58B`.

| Slot | Game, file | In the report |
|---|---|---|
| 0 | Mr. Driller, the control (TEST 91, `8e1161da2808`) | 4 PLAY, none begun again; 96.3 s. Least lead 106 ms. **6.38% rebuilt**, 19 read again (0.20 a second) |
| 1 | Mr. Driller, Test 92 (`cca6e3320613`) | 3 PLAY, none begun again; 88.0 s. Least lead 108 ms. **6.40%**, 16 read again (0.18). **SS 1** |
| 2 | Mr. Driller, Test 92, the repeat launch | 3 PLAY, none begun again; 69.9 s. **6.40%**, 12 read again (0.17). **SS 1** |
| 3 | KOF Dream Match 1999, Test 92 | 8 PLAY, 11 PAUSE, none begun again; 149.1 s. Least lead 58 ms. **6.00%**, 1,482 read again (9.9 a second, as under every build); one lost start token, read again. **SS 0** |
| 4 | Tetsuman Menkyokaiden, Test 92, its VMU in from the launch | 4 PLAY, none begun again; 157.0 s. Least lead 108 ms. **6.54%**, 32 read again (0.20). **SS 2** |
| 5 | ChuChu Rocket, Test 92 | MANATEE 2.00.09; 23 PLAY, 29 PAUSE; **one ring run dry** (least lead 4 ms); 177.5 s. **6.74%**, 57 read again (0.32). **SS 0** |

| Launch (timing file) | Press to handoff | SDK proof |
|---|---|---|
| Mr. Driller, the control | 5.43 s | reused (Test 91's record of the same module) |
| Mr. Driller, Test 92 | 6.65 s | worked out (1.05 s) |
| Mr. Driller, Test 92, repeat | 5.35 s | reused |
| KOF Dream Match 1999 | 12.37 s | worked out |
| Tetsuman Menkyokaiden | 5.59 s | worked out |
| ChuChu Rocket | 7.33 s | worked out |

What it shows:

1. **Nothing heard or measured changed.** The music played in all five
   games, and the owner reported nothing different. Mr. Driller reads
   6.40% rebuilt and 0.17 to 0.18 re-reads a second, the control 6.38% and
   0.20 in the same session (Test 91: 6.4%, 0.17 to 0.18). KOF reads as
   under every build; Tetsuman and ChuChu Rocket as in earlier rounds.
   The launch times are Test 91's (6.71, 5.34, 12.05 and 5.28 s then).
2. **The rule acted, rarely:** SS 1, 1, 0, 2 and 0. While music plays the
   audio's YIELD already gives an idle window up, so few windows stand for
   half a second.
3. **ChuChu Rocket's one dry ring is not new:** one a session in Tests 86,
   87, 89 and 90, from the game's own reading (Test 87, finding 11).
4. **The control's one stop is not from this change** (it was Test 91's
   file) and is not explained. The page (`stop-page.txt`) is the worker's
   terminal page reached from the low resident's failure path, code `100`:
   the low guard stopped the game because a disc request's buffer lay
   outside main RAM or over the reader's own memory (`observe_map`,
   `vmu_maple_observe_resident.c`), or because the game asked for a disc
   function this reader cannot serve (`report_fault`, `retail_resident.c`).
   The page does not say which. Its other numbers are the last free the
   worker checked: the block at `8C2A0040` against the reader's lease at
   `8C217040`, a normal free, so the game was already running (called from
   `8C0D8D62`). It came on the first launch after "Use virtual VMU" was set
   Off in the same session; after a power cycle with the setting already
   Off the same launch ran. The owner added: "It crashed right at the
   initial loading screen in Mr. Driller where it said "Loading". It
   seemed the game was stuttering a bit too before it crashed." On the SCI
   card's low resident (`resident-sci.elf` links
   `kui_vmu_observe_low_failure` and no `native_reader_report`) every
   low-resident stop reaches this same page: besides the buffer check, an
   image read that failed for good ("IMAGE READ FAILED"), a request refused
   or not served ("REQ REFUSED", "GD REQUEST REJECTED", "GD UNSUPPORTED",
   "GD FUNCTION UNSUPPORTED") and a refused CPU mapping
   (`retail_resident.c`, `report_fault`). The maple completion is not among
   them (the build is READONLY and PERSISTENT: a completion returns to the
   consumer). A stutter in the first load and then this stop fits reads
   retried until one failed for good, during the game's first load, after
   the menu's card writes (the setting, the new folder, the options); one
   stop proves none of it. The page names no reason: the CD music reader's
   own stop page is planned before normal use (95 in
   `cdda-normal-use-plan.md`). A check for a later round: set Virtual VMU
   On, then Off, without a power cycle, and launch the same way two or
   three times.

## Known limits

- Host and linked results, not a console result.
- A stand lasts until the next game call or TICK visit; with no controller
  polling and the worker's guard holding its frame visit off (more than 96
  blocks in the last 32 frames, or its own card work in flight) nothing
  ends it sooner.
- The auxiliary has no spare code room left.
- `tests/test_asm_audit.py` fails as at `eb9662c8`: it flags
  `src/apps/games_retail.c:46` and `:131`, from Main (`234f6788`,
  `5032d31d`), outside this change.

## Verification

On a clean checkout of `cca6e332` (`tools/verify92.sh` of the session's
scratchpad, as Test 91's; `docs/evidence/cdda-background-test-92/summary-module.txt`),
the Test 92 recipe with `BUILD_ID=cca6e3320613`:

- The module builds, 349,068 bytes; the worker keeps 256 free bytes; two
  builds from nothing are byte-identical (`649f1c61...f791`).
- Pass: `toy-wire-linked-check`, `toy-cdda-parts-check`,
  `toy-wire-package-test`, `toy-wire-save-host-test`, `toy-wire-host-tests`,
  `toy-wire-integration-host-test` (with the rule's six new scenarios),
  `toy-cdda-drive-host-test`, `toy-survey-mixed-pad-host-test`,
  `toy-cdda-card-host-test`, `toy-cdda-card-quiet-check`,
  `toy-cdda-output-host-test`, `toy-cdda-window-host-test`, and with the
  owner's sound-driver files (read in place, never copied)
  `toy-cdda-output-driver-check` and `toy-cdda-manatee-read`;
  `tools/check_native_test_vga.py` on the module the package carries
  (`retail-maple-observe.kui`, identical to it), `make test-game-vga`,
  `make test-toy-test-switches`.
- `tests/test_asm_audit.py` fails as at `eb9662c8` (Known limits).
- Test 91's recipe without the switch, at Test 91's build ID, against Test
  91's parts: the auxiliary, both residents, `worker.bin` and the SD
  profile identical; `native-worker.bin` differs in one byte (the test
  number's digit, `1` to `2`), its relocations in the 36 bytes of their
  hash, the stage in 37 (the digit and that record).
- Byte-identical to the builds before the change (`abcb2fac`'s, no loader
  source changed since but one `#define`): the installed reader
  (`f8807cb16561`, `9dc59fc4...7fd0`), Test 83 (`06fbddcc...78dc`), Test 84
  (`a629ed21...89ed`) and the no-sound build (`43d9c8be4c02`,
  `05e0a519...6b5c`).
- The installed K-UI's admission, compiled from its own sources at
  `8e1161da2808`, admits the packaged module and the control as the CD music
  reader (`owner-admission.log`). `check_gui_lines.py --installed-has
  72ffad13` passes (`check-gui-lines.txt`).
- The helper that wrote the change also ran these on its own tree, with 14
  of 14 deliberate defects of the rule caught by the new tests.

## Package

`KUI-CD-Music-Reader-Test-92-29NOV2026-1031-CST-cca6e33.zip`, 419,227
bytes, SHA-256 `0ce40fd0adf16f3f4276a19672ec02caa790f540f2406f27e29a976d2fb22903`.
Its README, inventory and checksums are in
`docs/evidence/cdda-background-test-92/` with the module.

| Path | Bytes | Build | Payload CRC32 | SHA-256 |
|---|---|---|---|---|
| `KUI/apps/games/retail-native-cdda.kui` (replaced) | 349,068 | `cca6e3320613` | `4D1EE58B` | `649f1c6184b1d1cf4a95eff53cd7cc4a04641a55a4fb36a428d8e222665ef791` |
| `KUI/SURVEY/STREAM.TXT` (replaced; blank, 100 slots, ID `B92AE0ACFDCFD3D89D1FAE2375A296D9`) | 154,112 | | | `92107683460b38fb065f4e906d895c2cd138d06124cd79b5889ff8c04a63adaa` |
| `CONTROL/KUI/apps/games/retail-native-cdda.kui` (Test 91's, first launch only) | 348,716 | `8e1161da2808` | `1FCFE6A1` | `4b2a9d7c4af72853592e23ae8fdfd279e165778c28a6e4e45cd73a9cf81165cd` |

Recipe: Test 91's with `TOY_WIRE_STAND=1`, `BUILD_ID=cca6e3320613`, target
`retail-toy-test-92.kui`, packaged as `retail-native-cdda.kui` (the
inventory has the whole line). Retained: the K-UI `8e1161da2808`, the
owner's `retail-native-dual.kui`, the adapters and everything else. No
K-UI, updater package, game data or user data.
