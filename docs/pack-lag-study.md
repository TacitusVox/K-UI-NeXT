<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Why pack games lag, and Smash Pack's missing music (study)

1 January 2027, on Opus 5.6 at max, at the owner's word. Code, disc data and host runs; no build delivered, no independent
review. The owner had played Ready 2 Rumble (Generator Vol. 1), the Sonic Adventure demo (Dream On Collection 4) and Sonic
(Smash Pack) on K-UI `de6b722b12a8`: "all seemed to lag a little bit", and "Sega Smash Pack also had no music?"

Tags: [console], [code], [count] a host run or a read of disc data, [inference].
Numbers: [evidence/pack-new-route](evidence/pack-new-route/README.md).

## The lag

- **Cause: the pack reader** [code]. It reads only inside the game's own disc calls, with interrupts masked, and waits for
  every card block: up to 5 sectors a call, 8 to 9 ms of a 16.7 ms frame at its measured 1,758 µs a sector.
- The Sonic Adventure demo streams its music: some two dozen `.ADX` files and movies lie in its folder [count]. The full
  Ready 2 Rumble has sound-stream code [count]; that its demo streams too is an inference.
- **The standalone New reader keeps its background reads after a hand-over** [code, count]. Only its interrupt is lost. In the
  PC test without the interrupt, one call a frame, 16 sectors take 3 calls and 62 of 64 blocks arrive in the background; 64
  sectors take 7 calls and 254 of 256. The pack reader waits for all of them.
- On the console: Quake III's match start is 8 s on New and 12 s on the pack reader, its movies smooth against jittery;
  Unreal Tournament (US) plays on the standalone New reader after its launcher.
- New's check accepts the first program of all 28 Dream On discs and of the Fur Fighters and Dead or Alive 2 disc [count].
  With CD music Off, K-UI gave 27 of the 28 that reader already; step D had moved them to a slower one.
- Generator needs the sound-memory rule of [11 December](pack-sound-memory-dma-spec.md), which New does not have. A size
  trial with the rule and 64 map slots linked: 428 bytes left below the stack, 64 bytes of stack margin.
- Some Dream On discs hold demos made with Windows CE, which a native reader cannot start [count: file lists].

## Sonic in Smash Pack

- The Genesis games are ROM files for the emulator `MDE_US.BIN`; Sonic's 512 KiB are read once, at its start. Streaming is
  not a cause.
- The disc's own launch line asks the emulator for frame skipping in Sonic (`SKIP1`, `src/core/smash_native_menu.c`). Part
  of the lag is the original's. Whether the virtual card's worker adds to it is not known; the next round compares.

## The music

- The disc has 36 CD tracks. Its menu plays one of them, track 39, in a loop (corrected on 1 January 2027 from the program); the CD music reader played them on 11 December [console].
- The ten Genesis games make their own sound. None of the Smash modules has a CD player, so the menu is silent.
- Music with working games needs the CD music reader to hand over as the Smash menu module does. That is a new module.

## Settings

With Virtual VMU Off, Genesis games started from the menu on a plain low reader in about 8 s on 5 November, against 30 s with
it On [console: [accepted progress](accepted-progress.md)]. Step D's refusal had taken that away. Virtua Cop 2 and Sega Swirl
are Windows CE programs; only Smash Pack's own modules start them.
