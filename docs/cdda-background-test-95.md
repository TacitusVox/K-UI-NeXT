# Test 95: AUDIO64's pitch writes to the idle channels no longer end the music

Status: packaged 30 November 2026 16:11 CST and delivered to the owner. Not yet
run on a console. A module-only round: the CD music reader at
`KUI/apps/games/retail-native-cdda.kui`, build `8b886f19c13e`, for the
installed K-UI `8e1161da2808`. A test module, manual copy only, not an
accepted component. Written lean at the owner's request ("Only got 3% usage
left").

## Baseline

- **The reader:** Test 94's (`b2748fb1cfe3`). On the console its music came
  back after 12 of 14 takes, but PAL Toy Commander's game wrote the pitch of
  its idle ports 62/63 often enough that the RUN fix-up restarted the ring
  about 76 times (`cdda-background-test-94.md`, Console result). Each restart
  spent one of the play's eight starts over, and the ninth silenced the music
  until a pause or a new play.
- **The source:** `8b886f19` (reader inputs), the change `224cd782`, on
  `baed8c8a`.

## The change

One behaviour change, behind `TOY_CDDA_LEND=1` (requires `TOY_CDDA_RETURN=1`),
under AUDIO64 only:
- A moved ring register spends none of the play's starts over. The study
  (`docs/evidence/cdda-background-test-95/study/driver.md`) found that only the
  game's pitch commands 0x98 and 0xAC move an idle channel's watched
  registers, and that no command reads the playing byte first.
- An old ring (a second or more into its run) begins again (MV). A young ring
  that was itself begun again for a moved register is lent as a take is
  (reason 6, detail 0x10; LOST's low byte). So two writes within about a second
  lend the music, and sparser writes only restart it.
- A lent play returns only after a second in which neither port played nor
  had its pitch written. Each lent look reads one channel's pitch in turn,
  puts a written pitch back and holds the return.
- Room: report-only measurements come out under the switch (AT/TM, LD's least
  lead and longest gap, the places count, `place_try`/`place_at` stores, dead
  fields). Free 0, text slack 3. New counters: MV (moved restarts, PV the
  game's pitch word with its side in bit 10), WR (lent looks, pitches found).
  Label TEST 95.

The first form lent any young ring. The independent review (workflow
`wf_9408d24a-82d`, `review/review-1.json`) found that a writer 1.05 to 2.05 s
apart then locks the play into lend and return cycles (13 to 48% music). The
rule was changed to the two-writes form above before delivery; its tests show
97% or more music for 1.2, 1.5 and 1.8 s writers after a take's return. No
second review was run (the owner's budget).

## Console test

PAL Toy Commander first, 20 to 30 minutes with missions, pauses and a VMU
save; a repeat; Mr. Driller 3 minutes. Questions: does the music still die;
does it come back by itself; any stutter; MV, WR, lends and RT against TK.

## Known limits

- A game that writes the pitch more often than once a second for long keeps
  the music lent, silent, until it stops.
- The key-on race and the group play (0x9C) of Test 94 stand.
- The worker has no room left.
- Host and model evidence only. Lean checks: no full mutation ways and no
  second review this round.

## Verification

- The implementer, on the final tree: the module build, `toy-wire-linked-check`,
  `toy-wire-host-tests`, `toy-cdda-output-host-test` way 111111 (2,893,106,339
  checks), the LEND mutations (31 of 31 caught), the take and pitch checks on
  the owner's 18 standalone AUDIO64 images (read in place), the report-tool
  test, and the four earlier recipes byte-identical. Test 94's recipe without
  the switch differs only in the suite digit.
- On a clean checkout of `8b886f19` (`summary-module.txt`): the module builds
  twice byte-identically (`b7968cd8...3f00`), `toy-wire-linked-check`,
  `check_native_test_vga.py`, `make test-game-vga` and `check_gui_lines.py
  --installed-has 72ffad13` pass, and the installed K-UI's admission admits the
  module and the control (`owner-admission.log`).

## Package

`KUI-CD-Music-Reader-Test-95-30NOV2026-1611-CST-8b886f1.zip`, 420,203 bytes,
SHA-256 `6acfe4586bfcfb74941e1ca693930d908243bb7a42fbf6b94d1de8e84244ad6c`:
- `KUI/apps/games/retail-native-cdda.kui`: 349,420 bytes, build `8b886f19c13e`,
  payload CRC32 `79C2C618`, SHA-256 `b7968cd8...3f00`;
- a blank `KUI/SURVEY/STREAM.TXT`;
- `CONTROL/`: Test 94's file (`b2748fb1cfe3`, `71577FB9`) for going back.

README, inventory and checksums are in `docs/evidence/cdda-background-test-95/`,
with the study and the review.
