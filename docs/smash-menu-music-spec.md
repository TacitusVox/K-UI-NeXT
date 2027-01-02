<!-- SPDX-License-Identifier: GPL-3.0-only -->
# The music of Smash Pack's menu

Mike, 1 January 2027: "I want everything working for it", and "Sega smash pack doesn't have music in the menu". This adds the
menu's own music. Virtua Cop 2's CD tracks are another step; the Genesis games make their own sound.

## What the menu does

The menu plays one audio track of the disc, track 39 (21,051 sectors, 281 s), over and over through the drive, and ends it before
it starts a game. Beside it the menu reads one file of 135 KB. Its sound driver is AUDIO64 1.90.104 with the channel equal to the port;
the menu takes ports 0 to 63 in turn for its sounds and uses at most 174 KB of sound memory.

## What is added

| Part | Where | What it does |
|---|---|---|
| Player | `src/loader/smash_menu_music.c`, 1.4 KB, in the last 16 KB of memory (`8CFFC000`) | At each vertical blank it runs the menu's own handler, then reads up to 8 blocks of the track from the card and writes them into a ring of 1.5 s in sound memory (`100000`, `120000`). Channels 62 and 63 play it |
| Module | `src/loader/smash_menu_music_stage.inc` | After the menu has been verified: puts the player there, has the menu call it in four places (vertical blank, play, stop, leaving), ends the menu's heap below it, and keeps the menu's sounds to ports 0 to 61 |
| Card read | `src/loader/retail_async.c`, inside `KUI_SMASH_MENU_LOADER` | The raw read that loads a game's capsule may be asked not to keep a cut block as a fault, and to read without the DMA channel |
| K-UI | `map_tracks()` in `src/apps/games_retail.c` | The menu's map (48 places) takes the pieces of track 39 as well |

The games' own modules do not change. They and the menu module are one set by the build id in their headers, so the new menu
module carries the set's id there (`SMASH_SET_ID=cc81e63ca4d2`) and its own in its text, and its start-up compares K-UI's card config with the set's (`KUI_SMASH_SET_ID`); its CRC-32 tells it from the old one. When a game returns, the menu module starts anew with the same map, so the music returns too.

## When something does not fit

- The disc takes 43 places of 48. With track 39 in more than 5 pieces, or the data tracks in several, the menu starts as before,
  without music. The same holds when any of the eight places in the menu is not as expected.
- The menu's own read has the card: the music plays on from its ring for 1.4 s, then stops and goes on where it stood.
- A block is lost: it is read again at the next vertical blank.
- The sound chip's bus or the timer is not as expected: the music ends, the menu goes on.

## Checks

- `tests/test_smash_menu_music.py`: the production player over two laps of the track with every frame compared, with the two clocks up
  to 180 parts in a million apart, a track in three pieces, a busy card for 1 s and 3 s, lost blocks, a dead card, stop, leave and play
  again; and the stage's part: eight places changed and nothing else, 14 cases refused. With `--menu` it runs on the owner's own program.
- `tests/test_smash_menu_raw_batch.py`: the card read's two new ways beside the old ones.
- `tests/test_native_foreground_mapping.c`: the map with the one track, and without it where it does not fit.

Only the console can show whether the menu stays as smooth as it was: the reading takes time from every frame (estimated 4 to 5 ms of 16.7).
