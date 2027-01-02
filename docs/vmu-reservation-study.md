<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Study: the virtual VMU's reserved space, and one design for the whole library

Written 1 January 2027, about 17:15 CST. **Docs only. Nothing delivered, no
reader changed, no console run asked.** Four existing recipes were rebuilt in
a scratch folder for their sizes, and 463 boot programs were read on the
host. The owner asked for this study on Fable 5.2 at max effort by name, and
it ran there. No independent review. The evidence is in
[`evidence/vmu-reservation-study-2027-01-01/`](evidence/vmu-reservation-study-2027-01-01/README.md).

> **Corrected 1 January 2027, about 17:30 CST.** The first issue of this
> page said that today's design can hide a real card in the virtual card's
> slot. It cannot: the reader stops the game there, as the owner pointed
> out the same day ("The slot already has to be physically empty or K-UI
> crashes"). Owner decision 2 and section 5.1 are corrected. Section 5.1
> now names what really changes, and section 2.2 records the owner's note
> on DreamShell's size.

> **Updated 2 January 2027: step 0 is done.** The lean card module was built
> on the host for its size. In its safe form it is **7,054 bytes with its
> stack**, not the estimated 11 to 13 KB. Sections 2.2, 2.3, 3, 6, 8 and 9
> carry the measured numbers; the evidence is in
> [`evidence/vmu-lean-sizing-2027-01-02/`](evidence/vmu-lean-sizing-2027-01-02/README.md).
> The build ran on Opus 5.6 at high. It is a prototype: no reader contains
> it, and it has never run on a console. The console test now has a spec,
> [vmu-lean-console-test-spec.md](vmu-lean-console-test-spec.md). Its test
> reader is built and checked on the PC, and parked until after 3.0.

This is the study the last row of [shelved.md](shelved.md) names. It answers
two questions from the owner: how the space reserved for the virtual VMU can
safely shrink, and whether one design can bring the virtual VMU to the whole
library. A third came with the request: what size the virtual VMU needs to
run together with CD music.

Tags:
- [measured]: a size from this study's scratch builds of Main at
  `ca2ea46b1c4a`;
- [code]: this repository at that commit, or one reading of a game's own
  program (said so);
- [count]: a host count from this study's sweep;
- [record]: an earlier document;
- [console]: the owner's earlier runs, as recorded;
- [public]: general knowledge of the console or the processor's manual, not
  checked here;
- [inference]; [estimate]; [design]: a choice made here.

Words used here. The **worker** is the part of a reader that sits in the
game's own memory and works while the game runs. The **lease** is the piece
of the game's memory pool that K-UI borrows for it. The **card core** is the
part that is the memory card itself: it understands the card's commands,
keeps the card's file on the SD card, and makes a save safe against a power
cut.

## Owner decisions (read first)

Nothing here needs a decision for 3.0. For 3.2, in the order they come up:

1. **Run one short console test before any virtual VMU build is planned**
   (section 7: one test reader, three games, one launch each). Recommended:
   yes. None of the three ideas below has run on a console in this form,
   and the test is cheap next to a build that rests on them.
2. **Whether requests for the virtual card may reach the wire.** Today
   they never do, so a real card pushed into the virtual card's slot cannot
   take a write meant for the virtual card. The lean design lets them out
   unless it adds the step in section 5.1. Recommended: keep today's
   guarantee and add that step. The slot itself has to be physically empty
   either way, as it has to be today.
3. **The target for virtual VMU with CD music.** Recommended: the lean card
   module (section 3, rows C and D). Its size is now measured. The fallback
   is today's code trimmed, at about 80 KiB.
4. **What "universal" means for the menu.** Recommended: the mechanism
   becomes general, and the option still opens game by game as console
   evidence comes in, as today. The other choice is to offer it wherever the
   launch checks pass and let the owner's testers find the exceptions.

## In short

- **The figures on the roadmap hold** [measured]. The worker is 72 KiB with
  the virtual VMU (402 to 530 bytes free) and 68 KiB in the CD music reader
  with the virtual VMU compiled out (3,202 bytes free today). The Windows CE
  helper is 48 KiB without CD music [record] and 56 KiB in the accepted
  Armada build with everything On [measured]. The "about 80 KB" is the
  physical-disc module: the 72 KiB worker and 8 KiB of SD support [record].
- **The card itself is small.** Of the 72 KiB, the card's own run-time code
  is 6.9 KB [measured]. The rest is there so that K-UI can sit inside the
  game's controller driver, rewrite each request before it goes out, and
  prove at run time that this is safe.
- **Today's design trims to about 60 KiB, no further** (64 to 68 KiB in
  the Standard reader) [estimate from measured parts]. Every trim changes
  bytes the console has accepted.
