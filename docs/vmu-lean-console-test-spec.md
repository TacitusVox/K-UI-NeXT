<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Spec: the console test for the tiny virtual VMU

Written 2 January 2027. **Not built, not run, and no run is asked now.** It
is step 1 of [the study](vmu-reservation-study.md), section 8, and it waits
until the owner's console time for 3.0 allows it. Written on Opus 5.6 at
high. DreamShell's source was not opened for it.

Tags: [code] this repository; [console] an earlier recorded run; [count]
the study's host sweep; [host] the prototype's host test
([evidence](evidence/vmu-lean-sizing-2027-01-02/README.md)); [manual] the
processor's hardware manual, SH7750 Group, Renesas R01UH0456EJ0702
Rev. 7.02, sections 5 and 20, read at the source on 2 January (section 8);
[public] general knowledge of the console. Untagged choices are the spec.

## In short

- **Question.** Can K-UI answer for a memory card after the controller chip
  has finished, in any game, from code that takes no game memory?
- **How.** One test reader, three games, one launch each. It watches and
  counts, then shows two pages to photograph. It writes nothing to the SD
  card.
- **No new virtual card, no saves.** Nobody saves during the run. Two of the
  three games run today's accepted virtual VMU beside the watch, because its
  hook gives the exact count to compare with.
- **Requests for the virtual card stay away from a real card.** The test
  includes the step that sends them to a slot number no device has
  (section 4). That step is 100 bytes [host].
- **If it passes,** the card module can be connected to a reader (study,
  step 2 and 3). If one part fails, section 6 says what is left.

## 1. The three games

| | Game | Launched with | Why |
| --- | --- | --- | --- |
| 1 | Time Stalkers, US, MK-51011 | Standard, Virtual VMU On in A1 | The control. Its driver is known, and today's hook counts every hand-over [console: boots, saves and reloads with the virtual VMU] |
| 2 | Shenmue disc 1, US, MK-51059 | Standard, Virtual VMU Off | K-UI does not recognise its controller driver. It has the usual status read once and does not use the debug unit [count] |
| 3 | Sonic Adventure 2, US, MK-51117 | Standard, Virtual VMU On in A1 | Its program can copy the ROM over the place the module should live. The routine was read in the Japanese disc HDR-0165 [count]; the US program still has to be checked (H6) |

If console time is short, leave out game 1: game 3 has the exact count too.
What is lost is a plain control, so a failure in game 3 would not say
whether the watch or the ROM copy caused it.

Every launch: one controller in port A, **no memory card in it and no other
device**, ports B to D empty.

## 2. The test reader

