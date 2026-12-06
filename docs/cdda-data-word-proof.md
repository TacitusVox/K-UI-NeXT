# CD music reader: the data-word proof for the interior scanner (study and written spec)

Status: **host study, 6 December 2026.** Nothing was built for a console
and nothing here is a console result. The owner, 6 December 2026: "Do the
study for Option 1" (the data-word proof, listed in the
[B2 study](cdda-group-b-exit-study.md), "What comes after round 1").
Baseline: K-UI `f178e0bc09d5` (installed, [round 1](cdda-b2-round-1.md))
and the installed CD music reader `b3fd7835b486`
([PAL 60 Hz round](pal-60hz-tv-catalog.md)). Every number is a host reading
of the owner's 426 startup programs, read in place. Evidence and tools:
`docs/evidence/cdda-data-word-study-2026-12-06`.

Round 2 was built from this spec the same day (decisions 1 and 2 as
recommended): K-UI `f7ed1419c4bc`, [record](cdda-data-word-round-2.md).

## The answer in short

- **All 12 are compiler literal pools.** In each of the 12 group B discs
  that the scanner holds back, the halfword that looks like a branch into
  a hook window is half of a 4-byte constant in a pool of constants that
  the compiler placed after a jump or return. Today's pool proof accepts
  only one narrow kind of pool. These pools fall outside it because they
  start with 2-byte constants (10 of the 12), are opened by `bra` or `jmp`
  instead of `rts` (5), have a delay slot other than a `nop` or a pop (4),
  carry an alignment halfword before an all-address pool (L.O.L.), or hold
  data that itself reads as a load or a branch into the pool (Shin Honkaku
  Hanafuda, Sega GT PAL). One (Rayblade Trial) has a constant read by
  `mova`. Many have several of these.
- **The proof:** a halfword is data when it lies in an *island*: a run of
  constants right after an instruction that cannot fall through (`rts`,
  `bra` or `jmp`, and its delay slot), every constant read in full by a
  load from outside the island, and nothing outside the island branching
  into it or holding its address. Execution can then never enter the
  island, so nothing in it ever runs.
- **On the whole launch check, 17 programs pass that K-UI refuses today;
  12 of them would be offered the CD music reader:** 10 of group B and
  the two Sakatsuku discs of group C. The other five (Expendable, the two
  Spider-Man discs, Tony Hawk's Pro Skater and Tony Hawk's Skateboarding)
  then meet K-UI's pool rule, as today. With a `mova` read counted as well
  (decision 1): 18 and 13, adding Rayblade Trial.
- **Nothing that passes today changes.** All 136 programs that give a
  record today give the same record, digest for digest; the proof runs
  only after today's check, round 1's rules included, has refused.
- **It never classed reachable code as data.** An independent whole-program
  check found no overlap in any of the 426 programs between code walked
  from the program's entry (57 million halfwords) and the largest set of
  islands the rules allow (2.1 million islands). The same check finds
  overlaps in 426 programs when any halfword may open an island and in
  367 when a call may: it can see a wrong rule.
- **K-UI only.** The reader replays K-UI's record without running the
  scanner, so the installed CD music reader `b3fd7835b486` takes these
  records as it is. It already publishes the record K-UI gates on
  (`KUIXRL01`, all six bits). One K-UI delivery, one console sitting.
- **Left in group B afterwards:** Sega GT PAL (its window now passes; it
  still needs a seventh exit rule for its exit code, the ordinary pair
  with the compact loader), Rayblade Trial if decision 1 is no, the 6
  launcher and browser discs, and the 7 games with exit code of their own.
- **Giga Wing J and U under the stricter standard** (the B2 study's
  decision 2): this proof does not take them. Their loader closure still
  refuses (`closure.txt`). They are offered and play under rule c as it
  stands; nothing changes for them.

## What the scanner guards, and why it refuses these 12

Before K-UI hands the CD music reader a record, every hook the reader will
install has a *window*: the bytes of the game's program that the hook
overwrites. The interior scanner (`src/core/vmu_native_patch.c`) refuses a
window when any halfword of the program, read as an instruction, would
branch into the middle of it, or any aligned word holds an address inside
it. Such code would land in the middle of the hook and crash. The scanner
cannot tell code from data, so a constant that happens to decode as a
branch counts as well. Its one exception today is a narrow *pointer pool*:
2 to 32 RAM addresses after `rts` and a `nop` or pop, each read by a load
from before the `rts`, or one of two exact SDK forms.

