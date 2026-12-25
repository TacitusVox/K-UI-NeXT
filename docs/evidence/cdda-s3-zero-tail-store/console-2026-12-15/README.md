<!-- SPDX-License-Identifier: GPL-3.0-only -->
# S3 retained after six PAL launches

The owner chose to keep S3 on 15 December 2026. All six records name GUI
`ed3f706939ec`, CD music reader `0:/KUI/apps/games/retail-native-cdda.kui`
build `713ffc33dbcf`, payload CRC32 `E9CBD75C`, Background New (X) and
Virtual VMU Off. Each pair used the same path and executable size as its
[previous run](../../kui-launch-prep-speed/console-2026-12-15/README.md)
on `58dc682931a2`. All three first launches missed. All three repeats hit
and skipped extent and SDK discovery.

| PAL game | Previous GUI (ms) | S3 miss (ms) | S3 hit (ms) | Saved vs previous (ms) |
| --- | ---: | ---: | ---: | ---: |
| Dave Mirra Freestyle BMX | 11,324 | 12,417 | 9,229 | 2,095 |
| Star Wars Demolition | 10,744 | 11,849 | 9,185 | 1,559 |
| Vigilante 8 Second Offense | 11,211 | 12,486 | 10,165 | 1,046 |

Mean time to handoff rose by 1,158 ms on the first launch and fell by
1,567 ms (14.1%) on a hit compared with the previous GUI. Cleanup on a
miss took 805, 822 and 820 ms respectively. That phase includes publishing
the record. The log does not time the write separately. Vigilante 8 rebuilt
132,111 scan entries on a hit while the others built none. The measurements
do not establish time to title, music playback or gameplay.

All 14 block CRCs verified. The uploaded file SHA-256 was
`53d093fb266d23bf23789cff03aea4829e09e407a3114a5f802163173b81ac38`.
Its first eight blocks were byte-identical to the previous timing file.
The six new blocks are kept in the private S3 archive. Their SHA-256 is
`8d745d9914e7a27c9e6d4219257d334f8a7e8ba145d64cae086aa71ef742e9a4`.
