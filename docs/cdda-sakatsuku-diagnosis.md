# Sakatsuku Tokudaigo 1 and 2: the CD music reader's stop page

Status: **diagnosis, 6 December 2026. Option A2 built the same day (below).** The console result
is in [round 2's record](cdda-data-word-round-2.md#on-the-console-6-december). Option B is
studied in [cdda-sakatsuku-option-b.md](cdda-sakatsuku-option-b.md). Its design B1 was built,
hung on the console and was withdrawn the same day
([the B1 delivery](cdda-sakatsuku-b1-delivery.md#withdrawn)).
Evidence: `docs/evidence/cdda-sakatsuku-diagnosis/`.

The owner, 6 December 2026: "CD music off works for Unreal Tournament.
Diagnose Sakatsuku 1 & 2".

## What the console showed

K-UI `f7ed1419c4bc`, CD music reader `b3fd7835b486`, Virtual VMU Off,
Background loading New (X), CD music On. Both discs stopped on the same
reader page (photos, transcribed in
[reading.txt](evidence/cdda-data-word-round-2/console-2026-12-06/reading.txt)):
phase 2, detail `8C159EA0` (the heap initializer's slot), scanned heap
begin `8CE80000`, bytes `00180000`.

## The cause

**The game's memory pool begins inside the reader's own memory.**

- The reader's stage is loaded at `8CE00000`. With its variables it
  reaches `8CED3728` (846 KiB). It is still running when the game sets up
  its memory pool. At that moment it takes its 284 KiB lease from the
  bottom of the pool.
- Sakatsuku's pool is the top 1.5 MB of memory, `8CE80000` to
  `8D000000`. The lease and its two headers would cover `8CE80000` to
  `8CEC7040`.
- That range is the stage's own memory: by their names, its card read
  cache, card work and scramble buffers (`stage-objects.txt`).
- The reader checks this before it arms its hook in the game
  (`kui_vmu_native_stage_bottom_allocation_safe`), and refuses. Its scan
  reports a refused placement as phase 2 with the slot as the detail
  (`src/loader/native_cold_discovery.inc`). That is the page. The hook was
  never armed.
- Both discs carry the same program layout, so they stop at the same
  addresses.

**Why K-UI offered them.** K-UI's launch check tests that the pool misses
the program and is large enough for the lease. It does not know where the
reader's stage ends, so it cannot test the pool against the stage. The
data-word study counted "offered" with K-UI's checks only. The reader's
placement check was not run, and it refuses both discs. (The repository's
library table models this gate as `placement_384k`.) It is the same kind
of miss as Yamazaki and L.O.L.: a check the study did not run. Before
round 2, the exit check refused both discs, so the console never reached
this check.

## Checked on the computer

| Check | Result |
|---|---|
| K-UI's record for both programs, built as K-UI builds it (`placement.c`) | Through the data-word proof. SDK submit `8C0CAD64`, initializer `8C01E944`, slot `8C159EA0`, allocate `8C01EA26`, pool `8CE80000` + 1.5 MB: the page's numbers |
| The slot's word in each program | The initializer, as the record says |
| K-UI's two pool checks | Both pass: no overlap with the program, not too small |
| The reader's placement check, its stage `8CE00000`..`8CED3728` | Refused, for a bottom lease and a tail lease alike |
| The same check, the stage ending at `8CE80000`; then 32 bytes later | Passes; refused. The stage's end is the only reason |
| The reader examined | The recipe's module is the delivered `35b1e0a3…`; its stage binary is inside it; the stage has the bottom-lease check and the cached scan |
| The programs | SHA-256 `458dfc32…` and `0a144c5e…`, the corpus copies. Their CRCs match the launch records (`reading.txt`) |

`run.sh` repeats every line. `placement.txt` and `stage-objects.txt` are
its output.

## Ruled out

- **The hook's arming and the put-back entry.** Each would show the same
  page, but they run after the placement check, which stops first. The
  slot also holds the word the arming expects.
- **A disc or card fault.** The page is the reader's own deliberate check,
  and its numbers are K-UI's record.

## What runs now

CD music Off. K-UI then routes both discs as before round 2. The library
table gives New without the virtual VMU: the reader-only module, which
takes nothing from the game's pool (without that module, the Standard
reader). The owner, 6 December 2026: "These two games do work with CD
music off, by the way" (K-UI build not stated).

## Next steps

| Option | What it does | Sakatsuku | Cost |
|---|---|---|---|
| **A. K-UI refuses before launch** (recommended) | The reader states its stage's end in a record, as it states its exit rules (`KUIXRL01`). K-UI runs the reader's own placement check on it before launch, and refuses with a line naming CD music Off | A clean refusal instead of the stop page; plays with CD music Off | A spec, then a reader rebuild (the record only) and a K-UI build; one console check |
| A2. K-UI alone | K-UI assumes every stage may reach `8CF00000`, the limit each stage build is held to | The same | K-UI only. It may refuse a pool the reader accepts today (one starting between a stage's end and `8CF00000`), so it needs the sweep below first |
| B. The reader serves such pools | Keep the memory the stage still needs below `8CE80000`: 512 KiB where it now uses 846 KiB | Plays with CD music | A study first (which buffers are no longer needed when the lease is taken), then a reader round |

**The sweep** (run 6 December at the owner's word, `sweep.txt`):
`sweep.c` over the 426 programs, against this reader's stage and the
installed New reader's stage (`8CEC5AE8`).

- **Only the two Sakatsuku discs** meet a stage. On the CD music reader,
  106 programs pass K-UI's pool checks and 2 of them, Sakatsuku 1 and 2,
  fail the reader's placement check. On the installed New reader, 80 pass
  and none fail.
- **Option A2 costs nothing today:** with every stage assumed to reach
  `8CF00000`, no program the readers accept now would be refused.
- Not modelled: K-UI's other refusals (track map, program size); the
  corpus holds only discs with audio tracks.

So option B would win two discs, each with one 70-second audio track
that may or may not be played. Options A or A2 give both a clean refusal.

## Option A2: the build

The owner, 6 December 2026: "I kind of want to not deal with those two
games again, so build A2 so we can figure out how to fix it for those two
games". Option B is a later step and is not started.

- **The rule** (`include/kui/vmu_native_stage_window.h`). For either
  Background reader, K-UI takes the memory the stage's lease would cover:
  the lease and its two 32-byte headers from the bottom of the pool, or
  the whole arena for an arena pool. If that memory meets `8CE00000` to
  `8CF00000` in any RAM alias, K-UI refuses before launch. A span that
  ends exactly at `8CE00000` is admitted.
- **The order.** After the program-overlap and pool-size checks: a pool
  too small keeps its own line. A saved proof record is not published
  for such a pool, and a saved mapping hint is not used for it.
- **The lines.** Like the pool-size refusal, each names a whole setting
  that starts the game:
  - CD music reader: where the installed standalone New reader takes the
    game, the existing line "Only standalone New can take this game, but
    it has no CD music. Set CD music Off". Otherwise "This game's SDK pool
    lies where the CD music reader has to run. Set CD music Off and
    Background loading Off".
  - New and New (eager): "This game's SDK pool lies where the Background
    reader must run.", then the same setting a small pool names
    (Virtual VMU Off, the standalone reader, or Background loading Off).
- **Not changed.** The Standard reader, the readers' own checks, every
  module, every other refusal.
- **Cost.** By the sweep above, Sakatsuku 1 and 2 only.

## Not established

- Which of the reader's two scans drew the page: the screen is cleared
  when it stops. On the computer both refuse with these numbers.
- Programs outside the CD-audio corpus.
- Whether Sakatsuku plays its audio track.

## Effort

| Step | Model and effort |
|---|---|
| The sweep | Medium (done) |
| Option A's spec | High. The reader's check already exists, and the record follows `KUIXRL01` |
| Option A's build | High |
| Packaging | Medium |
| Option B's study | The strongest model at max |
| Ultracode | Off for each step |
