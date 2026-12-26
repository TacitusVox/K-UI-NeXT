<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Star Gladiator 2 and Plasma Sword: the logo runs out of memory (diagnosis)

26 December 2026. Host reads of Plasma Sword (US) `1ST_READ.BIN` (`0B9BD71C`) and its `CAP_LOGO.BIN` (`CE45B03B`), which
the owner sent, and later the same day its seven model files. The fix **worked on the console** the same day
([result](#console-result-26-december-2026)).
Tags: [program] the game's code; [host] a computation; [console]; [inference].

## The cause, as far as it is read

- **Where it stands** [console, program]. The report of slot 40 has the drawing code walking a tree of model parts
  (`8C8D01AC`, under `8C8D0278`), called by the logo's program for one of its eight objects (`8C0210DE`).
- **The logo waits for nothing** [program]. Its eleven steps count frames. It does not wait for the disc or the tune. So the
  drawing itself does not come back.
- **The seventh model comes last** [program]. `CAPLOGO06.NJ` (376 bytes) is first drawn in step 9, 15 frames into the
  logo's last second. The owner: "It freezes right at the end of the Capcom logo screen."
- **It is also the last to get memory** [program]. Step 0 loads all seven files whole into the pool (`8C8CFD84`), then copies
  the texture list and the model out of each into new blocks (`8C8CFE00`). All are held together. If a copy gets no block, the function
  gives 0. The logo does not check. It hands 0 to the drawing code, which does not check either and walks whatever is at
  address 0. That this walk never ends is an [inference].
- **The room is short by 224 and 256 bytes** [host: `room.py` on the owner's files, `room-exact.txt`]. The logo holds 19
  blocks together: seven whole files, 147,904 bytes, and 12 parts, 141,568 bytes. Two of the files have no texture list.
  The need is 289,472 bytes.

| Disc | Room | Left after the logo | On the console |
|---|---:|---:|---|
| Trial | 289,504 | +32 | played, on the older file of reader M, same room |
| Star Gladiator 2 (J) | 289,248 | -224 | froze |
| Plasma Sword (US) | 289,216 | -256 | froze |
| Plasma Sword (Europe) | 284,384 | -5,088 | froze |

- The last block is `CAPLOGO06.NJ`'s model, 352 bytes. Both shortages are smaller than that, so on J and US this one part
  is refused and every other fits [host]. That is the model drawn last.
- This counts no other small block as held. With the game's 48-byte block the trial would be 64 bytes short, and it played,
  so that block is not held then [inference]. The other three discs' logo files have the same sizes together [count]; only
  the US files were read.
- **Why the disc works without K-UI** [program, inference]. There the pool runs on below the drawing lists into the end of the
  program's own code. A request that does not fit beside the lists is taken from there. Design M ends the pool above the
  program, so the same request is refused. "4,032 bytes more than with no reader" was true beside the lists, but it was not
  the game's real limit.

**What was missed.** The study counted the seven files once, 141,304 bytes. The logo holds them about twice, 289,472 bytes.

**Not explained:** why the freeze rows found no main program with interrupts open, and the slow start.

## Fix, built as reader M `38a776620a43`

- Cut the translucent list by two more steps of 4 KiB: `0x165000` to `0x163000`. That gives 32,768 bytes more. At least
  27,584 bytes are left in the logo on all four discs, enough for the game's two 8 KB blocks too [host]. The list is then 5.3%
  smaller than the disc's, instead of 4.8%.
- It changes one halfword in each of the four `kui_memory_fit_*` rows, so it makes a new reader M. K-UI names that file by
  build, size and CRC, so K-UI changes with it. No other reader's rows change.
- Built on 26 December with K-UI `91586fca9239`: [the build and its checks](evidence/cdda-sg2-room-build/README.md).
- Console: one launch each of Star Gladiator 2 (J) and Plasma Sword (US), to the title and into a fight.

## Console result, 26 December 2026

K-UI `91586fca9239`, reader M `38a776620a43`, Background loading New (X), CD music On, Virtual VMU Off; one launch each. The
owner: **"The Star Gladiator fix worked."** All three discs that froze at the logo saved a report
([files](evidence/cdda-sg2-room-build/console-2026-12-26/)):

| Disc | Music taken | Plays asked | Rings run dry | Lost reads | K-UI's preparation |
|---|---:|---:|---:|---:|---:|
| Plasma Sword (Europe) | 140 s | 4 | 0 | 0 | 20.8 s |
| Plasma Sword (US) | 137 s | 3 | 0 | 0 | 20.7 s |
| Star Gladiator 2 (J) | 85 s | 2 | 0 | 0 | 20.8 s |

- The music's tracks and lengths put all three past the logo [console: the reports]. How far each was played was not said, so
  the smaller drawing list is not shown for every scene.
- Rows A and B are equal in all three, as they were at the freeze. So equal rows alone do not show a freeze.
- Not run: the trial on this reader; Background loading Off; CD music Off; a repeat launch.
- The slow start is as before (20.5 to 21.1 s on the old reader).

Rerun: `python3 -I docs/evidence/cdda-sg2-logo-memory/room.py [folder with the .NJ files]`.