- **A lean card module is about 7 KB with its stack** [measured on a host
  prototype, 2 January], if it stops rewriting the game's requests and
  answers after the fact instead (section 5.1). That is the real saving, and
  it is a design change, not a trim. The save journal, the card check and
  the guard for a real card are all in that number. Leaving them out would
  save 356, 32 and 100 bytes, so nothing is gained by making it less safe.
- **Virtual VMU with CD music needs** a 92 KiB worker as the code is today
  (24 KiB more than the CD music reader has), about 80 KiB trimmed, 72 to
  76 KiB with the lean module in the lease, and 68 KiB, no growth, if the
  lean module can live in the BIOS's unused disc driver (section 2.3)
  [estimates from measured parts].
- **Size is not what keeps games out.** Shrinking the lease from 284 KiB to
  72 KiB admits 7 more games worldwide [record]. Games are refused because
  K-UI does not recognise their controller driver, its buffers, their memory
  pool or their exits: 890 of 1,102 regular games [record].
- **One design could cover nearly the whole library on paper** [design].
  It has three parts: the lean card module, a home for it that is not in the
  game's memory, and the processor's debug unit to tell K-UI the moment the
  game looks at its controllers. In the sweep, 384 of 400 regular programs
  have nothing that speaks against it, 9 need extra care, 5 are out and 2
  could not be judged [count].
- **It is not proven.** The debug unit as a trigger, the home in the BIOS
  area, and answering after the fact have not run on a console. Section 7
  is the test that settles all three.

## 1. What is reserved today

### 1.1 The reservations [measured, record]

| Module | Reserved for the worker | Used | Free | Where the space comes from |
| --- | ---: | ---: | ---: | --- |
| Standard reader with virtual VMU | 72 KiB (73,728) | 73,198 | 530 | its own 72 KiB lease from the game's pool. With the virtual VMU Off this reader has no worker at all |
| Background reader with virtual VMU (compact) | 72 KiB (73,728) | 73,326 | 402 | part of the 284 KiB Background lease; the rest is read-ahead |
| CD music reader, virtual VMU compiled out | 68 KiB (69,632) | 66,430 | 3,202 | part of the same 284 KiB lease |
| Windows CE helper for Armada, virtual VMU with CD music | 56 KiB (57,344) at `8CFC2000` | 49,652 | about 7,700 | top of RAM, outside CE's memory |
| Physical-disc module with virtual VMU | 80 KiB: the 72 KiB worker and 8 KiB of SD support | not rebuilt | | [record] |

Against the roadmap's figures:

- 72 KiB and 68 KiB are right.
- "384 bytes left beside the virtual VMU" was the Background worker's room
  on 29 November. It is 402 bytes on Main today.
- "About 11 KB of music code" is 11,585 bytes in the three music objects.
  More music code sits in the shared hook object, so the true share is
  larger (section 3).
- The Windows CE helper is 48 KiB in the layouts without CD music [record].
  The accepted Armada build with everything On (`cb07c6454454`) reserves
  56 KiB.
- The branch with the combined Windows CE and pack work
  (`claude/project-thread-1og1n7` at `683425f8`) changes no virtual VMU
  source, no worker link script and not the Armada VMU recipe [code: diff
  against Main]. These sizes hold there.

### 1.2 Where the 72 KiB goes [measured]

The Standard reader with virtual VMU, 73,198 bytes:

| Part | Bytes | Share |
| --- | ---: | ---: |
| Sitting inside the game's controller driver: catching each request list, copying it, checking the replies | 18,218 | 25% |
| Checks that prove, while the game runs, that its memory still looks as expected | 13,226 | 18% |
| Building the rewritten request list, and laying the card's replies over the result | 5,878 | 8% |
| The memory card itself: commands, store, save journal | 7,390 | 10% |
| SD card access | 2,638 | 4% |
| Screen messages and small helpers | 1,346 | 2% |
| Working data | 20,288 | 28% |
| Stack | 4,096 | 6% |

The working data is two 4 KiB copies of the game's request list (8,192),
the save journal's state (4,160), the launch configuration (2,304), the
reply overlay (2,348) and small records.

> Corrected 2 January: the next paragraph left out the check of the SD
> card's identity, 644 bytes, which also runs for each card transaction. The
> run-time code is therefore 7,546 bytes.

