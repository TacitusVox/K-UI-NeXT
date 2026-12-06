# Sakatsuku with CD music: the pool-watch run (spec)

Status: **spec, 6 December 2026. Built and delivered the same day: [the delivery](cdda-sakatsuku-pool-watch-delivery.md). Run the same day: the game ran out because of the lease (see the delivery).**
Background: [the B1 delivery](cdda-sakatsuku-b1-delivery.md) and its
console reading,
`docs/evidence/cdda-sakatsuku-b1/console-2026-12-06/reading.txt`.

The owner, 6 December 2026: "I'm curious. Write the one-run spec". Earlier
the same day, about B1: "I tried them with CD music off and they booted
fine", with the report file `STREAM.TXT` (kept in the same evidence folder).

## The question

With CD music On, B1's reader finishes its install and hands back. Then
Sakatsuku hangs: about 2.7 s of black, then a white screen with vertical
stripes. The lease takes 290,880 bytes of the game's 1,572,864-byte pool.

One run should answer: **does the game ask its allocator for memory that is
no longer there, and if so, by how much?**
- If yes, the pool is the cause, and the page gives the size of the
  shortfall.
- If no allocation fails, the pool is very unlikely to be the cause. The
  search moves to the reader's other parts.

## What the report file adds

- Slot 011 is Sakatsuku 1 and slot 012 is Sakatsuku 2. Both ran the B1
  reader `41d5b94ad737`.
- Slot 012's launch record matches the video (`BOOTBYTES 002D0000`, the same
  clear). So the video shows Sakatsuku 2.
- Slot 012's later parts are empty: the worker saved nothing after hand-back.
- With CD music Off, both games boot on the B1 K-UI. The hang belongs to the
  CD music On route only.

## How the game allocates

From the game's own code (both discs; addresses as in Sakatsuku 2). The
allocator descriptor is the diagnosis's
(`docs/evidence/cdda-sakatsuku-diagnosis/placement.txt`).

- **The allocator.** The SDK's 32-byte tail allocator (family `TAIL32`):
  - `syMalloc` is `8C01EA1C`, a stub that jumps through the dispatch cell
    `8C196B94` to the allocate body at `8C01EA26`;
  - the release body is at `8C01EAF4`.
- **The free list.** It starts at the sentinel `8C196B98`. Each block holds
  its next pointer, then its size in 32-byte units. The list runs in rising
  address order back to the sentinel. The reader already walks this list:
  `kui_vmu_native_heap_lease_valid_with_release`.
