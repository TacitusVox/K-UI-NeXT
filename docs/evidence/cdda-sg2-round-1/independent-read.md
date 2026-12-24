<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Design M: independent read (19 December 2026)

One independent read of the three source commits `e451460d` (reader M),
`9a07b12f` (N1) and `c32612fe` (N1 on, trial rows), done separately from
the builder. Host only; the programs were read in place. Nothing ran on a
console.

**Verdict: ready to package. No blocker, no should-fix.**

Checked by the reader itself [count, code]:
- Reader M rebuilt from `914a28b4` is byte-identical (SHA-256
  `f64a4fc7…cadcdb`, payload CRC `53B8770E`). The standard reader rebuilt
  at the head with `TOY_SG2` off is the delivered `78b9fec622e6`.
- The six edits match the three programs' bytes. The cut literal is the
  only `0x00177000` in each program and is the translucent list size
  (third argument of `njInitVertexBuffer`). Nothing reads or branches into
  the padding that receives the new word. The redirected literal has only
  the start-up's two loads.
- The pool starts 8 bytes past each file's end and ends at `8D000000`.
  The lease `8C922B60`–`8C969BA0` is above the program and below the stage
  window. No VGA span, hook slot or record address meets an edit.
- The records decode, replay on the unedited originals and pass the
  quarter rule (1,799,464 against 290,848).
- N1 hashes exactly the bytes read, needs bit 2 from the loaded `trial_m`,
  size, CRC-32 and SHA-256, and runs the ordinary gates in order. Nothing
  is stored. Plasma Sword (E) has no row. The 15 earlier trial rows are
  unchanged.

Notes (not fixed in this round):
1. A program of a row's size with different bytes shows "C-L trial SDK
   check incomplete. Check the source and free memory." rather than "game
   checksum mismatch" (`games_native_cache.inc` 420-426,
   `games_retail.c` 2120-2127). The log line "this N-byte program is not
   the reviewed one" tells them apart. The round's README must say so.
2. A seed-write failure returns SKIPPED with no log line, as on the
   ordinary path. Not reachable with M's seed slot.
3. N1 relies on the CD music trial route refusing Virtual VMU On, rather
   than checking it itself. True today; defence in depth only.
4. With `GUI_LARGE_ROWS=0` the trial rows still route the three pressings
   to M, which then refuses cleanly. The spec only asked that commit 3 with
   the switch off equal the base.

Not checked by the reader: the K-UI rebuild (it rests on the builder's
evidence), the stage's replay checks run on these programs, real room,
stack depth and the stage's hash time.