The code that runs for each card command is 6,902 bytes: command handling
1,628, the store 756, the save journal 2,524, and SD sector read and write
1,994. The rest of the card's own 7,390 bytes opens the card file and checks
it once at the start.

So the worker is large because of where it sits, not because of what a
memory card is.

### 1.3 What runs once [measured]

5,892 bytes of the worker's code run only once, when the worker is set up:
the arming routine (2,140), the plan of what to restore at exit (916), the
card's geometry checks (1,200), the SDK checks (504) and smaller pieces.
The other 41 KB can run at any time, and that includes the proof checks,
because the worker repeats them while the game runs.

## 2. How far it can shrink

### 2.1 Trims inside today's design [estimate from measured parts]

| Trim | Saves | What it changes |
| --- | ---: | --- |
| Keep a checksum of the game's request list instead of a second full copy | 4,096 | how the worker notices that the list changed under it |
| Run the one-time set-up from space that is reused afterwards | about 5,900 | where that code lives. In the Background reader the read-ahead buffer can hold it. The Standard reader has no spare space of that kind |
| Slim the save journal's working record (its 512-byte bounce buffer, the check table) | 1,000 to 1,800 | the journal's memory layout |
| Stack from 4,096 to 3,072 in the Standard reader, as the Background build already has | 1,024 | stack depth margin |
| Leave the witness and trace records out of release builds | about 1,100 | what a failure report can show |
| **All together** | **about 13,000 to 13,900** | **72 KiB becomes about 60 KiB.** Without the second row, as in the Standard reader: 64 to 68 KiB |

Each row changes bytes of a worker the console has accepted, so each needs
its own acceptance run. None of them changes what limits coverage
(section 4). **This is 12 KiB for five rounds of re-testing, and it is not
the route recommended here.**

### 2.2 A lean card module [measured on a host prototype]

If the card core does not rewrite the game's requests (section 5.1), it
needs neither the copies of the request list, nor the code that builds the
rewritten list, nor the proof checks around them. The first issue of this
page estimated what is left at 11 to 13 KB. It has now been built, linked
alone, in its safe form:

