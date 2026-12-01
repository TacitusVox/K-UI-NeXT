# Test 96: AUDIO64's channels 62/63 marked as playing while the music holds them

Status: packaged 30 November 2026 22:49 CST and delivered. Not yet run on a
console. A lean round at the owner's request, with fewer checks than Tests 93
to 95. Build `c20af4f53e52` (commits `7234726b` → cherry-picked change and
fingerprint, `c20af4f5`), for K-UI `8e1161da2808`; Test 95's file in CONTROL/.

**The change** (`TOY_CDDA_RESERVE=1`, requires LEND; AUDIO64 only). While the
music is keyed, the look after the key-on writes 0xFF to ports 62/63's playing
bytes (a 32-bit read-modify-write of ports 60 to 63's word). The look after the
key-off clears them, except a taken port's byte. The terminal key-off looks
again to clear them. While keyed, a take is register 0 no longer naming the
ring; keyed off is still a drop. Like the US adapter, this aims to keep the
game's lowest-free port choice off 62/63 (`cdda-background-test-95.md`).
MANATEE and NAMIHEI are unchanged.

**Room:** MV, PV, WR, L2, LONG and TICK come out under the switch (rows `CD O MX
LOST` and `CD O HB KB SKIP`; the tool prints them as not kept). Free 0.

**Checks run:** module build, `toy-wire-linked-check`,
`check_native_test_vga.py`, `make test-game-vga`, `check_gui_lines
--installed-has 72ffad13`, the installed K-UI's admission of the module and
the control. The four earlier recipes are byte-identical, and Test 95's
recipe without the switch differs only in the suite digit (the implementer).

**Not run, or failing:**
- No host-test way for the switch, and no new scenario.
- `toy-cdda-output-audio64-take-check` fails on every image: its model refuses
  any store to the playing-bytes word, which is now the design. It was not
  adapted, so it is no evidence either way.

**Known limits:**
- The read-modify-write can lose a port 60/61 byte the sound CPU changes in
  between.
- The mark lands one heartbeat after the key-on.
- Whether the game's port choice honours the bytes is the console's question.

**Package:** `KUI-CD-Music-Reader-Test-96-30NOV2026-2249-CST-c20af4f.zip`,
419,967 bytes, SHA-256
`67b7f529cc28a9f85db052f268b88c74a1cbd37c0243c2ff44624214d5354431`. The module
is 349,420 bytes, payload CRC32 `88178060`.

## Console result

The owner's files of 1 December 2026 (`console-2026-12-01/`). The launch
reports, timing files and the Diagnostics log name build `c20af4f53e52`, CRC32
`88178060`. The owner: "Did better, but ultimately still failed." The tool reads
Test 96's rows as Test 95's, so the MV, PV and WR fields show 0 ("not kept").

| Slot | Game | Music | Takes / returns | Lends | Restarts: dry, other | Holds |
|---|---|---|---|---|---|---|
| 000 | PAL Toy Commander | launched, no report saved | | | | |
| 001 | PAL Toy Commander | 500.3 s | 8 / 39 | 34 | 65 (7.8 a minute), 53 | 213.9 s, 5.5 s a time |
| 002 | PAL Toy Commander again | 180.1 s | 0 / 0 | 0 | 20 (6.7 a minute), 0 | none |
| 003 | Mr. Driller | 78.8 s | 0 / 0 | 0 | 0 | none (unchanged) |

- **Reserving helped.** Holds fell from 32 s a time (Test 95) to 5.5 s. Takes
  fell to 8. The 2-minute repeat had no take and no lend at all.
- **The game still writes the pitch** in long sessions: 34 lends, and about 53
  restarts that can only be moved registers (MV is not kept in this build).
- **Dry rings are now the main break:** 7.8 and 6.7 a minute, a short break
  every 8 to 9 s of music. Next: the dry rings (the 0x18C clock and a smaller
  DRIFT_FRAMES for 1.80d.2; a full prime after a dry ring), and why the game
  still writes the reserved ports.
- What "failed" means, and slot 000 (launched, no report saved), are still to
  be asked.

**The owner, 1 December 2026:** "the music eventually ended up dying and not
starting up again until a random sound effect reset things."

**Reading [inf, from the code at `c20af4f5`].** A play stays lent while a
port's playing byte reads 0xFF. A take seen by register 0 keeps that port's
byte, because `quiet()` releases only the sides not busy. Two known ways leave
the byte at 0xFF with no game sound that will ever end:
- the game's group play (0x9C) onto a channel the music holds keyed on. The
  game's sound never starts, the channel keeps the music's looping voice, and
  the driver's poll never sees it stand still (Test 94's review, finding 4);
- the key-on race (Test 94's Known limits).

Only the game's next one-shot on that port, played and ended by the driver,
clears the byte, and the music then returns a second later. That matches "a
random sound effect reset things". Test 96 also marks the bytes one heartbeat
*after* the key-on, which leaves the game a window to choose 62/63 while the
music's voice is already keyed.

**Test 97, proposed (one change each, cheapest first):**
1. **Mark before the key-on:** set the two playing bytes in the key-on
   heartbeat, before the key-on strobe, not one heartbeat after. This closes
   the window in which the game sees the ports free while the music's voice is
   keyed, the likeliest door to a 0x9C onto a held channel. Room: a few bytes,
   by moving code, not adding it.
2. **Unstick:** if a play has been lent for more than a few seconds with a
   port's byte at 0xFF and no pitch written, key that channel off once, so
   that the driver's poll can end the port. The cost: a genuinely long game
   loop on that port would be cut once. The owner decides.
3. **Dry rings (7.8 a minute):**
   - clock the ring by AUDIO64 1.80a–e's own count at 0x18C, and shrink
     DRIFT_FRAMES for those builds (up to 46 ms more lead);
   - after a dry ring, prime to the full lead before the key-on.
   This needs room (Test 94's dry-ring study).
