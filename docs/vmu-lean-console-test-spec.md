<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Spec: the console test for the tiny virtual VMU

Written 2 January 2027, and revised the same day after a fresh check against
the code. **Built and checked on the PC. Not run on a console. It is parked:
the owner runs it after 3.0, not now.** It is step 1 of
[the study](vmu-reservation-study.md), section 8. DreamShell's source was not
opened for it. Code: [tests/vmu_lean_watch/](../tests/vmu_lean_watch/).
Build, checks and ZIP:
[evidence](evidence/vmu-lean-watch-test-2027-01-01/README.md).

Tags: [code] this repository; [console] an earlier recorded run; [count]
counted in the private programs; [model] the linked test code run in a small
processor model with a model of the controller chip; [manual] the
processor's hardware manual, SH7750 Group, Renesas R01UH0456EJ0702
Rev. 7.02, sections 5 and 20; [public] general knowledge of the console.

## In short

- **Question.** Can K-UI answer for a memory card after the controller chip
  has finished, in any game, from code that takes no game memory?
- **How.** One test reader, three games, one launch each. It watches and
  counts, then shows one page to photograph. It writes nothing to the SD
  card.
- **Virtual VMU is Off in all three.** No virtual card and no saves.
- **If it passes,** the card module can be connected to a reader (study,
  steps 2 and 3). Section 6 says what is left if a part fails.

## What the fresh check changed

| First version | Now | Why |
| --- | --- | --- |
| Two games with Virtual VMU On, compared with today's hook; a worker and a 76 KiB lease | Virtual VMU Off in all three, no worker, no lease | One module and one setting. A missed hand-over shows itself: rows `LOST`, `NOADDR` and `MASK` |
| Built from `retail-boot.kui` | Built from `retail-physical.kui` | **K-UI loads that file with Virtual VMU Off** [code: `include/kui/native_standard_route.h`] |
| The low reader checks the watch at every disc call | The low reader is not changed at all | The launch stage puts the watch in and passes the disc and menu vectors through it |
| Two pages and button presses | One page for 60 seconds, then the restart | Less code. It also comes up when a game goes to the start-up ROM by itself |
| Cards announced in slot 2, in one game | Slot 1, in all three games | Some games look only at slot 1 |
| Control game Time Stalkers | NFL Blitz 2000 | Its driver is known too, its US program could be checked here, and it has no special start-up handling |
| Time from a timer | Time in screen lines | No game timer is touched |

## 1. The three games

All with Background loading Off (Standard), Virtual VMU Off, CD music Off,
RAM patches Off.

| | Game | Program CRC-32 | Why |
| --- | --- | --- | --- |
| 1 | NFL Blitz 2000, US, T-9703N | `8781A65E` or `3209E0DF` [count] | The control: a driver K-UI knows |
| 2 | Shenmue disc 1, US, MK-51059 | `9A677FA4` or `F637B35D` [count] | K-UI does not recognise its driver |
| 3 | Sonic Adventure 2, US, MK-51117 | not at hand; the launch screen shows it | Its program may copy the ROM over the watch's place. Seen in the Japanese disc HDR-0165 [count] |

Blitz and Shenmue use no debug-unit register and only the chip address the
watch covers. Shenmue looks at the chip, writes the list's address and then
starts it, at every poll [count: read in the program]. That is the order the
test needs.

If console time is short, leave out game 3.

Every launch: one controller in port A, **no memory card in it and no other
device**, ports B to D empty.

## 2. The test reader

- **Base:** the delivered `retail-physical.kui`, build `9209cc9e1e42`. The
  build script first rebuilds it and demands the same bytes.
- **Change:** two lines in the launch stage, in a scratch copy. The four
  readers inside the module stay byte for byte the same. No tracked reader
  source changes.
- **Place:** the watch runs at `8C002000`, in the BIOS disc driver's unused
  body, about 6 KiB with its data and stack. Code runs cached. Data and stack
  are used uncached, because a game's start-up throws the cache away.
- **Way in:** the disc vector `8C0000BC` and the menu vector `8C0000E0` go
  through the watch and on to K-UI's own entries. The first disc call arms
  it.
- **It stays out** and says so on the launch screen if the ROM copy would
  fire (game 3), if the BIOS leaves no room, or if the reader that uses the
  debug register itself was chosen.
- **K-UI:** no change needed. It admits this file by the mark inside it, as
  it does the delivered one.

## 3. T1: does the debug unit see every hand-over?