| Piece | Bytes |
| --- | ---: |
| Card command handling (today's file, unchanged) | 1,628 |
| Save journal and SD transaction | 836 |
| SD commands: identity, sector read, sector write | 852 |
| Request list: re-address, put back, answer, announce the card | 896 |
| Checksum and small helpers | 286 |
| Data: one 512-byte sector, a 1,024-byte check table, state | 1,788 |
| **Module** | **6,286** |
| Stack | 768 |
| **Total** | **7,054** |

The deepest measured chain of calls needs about 490 bytes of stack [count
from the compiler's frame sizes]; 768 leaves room. The draft trigger for the
debug unit adds 284 bytes of code and data: **7,338 in all**.

It is smaller than the estimate because the sector buffer serves every
step, one command path serves every SD access, and the journal's records
are made while they are sent. Today's accepted card code, unchanged under
the same new list code, comes to 15,444 bytes before its stack.

**What the safety pieces cost.** Each row is the same module with one piece
left out or made smaller. Bytes before the stack:

| Variant | Bytes | Saves | What it gives up |
| --- | ---: | ---: | --- |
| **Safe (recommended)** | **6,286** | | |
| Smaller check table | 5,774 | 512 | the check of a block read back after a save misses 1 error in 65,536 instead of 1 in 4 billion, behind the SD card's own check |
| No check table | 5,166 | 1,120 | no check of a card read against what was stored |
| No save journal | 5,930 | 356 | a power cut during a save can leave a half-written block. The host test shows it |
| No re-addressing | 6,186 | 100 | a real card pushed into the virtual slot can take one write |
| No SD identity check | 6,254 | 32 | a swapped SD card can be written to |
| None of them | 4,554 | 1,732 | all of the above |

**Only the first two rows are fit for use, and the first is the
recommendation.** The module is under any limit named on this page in its
safe form, so there is no reason to go lower.

Checked on the host: authored request lists, SD faults, a swapped SD card,
and a power cut at each of 4,104 points during a save. After every cut the
accepted store code opened the card with the whole old block or the whole
new one. These are host results on an authored SD card model.

Not in the number: the loan of the SD bus and the failure screen, which the
reader in memory already has; the code that connects the module to a
reader, which is not written; and opening the card file, which stays in the
launch stage and is thrown away. The module also moves SD data a byte at a
time where today's worker reads by block, so reads from the card would be
slower. By how much is not measured.

For scale: the owner has been told that DreamShell's code, by SWAT, takes
about 32 to 40 KB [hearsay: the owner, 1 January 2027; not checked here,
and what the figure covers is not known].

### 2.3 A home outside the game's memory: the BIOS's unused disc driver [code, count, public]

While a K-UI reader stands in for the disc drive, the BIOS's own disc driver
in RAM is never entered. `install_hook` points the disc vector `8C0000BC`
and the two entry points `8C001000` and `8C0010F0` at the reader
[code: `src/loader/retail_resident.c:627-656`]. Each entry becomes a 12-byte
jump. What lies behind them is dead:

- `8C00100C` to `8C0010EF`: 228 bytes;
- `8C0010FC` up to the first BIOS service K-UI keeps (the font service at
  `8C003B80` [public]): 10,884 bytes.

What supports this:

- All 400 regular programs in the sweep reach the disc driver through the
  vector, which K-UI owns [count].
- No regular program jumps into the driver's body. Thirty-three programs
  hold words that look like addresses inside it, at 535 places. Every one of
  those places is data: each has at least one invalid instruction within the
  next 40 [count, read by disassembly].
- All 63 Windows CE kernels enter at `8C0010F0`, five of them also through
  its uncached twin, and K-UI redirects that entry as well [count].
- K-UI returns to its menu through the boot ROM's start
  [code: `retail_resident.c:1234, 1241, 1460`], and the ROM builds the area
  again [public]. Nothing has to be put back.

The whole lean module fits there: code, data, stack and the draft trigger
are 7,338 of the 10,884 bytes, which leaves 3,546 [measured on the
prototype].

What is not established:

- The upper end of the dead area. `8C003B80` is public knowledge, not a
  reading of the ROM. A build should work the end out at launch from the
  three service vectors it already reads [code: `retail_stage.c`,
  `low_firmware_preflight`].
- Whether the three services K-UI keeps (font, system information, flash)
  call down into the dead area. This needs the console's own copy to be
  scanned, at launch and once in the test of section 7.
- **The BIOS's menu routine.** The reader answers menu function 1 (return
  to the menu) itself, and function 2 (the disc check) in the builds that
  have that switch. It forwards every other function to the BIOS's own
  routine [code: `src/loader/retail_resident.S:621-683`]. Whether that
  routine then runs code of the disc driver's body is not known here. A
  reader that lives in the area must answer those functions itself or show
  that the BIOS routine stays out. How often games call them was not
  counted.
- The other candidates are worse: the start-up record at `8C008000` is live
  (271 or more programs restart through `8C008300` [record]); the low reader
  has 0 to 32 bytes to spare [record]; the vector page is read by six
  arcade ports and five programs move their exception base into it [count].

### 2.4 Nine programs copy the ROM back over that area [count, code: one reading each]

Nine of the 400 regular programs carry the same routine: Eternal Arcadia
(key version), Guru Guru Onsen 2 and 3, PSO, PSO Ver.2, both Sakura Taisen
Online discs, Samba de Amigo Ver.2000 and Sonic Adventure 2. It looks at two
marks in the boot ROM. If both match, it copies 12 KiB of the ROM over
`8C001000` to `8C003FFF`.

Two consequences:

- A module living there would be overwritten in these games, if the marks
  match. Whether they match on a retail console is not known here. K-UI's
  own entry jumps would be overwritten too; the vector route keeps working.
- The launch stage can find the routine by its shape and look at the same
  two ROM bytes. If it would fire, the stage keeps the module in the lease
  for that game, or makes the routine skip the copy.

The routine also says something useful: RAM from `8C001000` is a plain copy
of the ROM from `A0001000` [code: the routine].

## 3. Virtual VMU together with CD music: the size it needs

The CD music reader's worker uses 66,430 of its 69,632 bytes [measured]. The
virtual VMU was taken out to make room, and the recipe refuses to build the
two together [code: `Makefile.vmu-native-toy-suite`].

What comes back if the virtual VMU returns unchanged:

| Part | Bytes | Basis |
| --- | ---: | --- |
| Five objects: card commands, store, save journal, reply overlay, list builder | 13,268 | measured |
| Data: journal state 4,140, overlay 2,252, second copy of the request list 4,096, ranges and plan 556 | 11,044 | measured |
| Stack back from 1,984 to 3,072 | 1,088 | measured |
| Card calls inside the shared hook object | about 1,900 | estimate |
| **Total** | **about 27,300** | |

| Route | Worker | Against today's 68 KiB | Standing |
| --- | ---: | ---: | --- |
| A. Today's code, put back | 92 KiB (96 if the estimated part is larger) | +24 KiB | needs the recipe's refusal lifted and one acceptance run |
| B. Today's code with the trims of 2.1 | about 80 KiB | +12 KiB | several acceptance runs |
| C. The lean module, inside the lease | 72 KiB, 76 if the connecting code is large | +4 to +8 KiB | new design (sections 5 and 7) |
| D. The lean module, all of it in the BIOS area | 68 KiB | none | new design, and the home of 2.3 must hold |

Row C: the worker has 3,202 bytes free and the module needs 6,286, so one
more 4 KiB step covers it with 1,012 bytes left. Those have to hold the
connecting code, and the module's own 768-byte stack if it cannot use the
worker's. That is tight, hence the 76.

The worker's extra KiB come out of the 284 KiB lease, so they are taken from
read-ahead unless the lease grows. A larger lease was not surveyed. The
record says placement is not sensitive in this range: 212 games fit at
284 KiB and 214 at 208 KiB [record:
`evidence/native-lease-size-survey-2026-11-14.json`].

**Answer: about 92 KiB as it stands, and 68 KiB is reachable only with the
lean module.**

## 4. What stops a game from getting a virtual VMU today [record]

Worldwide, 1,102 regular startups: 212 get Background with virtual VMU, 733
Background only, 157 neither ([library-compat-world.md](library-compat-world.md)).
The first check that refuses each game:

| First refusal | Games | What K-UI could not do |
| --- | ---: | --- |
| `driver` | 260 | recognise the controller driver |
| `layout` | 185 | find the driver's buffers |
| `exits` | 170 | find every way the game leaves, to restore its code |
| `heap` | 80 | recognise the memory pool |
| `placement_384k` | 60 | fit the lease |
| `initializer_call`, `initializer_slot` | 74 | find the pool's set-up call |
| `extent` | 45 | prove where the program ends |
| `guarded_exits` | 16 | keep exits and hooks apart |
| `loader_program` | 2 | (the boot file only loads another program) |

A smaller lease does almost nothing for this. The survey of 14 November
shrank the lease step by step: 212 games at 284 KiB, 218 at 128 KiB, 219 at
72 KiB.

On the console, 21 US games are allowed today, and Armada alone on Windows
CE.

Every one of these checks exists because the worker lives in the game's
memory and changes the game's driver. A card that does neither would not
need them.

## 5. One design for the whole library [design]

Three parts. Each stands on its own, and each is open to a console test.

### 5.1 Answer after the fact, instead of rewriting the request

Today the worker takes each list of controller requests before it goes out,
removes the requests meant for the virtual card, sends the rest, and later
puts invented answers in place [code: `vmu_native_passive.c`]. That is why
it must know the driver's buffers and copy the list twice.

The leaner way leaves the list alone:

1. The game's requests to the virtual card go out on the wire. Nothing is
   plugged in there, so the console's controller chip gives up after its
   time limit and marks the reply as "no answer" [public]. Empty ports do
   this on every poll already.
2. After the chip has finished and before the game reads, the card core
   walks the same list. The chip's start register still holds the list's
   address: the worker's own run-time check reads it back and has passed on
   the console in every accepted game [code:
   `src/core/vmu_native_runtime.c:110-111, 181-182`; console].
3. For each request to the virtual card that carries the "no answer" mark,
   the core writes the card's answer in its place. It also sets the "card
   present" bit in the controller's own reply.

The mark doubles as the flag for "not yet handled", so the step can run
twice without harm.

What this costs:

- **The virtual card's slot must be physically empty. That is today's rule
  too.** When the controller reports a real device in the virtual card's
  slot, the worker stops the game on the reader's failure screen, before
  any storage access [code: `src/loader/vmu_native_passive.c:2862-2866`,
  controller check 10, which ends in failure `47`; record:
  [native-virtual-a1.md](native-virtual-a1.md), Limits]. On the console this looks like a crash [console: the owner,
  1 January 2027].
- **The game's requests for the virtual card reach the wire. Today they
  never do.** The project kept that on purpose: "never silently shadow a
  user's writable real card" [record:
  [vmu-feature-comparison.md](vmu-feature-comparison.md)]. With the requests
  on the wire, a real card pushed into the virtual card's slot during a
  save could take one list of requests before the core stops the game. A
  write meant for the virtual card could then land on the real card
  [inference].
