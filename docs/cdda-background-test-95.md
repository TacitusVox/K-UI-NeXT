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

## Console result

The owner's files of 30 November 2026 (`console-2026-11-30/`: `STREAM.TXT`,
three timing files, `last-launch-a.txt`; the owner saved the Diagnostics log
instead of a photograph, and the files name build `8b886f19c13e`, CRC32
`79C2C618`). The owner: "I feel Toy Commander is not done yet."

- **The music no longer dies for good.** PAL Toy Commander, slot 000: 547.1 s of
  music (Test 94: 184.4 s, Test 93: 483.3 s), 13 returns, playing at the save.
  Only 6 old-ring restarts, 5 young lends.
- **But the game holds 62/63 for long stretches.** The holds before the
  returns were 419.7 s in all, 32.3 s a time (slot 001: 34.7 s). In the lent
  looks, 9,802 of 12,240 found a pitch the game had written: it writes the
  pitch of its idle port almost every frame for as long as it holds it. The
  last word was 0x7A42 on channel 63 (about 34.5 kHz; slot 001 0x7AE1, about
  37.9 kHz): a varying pitch, like a toy's engine.
- **Dry rings rose** to 52 in 547 s (5.7 a minute; Test 94 2.6).
- Mr. Driller unchanged (MANATEE 2, no restart, no take).
- Launch timing: Toy Commander 6,548 ms first, 5,018 ms repeat; Mr. Driller
  6,684 ms.

**Reading.** 62 and 63 are not free channels in Toy Commander: the game keeps
driving them, mostly by pitch, for half a minute at a time. Lending can only
make the music wait. The music needs two channels the game does not use.

**Outside reference (from the owner, 30 November 2026).** SWAT (DreamShell)
on the same game: "The game constantly tries to reconfigure all the channels,
which interferes with the playback of the CDDA stream" (dc-swat.ru forum,
thread 4042, post 43645, 5 January 2026). In March 2023 (thread 3986, posts
315 and 317) he saw Toy Commander start with clean sound and then degrade, and
suggested reserving two AICA channels for CDDA. This fits Test 95's counters.
If the game reconfigures every channel and not only 62/63, then moving the
music to other channels will not help on its own: the two channels would have
to be reserved from the game or its driver. The US Toy Commander adapter
(`cdda-toy-raw.kui`), which has the driver play its ring through the driver's
own packets, is the console-proven reference to read first.

**The US adapter's way (read 30 November 2026).** The US adapter's worker
(`src/loader/toy_pilot_worker.c`, `Makefile.toy_pilot`; ports from
`KUI_CDDA_FIRST_PORT` 62 in `include/kui/cdda_retail_binding.h`) uses the
same channels 62 and 63, but has the driver play them. It queues the driver's
own packets (`queue_operation`): 0x91 template reset, 0x90 with the ring as the
sample, 0x97 pan, 0x96 level, then a looping group play 0x9C of both ports.
It then checks the driver's templates (`template_matches`: the ring's address,
loop end, pitch 0, the loop bit) and reads the driver's cursor. The driver
then holds both playing bytes at 0xFF. If the game's port choice reads those
bytes, it never gives 62/63 to a sound of its own, and no pitch writes follow.
That is the "reserve two channels" SWAT suggested, and it is the next design
to bring into the CD music reader under AUDIO64. Its known cost there: the
adapter's slow movies came from its worker, not from this packet sequence.

**The owner's US check (1 December 2026).** On the US Toy Commander with CD
music On (K-UI `8e1161da2808` binds it to `cdda-toy-raw.kui` on the Standard
reader, whatever the Background setting), the music had no breaks in play. The
opening movies were slideshows again, and play was much less fluid than the
PAL copy's on the CD music reader. The owner: "didn't appear to have any
breaks in the audio". That supports the adapter's driver-played,
channel-reserving way for the music. The movies and fluid play are the CD
music reader's (Tests 91 to 95). Next: the driver-played ring inside the CD
music reader under AUDIO64. Then route the US copy to it.

**Test 96 attempt (1 December 2026, not built, not delivered).** The reserve
design was prototyped under `TOY_CDDA_RESERVE=1`, in its smaller form: the
output itself writes ports 62/63's playing bytes to 0xFF while keyed, a take
is told by register 0 no longer naming the ring, and the bytes are released
after the key-off. The adapter's packet route is larger still. It links 64
bytes past the worker's stack limit, even with Test 95's MV/PV/WR removed. The
uncommitted prototype is
`docs/evidence/cdda-background-test-96/prototype-not-built.patch`.

What the next session must decide or do first:
- room: give up L2 and LONG/TICK under the switch (the report tool would need
  updating), or shrink the worker's bss;
- the host test: tell a take by register 0 instead of the playing byte, since
  many AUDIO64 scenarios fake a take by setting the byte alone;
- the terminal path, so the bytes are released;
- the 32-bit read-modify-write of ports 60 to 63's word, which races the sound
  CPU.
