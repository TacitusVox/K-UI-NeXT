<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Re-Volt · Group E round 1b console results · 15 December 2026

**Startup and CD music passed on all three retail releases. Controller latency remains open.** The owner felt input lag on all three, similar to Suzuki, and noticed no sound problems. There was no further report of the round 1 fault 05.

The original notes with historical links are in the [Git bundle](../Source/KUI-CDDA.bundle) at `e47ba8ed1130` under `docs/evidence/cdda-group-e-round-1b/console-2026-12-15/`.

## Session and inputs

All five launch and report pairs name reader build `d485bb93f67b` and all five executable CRCs match the run sheet. Each slot has one complete report made up of two sectors after its launch sector. The remaining 95 slots are empty. The survey ID matches the package inventory.

- Survey ID `DAAD016B963EB1B45432F7BCAB83F5DD`. The original file is preserved losslessly in [STREAM.TXT.gz](STREAM.TXT.gz). Its uncompressed SHA-256 is `d71ee8bea423c6e87bb7c0815f29a347c69f588321dfc47e9006d4ea6e7b1bdb`.
- The delivered GUI and reader both use `d485bb93f67b`. The package path is `KUI/apps/games/retail-native-cdda.kui`, payload CRC32 `74721B53`. The launch records show SCI transport 1, reader 1, source 1 and flags 4. The run sheet calls for Background New, music On and Virtual VMU Off. There is no separate console GUI, path, payload CRC, card format or settings readback.
- [Decoder output](decoded.txt) comes from `python3 -I tools/toy_cdda_report.py` on the uncompressed survey. Durations use audio KiB converted at 176,400 bytes per second. Each timing uses the card counters at 781,250 ticks per second. The decoder's zero placeholders for omitted audio bus timers are unmeasured.

## Runs in actual slot order

The three rightmost columns give recorded audio card time in milliseconds. The last two use only heartbeats with a card visit. The run labels follow the sheet even though Japan was played before the US.

| Run | Slot | Release and product | BOOTCRC | Music (s) | Dry | Visits per heartbeat | Mean per visit | Mean per heartbeat | Peak per heartbeat |
|---|---|---|---|---:|---:|---:|---:|---:|---:|
| 1 | 000 | Re-Volt PAL (T8107D 50) | `73EB47AF` | 63.2 | 0 | 3.06 | 0.30 | 0.91 | 2.95 |
| 3 | 001 | Re-Volt Japan (T-8101M) | `778C5BF7` | 82.3 | 0 | 3.07 | 0.31 | 0.96 | 2.91 |
| 2 | 002 | Re-Volt US (T-8109N) | `070F7850` | 75.9 | 0 | 3.05 | 0.29 | 0.90 | 2.89 |
| C1 | 003 | Dave Mirra Freestyle BMX PAL (T8120D 50) | `94735121` | 116.0 | 0 | 3.03 | 0.31 | 0.93 | 2.94 |
| C2 | 004 | F1 Racing Championship PAL (17706D-50) | `69A8D955` | 70.1 | 0 | 3.91 | 0.31 | 1.20 | 2.97 |

Each Re-Volt recorded two PLAY commands, one PAUSE and active output at save. All five reports show zero ring restarts, underruns and dropped audio keys. The PAL run recorded one failed sector check during ordinary read-ahead. No read-ahead window was abandoned for an error or timeout. Japan and the US showed the same perceived lag without that event.

Both controls saved complete reports with music, consistent with the earlier A1 controls for these programs. The owner gave no separate input-latency rating for the controls. The report cannot identify race boundaries or prove a particular menu transition. Exit destinations, cache hits and launch timings were not supplied.

## Input response

Both Suzukis had reported lag before this change. Their controller records use family 2 and the Re-Volts use family 3. These take different startup locks and share early controller scheduling. The games also use different sound drivers. Vigilante 8 still felt delayed with CD music disabled. That comparison is specific to the earlier game.

In `src/loader/vmu_native_passive_hooks.S`, the completion hook masks interrupts around the C service before transferring control to the game's handler. In `src/loader/vmu_native_passive.c`, eligible controller replies can trigger reader service and music processing first. The card timer in `src/loader/toy_cdda_card.c` stops sampling before the final copy. It omits other service work and time between polls. A reply arriving too late for the game's next update could cost a frame. No report here measures that boundary, the frame rate or button-to-screen latency.

The most informative no-build comparison would be one US race on the same setup, using Standard loading, music Off and virtual VMU Off. This bypasses the resident path as a whole. A change in feel would justify timing entire controller completions, intervals between polls and their position in the video frame. No timing change, extra console run or publication is part of this record.

### Owner's follow-up, all options off

The owner reported a slight possible improvement in the requested US comparison, still too unresponsive. The test changed the complete reader path. It does not establish a cause or a duration. Defer input timing until after the compatibility work. Keep Re-Volt, Suzuki Alstare, Vigilante 8 Second Offense, Star Wars Demolition and F1 Racing Championship together for that later comparison.
