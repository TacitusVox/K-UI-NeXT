# CD music B1: the RAM-map round (CD music Off)

> **Update, 24 December:** the build has [its own spec](cdda-b1-build-spec.md).
> It settles what Fire Pro Wrestling D's three low pages are: the unused
> middle of its vertex buffer. It also withdraws the statement that a game
> writing into its arena would stop on the reader's page: it may hang.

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

## Console, part 1, 19 December 2026

Run from the all-tests ZIP ([cdda-all-tests-19dec.md](cdda-all-tests-19dec.md)):
K-UI `cc6766ddcea1`, the map build at `retail-native-standalone.kui`,
CD music Off. Every page shows `BUILD 51494846B661`, so the map build ran
[console]. Rows transcribed from the owner's photos (not kept) and decoded
with `tools/decode_native_ram_map.py`:
[part-b/](evidence/cdda-all-tests-19dec/console-2026-12-19/part-b/).

| Disc | Page | Unwritten runs outside `8CE00000`–`8CF00000`, ending at or below `8CFE0000` | Section 6.5 |
|---|---|---|---|
| Deep Fighter ×4 (226, 228, 230, 232) | **RET** on all four (one photo; the owner says the same page each time) | not a session map: the game had written only about 256 KiB above its program end | No rows |
| Shutokou Battle (J) 1147 | GD STOP | **`8CC00000`–`8CDA0000`, 13 pages (1,664 KiB)**; `8CDE0000`–`8CE00000`, 1 page | 4 or more: **a B1 row**. The run holds candidate (a), `8CD59000`–`8CDA0000` |
| Test Drive V-Rally (U) 1314 | GD STOP | four single pages: `8C520000`, `8C580000`, `8C660000`, `8C9C0000` | Fewer than 2: no home; CD music Off stays<br>*Corrected 25 December 2026:* there is no free place, but one can be made ([study](cdda-v-rally-study.md)). |
| Fire Pro Wrestling D (J) 449 | GD STOP | `8C2E0000`–`8C340000`, 3 pages; `8C760000`–`8C7A0000`, 2 pages | 3: **the owner decides** |

- **Deep Fighter** [console, code]: the page is `RET`, which this build
  shows from `kui_retail_menu_return` (the exit to the Dreamcast menu).
  The RAM row shows pages written only from the program end to
  `8C440000` and at `8C480000`–`8C4C0000`. The heap runs to
  `8CFFFFE0`, so the game stopped right at its start. Why it exits is not
  read [not established]. A RET-shaped page has once been the reader's
  own GD stop borrowing the exit page (Early SDK CART round,
  [diagnosis](cdda-early-sdk-cart-exit-diagnosis.md)); this page does not
  tell which.
- **Shutokou Battle (J)** [console, inference]: the run sits at the top
  of the game's own heap (it ends at `8CDB0000`), just under its SDK pool.
  It is the study's candidate (a). It is one session; a scene not played
  may write more.
- **Fire Pro Wrestling D** [console, inference]: the 3-page run is just
  above the heap's start (`8C2CC0A0`). A hole that low in a heap may be a
  buffer kept for a mode not played, so it is a weaker home than a heap
  top. Its allocation order is not read.
- **Test Drive V-Rally (U)**: the owner found it "fairly responsive with
  very little input lag".
- **Shutokou Battle demo** (not on the list): the owner says it doesn't
  work. What it showed is not recorded.
  *Corrected 25 December 2026:* that was K-UI's own refusal with
  Background loading New, not a fault of the game
  ([study](cdda-shutokou-trial-study.md)).
- **What was played** [owner, 19 December CST]: in Shutokou Battle, only the
  first race (menus passed by pressing A and Start). Fire Pro's and
  V-Rally's sessions are not recorded. So Shutokou Battle's row covers
  one race; later tracks and modes may write more of the run.

## Console, part 2, 19 December 2026

Same build and settings; K-UI `cc6766ddcea1` or `8132389774cc` (the
Looney Tunes fix K-UI was delivered the same evening; both give the same
B1 admission answers [count: H15]). Rows in the same evidence folder.

| Disc | Unwritten runs that count (outside `8CE00000`–`8CF00000`, ending at or below `8CFE0000`) | Section 6.5 |
|---|---|---|
| Tokyo Highway Challenge (E) 1322 | `8CD40000`–`8CDA0000`, 3 pages; `8CDE0000`, 1 page | 3: **the owner decides** |
| Tokyo Xtreme Racer (U) 1324 | `8CD20000`–`8CDA0000`, **4 pages**; `8CDE0000`, 1 page | 4: **a B1 row** (one guard page) |
| TrickStyle (E) 1358 | **`8CAE0000`–`8CE00000`, 25 pages**; `8CF00000`–`8CFE0000`, 7 pages (the part of `8CE40000`–`8CFE0000` above the window); in-heap holes of 4 pages at `8C2A0000` and `8C400000` | **a B1 row**. The top run holds candidate (d), `8CDB9000`–`8CE00000` |
| TrickStyle (U) 1359 | **`8CAC0000`–`8CE00000`, 26 pages**; `8CF00000`–`8CFE0000`, 7 pages; the same two in-heap holes | **a B1 row**, as 1358 |