- **A step that closes this gap** [design; in the prototype since 2 January,
  100 bytes]. Just
  before the list goes out, the core changes the slot number in each
  request for the virtual card to one that no device has. Nothing real can
  then answer or take a write, and the "no answer" mark comes back all the
  same. It is a change of one byte per request, in place, with no copy of
  the list. It needs a moment before the chip starts. Today's hook has
  that moment. The debug unit could give it by also watching the register
  the driver writes just before it starts the chip; that is untested like
  the rest.
- **Each request to the virtual card waits out the chip's time limit**,
  about a millisecond with the usual setting [public; not measured]. The
  chip works in the background, so the game should not notice.
- **K-UI has never run this way. DreamShell's loader does**, by this
  repository's comparison of 22 October: it leaves the game's list intact,
  walks the finished list once, and has an optional debug-unit path. It
  does not keep requests away from a real card [record:
  [vmu-feature-comparison.md](vmu-feature-comparison.md), a reading of its
  source, not a run by this project]. No DreamShell code was read for this
  study, and none is imported or translated.

### 5.2 The moment to answer

The core needs to run at one moment: the chip has finished, and the game
has not yet read. Three ways to get it.

**(a) Today's hook, where the driver hands the replies on.** Exact, and
accepted on the console for the recognised drivers. It needs K-UI to know
the driver. For Background and CD music this is the way, because those
readers are in the driver already.

