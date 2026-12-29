<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Which other games write over the readers' low area (sweep)

Status: **static sweep, 9 December 2026, 11:17 CST. No console run, no
build.** Asked by the owner: "once the spec is fixed, do a look through
the other 425 programs for the same kind of fill".
Evidence: [evidence/low-area-sweep-2026-12-09](evidence/low-area-sweep-2026-12-09).

## Result in short

- **The same kind of fill: Rush 2049, three programs.** Each clears the
  whole of `8C004000`–`8C007FFF` at start, then keeps its own data there
  [program].
- **Worse: the Shenmue programs, 13.** Their first instructions copy their
  own start code over `8C004000`–`8C007EFF` and run it [program].
- **No other program writes there** that this sweep can see. The SDK's
  debug calls to `AC004000` are skipped, unused or behind a flag. The rest
  are reads or data that only looks like an address.
- **Neither Rush 2049 nor Shenmue can be fixed the Freestyle way.** Both
  need the area for themselves. Skipping one instruction is not enough
  [inference].

## What was swept [program]

- The 426 boot programs of the CD audio corpus
  ([cd-audio-corpus-2026-11-20](evidence/cd-audio-corpus-2026-11-20)):
  the 425 others, plus Freestyle Scooter as the known case. Every file's
  SHA-256 matched the corpus record.
- **Words:** every aligned 32-bit word whose value points into
  `8C004000`–`8C007FFF`, in the `8C`, `AC` and `0C` forms.
- **Code:** every PC-relative `mov.l` that loads such a word. The register
  is followed for up to 40 instructions, through plain register copies. Each
  use is marked as a store through it, a read through it, a call that takes
  it as an argument, or a jump into it.
- **By hand:** every program with a store, a call argument or an unclear
  jump was read in the disassembly (table below).

| | Count |
|---|---:|
| Programs with at least one such word | 309 |
| Words | 2,914 |
| Words loaded by code | 1,654 |

## What the programs do with the area

| Class | Programs | What it means |
|---|---:|---|
| Clears the area | 4 | Freestyle Scooter (known) and Rush 2049 ×3<br>*Corrected 25 December 2026:* Freestyle has a second write into the area, with an address it works out. No other disc has one of that kind there ([study](cdda-freestyle-study.md)). |
| Runs its own code there | 13 | the Shenmue programs |
| Calls `AC004000` only in skipped or dead SDK stubs | 229 | the call is jumped over by a `bra`, or sits after an `rte` |
| Calls `AC004000` in functions nothing calls | 6 | Ready 2 Rumble Boxing ×6 |
| Calls `AC004000` only when a flag is set | 3 | Floigan Bros. ×2, Ooga Booga |
| Reads only | 10 | e.g. Quake III ×2, Monaco, Ecco ×3, GTA 2 ×2, NHL 2K ×2 |
| Data that only looks like an address | 44 | 35 with no code use; 9 read by hand (below) |

Overlapping fact: 77 programs read the byte or string at `8C004020`. It is
the SDK's check for a Katana debug adapter. It only reads.

## Rush 2049 [program]

| Program | Product | Version | Area | Bytes | CRC32 |
|---|---|---|---|---:|---|
| Rush 2049 (PAL) | `9D-0800-50` | V1.000 | E | 1,131,300 | `4567201C` |
| San Francisco Rush 2049 (PAL) | `T-9709D-50` | V1.002 | E | 1,122,692 | `21D65C79` |
| Rush 2049 (US) | `T-9707N` | V1.001 | U | 1,123,492 | `9E1F10AA` |

- At `8C010278`–`8C01027E` all three call `8C09BE04(8C004000, 0, 0x4000)`.
  `8C09BE04` is a byte fill. That clears all 16 KiB, including the first 256
  bytes that Freestyle leaves alone.
- Then the game uses the area as its own memory. Code loads `8C004000` 205
  times and `8C006000` 151 to 155 times, with stores through both.
- So a reader there is gone at the first disc call, as with Freestyle. And
  skipping the clear would not help: the game writes its own data there
  later.

## The Shenmue programs [program]

Shenmue (EU ×2, US ×2, JP ×3), US Shenmue ×2, Shenmue II (EU, JP), What's
Shenmue and Ys Game Works Vol. 1. The first 40 bytes are identical in all 13.

- `8C010000`–`8C010014`: copy `AC010100`–`AC013FFF` (16,128 bytes) to
  `AC004000`–`AC007EFF`, then `jmp AC004000`.
- So the game's own start code replaces the reader before anything else
  runs. Later code calls into it (`8C004058`, `AC004268`).

## Read by hand and found harmless [program]

| Program | What the words are |
|---|---|
| Jah Mong | a byte table at `8C098850` misread as code |
| Mortal Kombat Gold ×3 | words in data; two "calls" are data misread as code |
| NFL Blitz 2000 ×3 | the hit is inside a text string. The real start paints `8C00C000`–`8C00F3FF`, outside the area |
| Super Euro Soccer 2000 | a pointer table misread as code; its stub calls are skipped |
| Buzz Lightyear (`T13005D 05`) | two packed halfwords (`0x7800`, `0x8C00`) in a table stepping by `0x1400` |
| Quake III Arena ×2 | reads the byte at `8C004020` and compares it with `K`; its later store goes to a computed address |
| Monaco Grand Prix Racing Simulation 2 On-Line (PAL) | checks whether the code at `AC004000` or `AC008000` starts with `brk; rts`. Read only |
| Ready 2 Rumble Boxing ×6 | five functions call `AC004000`; no address word and no branch reaches them |
| Floigan Bros. ×2, Ooga Booga | call `AC004000` only when a word (`8C0E3DF4` in Floigan) is non-zero. Who sets it was not traced |

## Do these games reach a low reader today? [record]

Not checked against the installed K-UI `2ef39f4e2f3c`. Older records:

- **Rush 2049:** the US library table admits it on New without a virtual
  VMU ([library-compat-us.md](library-compat-us.md)); K-UI
  `4d4dcff77494` routes all three to the standalone reader
  ([cd-audio-corpus.md](cd-audio-corpus.md)). With CD music On, the E1
  trial puts them in group B, refused by the exit check
  ([cdda-ef-sizing-study.md](cdda-ef-sizing-study.md)).
- **Shenmue:** "Standard reader only" in the US library table; the dual
  reader under `4d4dcff77494`. With CD music On it has no family (group F).
- Every native reader the owner uses lives at `8C004000`
  ([freestyle-scooter-reboot.md](freestyle-scooter-reboot.md), "Where the
  readers live"). So on any route that starts them, both are expected to
  restart the console as Freestyle does [inference]. Not seen on a
  console.

## Limits of the sweep

- **Addresses built by arithmetic are not seen.** Only literal words are.
- **Uses more than 40 instructions after the load are not seen.** Stores
  through a second register made by arithmetic are not seen.
- **Only the boot program.** Code a game loads later from its disc, and the
  sound drivers, were not scanned.
- **Only `8C004000`–`8C007FFF`.** Not the system area below it, and not
  `8C008000`–`8C00FFFF`.
- **Who sets the NexGenOS flag** was not traced.
- **The 77 programs that read `8C004020`** see the reader's own bytes there.
  What each does with them was not checked beyond Quake III.
- Nothing was run, on the host or on a console.

## What it means for the Freestyle fix

- The low-area keep list stays a one-game list. No other program in the
  corpus has a clear that one edit can skip.
- Rush 2049 and Shenmue would need a reader that does not live in
  `8C004000`–`8C007FFF` while they run. Nothing is designed.
