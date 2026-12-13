<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: CART GD stop page, a diagnostic reader (delivery)

Built and packaged 13 December 2026 (CST; packaged 00:30 CST,
America/Chicago). **Delivered; not run on a console. No result yet.**

- Spec: [cdda-early-sdk-cart-stop-page-spec.md](cdda-early-sdk-cart-stop-page-spec.md).
- Study: [cdda-early-sdk-cart-disc-stop-study.md](cdda-early-sdk-cart-disc-stop-study.md).
- Build checks: [evidence/cdda-early-sdk-cart-stop-page](evidence/cdda-early-sdk-cart-stop-page/README.md).
- The round it follows: [cdda-early-sdk-cart-delivery.md](cdda-early-sdk-cart-delivery.md).
- The owner's words: "build and package on Opus high".

## What changed

One behaviour change, in the CD music reader's worker only (spec 1 and
3). Under the new switch `TOY_GD_STOP_PAGE` (`NATIVE_FLAGS` only; needs
`TOY_EXIT_STACK=1`), when the low resident's GD dispatch stops the game
(code 0x100, SP on the low hook stack in the cached alias), the
worker's fault page prints, in place of the stale register rows:
- page 1: which of the dispatch's three stop checks held
  (`src/loader/toy_gd_stop_which.h`), the call's function, command,
  result and error; the read's LBA, count and destination; the last
  request's four words and status; the engine's failure, retries, bus,
  activity and loan; the cursor; the stream and port state;
- page 2: the GD counters, 25 words of the hook stack from SP and 15
  words of the game frame.

A hooked game exit keeps today's rows. No game path, check, timing or
low resident byte changes. Not a fix. K-UI does not change.

- Commits:
  - `990176ee` the switch, the header, the page and the host test
    `tests/test_toy_gd_stop_which.c` with its standalone target
    `test-toy-gd-stop-which`.
  - `05c6ee60` the reader-inputs record; `ba7f6d93` the build evidence.
- New reader [count]: build `990176ee5645`, 367,428 bytes, SHA-256
  `9b3b42a8ddfaddd99f305e79621327b7d175014a6ee3c0080dfbbc337b06274c`,
  payload CRC32 `83E41818`. Built by
  `evidence/cdda-early-sdk-cart-stop-page/build.sh stop`: the CART
  round's recipe (`TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1`)
  with `TOY_GD_STOP_PAGE=1`, in a clean worktree at `990176ee`.
- Room [count]: worker 52,512 → 53,472 bytes (+960, within the
  1,536-byte stop rule), free to its stack 3,940 → 2,980 bytes; low
  resident, read-ahead aux and SD profile unchanged; stage +1,056 bytes
  (the worker blob), live end `8CED5AE8` → `8CED5F08`.

## Checks

From the build record [program, count]; outputs in its folder.

| # | Kind | Result |
|---|---|---|
| 1 | linked | Pass. The switch off at label `8f3c7caca525` gives `8af84653…c49d`, the CART round's bytes |
| 2 | linked | Pass. The 33 region offset `_Static_assert`s compile in the worker; the flag reached no low resident or stage object |
| 3 | linked | Pass. `module_parts.py`, label swapped: `resident-sci.bin` whole four times, `native-ra-aux.bin` and `vmu-sd-profile.bin` once each |
| 4 | linked | Pass. `stage.elf` `.text` and `.bss` equal; `.rodata` +1,056 = worker blob and reloc +1,072 less 16 bytes of alignment fill |
| 5 | linked | Pass. Worker symbols: `report` 1,784 → 2,332 bytes (the page inlined), `toy_gd_word_rows` new; one switch table renumbered, same size |
| 6 | linked | Pass. Room as above |
| 7 | host | Pass. The spec's nine cases; line budget 12 and 12 (10 when the frame is not in RAM) |
| 8 | linked | Pass. `make test-game-vga` (64 profiles); VGA handoff, catalog and boot stage in the new module |
| 5.9 | linked | Pass. `runtime_package verify`; `--verify-gui` of K-UI `daa1ec0316e1`; K-UI's production CD music route admission of the exact new module (122 cases); `check_gui_lines.py --installed-has c0f17b54` |

Readings where the spec left a choice (build record, five points): the
read-ahead aux's objects see the flag through `NATIVE_FLAGS`, as with
`TOY_EXIT_STACK`, and its bytes do not change; `FRAME NOT IN RAM` is
one legend and value row; the alignment fill in check 4; the inlined
functions in check 5.

No independent read was made: the step named none.

## Delivered

- `KUI-CD-Music-CART-Stop-Page-13DEC2026-0030-CST-990176ee5645.zip`,
  441,534 bytes, SHA-256
  `40cc372347e0d67685711398491eca44d9287e41756d39fb629dd557b95371b5`.

| Path | Status | Build | Bytes | SHA-256 | CRC32 |
|---|---|---|---:|---|---|
| `KUI/apps/games/retail-native-cdda.kui` | changed | `990176ee5645` | 367,428 | `9b3b42a8…7b06274c` | `83E41818` |
| `KUI/SURVEY/STREAM.TXT` | changed, blank, 100 slots, ID `AC4138E69FFA37C3571CBDBBA4A5563C` | | 154,112 | `c073469a…74973554` | |
| `CONTROL/KUI/apps/games/retail-native-cdda.kui` | to go back | `2e92c839c1aa` | 366,120 | `2fa4d805…9a702865` | `0AFE03D3` |

