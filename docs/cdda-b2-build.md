<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music for Reel Fishing Wild, South Park Rally (US) and Virtual-On

26 December 2026. **Console-run on 27 December: three of the four play, South Park Rally stops at its start
([result](#console-result-27-december-2026)).** K-UI `34d0631a92ed`, reader file
`retail-native-cdda-b2.kui`, build `ff76b427d4c2`. The studies behind it: [the B2 games](cdda-b2-seven-games-study.md),
[Virtual-On](cdda-virtual-on-study.md) and [the memory maps](cdda-b2-map-round.md). Checks and files:
[the record](evidence/cdda-b2-build/README.md).

## In short

- **What was wrong:** the CD music reader needs 284 KiB of memory beside the game. It normally asks the game's own memory manager
  for it. In these four K-UI finds no such manager, or too small a one, so it refused the discs.
- **What is new:** the reader gets a fixed place that the owner's memory map showed unused. Six discs already play this way on
  the console ([round B1](cdda-b1-build-spec.md)); this is the same reader with four more rows in its list of places.
- **K-UI had to learn three more things** about these programs before it could launch them ([below](#what-k-ui-learned)).
- No other disc changes.

| Disc | Program, CRC-32 | The reader's place | What the map says |
|---|---|---|---|
| Reel Fishing Wild (US) | T44303N V1.001, `E83BBCDA` | `8CF99000`-`8CFE0000`, the top of the game's memory | 512 KiB unused there. **228 KiB of it lie below the reader** as room for the game |
| South Park Rally (US) | T-8116N V1.001, `0DE05EEF` | the same | 896 KiB unused there, and 5,760 KiB further down |
| Virtual-On (US) | T13004N V1.000, `C1D17DBD` | `8C1D9000`-`8C220000`, a gap behind the program | [Unused](cdda-b1-map-round.md) |
| Virtual-On (Japan) | HDR-0040 V1.012, `BB79F8CE` | `8CF77000`-`8CFBE000`, the end of the buffer for 3D points | 512 KiB unused, in a few matches and different modes |

## What K-UI learned

Each piece names one program by size and SHA-256. K-UI asks for it only when that disc starts with CD music On.

1. **Reel Fishing Wild's controllers (layout rule D14).** The game starts its controllers with the same steps as other games, in
   an order K-UI did not know.
2. **South Park Rally's controllers (layout rule D20).** This game takes the two controller buffers from its own memory at start-up,
   so no address stands in the program. Rule D20 lists the two addresses, `8C19D6C0` and `8C1A9700`, and checks in the code that
   each goes to its own cell and from there to the controller library. **The addresses come from a PC model of the game's
   start-up,** not from a console. If they are wrong, the reader compares, finds the difference and shows a page. It does not go
   on ([check](evidence/cdda-b2-build/results/bind-rally.txt)).
3. **South Park Rally's way out.** The program names the console's return-to-BIOS address in one place too many. That place is the
   first routine the game calls. It only leaves the game when the stack lies too high, and it never does [program, by an
   independent read too]. K-UI passes by this one place.
4. **Virtual-On (US)'s way out.** A few bytes of a table look like a jump into code that the reader changes. K-UI proves that they
   are data: the instruction that seems to read them is itself half of an address in an earlier table. It is a second form of the
   proof that MagForce Racing (US) has.

- Rules D14 and D20 leave no stored launch record. **Reel Fishing Wild and South Park Rally run the full check at every launch,** so
  their second launch is not faster. Virtual-On's records are stored, as Fire Pro Wrestling D's is.
- The switch for all of it is `GUI_B2_ARENA` in K-UI and `TOY_B2_ARENA` in the reader. `GUI_B2_ARENA=0` withdraws the four discs.
  The two studies had asked for one switch more; the proof for Virtual-On (US) has none of its own.

## Where it can fail

- **A map shows one session.** If a game later needs the memory where the reader lives, both write there. That gives garbled
  pictures, wrong data or a hang, **with no page.**
- **Reel Fishing Wild is the closest.** Its memory fills from below, and the session of the map used all but the last 512 KiB. A
  larger or later scene could reach the reader. **The answer is known and not built:** tell the game that its memory ends lower
  (one constant, at `8C016D70`), so that a request that does not fit fails instead of taking the reader's memory
  ([the study, section 6](cdda-b2-seven-games-study.md)).
- **Virtual-On (Japan):** a frame that fills the whole buffer for 3D points would reach the reader. The busiest one was not measured.
- **Virtual-On (US):** its extra program files on the disc were never read. One of them could use the gap.
- **Three of the four places lie above the start-up program's memory.** No reader has run there yet. On the PC nothing of ours
  reaches them ([checks](evidence/cdda-b2-build/README.md#checks)).

## Reading the result

| What the owner sees | What it means | Next |
|---|---|---|
| Music, play, REPORT SAVED | The place holds | Accept the disc |
| K-UI refuses it | One of the three pieces, or the file | K-UI's text and `launch-timing.txt` say which |
| It plays without music | The reader could not serve the sound driver | The report names the reason |
| South Park Rally: a page right at the start | The two controller addresses are not the model's | The page's numbers |
| Error 11 | The start-up ran a second time | Which buttons were pressed |
| Garbled picture, or a hang with no page | The game reached the reader's memory | Reel Fishing Wild: the lower end above. Virtual-On (Japan): a smaller reader, which needs its own design. Virtual-On (US): another place |

## Roadsters' reader without the crash page

`e4f2d9876aca` takes the place of `e3ad7bb55cfe` in `retail-native-cdda-rd.kui`. The only difference is the page: it caught the
reader's own restart after a report ([the result](cdda-roadsters-reboot.md#result-26-december-2026)). The game's part is unchanged, and the
parts that stay in memory are byte for byte those of `1b8a1fb3dd39`, the reader of the same family without the page, which has
played Hydro Thunder and Centipede.

## Console result, 27 December 2026

The owner, on K-UI `34d0631a92ed`: "South park Rally screwed up, oddly. All the others you wanted me to test worked fine."

| Disc | Result | Saved report |
|---|---|---|
| Reel Fishing Wild (US) | **Accepted** | complete; the music buffer never ran dry |
| Virtual-On (US) | **Accepted** | the same |
| Virtual-On (Japan) | **Accepted** | the same |
| Roadsters without the crash page, `e4f2d9876aca` | **Accepted** on the owner's word | none in the file |
| South Park Rally (US) | **A page at the first controller transfer** | none |

South Park Rally's page: code 5, address `8C012124`, value `AC012128`, result `FFFFFFFD`. The game itself changes one pointer of its
controller library when it starts, and the reader still expected the old one. The two buffer addresses of rule D20 were right: that
check comes first, and it passed. **The fix is built, in a new reader file: [the lock](cdda-south-park-lock.md).** Reader
`ff76b427d4c2` keeps its bytes for the three others.

## Not established

- What memory the four games use beyond the mapped sessions.
- **The other 426 programs were not run through the new K-UI:** they are not on the machine that builds. That nothing else can take a
  new piece rests on the code: each one asks for one size and SHA-256. The programs at hand keep their answers.
