# Test 98: AUDIO64's ports 62/63 stay marked playing from the first look on

Status: packaged 1 December 2026 08:07 CST, delivered, and run on the console
the same day: a regression against Test 97 (Console result). Build `3ad66f7f623a` (change `8e43add2` and the reader-inputs commit),
for K-UI `8e1161da2808`; Test 97's file in CONTROL/. Lean, like Tests 96 and 97.

**Why** (Test 97's result, `cdda-background-test-97.md`): marking from the
prime on almost ended the game's pitch writes (other restarts 53 to 3), but the
game still took the channels 6 times in about 20 minutes and held them about
42 s each time. Test 97 cleared its marks whenever nothing was keyed: between
plays, in pauses, while lent, and when a prime was given up. In those gaps
Toy Commander's "lowest free port" choice could reach 62/63 for a long sound,
and the music then waited for that sound to end.

**The change** (under the existing `TOY_CDDA_RESERVE`). From an admitted
driver's first look on, the playing bytes of ports 62 and 63 stay marked
(0xFF), keyed or not, as the adapters' driver-played ring keeps them:
- `records()`: at the first look (`place_try`) a port already playing is
  the game's (`place_at`) and is not marked. A game port is marked again once
  the driver has ended its sound and its byte reads 0. Every look marks again
  a byte the game cleared.
- A take while keyed (register 0 no longer naming the ring) hands that port to
  the game the same way (RUN's take site), until its byte reads 0.
- `quiet()` no longer clears bytes; the terminal makes one look again. A
  family loss forgets the marks' state.
- Room: 32 bytes free; the lends count (LOST's low byte) is kept again.
  Suite number 98.

**Checks:**
- Run: module build, `toy-wire-linked-check`, `check_native_test_vga.py`,
  `make test-game-vga`, `check_gui_lines --installed-has 72ffad13`, and
  the installed K-UI's admission of the module and the control
  (`docs/evidence/cdda-background-test-98/`).
- Not run: host tests, mutations, the image checks or a review.
- Every change is inside RESERVE, so other recipes differ only in the suite
  digit.

**What the console run answers:** do the long silences in missions go away
(takes TK and their holds, against Test 97's 6 and about 42 s), with the
game's own sounds whole? Do pauses and track changes still bring the music
back? Dry rings against Test 97's 4.3 a minute. Mr. Driller unchanged.

**Package:** `KUI-CD-Music-Reader-Test-98-01DEC2026-0807-CST-3ad66f7.zip`, 420125 bytes, SHA-256
`643103578bf6c3c307231c4a08eedca7470fc54a8770c9ecfbbafcd572f91d14`. The module has payload CRC32 `0471483B`.

## Console result

The owner's files of 1 December 2026 (`console-2026-12-01/`; launch timings and
Diagnostics name build `3ad66f7f623a`, CRC32 `0471483B`).

| | Test 97, long run | Test 98, long run | Test 98, repeat |
|---|---|---|---|
| Heartbeats (about 60 a second) | 56,188 | 33,486 | 8,859 |
| Music | 777.8 s | 261.9 s | 146.9 s |
| Heartbeats of a silent play | 9,345 | 17,982 (about 300 s) | 22 |
| Takes / lent plays / returns | 6 / 6 / 7 | 12 / 30 / 23 | 0 / 0 / 0 |
| Held before returns | 295.0 s (42 s a time) | 385.2 s (16.8 s a time) | none |
| Registers put back | 7 | 103 | 0 |
| Restarts: dry, other | 56, 3 | 16, 32 | 9, 0 |

- The long run regressed: music for about half the session against about
  83% in Test 97, twice the takes, and five times the lent plays. 18 lends
  were for a register the game moved within a second of a key-on, and 103
  registers were put back (Test 97: 7). With 62/63 marked playing while the
  music is silent, the game apparently keeps writing to them (12 PAUSE
  commands in the run). Holds are shorter (16.8 s against 42 s), but there
  are many more of them.
- The repeat launch was clean (no take), against 4 takes in Test 97's repeat.
  It is short.
- Mr. Driller unchanged (0 takes, 0 restarts). Launch timings 6,459 and
  5,031 ms (Toy Commander), 6,676 ms (Mr. Driller), as before.
- Decision: Test 97 (`794746c77700`) stays the baseline. Sticky marks are not
  carried forward.

## Known limits

- Host and linked results only; no console result yet.
- A game sound that already held 62 or 63 at the first look keeps that port
  until it ends; a game loop there that is never stopped keeps it for good.
- The marks cost the game two of its 64 ports for the whole session. A game
  that needs every port would lose a sound effect (none seen yet).
- A group play (0x9C) onto a port the music holds keyed on still does not
  start the game's sound (since Test 94).
- The dry rings are unchanged.