- Retained, not in the archive: K-UI `daa1ec0316e1` (`KUI/boot.kui`,
  `KUI/runtime.kui`), every other reader, adapter and helper under
  `KUI/apps`, the Windows CE and Smash Pack modules, banks and
  selection records, settings, virtual VMU cards, saves and games.
- No K-UI, no KUP, no updater catalog entry, no bank, no activation
  record, no user data.
- K-UI: `python3 tools/check_gui_lines.py --installed-has c0f17b54`:
  PASS, the installed K-UI `daa1ec0316e1` contains `c0f17b54d131`
  (`evidence/cdda-early-sdk-cart-stop-page/gui-lines.txt`). The
  README's first step: confirm, as usual, that the Diagnostics page's
  first line names `daa1ec0316e1`. `gui-lines.json` is unchanged: no
  K-UI delivered.
- CONTROL bytes: round 1's accepted reader from
  `evidence/cdda-early-sdk-round-1/retail-native-cdda-2e92c839c1aa.kui`,
  the accepted pair with K-UI `daa1ec0316e1`. Nothing rebuilt.
- Verified: extracted to a fresh folder, `sha256sum -c SHA256SUMS.txt`
  all OK; every file's size and SHA-256 equal to `INVENTORY.json`; no
  extra file; `runtime_package verify` on both readers
  (`package-verify.txt`).
- Packager: `evidence/cdda-early-sdk-cart-stop-page/package.py`;
  copies of README, INVENTORY and SHA256SUMS there as `package-*`; its
  run in `package-run.txt`.

## The run

Spec section 6, one run, the owner's choice to make it. No other games
are needed; controls are optional and not needed (this build changes
only the stop page).
- K-UI `daa1ec0316e1` (the owner checks the Diagnostics first line as
  usual), the new reader over `KUI/apps/games/retail-native-cdda.kui`,
  cold CD boot.
- Background loading New, CD music On, Virtual VMU Off.
- CART Flag to Flag (U, MK-51007), one launch; Super Speed Racing (J)
  optional.
- At the page: photograph page 1 and page 2; note what the screen
  showed just before. Bring back `KUI/SURVEY/STREAM.TXT`. Power off and
  put the CONTROL reader back.
- How each page reads: spec section 7.

## Not established

- Any console behaviour: whether the page appears at CART's stop and
  what it shows.
- The stage-end tests and the route re-bind linked test at the new
  stage end `8CED5F08`: not run; the spec's checks do not name them.
- The page's SH code was not executed; its rule was, on the host.
- Everything under "Not established" in the spec, the study and the
  build record stands.

## Console result, 13 December 2026

The owner's run: K-UI `daa1ec0316e1`, reader `990176ee5645`, Background
loading New, CD music On, Virtual VMU Off, CART Flag to Flag (U) once.
The pages: `evidence/cdda-early-sdk-cart-stop-page/console-2026-12-13/pages.txt`
(copied from the photos; photos not committed).

Read against the spec's section 7:

- [console] [code] The page-2 checks hold: SP `8C007F7C`, SP+8
  `8C006EAA` (the return into the dispatch after its `jsr`), SP+36 = FN
  = 0, SP+20 `8C377FE0` (the service, lease at `8C366440`). The rows
  apply.
- [console] **WHICH = B: a refused request.** FN 0 (REQUEST), command
  17 (DMA read), result 0, no error, no command owned.
- [console] [program] [count] The refused read is **SOUND.BIN, exactly**:
  LBA `85BF1` = 547,825 (FAD `85C87` in the game's block), 514 sectors
  (`202`). The disc record has SOUND.BIN at LBA 547,825, 1,052,600 bytes
  = 514 sectors, ending at 548,339, inside track 24 (ends 549,150). The
  sectors are fine.
- [console] [code] **The destination is not RAM:** `00048B40`. The DMA
  rule (`dma_guest`, `src/core/retail_gd.c:109-119`) takes only
  `0C`/`8C`/`AC` addresses, so `request()` refused it for its
  destination (`retail_gd.c:368-370`). On a real drive a DMA there would
  not land in RAM either, so the game's own request is wrong: its
  buffer pointer was already bad before the call. [inference]
- [console] The game built the request with r13 = `00048B40` (its frame
  F+4) and the block at `8C00F33C` (FAD, count, buffer, 0); the builder
  returns to `8C0BCA42`, its caller to `8C090FB0`. The read before it
  was accepted: one sector at LBA 45,022 into `0C16AEA0` (a valid
  physical address), and the cursor finished it (DONE 1).
- [console] It stops early: 70 GD calls, 6 accepted requests, 1 refusal,
  10 card blocks. No failed fetch, no retry, port healthy (FAILED 0,
  TRIES 0, CRC 0, TOKEN 0). A, A2 and C are ruled out for this stop.
- Not established: where the game got `00048B40` for SOUND.BIN's buffer
  (an allocation, a table, or memory the reader or K-UI changed). That
  is the next question; it needs a reading of CART's program at
  `8C0BCA42` and `8C090FB0`. Not started.