- **The callers.** The game calls `syMalloc` from four places:
  - the game's own wrapper `8C159FD4`. It has seven callers, and most
    sizes are computed at run time (counts times 12 or 44, and so on). On
    failure it prints "can't malloc size:%ld" to a debug output that is
    switched off, and returns 0;
  - two library calls with fixed sizes (`0x4000` at `8C01193C` and `0xAC8`
    at `8C01197C`);
  - one call at `8C162460` whose size is set by earlier calls.
  Sizes computed at run time cannot be totalled from the code, so a run is
  needed.
  - Correction, 6 December 2026: a second stub, `8C01EA12`, reaches the
    same body with eleven more callers, among them the failing call. The
    hook sits in the body, so the run saw them all
    ([the small-lease design](cdda-small-lease.md#what-the-game-asks-for)).
- **The failure path.** The allocate body is the reviewed one
  (`heap_bottom_allocate_words`, 103 halfwords, bound in full before the
  lease is taken). When its search wraps around without a fit, it falls
  through `+0x92` into a fixed tail:
  - `+0x94`..`+0xAD`: restore the caller's interrupt mask, `mov #0,r0`,
    `add #4,r15`, `rts`, with `mov.l @r15+,r14` in the delay slot;
  - no branch in the body lands inside it;
  - the tail changes no allocator state.
  At `+0x94`:
  - `r5` holds the units asked (including the header);
  - `r7` holds the caller's saved interrupt mask;
  - interrupts are masked (IMASK 15);
  - PR still holds the caller's return address, because the body never
    saves PR. For the wrapper that address is `8C159FDE`.
- **Only failures reach `+0x94`.** A hook there costs nothing on the success
  path. Up to the first failure, the game runs exactly as in the B1 run.

## The design

One switch, `TOY_POOL_WATCH` (default 0), in the CD music reader. Nothing
changes when it is off. The test reader is B1's reader with the switch on.

1. **The patch.** At hook publication (COLD 36-37), after the lease is
   taken, write a 12-byte veneer at allocate `+0x94` with
   `kui_vmu_native_patch_encode`. That address is `8C01EABA`; it is
   halfword-aligned, which the encoder handles. Before writing:
   - compare the 12 original bytes with words 74-79 of the reviewed body;
   - check that `TAIL32` is the family;
   - check that the halfword the tail's `mov.w` reads (release `+0xAE`) is
     `FF0F`.
   Any mismatch stops the install with its own page.
   Add the veneer to `installed_hooks_valid`.
2. **The gateway** (`vmu_native_passive_hooks.S`, beside the release hook).
   - Keep IMASK 15. Save the registers as the release hook does, switch to
     the worker's stack and call `kui_toy_pool_watch_failed(frame)`.
   - On return (self-test mode only), restore the registers and replay the
     tail exactly:
     - set IMASK from `r7`, as the original does with mask `0xFFFFFF0F`;
     - `mov #0,r0`;
     - `add #4,r15`;
     - `rts`, with `mov.l @r15+,r14` in the delay slot.
3. **The record** (in the worker; an estimated 150 bytes, measured in check 2).
   - `kui_toy_pool_watch_failed` walks the free list from the sentinel with
     the same bounds as the lease check: at most 1,024 blocks, each aligned,
     inside the pool and rising.
   - It records:
     - the units asked (`r5`);
     - the free total;
     - the largest block;
     - the block count;
     - the size of the free block that starts right after the lease. That
       is the block the lease's bytes would join;
     - the caller's PR.
   - A failed walk records the block where it stopped.
4. **The self-test, at install.**
   - After the veneer is in, the stage calls the original allocate with the
     pool's whole size, which cannot fit. Interrupts stay masked, as in the
     bottom transaction.
   - The hook must record exactly one failure, with units matching the size
     asked, and allocate must return 0.
   - Then the stage shows one more line after COLD 45:
     `POOL WATCH READY FREE xxxxxxxx BIG xxxxxxxx` (hex bytes), and arms
     stop mode.
   - Any other outcome stops with its own page, before the game runs.
   - This proves on the console that the hook catches a failure, before the
     game is given control.
5. **Stop mode, during the game.** The first failure calls `fail(0x50)`.
   The worker's existing page then shows:
   - `FAULT CODE AT VALUE EXPECT RESULT`: `50`, the bytes asked, the
     largest free block, the free total, and the caller's PR;
   - `FRAME PR SR COPY PR SR`: in this code only, the bytes free right after
     the lease, the block count, and 0;
   - then `PHOTO / POWER OFF`.
   `report()` already silences the CD music first.
6. **The recipe.** The recipe is `41d5b94ad737`'s, with `TOY_POOL_WATCH=1`
   and a new build ID. The build refuses the switch without
   `TOY_STAGE_LIVE_LIMIT`.

**Not included:**
- a low-water mark of free memory, kept at every release;
- a second failure after the first;
- any page while the game runs normally.
Each would add code to a path the game uses, or change what is measured.

## The K-UI

No K-UI is built. The B1 K-UI `389f5acbe5d2` is the one that sends
Sakatsuku to this reader. It reads the reader's `KUISTL01` record, which the
test reader keeps. Its delivered bytes are kept in
`docs/evidence/cdda-sakatsuku-b1/kui-runtime-389f5acbe5d2.kui`.
- It is the K-UI of the failing run, so this run differs from that one in
  the reader's switch only.
- It contains everything A2's K-UI does.
- At packaging, run `check_gui_lines.py --commit 389f5acb`. If another
  line has moved since, report it and ask; do not rebuild silently.
- The delivery records `389f5acbe5d2` as installed for this run. The result
  record puts A2 back once the owner has gone back.

## Where the commits live (owner's decision)

The test needs B1's two reader commits again (the switch and the record),
then one commit for the pool watch.

| | Separate test branch (recommended) | This branch |
|---|---|---|
| Commits | `claude/sakatsuku-pool-watch`, from this branch: reapply `57a44eac` and `41d5b94a`, then the pool watch | The same three commits here |
| Reader-inputs record | Untouched: no K-UI is built there | Stale until it is updated. That needs the recipes requalified, as in B1's round, and the Windows CE thread's next K-UI then picks it up |
| After the run | The branch is kept as the record and never merged | Revert or keep, depending on the result |
| Needs | The owner's permission to push to a second branch | Nothing new |

## Checks before delivery

1. **Switch off.** At each commit, these recipes give the bytes they gave
   before:
   - B1's recipe with `BUILD_ID=41d5b94ad737` gives `e4bb11fe…`;
   - A2's CD music reader recipe gives `35b1e0a3…`;
   - the installed New reader gives `0ef7235d…`.
2. **The lease is unchanged.** With the switch on, the lease, the worker's
   span and the stage's live end are as in B1:
   - the last page reads `72 KIB VMU / 284 KIB BACKGROUND`;
   - the lease is 290,880 bytes with its header;
   - the live end is at most `8CE80000`.
   If the code does not fit the worker's present room, stop and report.
   A larger lease would change the thing measured.
3. **The patch site.** A static check over the 103 reviewed words:
   - no branch lands in `+0x96`..`+0xAD`;
   - words 74-79 are the compared bytes;
   - the encoder's 12-byte veneer at `8C01EABA` decodes back to the
     gateway.
4. **The replay.** Read the linked gateway's disassembly against the
   original tail `+0x94`..`+0xAD`. It must match instruction for
   instruction, apart from the mask's load.
5. **The walk.** Host fixtures for the free-list walk:
   - one block;
   - many blocks;
   - the block after the lease present and absent;
   - 1,024 blocks;
   - a list that does not rise;
   - a block out of range;
   - an unaligned block.
   Each malformed case is reported and never followed.
6. **Admission on the real bytes.** Run B1's sweep functions
   (`sweep_b1.c`) with the test reader's bytes:
   - K-UI `389f5acbe5d2`'s functions admit Sakatsuku 1 and 2;
   - they read `8CE80000` from the record.
   The diagnosis's placement check still passes on both.
7. **VGA.** `make test-game-vga` passes, and so does the reader's own VGA
   handoff check.
8. **One independent read** of the pool-watch commit.

## On the console

1. Copy the ZIP's `KUI/` folder: the B1 K-UI and the pool-watch reader.
   Boot cold from the CD. The first line of Diagnostics names
   `389f5acbe5d2`.
2. **Sakatsuku 2, with CD music On, New (X), Virtual VMU Off.** Film from
   the launch.
   - **The install's last page** should end with `POOL WATCH READY`. A stop
     page instead: photograph it and power off.
   - **A page with `FAULT CODE` and `00000050`:** photograph both rows and
     power off.
   - **The same white screen, with no page:** wait 30 s. Then, on port A,
     hold both triggers and A+B+X+Y for about three seconds. Film what
     appears; it is the worker's report, if the game is still running. If
     nothing appears within 10 s, power off.
3. If there is time, do the same with Sakatsuku 1.
4. **Go back.** Copy `CONTROL/KUI/boot.kui`, `CONTROL/KUI/runtime.kui` and
   `CONTROL/KUI/apps/games/retail-native-cdda.kui` over the card's files.
   Boot cold. Diagnostics names `0d54cb6e4771`.
5. **Send** the video or photos, and `KUI/SURVEY/STREAM.TXT` if a report
   was saved.

## Reading the result

| What appears | What it means | Next |
|---|---|---|
| A code-50 page, and the bytes asked would fit if the lease were free: at most the block right after the lease + 290,880 + 32 | The game ran out because of the lease. The bytes asked minus the largest block is the shortfall | Design question: a smaller lease for this pool, or a home for the worker outside the pool |
| A code-50 page, but the bytes asked would not fit even without the lease | A failure the game meets anyway, or one it expects. The caller's PR names the call site | Read that site; another run would skip it |
| `POOL WATCH READY`, then the same hang with no page | No allocation failed. The pool is very unlikely to be the cause | The worker's report, if the hold brought it up; then study the reader's other parts |
| A stop page at install | The test itself failed; nothing is learned about the game | Fix the test |
| The game plays | Not expected: the hook runs only on failure | Report it as it is |

## Not covered by this run

- **A sub-allocator that sizes itself from free memory.** Such a part of the
  game would never fail an allocation, so no page would show. The game's
  four call sites ask for computed or fixed sizes; no query of free memory
  was found. The code was read, not traced.
- **Memory not taken from `syMalloc`**, such as static buffers.
- **Only the first failure.**
- **Only the `TAIL32` allocator.** The switch refuses other families.

## Cost

| Step | Work | Model and effort |
|---|---|---|
| This spec | Done | Opus at max |
| The build round | Three commits; checks 1-8; the package; the record | Opus at high; packaging and records at medium |
| The console run | About 10 minutes; nothing else on the card changes | The owner |
| Reading the result | A clear code-50 page: medium. A hang with no page: Opus at max | |
| Ultracode | Off | |
