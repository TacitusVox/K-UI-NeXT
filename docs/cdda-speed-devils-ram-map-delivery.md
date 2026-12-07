<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Speed Devils: the RAM-map reader with the LOW row (delivery)

Status: **delivered 7 December 2026, 16:54 CST. Not run on a console.**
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

## Next

The owner's run, as the README and the spec's run sheet say. Reading the
photo: `python3 tools/decode_native_ram_map.py <RAM words> --low <LOW
words> --pool-begin 8C3763E0` (US). The spec's decision table follows.

**Model and effort for reading the result:** the strongest model at max
effort. A wrong reading costs a console round. Ultracode off.
