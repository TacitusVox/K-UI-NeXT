<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Roadsters (Europe, US): the reboot after LOADING

26 December 2026. **The cause is found on the PC. The fix is [built](#the-fix-built), not run on a console yet.** The US disc is
T22901N (`F918AAE8`), the European one T22901D 50 (`702D56A6`). This page answers section 4 of
[the study](cdda-sound-memory-games-study.md#4-what-rebooted-roadsters). Checks and scripts:
[the record](evidence/cdda-roadsters-drawing-buffer/README.md).

## In short

- **The game and our reader use the same memory.** The game keeps its drawing lists in a buffer at a fixed address,
  `8CC00000`. The reader's memory runs past that point by 63,040 bytes (US) or 94,272 bytes (Europe). Neither knows of the
  other, so each writes over the other's data [program; PC run of both programs' own start-up].
- **That fits what the console did,** on every run: the quiet logos and the loading screen survive, the first busy screen
  resets the console, and no page can appear ([why](#what-gets-hit)).
- **The fix:** the drawing buffer starts just above the reader's memory and is that much smaller: 64 KiB in the US version,
  96 KiB in the European one, of 3,584 KiB. It is two numbers in each program, changed in memory before the game starts. The
  reader keeps its size. Star Gladiator 2, Plasma Sword and Speed Devils got room the same way and play.
- It has not run on a console yet.

## Where the two meet

| | US | Europe |
|---|---|---|
| The game's memory pool | `8CBC8620`-`8D000000` | `8CBD0020`-`8D000000` |
| The reader's memory, 290,816 bytes at the pool's bottom | `8CBC8640`-`8CC0F640` | `8CBD0040`-`8CC17040` |
| The drawing buffer, 3,670,016 bytes | `8CC00000`-`8CF80000` | the same |
| **Shared by both** | **63,040 bytes** | **94,272 bytes** |
| The word that holds the address | `8C08FA10` | `8C094D68` |
| The word that holds the size, `000E0000`, counted in fours | `8C015C0C` | `8C015DCC` |

- The game hands both numbers to its graphics library once, at start-up (US `8C015B20`, Europe `8C015CE0`). Nothing else reads
  either word [program].
- **Without our reader this works.** The pool hands out memory from its top down, so its bottom stays free for the buffer.
- **K-UI cannot see it.** It asks whether the pool is large enough, and it is. No request ever fails. This is a second way for
  a reader's memory to break a game, beside a pool that runs out ([the note](lease-starves-pool.md)).

## What gets hit

The buffer has two halves, one for each second frame. Each half begins with the frame's solid shapes, so every second frame
starts to draw in the reader's memory. A corner point takes 32 bytes.

| Reached after, in bytes (points) | US | Europe |
|---|---:|---:|
| Disc data read ahead for the game | 0 | 0 |
| The state of the card stream, with its addresses | 24,544 (767) | 55,776 (1,743) |
| The place where the card's data arrive | 30,272 | 61,504 |
| The end of the reader's memory | 63,040 | 94,272 |

- **Quiet screens** put 576 bytes there at most [PC run]. They spoil disc data, and disc data spoil them.
- **A busy screen** reaches the state of the card stream. The reader then follows addresses that are really corner points and
  colours. In the PC check its routine for the next block stops on an odd address in 22 (US) and 24 (Europe) of 40 placements
  of the game's own drawing data, and the routine that stops the stream in 24 of 40.
- **No page can come.** The reader's disc service runs with faults blocked [code: `src/loader/retail_resident.S`]. A fault then
  makes the CPU reset itself, so the crash page never gets its turn. That is what the diagnostic reader showed: both versions
  rebooted with no page [console, 26 December].

**The slow US logos** fit too. When a drawing list arrives spoiled, the graphics library waits for an end that never comes. In the
PC run that gives about 4 frames a second instead of 21 to 24. The owner saw about 5. Why the European logos were not slow is
not known.

## The fix, built

Reader `e3ad7bb55cfe`, for these two discs alone, and K-UI `8e4523f98fcf`, which takes it. The reader is the diagnostic one below
with more numbers in each row (`TOY_ROADSTERS_ROOM=1`), so its crash page is still there. The ZIP, the checks and what to
look for: [the record](evidence/cdda-roadsters-drawing-buffer/README.md#the-fix-built).

| | US | Europe |
|---|---|---|
| Start | `0CC00000` to `0CC10000` | `0CC00000` to `0CC18000` |
| Size, in fours | `000E0000` to `000DC000` | `000E0000` to `000DA000` |
| The buffer gets smaller by | 64 KiB (1.8%) | 96 KiB (2.7%) |
| Free above the reader's memory | 2,496 bytes | 4,032 bytes |

- **Where:** both programs already have a row of number changes that the reader makes before the game starts
  (`include/kui/game_memory_fit_catalog.inc`). The row gets three more halfwords (US) or four (Europe).
- **On the PC,** with these numbers alone, both programs run through the same screens, lists and frames as before, and nothing
  writes into the reader's memory any more. With all of the finished reader's numbers, the sound routine's among them, nothing
  does either.
- The buffer's end stays at `8CF80000`, so the rest of the pool is as it was.
- **The risk:** a scene that fills the whole buffer. Each frame keeps room for about 56,000 points. How many the game's busiest
  scene draws is not measured. The cut in Star Gladiator 2's list was larger, 4.8%.
- **Not chosen: less memory for the reader.** The European version would need 192,512 bytes. No reader has that size, and it
  would hold 20 sectors read ahead instead of 62.
- **The run:** one launch for each version. No control: only these two programs change. The other 44 CD music readers rebuild to
  their bytes, and K-UI gives every other disc the file it had [PC].

## What this page said before

- That an ordinary crash was the likeliest: one that the game's own SDK turns into a restart (`8C0B854C` jumps to `AC000010`).
  That path exists [program], and the diagnostic reader puts a page there. None came. So it is no longer the likeliest, unless
  the page does not work on a console; it has only been seen on the PC.
- Still true: the game does not quit by itself (a page would show), and the reader does not take the game's clock.

## The diagnostic reader `1f7932f2ca10`

`retail-native-cdda-rd.kui`, for Roadsters alone, until the fix took its place: the reader it had, `1b8a1fb3dd39`, with
`TOY_TRAP_PAGE=1`. It fixes nothing. A
jump to `AC000010` lands on its page, and the CPU's two user breaks catch a jump into the start-up ROM. Both versions rebooted on
it with no page on 26 December ([reports](evidence/cdda-fire-pro-at-once/console-2026-12-26)).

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

## CD music Off, 26 December 2026

Roadsters (Europe), CD music Off and Background loading Off, on the Standard reader `9209cc9e1e42`: GD REQUEST REJECTED, command
`11`, reject `7`, PR `8C0BBECA`. That is the game's first sound file, read straight into sound memory [inference: the page does not
print the address]. Every reader but the ones made for these games refuses that read, so there is no way to play Roadsters without
CD music today. It says nothing about the reboot, and it should not have been asked for:
[the study](cdda-sound-memory-games-study.md) (2.1) had said so.

## Not established

- That the fix works on a console, or that nothing else is wrong behind this fault.
- How many points the main menu draws. Its data file is not on hand, so the PC run ends at the first screens.
- Which damaged address reset the console.
- Why only the US logos were slow.
- That the crash page works on a console.
