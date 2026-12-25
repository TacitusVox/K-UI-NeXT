# Freestyle Scooter (PAL): the game clears the reader's memory (study)

9 December 2026 (CST). Study only; no build. Two passes:

- **First pass.** The owner asked for it ("might as well knock out one
  more thing that we'd otherwise have Fable do"). The cause was not found.
- **Second pass**, at maximum effort. The owner asked: "I want you to try
  again on max reasoning. If you can't figure it out we'll shelve this for
  Fable". The cause is found. This page gives the second pass. "What the
  first pass got wrong" is near the end.

The console result is in [cdda-e1-round.md](cdda-e1-round.md), "Freestyle
Scooter".

Tags: [program] the game's machine code, read statically; [code] this
repository; [console] the owner's reports and video; [inference].

## Result in short

- **The cause:** at start, the game writes zeros over `8C004100`–`8C007FFF`
  [program]. Every K-UI reader that can launch it keeps its code and its
  state in `8C004000`–`8C007FFF` [code]. So the game wipes the reader.
- **Then:** the game's next disc call goes into the wiped reader. The
  console restarts with no page [inference, from the program and the code].
- **It matches everything seen:** every route restarts, no page shows, no
  `LOW AREA PUT BACK` line shows with CD music On, and about 2.5 s of black
  comes first. See "Why it fits".
- **Fix (specified 9 December, nothing built):** the readers' stage edits
  this one program before the hand-over, so the clear never runs. That is
  one 2-byte change, in a new per-game list beside the TV 60 Hz list. The
  game uses that memory for nothing else [program]. Spec:
  [freestyle-low-keep-spec.md](freestyle-low-keep-spec.md). Other games
  that write there: [low-area-sweep.md](low-area-sweep.md).
  *Corrected 25 December 2026:* the game does write there again. It writes a
  zero to a random place in that memory at every screen refresh
  ([study](cdda-freestyle-study.md)).

## The owner's answers (9 December)

- The PC emulator check: declined ("Don't really want to").
- Standard (Background loading Off, CD music Off): "No difference from the
  video I uploaded, basically." So: black, then the console's start-up
  screen, and no page [console].

## The game

- IP.BIN: product `T40214D 50`, version V1.000, area `E`, `SEGA KATANA`.
  Bytes `F0`–`FF` are spaces (0x20). [program]
- `1ST_READ.BIN`: 849,824 bytes, CRC32 `E3BBD1F1`, SHA-256
  `b93aa97ddd23016fa8b9b9d59e14792e10f38ffa36747e86b381abac4aabec9c`,
  loaded at `8C010000`. The engine is Titanium Studios' TSLib
  (`TSLibInit.c`). No other program in the 426 uses TSLib. [program]
- The disc has 12 tracks. Data track 3 holds the boot area. Audio tracks
  4–11 lie in the high-density area. Data track 12 (from LBA 438,877)
  holds the files: `1ST_READ.BIN` at 548,585 and `AUDIO64.DRV` (18,608
  bytes) at 526,427. Many discs that K-UI runs have this layout. [program]

## What the program does at start [program]

1. **Entry `8C010000`:** sets the cache control register, then fills
   `8C00C000`–`8C00F400` with "SEGA". K-UI already allows this fill
   (`retail_loader_layout.h`).
2. **Clear and copy:** both ranges are high, `8C160CD4`–`8C1C0D00` and
   `8C057340`→`8C058860`. Nothing is written in the low area before
   `main`.
3. **Library table walk:** `8C044616` registers library handles between
   "Lib Handle Start" and "Lib Handle End". Then it calls `main` at
   `8C06B660`.
4. **`main` → system set-up `8C0A4CC0`**, in this order:
   - It picks the video rate from the cable and region (`8C045332`): VGA →
     60 Hz. Otherwise one region value gives 50 Hz and the rest give 60 Hz.
   - It blocks interrupts and runs the SDK hardware set-up (`8C047488`).
   - **It sets up its heap:** `8C0B11A0`, called at `8C0A4DF0` (pool
     `8C1C0D20`, 14,938,848 bytes). This is the game's first heap call.
   - Other SDK set-ups, then interrupts on again.
   - It runs the disc set-up (`8C0A4C00` → `8C043516`) up to 8 times. If
     the set-up reports error −23 or −33, or fails all 8 times, the game
     asks for the console's menu.
   - It loads the sound driver (`8C0A5180` with `audio64.drv`). If the load
     fails, the game asks for the menu.
5. **`main` → TSLib set-up `8C0A47A0`** (called at `8C06B6A2`):
   - **First, the clear** (next section).
   - Then 15 checked set-ups (14 routines; `8C0A54E0` runs twice). On a
     failure it logs `TSLibInit.c` with a line number (63 to 116) and
     returns 0. Then `main` asks for the menu.

Every menu request goes to one routine, `8C045384`. It checks byte
`8C0080FC`. If that byte is not 1, it calls the console's menu vector
`8C0000E0` with R4 = 1. K-UI puts the disc's own IP.BIN at `8C008000`
(`KUI_RETAIL_IP_ADDRESS`, `retail_stage.c`) [code], and that byte is 0x20
there [program]. So these exits are ordinary menu requests. Every reader
catches one and shows a page for about 15 s before it restarts (`RET` on
the native readers, `GAME RETURN` on Standard; `kui_retail_menu_return`,
`retail_resident.c`) [code]. No page showed, so these exits were not
taken [inference].

## The clear [program]

| Where | What |
|---|---|
| `8C0A47A2`–`8C0A47AA` | The TSLib set-up's first step. It reads the word 12 bytes into a record at `8C0DE134` and calls it |
| `8C0DE134` | The record: `8C0AA7C0` (a routine that zeroes one word), the text `NUCLEAR`, `8C0A4760`, a start counter, `0x8F596` |
| `8C0A4760` | Calls `8C0B1994` with `8C004100`, 0 and `0x3F00` (the call is at `8C0A476C`) |
| `8C0B1994` | A byte fill: it writes the value into each of the count bytes. A count of 0 writes nothing |

- So the game writes zeros over `8C004100`–`8C007FFF` on every start, with
  no condition.
- It leaves `8C004000`–`8C0040FF` alone. In the same library, a routine at
  `8C0ADA00` compares `8C004020` with the text "Katana Debug Adapter".
  Nothing calls that routine. So the area seems to belong to a development
  kit's debug adapter [inference]. On a retail console it is free, which is
  why K-UI uses it.
- **Nothing else in the program touches `8C004000`–`8C007FFF`.** Every
  4-byte-aligned word of the program was checked for an address in that
  range, in its cached (`8C`), uncached (`AC`) and physical (`0C`) forms.
  Code that builds a `8C00`/`AC00` address with shifts was searched for
  too; the only one is `AC000010` in the SDK handler. The hits [program]:
  *Corrected 25 December 2026:* one more write exists. The game works its
  address out, so this search could not see it
  ([study](cdda-freestyle-study.md)).
  - `8C004100`: the clear.
  - `8C004020`: the debug-adapter check, never called.
  - `AC004000` (3 words), the SDK's calls to a debugger. In the exception
    stub the word is never loaded (`8C0478C0`). The interrupt stub
    branches past its call (`8C0478D0`). The third copy (`8C047928`) is
    never referenced.
- The program's other low addresses are the system vectors
  `8C0000B0`–`8C0000E0`, and a read-only scan of `AC000000`–`AC003FF8` for
  two 10-byte firmware patterns (`8C0A2740`). Both lie below the reader.
- Not traced: addresses computed at run time from other values. Nothing
  read suggests one.

## Where the readers live [code]

- Native readers are built low by default: `KUI_RETAIL_LOW_RESIDENT` is 1
  unless a trace build asks otherwise (`Makefile.dc:422`). Only the Windows
  CE builds keep the old place at `8C008300`.
- The low linker script puts the reader at `8C004000` and checks it
  (`ASSERT(_start == 0x8c004000)`, `src/loader/retail_resident_low.ld`).
  Code, data and the guarded stack end between `8C007D00` and `8C008000`,
  by build (`include/kui/retail_loader_layout.h`).
- The reader points the disc vector `8C0000BC`, the entries `8C0000C0`,
  `8C001000` and `8C0010F0`, and the menu vector `8C0000E0` at its own code
  there (`install_hook`, `src/loader/retail_resident.c`).
- The files agree. Words that point into `8C004000`–`8C007FFF`:

| File | SHA-256 | Words |
|---|---|---|
| `retail-physical.kui` (Standard, Virtual VMU Off; distribution copy) | `fa0ef2183584…` | 703 |
| `retail-boot.kui` (Standard, Virtual VMU On; distribution copy) | `d9490ec629cf…` | 651 |
| `retail-native-cdda.kui` (the E1 reader, `36d3b303a1cd`) | `d7defb965bc6…` | 987 |

- So the clear removes all but the first 256 bytes of every reader the
  owner tried: Standard, New with CD music Off, and New with CD music On.

## Why the console restarts with no page [inference]

- After the clear, the reader's entries lead into zeros, and its state is
  zero.
- The game's next disc call enters there. With CD music On, the reader's
  serial and heap entries are there too.
- A zero word is not a valid SH-4 instruction, and a zero address leads
  into the boot ROM. A CPU fault goes to the game's own SDK handler
  (`8C0475A0`), which jumps to the system return `AC000010`: a restart.
  Monaco's study describes the same handler
  ([cdda-kanon-monaco-diagnosis.md](cdda-kanon-monaco-diagnosis.md), "Why
  the restart shows nothing").
- The reader's pages need the reader's code, which is gone. So no page.
- Which instruction fails first was not found. It does not change the
  cause.

## Why it fits

| Seen | Why |
|---|---|
| Every route restarts [console] | Every route uses a low reader [code] |
| No page [console] | The code that draws the pages is wiped |
| No `LOW AREA PUT BACK` line with CD music On [console] | The put-back runs at the game's first heap call (`8C0A4DF0`). That is before the clear, so the low area is still whole then [program, code] |
| About 2.5 s of black, then the restart [console] | Before the clear, the game sets up its heap, the disc and the sound driver, all through the reader [program]. The time was not measured |
| The game runs from its own disc | Nothing lives in `8C004100`–`8C007FFF` on a disc boot. The game clears it every time [program, inference] |

## What the first pass got wrong

- "No low-area fill was found here other than the allowed 'SEGA' fill":
  wrong. The clear is called through a record, and the first pass did not
  follow that call.
- "A chain of 13 subsystem set-ups … line number (63 to 112)": the chain
  is the clear, then 15 checked calls with lines 63 to 116.
- "A fault the CPU cannot report": close. The fault is reported only to
  the game's own handler, which restarts.
- Its next steps: the PC emulator run is declined, and the Standard look
  is done (above).

## Fix direction (built 9 December; console result recorded)

The spec picks the call edit: [freestyle-low-keep-spec.md](freestyle-low-keep-spec.md).
Console result: [freestyle-low-keep-result.md](freestyle-low-keep-result.md).

- **Edit this one program before the hand-over**, so the clear never runs.
  The readers' stage already makes this kind of edit. The TV 60 Hz list
  matches a program by exact size and CRC, checks the bytes, then edits
  them ([pal-60hz-tv-catalog.md](pal-60hz-tv-catalog.md)).
- **The edit**, one of two (a spec would pick):
  - the call at `8C0A476C` (file offset `0x9476C`): `0B 41` (`jsr @r1`) →
    `09 00` (`nop`); or
  - the count at `8C0A4778` (file offset `0x94778`): `00 3F` → `00 00`.
    The fill then writes nothing.
- **Match:** 849,824 bytes, CRC32 `E3BBD1F1`.
- **Effect:** the game keeps the reader. It uses that memory for nothing
  else [program].
- **Reach:** the readers that carry the start-up fixes' list today:
  `retail-physical`, `retail-native-dual`, `retail-native-dual-a1`, the
  standalone, zso and lzo
  ([startup-fixes-every-reader.md](startup-fixes-every-reader.md), "As
  built"), and the CD music reader. `retail-boot` (Standard with Virtual
  VMU On) has no list [record].
- **Not known:** whether anything else stops this game under K-UI once the
  clear is skipped. For example, on the owner's US console the game picks
  60 Hz from the region [program]; whether this PAL program runs well that
  way is not known. Only a console run answers that.

## Not done, by the owner's rule on usage

- No build, no console run, no emulator run.
- Addresses computed at run time were not traced.
- The first failing instruction was not found.
- No sweep of the other programs in the 426 for the same kind of clear.
