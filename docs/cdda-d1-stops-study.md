# CD music reader: the two D-1 stops and the games that share them (study)

Status: **host study, 7 December 2026. Nothing built.** Asked by the owner
after round D-1's console result ([record](cdda-d1-round.md)): "Do a study
first. Maybe we can fix these games easily and then I can try other ones
that might have the same problem. See how many other games this might
apply to in these groups".

**The spec for S and H1 followed the same day:
[cdda-d1-spec-s-h1.md](cdda-d1-spec-s-h1.md)**, documentation only. It
settles the checks below and drops Fix S's part (a): the retire rests on
the driver's ready word instead of the shutdown routine's proof.

Baseline: K-UI `945f4e0a836c` with the CD music reader `1d6ac3d0ead4`,
source `5cbabe5f`. The groups are that K-UI's, as read on the host for
round D-1 (A is an upper bound, as in the
[C and D study](cdda-groups-c-d-study.md)). Every number here comes from
reading the owner's 426 startup programs on the computer, in place. None
is a console result, and no independent review was run. Evidence and
tools: `docs/evidence/cdda-d1-stops-study-2026-12-07`.

## The answer in short

- **Two stops, three shapes in the game code.**
  1. **A routine that starts the heap again.** A small SDK routine works out
     the same pool again and jumps into the heap initializer. Heisei Mahjong
     calls it in its first frame: that is code `0x100`. **3 programs of
     426** carry it: Heisei Mahjong and Spec Ops Omega Squad (US) in group
     A, and Marionette Handler in group D.
  2. **The game shuts its system down and runs its system start again,
     heap skipped.** Speed Devils' start skips the heap the second time, so
     only the controller driver starts again. That is code 1. **Speed
     Devils E, J and U**, the same code in all three.
  3. **The game shuts its system down and runs its system start again,
     heap included.** The reader would stop at the heap first, before any
     controller question. **6 more in group A:** Boku Doraemon, Rayblade
     and its trial, Sengoku Turb F.I.D, Shin Honkaku Hanafuda and Nasubi
     no Heya.