- **Base.** The Standard SCI reader with virtual VMU as delivered at the
  time of the build (today's recipe: `Makefile.vmu-native-vmu-lite-paced`).
  The builder first rebuilds it unchanged and compares it with the delivered
  bytes.
- **Switch.** `KUI_VMU_LEAN_WATCH`, off everywhere else, in a recipe of its
  own, `Makefile.vmu-lean-watch-test`. All other readers must rebuild to
  their delivered bytes.
- **Without a worker.** For game 2 the same reader starts the game without
  the worker and without a lease. Everything else is identical. If the stage
  cannot do that with one module, two modules are allowed, and H1 shows that
  the test code in both is the same.
- **Where the test code lives.**
  - Games 1 and 3: in the worker's lease, which is 76 KiB in this build
    instead of 72. Today's worker has 530 bytes free [host].
  - Game 2: at `8C002000` to `8C002FFF`, in the BIOS's unused disc driver.
    There is no other room: the low reader has 96 bytes free [host].
  - The low reader gets only a check that the code is whole (CRC-32, at
    every disc call) before the watch is armed again. If the check fails, it
    switches the watch off and the page says `HOME CHANGED`. If these bytes
    do not fit in 96, drop the reader's own counters from its page first.
- **Its parts.** `lean_list.c` from the prototype with the answering part
  replaced by a recorder; an entry and a state machine for the debug unit;
  the counters; two page routines. No SD code is added and no write command
  exists in the added code.

## 3. T1: does the debug unit see every hand-over?

**The watch.** One channel on the whole register block of the controller
chip, one on the boot ROM's first instruction.

| Register | Value | Meaning [manual] |
| --- | --- | --- |
| BARA, BAMRA | `A05F6C00`, `05` | `A05F6C00` to `A05F6FFF`, any address space number |
| BBRA | `002C` | data access, read or write, any size |
| BARB, BAMRB | `A0000000`, `05` | the first 1 KiB of the boot ROM |
| BBRB | `0014` | instruction fetch |
| BRCR | `0001` | independent channels; the exception goes through DBR |
| STBCR2 | bit 0 cleared, then read twice | the debug unit has a clock |

Order: the clock first, then BRCR and the address and mask registers, and
BBRA and BBRB last, since those two switch the channels on. Then at least 11
instructions before the new values count [manual 20.2.1, 20.3.3, 20.6.2].

The mask, fetch and clock values are those of a reader that has fired on
the console [code: `src/loader/native_trap_page.inc:40-48`; console:
26 December]. The data watch with DBR is set up the same way in
`src/loader/vc2_ce_vmu_watch_stage.inc:57-63` [code], with no console result.

**Arming.** At the first disc call, with interrupts masked, and only if
BBRA, BBRB and the control bits of BRCR are zero. If they are not, the watch
stays off and the page says `UNIT IN USE`.

**One channel is enough for both moments.** The unit stops right after the
instruction that made the access and before the next one [manual 20.3.7,
item 4], so a stop after the chip's start would be too late to change a
request. The driver writes the list's address (`A05F6C04`) before
it starts the chip (`A05F6C18`) [code for the known drivers:
`src/core/vmu_native_runtime.c` checks both]. So:

| What the handler sees | Moment |
| --- | --- |
| a write to the list address register `A05F6C04`, chip idle | **before**: the list may be changed |
| the chip is busy | running; do nothing |
| the chip was running and is now idle | **after**: the answers are in memory, the game has not read them |
| stop at the boot ROM | the game is leaving: both channels off |

**Which register was it?** The unit does not say. The handler reads the
instruction before the saved program counter and works the address out from
the saved registers. Only a write to `A05F6C04` is a "before" moment. A
driver may touch the other registers first, while the old list address is
still in place, and must not have its old list changed. If the access sat in
the slot after a jump, the saved counter is the jump's target [manual
20.3.2, 20.3.7] and the instruction cannot be found that way. Such a stop is
counted as `UNSURE` and nothing is changed. The sizing draft
(`lean_trap.c`) only looks for a store of any kind. It is not good enough
for this and must be replaced; its 284 bytes will grow.

**The handler.** Entered with exceptions blocked; it stays that way, since
it does no SD work and no waiting except the eight timed samples of
section 4. It saves the registers it uses on a stack of its own, reads only
addresses it has checked to be RAM, **clears the unit's match flags last**,
because its own reads of the chip set them again, and returns. A fault
inside it would restart the console [manual 5.5.3: a general exception while
BL is 1], so H5 matters. At the boot ROM the stop comes before the
instruction and would repeat for ever, so channel B is switched off before
the handler returns.

**What is counted.**

| Row | Meaning |
| --- | --- |
| `START` | "before" moments |
| `HAND` | "after" moments |
| `HOOK` | hand-overs counted by today's exact hook (games 1 and 3) |
| `LATE` | "before" moments where the chip was already busy |
| `UNSURE` | stops whose register could not be worked out |
| `MASK` | the match flag was found set at a disc call although the handler had not run: an access happened with exceptions blocked |
| `SECONDS` | running time, for the rate |
| `ORDER` | the first eight stops: register state, the instruction just before, and SR |

**Flood guard.** More than 20,000 stops in a second switches the watch off
and sets `FLOOD`. A driver that waits for the chip in a tight loop would
otherwise make the game crawl.

## 4. T2: the "no answer" mark, and a slot no device has

`lean_before` runs at each "before" moment and `lean_after` at each "after".
Both check the whole list first and leave it alone if they do not understand
it; `ODD LIST` counts those.

1. **Empty port.** All games already ask ports B to D. Record the word in
   the reply. Nothing is changed for this.
