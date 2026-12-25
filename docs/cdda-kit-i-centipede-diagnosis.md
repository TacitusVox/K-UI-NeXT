# Centipede under kit I: the 0x100 stop

19 December 2026. A study and a fix spec. Nothing was built or run.
Evidence: [evidence/cdda-kit-i-centipede](evidence/cdda-kit-i-centipede/README.md).

Tags: [code] read in source or linked bytes; [count] counted by a script
here; [program] read in the original game program; [record] from an
earlier record; [console] from the owner's run; [inference] reasoned,
not shown.

Reader source lines and addresses are kit I's tree at `3a739b73` and its
linked low resident. K-UI lines are this branch's
`src/apps/games_cdda_trials.inc`.

The run: K-UI `91be66b004e8`, Centipede US (T40602N V1.004, CRC-32
`711A898A`), kit I's reader `KUI/apps/games/retail-native-cdda-i.kui`,
build `3a739b73687d`, payload CRC `85293AD3`. `launch-timing.txt` names
this module. [console]

## In short

- The stop is the reader's disc service refusing a request. It is not
  the exit hook or the heap-init hook. [code] [count]
- Most likely, the refused request is Centipede's read of its sound bank
  `CBANK.KAT` straight into sound memory. The disc service admits only
  main RAM. [program] [code] [inference] Confidence: high, about 85%.
  The page does not name the check, so the call itself is not shown.
- Disney plays on the same reader because it loads its banks into main
  RAM and then copies them. It never asks the disc service to write
  sound memory. [program]
- The cause is not kit I's F3 row. It is the same refusal that stopped
  both Roadsters on 14 December. Every native reader shares it. [code]
  [record]
- A fix exists, but it is the shelved sound-memory read
  (`TOY_GD_SOUND_READ`). Both Roadsters hard-rebooted on it near the
  main menu, and that is not diagnosed. Using it for Centipede is the
  owner's decision. [record]

## 1. Which stop fired

**Code 0x100 does not name a hook.** The report sets 0x100 whenever the
worker holds no error code (`src/loader/vmu_native_passive.c:2076`).
[code]

**The SP row tells the way in.** The terminal saves r15 on entry
(`vmu_native_passive_hooks.S:583`). Kit I's low stop has three callers,
and each starts from a known stack. [code] [count]

| Way in | Stack it starts from | SP on the page |
|---|---|---|
| Exit or heap-init hook: `kui_vmu_observe_return_hook` (`vmu_maple_observe_boot.S:217–236`, `8C007514`) | `AC007FE0` | `AC007FB8` |
| GD dispatch's own stop (`retail_resident.c:1797/1802/1809` → `report_fault` 893–899; `jsr` at `8C006EA6`) | `8C007FD0` (GD hook, `8C007228`) | `8C007F7C` |
| GD service's map (`native_background_map`, `vmu_native_background_resident.c:141`; `bsr` at `8C005CFC`) | `8C007FD0` | below `8C007F74` |

- The dispatch takes 44 bytes and the low stop 40. So
  `8C007FD0 − 44 − 40 = 8C007F7C`. [count]
- The page shows SP `8C007F7C`. So the stop came from the GD dispatch's
  own check, not from a hook and not from the map. [count]

**The dispatch stops on one of three checks** (`retail_resident.c`):
- A, line 1797: reading the image from the card failed.
- B, line 1802: REQUEST returned 0 and no command is owned. This is a
  refused request.
- C, line 1809: an unsupported GD function.

**The register rows are stale.** They are read from the hook stack's
slots above SP, so they show what an earlier call left there. They agree
with that reading. [code] [count]
- PR `8C006D8A`: the return from the dispatch's `bsr kui_retail_gd_dispatch`.
- R10 `8C006E8A`: the return from `bsr kui_retail_async_trace`.
- R14 `8C0052B0`: `native_loan_blocked`.
- R9 `8C32F200`: the lease `8C31D980` + `0x11880`.
- R8 2: an older GD function number.
- FROM `8C2D99E8`: R12 + 0x410, from a stale R12. Page 2 was not
  photographed. It would show the stack at that stale address.

**The game had started.** AT and VALUE `8C844280` are the game's last
freed block, written by the release check
(`vmu_native_passive.c:2255–2256`). EXPECT `8C31D980` is the lease, 0x20
above the pool `8C31D960`. So the game was past its heap start and
freeing memory. [code] [count]

## 2. Which game call: the sound bank read

Centipede's sound start-up does this. Every address below is checked by
`check_program.py`. [program]

1. It sets up the Audio64 8.2b8 library. Its file callback reads files
   through gdFs (`gdFs Ver 1.07`, the same build as Roadsters).
2. Its bank loader (`8C0AB85C`) asks the audio heap for a block:
   `amHeapAlloc(&8C20B434, size, 32, type 1)` at `8C0AB8C4`. Type 1 is
   FIXED, taken from the heap's top.
3. It then calls `amFileLoad("cbank.kat", *8C20B434)` at `8C0AB90C`. The
   destination is that heap block.
