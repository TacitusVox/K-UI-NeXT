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

## The build and its checks (delivered 6 December 2026, 21:24 CST)

See [the delivery](../../cdda-unreal-stack-delivery.md).

- `build.sh 0cdf4e4cd875`: every build and check in clean worktrees, the code
  commit (U) and the commit before it (B, `3811ff0d`).
  - `readers.txt`: each reader recipe before and after, the delivered CD
    music reader's hash, the new reader's hash and the 24 Windows CE recipes.
  - `tests.txt`: `tests/test_native_top_stack.py --build --control`, the
    put-back, TV catalog, VGA and CD music route checks, K-UI's view of the
    module, and the linked table of low-reader entries against each
    resident's symbols.
  - `objects.txt`: every object of the CD music recipe without and with
    `TOY_TOP_STACK`, with what each difference is.
- `rec_wire.c`: round 1's `rec.c` (`docs/evidence/cdda-unreal-round-1/`),
  writing K-UI's 1,024-byte record for the program to a file. It is compiled
  with the switches of `docs/evidence/cdda-unreal-study/run.sh`, lines 9-16.
- `lease_ut.py STARTUP RECORD BUILD`: PAL UT's own allocator through the
  stage's steps on the host, with the production budget step
  (`src/core/vmu_native_heap_budget.c`, compiled here). `lease_ut.txt` is its
  output on the delivered build, with the corpus audit's refusal of UT.
  Neither the record nor the program is here.
- `retail-native-cdda-0cdf4e4cd875.kui`: the delivered reader.
- `package.py REPO OUTDIR BUILDDIR` and `README.template.txt` make the
  archive; `package-README.txt`, `package-INVENTORY.json` and
  `package-SHA256SUMS.txt` are its files.
