<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Disc reads into sound memory: a rule for the foreground reader (spec)

Status: **written spec, 11 December 2026. Documentation only. Nothing here
is built for delivery. A throwaway prototype was built in a scratch copy to
measure space and stack, then removed. No console run.**

The owner, 11 December 2026: "Do the sound-memory spec first on Fable".

Written on Fable at max effort, ultracode off, in one session with no
subagents. **No independent review was run.**

It follows the round 0 result in
[pack-route-layer1-spec.md](pack-route-layer1-spec.md).

Baseline:
- Source: this branch at `674d1c1c` (Main `2a1679b4` plus documents).
- The round 0 reader: `retail-native-foreground.kui`, build `f78c66b3511e`,
  73,392 bytes, from `Makefile.native-standalone-foreground`.
- K-UI `1ea24df141e9`, `installed` in `docs/gui-lines.json`.

Tags: [code] this repository's source; [count] a host count or run;
[console] an owner's console result; [record] earlier docs; [public] a
public source read in this session (KallistiOS, Flycast); [design] a choice
this document makes; [inference].

## In short

- **The rule** [design]: one new build switch for the foreground reader.
  With it, a DMA read whose whole destination lies in the sound chip's wave
  memory (`00800000..009FFFFF`) is accepted, and its bytes are written
  there under the bus rules this project already proved on the console.
- **What the round answers:** does Dreamcast Generator go on once that read
  is served, and is its sound right?
- **It does not fit where round 0's reader lives** [count]. The rule costs
  336 bytes of code and 4 of data; 160 are free. The new build therefore
  uses the placement the Smash collection's reader already runs in, with
  its stack ending at `8C008000` [design, record].
- **Round 0's reader keeps its bytes** [count]. With the switch off, the
  prototype's source built the same module, byte for byte.
