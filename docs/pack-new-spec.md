<!-- SPDX-License-Identifier: GPL-3.0-only -->
# The pack New reader (spec)

Status: **built and delivered with K-UI `3b35c985ca2e`, accepted on the console on 1 January 2027**
([evidence](evidence/pack-new/README.md)). Step two of [the pack route](pack-auto-route-spec.md), which the owner approved on
1 January 2027, and the cause of a slow movie that the owner reported on step one. Built on Opus 5.6 at high. **No
independent review was run.**

Tags: [console] an owner's result; [code]; [host]; [inference].

## 1. In short

- One file, `KUI/apps/games/retail-native-pack.kui`, for every listed pack disc with Background loading New (X). It is the
  standalone New reader `8ba142e721b5` with two switches, both 0 in every other reader:
  - `KUI_NATIVE_GD_WAVE_DMA`: DMA reads into the sound chip's memory, [as the pack reader has them](pack-sound-memory-dma-spec.md).
    Dreamcast Generator's start-up program needs it.
  - `KUI_NATIVE_STANDALONE_REBIND`: the card's interrupt also in the programs that the first one starts (section 2).
- To make room it has 64 map slots, not 128. It ends 12 bytes below its stack.
- Without the file K-UI takes the standalone New reader, or the pack reader for Generator's kind.

## 2. The interrupt after a hand-over

**What the owner saw.** Dream On 4 on step one: play was fine, but Sonic Adventure's opening movie ran at about 10 fps with
good sound [console].

**Why, probably.** New reads in the background by the serial port's interrupt. It enters itself in the SDK's interrupt table
of the program the stage checked. The program that a menu starts builds a table of its own, so from then on the interrupt
is gone and blocks move only inside the game's disc calls [code]. Quake III has the same point, and its movies were smooth
once K-UI's stub gave the reader each program's addresses [console]. That this is the movie's cause is an inference.

**The change**, `standalone_rebind()` in `src/loader/native_standalone_reader.inc`. At a disc call, when the route is not
ready and the reader is idle:

1. The live table's copy of the interrupt vector names the SDK's event word. That word ends the SDK's interrupt code, so the
   distance of a known layout gives the code's address.
2. The sum of that code's words, pointers left out, must be the layout's.
3. The handler in both serial slots must hold the same event word's first literal: it is the SDK's own default. A game's own
   handler is left alone.
4. The addresses are then published as the stage does it, and the reader's existing binder proves the whole copy word by
   word before it writes anything.

Otherwise reads go on as before, in the game's disc calls. Four layouts cover every program of the library that K-UI's own
search knows, and the early SDK's shape too. `tools/pack_rebind_layouts.py --check` derives them from programs.

## 3. Limits

- A program with an SDK outside the four layouts plays as on step one.
- 64 map slots: a badly fragmented copy is refused with the usual text.
- Not for discs off the list. Quake III (US) keeps its own way.

## 4. Checks

- `tests/test_pack_rebind.py`: the delivered file's own code on authored programs: bound again in all four layouts, and 91
  altered tables left unchanged. With program files it compares the result with K-UI's search.
- `tests/run_bgrun_demand.py --wave`: the sound rule on the reader with runs.
- `tests/test_games_pack_auto_route.py`, the gates of `Makefile.native-standalone-pack` and the byte check of
  `8ba142e721b5`.
