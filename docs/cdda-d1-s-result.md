<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Fix S: console result, and why Speed Devils stops at a race

Status: **diagnosis, 7 December 2026. Host only; nothing built.** Asked by
the owner after S's console run: "I want you to try to get to the bottom
of this". Read on the session model, not the strongest model. No
independent review.

Tags:
- [console]: the owner's report;
- [program]: the game's machine code, read statically;
- [code]: this repository;
- [record]: an earlier record;
- [inference]: a conclusion not read directly.

## The result

The owner, 7 December 2026 [console]: "We got to the main menu in both the
US and PAL version. Both failed after it started to load the level. The
only difference was, as soon as PAL got to the main menu, the screen did
the same issue where it was shifted 1/3 down and as soon as the level
started loading, the screen just completely went out. For the NTSC version
it just hung at the loading screen indefinitely."

- **The reader** was S, `8e900dc4b1a8` ([delivery](cdda-d1-s-delivery.md)).
  Its README asks for Background loading New and CD music On. The owner did
  not restate the settings or the Diagnostics first line.
- **S did what it was meant to.** Before S, both versions stopped after the
  Sofdec intro with code 1 ([D-1 record](cdda-d1-round.md)). Now they pass
  that mode change and reach the menu.
- **Both versions stop when a race begins to load, with no reader page.**
  - US: the loading screen stays.
  - PAL: the picture goes out.
- **PAL's menu shows a third low.** This is the 50 Hz picture on the
  owner's TV ([study](pal-50hz-on-tv.md)).
  *Corrected 25 December 2026:* the game itself switches to 50 Hz at its
  main menu. It is not a matter of the console alone
  ([study](cdda-speed-devils-music-study.md)).
  - The TV 60 Hz catalog has two entries, Giga Wing and Monaco [code].
    Speed Devils E is not in it.
  - Its program was not read for this.

## Answer

**A Speed Devils race does not fit in the game's pool beside the reader's
lease.**
- At a race start the game holds three blocks at once. Together they take
  98.4% of its SDK pool [program].
- What is left is smaller than the CD music reader's 284 KiB lease [code].
- So the race's largest request, 9 MiB, fails every time, in all three
  regions, whatever else the game holds.
- The game does not check the result. It goes on with memory it does not
  have.

| | US (T17702N) | E (T17702D 50) | J (T17702M) |
|---|---:|---:|---:|
| Pool [record] | 13,147,168 | 13,146,624 | 13,146,976 |
| Channel 0, held from boot | 419,872 | 419,872 | 419,872 |
| Race work area (mode 1 or 2) | 3,077,152 | 3,077,152 | 3,077,152 |
| Channel 1, the race's | 9,437,216 | 9,437,216 | 9,437,216 |
| Left for everything else | 212,928 | 212,384 | 212,736 |
| The lease with its headers [code] | 290,880 | 290,880 | 290,880 |
| **Short by** | **77,952** | **78,496** | **78,144** |

- **Headers.** Each block is counted with 32 bytes of header, as the lease
  note counts them. With no headers counted at all, US is still 77,792
  bytes short.
- **The pool** runs from the record's pool begin to `8D000000`.
- **The lease** sits at the pool's bottom. The D-1 fault page showed EXPECT
  `8C376400`, 0x20 above the US pool's `8C3763E0` [console, record].
- **All three programs** carry the same sizes in the same routines
  [program].

**With CD music Off, the race loads.** The owner, the same day [console]:
"It does work with CD Music off." This was the prediction. The owner did
not say which Background setting was used. Either way, no reader lease was
in the pool [inference; see the
[option 2 spec](cdda-speed-devils-ram-map.md)].

This is the case in [lease-starves-pool.md](lease-starves-pool.md), in a
new shape:
- The pool is 12.5 MiB, far above the note's 4 MiB hint.
- K-UI's quarter rule passes it.
- The game's demand does not grow gradually. It peaks all at once, at each
  race start.

## How a race asks for memory [program]

The addresses are the US program's (`1ST_READ.BIN` SHA-256
`622b44d86fec45d0855f427e4de68337d0f986997c466f5d997acaa7822371bd`, the
build the D-1 page matched).

- **Channels.** The game's own memory manager ("DC_MM") keeps a table of
  blocks at `8C14EF1C`, 16 bytes each: begin, cursor, size and bytes used.
  - It takes each block from the SDK pool (`8C0E1672`).
  - It hands out pieces of a block by moving the cursor, and clears each
    piece to zero.
- **Block sizes** (`8C01E0C0`):
  - channel 0: 419,840;
  - channel 1: 9,437,184;
  - channel 3: 1,253,376;
  - channels 4 to 7: 465,920 each;
  - channel 8: 266,240.
- **Channel 0** is taken at boot (`8C01DD8A`) and never given back. The
  only frees are of channel 1 (`8C020B22`) and channels 3 to 8 (from
  `8C07B066`).
- **The menu** takes channels 3 to 8 (from `8C07B4A6`) and gives them back
  when it ends.
- **A race start** (`8C020980`) does two things:
  1. **The mode change** (`8C01D8E0`) to mode 1 or 2. It gives back the
     menu's work area and takes the race's: 769,280 words, 3,077,120 bytes,
     cleared (`8C01DA80` → `8C08B474` → `8C01E4FA`).
  2. **Channel 1**, if it has no block (`8C01E4E8`): 9,437,184 bytes
     (`8C0209D2` → `8C01E0C0`).

  Channel 1 is given back when the race ends (`8C020B22`).