| Register | Value | Meaning [manual] |
| --- | --- | --- |
| BARA, BAMRA | `A05F6C00`, `05` | `A05F6C00` to `A05F6FFF`, any address space number |
| BBRA | `002C` | data access, read or write, any size |
| BARB, BAMRB | `A0000000`, `05` | the first 1 KiB of the boot ROM |
| BBRB | `0014` | instruction fetch |
| BRCR | `0001` | independent channels; the exception goes through DBR |
| STBCR2 | bit 0 cleared, then read twice | the debug unit has a clock |

It is armed only if BBRA, BBRB and the control bits of BRCR are zero.

The unit stops right after the instruction that made the access and before
the next one [manual 20.3.7, item 4]. The driver writes the list's address
(`A05F6C04`) before it starts the chip (`A05F6C18`), so:

| What the handler sees | Moment |
| --- | --- |
| a write to `A05F6C04`, chip idle | **before**: the list may be changed |
| the chip is busy, or a start was written | running |
| the chip was running and is now idle | **after**: the answers are in memory |
| stop at the boot ROM | the game is leaving: both channels off |

**Which register was it?** The handler reads the instruction before the
saved program counter and works the address out from the saved registers. If
the access sat in the slot after a jump, that instruction cannot be found
[manual 20.3.2]. The stop counts as `UNSURE` and nothing is changed.

**The handler** keeps exceptions blocked, uses a stack of its own, reads
memory only after checking the address, and clears the match flags last. At
the boot ROM it switches channel B off first, since the stop would repeat.

| Row | Meaning |
| --- | --- |
| `START`, `HAND` | "before" and "after" moments |
| `LOST` | a new list while the last one was never seen to finish: the game read its answers before the watch could have answered |
| `NOADDR` | a start without a new address: the request could not have been changed |
| `LATE` | an address written while the chip ran |
| `UNSURE` | the register could not be worked out |
| `MASK` | the match flag was set at a disc call: an access with exceptions blocked was missed |
| `LISTCH` | the list changed between its address and the chip's start |
| `ODDLIS` | a list the code does not understand and leaves alone |
| `MOVED` | the address register held another value afterwards |
| `SECOND`, `STOPS`, `MOST` | running time; stops; most stops in a frame |
| `FIRST`, `NEXT` | the first ten stops: register, 1 read 2 write 0 unsure, chip busy |
| `KEPT` | `1111`: unit still ours, code whole, no flood, unit was free |

More than 3,000 stops in one frame switches the watch off.

## 4. T2: the "no answer" mark, and a slot no device has

1. **Empty ports.** The word in the reply of ports B to D: `EMPTY`.
2. **Announced slot.** From hand-over 1,800, for 120, the watch sets the
   "card in slot 1" bit in the controller's reply. The game asks slot 1 who
   it is, and the request goes out as written. Its reply word: `ANNOUN`.
3. **Slot no device has.** From hand-over 3,600, for 120, the same, but the
   request is sent to slot number `10` and the list is put back afterwards.
   Its reply word: `NOBODY`. Counts: `ASKED`, `CHANGE`, `BACK`.
4. **Time,** two samples each: `TIME1` without a card request, `TIME2`
   announced, `TIME3` changed, in screen lines (about 32 microseconds each
   on VGA, 64 on a TV). The handler waits for the chip in these six polls.

**Guards.** If the controller reports a real device (`REAL`), or the game
sends a write to the slot (`WRITE`), the announcing stops. The watch never
writes an answer, so the game sees a card that does not reply and cannot save
to it. From hand-over 3,600 on, every request for slot 1 is changed, also one
that comes after the 120.

**Not covered:** a list the watch does not understand goes out unchanged.

## 5. T3 and T4: the home in the BIOS area, and leaving the game

| Row | Meaning |
| --- | --- |
| `ROMDIF` | words that differ between RAM `8C001000` to `8C003FFF` and the ROM at launch. Six are expected: K-UI's two entry jumps |
| `LOWEST`, `REFS` | lowest BIOS service that stays in use; words in those services that point into the unused part |
| `USED`, `USEDAT` | words of the pattern in the rest of the unused part that changed, and the first address |
| `COPY` | first digit 1: the program has the ROM copy; second digit 1: this console's ROM has the marks it asks for. `11` means the copy fires |
| `MENU` | calls of menu functions 0, 2, 3 and others, two digits each |

No ROM byte is shown or saved.

**T4.** After 60 seconds the page jumps to the boot ROM with its channel
still armed. The watch catches that, draws `LEFT BY WATCH` and lets it go on
10 seconds later. A game that restarts the console with exceptions blocked
is not covered.

