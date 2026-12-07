<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: Unreal Tournament's stack at the top of RAM

For [cdda-unreal-stack.md](../../cdda-unreal-stack.md), 7 December 2026.
No game bytes are here: only titles, sizes, addresses and digests.

## The programs read

| Program | Bytes | SHA-256 |
|---|---|---|
| PAL UT (T-15113D-50) `1ST_READ.BIN` | 2,611,836 | `101b81464233019e37b4e6c4c7dd5b9323c7aecfd42089a4544d06cc323e4da1` |
| US UT `UTDC.BIN` | 2,609,020 | `7da438734ab69aa823033da43dcada5c2f7a281f7e078d20189d7373a710adb3` |

The stack-move routine is at `8C058800` in both. Its first 34 bytes (to the
return's delay slot) have the same SHA-256 in both:
`80857a57eae47131c7a74aea338e518c3f753bc877dcd9e74461463e3edb74be`.

## The reach scan

- `find_move.py <PAL 1ST_READ.BIN> <corpus>` takes those 34 bytes from the
  PAL program and searches every `.BIN` file of each corpus folder, with the
  first instruction's literal index left out of the match.
- `corpus.txt`: over the 426-program corpus (992 `.BIN` files), the only hit
  is PAL UT's `1ST_READ.BIN` at `8C058800`. The US disc's corpus folder holds
  its launcher, which has no hit.
- Run on a folder holding `UTDC.BIN` alone: one hit at `8C058800`.
- Other ways a program could move its stack were not searched.
