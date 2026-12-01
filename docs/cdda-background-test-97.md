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