## 6. Reading the result

| Result | Meaning |
| --- | --- |
| `START` and `HAND` equal within 2, `LOST`, `LATE`, `LISTCH`, `MASK` 0, `NOADDR` and `UNSURE` at most a few from start-up | the debug unit sees every hand-over, and a request can be changed in time. **In Shenmue this opens the wide route** |
| `NOADDR`, `LATE` or `LISTCH` growing with play | answers can be given, but a request cannot be changed in time. A real card is then not protected, and this route is not used for saves |
| `LOST` or `MASK` above 0 | hand-overs are missed or seen too late. The card works only where K-UI knows the driver: study, section 5.2(a) |
| `EMPTY`, `ANNOUN` and `NOBODY` all `FFFFFFFF` | answering after the fact has its mark, also for the slot no device has |
| `NOBODY` anything else | the controller answers for a slot it does not have. Another number is needed, or the design stops here |
| `ASKED` 0 | the game did not react to the announced slot. Play longer, or judge it from another game |
| `TIME3` under 2 ms | cheap enough |
| `USED`, `REFS` 0 | the home holds. Virtual VMU with CD music can stay at 68 KiB |
| `USED` above 0 | the module lives in the lease: 72 to 76 KiB with CD music |
| Game 3, launch screen: the copy fires | the nine games with that routine keep the module in the lease |
| `LEFT BY WATCH` | the exit can be caught |

One pass does not prove a library. It allows building step 2 of the study.

## 7. What the owner does

Not now. The list is in the ZIP's README: one launch for each game, three
minutes of play, no saving, then A+B+X+Y+Start and a photo of the page.

## 8. Checks before delivery

| | Check | Result |
| --- | --- | --- |
| H1 | The unchanged build gives the delivered bytes; all four readers inside stay the same | done |
| H2, H3 | The linked test code against twelve ways a driver can use the chip, odd and changed lists, a real card at the start and during the test, a write to the slot | done [model] |
| H4 | No store outside the watch's own data, the debug unit, the one header word and the presence bit; no SD code | done [model] |
| H5 | No read of an unchecked address; the game's registers are the same after every stop | done [model] |
| H6 | Programs of games 1 and 2 | done [count]. **The US program of game 3 is not at hand** |
| H7 | Stack: 236 of 768 bytes used | done [model] |
| H8 | The page fits: 16 rows, no two in one place | done [model] |
| H9 | The launch stage: installs, stays out in three cases, writes only the unused area and two vectors | done [model] |
| H10 | K-UI's own scan accepts the module with Virtual VMU Off | done [code] |

**What the manual says about the debug unit** (read 2 January 2027; the
console's processor is a close relative of the SH7750, not named in it):

| Statement | Manual | Standing here |
| --- | --- | --- |
| A data access stop, address only, comes after the instruction and before the next one | 20.3.7, item 4 | confirmed. The "before" moment is exact. Comparing the data too would blur it by up to four instructions, so it is not used |
| While BL is 1 the match flag is set and no exception starts | 20.3.3, item 3 | confirmed. `MASK` works as written |
| The flags stay set until a store to BRCR clears them | 20.3.3 | confirmed |
| With BRCR bit 0 set, the exception goes to the address in DBR, and R15 is kept in SGR | 20.4 | confirmed |
| The values of BBR, BAMR and BRCR in section 3 | 20.2.4, 20.2.5, 20.2.12 | confirmed |
| The address compared is the virtual address, all 32 bits but the masked ones | 20.2.2, 20.3.5 | confirmed. **A driver that uses another address for the chip, such as `805F6Cxx` or `005F6Cxx`, is not seen.** Blitz and Shenmue use only the `A05F6Cxx` form [count] |

## 9. Model and effort

- **This check and the build:** Opus 5.6, in one session. It was not a
  separate reader at max, as the first version recommended.
- **Reading the photos:** Opus 5.6 at medium. Ultracode off.

## 10. Not established

- Nothing here has run on a console. The model has no caches and no real
  timing, and its chip is written from public knowledge.
- Whether `HAND` comes before the game's first read of the replies. `LOST`
  shows only a game that never looks at the chip in between.
- Third-party controllers may answer differently for a slot they do not
  have.
- Windows CE, physical discs and the Background reader are not part of it.
- That a game accepts an answer written after the fact is the next step's
  question.
- 3.0 may bring a newer `retail-physical.kui`. The test reader must then be
  rebuilt from it before the run.
