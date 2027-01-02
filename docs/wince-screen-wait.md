# A Windows CE game that polls the screen (`KUI_CE_SCREEN_WAIT`)

A test switch, 0 by default, for the CD music readers built with the music by runs. **Console result: PASS in
Resident Evil 2** (US disc 1, 1 January 2027, reader `6cbe941db366`, one launch). It takes the place of `KUI_CE_SOFDEC_CLOCK`, which failed in
the same game. Measurements: `docs/evidence/wince-movie-freezes/emulator/`.

## The fault

Resident Evil 2 shows every picture through one function (US disc 1, program address 11E9C). It asks DirectDraw over and
over whether the last `Flip` is done, and then calls `Flip` without the wait flag:

    while(surface->GetFlipStatus(DDGFS_ISFLIPDONE)!=DD_OK) ;
    surface->Flip(NULL,0);

It asks 370,000 to 400,000 times a second and never sleeps there. This loop runs at priority 3. CRI's Sofdec player
decodes a movie's pictures in a thread of priority 7, which gets the processor only while nothing above it is ready:
here only while the loop waits for the drive. Once the decoder is a little behind, its queue and then the file's buffer
are full, so nothing more is read, so the decoder gets no time at all. The picture stands still and the sound plays what
is left.

Errors in transmission (one in 22 blocks on Mike's console) and the music reader's own work take a little time from the
decoder. That is enough to start it.

Championship Surfer and Tomb Raider Chronicles call `Flip` with the wait flag. Windows CE then puts the game's thread to
sleep until the screen is done, and the decoder runs. Of 932 different programs and libraries on 86 Windows CE discs,
the loop above stands only in Resident Evil 2's, once on each of its two European discs. So it does on its two US discs.

## The change

One entry in the table of changes in a game's own program (`include/kui/armada_ce_program_change.h`), by 28 bytes of its
code, whatever the title. Found and made as described in `docs/wince-sofdec-clock.md`. The card is never written.

| Instruction | As shipped | With the switch |
|---|---|---|
| The loop's jump back | `bf` to the first instruction | `nop` |
| The flags of `Flip` | `mov #0,r6` | `mov #1,r6` (`DDFLIP_WAIT`) |

`Flip` then waits for the same moment itself, asleep. The function returns 1 in any case, before and after.

## Checked

- Resident Evil 2's own program, movies and sound driver in Flycast, with card errors as the console counted them
  (`docs/evidence/wince-movie-freezes/emulator/real-films/`). As shipped the title movie and the intro stutter or stand
  still. Changed, the title movie and both intros play to the end: no picture stands longer than 67 ms, and the sound
  never runs dry. With about 2.5 times less processor speed than the console's, 101 ms at most.
- In play (the first street) and in the menus: 30 and 60 pictures a second, the same as without the change.
- On the four discs' real files (host harness, the stage's search and the controller's change): one place in each, those
  two instructions changed, no other byte, none refused.
- `make test-wince-program-change`.
- One independent read of the change, the search and the controller: no fault. While `Flip` sleeps it holds DirectDraw's
  lock, so another thread's DirectDraw call could wait up to one picture's time; no other thread that draws was seen.

## Not covered

- More than one console launch. The emulator does not reproduce the exact scene at which the console's picture stopped.
- Resident Evil 2 (Europe) beyond the change itself: not run in the emulator.
- CD music Off. That uses `ce-boot.kui`, which does not have this change, and the game halted there in November.
- The program's second loop that never sleeps (US 11BB38). It runs only from the save screen on, not in movies.
