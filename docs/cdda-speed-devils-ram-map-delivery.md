<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Speed Devils: the RAM-map reader with the LOW row (delivery)

Status: **delivered 7 December 2026, 16:54 CST. One console run, 8 December
2026: see [Console result](#console-result).**
Spec: [cdda-speed-devils-ram-map.md](cdda-speed-devils-ram-map.md).
Asked by the owner: "Background reader was set to New (X) when CD music was
off. Yes, build the RAM-map reader with the new row", then "Drop both lines
and finish the build." Built on the session model at high effort, not the
strongest model. No independent review.

## The owner's answers

- **The CD music Off run used Background loading New (X).** So Speed Devils
  ran on the New standalone reader, the file this test replaces.
- **Room.** The low resident had no room for LOW. At current source even
  the RAM row alone was 96 bytes over its guarded stack (the old RAM-map
  recipe no longer links, before or after this change). With LOW it was 128
  bytes over. Keeping only LOW would not fit either. The owner chose to drop
  the stop page's `FN CMD` and `LBA COUNT DEST` rows in this build only.
  With them gone, and the report inlined into its one caller, the resident
  ends exactly at the stack's bottom (`8C007EA0`; image end `8C007018`,
  8 bytes before the BSS line). Dropping only one row left 76 or 84 bytes
  over.

## The file

| | Build | Bytes | SHA-256 | CRC32 |
|---|---|---:|---|---|
| `KUI/apps/games/retail-native-standalone.kui` (the map build) | `51494846b661` | 74,192 | `1023d060f6e7…` | `1ECE2350` |
| `CONTROL/KUI/apps/games/retail-native-standalone.kui` (installed now) | `6df3ccca1988`, screen `e5af01888606` | 73,988 | `848e0346084c…` | `D2C26361` |

Archive: `KUI-RAM-Map-Low-Speed-Devils-07DEC2026-1654-CST-51494846b661.zip`,
94,024 bytes, SHA-256 `b948c057d0fe…`. K-UI stays `945f4e0a836c`.

**What the map build is.** Current source's standalone recipe at the
installed label `e5af01888606` rebuilds the installed resident (`240fdcbd…`)
and stage (`e7ae3e48…`) byte for byte. The map build is that reader plus:
- before the game, the stage marks free RAM from the program's end rounded
  up to 8 KiB (`8C378000` for Speed Devils, all regions);
- on its stop or return page, the rows `RAM` (128 KiB pages from
  `8C000000`) and `LOW` (8 KiB pages from `8C370000`);
- no `FN CMD` or `LBA COUNT DEST` rows.

## The checks

[evidence: `docs/evidence/cdda-speed-devils-ram-map/`]

| Check | Result |
|---|---|
| Before and after (`f8988c28`, `51494846`), clean worktrees | The same: the installed standalone's resident and stage, the CD music reader `8e900dc4b1a8`'s delivered bytes, the installed New `f8807cb16561`, Test 84's `4abc63b0cc58`, the Standard physical reader, 24 Windows CE recipes |
| Fit | Resident BSS end `8C007EA0` = guarded stack bottom |
| Host test (`ram-map-host-tests` on the new recipe) | 1,434 checks over 949 million SH instructions of the linked stage fill and the whole linked stop page: both rows, no FN/LBA rows, Speed Devils' size, a 32-byte header in the pool's bottom, the existing cases on both rows. The stop page uses 104 of the stack's 352 bytes |
| Decoder (`tests/test_decode_native_ram_map.py`) | Passes; the predicted US race gives R = 212,000 |
| VGA | The linked handoff, catalog and packaged stage in the map build and the installed recipe; `make test-game-vga` passes |
| K-UI | `check_gui_lines --installed-has 618a538c`: PASS. The installed K-UI's admission functions admit the map file on the standalone route with the installed file's answers |
| Reader inputs | Recorded (`c3847f24`); `test_stage_distribution.py` and `test_nightly.py` pass |

## Not measured

- **Any console run.** In particular, whether taking the card out brings up
  the GD STOP page: if no page shows, the run has no rows (spec, Showing the
  rows).
- **The stop page's appearance** with two rows was run only in the host
  model, with the display as a sink.
