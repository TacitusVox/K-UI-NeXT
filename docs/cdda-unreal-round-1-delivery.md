<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Unreal Tournament round 1: delivery (K-UI only)

Status: **delivered 6 December 2026, 19:50 CST. Failed on the console (the owner's
video of 6 December 2026): the CD music reader stops at its first heap check.** See
[Console result](#console-result).
Spec and reasons: [the round 1 study](cdda-unreal-round-1.md).
Evidence: `docs/evidence/cdda-unreal-round-1/`.

## What changed

- **`431ea8de` (code):** K-UI accepts the reviewed second heap start of
  Unreal Tournament's two exact programs, in the data-word proof pass only.
  That pass runs only for readers that publish exit rules (the CD music
  reader). The result is never cached. The log line is "Native reader:
  reviewed second heap start". The exit-rule builder test gains a stand-in
  for the new check.
- **`f6210a1b` (record):** the reader-inputs hash. Three shared sources
  changed; every reader builds to the same bytes.
- **Not changed:** every reader module, the Standard reader, menus,
  start-up, branding and the updater.

## Delivered

`KUI-CD-Music-Unreal-Round-1-06DEC2026-1950-CST-f6210a1.zip`: 11,362,288
bytes, SHA-256 `60aeee9bb0a92ade8ca3ea7603123aaceb8eea9cd4ab13f29c9494eb1875db02`.

| File | Build | Bytes | SHA-256 | Payload CRC32 |
|---|---|---|---|---|
| `KUI/boot.kui`, `KUI/runtime.kui` (identical) | `f6210a1bc96f` | 3,856,924 | `828e467a…33c2c` | `99EB646E` |
| `CONTROL/KUI/` (to go back; A2) | `0d54cb6e4771` | 3,856,780 | `73ad8bf7…09de07` | `B9451E92` |

`CONTROL/` is A2's delivered file, taken from A2's archive and checked
against its recorded hash. The pool-watch K-UI `389f5acbe5d2` was for one
run only.

Not in the archive and unchanged: the CD music reader `b3fd7835b486`, the
report file, every other module, banks, settings, cards, saves and games.
The README, inventory and sums are `package-README.txt`,
`package-INVENTORY.json` and `package-SHA256SUMS.txt`.

## Checked on the computer

| Check | Result |
|---|---|
| Records over 426 programs, before and after (`reach.txt`) | 425 the same, byte for byte; PAL UT is newly accepted (a proof, replay OK). `UTDC.BIN`'s record is also accepted (`utdc-record.txt`) |
| Host tests (`host-tests.txt`) | Exit rules 82,026; builder 12,070; island proof 3,291; launch check 151,908 (with exit rules) and 150,093; mapping hints 1,688; CD music routes 96 synthetic and 94 with `b3fd7835b486` |
| Readers, byte for byte (`readers.txt`) | Before `fec7626a` and after `431ea8de`: the CD music reader recipe gives `b3fd7835b486`'s delivered bytes; installed New `f8807cb16561`, Test 84's `4abc63b0cc58` and the Standard physical reader are the same; all 24 Windows CE recipes are the same |
| The installed reader through K-UI's own functions (`xrl`) | `b3fd7835b486` publishes `KUIXRL01` with bits `0x3f`, as the combined reader |
| `check_gui_lines`, reader inputs, K-UI build, package, verify, `--verify-gui` (`gui.txt`) | Pass. Main `31279870`, this line and the Windows CE line `3f757bc2` contained |
| Objects against A2 rebuilt at `0d54cb6e` (the rebuild equals A2's delivered bytes) | 265 identical. `main-runtime.o` and `games_library.o` differ only in the build-ID text. `games_retail.o` holds the log line. The heap scanner and resolution cache hold the change; the compiler split two scanner helpers out of `kui_vmu_native_heap_discover` |

## On the console (asked for in the README)

- The Diagnostics first line names `f6210a1bc96f`.
- PAL UT (T-15113D-50), Background loading New, CD music On, Virtual VMU
  Off:
  - expected: it starts with no refusal line, reaches its menu, and the CD
    music plays;
  - expected: starting a match shows a RETURN page.
- No change: POD SpeedZone with CD music On, and one game from round 2 that
  played with CD music.

## Console result

The owner's video of 6 December 2026, 20:12 by its file name (PAL UT,
Background loading New, CD music On):

- The reader's cold pages up to "NATIVE DISCOVERY COMPLETE - ARMING HOOK".
  So this K-UI admitted PAL UT; A2's refuses it.
- About 0.2 s later, two white frames, then a blue page with one line,
  "BUILD B3FD7835B486", and no sound.
- That is the reader's low failure page: its heap hook refused UT's first
  heap call (fault 11), because UT moves its stack to the top of RAM first.
  The round 1 study's section 4 had said the call runs on the IP stack; it
  was wrong. Diagnosis and fix: [cdda-unreal-stack.md](cdda-unreal-stack.md).
- The menu, the music and the RETURN page were not reached, so the round 1
  questions are still open.

## Not established

- No independent review: the review that was started was stopped before it
  reported.
- The US disc: K-UI still starts its launcher, so it does not change.
- Anything after the first level change, until round 2.

## Effort

| Step | Model and effort |
|---|---|
| This build and its packaging | High, then medium |
| Reading the console result | Medium |
| Round 2 (reader) spec | The strongest model at max |
| Ultracode | Off |
