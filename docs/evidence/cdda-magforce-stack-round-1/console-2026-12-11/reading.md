<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Sega Extreme Sports (E): what the 0x100 page names

Read 11 December 2026 (CST) on the host, from the owner's program file
in place (`python3 -I`; `sh4-linux-gnu-objdump -D -b binary -m sh4 -EL
--adjust-vma=0x8c010000`, output kept outside the repository). No game
bytes are kept here.

Input: program 1077, `1ST_READ.BIN`, 1,952,868 bytes, SHA-256
`bd118791949bc6527deb002f877582e3630ce39ed7d8b373cad56714fa7e21e2`
(the bundle's `library.json`), load address `8C010000`.

## The page [code]

- FAULT CODE `0x100`: a caught exit. The worker had no error of its own
  (`toy_exit_stack_rows`, `src/loader/vmu_native_passive.c`).
- AT `A05F6C18`, VALUE 0, EXPECT `FFFFFFFF`: not a failure; the worker's
  last routine read of the controller port's DMA status
  ([freestyle-low-keep-result.md](../../../freestyle-low-keep-result.md)).
- SP `AC007FB8`: the way in was the game's exit hook (the stack from
  `AC007FE0`), not the disc dispatch's stop and not the destination
  check (the same table).
- GAME PR and R14 to R8 are the game's registers as the exit was
  reached. The page does not show the game's own stack.
- `R12 NOT IN RAM`, FROM `00000410`: the page's dump is laid out for
  Kanon (r12 + 0x410). Here r12 is 0, so no bytes are shown.

## The program [program]

- `8C16031C` is a four-instruction routine: call `8C0157A0`, then call
  `8C1B6C80`. GAME PR `8C16032A` is the return address of that second
  call.
- `8C1B6C80` is the SDK's exit to the system: it reads the bytes at
  `8C0080FC` and `8C0080FE` and jumps through the vector at `8C0000E0`
  (r4 = 1 or 3) or to `8C008300`. It is a leaf and changes none of r8 to
  r14.
- `8C16031C` has 201 call sites (160 literal words). Two were read:
  - `8C01157A`: a list search that found no entry;
  - `8C06B1F0`: a table insert whose slot was already in use.
  So it is the game's fatal-error routine, not a menu exit.
- One caller is the game's own disc check (`8C16035C`): it calls
  `8C16031C` when a flag at `8C6B5590` is set. The flag is set by a
  drive status of 6 (open) or by the game's disc error callback for
  errors -23 and -33. At that call r13 is `000001F0`, r10 `8C6B5580`
  and r12 4. The page shows r13 `8CB82D24`, r10 `8CB82E10` and r12 0,
  so **this was not the open-lid or disc-error exit.** [inference]
- Which of the other sites called is **not established.** Two sites that
  use r11 the way the page's value (`1B8`, 440) would fit were read and
  ruled out by their other registers: `8C02509C` (its r12 is 1000 there)
  and `8C06B1F0` (its one direct caller passes its r14 as the table, and
  the page's r14 is 0).

## What bears on the cause

- Sega Extreme Sports's first heap call is on a stack at the top of RAM
  (`8CFFFFE8`), outside its game window `0C1ECD64..0C716540`. So this
  build's new code takes today's path for it. [count:
  `../../cdda-magforce-stack-2026-12-11/model_stacks.txt`; code]
- After the game starts, this build differs from `f44a296bc308` in the
  stage only (the low readers, worker and auxiliary are the same apart
  from the build label; `../parts-in-module.txt`). The stage is retired
  at the first heap call. [count]
- Its pool is `8C716540..8CFC0000`. That covers the retired stage's
  area from `8CE00000`, which is not cleared and holds the stage's bytes
  and K-UI's leftovers
  ([cdda-leftover-memory-clear.md](../../../cdda-leftover-memory-clear.md),
  "Not changed"). Those bytes differ between reader builds and between
  K-UI sessions. [record]
- The lease takes `0x47000` bytes from the bottom of that pool
  ([lease-starves-pool.md](../../../lease-starves-pool.md)). [record]
- The game was run once before with CD music, on 9 December, reader
  `2169b7ca8619`, K-UI `1ea24df141e9`: 153.1 s of music, no stop. It was
  not run on `e6a7c70c3103` or `f44a296bc308`. [record]

- **The stop came at the game's start:** "Just after Bootstrap 2.
  Nothing special" (the owner, `owner-notes.txt`). On 9 December the
  game started and played. [record]
- **A precedent.** Kanon left at its start because it met memory K-UI
  had left behind; the leftover clear fixed that for the range below the
  stage. The retired stage's area was left as "a possible later step if
  a game needs it; not designed"
  ([cdda-leftover-memory-clear.md](../../../cdda-leftover-memory-clear.md),
  "What it does not do"). Sega Extreme Sports's pool reaches that area,
  and this build's stage holds different bytes there (it grew by
  `0x280`). So a start-up check that reads heap memory it did not write
  could pass on one build and fail on another. **This is a lead, not a
  finding:** nothing here shows the game reads such memory. [inference]

## Not established

- Which fatal check fired, and why.
- Whether the stop repeats, and whether it comes on `f44a296bc308`, on
  `2169b7ca8619` or with CD music Off. The owner will run these.
