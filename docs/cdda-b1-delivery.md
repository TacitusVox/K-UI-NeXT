<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music in six refused games: the build and its ZIP (round B1)

Written 24 December 2026 (CST). The build of [cdda-b1-build-spec.md](cdda-b1-build-spec.md), which the owner approved
the same day. Host work only: nothing here has run on a console.

Tags: [code]; [count] a host run; [console]; [record] an earlier document; [inference]; [estimate].

## In short

- **Six discs that K-UI refused with CD music On** now have a reader: Tokyo Xtreme Racer (US), Shutokou Battle (J),
  Tokyo Highway Challenge (E), TrickStyle (US and E), Fire Pro Wrestling D (J).
- **How:** the reader's memory goes to a fixed place in each game that the owner's RAM maps of 19 December showed
  unused. It is taken when the game starts its hardware.
- **Why they were refused:** the three racers have a memory pool too small for the reader (448 KiB). TrickStyle and
  Fire Pro never start such a pool, so K-UI says "SDK not recognized" for them [count].
- **What changes on the card:** K-UI, and one new reader file that only these six use. Every other game keeps its
  reader file and its route [count].
- **Odds:** about 0.7 that the form works at its first run [estimate]. No reader of this kind has used a fixed place.

## The files

| File | Build | Size | Payload CRC-32 |
|---|---|---:|---|
| `KUI/boot.kui`, `KUI/runtime.kui` | K-UI `24bbf42dda98` | 4,040,824 | `3AF35607` |
| `KUI/apps/games/retail-native-cdda-b1.kui` | reader `9b45e89e94cc` | 375,692 | `75B6A64F` |

The K-UI replaces `9697e21d4a05`, which the ZIP also carries to go back to. SHA-256s are in the
[inventory](evidence/cdda-b1-delivery/package-INVENTORY.json).

## The source

Each source commit changes one behavior. Two switches, both off unless set: `TOY_B1_ARENA=1` in the reader's recipe and
`GUI_B1_ARENA` in `Makefile.dc` (on there; 0 withdraws the round).

| Commit | What it changes |
|---|---|
| `4def9fa8` | Reader: a second table of fixed places, six rows. The old table is untouched |
| `65183455` | Reader: it runs only those six programs. Any other stops on `B1 READER WITHOUT ITS RECORD` |
| `8bdc3d23` | Reader: a launch from the table may bring a stack the game moved (TrickStyle) |
| `8113004c` | K-UI: its launch check asks the new table first |
| `fda80770` | K-UI: the exit rules for a program of the table (Fire Pro Wrestling D needs it) |
| `d1615790` | K-UI: the six discs go to the new reader file, known by build, size and CRC-32 |
| `77302c6c` | Test only: the launcher's pin of the start-up stage |
| `5198a20b` | The reader-inputs hash, now `75c9ed3b…`, after every accepted reader was shown to rebuild to its bytes |

The K-UI was built from `24bbf42dda98`, the merge of this branch into the build's branch. The reader rebuilt from that
merge is the same file.

## Host checks

The numbers are section 5 of the spec. Results, one file each: [evidence](evidence/cdda-b1-build/README.md).

| # | Check | Result |
|---|---|---|
| 1 | Accepted readers rebuild to their bytes | Pass: 12 with runs, 15 delivered before runs, 24 Windows CE. **Two were left out,** the everyday New reader `8ba142e721b5` and Deep Fighter's `f6419bb24044`. They were rebuilt later the same day, on [Yamazaki's build](cdda-yamazaki-delivery.md): the same bytes |
| 2 | The new reader against the standard one | Pass: only the start-up stage differs. Every resident part is the same |
| 3 | The switches | Pass: 45 stage objects have it, 75 other objects do not change |
| 4 | The table on the six real programs | Pass, 307 checks. The House of the Dead 2's program is not in the corpus; no row has its identity |
| 5 | The launch record, built by K-UI and replayed by the reader's own code | Pass on all six |
| 6 | The stack window | Pass, with [a substitute](evidence/cdda-b1-build/game_stack_sci3.py) for one linked part whose addresses are the old card driver's |
| 7 | The record builder in 17 rule states, switch off and on | Pass. The long script around it was not run to its end |
| 8 | All 426 programs, before and after | Pass: the six move from refused to ready. No other answer changes |
| 9 | K-UI's launch path, with authored programs | Pass: all six take the file. A missing or wrong file is refused with its text |
| 10 | VGA, and the stage's stack | VGA passes. **The deepest stack use is not proved:** the repository's tool for it refuses the standard reader too |
| 11 | The K-UI | Pass: every line contained, `boot.kui` = `runtime.kui`, launch and witness tests |

Two more, because the owner may still run the two other ZIPs of 24 December on this K-UI: it admits Deep Fighter's
reader `f6419bb24044` with the everyday reader's answers, and Looney Tunes still takes its reader `5708ddc599b8`.

## The independent read

By a second reader, on `77302c6c`, before the K-UI was built. **Nothing blocks.** It checked the six rows against the
six programs, followed the path from the reader's entry to the lease, and compared the resident parts itself. It made no
build of its own: the readers' rebuilds and the 426 programs are the builder's results, which it read. The Windows CE
rebuild and checks 10 and 11 were not finished then.

- Two things to do first, both done: merge this branch before building the K-UI (Deep Fighter's recipe was missing),
  and name the reader file, size, build and CRC in the README.
- Gaps it named, still open: three of the new test scripts are run by hand and not by `make` (`test_native_b1_arena.py`,
  `test_native_b1_arena_route.py`, `test_games_native_b1_route.py`), and no linked run goes from the hooked call to the
  finished lease in one piece. The first console run is the real test of that.

## The console round

Section 6 of the [spec](cdda-b1-build-spec.md#6-the-console-round), with these points for the owner in the README:

- One launch per game, in this order: Tokyo Xtreme Racer (US), TrickStyle (US), Fire Pro Wrestling D, Shutokou Battle,
  Tokyo Highway Challenge, TrickStyle (E).
- If the first two fail in the same way, stop. If one of them fails alone, leave out its other versions.
- **No control.** The change reaches six named discs, and the host checks cover the rest. That is the owner's rule of
  13 December.
- Do not press A+B+X+Y+Start in Fire Pro Wrestling D.
- **Bring back:** `launch-timing.txt` first, `STREAM.TXT`, the page 2/2 photos, one line per game.

The table that reads each result is in the spec, section 6.

## Delivery

- **ZIP:** `KUI-CD-Music-Six-Games-24DEC2026-1859-CST-24bbf42dda98.zip`, 12,104,642 bytes, SHA-256
  `98c4b550fe705bc000e77478ad9520734274654c696a77b3dd71b74313b09a2c`. The archive is not in the repository; its
  README, inventory and hashes are [here](evidence/cdda-b1-delivery/).
- **Inside:** `1-NEW/` with the K-UI and the reader, `2-BACK/` with K-UI `9697e21d4a05`.
- **Status:** sent to the owner on 24 December 2026. Not run yet.

## Not established

- Anything on a console.
- Whether a part of these games that the map session did not reach uses the reader's place.
- What a write into that place looks like. It may show a page, or hang with none.

## Next

| Result | Next step |
|---|---|
| It works | RAM maps for the [seven games of round B2](cdda-b2-seven-games-study.md) and [Virtual-On](cdda-virtual-on-study.md) (J), then one build for all of them |
| It fails in all six the same way | One diagnosis, high effort. Rounds B2 and Virtual-On wait for it |
| One game alone fails | A smaller lease or another place for that game (spec, section 7) |
