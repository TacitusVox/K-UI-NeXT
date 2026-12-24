# C-L batch 2: why no game launched

Diagnosis only, 19 December 2026. Host checks; no console run, no build
for delivery. Scripts and outputs:
[evidence/cdda-cl-batch2-failure/](evidence/cdda-cl-batch2-failure/README.md).
Tags: [code] read in source, [count] host run, [inference] reasoning,
[console] the owner's report.

## Short answer

On the host, K-UI `0bc8f83d42a4` prepares and hands off all five batch 2
programs to their kit readers [count]. I found nothing in K-UI that
would refuse them. The returned report file does not belong to this
round [count]. So the round cannot be read as a kit failure yet. The
most likely explanation is that the batch 2 software did not run as
delivered, or that the file sent back came from somewhere other than
the card [inference]. Confidence: medium. One file read off the card,
with no new launch, should settle it.

## What was sent and what came back

- K-UI `0bc8f83d42a4` (`boot.kui` = `runtime.kui`, SHA-256 `ccd5deab…`).
  Trial readers `retail-native-cdda-c.kui` (C `03257f9f6577`, Lake
  Masters Pro J), `-j.kui` (J `f9f17ea86b5e`, Airforce Delta J and US,
  Deadly Skies EU) and `-l.kui` (L `273f0f6037af`, Redline Racer J).
  A new blank report file, ID `B93C476D…`, SHA-256 `d80a7760…`.
- Settings: Background loading New (X), CD music On, RAM patches Off,
  Virtual VMU Off.
- The owner: none of the five launched. The control was not run. K-UI
  showed a refusal for Yamazaki and Rogue Spear with CD music Off. What
  the five showed was not noted [console].
- One file came back: `STREAM.TXT`, SHA-256 `a8819ce8…`, ID `CBC38109…`,
  blank. It is byte for byte batch 1's packaged blank. It is not batch
  2's blank. Batch 1's own card file, sent at 04:06 UTC, had 11 slots
  written (`3e775893…`) [count] (`report-files.txt`).
- `launch-timing.txt` and `diagnostics.txt` were asked for in the README
  and did not come back.
- I assume K-UI `0bc8f83d42a4` ran. No returned file confirms it.

A blank batch 1 file cannot come from a card that had batch 2's ZIP
copied to it. That card would hold batch 2's blank (`B93C476D…`). It
cannot be batch 1's card file left alone either: that one had 11 slots.
So either batch 1's files were copied onto the card again, or the file
was taken from the computer, not the card [inference].

## What K-UI 0bc8f83d42a4 does with the five (host)

1. The owner's corpus copies of the five programs match the trial table
   in IP.BIN product, version and region, and in size, CRC-32 and full
   SHA-256. The same holds for batch 1's nine rows [count]
   (`table-vs-corpus.txt`).
2. I ran the real Games launcher (`games_retail.c`) with the switches
   the K-UI build gave it, the real packaged C, J and L files at their
   card paths, and an authored disc per row (`trial_route.py`) [count]:
   - Run A, production table: every row passes the trial match, the
     size check, the reader file's build, payload and CRC pins, the
     module structure checks and native admission. Each stops at the
     last check, the whole-program SHA-256 pin, because the authored
     program is not the real one.
   - Run B, pin set to the authored program, SDK check answered
     "ready": every row prepares and stages its kit reader. The staged
     reader differs from the file only in the map page, the mode word
     and the seed. Kit J's `KUIXRL02` record is intact.
   - Run C, another kit's file at the path: "C-L trial reader mismatch.
     Copy the complete KUI folder."
3. I ran K-UI's SDK check on the real programs with the real packaged
   reader payload, once with step 0's switches and once with each
   source's production switches. All five are READY, with the same
   records as step 0 and the kit matrix [count] (`sdk-check-summary.txt`).
4. Put together: the real program passes the pin (1) and the SDK check
   (3), and the launcher then stages the kit (2). So K-UI
   `0bc8f83d42a4` hands off all five [count, joined by inference].