**(b) The processor's debug unit, watching the chip's status register.**
The SH-4 can raise an exception when a chosen address is read [public: the
processor's manual, user break controller]. Set on the controller chip's
status register, it fires exactly when the game's driver asks "finished?",
whatever the driver looks like. No game code is patched, so nothing has to
be restored at exit and nothing is lost when a game reloads itself.

What supports it:

- 395 of 400 regular programs contain that status read in the same form,
  bit 0 of the register tested straight after [count]. 312 have it once, 82
  have it four times (the later driver), one seven times.
- The debug unit has fired on this console in a K-UI test reader, at the
  boot ROM's first instruction [console: 26 December,
  [cdda-roadsters-reboot.md](cdda-roadsters-reboot.md)].
- The debug unit needs exceptions to be open at that moment. The SDK's
  interrupt chain has been seen that way on the console: disc calls in
  Evolution 2 came in with `SR=60000160`
  [console: [vmu-native-priority7-test.md](vmu-native-priority7-test.md)].
  That the controller service runs from the same chain in the same state is
  an inference.
- 398 of 400 programs address the controller chip's registers themselves
  [count]. The two that do not are the Atelier Marie and Elie discs, whose
  boot file holds no controller code.
- A watch of this kind is already written in the repository for one Windows
  CE game [code: `src/loader/vc2_ce_vmu_watch_stage.inc`]. No console result
  for it is recorded.

What speaks against it, and the answer to each:

| Hazard | Answer |
| --- | --- |
| The unit stays silent while exceptions are blocked [public]. A driver that reads the status that way never triggers it | The card then never appears: no harm, no card. The unit sets a flag when this happens, so the reader can tell and say so |
| Five programs set up the debug unit themselves: Daytona USA 2001, F355 Challenge, Outtrigger, Shenmue 2, Virtua Fighter 3tb [count] | No virtual card there by this route |
| The Background reader uses the debug unit's vector register as a scratch place in its interrupt entry [code: `src/loader/retail_resident.S:955`] | Use the debug unit with the Standard reader only, and way (a) with Background and CD music. The two never meet |
| 398 of 400 programs hold code that jumps straight to the boot ROM's start [count]. The watch would still be armed there | A second watch on the ROM's first instruction disarms it. That watch is the one already seen on the console. It fails if the jump comes with exceptions blocked; whether the ROM then minds is for the test |
| A save takes milliseconds of SD work, which must not run inside the exception | The exception only redirects; the card work runs as ordinary code on a stack of its own, then returns. This is new code |

**(c) A patch at the status read, found by pattern.** Looked at and not
recommended. In the recognised drivers the read is followed by a lock, not
by a call [code: `src/core/vmu_native_discovery*.c`], and 311 programs
share that form [count]. There is no address to swap, so instructions would
have to be replaced, and a game that reloads its program would undo it.

### 5.3 What each check of section 4 becomes

| Check today | With the lean module at home in the BIOS area and the debug unit (Standard reader) | With the lean module called from today's hook (Background, CD music) |
| --- | --- | --- |
| `driver` (260) | not needed | still needed |
| `layout` (185) | not needed: the list is read from the chip's register | not needed for the card; the reader's own needs stay |
| `exits` (186 with the guarded ones) | not needed: no game code is changed. Only the debug unit is disarmed | as today, for the reader |
| `heap`, `initializer` (154) | not needed: nothing is taken from the pool | as today, for the reader's lease |
| `placement`, `extent` (105) | not needed | as today |

