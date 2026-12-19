# CD music B1: the RAM-map round (CD music Off)

Delivered 19 December 2026, 13:58 CST:
`KUI-CD-Music-B1-RAM-Map-19DEC2026-1358-CST-51494846b661.zip`
(95,479 bytes, SHA-256
`9aba3bf37090fb61444cf50e4e8dcf0689b909f6dda4d0818ef0d09da7382bfc`;
[evidence](evidence/cdda-b1-map-round/README.md)). The owner approved
this round (9 required discs, 4 optional) from
[the study, section 6](cdda-b1-lease-home-study.md). Host checks only;
nothing in it has run on a console in this round.

## What it is

| Path in the ZIP | Build | Bytes | Payload CRC | SHA-256 |
|---|---|---:|---|---|
| `KUI/apps/games/retail-native-standalone.kui` | `51494846b661`, the Speed Devils map build, unchanged | 74,192 | `1ECE2350` | `1023d060…2b847` |
| `CONTROL/KUI/apps/games/retail-native-standalone.kui` | `116aa23527c4`, the installed standalone | 74,476 | `BECA2782` | `108f5250…1b596c88d` |

Plus README.txt, INVENTORY.json, SHA256SUMS.txt. No K-UI, no KUP, no
bank, no other module, no user or game data.

- **Changed:** only the standalone New reader, for this test.
- **Retained:** K-UI `3b9385f0698b` (`boot.kui` = `runtime.kui`), the
  combined module `retail-native-dual.kui` (`116aa23527c4`), the CD
  music readers and kit files, every other reader and helper, banks,
  settings, report files, cards, saves and games.
- **Settings:** Background loading New (X), CD music Off, Virtual VMU
  Off, RAM patches Off; cold boot before each launch.
- **No control** [design]: only the standalone file changes, and the
  map build is the accepted Speed Devils one. Step 0 checks its
  admission by this K-UI.

## Step 0 [count, code]

1. **Identities.**
   - Installed K-UI: `3b9385f0698b` (`docs/gui-lines.json`,
     `check_gui_lines.py --installed`). It must be installed from the
     combined ZIP first.
   - Installed standalone: `116aa23527c4`, payload CRC `BECA2782`, from
     the Freestyle low-keep delivery (9 December). No later package
     inventory changes `retail-native-standalone.kui` or
     `retail-native-dual.kui`; none of the ZIPs kept since then holds
     either. The delivered ZIP is not on hand, so the CONTROL file was
     rebuilt with `tools/build_startup_fixes.py` at `116aa23527c4`, the
     tool the delivery used. All six readers it makes equal the
     delivered SHA-256s, the standalone included (not `6df3ccca1988`).
   - Map build: `51494846b661`, 74,192 bytes, payload CRC `1ECE2350`,
     SHA-256 `1023d060…`, carries `RAM MAP TEST - FREE PAGES MARKED`.
2. **Admission.** The 7 December harness, fixed in this round's copy
   (`games_card_emulation_mode_lease` added), links and runs with
   `--gui 3b9385f0698b`. The map build and the CONTROL file are both
   admitted on the standalone route with the same answers:
   `standalone=1 layout=1 map_slots=128 emulation_on=1`, every other
   answer 0. The combined module reads `map_slots=64`. The harness
   checks modules; it is the same answer for each of the 13 programs.
3. **Track map.** K-UI maps for the combined module first (64 slots; a
   full map there is a refusal), then for the standalone (128, no
   remap needed). A disc needs its tracks plus its data pieces; each
   has 3 data tracks.

   | Disc | Tracks | Least need | Data pieces allowed in 64 |
   |---|---:|---:|---:|
   | 1147, 1324, 1322 | 21 | 24 | 43 |
   | 226, 232, 228, 230 | 20 | 23 | 44 |
   | 1358, 1359 | 15 | 18 | 49 |
   | 1314, 1393 | 10 | 13 | 54 |
   | 449 | 50 | 53 | 14 |
   | 239 (optional) | 58 | 61 | 6 |

   Every disc fits if its data tracks are not badly split on the card.
   Virtual-On is refused ("Background map exceeds 64 slots") if its
   data tracks are in more than six pieces. The pieces on the owner's
   card are not known here [not measured].
4. **Route.** With CD music Off, New (X) and Virtual VMU Off, the
   combined module gives POOL_SMALL (1147, 1322, 1324, 239) or
   UNSUPPORTED (the other nine), first and repeat launch; the SDK SCI
   family is found for all 13; `native_cache_refusal(…, vmu_on false,
   reader_only true, installed true)` returns no refusal for either
   result, so the standalone runs. The per-program results are the
   study's rows (equal field by field to the installed K-UI's own
   run); the combined module's answer with CD music Off rests on the
   study's reading of the code [code, inference].
5. **K-UI line.** `check_gui_lines.py --installed-has` passes for
   `3b9385f0698b`, `618a538c14e8` (layout rule D1, which the 7 December
   admission named) and `6a3aecb173cf` (the quarter rule the route
   reading rests on). The ZIP brings no K-UI.

Step 0 passed, so no rebuild was needed.

## Not established

- The data pieces of each disc on the owner's card (Virtual-On is the
  only disc near the limit).
- Anything on a console: this round's runs are the measurement.
- The map build has no low-area keep list. That list names only
  Freestyle Scooter (PAL), not one of the 13 [code].

## How the result is read

The study's placement rule, section 6.5: decode each RAM row with
`tools/decode_native_ram_map.py`; runs of unwritten pages outside
`8CE00000`–`8CF00000` and ending at or below `8CFE0000`. Four or more
pages: a B1 row with a guard page. Three: the owner decides. Two: later,
if at all. Fewer or no page: no home; CD music Off stays.

## Correction, 19 December 2026 [console]

The combined round's `launch-timing.txt` shows the card's standalone
reader is `5032d31d211d`, not `116aa23527c4`. The owner should restore
their own backup after the map round, not the ZIP's `CONTROL` copy,
and the README's "74,476 bytes" backup size does not apply.