2. **Announced slot (game 2 only).** From hand-over 1,800 for 120
   hand-overs, set the "card in slot 2" bit in the controller's reply. The
   game then asks slot 2 who it is. That request goes out as the game wrote
   it. Record the word in the reply.
3. **Slot no device has (game 2 only).** From hand-over 3,600 for 120
   hand-overs, the same, but the request is changed to slot number `10`
   before the chip starts and changed back after it has finished. A
   controller has slots `01` and `02` only [public]. Record the word in the
   reply, and that the request was whole again (`BACK`).
4. **Time.** For two samples each of the empty port, the announced slot, the
   changed slot and a list with the controller alone: after the start, wait
   in the handler until the chip is idle, at most 5 ms, and record the
   ticks of the timer. This disturbs eight polls in the whole run.
5. **List address.** At every "after", compare `A05F6C04` with the address
   noted at "before"; count differences (`MOVED`).

**Guards.**

- Before 2 and 3: if the controller has reported any real device in slot 1
  or 2 at any time, neither is done, and the page says `REAL CARD`.
- The handler never writes a reply. The game gets "no answer" for the
  announced slot, as from a card pulled out at that moment, so it never
  learns of a card it could save to.
- The only request the announced slot can see is the identity question. If
  the list holds a write for a slot (command `0C`), the announcement ends at
  once and the page says `WRITE SEEN`.

The step in 3 is what protects a real card later: with it, a card pushed
into the virtual slot during a save cannot receive the write, because no
request on the wire carries its number. **What it does not cover:** a list
the module does not understand goes out unchanged. `ODD LIST` shows whether
that happens at all.

## 5. T3 and T4: the home in the BIOS area, and leaving the game

**T3.**

| When | What | Row |
| --- | --- | --- |
| launch stage, before the game | compare RAM `8C001000` to `8C003FFF` with ROM `A0001000`, before the reader's own entry jumps are written | `ROMDIFF`: words that differ |
| launch stage | read the service vectors `8C0000B0`, `B4`, `B8`, `E0`, and count words in the kept services that point into the dead area | `LOWEST` service address, `REFS` |
| launch stage | read the two ROM marks the copy routine looks at, and say if they match | `COPY` yes or no |
| launch stage | fill the dead area with a pattern: `8C00100C` to `8C0010EF` and `8C0010FC` up to the lowest service, or `8C003B7F` if that is lower. In game 2 leave out the 4 KiB of test code | |
| at the page | count pattern words that changed, and the first changed address | `USED`, `AT` |
| during play | count calls through the menu vector by function: 0, 2, 3, other | `MENU` |

No ROM byte is shown or saved: counts and addresses only.

**T4.** The end of every run is the reader's own exit: A+B+X+Y+Start in the
game opens the pages [code: `src/loader/retail_resident.S`, menu function
1]. The data watch is switched off first. After the second photo, Start
jumps to the boot ROM with the ROM channel still armed. The handler then
draws `LEFT BY WATCH`, switches it off and lets the jump go on. The console
should come back to its start-up as usual. The same kind of stop has been
seen at this jump [console: 26 December].

A game that restarts the console by its own code, with exceptions blocked,
is not covered by this test.

## 6. Reading the result

| Result | Meaning |
| --- | --- |
| Games 1 and 3: `HAND` equals `HOOK` within 2; `LATE`, `UNSURE` and `MASK` 0 | the debug unit sees every hand-over in a known driver, and the change before the start comes in time |
| Game 2: `HAND` equals `START` within 1, about 60 for each second, `MASK` 0 | the same in a driver K-UI does not know. **This opens the wide route** |
| `LATE` or `UNSURE` above 0 | answers can still be given, but the request cannot be changed in time by this trigger. **Then a real card is not protected, and the debug-unit route is not used for saves** |
| `MASK` above 0 or `HAND` below the count | the unit misses hand-overs. The card works only where K-UI knows the driver: section 5.2(a) of the study |
| `EMPTY`, `ANNOUNCED` and `NOBODY` all show `FFFFFFFF` | answering after the fact has its mark, also for the slot no device has |
| `NOBODY` shows anything else | the controller answers for a slot it does not have. The re-addressing needs another number, or the design stops here |
| Time of `NOBODY` under 2 ms | cheap enough at one request for each poll |
| `USED` 0, `REFS` 0, `MENU` other 0 in games 1 and 2 | the home holds. Virtual VMU with CD music can stay at 68 KiB |
| `USED` above 0, or `HOME CHANGED` | the module lives in the lease: 72 to 76 KiB with CD music |
| Game 3: `COPY` yes | the ROM copy fires on this console. The nine games with that routine keep the module in the lease |

