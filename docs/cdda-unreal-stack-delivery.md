<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Unreal Tournament's stack at the top of RAM: delivery (CD music reader only)

Status: **delivered 6 December 2026, 21:24 CST. On the console it matches the
prediction (the owner, 7 December 2026).** See [Console result](#console-result).
Diagnosis and spec: [cdda-unreal-stack.md](cdda-unreal-stack.md).
Evidence: `docs/evidence/cdda-unreal-stack/`.

The owner, 6 December 2026, with round 1's video: "Failure. Try to fix this.
Max usage".

## What changed

- **`0cdf4e4c` (code):** `TOY_TOP_STACK=1` in the CD music reader's recipe
  (it needs `TOY_HOOK_PUTBACK=1`). A first heap call whose stack is in
  physical `0CFF0100..0D000000` is admitted, as well as one in the IP window:
  - the SCI low reader's heap hook: 20 bytes, out of line (spec, section 5).
    Outside both windows it is still fault 11;
  - both stage installers, only if the recorded pool ends at or below
    `0CFF0000` (UT's ends at `0CFDD000`);
  - the put-back uses the window that holds the caller's stack.

  The legacy low reader and every other recipe are unchanged.
  `tests/test_native_top_stack.py` is new; `tests/test_stage_hook_putback.py`
  finds the put-back's window in either build.
- **`10fc595d` (record):** the reader-inputs hash.
- **Not changed:** K-UI (`f6210a1bc96f` stays), every other module, menus,
  start-up, branding and the updater. Manual copy only; no updater catalog
  entry.

## Delivered

`KUI-CD-Music-Unreal-Stack-06DEC2026-2124-CST-0cdf4e4.zip`: 425,497 bytes,
SHA-256 `0797380dd9bef208cd6914ccddf44c56403575443c8c5d07ee63137a537c34f7`.

| File | Build | Bytes | SHA-256 | Payload CRC32 |
|---|---|---|---|---|
| `KUI/apps/games/retail-native-cdda.kui` | `0cdf4e4cd875` | 357,456 | `a0033864…a8788259` | `138CFB0F` |
| `CONTROL/KUI/apps/games/retail-native-cdda.kui` (to go back) | `b3fd7835b486` | 357,248 | `35b1e0a3…14e268a1` | `6F3C8087` |

- `CONTROL/` is the TV 60 Hz catalog reader's delivered file
  (`docs/evidence/pal-60hz-tv/`), checked against its recorded hash. It has
  the same file name as the new reader; the README says so.
- The new reader's bytes are also in
  `docs/evidence/cdda-unreal-stack/retail-native-cdda-0cdf4e4cd875.kui`.
- The README, inventory and sums are `package-README.txt`,
  `package-INVENTORY.json` and `package-SHA256SUMS.txt`.
- K-UI: `python3 tools/check_gui_lines.py --installed-has 431ea8de` passes
  (the installed `f6210a1bc96f` has UT's K-UI change). The README asks the
  owner to confirm the Diagnostics first line before the first launch.
- K-UI's stage-window rule (A2) uses the fixed window `8CE00000..8CF00000`.
  The new stage ends at `8CED3808` (`b3fd7835b486`'s at `8CED3728`), inside
  it, and UT's lease is far below it.

## Checked on the computer

| Check | Result |
|---|---|
| Readers, byte for byte (`readers.txt`) | In clean worktrees before (`3811ff0d`) and after (`0cdf4e4c`): the CD music recipe without the switch gives `b3fd7835b486`'s delivered bytes in both. The installed New `f8807cb16561`, Test 84's `4abc63b0cc58` and the Standard physical reader are the same before and after; so are all 24 Windows CE recipes |
| The rules on the host (`tests.txt`, `test_native_top_stack.py`) | 26 installer and 13 put-back cases, 273 with the aliases. Each of 13 mutations of the two headers fails |
| The linked SCI hook in the SH model | Admits the IP window's ends, UT's `0CFFFE6C`, `0CFF0100` and `0D000000`. Fault 11 outside both windows, in the relay stack and in the pool (378 runs, three aliases). Two hook mutations fail. The legacy hook still refuses the top window. `b3fd7835b486`'s hook refuses `0CFFFE6C` with fault 11, the console's result |
| The stage's linked predicate | Gives every installer case (234 with the aliases, two register seeds); five mutations fail. Both installers pass the entry SP, pool start and pool size, and report 5 when it refuses |
| Fit and offsets | `resident-sci` ends at `8C007DFC`, 4 bytes before its variables. The resume offset is `0xA4` in both low readers. The stage and the SCI hook carry the markers; the legacy hook does not |
| Resident entries (`tests.txt`, bindings) | In both builds, the linked stage's table of low-reader entries equals each resident's symbols. The return hook and the SD lease moved by 20 bytes, and the table holds their new addresses. The worker takes the SD lease address from that table at run time |
| Put-back, TV catalog, VGA | `test_stage_hook_putback.py` on the new reader and on the control, `test_stage_tv60.py`, `check_native_test_vga.py`, `make test-game-vga` (64 profiles): pass |
| CD music routes with the new module | 94 cases on FAT32 and exFAT, as with `b3fd7835b486` |
| K-UI's view of the module (`xrl`) | Publishes `0x3f`; allowed as the combined reader |
| Objects (`objects.txt`) | 91 identical, 30 differ: the hook object (+20 bytes); the stage object (two new functions, both installers, the put-back and the table of resident entries); the blobs that carry them; and build-ID text. The worker differs only in its build ID |
| UT's own allocator through the stage's steps (`lease_ut.txt`) | 9 cases (3 aliases × 3 caller SRs) pass. The original initializer runs on UT's own stack, `8CFFFE6C`. Then come the production fresh check and the production budget step, which gives NONE (0 of 6 shape anchors), so there is nothing to publish. Then the lease transaction (lease at `8C313780`, placeholder released); 12 allocations equal to a lease-free baseline that never touch the lease, and their release; the allocator stress (227 operations); and an oversized request, refused |
| Reader-inputs record | `tests/test_stage_distribution.py` (7) and `tests/test_nightly.py` (19) pass |

`tools/check_native_dual_callbacks.py` does not fit the CD music reader's
layout: it refuses `b3fd7835b486` and the new reader with the same message
("Load segment is outside its memory reservation"). The table comparison
above was done instead.

## On the console (asked for in the README)

- The Diagnostics first line names `f6210a1bc96f`.
- PAL UT (T-15113D-50), Background loading New, CD music On, Virtual VMU
  Off:
  - expected: no BUILD-only page, and the menu with CD music;
  - expected: starting a match shows a RETURN page (round 2).
- No change: POD SpeedZone with CD music On, and one game from round 2 that
  played with CD music.

## Console result

The owner, 7 December 2026: "Matches the prediction", with two photos of the
reader's RETURN page (PAL UT, CD music reader `0cdf4e4cd875`):

- So the BUILD-only page is gone: the reader accepted UT's first heap call
  on its top-of-RAM stack and installed. Per the owner, the game then went on
  as predicted (menu with CD music, the page when a match starts).
- The page: fault `00000100`, at `8CF51E20`, value `8CF51E20`, expected
  `8C313780`, result `00000000`. Game PR `8C05B288`: the return address of PAL
  UT's second heap start, the call round 1 named
  ([cdda-unreal-round-1.md](cdda-unreal-round-1.md), section 2 and the round
  2 plan). R14 `8CFFFE7C` is on the game's top-of-RAM stack; the reader's SP
  `AC007FB8` is its own low stack.
- R13 `00000000`, R12 `8C21958C`, R11 `8CF57920`, R10 `8CF57954`, R9
  `8C258F70`, R8 `00000000`. The FROM column reads `8C21999C` on page 1 and
  `FFFFFFE0` on page 2; not interpreted here.
- Page 1's words end with the text `[Engine.Input]` and a line end, from the
  game's memory [inference: its settings being read].
- No Diagnostics photo was sent; the K-UI is taken to be `f6210a1bc96f` as
  the README asked. No timings were asked for.

Next: round 2, the reader carrying on through the second heap start. Spec
(7 December 2026; not built): [cdda-unreal-round-2.md](cdda-unreal-round-2.md).

## Not established

- The hook publication and the passive run (the stage's steps after the
  lease) were not modelled for UT. They are the same code as for every game;
  only the put-back's window choice changed, and the put-back test covers it.
- `lease_ut.py` skips the corpus tool's structural gate and its strict
  record verifier. Its record is K-UI's, built by `rec_wire.c` with the
  data-word bit, and the record's image digest is checked against the
  program.
- The legacy low reader still stops a game with a stack at the top of RAM
  (fault 11). UT takes the SCI route.
- The white frames before the page (spec, Not measured).
- No independent review was run; the spec names none.

## Effort

| Step | Model and effort |
|---|---|
| Diagnosis and spec | The strongest model at max |
| This build, its checks and packaging | High, then medium |
| Reading the console result | The strongest model at max if it fails again; medium if it matches |
| Round 2 (the reader through the level change) spec | The strongest model at max |
| Ultracode | Off |
