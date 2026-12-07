# Evidence: Unreal Tournament, round 2 (spec)

For [docs/cdda-unreal-round-2.md](../../cdda-unreal-round-2.md). This folder
holds flags, addresses, counts and digests only:
- the owner's programs were read in place and are not copied here;
- the owner's photos are not committed.

## Inputs

| Input | Size | SHA-256 | Use |
|---|---|---|---|
| PAL `1ST_READ.BIN` (T-15113D-50) | 2,611,836 | `101b81464233019e37b4e6c4c7dd5b9323c7aecfd42089a4544d06cc323e4da1` | Second start, initializer, allocator, release, cells |
| US `UTDC.BIN` (T15125N) | 2,609,020 | `7da438734ab69aa823033da43dcada5c2f7a281f7e078d20189d7373a710adb3` | The same, US addresses |
| CD music reader `0cdf4e4cd875` (delivered) | 357,456 | `a003386413fc84c486add2b48c4b504fb1b165fda30025df745e5a7aa8788259` | Built again in a clean worktree for the stack fix; the same bytes as `../cdda-unreal-stack/retail-native-cdda-0cdf4e4cd875.kui` |
| Its worker, `native-worker.elf` (same build) | — | `d723088bbb1d4b570ea604d3d09ee0b65c9a87c9202ec9c61d6ee9f537906ca9` | Room measurement |
| The owner's two photos of the RETURN page | — | not committed | The page's fields (spec, section 1) |

The two program digests are those in K-UI's reviewed table
(`reviewed_reinits`, `src/core/vmu_native_heap.c`).

## How the programs were read

Each program was disassembled with:

    sh-elf-objdump -D -EL -b binary -m sh4 --adjust-vma=0x8c010000 <program>

The ranges were read with round 1's `../cdda-unreal-round-1/dr.py`.

| Range (PAL; US where it differs) | What |
|---|---|
| `8C05B260..8C05B2A7` (US `8C05B1E0..8C05B227`) | The second heap start, its literal pool, the data word and the second slot |
| `8C0163FC..8C016455` | The initializer and the dispatch reset (`8C016442`) |
| `8C0164DE..8C016597` | The allocator |
| `8C0165A2..8C016645` | The release wrapper and the release |
| `8C016524..8C01653F`, `8C01665C`, `8C016660` | The cells in the literal pools |

The cell literals, read from those pools:

| Cell | PAL | US |
|---|---|---|
| Begin | `8C2ED59C` | `8C2ECB04` |
| Begin copy | `8C2ED5A4` | `8C2ECB0C` |
| Size | `8C2ED5A0` | `8C2ECB08` |
| Sentinel | `8C2ED578` | `8C2ECAE0` |
| Cursor | `8C2ED598` | `8C2ECB00` |
| Dispatch | `8C2ED574` | `8C2ECADC` |

## Room in the worker

Read with `sh-elf-nm -n -S native-worker.elf`:

    ac1100a0 0000015c B _kui_toy_cdda_output   (last data object; ends ac1101fc)
    ac110200 B __vmu_native_worker_bss_end
    ac110400 A __kui_native_worker_stack_limit
    ac110400 B __vmu_native_worker_stack_bottom
    ac111000 B __vmu_native_worker_stack_top

So 512 bytes are free between the 32-byte-rounded end of the data and the
stack. The linker script checks it (`vmu_native_performance.ld`: "Native
persistent state overlaps its owned stack").

## Not run

No host model, linked model or build was run for this spec. The spec's
section 6 lists them for the build.

## Build stopped at the room gate (7 December 2026)

`round2-room-gate-wip.patch` is the unfinished code for section 5 of
[the spec](../../cdda-unreal-round-2.md): the switch, the stage's table and
install, and the worker's handler, exception, slot witness and row. It is
**not applied** to the source; the source is as before.

With `TOY_HEAP_RESTART=1` the worker does not link: its data ends at
`AC1106C0` and its stack starts at `AC110400`, so it is 704 bytes over
(about 1,200 bytes used against 512 free; the spec estimated 450 to 550).
The control recipe without the switch still gives `0cdf4e4cd875`'s bytes.
The stage's room is not measured: the build stops at the worker.

Waiting on the owner (spec 5.8): take 768 bytes from the worker's 3 KiB stack
under this switch only, after measuring the deepest path again; leaving out
the row alone (about 24 bytes) does not fit.

## The build (delivered 6 December 2026, 23:06 CST)

The owner chose option 1 at the gate. The code is `859afe7b367c`; its tests
are `tests/test_native_heap_restart.py` and `tests/native_heap_restart/`.
The record is [the delivery](../../cdda-unreal-round-2-delivery.md).

| File | What |
|---|---|
| `build.sh` | Every build and check in clean worktrees, before (`81e1248d`) and after. Usage: `build.sh 859afe7b <PAL 1ST_READ.BIN> <UTDC.BIN>` |
| `readers.txt` | Reader bytes before and after; the control equals `0cdf4e4cd875`'s delivered bytes |
| `ce.txt` | The 24 Windows CE recipes before and after |
| `objects.txt` | `objcmp` of the control against the new module |
| `tests.txt` | The test logs' results on the clean build |
| `stack_depth.py`, `stack.txt` | The deepest worker stack path per entry, control and new |
| `row_scan.py`, `rows.txt` | The stage's row choice over 993 `.BIN` files |
| `package.py`, `README.template.txt`, `package-*` | The archive and its README, inventory and sums |
| `retail-native-cdda-859afe7b367c.kui` | The delivered reader |

Room in the new worker (`sh-elf-nm -n native-worker.elf`):

    ac1106c0 B __vmu_native_worker_bss_end
    ac110700 B __vmu_native_worker_stack_bottom   (64 bytes left)
    ac111000 B __vmu_native_worker_stack_top      (stack 0x900)

The stage ends at `8CED4148` (`__retail_stage_bss_end`).

Two script mistakes in the first run, corrected in `build.sh` and run again
by hand on the same clean build: the program paths were lost (the heap
restart test skipped), and the top-stack test was given the top-stack
control (it needs the recipe without `TOY_TOP_STACK`). The run's last two
lines then failed to parse, because `build.sh` was edited while it ran; the
clean-worktree check was run by hand (no tracked changes).

The patch `round2-room-gate-wip.patch` above is superseded by the code
commit.