4. The file callback's read (`8C0ACCEC`) reads whole sectors straight
   into the buffer through `gdFsRead` (`8C0ACEA4`). Only the last part
   sector goes through a stack buffer.
5. gdFs's read builder (`8C02A8DE`) passes the buffer to the drive. In
   DMA mode it is command 17 with `buffer & 1FFFFFFF`. In PIO mode it
   is command 16 with `buffer | A0000000`.

**The audio heap is in sound memory.** `amHeapGetInfo` (`8C16427E`)
takes its base from the first free sound memory, and its end is sound
offset `0x1F4000`. So the bank block is in sound memory
(`A08xxxxx`). [program]

**The read.** `CBANK.KAT` is 1,721,956 bytes at LBA 383,495. That is 841
sectors, and the first read is 840 of them. If the bank is the heap's
first FIXED block, it starts at sound offset `0x4F980` (`A084F980`).
[count]

**Why it stops.** The disc service's `guest()` admits only areas 0C, 8C
and AC (`src/core/retail_gd.c:116`). A sound-memory destination, as
`008xxxxx` or `A08xxxxx`, returns NULL. `request()` then refuses with
REJECT_DESTINATION (`retail_gd.c:393`), REQUEST returns 0, and the
dispatch stops on check B. [code]

**Why this read and not another.** [program] [inference]
- Centipede's other two `amFileLoad` callers write main RAM. One loads
  the driver for `amInit`. The other is `amBankLoad`, which refuses an
  AICA buffer.
- The SP rules out the exit and heap-init hooks. [count]
- Check C is unlikely: Disney uses the same gdFs 1.07 and plays.
- Check A, a card read failure, is not excluded by the page. Nothing
  points to it. Disney read the same card in the same session.
- So check B on this read is the cause that fits. It is not shown
  directly.

## 3. Why Centipede and not Disney

Disney uses a newer Audio64, 9.0.b.3. Its bank loader (`8C0D4D20`,
Disney US) does this, in order. [program]

1. `amBankGetSize`.
2. `malloc` in main RAM.
3. `amBankLoad` into that main-RAM buffer.
4. `amHeapAlloc` in sound memory.
5. `amBankTransfer`, a CPU copy into sound memory.
6. `free`.

So Disney's disc reads all land in main RAM. Centipede's bank read
lands in sound memory. That is the whole difference. [program]

## 4. Kit I's F3 row, or general?

**General.** [code] [record]
- The refusal is in `guest()`, which every native reader shares.
- Kit I's F3 row decides the start-up stack window. The game ran past
  its heap start and was freeing memory, so the row had done its work.
- Roadsters PAL and US stopped the same way on 14 December: the same
  page shape, the same gdFs build, a live destination in sound memory
  ([diagnosis](evidence/cdda-f1-later-round-2b/console-2026-12-14/diagnosis.md)).
- CD music Off would not help. No reader's disc service takes this
  read. Centipede has no console record on any native reader before
  this run. [record]

## 5. The fix

### The owner's decision first

The only mechanism that serves this read is the shelved sound-memory
read ([spec](cdda-sound-memory-read-spec.md),
[delivery](cdda-sound-memory-read-delivery.md)). [record]
- It let both Roadsters pass the same start-up read on 15 December.
- Both then hard-rebooted near the main menu, with no page. Roadsters
  US ran its intro at about 5 frames a second first. That is not
  diagnosed. Its leads are the copy running with interrupts masked (N2)
  and the sound-bus wait (N1).
- The owner shelved Roadsters. The mechanism is not in the combined
  build and is not accepted (`docs/accepted-progress.md`).

The choices:
- **(a) Recommended:** a Centipede-only reader with the sound read. It
  changes nothing for Disney. A Centipede run also tells us whether the
  Roadsters reboot follows the sound read or Roadsters itself.
- **(b)** Rebuild kit I's one reader with the sound read. Disney's bytes
  change, so Disney would need a control. Not recommended.
- **(c)** No fix now. Centipede stays on its stop, or K-UI refuses it.

No safer fix exists. A bounce buffer in the low resident has no room
and a completion race. Patching the game is not done here. [record]
[inference]

*Corrected 25 December 2026:* there is a smaller fix. A few halfwords of the
game's own loading routine change in memory, and the reader stays as it is.
The diagnosis itself stands ([study](cdda-sound-memory-games-study.md)).

### Spec for (a)

**Reader.**
- Source: kit I's tree at `3a739b73`. The sound read's code is already
  there, behind its switch. [code]
  - `src/core/retail_gd.c`: lines 21, 106 (`guest()`), 482 (T2) and 569 (T1).
  - `src/loader/native_gd_sound.c`, `include/kui/native_gd_sound.h`,
    `tools/gd_sound_symbols.py`.
  - `Makefile.vmu-native-toy-suite:1498–1520`. The switch needs
    `TOY_CDDA_SPARE=1` and `TOY_CDDA_AUDIO64=1`. Kit I has both.
