# Test 97: AUDIO64's ports 62/63 marked playing from the prime on

Status: packaged 1 December 2026 06:20 CST and delivered. Not yet run on a
console. Build `794746c77700` (change `9e402225` and the reader-inputs commit),
for K-UI `8e1161da2808`; Test 96's file in CONTROL/. Lean, like Test 96.

**The change** (under the existing `TOY_CDDA_RESERVE`; step 1 of Test 96's
plan). The two playing bytes are set from the prime on, before the key-on,
not one heartbeat after it. A prime given up before its key-on has its marks
cleared at the next look (in `quiet()`, when nothing is keyed and neither port
is busy). Room: the lends count (LOST's low byte) is not kept under RESERVE,
so it reads 0. Suite number 97.

**Checks:**
- Run: module build, `toy-wire-linked-check`, `check_native_test_vga.py`,
  `make test-game-vga`, `check_gui_lines --installed-has 72ffad13`, and the
  installed K-UI's admission of the module and the control.
- Not run: host tests, mutations and the image checks.
- Every change is inside RESERVE, so other recipes differ only in the suite
  digit.

**Package:** `KUI-CD-Music-Reader-Test-97-01DEC2026-0620-CST-794746c.zip`,
419,873 bytes, SHA-256
`fbac1d193679a7cdc595121baaf9ed389711ace2bde3aef34824d958468607b7`. The module
has payload CRC32 `EA7C9F18`.

## Console result

The owner's files of 1 December 2026 (`console-2026-12-01/`; every file names
build `794746c77700`, CRC32 `EA7C9F18`). The owner: "I feel like this test did
a LOT better, but there were still some instances/levels where the music cut
completely".

| Slot | Game | Music | Takes / returns | Holds before the returns | Restarts: dry, other |
|---|---|---|---|---|---|
| 000 | PAL Toy Commander | 777.8 s (best yet) | 6 / 7 | 295.0 s, ~42 s a time | 56 (4.3 a minute), 3 |
| 001 | Toy Commander again | 65.0 s | 4 / 3 | 64.0 s | 1, 2 |
| 002 | Mr. Driller | 78.8 s | 0 / 0 | none | 0, 0 (unchanged) |

- Marking from the prime on almost ended the game's pitch writes on the music's
  channels: other restarts went from about 53 (Test 96) to 3.
- Dry rings fell to 4.3 a minute.
- What is left: the game still takes the channels a few times (6 in about 20
  minutes), and then holds them for a long time, about 42 s each. Those are the
  levels where the music cut completely. Every take came back in the end
  (returns ≥ takes), so nothing stuck for good.
- Next: why the game still takes reserved ports, and whether to shorten such
  a silence (the "unstick" rule: Fable, Max, ultracode on to design). Then the
  dry rings.