- **E and J.** The run sheet asks for US first.

## Console result

**8 December 2026, the owner's photo** [console]. The stop page reads:

```
BUILD 51494846B661
GD STOP
RAM
00000000 00000000 00000000 00000018
LOW
00000070 00000000 00000000 00000000
```

- **The reader is the map build.** The page names `51494846B661`. No photo
  of the Diagnostics line came with it.
- **The owner's account, 8 December** [console]:
  - The stage screen showed the RAM MAP TEST line.
  - The races run were Nevada, Aspen winter, Canada Autumn and Hollywood.
    The other tracks are locked on that save.
  - No reverse or two-player race was reported.
  - The run sheet had asked for Canada 1, 2 and 3 (the tracks with the
    most data), then Nevada and Atkey. So the session may not hold the
    largest race.
- **The card pull gave the page.** GD STOP, with both rows, as the spec
  expected [code].

**Decoded** (`tools/decode_native_ram_map.py ... --pool-begin 8C3763E0`):

| Row | Pages no session wrote | Size |
|---|---|---:|
| RAM | `8CC60000`–`8CCA0000` | 256 KiB |
| LOW | `8C378000`–`8C37E000` | 24 KiB |

- Every other marked page was written, from `8C37E000` to the end of RAM.
- **No whole-pool clear.** The game kept its hands off the three LOW pages and the two RAM pages,
  so it does not clear its pool at start.
- **R = 31,776 bytes.** The lowest written page, `8C37E000`, less the pool's
  begin. Read as the spec defines it, at its deepest the session left at
  most 31,776 to 39,967 bytes free at the pool's bottom. The lease is
  290,880. The prediction for a race was R = 212,000; the run went about
  180,000 bytes deeper.
- **U at most 9,314,304**, the decoder's safe bound: `8CC60000` less
  `8C37E000`.

**Against the spec's decision table** (one session):

| Option | Needs | These rows |
|---|---|---|
| 3, a lease of about 145,000 | R of about 160,000 or more | No: R is 31,776 |
| 2, the lease moved into unwritten RAM | three unwritten RAM pages in a row (384 KiB) | No: two (256 KiB, less than the 290,880-byte lease) |
| 5, channel 1 cut by C | U ≤ 9,437,184 − C, C = 290,880 − R + 16 KiB = 275,488, so U ≤ 9,161,696 | Not by the safe bound (9,314,304) |
| 4, K-UI refuses CD music On for the three programs | Neither of the above | What the table gives |

**Not settled by the rows** [inference, not studied]:
- **Which phase wrote `8C37E000`.** The map keeps the deepest point of the
  whole session: the Sofdec intro, the menus or a race. With CD music On
  the intro and menus ran and the stop came as a race loaded (round D-1),
  so a phase that sizes its buffers to what is free could reach there
  without needing it.
- **Where channel 1 ends.** Each block's header sits at its start, so the
  block above channel 1 has its header at channel 1's end. The two unwritten
  RAM pages can't hold that header, so channel 1 ends below `8CC60000` or at
  or above `8CCA0000`. If it ends at or above `8CCA0000`, it starts at or
  above `8C3A0000`, and the write at `8C37E000` is another block. Then
  channel 1's unwritten top could be large enough for option 5 (for
  example, with the predicted start `8C3AA3A0`, U ≤ 9,133,152). That
  reading is an inference from the predicted layout; the decoder's safe
  bound does not back it.
- **The races played** are above, from the owner's account. Whether any
  locked track or mode reaches further is not settled.

## Next

The rows are read above. The study that followed is
[cdda-speed-devils-fix-study.md](cdda-speed-devils-fix-study.md). It
answers the two open questions above, as inferences:
- the race load's texture buffer wrote `8C37E000`;
- channel 1 ends at or above `8CCA0000`.

It finds a fix: channel 0 and channel 1 ask for 288 KiB less (fix 5b), so
a race fits beside the delivered lease. The
[5b spec](cdda-speed-devils-5b-spec.md) corrects the amounts to 258 KiB
less, because the study's channel 0 cut would stop the game at boot.
Nothing is built; the owner decides the next step.
