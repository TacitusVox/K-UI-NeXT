# Freestyle Scooter (PAL): restart about 2.5 s after the hand-over (study)

9 December 2026 (CST). Study only; no build. The owner asked for it
("might as well knock out one more thing that we'd otherwise have Fable
do"). The console result is in [cdda-e1-round.md](cdda-e1-round.md),
"Freestyle Scooter".

Tags: [program] the game's machine code, read statically; [code] this
repository; [console] the owner's reports and video; [inference].

## Result in short

- **The cause is not found.** Static reading ruled out the likely causes
  below, but it did not find the instruction that restarts the console.
- **It is not the game's own "return to menu" request.** On these readers
  that request shows a `RET` page for about 15 s before the restart. The
  video shows no page.
- **The likeliest remaining kind** is a fault the CPU cannot report, which
  makes it reset [inference]. Monaco's restart before the hook put-back was
  this kind. Which fault, and where, is not known.
- **Next step:** one look on the console, with no build, and a check the
  owner can run on a PC emulator. See the last section.

## The game

- IP.BIN: product `T40214D 50`, version V1.000, area `E`, `SEGA KATANA`.
  Bytes `F0`–`FF` are spaces (0x20). [program]
- `1ST_READ.BIN`: 849,824 bytes, SHA-256 `b93aa97d…bec9c`, loaded at
  `8C010000`. The engine is Titanium Studios' TSLib (`TSLibInit.c`). No
  other program in the 426 uses TSLib. [program]
- The disc has 12 tracks. Data track 3 holds the boot area. Audio tracks
  4–11 lie in the high-density area. Data track 12 (from LBA 438,877)
  holds the files: `1ST_READ.BIN` at 548,585 and `AUDIO64.DRV` at 526,427.
  Many discs that K-UI runs have this layout. [program]

## What the program does at start [program]

1. **Entry `8C010000`:** sets the cache control register, then fills
   `8C00C000`–`8C00F400` with "SEGA". K-UI already allows this fill
   (`retail_loader_layout.h`).
2. **Clear and copy:** both ranges are high, `8C160CD4`–`8C1C0D00` and
   `8C057340`→`8C058860`. Nothing else is written in the low area before
   `main`.
3. **Library table walk:** `8C044616` registers library handles between
   "Lib Handle Start" and "Lib Handle End". Then it calls `main` at
   `8C06B660`.
4. **`main` → system set-up `8C0A4CC0`:**
   - It picks the video rate from the cable and region (`8C045332`): VGA →
     60 Hz. Otherwise one region value gives 50 Hz and the rest give 60 Hz.
     It returns only 0, 1 or 2, so its exit branch for 3 or more is never
     taken.
   - It runs the disc set-up (`8C0A4C00` → `8C043516`) up to 8 times. If
     the set-up reports error −23 or −33, or fails all 8 times, the game
     asks for the console's menu.
   - It loads the sound driver (`8C0A5180` with `audio64.drv`). If the load
     fails, the game asks for the menu.
5. **`main` → TSLib set-up `8C0A47A0`:** a chain of 13 subsystem set-ups.
   On a failure it logs `TSLibInit.c` with a line number (63 to 112) and
   returns 0. Then `main` asks for the menu.

Every one of these failures goes to one routine, `8C045384`. It checks
byte `8C0080FC`:
- If that byte is 1, the routine goes another way.
- If not, it calls the console's menu vector `8C0000E0` with R4 = 1.

K-UI puts the disc's own IP.BIN at `8C008000` (`KUI_RETAIL_IP_ADDRESS`,
`retail_stage.c`) [code], and that byte is 0x20 there [program]. So every
one of these exits is an ordinary menu request.

## Why the video rules out the menu request

- The CD music reader `36d3b303a1cd` is built with
  `KUI_VMU_NATIVE_BACKGROUND=1` and `KUI_NATIVE_SDK_SCI_STRUCTURAL=1`
  (`build/e1-new/toy-suite-config`). It is not a `KUI_TOY_SUITE_ASYNC_DEMAND`
  build (mode 66). [code]
- In that build the reader catches a menu request
  (`kui_retail_menu_return`, `retail_resident.c:1105`). It draws a `RET`
  page with the `FN CMD` and `LBA COUNT DEST` rows. It holds the page for
  900 frames (about 15 s), then restarts. [code]
- Kanon showed this page on New earlier ([cdda-kanon-monaco-diagnosis.md](cdda-kanon-monaco-diagnosis.md)).
  [console]
- The video shows about 2.5 s of black, then the console's start-up
  screen, and no page. [console]

So the game did not reach its menu request, or the request never reached
the reader [inference].

## What is left [inference]

- **A fault the CPU cannot report.** On the SH-4, a fault raised while
  faults are blocked (inside a fault or interrupt handler, or with a handler
  table that has been overwritten) resets the CPU. The console then starts
  again with no page. Monaco's restart before the put-back was of this kind:
  its own start-up filled the reader's hook with 0xFF.
- **No low-area fill was found here** other than the allowed "SEGA" fill.
  Not checked:
  - the game's interrupt and fault handler set-up. The program reads the
    handler base (VBR) in at least six places and adds its own handlers
    (`8C03A042` and others). Where those handlers go, and what K-UI leaves
    in the handler base at the hand-over, were not compared.
  - the 13 TSLib set-ups one by one.
  - the work done during the 2.5 s of black.
- **The game itself on a US console.** The game reads the console's region
  and picks its video rate from it. Whether this PAL disc starts on an NTSC
  console at all, outside K-UI, is not known. A web search found nothing
  either way. Sega Retro could not be fetched from this session.

## Not done, by the owner's rule on usage

- No build, no console run, no emulator run.
- The handler-base comparison and the per-step TSLib reading above. Each
  could take a long session of static reading with no certain result.

## Next step (none started)

1. **On a PC, at no usage cost:** run the owner's own disc image of the
   game in an emulator set to a US console (for example Flycast with a US
   BIOS). If it restarts there too, the game does not start on a US console
   and K-UI is not the cause. If it starts, the fault is K-UI's.
2. **On the console, no build:** start the game with Background loading
   Off (Standard) and CD music Off, and say whether a page appears before
   the restart. If one does, a photo of it, with its `FN CMD` and `LBA
   COUNT DEST` rows, shows the game's last disc call.
3. **Only if 1 shows a K-UI fault and 2 shows no page:** a diagnostic
   reader that leaves a record in memory the console's start-up does not
   clear, for K-UI to read on its next start. That is a design question for
   the strongest model, and would use the owner's Fable usage.
