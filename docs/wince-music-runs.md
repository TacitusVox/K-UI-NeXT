<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Windows CE CD music by runs (step 2 of the new reader)

24 December 2026 (CST). Step 2 of [the review's order](wince-reader-review.md#6-recommended-design-design), approved by
the owner the same day. It builds on [step 1, SCI3](wince-sci3.md). **The first build
failed on the console (music gaps); its fix, `42158ee6183e`, played both games with no gap.**

`KUI_CE_CDDA_RUNS=1` ([Makefile.armada-stream](../Makefile.armada-stream), 0 by default) needs `KUI_CE_SCI3=1`. The build
directory gets the suffix `-sci3-runs`.

## What a run is

One SCI3 reception of a whole music job's blocks, up to 60 KiB, into the pool's work bank (`+0x70000..+0x7f000`): the
gaps, tokens and CRCs come in as they are on the wire. The bank had no other user, so no RAM is added. The combined
Armada VMU module keeps its spill there, and its build stops if runs are asked for.

- **Start.** Whoever pumps the music next starts a run, the interrupt first, but only while the game is not reading and four
  blocks or more are left.
- **Parts.** A lost byte or a game read ends a part of the run. The interrupt (or the next pump) counts the whole blocks it
  brought by their tokens and starts the next part behind them in the bank, at the first block missing. No part waits for
  the music worker. After a lost byte the rest of the run goes at 6.25 MHz, since lost bytes come in clusters.
- **Sorting.** The worker checks each block's CRC and copies every whole block the bank holds, with interrupts enabled,
  also from a part still coming in (whole cache lines only).
- **Game reads.** A game read ends the part at once. Against a game read, once the worker has sorted the bank, and in an
  emergency (under half a second of music), the music keeps its single-block receptions and quotas from step 1.
- **Errors.** A block with a bad CRC, or one no part brings, comes by its own reception, whose retries are counted and
  bounded as before.

## Counts

| Armada | Step 1 | Step 2 |
|---|---|---|
| Resident reader, bytes | 15,578 | 16,090 |
| Room below the hook stack, bytes | 1,120 | 608 |
| Resident worst stack, of 2,000 | 488 | 544 |

World Party: 16,122 bytes, worst stack 548.

## Host checks (first build)

- `tests/run_sci3_ce.sh` runs `tests/test_wince_music_runs.c`, the music transport and SCI3 as built on the SCI, DMA and
  card model:
  - 50 jobs on a clean card: 50 runs, 50 interrupts, no single-block reception.
  - 600 seeded lives with overruns, bad blocks, cancels and game reads: 7,200 jobs, 18,794 runs, 3,978 game reads. Every
    finished job's audio and every block the game read matched the card. 254,969,411 checks.
- Step 1's engine comparison and the CE suites in the same script still pass, and so does `tests/run_bgrun.sh`.
- Armada, World Party, Worms Armageddon, Bust-A-Move 4, Virtua Cop 2 and Railroad Tycoon II build with runs and pass the
  linked checks. The longer stream bus and the changed bodies have reviewed pins of their own, used only when the build
  records `RUNS=1`.
- With the switches off, 24 of 24 shipped Windows CE modules rebuild to their shipped payloads (at `f7383679`).
- With `KUI_CE_SCI3=1` alone, step 1's two delivered modules rebuild byte for byte.
- K-UI's launch preparation takes both test modules: World Party with its real kernel, Armada with an authored one.

## Test build `f7383679069f` (withdrawn)

`KUI-WinCE-Music-Runs-24DEC2026-1604-CST-f7383679069f.zip`
(SHA-256 `b8b3f6e3bac76769316da8d3da32c4c9cebc40f9db542e289904ae9f5e0e2f17`), with the shipped `1ba2fa7e7040` files in
`IF-NEEDED/`.

| Module | Bytes | Payload CRC | SHA-256 |
|---|---|---|---|
| `ce-cdda-armada.kui` | 136,580 | `ECC34AC2` | `f9034d814e9be095...` |
| `ce-cdda-wwp.kui` | 137,204 | `6EBB2A37` | `fffa2cbad5665a46...` |

One launch of each, after step 1's. **Pass:** boots, music without a gap, click or repeat, no new lag, and on the report no
reserve below the 566 ms of 21 November and less interrupt time than that run's 6.7% of play.

## Console: `f7383679069f` failed (24 December 2026)

The owner, on Armada (US) and World Party: "the music just completely cutting out and then popping in ~1-2 seconds later".
Report pages: music ran dry 4 times (Armada) and 8 times (World Party); no fault, no refused call.

**Cause.** In that build only the worker started a run and only the worker continued one, at most 32 blocks a visit. An
overrun or a game read therefore cost a worker step each. Armada's measured play of 21 November had 4,353 steps in 244.5 s,
one per 56 ms, so about 4 in the 213 ms a job plays, and 7% of the music's receptions overran. Once dry, the player fills
seven jobs (1.5 s of music) before it plays again; at that rate this takes the seconds that were heard.

**Reproduced** in `tests/test_wince_music_runs.c` (`pace`): worker steps a job needs when all receptions and interrupts
have had their time between two steps.

| Blocks that lose a byte | Game reads a step | `f7383679` | `42158ee6` |
|---|---|---|---|
| none | 0 | 2.2 | 1.3 |
| 1 in 14 | 0 | 9.0 | 1.3 |
| 1 in 14 | 1 | 11.6 | 1.2 |
| 1 in 5 | 0 | 9.7 | 1.4 |
| 1 in 5 | 1 | 19.7 | 1.2 |

Interrupts a job: 1.2 on a clean card, 2.1 to 2.2 with losses; the single-block reader takes one a block, 74.
The suite now fails above 1.5 steps a job. The earlier host tests checked every byte but let the worker run as often as it
liked, so they could not show this.

The same evening step 1 (`a94f0d0e26c7`, the same driver without runs) played 143 s and 120 s of music in the two games with
no gap, against 57 s and 44 s here with 4 and 8. That clears SCI3 and leaves the runs.

**That the wait is the console's cause is an inference** from these numbers and the report pages; the fixed build's launch
is the proof.

## Test build `42158ee6183e`

`KUI-WinCE-Music-Runs-Gap-Fix-24DEC2026-1736-CST-42158ee6183e.zip`
(SHA-256 `84e3d47a1b90d31bc8cfe09ec8c1d0f3610715fc826862fea83186d2aa864e4a`), with the shipped files in `IF-NEEDED/`.
`ce-cdda-armada.kui` 136,996 bytes, payload CRC `474D0ACB`; `ce-cdda-wwp.kui` 137,620 bytes, `7CFF0AE5`. The low reader
is unchanged; worst stacks 544 and 548 of 2,000. 600 seeded lives (373,615,054 checks), all nine modules' linked checks and
launch preparation pass, and 24 of 24 shipped modules rebuild to their payloads. One launch of each game.

### Console result (24 December 2026)

| Report page | Armada (US) | World Party |
|---|---|---|
| Music read (SOURCE) | `C60C00`, 74 s | `2CE7C00`, 267 s |
| GAPS | 0 | 0 |
| ATTEMPT / PLAY / REFUSED / HR | 1 / 1 / 0 / 0 | 8 / 4 / 0 / 0 |

No fault in either. The failed build had 4 gaps in 57 s and 8 in 44 s. The owner: "the audio
sounded a lot better in the two controls". Armada's run was short. Interrupt time and the lowest reserve were not measured.

The report has one page in these builds: the history pages gave their room in the low reader to the slow refetch
(`KUI_ARMADA_CE_HISTORY_PAGES` 0). Its last line, `5S PER PAGE`, is left over.

## Seven US games, build `42158ee6183e`

`KUI-WinCE-Seven-US-Games-Gap-Fix-24DEC2026-1756-CST-42158ee6183e.zip`
(SHA-256 `f919293aef86317be87dcb2e3fceb6a5975eacb9b0a3922f7876e9be0e7d271a`). It replaces the old-reader ZIPs of these
games (their files are in `IF-NEEDED/`) and the withdrawn ZIP below. Host checked only.

| Module | Game | Bytes | Payload CRC | SHA-256 |
|---|---|---|---|---|
| `ce-cdda-018e747e54e5.kui` | Sega Rally 2 (US, MK-51019) | 137,908 | `D2292017` | `ef50f838996480f4...` |
| `ce-cdda-46d1ef5e8559.kui` | Q*bert (US, T40403N) | 137,636 | `8F09C54F` | `adb2cd12931a37b4...` |
| `ce-cdda-e4a5f96869ad.kui` | Tomb Raider Chronicles (US, T36812N) | 137,668 | `098EE7D6` | `7ac3dfcf55e23820...` |
| `ce-cdda-1e092410c41e.kui` | Midway's Greatest Arcade Hits 2 (US, T-9714N) | 137,620 | `04AEC764` | `d4efde5f59a29f95...` |
| `ce-cdda-70202952058f.kui` | NFL Quarterback Club 2001 (US, T-8115N) | 137,620 | `002F2FF8` | `12988d63f115e070...` |
| `ce-cdda-10a7d074a115.kui` | Urban Chaos (US, T36810N) | 137,620 | `5D9E11DE` | `13f628f080a284dc...` |
| `ce-cdda-c625a8811ab2.kui` | Spirit of Speed 1937 (US, T-8118N) | 137,620 | `3779B3B6` | `32a1e3b2f5ad6bb0...` |

## Seven more US games, build `f7383679069f` (withdrawn)

`KUI-WinCE-Seven-US-Games-New-Reader-24DEC2026-1711-CST-f7383679069f.zip`
(SHA-256 `d12198bfbbbcba7678ce1dd58fcf80a8240fd33c6662769983818e9d88d6b0d0`). It replaces the three ZIPs of
these games on the old reader (`52210230fbb2`, `1e8348ff85d5`, `c8991ff114b6`), whose files are in `IF-NEEDED/`. The owner
chose to test on the new reader once, without old-reader launches first.

| Module | Game | Bytes | Payload CRC | SHA-256 |
|---|---|---|---|---|
| `ce-cdda-018e747e54e5.kui` | Sega Rally 2 (US, MK-51019) | 137,492 | `ADFE5311` | `fb35149a8a29c6f2...` |
| `ce-cdda-46d1ef5e8559.kui` | Q*bert (US, T40403N) | 137,220 | `2EC191FE` | `73a38e8746629068...` |
| `ce-cdda-e4a5f96869ad.kui` | Tomb Raider Chronicles (US, T36812N) | 137,252 | `B78E1C43` | `eb43219db2b20c15...` |
| `ce-cdda-1e092410c41e.kui` | Midway's Greatest Arcade Hits 2 (US, T-9714N) | 137,204 | `D85ADD00` | `a97d23cdc244043d...` |
| `ce-cdda-70202952058f.kui` | NFL Quarterback Club 2001 (US, T-8115N) | 137,204 | `42DE26F0` | `b3cd22ac0bf25182...` |
| `ce-cdda-10a7d074a115.kui` | Urban Chaos (US, T36810N) | 137,204 | `D4348364` | `68d2efb6a333e1f0...` |
| `ce-cdda-c625a8811ab2.kui` | Spirit of Speed 1937 (US, T-8118N) | 137,204 | `F6CF3478` | `eab3949f2158f360...` |

Each passed the linked checks and K-UI's launch preparation with its real kernel (927,523 to 928,667 checks). A fault here
can be the game's kernel or the new reader; Armada and World Party run first because their old readers are proven.

## Not known

- A long Armada run on the fixed build. The model's timing is seeded, not measured.
- How often a real game leaves the card free long enough for a run. The run counters stay in memory and no page shows them;
  the report's interrupt time is the measure for now.
- How often a 60 KiB reception overruns on the console while the game is drawing.
