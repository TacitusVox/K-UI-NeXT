<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Call rule on more Background games: rules and delivery (21 December 2026, CST)

Package `KUI-CallRule-Games-21DEC2026-2129CST-8ba142e721b5.zip`, 138,410 bytes, sha256
`640bbcdcadeccc4cafe0f491cc3714c9966e42bed3309fe777a88d1927f16be0`. Console: not yet run.

The owner chose "Confirm on 1-2 more games" after the call rule passed on DOA2 ([bgcall-result.md](bgcall-result.md)),
spec section 10 step 2: the same pair of launches on other stand-alone Background games, under the same gate. No new
code and no new build.

## Modules

Both copied byte for byte out of delivered ZIPs; `make_package.py` refuses any other bytes
([evidence/bgcall-games/](evidence/bgcall-games/)).

| Folder | Build | sha256 | CRC32 | From |
|---|---|---|---|---|
| `1-BASELINE` | `3140e3a8583f` | `50417ac5…103e` | `13ee63de` | the frame-cost ZIP's baseline: today's single-block reader with the frame row (`OVER8`, `MAXC`) |
| `2-CALLRULE` | `8ba142e721b5` | `0ea34d21…93f0` | `bd31b1e7` | the call-rule ZIP's module 2, passed on DOA2 |
| `RELEASE-COPY` | `5032d31d211d` | `0b657f02…fb` | `c3e5a00e` | the release's file, for putting back |

One control (the baseline): it gives each game its own `MAXC`, `OVER8` and read time. Settings: Background New (X),
Virtual VMU Off, CD music Off, the stand-alone reader's settings. ZIP unpacked fresh: `sha256sum -c` OK,
`runtime_package.py verify` OK on all three [host]. `check_gui_lines.py --installed-has 63b5e1f4` PASS on the
installed `90dc5a7618f5` [host].

## Games suggested

The owner was not sure which games to use. Suggested from the records, both admitted and played with Background
New (X) and Virtual VMU Off ([accepted-progress.md](accepted-progress.md), F-1 later kinds round 1b, 14 December):

- **Vigilante 8: Second Offense.** The owner reported "input lag of nearly a second", the same with CD music Off,
  which is the stand-alone reader this test changes. The clearest case after DOA2.
- **Star Wars Demolition.** The same record: less lag than Vigilante 8; same family of vehicle arena game.

The package does not name a game; the owner picks.

## Rules, written before the run

A page counts if `TCR` = `00000002`, `SECT` ≥ 5,000 (`00001388`) and `SD CRC` + `SD TOK` ≤ 2 (the owner counted
DOA2's 1 + 1 on 21 December; this rule says so in advance).

Per game, the call-rule launch against that game's baseline launch:

| Result | Rule |
|---|---|
| **PASS** | call-rule `MAXC` ≤ 6,250 ticks (`0000186A`, 8 ms) **and** the call-rule clip's longest held run in the filmed stretch ≤ the baseline clip's |
| **FAIL** | either part not met |

Beside the gate, not pass or fail: call-rule `WAIT` / `SECT` > 1.10 × the baseline's makes a pass **PASS, READS
SLOWER**. If call-rule `RUN BLK` < 20% of `SD DMA`, the game's reads are mostly too small for runs and the record
says the rule had little to act on.

Clips: [bgcall-result.md](bgcall-result.md)'s method (`evidence/bgcall-result/clip_holds.py`, grey 320×180, held
below 0.7, the threshold checked against the baseline clip's histogram and used unchanged on both; the aligned
form if the phone moved). The stretch is the owner's choice, the same on both launches.

Reported, not part of the rule: baseline `OVER8`, `OVER4`, `VBX` and `MAXC`; `CALL` / `SECT` on both; `RUN SHORT`,
`SD CMD`, `SD OVR`.

## Not checked

- One launch each per game.
- The other Background families (virtual VMU on, Legacy, Plain) have no runs; the rule does not reach them.

## First attempt, 22 December 2026 (07:04 to 07:11 CST): not this test

The owner ran Vigilante 8: Second Offense and Star Wars Demolition with **CD music On**, sent two clips
(`20261222_070413677.mp4`, `20261222_070922759.mp4`) and two photos of Star Wars' page.

- The page says `BUILD 78B9FEC622E6`, `HYBRID`, `NATIVE`: the standard CD music reader (`retail-native-cdda.kui`),
  not either module of this package [console; record: accepted-progress on the CD music branch]. With CD music On,
  K-UI launches the CD music reader, and `retail-native-standalone.kui` is not loaded. **Neither module was run.**
- Star Wars: fault `00000100` at `8CB5A980` is the CD music reader's exit page: the game left through its exit (the
  A+B+X+Y+Start soft reset reaches the game's exit to the BIOS), and the reader stopped it there and showed the page
  [code: `vmu_native_passive.c`, `toy_exit_stack_rows`; inference that the combo caused it, from the owner's
  account]. `GAME PR R14…` and `LINE NOT IN RAM FE7A7E1C` are the Kanon diagnostic rows, which that reader shows on
  every 0x100 page; for this game they mean nothing. It is not a crash in play.
- Vigilante 8: the combo restarted the game with no page [console, owner]. Why is not established; the game may
  answer the soft reset itself before it reaches its exit [inference].
- The call rule is in the run reader (stand-alone, SCI3). The CD music readers have no runs and stay on the old SCI
  driver, so the rule does not reach CD music On today (spec section 10, step 4).

The test as written needs CD music Off on all four launches.