The 12 refusals (`scanner-sources.txt` of the B2 study; this study's
`shapes.txt` describes each island):

| Disc | Window refused | Why today's pool proof refuses |
|---|---|---|
| Donald Duck Goin' Quackers (U, T17714D50) | start-up hook | opened by `jmp`; a 2-byte constant and an alignment halfword first |
| Record of Lodoss War (J, T27903M) | release hook | 2-byte constants first |
| Tantei Shinshi Dash (J, T44401M) | start-up hook | opened by `bra`; 2-byte constants first |
| Unreal Tournament (U, T15125N) | controller hook | opened by `bra`, delay slot `mov #`; 12 2-byte constants; a scalar |
| Yamazaki (J, HDR-0050) | controller hook | opened by `bra`; a 2-byte constant first |
| Giga Wing (J, 6107358) | release hook | delay slot a store; 5 2-byte constants; 9 scalars |
| Sega GT (E, MK-5105350) | release hook | 2-byte constants; 7 scalars; one of its own words reads as a branch into the pool |
| Yume no Tsubasa (J, T19706M) | controller hook | opened by `bra`, delay slot `mov #`; 2-byte constants first |
| L.O.L. (J, T2106M) | second exit | an alignment halfword before an all-address pool |
| POD 2 (E, T-17710D50) | loader or third entry | 3 2-byte constants first |
| Rayblade Trial (J, 6107747) | second exit | delay slot a store; a 2-byte constant; a word read by `mova` |
| Shin Honkaku Hanafuda (J, T16601M) | second exit | one of its own words reads as a load from inside the pool |

These are the usual shapes of a compiler's literal pool: 2-byte constants
read by `mov.w`, then an alignment halfword, then 4-byte constants read by
`mov.l`, after an unconditional jump or return.

## The proof

### Why it holds

The scanner's question for an apparent branch is whether that halfword can
ever run. Execution reaches a halfword in only three ways: falling through
from the halfword before it, a branch, or a jump through a computed
address. Take an *island*: the halfwords after an instruction that cannot
fall through, `rts`, `bra` or `jmp @Rn`, and its delay slot.

- **Falling through.** Whatever reaches the opener runs it and leaves, its
  delay slot with it. If nothing reaches the opener, nothing falls through
  it. This holds whether the opener is real code or itself a constant that
  only reads as `bra`, so the island need not start at the pool's real
  start; the scanner takes the nearest opener behind the halfword.
- **Branches.** No halfword outside the island, its delay slot included,
  may read as a branch into the island or into the delay slot. Halfwords
  inside the island are not sources: the first entry into the island
  would have to come from outside it, and none does.
