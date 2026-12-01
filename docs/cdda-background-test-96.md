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
