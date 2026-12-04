# Test 100: slots 62 and 63 reserved in Toy Commander's own table

Status: packaged 3 December 2026 22:36 CST, delivered, and run on the owner's
console 4 December (Console result, below): the game left ports 62 and 63
alone. A module-only round: the CD music reader at
`KUI/apps/games/retail-native-cdda.kui`, build `07c486869f56`, for the
installed K-UI `8e1161da2808`. Test 99's file (`a7625b8b30dc`), the measured
baseline, is in CONTROL/. A test module, manual copy only, not an accepted
component.

The owner, 3 December 2026: "Build test 100 from this spec", the spec being
`cdda-toy-commander-port-study.md` (The proposal).

## The change

One behaviour change against Test 99, under the existing `TOY_CDDA_RESERVE`
(changes `64a55dcd` and `78e49df4`; `slots()` in
`src/loader/toy_cdda_output.c`).

Toy Commander hands its AUDIO64 ports out from a table of 64 slots in its own
memory and reads nothing of the driver's (the study). At the head of every
heartbeat of the output, music or none, for slot 62 and for slot 63:

- if the slot's wanted entry has no number (`0x8c0da260`, `0x8c0da284`) and
  its flag byte (`0x8c0d90a6`, `0x8c0d90a7`) is not 0xFF, the owner word
  (`0x8c0da3ac`, `0x8c0da3b0`) is set to -1 and the flag byte to 0xFF;
- a slot whose wanted entry has a number is the game's and is left alone;
- a slot already reserved gets no store.

The game's allocator then passes the two slots by and never takes them as
the oldest, and its commit sends their ports nothing.

**Only for the two programs.** The first word of the launched program's
verified SHA-256 must be PAL V1.021's (`cb9bdedd`) or US V1.022's
(`ee68a326`); the worker hands it out through a new accessor
(`kui_vmu_native_passive_image_word`, `src/loader/vmu_native_passive.c`,
under the switch). Then the allocator's own three words must stand at
`0x8c04a860` (PAL) or `0x8c04a868` (US): `0xe7ffd535`, and the two tables'
addresses 0xd8 and 0xdc further on. For any other program nothing of the
game's memory is read past the digest, and nothing is stored.

**Against the spec:** the digest is held to its first 32 bits, not all 256,
for room; with the three code words that is 128 bits that must agree. The
call sits at the head of `kui_toy_cdda_output_heartbeat`, not in the
consumer's gate: the linked stack audit holds the gate to one question and
one call.

**Everything of Test 99 stays:** the marks, the takes, the lend, the return.

**Report** (no behaviour): TEST 100 (three digits). LOST's second byte is the
two slots' state at the last heartbeat: 0x80 the program is Toy Commander's,
1 and 2 slots 62 and 63 reserved. Test 99's census is gone, and under the
switch the `SD BLK` row is left out as PIPE, AHEAD and X are.

**Room:** worker 0 bytes free. `slots()` is 212 bytes; the census (156) and
the SD BLK row made its room.

## Verification

- **Original-backed, linked** (`tests/test_toy_cdda_slots_linked.py`,
  `slots-linked-originals.txt`): `slots()` as linked into this build's
  worker, run by `tests/sh4_mini.py` over the owner's PAL and US
  `1GUTH.BIN` mapped where the game runs them, the worker's digest set to
  each file's own. For each program: exactly four stores into the game's
  memory (owner -1 and flag 0xFF for 62 and 63), none at a second call; a
  slot the game holds left until it lets go. Each program's digest over the
  other's code, and a zero digest: no store. Not a Dreamcast, and the game
  itself was not run.
- **Host model** (`toy-cdda-output-host-test`): the reserve way (1111111) passes, 2,732,919,717 checks. All nine ways were run again at this source: all nine pass (`host-tests.txt`; six had passed when the ZIP was sent, the last three after). The reserve way has
  Test 100's scenarios: both programs, stale owners, a slot the game holds,
  its release, the game taking a slot in the gap, no store once reserved,
  another program, and Toy Commander's digest over code where one of the
  three words differs. Six mutations of the rule each fail them.