- **Group A: 11 of 114** have one of these on a path the code shows.
  - Of the seven other programs D-1's rules admitted (not yet run): Speed
    Devils E and J have the US disc's restart. Space Channel 5 J (two
    discs) and UFC (E, and U twice) show neither pattern.
  - Groups B, C and F: none found; a few to read again
    ([Possible](#possible-not-settled-from-the-code)).
  - Group D: 1, Marionette Handler. K-UI refuses it today (no layout).
  - Group E: 4 with shape 2 only: Aqua GT E and 102 Dalmatians (E twice,
    U). K-UI refuses them today (heap).
- **When they happen:**
  - Heisei Mahjong: its first frame.
  - Speed Devils: every mode change from its second mode on (the D-1
    record). On the console it stopped after the Sofdec intro.
  - Spec Ops: one call (`8C02270E`); when it runs is not shown.
  - The other six: on a path the code does not name, except Sengoku
    Turb's (below).
  - Boku Doraemon started and ran in B2 round 1. Nasubi no Heya ran,
    slowly, in Tests 88 and 104, with no reader page. Either their
    restarts did not run in those sessions, or they do not reach the heap
    call as read here.
- **Two easy fixes, both in the CD music reader only:**
  - **Fix S, the controller restart** (Speed Devils E, J and U). At a
    submit that finds a capture still pending, retire the capture when two
    things hold: the driver's proven shutdown routine is there, and the
    controller DMA is idle. The reader already retires a capture this way
    at a completion. Also, accept the older driver families in that
    routine's proof: its code is the same in them.
  - **Fix H1, the routine's heap start** (Heisei Mahjong, Spec Ops US).
    Unreal Tournament's second heap start already does the work, on the
    same initializer, and it has run on the console. What is new is the
    route: the routine's jump instead of UT's call, and two callers for
    Heisei Mahjong.
- **Fix H2, the whole start again** (the 6), is not easy. It needs H1's
  handler at the reader's own heap hook, and S too. It also needs a study
  first of what else these games' shutdown stops, such as the sound and
  the disc, and what that does to the music.
- **Recommended:** S first (one round: Speed Devils US, then E and J). Then
  H1 (one round: Heisei Mahjong, Spec Ops US). One change per round, by the
  standing rule. Then H2, with its own study first. The other way is
  [option 3](cdda-d1-round.md#choices-for-the-owner): K-UI refuses these
  programs with a reason. That loses the games.

## Counts by group

The counters are `reinit.py` for the routine and `restart2.py` for the
stop-then-start. `tally.py` sorts their hits into K-UI `945f4e0a836c`'s
groups. Group A includes the layout rules. The table is `tables.txt`:

| Group | Programs | Routine's second heap start | Start again, heap first | Start again, controller only | Start-up only (set aside) |
|---|---|---|---|---|---|
| A | 114 | 2 | 6 | 3 | 3 |
| B | 25 | 0 | 0 | 0 | 1 |
| C | 45 | 0 | 0 | 0 | 0 |
| D | 32 | 1 | 0 | 0 | 0 |
| E | 147 | 0 | 0 | 4 | 0 |
| F | 63 | 0 | 0 | 0 | 0 |

"Start-up only" are games whose own start-up shuts down and then starts
once ([Set aside](#set-aside-after-reading)).
[Possible, not settled](#possible-not-settled-from-the-code) lists 14
programs to read again.

The SDK's controller shutdown routine on its own is no clue. It is there
and called in nearly every program with the driver: A 112 of 114, B 22
of 25, C 43 of 45, D 20 of 20, E 136 of 141, F 5 of 5. Games call it
through the SDK's exit chain. What counts is a start that runs again
after it.

## Shape 1: a routine that starts the heap again

All three copies are the same 26 instructions, apart from one register
and their addresses:
1. call a routine that only returns;
2. work out the pool from the word that holds the program's end, up to
   `0x8D000000`;
3. jump (a tail call) into the heap initializer.

It gives the same pool as K-UI's record: for Heisei Mahjong `8C560120`,
`0xA9FEE0` bytes. Because the jump is a tail call, the initializer returns
to the routine's caller. `reinit.py` finds exactly these three in the 426
programs, each aimed at K-UI's proven initializer:

| Program | Group | Routine | The initializer's word in it | Callers | Initializer |
|---|---|---|---|---|---|
| Heisei Mahjong J (T2202M) | A (rule D1) | `8C014F4C` | `8C014FD0` → `8C0E9BBC` | 2: `8C0101D2` (first frame; the console page's GAME PR `8C0101D6`), `8C0565D4` | family 1 |
| Spec Ops Omega Squad U (T41704N) | A | `8C024A56` | `8C024AB4` → `8C092DF0` | 1: `8C02270E` | family 1 |
| Marionette Handler J (T2201M) | D | `8C018CB0` | `8C018D18` → `8C098348` | 5 | family 3: other first instructions |

Heisei Mahjong's and Spec Ops' initializers begin `2fe6 6e53 741f d249
d347 e5e0`. These are the six UT's binding checks: it takes any `d2xx`
and `d3xx` load whose words are the record's cells. In the 4 December
sweep Spec Ops left a launch record and nothing more; whether it reached
this routine is not shown.

## Shapes 2 and 3: the system start runs again

Here a function calls the game's system shutdown and then, in the same
code with no return between, the system start again:
- **The shutdown** is a chain of up to four calls that reaches the SDK's
  controller shutdown routine. It does more than stop the controller.
- **The system start** is the function that holds the record's heap call
  and its root call. The start can also be reached through up to two
  levels of callers.

Games that do this only once, during their own start-up, are set aside
(next section). The remaining hits have a second route to the start, or
the restarting function is called from more than one place:

| Program | Group | Restarting function | Shutdown call → | Start call → | Other route to the start | Heap call in the start |
|---|---|---|---|---|---|---|
| Speed Devils E (T17702D 50) | A (rule D2) | `8C01D8E0`, the mode change: 8 calls and 2 words point to it | `8C01D94C` → `8C0E0870` | `8C01D9A4` and 6 more → `8C01D6E0` | – | skipped the second time (`bt.s` at `8C01D710`) |
| Speed Devils J (T17702M) | A (rule D2) | `8C01D8C0`: 5 calls, 2 words | `8C01D92C` → `8C0E06F0` | `8C01D984` and 6 more → `8C01D6E0` | – | skipped (`8C01D70C`) |
| Speed Devils U (T17702N) | A (rule D2) | `8C01D8E0`: 5 calls, 2 words | `8C01D94C` → `8C0E0670` | `8C01D9A4` and 6 more → `8C01D6E0` | – | skipped (`8C01D710`); console code 1 |
| Boku Doraemon J (T41802M) | A (B2 rule f) | `8C010404`: 3 calls | `8C010436` → `8C010520` | `8C01043A` → `8C010158` → … `8C010474` | `8C010080` | runs again |
| Rayblade J (T42201M) | A | `8C03FCD6`: 1 call, 1 word | `8C03FCE0` → `8C02120C` | `8C03FCE6` → `8C020C9C` → `8C021488` | `8C0200D4` | runs again |
| Rayblade trial J (6107747) | A | `8C030254`: 1 word | `8C030260` → `8C018BF8` | `8C030266` → `8C0186EC` → `8C018AD0` | `8C018080` | runs again |
| Sengoku Turb F.I.D J (T38805M) | A | 4 functions: `8C0118C4`, `8C010708`, `8C0112AA`, `8C010D54` | `8C01194C` → `8C010A78` (in `8C0118C4`) | `8C011A18` → dispatcher `8C010B0A` → `8C011B50` | start-up (`8C010952`, `8C010972`) | runs again |
| Shin Honkaku Hanafuda J (T16601M) | A | `8C01045C` | `8C01047E` → `8C0109F8` | `8C010482` → `8C010324` → `8C010894` | `8C0105CC`, start-up | runs again |
| Nasubi no Heya J (T14305M) | A | `8C0111AE` | `8C0111D0` → `8C010366` | `8C0111D6` (`jmp`) → `8C0101D8` → … `8C01028C` | `8C0100A0`, start-up | runs again |
| Aqua GT E, 102 Dalmatians E ×2 and U | E | – | – | – | – | no heap call in the start |

How each one plays out with the reader:
- **Speed Devils.** The shutdown stops the controller driver; the D-1
  record has it in full. The start then starts the driver again, but
  skips the heap. If the reader held a capture when the driver stopped,
  the next submit stops with code 1.
- **The six with the heap call.** Their start goes through the record's
  own heap call again. That call still holds the reader's heap hook.
  After the first start, the reader stops every later entry
  (`vmu_native_passive_stage.inc`: "Every later direct/indirect entry now
  stops before reclaiming it"). So they would stop there first. Which page
  they would show has not been seen on the console. Past that, their
  shutdown also stops the controller driver, as in Speed Devils.
- **Sengoku Turb also has a second route** (read by hand): its dispatcher
  runs the start again after stopping a movie, with no shutdown first.
  That route starts the driver again while it is running.

## Set aside after reading

- **Start-up only** (`restart2.py` marks these): Yume no Tsubasa, Close To
  and Memories Off Complete (A), and Sakatsuku File Download (B). Each
  one's shutdown-then-start function is its only way to the start, and is
  called from one place, so it runs once, at start-up, before the reader
  is armed. Close To started and ran in B2 round 1.
- **The first counter's other hits** (`restart.py`, replaced by
  `restart2.py` and not kept); `restart2.py` does not count these:
  - Ways out, not restarts: Monaco Grand Prix Racing Simulation 2 On-Line
    E, Striker Pro 2000 U and Quake III Arena E and U. Their shutdown is
    on the way out of the program; Striker Pro 2000 and Quake III then
    load their next program.
  - Misread: UFC (E and U) and NFL Blitz 2000 U. The first counter took a
    wrong function for the start or the shutdown.
  - ChuChu Tentou J: its second entry to the start has no callers.
- **Another call into the initializer that is not one:** Jet Coaster
  Dream J. Its "call" is a word in a literal pool that reads as one.

## Possible, not settled from the code

These need a closer reading, or a console run, to say yes or no:

| Program | Group | What the code shows |
|---|---|---|
| Record of Lodoss War U | A | The function that holds its root call is also reached through a table of branches |
| Dreamcast Magazine GD Vol 1 J | A | Two calls to its system start; whether both run in one session is not shown. Its menu starts other programs, and it stopped the same with CD music Off (4 December): a different matter |
| Grandia II E and U | A | A data word holds the initializer's address; what reads it is not shown |
| Gundam Battle Online J and trial | A | A stub that starts a heap at `8CBE0000` has no callers; likely never runs |
| Sakatsuku File Download J | B | A call into the initializer (`8C161404`) near the end of a shutdown; its arguments are not established |
| Sakatsuku Tokudaigo 1 and 2 J | C | The same call (`8C16154C`, `8C161548`). They have their own designed reader ([small lease](cdda-small-lease.md)) |
| Spec Ops 2 E | E | Its system start is called three times from one function (`8C067A58`), which has five callers |
| Surf Rocket Racers E and U, Viva Rock Vegas E | E | Another function branches into the initializer (`8C16BE78`, `8C16BA78`, `8C037868`); what runs it is not shown |
| Plasma Sword E | F | Its system start is called from two functions |

## The fixes

### Fix S: retire a capture when the game restarts its driver

**Today.** The reader's submit hook stops with code 1 if a capture is
pending (`kui_vmu_native_passive_submit`, `src/loader/vmu_native_passive.c`).
In the driver's own cycle a start cannot meet a pending transfer: the
start fails until the consumer path sets the ready word again. Only the
driver's init writes that word directly, after a shutdown.

**What the reader already has** for a stopped driver
(`src/loader/vmu_native_controller_shutdown.inc`):
- `controller_shutdown_source` proves the shutdown routine's code at the
  consumer + `0xA2`.
- `controller_shutdown_valid` retires a prepared capture at a completion
  when the shutdown's mark (`MDSTAR` = `0x0CFF0000`) is there.
- `controller_suspended` takes the submits after that, with nothing
  pending, and goes back to normal once the game turns the DMA on again.

So the reader already lives through a driver restart when no capture is
pending at the shutdown. In Speed Devils a capture was still pending, by
the D-1 record's reading [inference]: the shutdown turns off the
controller DMA's interrupts and never calls the consumer, so that
capture's completion never came, and the reader never reached that path.

**The change** has two parts.
- **(a)** `controller_shutdown_source` accepts only the uniform driver
  family (1). Speed Devils' driver is family 2. In all 132 programs with
  a family 2 or 3 driver, the routine is at the consumer + `0xA2` and
  passes the reader's own proof, as copied into `stops.py` (family 2:
  A 29, B 8, C 28, D 7, E 53, F 5; family 3: A 2). So accept families 2
  and 3.
- **(b)** At a submit that finds one capture pending (pending, and
  submitted = completed + 1), the reader retires that capture and lets
  the new submit run, as a shutdown at a completion would. It does so only
  when everything else is as today, the shutdown routine is proven, and
  the controller DMA is idle. The shutdown's own mark may be gone by then:
  after a restart, `controller_suspended` expects `MDSTAR` back on the
  transfer buffer. If the spec finds an idle DMA too weak a sign, the
  other way is a hook at the shutdown routine's entry that records that
  it ran; its first six instructions are pushes a hook can replay.

**Behind a switch.** This code is shared by every native reader (the D-1
record's option 4). So the change goes behind a switch set only in the CD
music reader's recipe, as UT's heap restart does, and the other readers
keep their bytes. K-UI does not change [inference, for the spec to
confirm].

**Checks the spec must settle:**
- Whether the driver's init or shutdown clears the controller DMA's end
  status (`ISTNRM` bit 12), so a stale end cannot complete the new
  transfer early. The D-1 record has the shutdown clearing the two
  interrupt enables (bits 12 and 13 of `0xA05F6920`).
- What a retired capture can hold. If it carried a save to the card,
  whether retiring it can lose or tear that write.
- What part (a) changes for the 28 other programs in group A with a
  family 2 or 3 driver when they stop their driver.
- A row on the page for driver restarts, like HEAP RESTARTS.

**Reach:**
- Speed Devils E, J and U.
- Later, the six of shape 3, once H2 exists.

### Fix H1: the routine's second heap start

**UT's second heap start** (`KUI_NATIVE_HEAP_RESTART`, set only in the CD
music reader's recipe) was built in UT round 2 and kept in round 3's
reader `1d6ac3d0ead4`. On the console it took UT's level change (HEAP
RESTARTS 1), and in round 3 several matches played with CD music. On a
second start over the same pool, it:
- replays the initializer's first six instructions and runs the rest;
- takes the lease again through the game's allocator;
- counts it.

Its rows are chosen by each program's size and SHA-256, so it changes
nothing for any other program. Heisei Mahjong and Spec Ops US have
exactly UT's initializer: family 1, with the same six instructions.

**What is new** is the route:
- The handler goes in the routine's word for the initializer: Heisei
  `8C014FD0`, Spec Ops `8C024AB4`. UT's goes in the word its second call
  loads.
- It is entered by a jump, so PR is the return to the routine's caller.
- UT's row holds one return. Heisei has two callers, so a row needs two
  returns.
- The stage's binding proves UT's call shape. For these it would prove
  the routine's 26 instructions, its pool word, and that the pool equals
  the record's.
- Two new rows, one for each program's image.

**Checks the spec must settle:**
- How Heisei's initializer frees the pool. It ends with `bra 8C0E9D62`,
  which jumps on through entry 4 of a table (the word at `8C4A86B0`). The
  record's release is at `8C0E9D6C`. UT's step 3a takes the initializer's
  own free of the whole pool at the hooked release, called from the
  handler's return point; whether Heisei's path reaches it that way is
  not read.
- The same for Spec Ops.

**Reach:**
- Heisei Mahjong and Spec Ops US.
- Not Marionette Handler. Its initializer is family 3, so UT's replay does
  not fit it, and K-UI refuses it in group D.
  *Corrected 25 December 2026:* the DIRECT32 replay of 14 December has
  changed that. The game can be opened now. The five callers named on this
  page are right ([study](cdda-hidden-start-study.md)).

### Fix H2: the whole start again

This needs three things:
- The reader's heap hook would take a second entry through the record's
  own call, with the same pool, by H1's handler.
- Then S.
- Before either, what these six games' shutdown stops besides the
  controller, such as the sound driver and the disc's file system, and
  what that does to the CD music reader's own stream. That is not studied
  here.

Recommended only after S and H1 have run on the console, with that study
first.

## Recommendation and the steps after it

1. **One written spec for S and H1** (documentation only). It settles the
   checks above and the host and linked scenarios. Strongest model, max
   effort, ultracode off: a design whose mistakes cost console rounds.
   Written: [cdda-d1-spec-s-h1.md](cdda-d1-spec-s-h1.md).
2. **Build S** (high effort). One reader change behind its switch, plus
   the host model, a linked check, the byte comparisons, the
   reader-inputs record and a package: a reader-only round, about the
   size of UT round 3. The console test: Speed Devils US with CD music On,
   then E and J if at hand.
3. **Build H1** (high effort) after S's console result, the same way. The
   console test: Heisei Mahjong, then Spec Ops US.
4. Packaging and records: medium or low effort.
5. H2 later, with its own study first.

Each build is one behaviour change, by the standing rule. Building S and
H1 together would stack two changes before a console result. That is the
owner's call to make.

## Not measured

- **No independent review** of this study. It was not asked; ask first. A
  review would say whether the counts and the start-up/restart split hold
  under a second reading.
- **No console run.** The counts come from reading the code. They are not
  timings or results.
- **The hand readings** behind the set-aside and possible lists were done
  once, with no second reading.
- **What starts the six shape-3 restarts** is not shown, except Sengoku
  Turb's movie path. How often Speed Devils' mode change meets a pending
  capture is not measured. The console page did not say which part of
  check 1 failed.
- **What these games' shutdowns stop** besides the controller is not read.
- **What the counters miss:**
  - a shutdown and a start in different functions or states;
  - calls through tables or pointers they do not follow;
  - code loaded later. Only each disc's startup program was read. For
    example, the second programs of Striker Pro 2000 and Quake III were
    not.
- **Left to the spec:** the controller DMA's end status and a retired
  capture's card write (S), and the initializer's free (H1).
