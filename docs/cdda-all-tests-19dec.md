# CD music: every pending test in one archive

Delivered 19 December 2026, 18:42 CST:
`KUI-CD-Music-All-Tests-19DEC2026-1842-CST-cc6766ddcea1.zip`
(6,441,866 bytes, SHA-256
`104ca6e1b989583b8a04820514c50121363055037e55d623313421ee86121f17`;
[evidence](evidence/cdda-all-tests-19dec/README.md)). Host checks only;
nothing in it has run on a console.

## Why one archive

The owner, 19 December: run B's files were on the card but not yet run,
and they asked for every pending test in one ZIP. They also reported that
the trimmed SCI2 driver (the SCI2 driver optimization thread, branch
`claude/project-thread-inrmqp`) works, and that its 5 s artwork-save wait
must stay. That line was not in K-UI `6cb08771e479`, so it was merged
(`cc6766dd`) before the K-UI build.

## What it is

| Path | Build | Payload CRC | Status |
|---|---|---|---|
| `KUI/boot.kui`, `KUI/runtime.kui` | `cc6766ddcea1`, 4,038,816 bytes each | `249766F7` | changed: the K-UI |
| `KUI/apps/games/retail-native-cdda-m.kui` | `914a28b493c2` | `53B8770E` | added: design M |
| `KUI/apps/games/retail-native-cdda-v.kui` | `639839a7adba` | `7584908E` | replaced: V′ replaces V `eefb4ae97ab7` |
| `KUI/apps/games/retail-native-standalone.kui` | `51494846b661` | `1ECE2350` | test-only: the B1 map build, as in the B1 map round's ZIP |
| `KUI/SURVEY/STREAM.TXT` | ID `4890D0F2FBCE5C8C03156B2EC464D4CB`, 100 slots | | a new blank report file |

Retained: the standard reader `78b9fec622e6`, the kit files C, D, F, G,
H, I, J and L (bound unchanged), the Expendable and CART readers, the
combined module, and every other file. The owner keeps their own K-UI
and standalone backups; no CONTROL copy.

K-UI `cc6766ddcea1` = K-UI `3b9385f0698b` + design M's N1 (`7ad39aa8`) +
Looney Tunes round A + Viva V′ (`b00a8895`) + the SCI2 cleanup line
through `6df45621` (`cc6766dd`).

## Host checks

- Against K-UI `6cb08771e479` built with the same ID, only the four SCI2
  objects differ (debug sections stripped). Every game route object is
  identical, so the ltv-build route, trial and reader checks carry over.
- The SCI2 source equals the SCI2 thread's at `6df45621`. The reader
  inputs record is unchanged (`84dc63cc…`).
- `--verify-gui`: 1556 checks. SCI2 GUI link test: PASS.
  `check_gui_lines.py`: every line contained.
- The B1 admission harness gives the same answers with `cc6766dd` as
  with `3b9385f0698b` and as the B1 round's record: the map build is
  admitted on the standalone route, 128 map slots.
- The independent reads of design M and of Looney Tunes A + Viva V′:
  ready to package.

## The runs

- **Part A, CD music On, New (X), Virtual VMU Off, RAM patches Off:**
  Star Gladiator 2 trial (J) `780DCABA`, Star Gladiator 2 (J)
  `3235BBF6`, Plasma Sword (U) `0B9BD71C` on M; Looney Tunes Space Race
  (EU) `BDDED551` on the standard reader; Viva Rock Vegas (PAL)
  `148A42B9` on V′. The optional Looney Tunes CD music Off reference
  launch is left out: with the map build on the card it would run the
  map build.