- **The Tokyo Xtreme Racer family** [console, inference]: all three runs
  end at `8CDA0000`, just under the SDK pool at `8CDB0000`, and differ
  only in how far down they reach: 13 pages (1147, first race only),
  4 (1324), 3 (1322). A 3-page arena at `8CD40000`–`8CDA0000` lies in
  all three maps. What was played in 1322 and 1324 is not recorded; a
  longer session may reach lower.
- **TrickStyle** [console]: the program's heap reached about
  `8CAC0000`; the top 3 MiB below the stage stayed unwritten in both.
  The owner saw the known PAL picture problem on 1358 (the 50 Hz picture
  on their TV), not a stop.
- **V-Rally 2 EE (E) 1393**: the owner named a photo, but it was not
  attached. Not decoded yet.

### Tally after parts 1 to 3

| Next (section 6.5) | Discs |
|---|---|
| A B1 row | 1147 Shutokou Battle, 1324 Tokyo Xtreme Racer, 1358 and 1359 TrickStyle |
| Map has room, but group B6 (no exit rule) | Virtual-On (U) T13004N (part 3); the Japanese 239 was not run |
| The owner decides (3 pages) | 1322 Tokyo Highway Challenge, 449 Fire Pro Wrestling D |
| No home; CD music Off stays | 1314 Test Drive V-Rally<br>*Corrected 25 December 2026:* a place can be made ([study](cdda-v-rally-study.md)). |
| No rows (the game exits at start) | Deep Fighter ×4 (226, 228, 230, 232); diagnosis under way |
| Not yet read | 1393 V-Rally 2 EE (photo missing; the launch record shows it ran on the map build)<br>*Corrected 25 December 2026:* the photo is no longer needed ([study](cdda-v-rally-study.md)). |

After the last run, restore the owner's own standalone backup
(`5032d31d211d`).

## Owner decision, 19 December 2026 (CST)

The owner: "Include Fire Pro and Tokyo Highway Challenge in the build."
Fire Pro Wrestling D (449) and Tokyo Highway Challenge (E) (1322), each
with a 3-page run and no guard page, take B1 rows in the B1 build
alongside 1147, 1324, 1358 and 1359. For 1322 the arena is
`8CD40000`–`8CDA0000` (the page range common to the Tokyo Xtreme Racer
family); for 449 it is `8C2E0000`–`8C340000`, low in its heap [console].
Neither has a guard page: if the game reaches the arena, the worker's
arena check stops on its page rather than failing silently
([study section 3](cdda-b1-lease-home-study.md)) [inference]. The B1
build is not started; it waits for the owner's go-ahead.

## Console, part 3, 19 December 2026

Same build (`BUILD 51494846B661` on the page) and settings. The owner's
photo of **Cyber Troopers Virtual-On Oratorio Tangram (U), T13004N**
(the launch-timing record names the US image and product, and the
standalone map build `51494846b661`, CRC `1ECE2350`). The Japanese disc
239 of this round's list was not run. The row is in the same evidence
folder ([rows.txt](evidence/cdda-all-tests-19dec/console-2026-12-19/part-b/rows.txt),
[decode.txt](evidence/cdda-all-tests-19dec/console-2026-12-19/part-b/decode.txt));
the records are in [late/](evidence/cdda-all-tests-19dec/console-2026-12-19/late/).
Page: GD STOP, RAM `0007E000 FE000000 0000007F 3E80003C`, LOW all zero.

| Disc | Unwritten runs that count (outside `8CE00000`–`8CF00000`, ending at or below `8CFE0000`) | Section 6.5 |
|---|---|---|
| Virtual-On (U) T13004N | `8C1A0000`–`8C260000`, 6 pages; **`8C720000`–`8C8E0000`, 14 pages**; `8CC40000`–`8CCC0000`, **4 pages**; `8CF20000`–`8CFC0000`, 5 pages. (`8CEE0000`, 1 page, is inside the window.) | 4 or more pages, but see below |

- **Not the studied disc** [records]: the study's facts (program end,
  fixed buffers, pool) are for the Japanese disc 239. The US disc is in
  triage group B6 ("no exit rule (a second island), and a 64 KiB pool",
  [triage](cdda-per-game-triage.md)), not B1. Its program is 1,633,612
  bytes, so loaded at `8C010000` it ends near `8C19EC4C`, just below
  the 6-page run [inference]. A B1 row for the US disc would first need
  its exit rule; the map alone does not make it a B1 row.
- **First attempt refused** [records]: the copy in `Group B1/` failed
  preparation on the combined module (record 51); the copy in
  `Group B1/Temp/` started (record 52). The refusal text is not in the
  saved log [not recorded]; the round's step 0 predicted "Background
  map exceeds 64 slots" for a split copy.
- What was played is not recorded. Which run could take an arena is
  not established.