Not covered on the host [inference]:
- The authored disc names its program `1ST_READ.BIN`. Airforce Delta and
  Deadly Skies boot `0.000`. The real disc layout was not used.
- The real program and the launcher never ran in one process. That
  would need game bytes in a test disc.
- No host check runs a reader's stage. That is console-only.

## What K-UI 91be66b004e8 (batch 1's) does with them

- Its standard CD music reader does not recognize the five programs'
  system library: all five are UNSUPPORTED [count]
  (`sdk-check/std-91be66b0.jsonl`). K-UI then refuses before any reader
  runs. The page reads "The CD music reader can't recognize this game's
  system library. Set CD music Off and Background loading Off", or,
  where a standalone candidate is installed, "Only standalone New can
  take this game, but it has no CD music. Set CD music Off" [code]
  (`games_native_cache.inc`).
- Yamazaki and Rogue Spear with CD music Off are refused by the 64-slot
  New map on both K-UI builds
  ([cdda-yamazaki-roguespear-off-refusal.md](cdda-yamazaki-roguespear-off-refusal.md)).
  That refusal does not tell the two K-UI builds apart.

## Batch 1 (F, G, H, I) for comparison

- Batch 1's targets pass the same host runs: A stops at the pin, B
  stages the kit, C refuses, the SDK check is READY [count]. They worked
  on the console [console].
- `games_retail.c`, K-UI's launch and hand-off code, is the same in both
  builds. Batch 2 added rows to the trial table, plus admission and SDK
  check rules for the new kit forms [code].
- The kits against batch 1's base stage [code]:
  - L: its entry bit and one heap row only.
  - C: its entry bit, plus passive, split-controller, runtime and live
    changes.
  - J: a new `KUIXRL02` record, plus passive, coherence and live
    changes.
- I found no change to the stage code that runs before the launch
  record is written [code]. The stage writes that record after the
  program loads and its CRC is checked, before the reader is installed.
  If the report file is missing or full, the launch goes on with no
  slot. So a blank file does not by itself prove that no reader
  started [code].
- L's `KUI_SPLIT_START_BITS` lacks parentheses, unlike C and F. It is
  only ever OR-ed, so the published word is right [code].

## Most likely cause per game

| Game | Most likely cause | Confidence | Tags |
| --- | --- | --- | --- |
| Lake Masters Pro J (C) | The batch 2 software did not run as delivered, or the returned file is not from the card. | Medium | [count] [inference] |
| Airforce Delta J (J) | Same. | Medium | [count] [inference] |
| Airforce Delta US (J) | Same. | Medium | [count] [inference] |
| Deadly Skies EU (J) | Same. | Medium | [count] [inference] |
| Redline Racer J (L) | Same. | Medium | [count] [inference] |

The two forms of that cause:
- (a) Batch 1's files were copied onto the card again. The card then
  holds K-UI `91be66b004e8` and batch 1's blank report file, and K-UI
  refuses all five with the system library message above. This fits
  every fact: the blank batch 1 file, no launch, and a short round
  (about 11 minutes from the ZIP build at 04:40 UTC to the report at
  04:52 UTC, for seven launches and two copies). Against it: the owner
  checks the Diagnostics line before each run. Confidence: medium-low
  [inference].
- (b) Batch 2 ran, but the report file came from the computer. Then
  each game was handed off and stopped in its kit reader or later.
  Nothing tells where. Confidence: low-medium [inference].

Less likely:
- A kit fault with batch 2 truly running needs (b) too. If so, J has the
  most change and the untested `0.000` boot name, then C. L changes
  least. Five games across three kits all failing points more to a
  shared cause than to three separate kit faults. Low [inference].
- The owner's discs differ from the corpus: K-UI would say "C-L trial
  game checksum mismatch". Low; the corpus is the owner's own [count].