- Recipe: kit I's own recipe (the switches in
  `build/morning-I/toy-suite-config`), plus `TOY_GD_SOUND_READ=1`.
- No reader source edit. One commit on a branch from `3a739b73`
  records the recipe, so the new file has its own build label. The
  builder must not reuse the label `3a739b73687d` for different bytes.
- File: `KUI/apps/games/retail-native-cdda-i-sound.kui`.

**K-UI.** In `src/apps/games_cdda_trials.inc`:
- Add `trial_i_sound` after `trial_i` (line 22–23): the new path, build,
  payload size and CRC.
- Centipede's row (lines 58–61): `&trial_i` becomes `&trial_i_sound`.
- Disney's rows (lines 50–57) keep `&trial_i`.
- One behaviour change, one source commit. Run
  `tools/check_gui_lines.py` before the build. Record the K-UI as
  `installed` in `docs/gui-lines.json` in the docs commit.
- If batch 2 is packaged in the same round, both edits go into one
  K-UI. That is the coordinator's packaging step.

**Host checks.**
1. With the switch off, kit I's recipe rebuilds `3a739b73687d`'s reader
   byte for byte. [already true: count]
2. `make native-gd-sound-host-test` and
   `make native-gd-sound-mutation-check`.
3. `make native-gd-sound-linked-check GD_SOUND_BASE=build/morning-I`.
4. Room, by the sound-read spec's 4.6 stop rules. Kit I's low resident
   is 15,868 bytes and ends at `8C007DFC`, 4 bytes free, the same as
   round 2b's. [count] T1 and T2 were enough there. If they are not
   enough here, stop and report. Also check the worker's and the
   stage's room.
5. The trace table slot +84 (descriptor KSM1) is free in kit I's
   worker. Check it before the build.
6. Whether `config/distribution.json`'s reader-inputs hash moves. If
   it does, rebuild the standard, Expendable and CART readers to their
   delivered bytes (`78b9fec622e6`, `1ad3ccc4bb61`, `be05b52800ec`).
7. K-UI's production launch check over the 426 programs. Centipede
   routes to the new file. Every other program's route and record is
   unchanged.
8. K-UI's admission runs against the actual packaged new reader file.

**What stays byte-identical.**
- `retail-native-cdda-i.kui` (`3a739b73687d`), which Disney US and EU
  keep.
- Kits D, F, G and H, the standard, Expendable and CART readers.
- Within the new reader, the parts the switch does not reach (the
  auxiliary, the front page, the low hook), as the sound-read delivery
  found. Check them.

**Controls.** None needed for this change. Host checks cover every
other program's route, record and reader bytes. [inference]

**Cost.** One build at high effort: a recipe commit, one reader, the
K-UI line edit and its rebuild, and the checks above. Then one
Centipede launch.

**Risk.**
- High: Centipede may reboot the way Roadsters did. The cause is
  unknown.
- The sound map stops (marker "SM") if a G2 DMA channel is busy at the
  read. That is a page, not a hang.
- The bank's place is an estimate. It is clear of the reader's own
  spans, `[0xD040,0x10000)` and `[0x15000,0x18000)`, unless earlier
  FIXED blocks take more than 227,712 bytes. If not, the map refuses
  the read and stops with a page. [count] [inference]
- Centipede's driver is a different file from Disney's and Roadsters'
  (`AUDIO64.DRV` 1/0x50/0x67, SHA-256 `91979d04…`). `family_of` accepts
  it, but the music ring has never run with this driver build. [count]
- The copy of 1.7 MB through the G2 bus takes time. It was not measured.

## 6. Console evidence that would settle the rest

Listed only. Not requested.
- **The fixed reader, one Centipede launch.** If it plays, the cause is
  confirmed. If it stops with an "SM" page, the page names the reason
  and the address. If it reboots like Roadsters, the reboot follows the
  sound read, not one game.
- **Or, before any fix:** one Centipede launch with kit I's recipe plus
  `TOY_GD_STOP_PAGE=1` (it needs `TOY_EXIT_STACK=1`, which kit I has).
  Its page names the check, the GD function, the command, the LBA
  (expected FAD 383,645) and the destination. This costs a build and a
  run that do not fix anything, so (a) is the better use of a round.
- A `STREAM.TXT` from the run, as usual.

## 7. What stays unknown

- The page does not show which check fired. Check B on the bank read is
  inferred.
- The heap's base and the bank's exact place in sound memory. They
  depend on the driver's work area at run time.
- Whether Centipede makes other reads into sound memory later, for
  example streamed sound. The fix would serve them too, under the same
  rules.
- Why Roadsters rebooted on the sound read.
- Whether the sound read fits kit I's room. The build checks it.
- Disney EU's loader was not traced. It is assumed to match Disney US.

## Recommended model and effort

- The build of (a): high effort. It reuses a built and host-checked
  mechanism and extends a route table. The strongest model is not
  needed.
- Packaging with batch 2: medium.
