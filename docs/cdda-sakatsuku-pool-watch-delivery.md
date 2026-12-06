# Sakatsuku with CD music: the pool-watch run (delivery)

Status: **delivered 6 December 2026, 15:48 CST. Run on the console the same day: the game ran out of pool because of the lease (below).**
Spec: [cdda-sakatsuku-pool-watch.md](cdda-sakatsuku-pool-watch.md).
Evidence: `docs/evidence/cdda-sakatsuku-pool-watch/`.

The owner, 6 December 2026: "Once the spec is done, and only when the spec
is done, write the build".

## The archive

`KUI-CD-Music-Sakatsuku-Pool-Watch-06DEC2026-1548-CST-389f5ac-5b44639.zip`,
11,782,415 bytes, sha256 `6c1e8bdf87b1399a03757d8c8de6c28e2d0dc39aefb9a314d0ae5995c1bde7c7`.

| Path | Build | sha256 | Payload CRC32 |
|---|---|---|---|
| `KUI/boot.kui`, `KUI/runtime.kui` | K-UI `389f5acbe5d2` (B1's delivered bytes) | `15ba72fc…` | `EC486583` |
| `KUI/apps/games/retail-native-cdda.kui` | pool-watch test reader `5b44639a2379`, 358,172 bytes | `161f1edb…` | `AC05EF70` |
| `CONTROL/KUI/boot.kui`, `CONTROL/KUI/runtime.kui` | K-UI `0d54cb6e4771` (A2) | `73ad8bf7…` | `B9451E92` |
| `CONTROL/KUI/apps/games/retail-native-cdda.kui` | reader `b3fd7835b486` | `35b1e0a3…` | `6F3C8087` |

The full hashes are in `package-SHA256SUMS.txt` and `package-INVENTORY.json`.
The README tells the owner what to film, and how to go back.

`docs/gui-lines.json` records `389f5acbe5d2` as installed for this run, with
A2 as `previous`. The result record puts A2 back once the owner has gone
back.

## Commits (this branch, as the spec's table allows)

| Commit | What |
|---|---|
| `2cd718eb` | B1's `57a44eac` reapplied: the live limit's switch, marks and linker check |
| `24c176ea` | B1's `41d5b94a` reapplied: the bottom placement at the limit, the `KUISTL01` record |
| `c66b5d82` | The pool watch, `TOY_POOL_WATCH` |
| `5b44639a` | The stop page shows the units asked, not units × 32 (found by the independent read) |
| `e21f66e5` | The reader-inputs record |

The build inputs of `24c176ea` are identical to `41d5b94a`'s, so B1's build
records cover the first two commits.

## Where the build differs from the spec

1. **One gateway, marked self-test.** The spec has the gateway call the
   worker's record in both modes, and a mode cell for stop mode.
   - The build uses no mode cell. The stage's self-test call carries
     marks in R8 and R9, which the allocate body never writes.
   - With the marks present, the gateway hands the units back in R1 and
     replays the tail. Any other caller is the game, and stops.
   - So the veneer and gateway the self-test proves are the ones armed for
     the game.
   - The self-test does not run the worker's walk. The stage runs the same
     walk (the shared header) for the READY line.
2. **Its own stop page, not `fail(0x50)`.** The page reads:
   - `POOL WATCH / ALLOCATION FAILED`;
   - `UNITS LARGEST FREE CALLER`: the units asked (32-byte units,
     including the header unit), the largest free block, the free total,
     and the caller's PR;
   - `AFTER BLOCKS STATUS SP`: the free block right after the lease, the
     block count, the walk's status (0 if clean), and the game's SP;
   - `LEASE N HEAP N`;
   - `PHOTO / POWER OFF`.

   The CD music is silenced first, as `report()` does. The README
   describes this page, not the spec's `FAULT CODE` page.
3. **Units, not bytes.** The units asked are shown as they are. A request
   near 2^32 bytes (a count of −1 times 44, say) gives 2^27 units, and
   × 32 would wrap to 0.
4. **The READY line's walk runs after COLD 45.** It runs at the end of the
   install, when no more stage work follows. It checks the free list as
   the game will find it.
   - The free block after the lease starts at `8CEC7040`, inside the range
     where B1 moved the stage's relay-only buffers.
   - The self-test, the veneer and the lease check stay at COLD 36-37.
   - A walk that stops short there stops the install (9/56).
5. **The reading table's fit test.** The spec says "at most the block
   right after the lease + 290,880 + 32". The units asked already include
   the header, so the test is: units × 32 ≤ the block after the lease +
   290,880.
6. **Not tail32 is refused at install.** A tail32 allocator is required;
   any other family, or an arena lease, stops at 9/50. **This reader is
   for Sakatsuku only.** The README says to go back before playing other
   games with CD music On.

The install's own stop codes are 9/50 to 9/56, listed in
`src/loader/toy_pool_watch_stage.inc`.

## Checks (all on the computer)

| # | Check | Result |
|---|---|---|
| 1 | Switch off at `c66b5d82` and `5b44639a` | B1's recipe gives `e4bb11fe…`; A2's CD music recipe gives `35b1e0a3…`; the installed New reader gives `0ef7235d…` (`builds.txt`) |
| 2 | Lease, worker span, live end | The lease constant is `0x47000` and the worker span `0x11000`, both as B1's. The live end is `8CE6FA88`, below the limit `8CE80000`. The worker's BSS now ends at its stack bottom: **0 bytes spare** (B1: 512). The last page still reads `72 KIB VMU / 284 KIB BACKGROUND` |
| 3 | The patch site | 5 branches in the reviewed body; none lands in +0x96..+0xAD. Words 74-79 are the compared bytes. In **both discs' own programs** (`1ST_READ.BIN`, hashes in `check6.txt`): allocate is `8C01EA26` and the body matches; the 12 bytes match; release+0xAE is `FF0F`; nothing in the whole program branches or points into the window. The encoder's veneer decodes back to the relocated gateway (`checks.txt`) |
| 4 | The replay | The linked gateway matches Sakatsuku 2's own tail instruction for instruction, apart from the mask's load (a long `FFFFFF0F` for the `mov.w` of `FF0F`). Sakatsuku 1's tail bytes are the same |
| 5 | The walk | 15 host lists: one block; many; the block after the lease present and absent; 1,024 and 1,025 blocks; not rising; overlapping; below, past and null; unaligned; zero and oversized units; a block ending at the pool's end. Under sanitizers: `make -f Makefile.vmu-heap-test pool-watch` |
| 6 | Admission | K-UI `389f5acbe5d2`'s own functions (`sweep_b1.c`, compiled at that commit) read `0CE80000` from the test reader and admit both discs, as with B1's reader. The diagnosis's placement check passes on both (`check6.txt`) |
| 7 | VGA | `make test-game-vga` passes; the reader's own VGA handoff check passes in its build |
| 8 | One independent read | No defect in the veneer, gateway, replay, self-test call, publication, witness or switch. One risk, fixed by `5b44639a`: the units × 32 wrap. Other findings are recorded below, not fixed |

**Reader-inputs record (`e21f66e5`).** The recipes were requalified as in
B1's round, before (`d3b70867`) and after (`5b44639a`). All of these gave
the same bytes:
- the CD music reader;
- the installed New reader;
- Test 84's reader (`a02e9d0b…`);
- the physical reader (`266753b4…`);
- the 24 Windows CE recipes.

See `requal.txt`.

**K-UI lines.** `check_gui_lines.py --commit 389f5acb` finds Main
`31279870` and the Windows CE line `3f757bc2` contained. This line's
missing commits are only B1's own withdrawal. No other line has moved
since B1, so no K-UI was rebuilt (`gui-lines.txt`).

### The independent read's other findings (not fixed)

- **Bare P3 and P4 aliases.** The walk masks addresses to physical, so a
  corrupt next pointer with P3 or P4 area bits would be read. The lease
  walk allows only areas 0, 8 and A. This needs a 32-aligned corrupt
  pointer inside the pool.
- **A free block over the lease** would be counted, not flagged.
- **Block limit.** The walk accepts 1,024 blocks; the lease walk
  effectively accepts 1,023. Harmless.
- **Fixture coverage.** The fixtures assert "not followed" only for
  out-of-pool and unaligned nodes. There is no P2-alias fixture, and
  `pool-watch` is not in the default heap `test` target.
- **The P2 readback** assumes allocate is a P1 or P2 address. It is
  `8C01EA26` here.
- **Witness capacity.** At the worst case the witness list is at 32 of
  32. Sakatsuku's plan is below that.

## Console result, 6 December 2026

The owner's video at 16:04 CST, read in `docs/evidence/cdda-sakatsuku-pool-watch/console-2026-12-06/reading.txt`:

- **Builds on screen:** the K-UI launch page names `389f5acbe5d2` and the reader pages name `5B44639A2379`.
- **Install:** it ran through COLD 45 with no 9/5x page, so the self-test passed. The READY line flashed by overprinted, and its numbers are not legible with confidence.
- **The game:** it ran for about 4 seconds, then stopped on the pool-watch page.

| On the page | Value | Meaning |
|---|---|---|
| UNITS | `00002201` | 278,560 bytes with the header: a request of exactly 272 KiB (`0x44000`) |
| LARGEST, FREE, AFTER | `000187C0` each | 100,288 bytes: one free block, the one right after the lease |
| BLOCKS, STATUS | 1, 0 | The free list is well formed |
| CALLER | `8C15D670` | The call site's return address in the game |
| SP | `8C00F35C` | The game's stack |
| LEASE, HEAP | `8CE80020 00047000 8CE80000 00180000` | As built |

**The fit test:** 278,560 ≤ 100,288 + 290,880 = 391,168. This is row 1 of the reading table: **the game ran out because of the lease.**
- The shortfall is 178,272 bytes.
- For this one request to fit, the lease could be at most 112,608 bytes with its header, against 290,880 now.

**Not known:**
- Only the first failure is seen, so whether later requests need more is not known.
- The caller was not read against the game's code. Read since:
  [the small-lease design](cdda-small-lease.md#what-the-game-asks-for).

**Next, by the table:** a design question.
- A smaller lease for this pool, or a home for the worker outside the pool.
- The lease holds the 284 KiB background buffer (`72 KIB VMU / 284 KIB BACKGROUND`).

## Not measured

- **Spec checks only.** Nothing beyond the spec's checks was measured or
  reviewed. There was no sweep of other games, because the reader refuses
  any allocator other than tail32.
- **The self-test call to the original allocate under the stage's masked
  state is proved only by reading.** The linked call, its marks and
  IMASK 15 at that point are read, not traced. The console's READY line,
  or a 9/5x page, is its first execution.
- **What the page means for the game** is the run's question, and is not
  known until the run.

## Model and effort

| Step | Model and effort |
|---|---|
| This build round | Opus at high; packaging and records at medium. Ultracode off |
| Reading a code-50-style page | Medium |
| A hang with no page | Opus at max |