One pass does not prove a library. It allows building step 2 of the study,
and opening games one by one.

## 7. What the owner does

Not now; this is the list that goes with the ZIP.

1. Controller in port A with no memory card, nothing in ports B to D.
2. For each of the three games, one launch with the setting in section 1.
   Play for two minutes, with a menu and some movement. **Do not save.**
3. Hold A+B+X+Y+Start. Photograph page 1. Press A. Photograph page 2. Press
   Start.
4. Say whether the picture, the sound or the controls were off, and whether
   the console came back to its start screen.

Bring back six photos.

## 8. Checks before delivery

| | Check |
| --- | --- |
| H1 | Every other reader rebuilds to its delivered bytes. The test code is the same bytes in both places |
| H2 | The prototype's host test runs on the list code as built, with the announcement, the changed slot, a list ending in a NOP, an odd list, a list changed while the chip runs, and a real device appearing at each step |
| H3 | The state machine against written orders of register accesses: address before start, address once only, start without address, other registers written first, an access in the slot after a jump, polling in a loop, two lists back to back |
| H4 | The added code holds no SD command and no store outside its own data, the one header byte and the presence bit (read from the disassembly) |
| H5 | The handler with exceptions blocked reads no address that can fault: RAM range and alignment checked first |
| H6 | The US programs of all three games: status read present, no debug-unit registers, the copy routine and its two marks in Sonic Adventure 2. Games 1 and 3 still admit a 76 KiB lease |
| H7 | Stack depth of the handler from the compiler's call graph, with the private stack at twice that |
| H8 | The pages with the largest values fit the screen |

**What the manual says about the debug unit** (read 2 January 2027; the
console's processor is a close relative of the SH7750, not named in it):

| Statement | Manual | Standing here |
| --- | --- | --- |
| A data access stop, address only, comes after the instruction and before the next one | 20.3.7, item 4 | confirmed. The "before" moment is exact. Comparing the data too would blur it by up to four instructions, so it is not used |
| While BL is 1 the match flag is set and no exception starts | 20.3.3, item 3 | confirmed. `MASK` works as written |
| The flags stay set until a store to BRCR clears them | 20.3.3 | confirmed |
| With BRCR bit 0 set, the exception goes to the address in DBR, and R15 is kept in SGR | 20.4 | confirmed |
| The values of BBR, BAMR and BRCR in section 3 | 20.2.4, 20.2.5, 20.2.12 | confirmed |
| The address compared is the virtual address, all 32 bits but the masked ones | 20.2.2, 20.3.5 | confirmed. **A driver that uses another address for the chip, such as `805F6Cxx` or `005F6Cxx`, is not seen.** The sweep found the `A05F6Cxx` form [count]; H6 checks the three games |

## 9. Model and effort

- **This spec** was written at high. The study asked for max, because the
  mechanisms have no accepted precedent. Recommended before a build: one
  independent read of sections 3 and 4 on Opus 5.6 at max. Ultracode off.
- **Build and host checks:** Opus 5.6 at high. Ultracode off.
- **Reading the photos:** medium.

## 10. Not established

- Nothing in this spec has run on a console or in an emulator.
- Whether `HAND` comes before the game's first read of the replies in every
  driver. The test shows it for the drivers of these three games.
- Third-party controllers may answer differently for a slot they do not
  have. The test sees only the owner's controller.
- Windows CE, physical discs and the Background reader are not part of it.
- That a game accepts an answer written after the fact is the next step's
  question. This test only shows that the moment, the mark and the place
  exist.