So the wide reach comes first to the Standard reader. With Background and
CD music the card gets small, and the games stay those whose driver K-UI
knows, unless the Background reader's interrupt entry gives up the debug
unit's register later.

### 5.4 Who is left out [count, inference]

In the sweep of 400 regular programs:

- **384** have the status read, do not touch the debug unit, and do not
  copy the ROM back.
- **9** copy the ROM back (section 2.4). They can keep the card in a lease
  or have the copy skipped: likely coverable, with more work.
- **5** are out by this route, because they set up the debug unit
  themselves: Daytona USA 2001, F355 Challenge, Outtrigger, Shenmue 2 and
  Virtua Fighter 3tb. Three of them (F355 Challenge, Outtrigger,
  Shenmue 2) also lack the usual form of the status read.
- **2** could not be judged: the Atelier Marie and Elie discs, whose boot
  file holds no controller code. The program that does is loaded later and
  was not read.
- Fifteen of the 384 (sixteen programs in all) hold one of the debug unit's
  addresses as a lone value. One address cannot run the unit, so this reads
  as coincidence.

This is not a promise of 96%. The sweep is almost all Japanese discs
(377 J, 13 U, 9 E, 1 multi), a count is not a console run, and a game can
fail for reasons no static sweep sees. Each game would still need its
launch.

### 5.5 Windows CE and physical discs

- **Windows CE** stays a track of its own. CE has its own controller driver
  (12 families, hook code for 3 [record]), and the helper's largest part is
  that hook: 14,966 bytes of code and 3,852 of data in the Armada build
  [measured]. What can be shared is the card core. The BIOS area is just as
  unused under CE, so the helper's 56 KiB could come down by the card's
  share. How far was not worked out.
- **A physical disc** uses the BIOS's disc driver, so that area is not
  free. The low reader's area is free instead, since no SD reader is needed
  for the disc. The lean module with 8 KiB of SD support is about 20 KB
  against 16 KiB there: at the edge [estimate].

## 6. What is established and what is not

| Claim | Standing |
| --- | --- |
| The sizes in section 1 | measured on Main; not the delivered modules' bytes |
| Size does not limit coverage | record (lease survey, static) |
| The BIOS disc driver body is never entered under a K-UI reader | code and count for 463 programs; not run |
| Nine programs may copy the ROM over it | count and one reading each; whether the copy fires on a console is unknown |
| A real device in the virtual card's slot stops the game today | code and record; seen by the owner on the console |
| No request for the virtual card reaches a real card | true today, by design. In the lean design only with the re-addressing step of section 5.1, which the prototype contains and the host test covers; not run on a console |
| The chip's start register reads back the list's address after the chip has finished | console, in every accepted game, through the worker's own check |
| A request to an empty slot comes back marked "no answer" after about a millisecond | public knowledge; not measured here |
| The game accepts an answer written after the fact | **not tested** |
| The debug unit fires on a read of the chip's status register inside a game's driver | **not tested**; the unit itself has fired on this console once, on an instruction |
| The debug unit and a game's own exception handling live side by side | **not tested** |
| The lean module is 7,054 bytes with its stack | measured on a host prototype; not connected to a reader |
| A power cut during a save leaves a whole block | host test of the prototype, 4,104 cut points; not run on a console |
| 384 of 400 programs have nothing against the design | count; Japanese discs almost only |
| The BIOS's own menu routine stays out of the disc driver's body | **not known** (section 2.3) |

## 7. The console test that would settle it

The full spec is [vmu-lean-console-test-spec.md](vmu-lean-console-test-spec.md).
Where the two differ, the spec holds. They do differ: the test reader that
was built runs with Virtual VMU Off in all three games, shows one page
instead of writing a report, and uses NFL Blitz 2000 as the control.

One test reader on the Standard path, three games, one launch each. It
watches, counts and writes a report to the SD card. It carries no virtual
card and never touches a save. In one part (T2) it announces a card for a
moment and lets the game's request go unanswered, to see what comes back.

