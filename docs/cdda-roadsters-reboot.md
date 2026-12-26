<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Roadsters (Europe, US): the reboot after LOADING

26 December 2026. **Not settled; a diagnostic reader is built** ([below](#the-diagnostic-reader-1f7932f2ca10)). Read from both
programs' code, mostly the US one (T22901N, `F918AAE8`; Europe is T22901D 50, `702D56A6`). It continues section 4 of [the study](cdda-sound-memory-games-study.md#4-what-rebooted-roadsters).

## In short

- Both still reboot after the loading screen on reader `1b8a1fb3dd39`, with no page.
- **The likeliest answer is an ordinary crash that nobody shows.** Any fault or interrupt that the game has no handler for goes
  to a routine of the game's own SDK, and that routine restarts the console ([below](#how-an-ordinary-crash-becomes-a-reboot)).
  This page and the study first said that only a fault with faults blocked could look like this. That was wrong.
- What crashes, and where, is not known. The diagnostic reader asks that.
- **CD music Off cannot answer it today.** The European disc was launched that way on 26 December (Background loading Off
  too). It stops earlier, at its first sound file ([below](#console-result-26-december-2026)).

## What the reboot is probably not

- **The game quitting by itself.** It checks the lid and A+B+X+Y+Start every frame, and then calls the console's menu [program:
  `8C02CC0A`-`8C02CCD0`]. Since `1b8a1fb3dd39` the reader answers that call with a page, and no page came. One gap: before
  that call the game shuts down its disc, sound and controllers. The page was tested on the PC without that shutdown.
- **The reader taking the game's clock.** The clock is timer 2 (`8C032A60`). The reader's timer choice leaves a running timer
  alone, and the game's timer 1 routines have no callers [program, code]. This does not explain the US version's 5 frames
  a second.

## How an ordinary crash becomes a reboot

- The SDK's table of handlers has a default entry for everything the game does not handle itself (US `8C0B854C`). It puts all
  registers back and jumps to `AC000010`. [program]
- That address is the console's way back from a program: the console restarts. [inference; the same path as in
  [Monaco GP](cdda-kanon-monaco-diagnosis.md) and [Freestyle Scooter](freestyle-scooter-reboot.md)]
- So a bad address, a bad instruction, or an interrupt that nobody expects (one of the reader's own among them) all look like
  "reboots with no page".
- The game has no other way to restart: no use of the reset register or the watchdog. [program]

## What is left

1. **A fault or a stray interrupt**, by the path above.
2. **A jump through an empty pointer.** Address 0 is the console's start-up ROM, so a call to 0 restarts the console without
   any fault [inference].
3. **A fault while faults are blocked**, in the reader or at the start of the game's interrupt code. The CPU then restarts by
   itself.
4. **Memory**, as the reason behind 1 or 2. The game's data ends near `8CB76790` and its pool follows. The reader takes 290,816
   bytes at the pool's bottom. Not measured.

New at that place are the first CD track and file loads beside it [program].

## Console result, 26 December 2026

Roadsters (Europe), CD music Off and Background loading Off, on the Standard reader `9209cc9e1e42`: GD REQUEST REJECTED, command
`11`, reject `7`, PR `8C0BBECA`.

- Command `11` (hex) is a DMA read, and reject 7 is a destination that the reader does not take [code:
  `include/kui/retail_gd.h`]. It fits the game's first sound file, read straight into sound memory [inference: the page does
  not print the address].
- **This run should not have been asked for.** [The study](cdda-sound-memory-games-study.md) (2.1) already said that every
  reader refuses that read and that CD music Off does not help. Only reader `1b8a1fb3dd39` has the way round it.
- So it says nothing about the reboot. Nor is there a way to play Roadsters without CD music today.

## The diagnostic reader `1f7932f2ca10`

`retail-native-cdda-rd.kui`, for Roadsters alone: the reader it had, `1b8a1fb3dd39`, with `TOY_TRAP_PAGE=1`. **It fixes nothing,
and it is not known yet whether its page came.** On 26 December both versions were launched on it
([US and Europe](evidence/cdda-fire-pro-at-once/console-2026-12-26)). The owner: "Roadsters is still broken." The card holds no report from either run.  It puts a page in the place of the restart for answers 1 and 2: a jump to `AC000010` lands on
the page, and the CPU's two user breaks catch a jump into the start-up ROM. Answer 3 still reboots with no page, so that is an
answer too.

Under GAME CRASH, all numbers in hex:

| Row | What it holds |
|---|---|
| 1 | The event as the SDK kept it, the CPU's exception event, its interrupt event, the address of a bad access, disc requests so far plus 1 |
| 2 | Where it was (SPC), who called (PR), the stack pointer, the status before it (SSR), GBR |
| 3 to 5 | R0 to R14 |
| 6 | The reader's region: its address and first word; whether a disc call was under way; the address of the worker's stop routine and its first word (is the worker still there?) |
| 7 to 10 | The last four disc requests, the newest last: command, sector, count, address |
| 11 to 14 | Twenty words of the stack |

- Event `1E0` is a jump into the start-up ROM. `0E0` and `100` are bad addresses, `180` a bad instruction. From `200` up it is
  an interrupt, and its number names the device.
- If SPC lies in the program, the fault is the game's own code. Above `8CB76790` it is the pool, where the reader's worker is.

The linked reader's page was run on the PC against both programs' own handler code: seven ways in, all show it
([record](evidence/cdda-fire-pro-at-once/README.md)).

## Next

First, what the owner saw on the diagnostic reader: a page, or a restart without one.

- **A page:** its rows name the place. A reading at that place.
- **No page:** answer 3, or the traps did not work on the console. [The study](cdda-sound-memory-games-study.md) (its results
  table) set the next step for a reboot with no page: a diagnosis at max effort, and no further launch before it. The readings
  so far were not that.
