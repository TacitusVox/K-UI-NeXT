<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Unreal Tournament round 3: delivery (CD music reader only)

Status: **delivered 7 December 2026, 00:47 CST. On the console the same day:
several matches played well with CD music, one of ten minutes, no stop page
(Console result).
The level-change count was not read.**
Spec: [cdda-unreal-round-3.md](cdda-unreal-round-3.md).
Evidence: `docs/evidence/cdda-unreal-round-3/`.

The owner, 7 December 2026, at the spec's room question: "Recommended room
choice please". That is fallback 1 of the spec's section 5: if the
per-condition codes do not all fit, one code per part; if even those do not
fit, none; the worker's stack stays 0x900. No independent review was asked
for, and none was run.

## What changed

- **`1d6ac3d0` (code):** under `TOY_HEAP_RESTART` only, for UT's two rows
  (the stage filled the restart block's slot):
  - the check on each of the game's frees keeps the worker, its stack, the
    arena test, the resume word, the plan, the eight identity words and
    every check of the freed block (spec 2.2). It no longer scans the hooks
    or walks the free list;
  - once armed, `lease_valid()` is the maple polls' identity check
    (`poll_lease_valid`, spec 2.3). Arming still walks in full.

  Every other game on this reader keeps both. The check is a copy of the
  canonical prepared body with a walk flag
  (`src/loader/native_heap_restart_free.inc`); the canonical body and its
  other callers are unchanged.
- **No codes (spec 2.4).** The room gate refused them; see [Room](#room).
  A refusal still stops with FAULT 0x30, AT and VALUE the freed payload,
  EXPECT the lease's payload, and RESULT as before.
- **The reader-inputs record:** the reader-inputs hash, in its own commit.
- **Not changed:** K-UI (`f6210a1bc96f` stays), every other module, every
  other recipe, menus, start-up, branding and the updater. Manual copy only;
  no updater catalog entry.

## Delivered

`KUI-CD-Music-Unreal-Free-Check-07DEC2026-0047-CST-1d6ac3d0ead4.zip`: 429,142
bytes, SHA-256
`a3e420b9cd0efb172391a871b0c8b80c4f2720bcc26f2f3fc9b93c05bb123522`.

| File | Build | Bytes | SHA-256 | Payload CRC32 |
|---|---|---|---|---|
| `KUI/apps/games/retail-native-cdda.kui` | `1d6ac3d0ead4` | 359,928 | `acd495d5…e1825b2c` | `9D5F85A9` |
| `CONTROL/KUI/apps/games/retail-native-cdda.kui` (to go back) | `859afe7b367c` | 359,832 | `b73f7dd9…52f8ad87` | `A2C19641` |

- `CONTROL/` is round 2's delivered file
  (`docs/evidence/cdda-unreal-round-2/`), checked against its recorded
  hash. It has the same file name as the new reader; the README says so.
- The new reader's bytes are also in
  `docs/evidence/cdda-unreal-round-3/retail-native-cdda-1d6ac3d0ead4.kui`.
- The README, inventory and sums are `package-README.txt`,
  `package-INVENTORY.json` and `package-SHA256SUMS.txt`.
- K-UI: `python3 tools/check_gui_lines.py --installed-has 431ea8de` passes
  (the installed `f6210a1bc96f` has UT's K-UI change). The README asks the
  owner to confirm the Diagnostics first line before the first launch.

## Room

Measured from the linked worker (`native-worker.map`). The worker's code and
read-only data end before its data, which starts at the next 32-byte
boundary; the data then ends 32-byte-rounded below the stack at `AC110700`.

| Build | Code | Data starts | Data ends (with its fill) | Left |
|---|---|---|---|---|
| Round 2 (`859afe7b367c`) | `0xBDC4` | `AC10C8E0` | `AC1106BC` (+4) | 64 bytes of data, 32 of code |
| Round 3, the change (`1d6ac3d0`) | `0xBE0C` (+72) | `AC10C920` | `AC1106FC` (+4) | 4 bytes of data; **24 bytes of code** before the data moves up by 32 and meets the stack |
| Round 3 with the grouped codes (not committed) | `0xBE48` (+60) | `AC10C960` | `AC11073C` (+4) | The link refuses: "Native persistent state overlaps its owned stack" |

- **The change** took 72 bytes against the spec's 35 to 55: 36 in the free
  check, 36 in `lease_valid` (it was 24 bytes; `poll_lease_valid` stays a
  call).
- **One code** (a single store of RESULT before the stop) was tried first:
  12 bytes, so it links. **The grouped five of fallback 1** (`60001`,
  `6ii02`, `60003`, `6ii04`, `60005`) need 60, against 24. So, by the
  owner's choice, **no codes**, and the per-condition table was not tried
  (it needs more than the grouped five). The stack stays 0x900.
- The attempt was reverted; neither it nor the probe is in the source.

**Stack** (`stack.txt`, `stack_depth.py` from round 2, run on round 2
rebuilt and on the new build): the same in every entry except the release
check, 772 → 776 bytes. The deepest entry is `split_submit` in both (1,608
bytes as this run counts it; round 2's record gives 1,660 with the indirect
callback added).

## Checked on the computer

| Check | Result |
|---|---|
| Readers, byte for byte (`readers.txt`) | In clean worktrees before (`5c76e5dd`) and after (`1d6ac3d0`): the CD music recipe without the switch gives `0cdf4e4cd875`'s delivered bytes in both; before, the recipe with the switch at round 2's label gives `859afe7b367c`'s delivered bytes. The installed New `f8807cb16561`, Test 84's `4abc63b0cc58` and the Standard physical reader are the same before and after. So are all 24 Windows CE recipes (`ce.txt`) |
| The copy against the canonical body (`tests/native_heap_restart/free_differential.c`, `make -f Makefile.vmu-native-compat native-heap-restart-free-host-tests`) | Every fixture of the prepared-lifetime test runs on the copy with the walk (139,775 calls): the same answer, reads and read order as the generic proof, and a refusal at each read fault. Lists of 0 to 1,100 blocks in three aliases, with frees well formed, freed twice, over a free block, inside the lease, misaligned, outside the pool and in another alias. Without the walk, the copy answers as the canonical body on the same free with the list emptied (189 accepted, 276 refused). Five hand mutations of the copy: each is caught except one, a units bound one block too loose, which the C fixture cannot show (its lease is at the pool's top); UT's layout below covers it. The unchanged prepared-lifetime test passes |
| UT's own layout (`test_native_heap_restart.py`, `FreeCheckTests`, both programs) | The same comparison with the lease at the pool's bottom: allocated and freed blocks, frees inside blocks, the pool's last block one unit too long (refused), a header inside the lease (refused) |
| A long list with UT's code | UT's allocate and release make 1,501 free blocks. With UT's row every one of the 1,500 frees passes; a level change after it passes, steps 2 and 8 check the identity words (no walk), and the state after step 8 equals the first install's. With the slot cleared (any other game), the free with 1,024 blocks on the list stops with 0x30, AT the payload, EXPECT the lease's payload |
| The lease check | `lease_valid()`: the identity words once armed with the row; the full check before arming and with no row. A changed lease header, dispatch cell or sentinel size refuses it; a list the walk refuses passes for UT and is refused with no row. Step 2 stops with 0x31, AT 0x12, on a changed lease header. The linked `lease_valid` (`lease-valid-linked.txt`) jumps to `poll_lease_valid` when the worker is armed and the slot is set, and to the full check otherwise |
| Refusals | On UT's path and with no row, each condition refuses with 0x30, AT and VALUE the payload: not armed, the stack, the resume word, four identity words, the alias, misaligned, outside the pool, inside the lease, zero units, units past the end, over the lease, a protected span. Freed twice, over a free block, the cursor off the list and a malformed free block are refused only with no row (the walk) |
| Section 3's claim | Six random runs per program of UT's allocate and release, 440 steps in all, with 14 blocks freed twice and 18 frees over other blocks admitted. After each step every free block lies between the lease's end and the pool's end, nothing writes the lease's bytes, and no allocation lands in it. Every run ended where UT's own code loops on the damaged list. A test write into a free block was first made by mistake and broke the claim; that is a stray write, which section 3 excludes, so the test now writes only into memory the game holds |
| Round 2's tests (same file) | Pass, with one change: round 2's "free block inside the lease" mutation now completes the level change (spec 2.3) |
| Existing reader tests on the new module | `test_native_top_stack.py` (against `b3fd7835b486`'s recipe), `test_stage_hook_putback.py` on the new reader and the control, `test_stage_tv60.py`, `check_native_test_vga.py`, `make test-game-vga` (64 profiles): pass |
| CD music routes with the new module | 94 cases on FAT32 and exFAT, as before |
| K-UI's view of the module (`xrl`) | Publishes `0x3f`; allowed as the combined reader |
| Objects (`objects.txt`, round 2 rebuilt against the new build) | 92 identical, 29 differ. In allocated sections only the worker object (`vmu_native_passive.o`: the release check 660 → 696 bytes, `lease_valid` 24 → 60, a renamed switch table), the blobs that carry it and the build-ID text differ |
| K-UI | `check_gui_lines.py --installed-has 431ea8de`: PASS |
| Reader-inputs record | `e847ec6d`. `tests/test_stage_distribution.py` (7) and `tests/test_nightly.py` (19) pass |

## Cost per free [host, disassembly, estimate]

**Game-memory reads of one free check**, counted on the host through the
production C (`test_native_heap_restart.py`, `test_cost`). The hook scan is
not in these counts (the harness stands in for it).

| Free blocks on the list | With the walk (round 2; any other game) | UT now |
|---|---|---|
| 10 | 32 | 9 |
| 1,000 | 2,012 | 9 |
| 1,500 | 2,060 (the walk stops at 1,024 and refuses) | 9 |

**The linked check's instructions, from the disassembly** (`1d6ac3d0`'s
worker; the SH model does not run the linked check, it runs the host C in
its place). On UT's path, once armed:

| Part | Instructions (about) |
|---|---|
| Entry, the frame words and exit | 30 |
| Round 2's exception test (`heap_restart_release`, one read of the block) | 15 |
| `stack_valid`: IMASK, bounds and 16 guard words | 100 |
| The worker's state, arena test and resume word | 25 |
| The plan and eight identity words (each read through a 6-instruction call) | 165 |
| The freed block, with its header read | 50 |
| Each protected span | 8 |
| **Total** | **about 400, plus 8 per span** |

The test of the slot (`tst r8` at `8C103B24` in the build at hand) returns
before the walk; the hook scan's call at `8C103C2C` is reached only with the
slot clear. Reads of the worker's own data (`AC10…`, uncached): about 40 on
this path [count from the disassembly]. At 200 MHz and the spec's assumed
15 to 30 cycles per uncached read, that is about **5 to 8 µs per free,
whatever the list's length**, within the spec's 5 to 10 µs [estimate].
Not measured on the console.

## On the console (asked for in the README)

PAL UT, Background loading New, CD music On, Virtual VMU Off:
- is the match about as fast as with CD music Off (the same map, if the
  owner can);
- a match of 10 minutes or more;
- three or more level changes, one right after the long match;
- then the RETURN page: `HEAP RESTARTS` equal to the count.

No change: POD SpeedZone with CD music On, and one other CD music game.

**Reading the result** (spec section 9, without the codes):
- **FAULT 0x30 again:** the free check refused; with no codes, the page
  cannot say which condition (as in round 2).
- **0x31 with AT 0x12, or 0x46 or 0x47, with RESULT `0x5ii02` or
  `0x5ii03`:** an identity word changed; RESULT names it.
- **Still slow with no page:** the free check was not the main cost, or its
  fixed part is still too much. Option 2's diagnostic would come next.
- **A hang with no page, only with CD music On:** read
  [lease-starves-pool.md](lease-starves-pool.md) first; then suspect the
  game's own heap, which round 3 no longer checks for UT.

## Console result

The owner, 7 December 2026, with two photos of the reader's L+R+A+B+X+Y
report page (PAL UT, Background loading New, CD music On, reader
`1d6ac3d0ead4`): "Game ran legitimately good, with working music. I played
several matches. The only problem is whenever I pressed ABXY+Start it just
reloaded the main menu. I never got a chance to trigger the blue screen. [...]
I could only trigger the blue screen via LR+ABXY."

- **Round 2's slow match and its 0x30 stop are gone** in these runs: several
  matches, so several level changes, played well with music and no page.
  That fits the inference that the walk was the cost, but no speed was
  measured against CD music Off.
- **A+B+X+Y+Start returned to UT's own main menu**, not to the reader's
  RETURN page; the README's step 7 was wrong for UT [owner, inference: the
  game handles that combination itself]. So `HEAP RESTARTS` was not read and
  the exact count of level changes is not known.
- **A match of ten minutes held:** the owner, later the same day: "I did do
  ten minutes of Unreal Tournament."
- Not reported at first: POD SpeedZone and the other CD music game, and
  the Diagnostics first-line photo (the K-UI is taken to be
  `f6210a1bc96f`). The other games came later the same day (next section);
  the Diagnostics photo was not sent.

### The other games (7 December) [report file]

The owner sent the card's `STREAM.TXT` ("I did a quick check of the new
reader on other games"): four reports, each from `1d6ac3d0ead4`, PAL UT
(the round's run above), POD SpeedZone U, PAL Toy Commander and King of
Fighters Dream Match 1999 U. Slot 000 is an older UT launch on round 2's
`859afe7b367c` with no report. Evidence:
`docs/evidence/cdda-unreal-round-3/console-2026-12-07/`.

Nothing is awry. Every report: no ring run dry, no play refused or lost, no
first error, no ring lost to a guard, no timer let go, no wait ended by the
clock, no read-ahead window given up. Toy Commander's table holds slots 62
and 63 reserved. POD has no spare timer, as in Test 104. KOF was saved
while the game had paused the music (10 pauses), so its output reads off.
The rates sit inside Test 103's (`rates.txt`):

| Game | Music | Read again /s | Overruns /s | Rebuilt |
|---|---:|---:|---:|---:|
| Unreal Tournament E | 295.5 s | 0.33 | 9.80 | 8.30% |
| POD SpeedZone U | 157.6 s | 0.39 | 1.62 | 6.45% |
| Toy Commander E | 206.5 s | 2.32 | 14.72 | 8.05% |
| KOF Dream Match 1999 U | 78.6 s | 0.33 | 1.44 | 6.46% |

UT has no earlier row to compare with; 130 of its 17,521 heartbeats were
skipped for a G2 transfer (none in the other three), with no ring run dry.

### The report page [page]

The L+R+A+B+X+Y page (it still says TOY TEST 81, as in Test 84) names
`BUILD 1D6AC3D0EAD4`, the delivered reader. It saved a report to the card,
which was not sent.

| Page 2 field | Values (hex) |
|---|---|
| SD BLOCKS, PIO, OVR, CRC | `24B8`, `3A6`, `A3`, `0` |
| AHEAD B, I, REQS, VERIFIED, FALLBACK | `0`, `0`, `85B3`, `8F87`, `0` |
| PIPE B, I, CALLS, IRQ, FAIL | `0`, `0`, `7FEE6`, `44F1`, `0` |
| B and I WAIT/READ rows | all `0` |

Page 1 (the Test 81 playback rows, B and I) is all zero. Nothing on either
page reports a failure: no CRC errors, no fallbacks, no pipe failures. These
counters were not studied further; that was not asked for.

## Not established

- **No refusal codes** (Room). A 0x30 stop still cannot say which condition
  refused.
- **Whether the free check was the main cost** of round 2's slow match:
  the console says the match now plays well; no timing against CD music Off.
- **The level-change count** (`HEAP RESTARTS`): A+B+X+Y+Start goes to UT's
  menu, so it was not read.
- **UT's frees per frame and its list's length**; the console's cost of an
  uncached read; the linked check's time (estimated from the disassembly
  above, not run).
- **What the walk caught and round 3 does not, for UT** (spec section 3): a
  block freed twice or overlapping a free block, a free list damaged by a
  stray write of the game, the cursor off the list. The random runs show
  the lease stays off the list for UT's own allocate and release with frees
  of the first two kinds; a stray write is not covered.
- **Round 2's "free block inside the lease" mutation** no longer stops at a
  level change's step 2 for UT (spec 2.3): the initializer builds the list
  again and step 8 checks the one block exactly. The test now expects that.
- **The largest map's pool peak** against the 284 KiB lease.
- **The US route:** K-UI does not start `UTDC.BIN`; its row is tested on
  the host only.
- **Other CD music games keep the walk.** Nasubi no Heya is not a case for
  this change: it is as slow, or slower, with Background loading Off and CD
  music Off (the owner, 7 December), so no reader's free check causes it.
- **No independent review** was run; it was not asked for.

## Effort

| Step | Model and effort |
|---|---|
| This build, its checks and packaging | High, then medium |
| Reading its console result | Medium if it matches; the strongest model at max if it fails |
| Next, if UT confirms: the same check for every CD music game (its own spec) | The strongest model at max |
| Ultracode | Off |
