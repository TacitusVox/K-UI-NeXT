<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Diagnosis: the all-tests round's two stops (Star Gladiator 2 J, Looney Tunes)

Written 20 December 2026, on the host only. **Nothing was built. Nothing
here ran on a console.** The console result is
[cdda-all-tests-19dec.md](cdda-all-tests-19dec.md) (K-UI `cc6766ddcea1`,
19 December). The scripts and their outputs are in
[`evidence/cdda-all-tests-diagnosis-2026-12-19/`](evidence/cdda-all-tests-diagnosis-2026-12-19/README.md).

Both games stopped with no page. So this page traces them from the code
and the original programs.

Tags: [code] K-UI's source at the branch head; [program] read in the
owner's files, in place; [count] a host run in this step's evidence;
[console] the owner's runs and files of 19 December; [record] an earlier
page; [inference].

## In short

- **Looney Tunes Space Race (EU): found, high confidence.**
  - The game asks its SDK pool for all but 30,720 bytes of it, at once.
    It asks right after the stage has taken the reader's lease from that
    pool [program, code].
  - The request is 260,160 bytes too big (corrected 20 December; see
    [the L1 spec](cdda-looney-tunes-l1-spec.md)), so the allocator returns 0
    [count].
  - The game then builds its own 14 MB heap at address 0, without a
    check. It stops before it sets up its display [program, inference].
  - This is the "all at once" case of
    [lease-starves-pool.md](lease-starves-pool.md). No smaller lease can
    help: the request leaves room for 30,688 bytes [count].
- **Its fix (L1):** a memory-fit row that makes that one request smaller
  by exactly the lease, 290,880 bytes (2.0% of the game's own heap). It
  would go in a trial reader behind its own switch, as Viva's V′ did.
  Effort: high. Yield: about 0.5 that it plays a race with music in one
  round.
- **Star Gladiator 2 (J): not established.**
  - The game ran, but very slowly. Its health screen lasts 10 to 60
    seconds by its code. On the console it lasted about five minutes
    [program, console].
  - The trial played on the same reader with the same kind of edits
    [console].
  - The full game's boot does work the trial's never does. It declares
    and uses a memory card and a vibration pack, loops on a memory-card
    check, then loops on the health screen [program].
  - That device work is the only code difference, so it is the first
    thing to test. The host shows no way for it to slow the game
    [program, code].
- **Next for Star Gladiator 2:** one launch with no build: no memory card
  and no vibration pack in any controller, and a report saved even if it
  crawls. A second launch, with no reader, only if that does not settle
  it.

## 1. Looney Tunes Space Race (EU)

### 1.1 What ran

- K-UI `cc6766ddcea1` with the standard CD music reader `78b9fec622e6`
  (payload CRC `CBA66E0A`) [console].
- Round A's direct start of `SPACERACE.BIN`: 2,217,196 bytes, CRC-32
  `BDDED551`, IP CRC `E52F29A4` [console].
- Background loading New (X), CD music On, Virtual VMU Off, RAM patches
  Off, cold boot [record].
- Two launches, `STREAM.TXT` slots 000 and 003 [console]:
  - each wrote its launch part (17 tracks, 41 extents) and no report;
  - K-UI's preparation took 11.1 s and 10.8 s.
- The owner: it "froze right after arming the maple worker", both times.
  No page [console].

### 1.2 What the game does when the stage hands back

- **The stage's order** [code: `vmu_native_heap_probe_stage.c`,
  `vmu_native_passive_stage.inc`]:
  1. The game runs from its entry until its SDK pool initializer returns
     (`COLD 20`).
  2. The stage takes its lease, 0x47000 + 64 bytes, from the bottom of
     the pool (`COLD 21`, `COLD 22`).
  3. It arms the worker (`COLD 30` to `COLD 37`), binds the route and the
     read-ahead (`COLD 40` to `COLD 45`), and prints its last lines,
     ending with `REAL MAPLE CALLBACKS ON`.
  4. It resumes the game.