- **What a real console does with this request is not established**, and
  the public notes point both ways ([section 1](#1-the-request-and-what-is-not-established)).
  The rule serves the request as written. That is right if the console
  does the same, and close to harmless if it does not.
- **One console round**: Generator, with Quake III and an ordinary game as
  the check on the new placement.
- **A correction to the earlier record**: round 0's reader has no
  video-memory rule and no stream reads. Those belong to a different
  build ([section 9](#9-correction-to-the-earlier-record)).

## 1. The request, and what is not established

### 1.1 The request [console]

Generator's page on round 0's reader:

```
GD STOP
FN CMD          00000000 00000011
LBA COUNT DEST  0003879C 0000000A 00900000
```

A DMA read of 10 sectors (20,480 bytes) from disc sector 231,324, aimed at
`00900000`. The sound chip's wave memory is `00800000..009FFFFF`, so the
read is aimed 1 MiB into it.

### 1.2 Why the reader refuses it [code]

In round 0's reader the destination of a read is checked by `guest()` in
`src/core/retail_gd.c`. It accepts main RAM only, by any of its three
addresses (`0C`, `8C`, `AC`). Anything else ends as "destination refused".
The plain reader has the same check.

Admitting the address would not be enough. `start()` in
`src/loader/retail_async.c` rebases every destination into main RAM
(`(destination & 0x00ffffff) | 0x8c000000`), so the bytes would land at
`8C900000`, in the game's own memory.

### 1.3 What a real console does: three candidates

| | Candidate | For it | Against it |
|---|---|---|---|
| A | The bytes land in wave memory, as asked | The address is round, 32-byte aligned and inside the window. The count equals the whole sectors of `AUDIO64.DRV`, a sound driver on this disc (20,668 bytes is 10 sectors and 188 bytes) [inference from record sizes]. Flycast writes a disc DMA to whatever address it names [public: `gdromv3.cpp`] | The range register below |
| B | The console's own range check stops the transfer, and the program goes on without the data | The drive's DMA has an address-range register. The firmware's value for it is `0x8843407F`, and KallistiOS has a routine, `unlock_dma_memory`, that rewrites the firmware's two copies to `0x8843007F` [public]. The two fields are `40` and `7F`; `00900000` is megabyte 9, outside them if they are megabyte numbers in any plain sense [inference] | The disc shipped. A read the console drops would have to be one the program can do without. How the two fields are read is itself unsure: KallistiOS's note on the sibling register for G2 DMA gives a formula that its own example contradicts [public] |
| C | The request only arises under K-UI: something earlier went differently and sent the program down a path a console never takes | Cannot be excluded from the page alone | The address and count look deliberate, not like a damaged pointer |

None of the three can be ruled out from here. Flycast does not model the
range register [public: `sb.cpp`], so an emulator run cannot settle it.

### 1.4 The choice [design]

Serve the request as written (candidate A's behaviour).

- If A is true, the rule is exactly right.
- If B is true, the reader writes 20 KB the console would not have
  written. That is harmless where that part of wave memory is unused, and
  shows as wrong sound where it is used. The program gets "completed" for
  the read; what a console reports in that case is not known.
- The alternative, accepting the read and discarding its bytes, is right
  only under B. Under A it leaves a sound driver or its data missing, and a
  program that waits for its sound driver hangs with no page.

So serving it is the first round under every candidate. The result table
in [section 7.4](#74-reading-the-result) says what each outcome means.

### 1.5 Not established

- Which program on the disc makes the request, and which file sector
  231,324 belongs to. The records hold sizes and hashes, not positions.
- ~~Where Generator stopped in round 0.~~ Answered by the owner: "Generator
  stopped before its own menu" [console]. So the request comes while the
  disc's menu program starts, which fits a sound driver being loaded
  [inference].
- Whether a G2 DMA is running in that program at that moment. The rule
  refuses the write if one is ([3.3](#33-the-writer)).
- Whether any other disc makes this kind of request. Known need: this one
  disc.

## 2. The build

- **Base** [design]: round 0's reader, `Makefile.native-standalone-foreground`.
  Not its descendant `Makefile.native-ocram-bootstrap`: that one adds the
  cache-RAM bootstrap, CPU-virtual buffers, stream reads and the
  video-memory rule, and the round must change one behaviour.
- **Switch**: `KUI_NATIVE_GD_WAVE_DMA`, default 0, declared in
  `include/kui/retail_gd.h` beside the other selectors.
  - `#error` unless it is 0 or 1.
  - `#error` with `KUI_RETAIL_CE`, `KUI_NATIVE_GD_MMU_BUFFERS` or
    `KUI_NATIVE_GD_LEGACY_STREAM`. With the first two the GD entry does
    not set `SR.BL` [code: `retail_resident.S`]. All three belong to the
    Smash reader's family, which has no room left.
  - `#error` in `retail_async.c` without
    `KUI_NATIVE_STANDALONE_FOREGROUND`. Only that reader delivers every
    byte inside a GD call ([3.3](#33-the-writer)).
- **Makefile**: a new `Makefile.native-foreground-wave`. It sets its own
  `BUILD` folder, includes `Makefile.native-standalone-foreground`, and
  adds `-DKUI_NATIVE_GD_WAVE_DMA=1` to `FLAGS`. `FLAGS` reaches the
  resident, the stage and the assembly, and all three need it: the stage
  checks the resident's end against the layout header at run time.
- **Marker**: an absolute symbol `__kui_native_gd_wave_dma` (value 1),
  emitted from `retail_async.c` as the other markers are. The linker script
  and the two build tools select the profile from it.
- **Capability record: unchanged** [design]. It still says Standard, 64
  slots, no lease, no flags, so the installed K-UI routes the module as it
  routed round 0's.
- **Build identity**: the default (the commit's first 12 digits).

## 3. The rule

The code below is the shape that was measured. The implementer may tidy
it, and must re-measure if it changes ([section 4](#4-space-and-stack-count)).

### 3.1 Admission

A new pure helper, `include/kui/retail_wave_dma.h`, modelled on
`include/kui/retail_vram_dma.h`:

```c
static inline __attribute__((always_inline)) uint32_t kui_retail_wave_dma_map(
    uint32_t address, uint32_t bytes) {
    uint32_t segment = address >> 29;
    if(segment && (segment & ~1u) != 4u) return 0u;
    if((address & UINT32_C(0x1fe00000)) != UINT32_C(0x00800000)) return 0u;
    if(!bytes || ((address | bytes) & 31u) ||
       bytes - 1u > UINT32_C(0x001fffff) - (address & UINT32_C(0x001fffff))) return 0u;
    return (address & UINT32_C(0x1fffffff)) | UINT32_C(0xa0000000);
}
```

- Accepts the physical address or its P1 or P2 form (`00`, `80`, `A0`),
  the same alias rule as the video-memory helper.
- The whole span lies in the 2 MiB window. Address and byte count are
  multiples of 32, as a hardware DMA requires. Any count of 2,048-byte
  sectors passes; of 2,352-byte raw sectors, only even counts.
- Returns the uncached P2 address, or 0. It touches no memory.

In `request()` in `src/core/retail_gd.c`, the base profile's check becomes:

```c
        else if(
#if KUI_NATIVE_GD_WAVE_DMA
                !(cmd == KUI_GD_DMAREAD && kui_retail_wave_dma_map(destination, bytes)) &&
#endif
                !guest(s, destination, bytes, cmd == KUI_GD_DMAREAD ? 32 : 2,
                       KUI_RETAIL_MAP_VALIDATE))
            REJECT_REQUEST(KUI_RETAIL_GD_REJECT_DESTINATION);
```

`s->destination` keeps the address the program gave.

### 3.2 Keeping the view

In `start()` in `src/loader/retail_async.c`, before the rebase:

```c
#if KUI_NATIVE_GD_WAVE_DMA
    if(s->command == KUI_GD_DMAREAD &&
       (s->destination & UINT32_C(0x1fe00000)) == UINT32_C(0x00800000))
        e.destination = (s->destination & UINT32_C(0x1fffffff)) | UINT32_C(0xa0000000);
    else
#endif
        e.destination = (s->destination & 0x00ffffffu) | 0x8c000000u;
```

A main-RAM destination has `0C` in those bits, so it cannot match.

### 3.3 The writer

In `write_out()`, ahead of the map-and-copy:

```c
#if KUI_NATIVE_GD_WAVE_DMA
    if((e.destination & UINT32_C(0xffe00000)) == UINT32_C(0xa0800000)) {
        if(!e.failed) wave_write(e.destination + offset, bytes, count);
        return;
    }
#endif
```

and the writer itself:

```c
static bool wave_idle(void) {
    for(uint32_t polls = 10000u; polls; --polls)
        if(!(rd32(UINT32_C(0xa05f688c)) & 0x31u)) return true;
    return false;
}
static void __attribute__((noinline)) wave_write(uint32_t address, const uint8_t *bytes, uint32_t count) {
    static uint32_t word;
    uint32_t reason = 1u;
    for(uint32_t r = UINT32_C(0xa05f7814); r != UINT32_C(0xa05f7894); r += 0x20u)
        if((rd32(r) | rd32(r + 4u)) & 1u) goto refuse;
    reason = 2u;
    for(uint32_t burst = 0; count; --count) {
        word = word >> 8 | (uint32_t)*bytes++ << 24;
        if(++address & 3u) continue;
        address -= 4u;
        if(!(burst++ & 7u) && !wave_idle()) goto refuse;
        wr32(address, word);
        address += 4u;
    }
    if(wave_idle()) return;
refuse:
    R.shared.service.diag.last_destination = (address & ~3u) | reason;
    e.failed = KUI_GD_ERROR_IO;
}
```

`rd32` and `wr32` exist in this file for other profiles; their `#if` lines
gain `|| KUI_NATIVE_GD_WAVE_DMA`.

**The bus rules it keeps** [code, console: `src/loader/toy_pilot_bus.c`,
reused by `toy_cdda_survey.c` and `toy_cdda_output.c`]:

- 32-bit stores only, each at a 4-byte boundary. No read of wave memory.
- Interrupts blocked for the whole of it.
- Nothing is written while any of the four G2 DMA channels is enabled or
  started (`A05F7814` and `A05F7818`, then every `0x20` up to the fourth).
  A channel is never suspended.
- The bus's three FIFO bits (`A05F688C`, mask `0x31`) are clear before
  each burst of at most eight stores, and once more after the last.
- Each wait gives up after 10,000 polls.

**Where it differs from the pilot, and why** [design]:

- **Interrupts.** The pilot masks them around each burst and refuses a
  caller that already has `SR.BL` set. This reader's GD entry sets `SR.BL`
  and mask 15 before any work and keeps them until it returns
  [code: `.Lgd_common`, `src/loader/retail_resident.S`], and in the
  foreground build every byte is delivered inside a GD call. So the
  writer changes nothing in `SR`, and a program that calls the disc
  service from its own handler is not refused.
- **The DMA check runs once per delivered piece** (at most 512 bytes), not
  once per burst. With interrupts blocked for the whole call, no program
  code can enable a channel in between, and an enabled channel is refused
  outright.
- **No timer bound.** The pilot also limits each wait to 2 ms of TMU0.
  The reader does not own the program's timer, so the poll count is the
  only bound.

**Bytes into words.** The card delivers the read in pieces of up to 512
bytes, which can begin and end at any byte [code:
`kui_retail_cursor_feed`, `src/core/retail_cursor.c`]. They arrive in
order, each byte once. The writer shifts each byte into a word and stores
the word when its fourth byte arrives. The word survives between pieces in
a 4-byte static. It needs no reset: a request starts at a word boundary,
so four new bytes push out whatever a failed request left.

**Cache.** The stores go through the uncached P2 address. No cache work.

### 3.4 A refusal's page

A bus refusal sets `KUI_GD_ERROR_IO`, which ends on the "GD STOP" page
[code: `kui_retail_resident_dispatch`, `src/loader/retail_resident.c`].
The writer first replaces the page's DEST with the address of the first
word it did not store, with the reason in the low two bits:

| DEST on the page | Meaning |
|---|---|
| `00900000` (as the program gave it) | The request was refused before any write, or the card read failed |
| `A09xxxx1` | A G2 DMA channel was enabled or running. Nothing was stored in that piece |
| `A09xxxx2` | The bus's FIFO did not empty within 10,000 polls. Words below that address were stored |

FN on the page is the disc call during which it happened: 0 for the
request itself, another number for a later status or service call.

### 3.5 What stays refused

- A PIO read into wave memory. No known need.
- A span that begins outside the window or crosses either end.
- An address or byte count that is not a multiple of 32.
- Every other address below main RAM: the firmware, flash, the registers,
  the sound chip's own registers, the expansion bus, and the mirrors above
  `009FFFFF`.
- The `2xxxxxxx` form of the address.

## 4. Space and stack [count]

Measured on a throwaway prototype at `674d1c1c`, in a scratch copy that
was removed afterwards.

| | Round 0's reader | With the rule |
|---|---|---|
| Code (`.text`) | 11,744 bytes | 12,080 (+336) |
| Data without initial values (`.bss`) | 2,944 | 2,948 (+4, the word) |
| End of the low area | `8C007B00` | `8C007C64` |
| Stack | `8C007BA0..8C007D00` | `8C007EA0..8C008000` |
| Free below the stack | 160 bytes | 572 bytes |
| Deepest static stack | 232 + 64 of 336 | 232 + 64 of 336 |
| Module | 73,392 bytes | 73,728 bytes |

By function: `kui_retail_gd_dispatch` +64 (admission),
`kui_retail_resident_dispatch` +48 (`start()`), `write_out` +60,
`wave_write` 168. That is 340; the section grows by 336 after alignment.

**It cannot fit in the 160 bytes.**

- The first shape tried (356 bytes) failed to link in round 0's
  placement: "retail resident overlaps its guarded service stack". The
  shape above is smaller and still twice the room.
- A tighter shape (a FIFO wait before every word, looser address tests)
  needed 260 bytes: 100 too many.
- The same without the two dormant callback entries, which
  `Makefile.native-ocram-bootstrap` already leaves out: still 36 too many.

**The placement** [design, record]. The new build moves its low-area limit
to `8C007EA0` and its stack to `8C007EA0..8C008000`, the end of the
firmware area just below the program's `IP.BIN`. Nothing new is invented:

- The layout header already has this pair for the 128-slot standalone
  reader and for the video-memory reader
  (`include/kui/retail_loader_layout.h`).
- The Smash collection's reader is linked there
  ([vc2-vram-dma.md](vc2-vram-dma.md)), and the Smash route ran on the
  console on 11 December [console].

It is still a second difference from round 0's reader, beside the rule.
The round's two regression launches cover it
([7.3](#73-the-console-round)).

**Files the placement touches:**

- `include/kui/retail_loader_layout.h`: a block under the switch that
  sets `KUI_RETAIL_LOW_ASYNC_LIMIT 0x8c007ea0` and
  `KUI_RETAIL_LOW_HOOK_STACK 0x8c008000`, with a comment like its
  neighbours'.
- `src/loader/retail_resident_async_low.ld`: the stack bottom is
  `0x8c007ea0` when `__kui_native_gd_wave_dma` is defined too.
- `tools/native_standalone_symbols.py` and
  `tools/check_native_standalone_foreground.py`: the wave marker selects
  the `8C007EA0` / `8C008000` gates. The second also gains the new header
  and makefile in `SOURCE_FILES`.

**With the switch off, nothing moves** [count]: the prototype's source,
built with `Makefile.native-standalone-foreground`, gave the same module as
the untouched source, byte for byte (SHA-256 `9521a048...ef9706` at build
identity `674d1c1c7541`). `Makefile.native-ocram-bootstrap` was not rebuilt
in the prototype; [section 6](#6-checks-these-and-no-more) has the
implementer do it.

**The writer's logic** was also run as a small host model [count]: 3,000
random requests cut into random pieces of 1 to 512 bytes, some after a
request that left stray bytes in the word. Every byte landed, nothing
outside the span was touched, and no more than eight stores ran between
FIFO waits. The eight DMA refusals and the stuck-FIFO case stored nothing
and gave the page values of [3.4](#34-a-refusals-page). The model is not
repository code; the host tests of section 5 replace it.

## 5. Host tests

In `tests/test_retail_async_foreground.c`, under the switch, with a new
`--wave-dma {0,1}` option in `tools/run_native_standalone_foreground.py`
that follows `--vram-dma`: it passes the definition and requires each wave
counter to be zero with the switch off and positive with it on. A new make
target in `Makefile.native-foreground-wave` runs it with `--wave-dma 1`.

The test models the FIFO register, the eight DMA registers and 2 MiB of
wave memory behind the file's register hooks. `kui_retail_async_test_read32`
exists; the wave build adds `kui_retail_async_test_write32`.

| Case | Must hold |
|---|---|
| A 10-sector DMA read to `00900000` | Bytes exact. Guard bytes before and after untouched. Main RAM at `8C900000` untouched. Only 32-bit stores, at most eight between FIFO reads |
| The same through `80900000` and `A0900000` | The same |
| The first span of the window, and one ending exactly at `00A00000` | Delivered |
| Images whose pieces split at odd bytes: a track file offset that is not a multiple of 4, and a raw 2,352-byte track | Bytes exact |
| Refused at the request, nothing written: a span crossing `00A00000`; `007FFFE0`; `00A00000`; an unaligned address; one raw 2,352-byte sector; `20900000`; a PIO read to `00900000` | Request returns 0 |
| With the switch off: a DMA read to `00900000` | Refused, as today |
| Each of the eight DMA bits set | No store. The request fails with `KUI_GD_ERROR_IO`. `diag.last_destination` is `A0900001` |
| The FIFO never empties | No store. `A0900002`. Exactly 10,000 polls |
| The FIFO sticks partway | Stores stop at that word, and the page value names it |
| A card CRC failure and its retry partway | Bytes exact. No word stored twice |
| A failed wave read, then a good one | The second is exact |
| A main-RAM DMA read after a wave read | It lands in main RAM |

Never put a program's bytes in a test: authored data only.

## 6. Checks (these and no more)

From a clean checkout of the commit to deliver, which must contain Main.

1. `python3 tools/check_gui_lines.py --installed-has 8f35898a` (the
   foreground route is in the installed K-UI).
2. `make -f Makefile.native-foreground-wave` in a fresh `BUILD` folder.
3. `foreground-host-tests` (switch off; its counters unchanged) and the
   new wave host tests.
4. `foreground-launch-route-tests` on the wave module, and
   `python3 tools/check_native_standalone_foreground.py --build <BUILD>
   --report <BUILD>/artifact-proof.json --require-clean`. Record its stack
   figure and the linked end of the low area.
5. **Other modules keep their bytes.** Build
   `Makefile.native-standalone-foreground` and
   `Makefile.native-ocram-bootstrap` at the commit before the code change
   and at the code commit, all four with one fixed `BUILD_ID=` on the
   command line. Each pair of modules must have the same SHA-256.
6. `make test-game-vga`, and the check AGENTS.md asks of a native reader:
   the linked VGA catalog and hand-off in this module
   ([automatic-vga.md](automatic-vga.md)).
7. `python3 tools/stage_distribution.py --print-reader-inputs`; put the
   value in `config/distribution.json` in the code commit. The reader
   sources and a `Makefile.*` change, so the old value would stop the
   nightly staging.
8. Record the module's size, build, payload CRC32 and SHA-256.

If a step fails, stop and report. Do not widen the work to make it pass.
No emulator run is asked for: Flycast does not model the FIFO or the range
register, so it would say nothing about the console.

## 7. Delivery and the console round

### 7.1 Commits

1. One code commit: the helper, the switch, the three code points, the
   placement, the makefile, the two tools, the host tests, and
   `reader_inputs_sha256`. One behaviour.
2. One documents commit after the build: the module's identity and the
   check results, in this file.

### 7.2 Package

A manual-copy ZIP, named with the America/Chicago time and the module's
build, as round 0's was:

- `KUI/apps/games/retail-physical.kui`: the wave module under the plain
  reader's name.
- `README`: the steps of 7.3 in plain words. Its first line tells the
  owner to check the Diagnostics page's first line, which should show K-UI
  `1ea24df141e9`. Never ask for a photo of it.
- An inventory: the one changed file with its hashes; "every other file is
  left as it is".

No K-UI, no other module, no KUP, no user data, no program bytes.

### 7.3 The console round

1. Copy `KUI/apps/games/retail-physical.kui` from the card to the PC.
   Then copy the ZIP's `KUI` folder onto the card.
2. Cold boot. Virtual VMU **Off**.
3. For each disc: Background loading **Off**, CD music **Off**, RAM
   patches Off. The launch log should say "Foreground control selected".

| Disc | Do | Why |
|---|---|---|
| Quake III Arena | Start; reach the game | The known hand-over, now on the new placement |
| One ordinary game | Start; play a minute | Shows the new placement broke nothing ordinary |
| Dreamcast Generator | Go as far as it goes. In each game tried, listen for sound | The round's question |

4. For any stop: a photo of the page. Say whether Generator's own menu
   came up first, and which game was chosen.
5. Afterwards copy the saved `retail-physical.kui` back.

DreamOn 4 and Dorimaga are not asked for again. If the owner has a minute,
one game from either adds a second hand-over on the new placement.

### 7.4 Reading the result

| Result | Meaning | Next |
|---|---|---|
| Generator goes on and its sound is right | The read is served as the program expects (candidate A, or B where the bytes do no harm) | Record it. Whether the switch becomes part of the one foreground reader is the owner's call, with round 1 |
| Generator goes on, and sound is wrong or missing in the game that made the read | The bytes may not belong there on a console (B or C) | A study with that disc's file at sector 231,324 on hand (Fable, max) |
| "GD STOP", DEST `A09xxxx1` | The program had a G2 DMA enabled or running | A design decision about waiting for it (Fable, max). The rule itself is sound |
| "GD STOP", DEST `A09xxxx2` | The bus's FIFO did not empty | A bus study with the page's values (Fable, max) |
| "GD STOP", DEST `00900000` again, FN 0, CMD 11 | The rule did not act. Most likely the module on the card is not the new one | Check the launch log's module line before anything else |
| "GD STOP" with another destination or command | A different request this reader does not serve | A diagnosis of that one request (Fable, max) |
| A hang or restart with no page | Not readable from the console alone | A diagnosis with that disc's program on hand |
| Quake III or the ordinary game fails | The new placement, or the rebuilt reader | Stop. Compare with round 0's module before anything else |

## 8. Choices the owner can overturn

1. **Serve the read as written**, not accept-and-discard and not refuse
   ([1.4](#14-the-choice-design)).
2. **The larger placement** for this build. The alternative is to remove
   something else from the reader, which would be a second behaviour
   change.
3. **Stop with a page on a bus refusal**, not wait longer and not suspend
   the program's own DMA. The pilot's rule is "never suspend them".
4. **A separate build**, not a change to round 0's reader in place. Round
   0's module stays the comparison. Folding the two into one reader comes
   after a console result.
5. **DMA reads only.**
6. **The same one-file ZIP as round 0**, with no K-UI.

## 9. Correction to the earlier record

[pack-route-layer1-spec.md](pack-route-layer1-spec.md) said the low
foreground reader accepts DMA reads into video memory and the stream reads.
That is wrong for the module round 0 delivered [code, count]:

- `Makefile.native-standalone-foreground` builds a reader with **neither**.
  Its destination check is main RAM only, and its linked resident holds no
  video-memory symbol.
- Both belong to `Makefile.native-ocram-bootstrap`, which includes the
  foreground makefile and adds six more switches. The Smash collection's
  reader is built from that one.

What round 0 showed on the console stands, because it was measured there:
the delivered reader carried Quake III, an ordinary game, DreamOn 4 and
Dorimaga. Only the description of the reader was wrong. The earlier file
is corrected in place.

Two more lines there were too strong, and are corrected too:

- "The disc shipped, so the request most likely completes and the data
  lands where it was aimed." See [1.3](#13-what-a-real-console-does-three-candidates).
- "The video-memory rule needed a space audit for the same reason." That
  rule lives in the other build.

## 10. What does not change

- K-UI, its menus and its words. The installed K-UI is used as it is.
- The plain reader, round 0's reader, the Smash readers, the CD music
  reader, the updater, and every module's memory geometry except the new
  build's own.
- Round 1 of [pack-route-layer1-spec.md](pack-route-layer1-spec.md). It
  stands as written. If this rule is accepted, round 1 delivers the reader
  with the switch on, so that Generator is served.

## 11. Not measured

- **The bus on a console.** FIFO timing cannot be host-tested, and Flycast
  does not model it. The rule's bus behaviour rests on the pilot's console
  record, with the differences of [3.3](#33-the-writer).
- **The time it costs.** The stores and waits run inside disc calls with
  interrupts blocked, as the card transfer already does. Expected small
  beside the card read [inference]; not measured.
- **`Makefile.native-ocram-bootstrap` with the prototype's source.** Not
  rebuilt. By construction every change sits behind the switch or behind
  the new marker.
- **Which file the read belongs to.** A check that needs no build would
  say: list the owner's own Generator image and name the file that holds
  sector 231,324. It was not run; the image is not in this repository and
  must not be.

## 12. Model and effort for each step

| Step | Model | Effort | Ultracode |
|---|---|---|---|
| Build the rule from this spec, with its host tests, checks and ZIP | Opus | High | Off |
| Read a console result that matches a row of 7.4 | Opus | Medium | Off |
| Read a stop that 7.4 sends to a study | Fable (uses the owner's Fable usage; ask first) | Max | Off |
| Optional: name the file at sector 231,324 from the owner's image | Opus | Medium | Off |
| Round 1 of the layer 1 spec | Opus | High | Off |

## Delivery (11 December 2026)

Built on Opus at high effort, ultracode off, from clean source
`9e2427c951f6` (the code commit; `ed237b51` plus the rule).

`KUI-Pack-SoundMemory-Foreground-11DEC2026-1136-CST-9e2427c951f6.zip`,
SHA-256 `52e6bb398865b7fd5f1ca7219f8ae044f7f417d617c2336e5978eabc384828ff`.

- One file: `KUI/apps/games/retail-physical.kui`, 73,728 bytes, build
  `9e2427c951f6`, payload CRC32 `6a38d18e`, SHA-256
  `72c1e170155ca171c317d324c3ccaae0f1f8880b33ccf81bc59981ece3c57b78`.
- Linked geometry: low area ends `8C007C64`, stack `8C007EA0..8C008000`,
  deepest static stack 232 + 64 of 336. Capability record unchanged
  (Standard, 64 slots, no lease).

The owner's answers before the build [console]: round 0's reader was on the
card for the "both Off" runs of DreamOn and Dorimaga; Generator stopped
before its own menu.

### Checks [count]

| Step of section 6 | Result |
|---|---|
| 1. `check_gui_lines.py --installed-has 8f35898a` | PASS for K-UI `1ea24df141e9` |
| 2. `make -f Makefile.native-foreground-wave`, fresh `BUILD` | Built |
| 3. `foreground-host-tests` (switch off) and `foreground-wave-host-tests` | PASS both. Wave: 32 byte-exact wave reads (656,736 bytes), 14 with unaligned pieces, 2 CRC cases, 10 bus refusals, 13 refused requests, no main-RAM writes |
| 4. `foreground-launch-route-tests`; artifact check `--require-clean` | PASS both. The production launch code picks the module at `retail-physical.kui` |
| 5. Other modules keep their bytes, `BUILD_ID=000000000000` | `Makefile.native-standalone-foreground`: same SHA-256 before and after (`dff96e1a...16bc20`). `Makefile.native-ocram-bootstrap`: **does not link at the base commit either** ("retail resident overlaps its guarded service stack"; its low area ends `8C007EA4`, 4 bytes over). Its generated code and data were compared instead and are the same before and after. That failure is older than this change and was not investigated |
| 6. `make test-game-vga`; VGA in the stage | PASS. The stage's VGA symbols, sizes and catalog bytes equal round 0's build |
| 7. `reader_inputs_sha256` | Updated in the code commit; `tests.test_stage_distribution` passes |

Also run, because the shared test file changed: the OCRAM profile's host
tests (`--legacy-stream --mmu-buffers 1 --dma-stream 1 --pio-stream 1
--vram-dma 1`), `tests/test_sci_stream_repair_quarantine.py`,
`tests/test_smash_menu_raw_batch.py` and the VC2 late host tests: all pass.

No emulator or console run.

## Console result (11 December 2026)

The owner [console]: "Generator worked, as well as Quake III and King of
Fighters. With background loader off, though, it was kind of laggy/slow.
No stops to report."

| Disc | Module `9e2427c951f6`, Background loading Off, CD music Off | Result |
|---|---|---|
| Dreamcast Generator | | Worked, no stop |
| Quake III Arena | | Worked |
| King of Fighters (the ordinary game) | | Worked |

Read against 7.4: the first row. The read into sound memory is served,
and the new placement broke neither regression launch.

Not established:
- **The slowness.** The owner's answers, the same day [console]:
  "Generator and Quake III had some slowness. KOF was fine. Slow during
  play (slow to respond/felt slow). Round 0's reader was similar, I
  think." So it is during play, on the two pack discs, and not new with
  this rule [console, the owner's recollection]. Both readers read the
  card only inside the game's own disc calls (no background loading)
  [code]; a game that reads the disc while it is played waits for the
  card each time [inference]. Not measured; no phase was timed.
- Whether Generator's sound was right in every game tried; the owner
  reported no fault.