- Module build at `07c486869f56`, `toy-wire-linked-check` (the stack audit
  included), `check_native_test_vga.py`, `make test-game-vga`,
  `check_gui_lines --installed-has 72ffad13`, and the installed K-UI's
  admission of the module and the control: pass.
- Not run: the mutation check of the whole output, an independent review.

**Package:** `KUI-CD-Music-Reader-Test-100-03DEC2026-2236-CST-07c4868.zip`, 419944 bytes, SHA-256
`6a63495df1cf4b4dc46c1921b73de486bbac7465a75a6e683560f0a2efc44f10`. The module has payload CRC32 `39EA3398`;
CONTROL is Test 99's file.

## Console test

The decision it answers: with slots 62 and 63 reserved in the game's own
table from its start, does the game leave ports 62 and 63 alone?

- PAL Toy Commander, 20 to 30 minutes with the missions that were mostly
  silent, a pause or two and a VMU save; a 2 to 3 minute repeat launch.
  Virtual VMU Off, Background loading New (X), CD music On, a real VMU in A.

What the report answers, against Test 99 (7 takes, 24.8 s a time, put back 6,
1,126 s of music, 4.5 rings run dry a minute):
1. Takes (TK), returns (RT), put back: 0 expected.
2. LOST's second byte: 0x83 (Toy Commander's, both slots reserved).
3. Music time against the CD's play time; rings run dry a minute (unchanged
   expected).
4. The game's own sounds: any missing with 62 slots of its own.

## Known limits

- Host, linked and original-backed results, not a console result.
- The study read the programs; nothing ran the game's sound engine.
- A slot the game holds when the output's first heartbeat comes is reserved
  only once the game lets it go.
- The game has 62 slots of its own. With all 62 held by loops a new sound
  waits.
- The US copy takes its adapter today; the rule reaches it once K-UI routes
  it to the CD music reader.
- The rings run dry are untouched.

## Console result, 4 December 2026

PAL Toy Commander, K-UI `8e1161da2808`, module `07c486869f56` (payload CRC32
`39EA3398`, both from `launch-timing`), a long run and a repeat
(`docs/evidence/cdda-background-test-100/console-2026-12-04/`).

The owner: "for the most part, the music was good. Some minor
clipping/cut-outs here and there. No super sustained periods where the music
was bad. Didn't notice any sound-effects problems."

| | Test 99, long run | Test 100, long run | Test 100, repeat |
|---|---|---|---|
| Slots at the save (LOST) | - | 0x83: both reserved | 0x83 |
| Channels taken, returns | 7, 6 put back | **0, 0** | 0, 0 |
| Music | 1,126 s | 1,188 s | 144 s |
| Heartbeats of a silent play | 7,422 (about 124 s) | 432 (about 7 s) | 32 |
| Rings run dry | 85, 4.5 a minute | **192, 9.7 a minute** | 13, 5.4 a minute |
| Keys dropped by the driver | 1 | 2 | 0 |
| Card blocks rebuilt, read again | 7.6%, 7,023 | 7.0%, 9,215 | 6.8%, 1,070 |

- **The decision is answered: yes.** With the two slots reserved the game
  never took port 62 or 63, and no sound of its own was missed by the owner.
  The study's reading of the game's allocator holds on the console.
- **The rings run dry are now the whole audible fault**, and twice as many a
  minute as Test 99 counted. [inf] Test 99's music was silent in the busy
  levels (the takes); it now plays through them, where the ring runs dry more
  often. Not measured by level.
- Launch: 6.4 s first, 5.0 s repeat, K-UI's part only.

Test 100 is the measured baseline for the next change. Next: the rings run
dry (one change a round). Studied on 4 December
([study and Test 101's spec](cdda-dry-rings-study.md)); built as
[Test 101](cdda-background-test-101.md).
