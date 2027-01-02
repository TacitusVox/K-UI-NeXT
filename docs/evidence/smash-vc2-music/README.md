<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: Virtua Cop 2's CD music

For [the spec](../../smash-vc2-music-spec.md). Delivered with the Genesis start
([ZIP and files](../smash-genesis-start/README.md)).

- Module `7742280f651af5b9ae3139f84295de3d2dbe6fef3145e21144beedaa675dc632`, 148,784 bytes,
  save helper of `687e542b`.
- `sh tests/run_vc2_music.sh OUT`: 80 games, 256,659,330 checks, 83,323,694
  frames equal to the disc's, 771 starts, 53,594 card receptions of which 9,174
  slow.
- `tests/test_vc2_music_start.py`: all 26 words of the kernel are as expected
  and are changed; the music's code starts from the linked module.
- K-UI's preparation with the delivered module writes `smash-vc2-music.bin` and
  fills its seed (`tests/test_smash_collection_end_to_end.py FOLDER`).

## Console, 2 January 2027, K-UI deb300738a2a: silent

The owner played the first beginner stage. The game ran well, without CD music.
The launch report names the module above.

Cause: the player used the sound bus only while the enable word (+0x14) of every
G2 DMA channel was 0. The game's `SNDCORE.DLL` (code at file offsets 0x2490 to
0x2504) writes the length without the bit that clears that word at the end, and
clears the word itself only right before its next transfer. After the first
sound effect the word is 1 for good. The start word (+0x18) is the one that says
a transfer runs; since `ecd2b26e` only that one is asked.

- The card model and the linked-module test now keep the word at 1. The old
  player fails both; the new one passes: 100 games, 309,665,332 checks,
  100,480,752 frames equal to the disc's.
- Module `47a58f71326f6c9d9bcf8bc99df66a8f261a77044efb2c3db088daa48f0ecfb4`, 148,784 bytes, same set and save helper.
- K-UI bf49d4932a9a, 4,038,212 bytes. `launch-timing.txt`'s profile line gives
  the audio tracks and their pieces on the card, or `VC2 none at ...`.
- ZIP `KUI-All-Tests-02JAN2027-0113-CST-bf49d4932a9a.zip`, [inventory](INVENTORY.json).
  On the console on 2 January 2027 through K-UI e253e01639cb: the owner heard the CD music; accepted.

## Where the game plays its tracks

From its code, not heard yet: its music routine takes a number and plays disc
track number + 2. Its own list for the sound test has 17: 3, 5 and 10 to 24
(disc tracks 5, 7 and 12 to 26). A stage takes its tracks from its script; other
screens ask for 2, 3, 5, 11 and 24 by number. Disc tracks 8 to 11 and 27 to 38
last 8 seconds or little more each.