- **The pool** [program]: `8C23F180` + 0xDC0E80 (14,421,632 bytes), up
  to `8D000000`. The start-up computes it from the BSS end word. It calls
  the initializer `8C09F100` (syMalloc 2.01, 32-byte units, allocating
  from the top) at `8C078CD0`.
- **The first request** [program]:
  - After storing the pool's size, begin and end, the start-up calls
    `8C0788E0` (at `8C078D0E`).
  - That routine asks the pool for its size plus the literal `FFFF8800`
    (minus 0x7800): 0xDB9680, 14,390,912 bytes. This is the game's own
    heap.
  - It hands the result to `8C0CD0BC` as the heap's base. Nothing checks
    for 0.
- **The arithmetic** [count]:
  - The request needs 449,717 units. The pool has 450,676.
  - With no lease, 959 units (30,688 bytes) are spare.
  - The lease takes 9,089 units (corrected 20 December from 9,090). The
    request is then 8,130 units (260,160 bytes) short.
  - The allocator returns 0 (`8C09F288`) [program].
- **After the 0** [program, inference]:
  - The heap's base is 0. Its first write goes to `00DB9678`, in area 0,
    not main RAM [program].
  - Every later heap call reads its headers from area 0: the boot ROM
    and hardware areas. What it reads there depends on the ROM's bytes
    and the cache. This was not modelled [inference].
  - If the heap's self-test fails, the game calls exit entry 1
    (`8C1B5C3C`). The reader hooks that exit for family 19 [record]. That
    would most likely have left the game, which did not happen [console,
    inference].
  - The other paths end in loops: the out-of-memory routine at
    `8C0787B8`; the failure path at `8C078E64` when its flag byte is 0
    (the file holds 1) [program]. A heap walk over area 0 can also loop
    [inference].