- The C, J and L files are missing: "C-L trial reader missing or
  unreadable". This needs (b) too. Low [inference].

## What the host checks missed, and why

- Step 0 runs only K-UI's SDK check, with a synthetic 4096-byte module
  and one switch set for every source. I reran it with the real reader
  payload and with each source's production switches. The answers are
  the same [count]. The switch sets change compiled code in the program,
  heap, exit, hash and data sources, but not the results
  (`switch-compare.txt`).
- `verify-gui` checks the Standard build manifest only. `4b-compare`
  compares reader bytes only.
- No check ran `games_retail.c` with the packaged files: the trial
  selector, the IP strings, the reader file pins, the module checks and
  staging. I ran it now, and it passes. So this was a real gap, but it
  did not cause this round's result [count].
- Nothing on the host runs a reader's stage.
- Nothing checked the delivery: whether the card held the ZIP's files,
  and whether the returned file belonged to this round. This is where
  the round's evidence broke [inference].

The host checks did not predict a failure because, as far as the host
can see, K-UI has none. What is left is the copy to the card and the
reader stages, and the host reaches neither [inference].

## Cheapest console evidence

At most two items, one launch at most.

1. No launch. Put the card in the computer and send:
   - `KUI/apps/games/launch-timing.txt`. K-UI appends one record per
     native launch, including "preparation failed" [code]
     (`smash_launch_timing.c`). Each record names the K-UI build, the
     product, the state and the reader file. This alone tells (a) from
     (b), and shows whether K-UI prepared each of the five.
   - `KUI/SURVEY/STREAM.TXT` as it is on the card (its second line is
     its ID).
   - The names and sizes of `KUI/apps/games/retail-native-cdda-*.kui`.
     Batch 2's are 379,220 (c), 380,408 (j) and 377,996 (l) bytes.
   If the records name `91be66b004e8`, or the c, j and l files are
   absent, it is (a): recopy batch 2 and rerun. If they name
   `0bc8f83d42a4` with "prepared before handoff", go to item 2.
2. Only if item 1 shows batch 2 prepared the games: one launch of
   Redline Racer (J, T15002M V1.001, CRC-32 48F9DCCB). CD music On,
   Background New (X), RAM patches Off, Virtual VMU Off. First check
   that the Diagnostics line names `0bc8f83d42a4` and that the card's
   report file ID starts `B93C476D`. Send `STREAM.TXT`,
   `launch-timing.txt`, and a photo of any stop page. If K-UI refuses,
   press Y on the Diagnostics page and send `diagnostics.txt`. Kit L
   differs least from batch 1's working kits, so a stop there points at
   shared code, and a pass clears it.

## Lessons for the process

1. Before packaging any trial reader, run the real launcher with the
   exact packaged files at their card paths, through to staging, for
   every row (`trial_route.py`). Run the SDK check on the real programs
   with the real packaged payload and per-object production switches
   (`real_route_prod.sh`). Check the table's IP strings and full hashes
   against the original programs (`table-vs-corpus.txt`).
2. Check the returned files before reading a result. A report file with
   another round's ID is no evidence. Record the round as unread, not
   failed.
3. Ask for `launch-timing.txt` first. It names the K-UI that ran each
   launch. When a round fails, ask for the text of each refusal page.
4. Add a card check to each README: after copying, the new files are
   present with their sizes, and the report file's second line shows
   this round's ID.
5. Say in each README which kit code has run on a console and which has
   only been built. Kits C, J and L had never run. The host cannot see
   a reader's stage.

## Settled by the card's launch-timing.txt [console]

The owner sent the card's `launch-timing.txt` on 19 December. All seven
attempts of this round name K-UI `91be66b004e8`, batch 1's build, and end
"preparation failed" ([evidence](evidence/cdda-cl-batch2-port/console-2026-12-19/README.md)).
Cause (a) holds: batch 2's K-UI was not the one that ran. Kits C, J and L
remain untested; nothing above found a fault in them.