- **Computed jumps.** No aligned word anywhere in the program may hold an
  address inside the island or its delay slot. Like the scanner's own
  check of the window, this covers addresses written plainly in the
  program, not addresses built by arithmetic (the scanner's stated limit).
- **Positive evidence.** Every constant in the island must be read in full
  by a PC-relative load from outside it: each 4-byte word by a `mov.l`
  (or a `mova`, decision 1), each 2-byte constant by a `mov.w`. A load
  that reads part of a word, the delay slot or the alignment halfword
  refuses. This rejects code that merely happens to follow a jump: code
  is not read by loads.

### The rule, exactly

For a halfword `S` of the program that reads as a branch into a window,
after today's pool proof has refused it:

1. **The opener.** The nearest halfword `T` behind `S`, at most 1,024
   bytes back, that is `rts` (`000B`), `bra` (`Axxx`) or `jmp @Rn`
   (`4n2B`), whose next halfword (the delay slot) is not itself a branch,
   a call, a jump or a return, and whose island (item 2) holds `S`.
   `braf` and `rte` do not open an island: no program needed them.
2. **The island**, from `T + 4`: first any number of halfwords each read
   by some `mov.w` and not the start of a word some `mov.l` or `mova`
   reads; then, if not 4-byte aligned, one alignment halfword that is
   `0009` or `0000` and that nothing reads; then any number of 4-byte
   words each read by some `mov.l` (or `mova`, decision 1) and whose upper
   half nothing reads apart. The island is all of this, at most 1,024
   bytes from `T`. Its guarded range is `[T + 2, end)`: the delay slot
   and the island.
3. **One pass over the program**, with the island's own halfwords skipped
   as sources:
   - an aligned word anywhere holding a RAM address in the guarded range
     refuses;
   - a `mov.l` (or `mova`) whose literal lies in the guarded range must
     read one of the island's words, else it refuses; a `mov.w` must read
     one of its 2-byte constants, else it refuses;
   - a direct branch (`bra`, `bsr`, `bt`, `bf`, `bt/s`, `bf/s`) into the
     guarded range refuses, from its delay slot as well.
4. **Every constant is read**: each word and each 2-byte constant of the
   island has at least one load from step 3. Otherwise it refuses.
5. **No window overlaps the guarded range.**
6. A passed island serves every later source inside it, as a passed pool
   does today. A source the proof refuses refuses the window, as today.

No second island may vouch for a source: a branch from outside the island
refuses even if it sits in another pool. Measured, nothing needed one.
Each island is one pass over the program, like each pool node today.

### Measured on the 426 programs

The prototype (`make_dw.py`, a scratch copy of the production scanner)
puts the proof behind today's pool proof. The harness (`dw_full.c`) runs
K-UI `f178e0bc09d5`'s record path in production code, round 1's six rules
on, then, only where that refuses, the same path with the proof
(`proof.txt`, `proof.json`).

| Measured | Result |
|---|---|
| Prototype with the proof off, against the production scanner | Same answer and record for all 426 |
| Programs that give a record today | 136, each with the same record digest with the proof |
| Newly resolved with the proof | 17 (11 of group B, 6 of group C); with `mova` counted, 18 |
| Their records replay as the reader replays them, with no proof code | 17 of 17 (18 of 18) |
| Deferred controller start-up among them | None |
| K-UI's pool rules for the 284 KiB lease | 12 pass (13 with `mova`); 5 meet "the pool overlaps the program" |
| Islands per program | at most 2; the largest 88 bytes |

Offered to the CD music reader:

| Group | Disc | Record |
|---|---|---|
| B | Donald Duck Goin' Quackers (U, T17714D50) | family 1 |
| B | Giga Wing (J, 6107358) | family 14, rule c |
| B | L.O.L. (J, T2106M) | family 4 |
| B | POD 2 (E, T-17710D50) | family 3 |
| B | Record of Lodoss War (J, T27903M) | family 5 |
| B | Shin Honkaku Hanafuda (J, T16601M) | family 7 |
| B | Tantei Shinshi Dash (J, T44401M) | family 2 |
| B | Unreal Tournament (U, T15125N) | family 9 |
| B | Yamazaki (J, HDR-0050) | family 4 |
| B | Yume no Tsubasa (J, T19706M) | family 13, rule b |
| C | Sakatsuku Tokudaigo (J, HDR-0126) | family 2 |
| C | Sakatsuku Tokudaigo 2 (J, HDR-0183) | family 2 |
| B | Rayblade Trial (J, 6107747), decision 1 only | family 4 |

The two Sakatsuku discs are in group C because Virtual VMU's 384 KiB
lease does not fit them; the CD music reader's 284 KiB lease does, and the
scanner was their remaining gate. Sega GT PAL's window passes with the
proof (`windows.txt`), but its exit code has no rule yet.

Forms measured and not chosen: `rts` only (12 resolved: loses Tantei,
Unreal, Yume, Donald Duck, Yamazaki); no 2-byte constants (9); no
self-reference in the island (16: loses Expendable, and Sega GT's window);
a second island allowed to vouch (17, the same as the chosen form).

### The independent check

`dw_audit.c` asks the opposite question for every program: which halfwords
can the rules ever call data, and does any of them run? It forms every
island the rules allow from every opener (`braf` and `rte` included, so a
wider set than the proof uses) and keeps the largest set that satisfies
the rules together: an island falls when a source outside the set
branches into it, a load reads it wrongly, any aligned word holds its
address, or one of its constants has no reader outside the set. Every
island the scanner can prove lies inside that set. Separately it walks the
program's code from its entry: fall-through, direct branches and calls,
calls and jumps through a register loaded from a literal, and
literal-loaded addresses that start with a usual function prologue.

| Rules | Islands standing | Programs where an island holds walked code |
|---|---:|---:|
| The proof's | 2,089,926 | 0 |
| The proof's, `mova` counted | 2,149,904 | 0 |
| Any halfword may open an island (a wrong rule) | 106,206,957 | 426 |
| A call (`bsr`, `jsr`) may open an island (a wrong rule) | 2,658,328 | 367 |

The walk reaches 57 million of the 439 million halfwords: it does not
follow tables of addresses, and much of a startup program is data. So the
check can miss code that is entered only through such a table; it shows
no case where the rules call walked code data (`audit.txt`).

## Round 2's spec

### The design in short

K-UI runs today's check first, unchanged, and round 1's second pass after
it, unchanged. Only where both refuse, only for a module that publishes
the `KUIXRL01` record (the CD music reader), and not for a program with
the deferred controller start-up, K-UI runs the exit check once more with
the proof allowed in every interior scan: first with no rule (an ordinary
record), then with the rules (a record of family 12 to 17, exactly one
rule, as round 1). The record is an ordinary record; the reader is not
changed.

### Where it lives

- **The scanner** (`src/core/vmu_native_patch.c`): the island proof, behind
  today's pool proof, in a new entry point that the exit check calls
  only in the proof pass. It is compiled only under
  `KUI_NATIVE_EXIT_RULES` (K-UI and host tests; never a reader's recipe),
  so every reader rebuilt from the new source keeps its bytes: the
  scanner is linked into reader stages.
- **The exit check** (`src/core/vmu_native_exit.c`, its firmware
  include): a proof bit beside round 1's rule bits, carried the same way
  (`EXIT_RULES_PARAM`), so that every interior scan of the pass uses the
  proof, as measured. With the bit clear each call is today's.
- **The record builder** (`src/core/vmu_native_resolution_cache.c`,
  `discover()`): the proof pass after round 1's, as above, with an output
  that says the result came through the proof. K-UI's build only, carried
  as round 1 carries the rule bits.
- **K-UI** (`src/apps/games_native_cache.inc` and
  `games_native_repeat.inc`):
  1. The proof runs where round 1's rules may run
     (`kui_native_exit_rules_allowed(...)` is not zero) and K-UI's own
     switch is on (a new `KUI_NATIVE_DATA_WORD_PROOF`, 1 in K-UI's
     recipe). To withdraw the proof after a console result, K-UI's
     switch goes to 0; no reader changes.
  2. **The repeat-launch store** (`0:/KUI/GMCACHE`): a result through the
     proof is stored under its own key, the present key's domain text with
     "data-word proof 1" added. K-UI with the switch on reads the present
     key first and then that one; a K-UI without the proof never reads
     it, so a withdrawn proof leaves no stored record admitted.
  3. **The saved-proof file** (`KUI/VMU/native-cache`, both writers):
     never a result through the proof. It is for Virtual VMU On, where
     this reader is not offered.
  4. **The log line** "Native reader: data-word proof", fresh or stored,
     before the pool rules, beside round 1's lines. It ties a console note
     to the proof, also for a program the pool rule then refuses.
  5. Everything after is today's: admission, the pool rules and their
     sentences, the seed, the launch.
- **Other builders** (the physical-disc VMU launcher, the Smash Pack route)
  keep today's call.
- **The reader:** none. Round 1 showed that the stage takes K-UI's record
  without its own discovery: 14 programs whose exits only K-UI's rules
  can find started on the console on 5 December.

### Commits

Source commits, in this order, each with its host tests; documentation
apart.

1. The island proof in the scanner and its entry point, with authored
   fixtures and mutations. No caller: nothing changes for any program.
2. The proof pass: the exit check's bit, the builder's pass and output,
   K-UI's switch, gate, store key, saved-proof exclusion and log line.
   This is the round's one behaviour change.

Decision 1 decides whether `mova` counts; it is one clause of commit 1.

### Host checks

- **Fixtures and mutations** (`tests/test_vmu_native_patch_literal_pool.c`
  or a new file of its own): an island opened by each of `rts`, `bra` and
  `jmp` passes, with 2-byte constants, an alignment halfword and words;
  each condition broken alone refuses: a constant nobody reads; a `mov.w`
  reading half a word; a `mov.l` reading the delay slot or the alignment
  halfword; a branch into the island from outside, and from its delay
  slot; a branch into the delay slot; an aligned RAM word holding an
  address in the island; an island opened by `bsr`, `jsr`, `braf` or
  `rte`; a branch-like delay slot; an island over 1,024 bytes; an island
  overlapping a window; a source vouched for only by a second island.
  The island's own halfwords reading as a branch or load into it pass.
  `mova` as decision 1 says. With the entry point unused, every existing
  scanner test gives today's answer.
- **The exit check and builder** (`tests/test_vmu_native_exit_rule_builder.c`
  and the exit tests): the proof pass runs only after both passes refuse,
  only with the bit, never for the deferred start-up; its no-rule result
  has an ordinary family and its rule result exactly one rule; the output
  says which.
- **K-UI's launch check on the host** (`tests/test_games_native_cache.c`):
  a module without `KUIXRL01` gets today's answer; with it, READY and a
  repeat-launch record under the proof key; that record read back,
  replayed and admitted with the log line; with K-UI's switch off it is
  never read and the program is refused as today; nothing under
  `KUI/VMU/native-cache`.
- **The owner's programs**, all 426, read in place, with the production
  build: the same 136 records with the same digests; the 17 (or 18) of
  `proof.json` with the same families, entries and digests; no other
  program resolved. Original-backed; the input inventory is
  `docs/evidence/cd-audio-corpus-2026-11-20`.
- **Every reader byte for byte** from the merged source, per line of
  `docs/gui-lines.json` (rule 1 of `docs/gui-lines.md`), and
  `python3 tools/check_gui_lines.py`. K-UI's bound inputs keep their
  recorded hashes.
- **The installed reader through K-UI's production admission path:**
  `b3fd7835b486`'s packaged bytes publish `KUIXRL01` with bits `0x3f`
  (read for this study at payload `0x150`).

### Delivery

A K-UI delivery: identical `KUI/boot.kui` and `KUI/runtime.kui`, the
`check_gui_lines.py` run first, `docs/gui-lines.json` updated in the
docs commit. `CONTROL/` holds K-UI `f178e0bc09d5`. The CD music reader
stays `b3fd7835b486`; no reader file is in the archive.

### Console tests

Virtual VMU Off, Background loading New (X), CD music On, cold boot,
Diagnostics first line confirmed first.

| What | Discs | Looks for |
|---|---|---|
| No change | POD SpeedZone and one of round 1's discs | As before; the proof never runs for them |
| The proof | Each offered disc the owner has: the ten of group B, the two Sakatsuku (and Rayblade Trial with decision 1) | Offered, starts, music where the game plays it, report saved; the log line "Native reader: data-word proof" |
| The exits | One soft reset on three or four of them | As round 1's discs do on this reader |
| Unchanged refusals | Spider-Man or a Tony Hawk disc, if the owner has one | Refused before launch as today; the log now shows the proof line and the pool line |

| If the console shows | It means | Then |
|---|---|---|
| Each disc starts, plays and leaves as round 1's discs do | The proof holds | It stays |
| A disc is refused with "SDK not recognized" | The owner's copy differs from the corpus copy, or the K-UI is not the one delivered | Its size and hash against the corpus; Diagnostics first line |
| A disc crashes or restarts at a moment of play, or on its soft reset | Code ran inside a hook the proof cleared, or an exit the record does not cover | K-UI's switch off; a diagnosis (strongest model, max) |
| A disc of no change differs | Not this round: the proof never runs for it | Compare with round 1's result |

## Decisions for the owner

1. **Count a `mova` read as a word's read (recommended).** It adds Rayblade
   Trial (a trial disc). Compilers read floating-point constants this way;
   the independent check finds no overlap with it either.
2. **Leave rule c as it stands for Giga Wing J and U (recommended).** The
   stricter standard would need more than this proof, and all three Giga
   Wings already play.

## Not established

- Anything on the console.
- That the owner's discs are the corpus copies.
- Control flow through computed addresses: the proof rests on the same
  model as the scanner itself (direct branches and addresses written in
  the program). The independent check's walk covers 13 % of the
  halfwords, the code it can reach without tables of addresses.
- How long the proof pass takes on the console. It runs only for programs
  refused today, at most two passes over the program here.
- Whether any newly offered game starts a second program in play
  (Unreal Tournament has a loader of its own), and what it then does.
- Sega GT PAL's seventh exit rule, the 7 games with exit code of their
  own, and the 6 launcher discs: not part of this round.
- No independent read of this study was made (the owner's rule of
  5 December: one only when asked).

## Effort

| Step | Model and effort |
|---|---|
| Round 2's source from this spec (two commits, host checks) | Opus, high |
| Its build comparisons, packaging and record | Opus, medium |
| Reading its console result | Medium if every disc starts and plays; the strongest model at max for a crash, a restart or a refusal |

Ultracode off for each.