- **The work area for each mode:**

  | Mode | Bytes |
  |---|---:|
  | 1 and 2 | 3,077,120 |
  | 3 | 1,600,000 |
  | 5 and 7 | 800,000 |
  | 4 and 6 | none |

- **Mode 3** is chosen instead when script value 228 is not zero (read at
  `8C07B820`).
  - With mode 3's work area the lease would fit, with about 1.4 MB to
    spare.
  - What sets that value is in the game's scripts. It was not read.

**When the 9 MiB request fails:**
- **The SDK allocator returns 0.** The error print goes to `8C050B44`, an
  empty routine [program]. Its texts are "DC_MMmemory" and "Not enough
  allocated memory".
- **Channel 1 keeps begin 0, cursor 0 and its size.** So its pieces are
  addresses counting up from 0 (`8C01E260`–`8C01E2CE`):
  - the first piece is 0, and is not cleared;
  - each later piece is cleared with zeros at its address.
- **What follows** [inference]:
  - The race writes its data and those zeros into the console's low
    addresses: the boot ROM first, then, past about 6 MiB, the video and
    sound chips' registers.
  - A frozen loading screen fits this, and so does a picture that goes
    out.
  - Which happened first in each region is not known.

## The other things read, and why they are not the hang

- **The reader's SCI entries are lost at every later mode change**
  [program, code].
  - **What happens.**
    - The game's system start (`8C0F9410`) fills the vector slots VBR+0x1C8
      to +0x2C0 with its default handler, `8C0F98F8`.
    - That removes the reader's SCI entries at +0x25C and +0x260.
    - Nothing puts them back.
  - **Why it is not the hang.** The reader then keeps the SCI level at 0
    (`sdk_sci_level`, `src/loader/retail_async.c`), so there is no
    interrupt storm.
  - **What it costs the music.**
    - The music's card stream can no longer be taken over: it needs
      `armed` 0x10 (`src/loader/toy_cdda_aux_card.inc`).
    - From the menu on, the music falls back to the slower path.
    - [inference] The menu's music may be thin or broken.
    - **Corrected 8 December** ([5b result](cdda-speed-devils-5b-result.md#1-why-no-music)):
      there is no slower path. Once the route is lost, every take-over
      is refused and the music never starts. 5b's run had no music for
      this reason.
  - **A fix of its own** is possible later: put the entries back after
    such a fill.
- **The music at the mode change** [code]. The game's disc start (INIT and
  RESET) ends a standing play (`src/loader/toy_cdda_player.c`, the
  `MOVIE_COMPLETE` visit). No stale "playing" status is left behind.
- **The timer rule** [code, program]:
  - TMU2 is let go when its table is lost (`LOST_TABLE`);
  - the game uses neither TMU1 nor TMU2.
  - **Corrected 8 December** ([5b result](cdda-speed-devils-5b-result.md#the-timers-console-program-code)):
    TMU1 is the game's own counter, started at its first mode change.
    The timer rule bars it, and TMU2 too. That does not stop the music.
- **The card and the output** [code]:
  - the game's reads take the card first;
  - the output writes only its ring and its two channels, and checks them
    at every heartbeat.
- **The game's 1 MiB picture buffer** (`8C01DC40`) is taken and given back
  in the same routine [program]. It is not held at a race start.

## Not measured

- **The console.** No run but the owner's.
- **No pool watch.** The pool watch covers `TAIL32` only. Speed Devils'
  allocator is `DIRECT32`.
- **Which mode the owner's race was.** Mode 1 or 2 is an inference.
- **What else the game holds at a race start.** This sets how much room a
  smaller lease could have: at most 212,928 bytes in the US pool, minus
  those holdings.
- **Whether anything else fails** once the memory is right.
- **The menu's music.** Not reported.
- **No independent review.** This reading was done on the session model,
  not the strongest model.

## What can be done (the owner decides)

1. **Today: CD music Off for Speed Devils.**
   - No build.
   - One run (US, one race) checks the prediction.
2. **Put the lease outside the pool.** This is Home 1 of the
   [small-lease design](cdda-small-lease.md): the whole lease, unchanged,
   in RAM the game never writes.
   - A RAM map of Speed Devils in play, menu and races, decides whether
     284 KiB is there.
   - It needs its own diagnostic and a console run.
   - Design: strongest model, max effort. Build: high effort.
   - **Spec written the same day:
     [cdda-speed-devils-ram-map.md](cdda-speed-devils-ram-map.md).** It
     finds no RAM outside the pool. The one place left is inside channel
     1, which the game owns. The same RAM-map run measures the numbers for
     3 and 5 instead.
3. **Use a small lease in the pool.** This is Home 2 of the same design.
   - It can have at most 212,928 bytes with headers in the US pool, less
     whatever else the game holds then.
   - A `DIRECT32` pool watch would measure that. It is new code: a spec on
     the strongest model, then a build at high effort.
4. **K-UI refuses CD music On for these three programs, and shows the
   reason,** until 2 or 3 exists.
   - Spec and build at high effort.
5. **Not recommended: change the game's 9 MiB request.**
   - That would be a game patch.
   - How much of channel 1 a race uses is not known. The run in the
     [option 2 spec](cdda-speed-devils-ram-map.md) would measure it; with
     that, 5 becomes a candidate.

Ultracode stays off for all of these.

A separate fix: put the SCI entries back after a fill. That would bring the
music's card stream back after each mode change.
