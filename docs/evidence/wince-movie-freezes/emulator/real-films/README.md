<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Resident Evil 2's own movies in the emulator (1 January 2027)

The owner's disc 1 (US, T1205N V1.001): all 1,483 files at the places and sizes of the saved inventory, the program the same. Movies
480 x 224, 29.97 pictures a second, about 2.5 Mbit/s: title movie 30.2 s, first intro (the trucker) 140.3 s, second intro 97.3 s.

Flycast with the card model (`../model/`), now with as many errors in transmission as the console counted in its second launch: one in
22 blocks (`KSIM_XF=75 KSIM_XS=170`; console: 1,774 in 39,780). `r.sh` one run, `cal.sh` the title movie and `int.sh` the first intro
(put in the title movie's place by `intro.py`), each as shipped, corrected, and with the failed build's sound clock.

Pictures a second, the longest time one picture stood, and how long the sound ran dry:

| Processor factor | As shipped | Corrected | With the sound clock |
|---|---|---|---|
| **Title movie, whole** | | | |
| 0.6 | 29.8, 50 ms, 0 | 29.8, 50 ms, 0 | 23.4, 617 ms, 1.8 s |
| 0.65 | 23.3, 1,067 ms, 1.7 s | 29.8, 51 ms, 0 | 27.1, 784 ms, 0.7 s |
| 1.6 | 5.1, 2,903 ms, 4.0 s | 24.0, 84 ms, 0 | 2.0, 2,903 ms, 16.7 s |
| **First intro, its first 64 s** | | | |
| 0.6 | 29.6, 417 ms, 0 | | |
| 0.65 | 26.8, 1,168 ms, 1.6 s | 29.8, 51 ms, 0 | 27.2, 684 ms, 1.8 s |
| 1.6 | 5.9, 1,702 ms, 6.2 s | 24.6, 101 ms, 0 | 2.4, 3,453 ms, 44.7 s |
| **First intro, whole (139 s)**, 1.0 | | 29.7, 67 ms, 0 | |
| **Second intro, whole (96 s)**, 1.0 | | 29.7, 51 ms, 0 | |

The factor says how long the emulator takes for the game's own instructions; 1.6 was fitted on another game earlier. The console stands
near 0.6: there the title movie is smooth as shipped and the longer intro begins to break, as Mike saw at first. At that edge chance
decides which scene breaks. Mike's picture stopped at the trucker's scene, 48 s in; the emulator's holds come 20 s in.

Processor time in the title movie at 1.6, as shipped against corrected: the decoder 50 to 56% against 80%, the game's loop 34 to 40%
against 9%.

## In play

From power-on into the first street with the same button presses (`pad_play.txt`, `rate.py`): menus 60 pictures a second and play 30,
as shipped and corrected, with and without the card model.

## What the model does not do

- It did not show the scene at which the console stopped, and with the sound clock the console was bad from the first logo on, the
  emulator only from 12 s on at 0.6 and from the start at 1.6.
- The change lies in the disc's program here. That the reader makes it is checked apart (`../disc-change/`), and the console's second
  launch reported one place found, one changed, none refused for the failed build's entry of the same table.