- **The screen** [program, inference]: the display set-up
  (`8C078DCC`, the start-up's third call) comes after the pool set-up.
  So the stage's last lines stay on the screen. That fits "froze right
  after arming".

### 1.3 Why K-UI let it through

- K-UI's quarter rule refuses only a lease larger than a quarter of the
  pool. This pool is 14.4 MB [code: `native_cache_pool_small`].
- The lease page says so: only a read of the game's start-up requests
  finds this case [record: lease-starves-pool.md].
- Round A's checks are about the layout, the exits and the direct start
  [record]. None of them reads the game's heap requests.

### 1.4 What else it could be

- **A hang in the stage after `COLD 34 WORKER ARM BEGIN`.** No evidence.
  The arm returns codes, and a failed code ends in a page [code].
  Family 19's exits are accepted on Kao [record].
- **Something in round A failing first.** Not before this point. The
  game reaches its Maple set-up (`8C078EF0`) and its music only after
  the start-up returns [program]. With its heap at 0, it does not get
  there [inference].
- **Settling it at no cost.** If the owner's video of 19 December shows
  the stage's last line, it decides this. `REAL MAPLE CALLBACKS ON` last
  means the stage finished and the game stopped.

**Confidence:** high that the lease starves the game's first request,
and that this request runs before any other game code that round A
touches. Not established: the exact place the game hangs.

## 2. Star Gladiator 2 (J)

### 2.1 What ran

- Reader M `914a28b493c2` (payload CRC `53B8770E`) with K-UI
  `cc6766ddcea1`, the same settings as Looney Tunes [console].
- `1ST_READ.BIN` 9,514,072 bytes, CRC-32 `3235BBF6`. `STREAM.TXT` slot
  002: the launch part only (66 tracks, 67 extents), no report. K-UI's
  preparation took 21.4 s [console].
- The owner: it "booted (I think)", spent about five minutes on the
  health and safety screen, then reached the next screen and froze.
  "If I had slept on it we'd get to the main menu." [console]
- **The trial played** (slot 001), on the same reader [console]:
  - 2 plays, 73.2 s of music, none run dry;
  - the longest heartbeat 2.91 ms; 27 read-ahead windows;
  - 1 sector failed its check; 15 blocks were read again.
- K-UI's display was 640×480 NTSC interlaced. So the VGA catalog's edits
  for these programs did not apply [console: `diagnostics.txt`;
  inference].

### 2.2 How long the health screen should last

- The screen's routine is `8C8A2280`. It adds one to a count each call.
  The boot loop calls it once a frame [program].
- State 1 lasts 601 frames. State 2 lasts up to 3,001 frames, or ends at
  Start [program].
- So the screen lasts 602 to 3,602 frames: 10 s to 60 s at 60 frames a
  second [count].
- About five minutes means about 83 ms a frame with no Start. With Start
  at the first chance, up to 0.5 s a frame [count]. So the game ran,
  about 5 to 30 times too slowly [inference].
- Each frame ends in `8C8C8D42`. It waits for the last render to finish,
  for at most 0x28870 µs (166 ms) on TMU0, then starts the next
  [program].
  - If every frame's wait runs out, each frame takes at least 166 ms,
    and 3,602 frames take about 10 minutes [count].
  - Whether the waits ran out is not known.

### 2.3 What the full game does that the trial does not

- **The IP's peripheral field** [program]: trial `01BB000`, J `01BBA00`.
  The J adds bit 9 (vibration pack) and bit 11 (memory card). These bit
  meanings are the IP.BIN format's; K-UI reads only bit 0 [code].
- **The boot state machine** [program]:
  - The trial's (`8C866C20`) runs its set-up and one pass. No loop.
  - The J's (`8C866C00`) adds:
    - Maple function 0x100 (vibration) sent to slots 2 and 8 through
      `8C8B52B2`, in its set-up. These are port A's and port B's second
      socket in the SDK's numbering [inference];
    - loop A: the per-frame pad and drive-status routine (`8C866280`),
      the memory-card check (`8C8AD5C6`) and the end of frame, until the
      check returns 0 or 0xFF;
    - loop B: the soft-reset check (`8C89F720`), the per-frame routine,
      the health screen and the end of frame.
- **The disc** [program]: the J has one more file, `BT_WARN.PVR`
  (1,048,608 bytes), the health screen's picture. Every other file has
  the same name and size, apart from `1ST_READ.BIN`.
- **What is the same** [count]:
  - The per-frame routine and the end of frame are named from 5 and 16
    places in both programs. 4 and 15 of those lie outside the boot state
    machine. So the trial's later screens use them too [inference].
  - The timer and interrupt-priority registers are named the same number
    of times in both. So no new timer or interrupt user is in the J.
- **The pool** [record: cdda-sg2-plasma-study.md]: the six allocation
  sites are the same in both. With M, the J has 289,248 bytes beside its
  vertex buffer, 4,032 more than with no reader. The picture is read in
  pieces into a fixed buffer, not into the pool [program].

### 2.4 The candidates, ranked

1. **The memory card and vibration work, with the reader in the Maple
   path.** Moderate to weak.
   - It is the only boot code the trial lacks [program].
   - The trial's IP declares neither device. So the trial did not test
     them with pd 1.09's driver (family 4) [inference].
   - With Virtual VMU Off, the reader passes the game's exact Maple list
     to the hardware. At each completion it reads one word per frame and
     checks the list. A failed check stops on a page [code:
     `vmu_native_passive.c`, the reader-only paths].
   - It does its music work only on batches that hold port A's
     controller request [code]. A batch with only card or vibration
     frames gets none. That would starve the music, not slow the game
     [inference].
   - So the host shows no way for the devices to slow every frame.
2. **The reader's own work fills each frame.** Weak, and not tested on
   the host. Long card work in its heartbeat, or a game read left waiting
   on the read-ahead, would slow the game like this [inference]. (Its
   report counts a waiting read given up after a quarter second without
   growth.) In the trial the longest heartbeat was 2.91 ms and no window
   was given up [console]. The J saved no report, so its counters are not
   known.
3. **Design M's edits meet the full game's boot.** Weak. The edits are of
   the same kind in both. The J has more room than with no reader. The
   picture does not use the pool.
4. **The card copy.** Weak. One of the J's 66 tracks is in two pieces on
   the card (67 extents; the trial's 66). The reader checks every
   block's CRC.
5. **Not the reader.** Not excluded. No record shows this copy of the J
   running on this console by any route [record: the library tables].

**Confidence:** not established. Candidate 1 is the only code difference,
not a shown cause. A report saved during the crawl would test candidate 2
(section 4.1).

## 3. Fix options

Effort follows the 14 December rule in `AGENTS.md`.

| Option | What changes | Module | Effort | Yield [inference] |
|---|---|---|---|---|
| **L1 (recommended), Looney Tunes** | A memory-fit row for `T15108D` V1.001 E, 2,217,196 bytes, `BDDED551`: halfwords at file offsets 0x68954 (8800 → 17C0) and 0x68956 (FFFF → FFFB). The literal becomes `FFFB17C0` and the request 0xD72640. The pool keeps the 30,688 spare bytes it has today beside the lease; the game's own heap is 290,880 bytes (2.0%) smaller [count]. | A trial reader: the row behind a new switch, as V′. K-UI: a trial row that sends this program to it. | High: it extends the memory-fit table and the trial route to a new title. V′ (accepted 19 December) and Speed Devils 5b ran the same rows on the console [record]. Packaging: medium. | About 0.85 that the game gets past its start-up; about 0.5 that it plays a race with music in one round |
| L1′, Looney Tunes | One halfword instead (0x68956: FFFF → FFFA): 327,680 bytes (2.3%) smaller, 67,488 bytes spare [count] | As L1 | As L1 | As L1 |
| L1″, Looney Tunes | L1's row in the standard reader instead | The standard reader's bytes change for every game | High | As L1; the run needs one control |
| **L2, Looney Tunes** | K-UI refuses CD music On for this program, with an explanation: "play with CD music Off" | K-UI | Medium | No music, and no freeze. For use if the owner does not want another Looney Tunes round now |
| L3, Looney Tunes | The lease outside the pool, in RAM a RAM map shows unused | Reader and K-UI | Max: the CD music reader has never run on such an arena | Only if L1 fails on the game's own heap |
| **Star Gladiator 2 (J)** | No fix until the cause is known (section 4.1) | – | – | – |

- **L1's spec must check** [design]:
  - K-UI's trial route and round A's direct-start row compose;
  - the edited halfwords lie in no window the record captures (the
    nearest named address, D13's call at `8C078BE0`, is 652 bytes on);
  - the stage's record replay still passes with the row, as it did for
    V′ [record];
  - nothing else reads the request's size: the pool size word is named
    twice (the set-up and the request), the heap size word once [count];
  - the standard reader and every other reader rebuild to their
    delivered bytes, and every other program's route is unchanged.
- **Why the yield is not higher** [inference]:
  - round A's other parts (D13, E2, the direct start's state) have not
    run past this point;
  - the game's own heap peak is not measured. If 2.0% less is too
    little for a level, the game stops at that level's load;
  - the music is likely one track off until round B [record: round A
    spec].
- **Star Gladiator 2, by what section 4.1 finds:**
  - the devices: a study of the reader's Maple path with a memory card
    and a vibration pack under pd 1.09. Max effort, on Opus: a stop whose
    cause no page shows. Fable only with the owner's go-ahead, after
    that;
  - the reader's own work (the report shows it): a diagnosis that reads
    the report's counters. High effort: the page then names what is
    slow;
  - not the reader: the owner copies the J's folder again. No build;
  - M's route, with the devices and the reader's work ruled out: a host
    study of M with the J's boot. Max effort.
- **Model** [AGENTS.md]: Opus for every step above. High for L1's spec,
  build and independent read; medium for packaging and L2; low for the
  records.

## 4. Console runs

### 4.1 Star Gladiator 2 (J): the smallest run that settles the lead

- **Free first.** The owner answers four questions:
  1. What was in each controller: a memory card? a vibration pack?
  2. Did they press Start on the health screen?
  3. What did the next screen show?
  4. How long was the screen black before the health screen?
- **Launch 1** (no build; the files already on the card):
  - Star Gladiator 2 (J), `T1204M`, CRC-32 `3235BBF6`.
  - Background loading New (X), CD music On, Virtual VMU Off, RAM
    patches Off, cold boot from K-UI. Confirm K-UI `cc6766ddcea1` on the
    Diagnostics line first.
  - One bare controller in port A. No memory card and no vibration pack
    in any controller. Other ports empty.
  - Press Start once the health screen allows it (after about 10 s). If
    the game asks about a memory card, continue without one.
  - Time the health screen. Note how far the game gets.
  - Save a report, as in the round's README (both triggers and
    A+B+X+Y): at the menu if the game gets there, or on the health
    screen if it crawls again. At a crawl the hold may take much longer
    than three seconds; hold until the pages say REPORT SAVED TO SD
    [inference]. Do not press Start while holding A+B+X+Y: during the
    boot, that combination resets the game [program: `8C89F720`].
  - Bring back `KUI/SURVEY/STREAM.TXT` and `launch-timing.txt`.
- **What launch 1 says:**
  - The health screen goes in about 10 s and the game reaches its menu:
    the devices are the lead (candidate 1).
  - The same crawl: the devices are ruled out. The report then shows
    whether the reader's own work fills the frames (candidate 2): its
    heartbeats a second, its longest heartbeat and its read waits. If it
    does not, go to launch 2.
- **Launch 2, only if launch 1 crawls and its report does not show the
  reader's work filling the frames.**
  - Star Gladiator 2 (J) with Background loading Off and CD music Off.
    Its launch-timing record should say "reader: Standard". No lease and
    no CD music reader.
  - It does not use the standalone file, so the B1 map build on the card
    does not matter. K-UI looks for the standalone file only under New
    (X) or the CD music reader [code: `games_retail.c`].
  - Runs normally: the cause is in M's route, with the devices ruled out.
  - The same crawl: the copy or the game, not the reader.
- **No control.** Nothing changes for any other game.
- **Cost:** one launch of about five minutes, and perhaps a second. No
  ZIP.

### 4.2 Looney Tunes: the run that would test L1

- **Free first.** The owner's video of 19 December: which line is last
  on the screen?
- **One launch** with L1's reader and K-UI:
  - Looney Tunes Space Race (EU), `T15108D`, `SPACERACE.BIN` CRC-32
    `BDDED551`.
  - The same settings as 19 December, cold boot.
  - Look for: the stage's lines give way to the game; the title; music;
    a race; a second race or level, for the heap cut.
  - Bring back `STREAM.TXT` and `launch-timing.txt`.
- **Controls:** none in L1's trial-reader form, when host checks show the
  standard reader's bytes and every other program's route unchanged.
  With L1″ (the standard reader changes): one control, Re-Volt (US), the
  usual control on that reader, because its bytes change.

## 5. Not established

- **Looney Tunes:**
  - the exact place the game hangs, and the stage's last line on the
    screen;
  - the game's own heap peak: whether 290,880 bytes less is enough in
    every level;
  - whether round A's D13, E2 and direct start work past this point.
  - A pool watch was not built. The arithmetic is exact, so it would
    only show the same request [inference].
- **Star Gladiator 2 (J):**
  - the cause;
  - whether the end of frame's 166 ms waits ran out;
  - which devices were in the controllers;
  - whether this copy runs on this console with no reader;
  - the reader's counters during the crawl (no report was saved);
  - how the reader's Maple path handles the memory card and vibration
    frames under pd 1.09.
- Nothing on this page ran on a console. No fix was built. Plasma Sword
  and Viva were left out, as asked.
