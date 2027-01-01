# Picking up the Windows CE reader work

**The next step named at the end is done: [the study](wince-sofdec-sound-study.md) and [its spec](wince-sofdec-window-spec.md), 31 December 2026.**

Read 31 December 2026 from [`codex/wince-reader-handoff`](https://github.com/TacitusVox/K-UI-NeXT/tree/codex/wince-reader-handoff) at `094f567e`. That branch starts at `5b96ac29`, the previous end of this one, and changes readers only, not K-UI.
Its own [handoff](https://github.com/TacitusVox/K-UI-NeXT/blob/codex/wince-reader-handoff/docs/wince-handoff/README.md) is the source; this page holds what matters for the next step.

Checked here: its `verify.py --history` passes (156 files, 84 archives, 31 source versions replayed). The compiler, assembler and KallistiOS here are the versions its kits name. **Nothing was rebuilt or run.**

## Where it stands

| Reader | For | Console record in the handoff |
|---|---|---|
| `27923cdf4ae7`, `ce-boot.kui`, 104,552 bytes | CD music off, every game; faster check included; a smoother movie player where the known Quartz player is found | the measuring builds it comes from ran on Sno-Cross US and Europe, 4x4 Evolution US, Taxi 2, Giant Killers and Fragrance Tale; no result found for this exact build |
| `cf9c7e21b842`, CD music, 256 KiB instead of 512 | 4x4 Evolution US, Taxi 2, Sno-Cross US and Europe | worked |
| the same build | Midway's Greatest Arcade Hits 2 US, Railroad Tycoon II US | no result found |
| `f8aeff3c3a14` | Spirit of Speed 1937 US | one clean run after an earlier crash; the crash is not explained |
| `a743badcc034` Surfer 3 | Championship Surfer US | comparison and way back |
| `e99469d31003` Surfer 4 | the same | worse: sound ran short 262 times against 130 |

The end of the branch is the Surfer 4 source. It is not a base for an everyday reader: take the snapshot of the reader wanted.

## What it changes in our picture

- **Movies [console, emulator].** Sno-Cross's long pauses came with no read open. The movie player waited on its own timers and sound work. The changed player removed every gap above 100 ms in three matched 72-second stretches.
- **Windows CE's own share [console, Maximum Pool only].** In menus 57.6 and 62.0% of the samples were in system calls and window handling; the emulator shows the game polling for messages until its own deadline. In play it was 1.6%, with the picture changing at
  every refresh. So in that game cutting Windows CE's overhead would not improve play. No other game's play has been measured this way.
- **Sound driver [console].** One repeated-read routine in `sndcore.dll` was running at 4,420 of 5,267 lost bytes.
- **Memory [emulator].** 4x4 Evolution has 1,012 KiB free in a race and 428 at its lowest during startup. That is far below the 3,508 KiB minimum used here before, so no design may count on 3.5 MB.

## Open

1. **Surfer's sound runs short.** Unknown whether data comes late, the processor is busy or one of Surfer 4's edits did it: one run each, and Surfer 4 changed several things at once. In both runs about 44% of blocks went at the slower speed (69,714 of 159,572;
   73,673 of 166,004), and 35 and 41 receptions per 1,000 were incomplete. Late data would be the reader's fault and would reach every game. The emulator does not show the fault.
2. **The Surfer edits are for one disc**, chosen by its program's SHA-256. The owner wants no per-game fix. The same Sofdec player code was found in Armada and Tomb Raider Chronicles, and 64 of 131 Windows CE images have Sofdec files (regions and betas counted
   separately). How many share the code is unknown. Their sound routines differ, so one edit cannot be copied across.
3. **Quartz covers few games:** 7 of 131 images match both libraries and have MPEG files, and a few more carry the player inside.
4. **Before any delivery from it:** no record was found that the accepted readers still rebuild to their delivered bytes. It changes reader sources, and `reader_inputs_sha256` still has the old value.
   **Checked 1 January 2027: [they do, but for two label rows of the error page from Surfer 3's source on](wince-accepted-rebuild.md).**

## Next step

A study at max, ultracode off, no build: why movie sound runs short with this reader, and whether one fix, found by the player's code and not by title, can serve the Sofdec games. Its output is a spec for one change against Surfer 3 with the same counters.
It needs the main programs of Championship Surfer, Armada and Tomb Raider Chronicles (all US). They are not in the repository and must not be.