| Part | What it records | What it settles |
| --- | --- | --- |
| T1 | With the debug unit on the chip's status register: how often it fires, whether the chip was busy or finished, the processor's state at that moment, and how often the unit's flag was set without an exception. On the control game, the same moments counted by today's exact hook | whether the debug unit sees every hand-over, and whether drivers read the status with exceptions open |
| T2 | For a request to an empty port, then to an empty slot that the reader has announced for a moment, then to a slot number no device has: the mark in the reply and how long the chip took. Also the start register's value after the chip finished | the "no answer" mark and its cost; the list address |
| T3 | The six BIOS vectors; whether RAM `8C001000` to `8C003FFF` equals the ROM; the ROM bytes the nine programs look at; a pattern written into the dead area at launch and checked at the return to the menu; each call through the menu vector with its function number | whether the home is really unused, where it ends, whether the ROM copy fires, and whether games use the menu functions the reader forwards |
| T4 | A watch on the boot ROM's first instruction at exit, and whether the menu comes back cleanly with a watch left armed | whether leaving a game is safe |

Games: one that has the virtual VMU today (the control), one whose driver
K-UI does not recognise, and Sonic Adventure 2 for the ROM copy.

How to read it. If T1 sees every hand-over with exceptions open, and T2
shows the mark, then sections 5.1 and 5.2(b) stand and a build is worth
specifying. If T1 misses hand-overs in the unrecognised game, the wide
route is closed and the plan falls back to 5.2(a): a small card for the
games K-UI already knows. If T3 shows the area is used or overwritten, the
module's home is the lease, and row C of section 3 applies instead of row D.

## 8. Order of work, with model and effort

| Step | What | Console | Model, effort, ultracode |
| --- | --- | --- | --- |
| 0 | **Done 2 January 2027.** Sizing build of the lean module on the host, linked alone: 7,054 bytes with its stack | none | Ran on Opus 5.6 at high. Ultracode off |
| 1 | The test of section 7: spec and test reader (both done 2 January, [evidence](evidence/vmu-lean-watch-test-2027-01-01/README.md)), three launches after 3.0 | three launches | Spec at max: none of its three mechanisms has an accepted precedent. Opus 5.6 first; Fable 5.2 only on the owner's word, if Opus leaves it unsettled. Build on Opus 5.6 at high. Ultracode off |
| 2 | The lean module called from today's hook: virtual VMU with CD music for the games that have the virtual VMU today | an acceptance round | Spec at high once step 1 has shown that answering after the fact works; at max if step 2 goes first. Build on Opus 5.6 at high. Ultracode off |
| 3 | The debug unit as the trigger on the Standard reader, opened game by game | rounds by game family | Spec at max, build on Opus 5.6 at high. Ultracode off |
| 4 | Windows CE sharing the card core; the physical-disc module | their own rounds | High. Ultracode off |

Step 2 is the one that answers
"virtual VMU with CD music", and it does not need the debug unit.

## 9. Not measured, and limits

- **No console run.** Every claim about behaviour on the console is from
  earlier records or is marked untested.
- **The lean module is a prototype.** It was linked alone and tested on the
  host. No reader contains it, the connecting code is not written, and the
  debug-unit trigger in it is a draft that was compiled for its size only.
- **A request list the module does not understand is left as it is.** Its
  requests for the virtual card then go out unchanged and the card does not
  answer. The guard for a real card does not cover that list.
- **The US and PAL regular programs were not swept.** They are not in the
  project files as programs. The worldwide figures in section 4 are the
  repository's.
- **The BIOS ROM was not read.** The end of the dead area, and whether the
  kept services reach into it, are open (section 2.3).
- **The processor manual was first read through search results.** Its
  section on the debug unit was read at the source on 2 January 2027
  (Renesas R01UH0456EJ0702, section 20). It confirms what sections 5.1 and
  5.2(b) rely on: a stop on a data access comes before the next instruction,
  and while exceptions are blocked only the match flag is set. The spec
  lists the statements one by one.
- **The 1,900 bytes of card calls in the shared hook object are an
  estimate** (section 3). The two cannot be built together today.
- **A lease larger than 284 KiB was not surveyed** (section 3, rows A
  and B).
- **Calls through the menu vector were not counted by function number**, so
  how many games use the functions the reader forwards to the BIOS is open
  (section 2.3).
- **Two programs could not be judged** (Atelier Marie and Elie): their
  controller code is in a program the boot file loads later.
- **The delivered modules were not measured.** The sizes are of Main's
  sources, rebuilt.
- **Whether a third-party controller answers for an empty slot** instead of
  staying silent is not known. The same goes for a slot number that no
  device has.
- **DreamShell's size was not checked**, and its source was not opened for
  the study or the prototype.
- Nothing in the scratch builds or the private programs was committed.
