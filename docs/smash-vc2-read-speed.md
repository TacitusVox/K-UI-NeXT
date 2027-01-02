# Virtua Cop 2: faster disc reads (2 January 2027)

Mike, on K-UI `e253e01639cb`: the game's music works, but the time from the
loading screen to the memory card notice is long, and so is the time from there
to the title. Up to about 12 MB is read before the title (the game's common data
6.6 MB, the notice 1.0 MB, logo, title and demo 4.3 MB, program and libraries the
rest). Two things in the module's low disc reader made those reads slow. That
reader is the Standard reader for Windows CE of the earlier Smash Pack work; the
other Windows CE readers were cured of the first in October 2026, this one not.

## What was slow

1. **Sleeps.** An ordinary read (commands 16 and 17) is delivered up to 20 blocks
   in each EXEC and 20 in each CHECK. CHECK's word 3 was 4 while the read was under
   way. CE's disc driver then calls `Sleep(5)`, which lasts until the next tick of
   this kernel, 25 ms: a longer read got about 20 KB for each 25 to 50 ms.
2. **The card closed after every piece.** A file read into memory whose pages do not
   lie together is asked for as one request (command 38) and fetched in pieces, often
   one 4 KiB page each. For each piece the reader took the card, started a read
   (`CMD18`), read whole 2,048-byte sectors, stopped it (`CMD12`) and gave the card
   back. The game's buffers do not begin on a sector, so a 4 KiB piece cost 12 blocks
   instead of 8, and the sector between two pieces was read twice. A start costs about
   0.74 ms on Mike's card ([background call](background-call-spec.md)).

Which of the two weighs more depends on how CE laid the pages out. That was not
measured: no console run has counted the game's requests.

## What changed (`VC2_FAST_READS=1`, Virtua Cop 2 only)

- `KUI_NATIVE_CE_READ_EVENTS`: CHECK answers 1 in word 3 for an ordinary read under
  way and queues the drive's interrupt (SYSINTR 20) in CE's own list, as the
  reader already did at the end of a command 38 read. The driver waits for that
  interrupt instead of sleeping, so the next step follows at once. The steps keep their
  size, so interrupts are held off no longer than before.
- `KUI_NATIVE_GD_STREAM_KEEP`: one command 38 or 39 request keeps the card open and
  its read running from the first piece to the last. One cursor serves the whole
  request. A block in which one piece ends and the next begins is taken again from the
  reader's own copy. Between two pieces nothing is in flight and the request is
  pending, so neither the save helper, nor the music player, nor the return to
  the menu takes the card. Their checks were like that before.

The low reader had 28 bytes free. The track map and the fault page are compiled with
three settings that make them smaller, and one fault-page label went from
`PG WHY ADDR VAL` to `PG` (the four values stay). The reader's place, its region and its size
are the same as before.

The guarded stack is 352 bytes. The entry pushes nothing on it, its lowest word is the
guard, and the compiler's division takes 4 more. The deepest path by the call graph is
288 bytes (244 before), so 56 bytes stay free (100 before). The rule in
`tools/check_retail_stack.py`, 64 bytes spare in a room of 304, allows 240: the
reader was 4 bytes over it before and is 48 over it now. The start-up gate's indirect
call is left out of that walk. An overrun would be seen by the guard after the call.

`VC2_FAST_READS=0` gives the module before this change, byte for byte. Swirl and every
other reader are unchanged.

The return to the menu checks the card routine at `8c008100` against a reviewed copy. In
the new reader only its three callback addresses differ, so it has its own copy
(`smash_ce_return_raw_image_fast.h`), and the save helper file differs in those six bytes.

## Checked on the PC

- `make -f Makefile.vc2-late-tests vc2-late-host-tests` (the reader as it was) and
  `vc2-fast-read-tests` (the new one): the production C against a model of the card and its
  port. Same bytes for every request and piece, with split sectors, raw and cooked
  tracks, a file in several extents, CRC errors, cancels, a refused port, video
  memory and virtual buffers. A 64 KiB file in 17 pieces:

  | | Card reads started | Blocks on the wire |
  |---|---|---|
  | before | 17 (20 with the file in four extents) | 192 |
  | now | 1 (4) | 128 |

- `tests/test_vc2_read_events_linked.py` runs the finished machine code: the answer in word
  3, the interrupt queued once, and neither for a read that is done, a command 38 read or a
  caller without the MMU. The earlier reader fails it.

- `tests/run_vc2_music.sh` (40 games) and `tests/test_vc2_music_start.py` with the new module
  pass, and K-UI's preparation accepts the four files.
- Not covered: `tests/test_smash_ce_return_loader.py` and `test_smash_ce_return_raw_image.py` stop on
  the delivered module as they do on this one, so they say nothing about it. The build's own
  check of the reviewed routine against the reader and the return controller passes.

Estimated from these counts and the measured costs of a block and a start, a scattered
file takes a little over half of the time it took. This is not a console result.

## On the console

Open. The test is the time of the two waits, against the previous file in `4-BACK`.