- **Part B, CD music Off:** the B1 map round's 9 needed and 4 optional
  discs, as in [cdda-b1-map-round.md](cdda-b1-map-round.md). The owner
  restores their own standalone backup afterwards (the card's reader
  was `5032d31d211d`, not the B1 ZIP's CONTROL copy).
- **No control** [design]: each Part A game takes its own reader or row;
  Part B changes only the standalone file.

## Not established

- Anything on a console.
- The SCI2 host unit tests were not rerun here.

## Console, Part A, 19 December 2026 [console]

K-UI `cc6766ddcea1` (the Diagnostics log and every launch-timing record
name it). Files: [console-2026-12-19/](evidence/cdda-all-tests-19dec/console-2026-12-19/).
Part B: first runs on 19 December, recorded in
[cdda-b1-map-round.md](cdda-b1-map-round.md#console-part-1-19-december-2026).

| Run | Reader in the records | Owner | Records |
|---|---|---|---|
| A1 Star Gladiator 2 trial `780DCABA` | M `914a28b493c2` | works | report saved (slot 001); 21.7 s preparation |
| A2 Star Gladiator 2 J `3235BBF6` | M `914a28b493c2` | about 5 minutes on the health screen, then the next screen froze | launch slot 002, no report; 21.4 s preparation |
| A3 Plasma Sword U `0B9BD71C` | M, refused before start | did not boot | twice: "CD music reader map exceeds 160 slots: 66 tracks + 134 data pieces need 200. A fresh copy may reduce fragmentation." Track 3 is in 132 pieces on the card<br>*Corrected 25 December 2026:* 200 counts the data files alone. With the music files this copy needs at least 263 slots ([study](cdda-nine-mb-programs-study.md)). |
| A4 Looney Tunes Space Race EU `BDDED551` | standard `78b9fec622e6` | froze right after the bootstrap armed the maple worker | launched twice (slots 000, 003), the direct start's `SPACERACE.BIN` with IP CRC `E52F29A4`; no report |
| A5 Viva Rock Vegas PAL `148A42B9` | V′ `639839a7adba` | works: a race with music; "pretty decent input lag" and "something less than 30fps" | report saved (slot 004) with the music counters running |

- **Plasma Sword** is a card layout refusal, not a reader result: its
  1 GB data track is split into 132 pieces. A fresh copy of the folder
  should fit; M was not run on it.
  *Corrected 25 December 2026:* track 3 is 33.6 MB, not 1 GB. One file has
  to be copied again, not the folder
  ([study](cdda-nine-mb-programs-study.md)).
- **Star Gladiator 2 J** and **Looney Tunes** stopped with no page.
  Their causes are not shown by these files [not established].
- **Viva**, the owner, 19 December: it worked, with noticeable input
  lag and a frame rate below 30. There is no reference run without a
  reader (Background Off died in the menus before V′), so whether the
  prototype itself runs this way is not established. Not diagnosed.
- **Accepted, 19 December 2026:** the owner, "Accept Viva reader":
  reader V′ `639839a7adba` for Viva Rock Vegas (PAL) with K-UI
  `cc6766ddcea1`. Design M and Looney Tunes round A are not accepted.

## Console, after Part A, 19 December 2026 (CST)

The owner, after re-copying Plasma Sword: "Still can't get Plasma Sword
to boot. Star gladiator 2 demo and regular now only boot with the
background reader off." Both Star Gladiator 2 discs then stopped on a
page from the standard native reader `F8807CB16561`. Pages transcribed
in [sg2-pages-19dec.txt](evidence/cdda-all-tests-19dec/console-2026-12-19/sg2-pages-19dec.txt);
the owner's launch-timing.txt (56 records; the first 33 are the earlier
file) and a diagnostics.txt saved after the Plasma Sword attempts are
in [late/](evidence/cdda-all-tests-19dec/console-2026-12-19/late/).
Every record names K-UI `cc6766ddcea1`: the Looney Tunes fix K-UI
`8132389774cc` was not yet on the card.

| Record | Disc | Route in the record | Result |
|---|---|---|---|
| 53 | Star Gladiator 2 (J) T1204M | Background New, the combined module (CRC `7874CE5D`); CD music Off | refused in preparation; the text is not in the saved log |
| 54 | Star Gladiator 2 (J) T1204M | Standard, `retail-physical.kui` `5032d31d211d` | started; later IMAGE READ FAILED, last command 0x11 (DMA read), caller `8C8D186A` |
| 55 | Star Gladiator 2 trial (J) 6107181 | Background New, combined module; CD music Off | refused in preparation; text not logged |
| 56 | Star Gladiator 2 trial (J) 6107181 | Standard, `5032d31d211d` | started; later IMAGE READ FAILED, last command 0x10 (PIO read), caller `8C8D1A6A` |
| 48, 50 | Plasma Sword (U) T1207N | Background New, combined module | refused: "Background map exceeds 64 slots: 66 tracks + 134 data pieces need 200. Use a reader with more map slots." |
| 49 | Plasma Sword (U) T1207N | CD music reader M (CD music On) | refused: "CD music reader map exceeds 160 slots: 66 tracks + 134 data pieces need 200."<br>*Corrected 25 December 2026:* at least 263 slots are needed; 200 leaves out the music files ([study](cdda-nine-mb-programs-study.md)). |

- **Star Gladiator 2 with Background New** [records]: these runs had CD
  music Off, so K-UI chose the combined module, not reader M. On 19
  December the trial worked on M with CD music On (A1). So these
  refusals are a different route, not a regression of A1 [inference].
  The combined module's refusal text was not saved.
- **The image read failure** [code]: on the Standard route the game was
  running and stepping a disc read (function 2), and the reader's read
  of the disc image from the card failed (`KUI_GD_ERROR_IO`). Nothing
  was refused for its parameters (the REJECT field is 0). The page's
  `F8807CB16561` is the child the physical collection `5032d31d211d`
  selected. Why the card read failed is not shown [not established].
- **Plasma Sword** [records]: all three attempts after the re-copy still
  find track 3 in 132 pieces on the card (exFAT, 128 KiB clusters). The
  re-copy did not reduce the split; the card's free space is likely
  split itself [inference].
- **Shutokou Battle demo** (6107134, record 41): refused in preparation
  on the combined module; text not logged.

## Console, rerun with CD music On, 19 December 2026 (CST)

The owner's launch-timing.txt (65 records; the first 56 are the earlier
file) is in [late-2/](evidence/cdda-all-tests-19dec/console-2026-12-19/late-2/).
Records 57 to 65 name K-UI `8132389774cc`: the combined ZIP was on the
card.

| Record | Disc | Route in the record | Result |
|---|---|---|---|
| 58 | Star Gladiator 2 (J) T1204M | CD music reader M `914a28b493c2` (`53B8770E`) | the owner: "freezes at the capcom logo after about a minute of the safety warning (In Japanese)" |

- **Star Gladiator 2 (J) on M** [console]: started; froze at the Capcom
  logo after about a minute on the health warning. On 19 December (A2)
  it sat about 5 minutes on the health screen, then the next screen
  froze. Same stop point, no page either time [console]. Cause not
  established.
- **Star Gladiator 2 trial**: not in these records; not rerun yet.
- **Looney Tunes** (record 57): K-UI sent it to reader S `08d46058a9ed`
  (`8EA2F36E`), as built. The owner says Looney Tunes and Speed Devils
  were not tested yet; what this launch showed is not recorded.
- **Deep Fighter** (records 59 to 65): recorded in
  [cdda-deep-fighter-fix-a-delivery.md](cdda-deep-fighter-fix-a-delivery.md#console-19-december-2026-cst).

