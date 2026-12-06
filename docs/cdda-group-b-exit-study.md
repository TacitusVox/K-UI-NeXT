# CD music reader: group B's exit check, and round 1's written spec (study B2)

Status: **host study, 5 December 2026.** Round 1 was built from the spec below
and delivered the same day, K-UI and reader `f178e0bc09d5`, not yet run on a
console ([record](cdda-b2-round-1.md)). The study itself built and delivered
nothing.
Baseline: Test 104 (`1693ca28a8cd`) with K-UI `8e1161da2808`
([record](cdda-background-test-104.md)). This is step B2 of the
[plan](cdda-coverage-plan.md). Every number here is a host reading of the
owner's 426 startup programs, read in place; none is a console result.
Evidence and tools: `docs/evidence/cdda-b2-study-2026-12-05`.

## The answer in short

- **Group B does not need the larger design.** Six small rules, each for one
  arrangement of exit code, let **14 of the 39** programs pass the exit
  check. Each rule puts together parts the check already accepts today in
  other arrangements. On the whole launch check **13 would be offered the
  CD music reader**: Motto Pro Yakyuu Team wo Tsukurou passes the exit
  check and is then refused by K-UI's pool rule, as its two sister discs in
  group A are today.
- **Nothing that passes today changes.** All 426 programs give the same
  answer and the same record as today when the rules are tried only after
  today's check has failed. Measured on a prototype, record for record.
- **The other 25:** 12 are held back only because the scanner reads a data
  word as an instruction (one later widening would take most of them); 6
  are launcher and browser discs, best left out; 7 are games with exit code
  of their own.
- **A reader without exit hooks:** possible in principle, not for round 1.
  It gives up the reader's clean stop, needs a new mechanism in the low
  reader where 24 and 12 bytes are free, and would add 9 discs of group B.
  It belongs with the larger design.
- **AUDIO64:** the shared port picker is the SDK library's own. Of 173
  programs on discs that carry AUDIO64, 75 let the library pick their
  ports, 48 open ports from their own code, 50 could not be classed by
  this method. Toy Ranger carries Toy Commander's own allocator, at other
  addresses. Toy Racer has a later version of that engine.
- **Toy Racer** would be offered the reader by round 1 (rule d). Its own
  sounds range over all 64 ports, so its music is expected to drop out as
  Toy Ranger's would, until it has a port rule of its own.

## What the exit check is for

The reader's worker lives in memory that the game's own allocator hands
out. If the game quits, restarts itself or starts another program, that
memory is taken back while the worker still runs from it. So before launch
K-UI finds every place in the program that leaves, and the reader puts a
hook at each one. A hook ends in the reader's own stop: music silenced,
screen restored, report page. Where K-UI cannot account for every such
place it does not offer the CD music reader.

The places are SDK routines with fixed code:

- **The exit pair:** two exit routines that stand together. Three builds
  exist: the *ordinary* pair, the *PVR* pair (the same with the graphics
  shut-down in front; its second routine starts 54 bytes after the first,
  not 48) and the *early* pair of an older SDK (the first routine is only 8
  bytes long).
- **The loader:** the routine that loads another program from the disc and
  starts it. Three builds: *ordinary*, *PVR* and *compact*. It ends in a
  short piece of code, the *thunk*, that jumps back to its start.
- **The firmware check:** a routine that calls the console's firmware by
  itself.

"Accounting for" has three parts, all on the program's bytes before
launch:

1. Each routine matches its SDK shape word for word where the shape is
   fixed.
2. A **census**: every instruction in the whole program that loads one of
   the two firmware addresses (the system-call vector `0x8c0000e0`, the
   boot entry `0x8c008300`) must sit at a known place inside one of those
   routines. One load anywhere else refuses the program.
3. A **scan**: nothing else in the program may branch or point into the
   bytes a hook replaces (the *window*: 12 bytes, or 8 for the early
   pair's first routine).

Today the check accepts eleven arrangements (the record's *exit family*):

| Family | Arrangement |
|---:|---|
| 1 | ordinary pair, ordinary loader |
| 2 | PVR pair, PVR loader |
| 3 | PVR pair, compact loader |
| 4 | ordinary pair alone |
| 5 | ordinary pair and the allocator's fatal-error handler |
| 6 | PVR pair, PVR loader and one restart routine |
| 7 | early pair alone |
| 8 | early pair, compact loader |
| 9 | ordinary or PVR pair, firmware check |
| 10, 11 | early pair, firmware check |

## Group B's 39 programs

Group B is the plan's group where every other gate passes and only the
exit check fails. One row per disc: `group-b.txt` in the evidence folder.

| What the study found | Discs |
|---|---:|
| One rule of round 1 admits the exit code | 14 |
| Only the scanner holds it back, on a data word | 12 |
| A launcher or browser disc | 6 |
| A game with exit code of its own | 7 |
| All | 39 |

### The 14, by rule

Each is an arrangement of routines that the check knows, standing in a
combination it has not been taught.

| Rule | Arrangement | Why refused today | Discs |
|---|---|---|---|
| a | PVR pair alone | Only the ordinary pair may stand alone | 7: Boku no Tennis Jinsei, Gundam Battle Online and its Trial, Kanon, Monaco Grand Prix Racing Simulation 2 On-line, Motto Pro Yakyuu Team wo Tsukurou, Seimataisen |
| b | PVR pair, ordinary loader | The PVR pair is accepted with the PVR or the compact loader only | 1: Close To |
| c | Early pair, ordinary loader | The early pair is accepted with the compact loader only | 3: Giga Wing E (T7008D-50), J (T1208M), U (T1209N) |
| d | PVR pair, compact loader, firmware check | The firmware check is accepted beside a pair alone | 1: Toy Racer |
| e | Ordinary pair, ordinary loader; one unused halfword of the loader is `0xffff`, not 0 | The loader's shape wants 0 there | 1: F1 World Grand Prix for Dreamcast (disc 431) |
| f | PVR pair, PVR loader; one data word of the loader's own table reads like a load of a firmware address | The census counts it as a load in the wrong place | 1: Boku Doraemon |

Eight of the 14 have four or more CD audio tracks (Boku no Tennis Jinsei,
Monaco Grand Prix, Seimataisen, the three Giga Wings, Toy Racer, F1 World
Grand Prix); three have one to three (Kanon, Motto Pro Yakyuu, Close To);
three have one short track (the two Gundams, Boku Doraemon).

Each of the 14 passes by exactly one rule: with that rule on alone it
gives the record it gives with all six on at once, and no other rule on
alone resolves it (`single-rule.txt`).

### The 12 the scanner holds back

In each, one or two halfwords somewhere in the program look like a branch
into a window. Every one of them is half of a 4-byte data word that a
nearby instruction loads as a literal: data, not code
(`scanner-sources.txt`, one line per source).

- **The exit check itself passes today**, and the scan then refuses a
  window of the controller, start-up or release hook: Donald Duck Goin'
  Quackers, Record of Lodoss War, Tantei Shinshi Dash, Yamazaki, Unreal
  Tournament. Unreal Tournament is also a launcher with a loader of its
  own.
- **An exit window is refused:** L.O.L, POD 2, Rayblade Trial, Shin
  Honkaku Hanafuda.
- **A rule's shape, and then a hook window refused:** Giga Wing J
  (6107358; rule c), Yume no Tsubasa (rule b), Sega GT PAL (ordinary pair
  with the compact loader, an arrangement round 1 has no rule for).

A proof that such a word is data (a load reads it, and nothing can run
into it) would take these discs in a later round. It is its own design:
the scanner is shared by every hook the readers install.

### The 6 launcher and browser discs

Dreamkey 2 C, Dreamkey 3.1 Portugal, DreamOn 5, DreamOn HW2, Dreamcast
Generator, Official Sega Dreamcast Magazine January 2000. They call the
firmware from code of their own and start other programs. The sweep of 4
December showed three discs of this kind failing with CD music On and
Off alike. Recommended: leave them out (decision 3).

### The 7 games with exit code of their own

- **Aero Dancing I and its sequel disc:** an ordinary pair with the
  compact loader, and three more loads of firmware addresses in the game's
  own code.
- **MagForce Racing E and U, Draconus, Dragons Blood:** a restart routine
  of their own. The corpus has 25 programs with one (B 4, D 1, E 12, F 8)
  and today's witness for family 6 takes none of them: their stack and
  start values differ from the one build it knows. MagForce U and Draconus
  also trip a hook window.
- **F1 World Grand Prix for Dreamcast (disc 432):** needs two things at
  once, rule e's halfword and a data word before the pair that reads like
  a firmware load. Round 1 refuses anything that needs two.

## The whole launch check, on the host

The exit check is one step of K-UI's launch check. To know what round 1
really offers, the prototype ran the whole record path of the production
code: discovery of every role, the record's own schema, encoding,
decoding, the replay the reader's stage does, and K-UI's two pool rules
for the reader's 284 KiB lease (`full-path.txt`, `full-path.json`).

| Measured on all 426 programs | Result |
|---|---|
| Prototype with no rule on, against the production code | Same answer and same record digest for all 426 |
| Programs that give a record today | 122 (A 82, C 35, F 5): group A's 82 are all among them |
| The same 122 with the six rules on | 122 unchanged records |
| Newly resolved with the six rules | 14, all in group B |
| Their records replay as the reader's stage replays them | 14 of 14, and without any rule code. None of the 14 has the start-up form for which the stage runs the exit check again (the design in short) |
| K-UI's pool rules on the 14 | 13 pass; Motto Pro Yakyuu's pool is 512 KiB, too small for the lease |

So round 1 offers the CD music reader to **13 discs**. The fourteenth,
Motto Pro Yakyuu, passes the exit check and is refused by the pool rule:
on screen it shows the sentence it shows today, and only the Diagnostics
log changes (console tests). With rule c held to the stricter standard
(decision 2) it is 12 resolved and 11 offered.

Outside group B three more programs have a round-1 shape (Heisei
Mahjong-sou in D by rule b; Fire Prowrestling D by rule b and Alienfront
Online by rule a in E). They fail other gates first, so nothing changes
for them now.

## Round 1's spec

Round 1 is a new K-UI and a new CD music reader, delivered together. This
section is its written spec for the exit check. The round's other two
items are at the end of the section.

### The design in short

K-UI runs today's check first, unchanged. Only if its exit check fails,
and only if the selected module says it accepts the new record forms,
K-UI runs the exit check once more with the six rules allowed. A result
must have come through exactly one rule. It gets a record of its own
form: a new exit family per rule (12 to 17) and a new record kind (6).

The reader gets no rule code: its stage replays K-UI's record as it does
today, word against word, and its installer already works from the
record's entry count and window sizes. One case is shut out for that
reason. For a program whose controller start-up is the *deferred* form
(`kui_vmu_native_deferred_maple_startup`) the stage's replay does not
compare words: it runs the exit check again, with today's rules, and
would stop the launch after the bootstrap. K-UI therefore refuses a
second-pass result for such a program. None of the 14 is one; two
programs of group A are, and they pass the first pass.

An older reader does not know kind 6 and is never handed one, because
K-UI asks the module first. An older K-UI never runs the rules. Every
other module built from the new source stays byte for byte as it is.

### The six rules, exactly

In the terms of `src/core/vmu_native_exit.c`. The measured behaviour is
the prototype's (`make_proto.py` and `proto_full.c` in the evidence
folder); the production code is written fresh and must reproduce
`full-path.json` (its `rules` or its `rules_closure`, as decision 2
falls) and `single-rule.txt`. The prototype is wider than this spec in
three places and the tables hold for the spec all the same; the evidence
README lists them. Rule bit = `1 << (family - 12)`.

Common to all six:

- They apply in the second pass only. The first pass is today's function
  with not one condition changed.
- The second pass is an entry point of its own, in K-UI's build only
  (below). Today's six-argument function and every caller of it stay as
  they are: the record builder's call for reviewed programs without an
  SDK allocator, the replay, the program-extent step, the stage, the
  physical-disc VMU launcher and the host tools all keep today's rules.
- A second-pass result that used no rule, or would need two, is refused.
- Everything a rule does not name stays as today: one pair only, at most
  one loader, the census, the scan of every exit window together with
  the caller's hook windows.
- A rule is never changed under its number once a K-UI with it has been
  delivered. A stored record does not name the K-UI that made it (K-UI's
  check, item 5), and the replay checks a record's shape, not the rule's
  conditions on the whole program. A changed rule takes the next free
  family number and bit, and K-UI drops the old bit.

**Rule a, family 12: PVR pair alone.** In the flow for the ordinary and
PVR pairs: a PVR pair is found, no loader and no loader prologue, and
`firmware_exit_extra` finds no firmware check (a negative answer refuses,
as today). Take the pair-alone branch that today is open to the ordinary
pair only. Then as family 4: `consumers()` with the PVR pair's shape and
no loader. `terminal_dispatch()` must find nothing: a hit refuses, there
is no family-5 form of the PVR pair. Windows: the pair's two entries, 12
bytes each. Record: 2 entries (pair, pair + 54), no third or fourth
entry, no thunk.

**Rule b, family 13: PVR pair, ordinary loader.** Same flow, PVR pair. At
a loader prologue, where today only the PVR loader's shape is tried
beside a PVR pair, the ordinary loader's shape is tried as well. Exactly
one loader in the program, and it is the ordinary one with its unused
halfword 0. Then as family 1 with the PVR pair's shape in the census. No
restart routine is added (that is family 6's, for the PVR loader).
Windows: pair, pair + 54, loader. Record: 3 entries, thunk at loader +
106.

**Rule c, family 14: early pair, ordinary loader.** In the early pair's
flow, where today only the compact loader counts as a loader and a loader
prologue without one refuses: the ordinary loader's shape is tried at the
prologue and counts as the loader, with its unused halfword 0. Its
seventh call must reach the pair's first routine, as it must in families
1 and 2 (the prototype hands `exec_loader` the pair's first entry). At
most one loader of any kind. No firmware check beside it.
`early_consumers` expects the loader's load of the boot entry at loader
+ 108 (the compact loader's is at + 78).
Windows: pair (8 bytes), pair + 8 (12), loader (12). Record: 3 entries,
thunk at loader + 106, first window 8 bytes. How strictly the loader's
body is held is decision 2: as family 1 holds the same loader today (the
scan of its entry window and the census), or with family 8's closure of
the whole body as well.

**Rule d, family 15: PVR pair, compact loader, firmware check.** Same
flow as a, PVR pair, exactly one loader and it is the compact one. Only
then `firmware_exit_extra` is asked as well, and is told where the loader
loads the boot entry (loader + 78), so that it expects two loads of the
boot entry, the pair's and the loader's, beside its three loads of the
vector. It finds the firmware check: `firmware_exit_no_crt` must hold,
the check becomes the fourth entry, and its census stands in place of
`consumers()`, as for family 9 today. It finds none, or answers
negative: refused. Beside a compact loader no other rule applies, and
the plain arrangement is family 3's and belongs to the first pass. The
question must not be asked beside another loader: beside Boku Doraemon's
PVR loader it answers negative, and a refusal there would take rule f's
disc. Measured on the 426 programs (`rule-d-question.txt`): refusing on
a negative answer beside the compact loader changes none. Windows: pair,
pair + 54, loader, firmware check. Record: 4 entries, thunk at loader +
76.

**Rule e, family 16: the loader's unused halfword.** Same flow, ordinary
pair, ordinary loader whose shape matches in every word but the halfword
at loader + 114, which is `0xffff`. That halfword stands between the
thunk's last instruction (the delay slot of its unconditional branch, at
+ 112) and the loader's table of literals at + 116. It is never run and
never read; linkers fill such gaps with 0 or `0xffff`, and the check
already accepts either after the ordinary and the early pair (the PVR
pair's is held to 0). All else as family 1. Record: 3 entries (pair,
pair + 48, loader), thunk at loader + 106.

**Rule f, family 17: one data word of the PVR loader's own table.** Same
flow, PVR pair, PVR loader, exactly one loader. First the loader's whole
body (168 bytes) must be closed: no branch from outside into it, no
pointer word to its inside, no load from outside that reads from it; its
start and its thunk (+ 112) are the only ways in. This is the closure
family 8 applies to the compact loader. Then a census hit whose own
position lies inside the loader's table of literals (loader + 124 to +
168) is a data word and is skipped. Exactly one such hit: none means the
plain arrangement (family 2, first pass); two or more refuse. A restart
routine in the same program refuses. Record: 3 entries (pair, pair + 54,
loader), thunk at loader + 112.

Not in round 1, though the prototype's wider mask measured them: an
ordinary pair with the compact loader (no disc of group B passes with it;
Sega GT PAL, and four discs of groups D and E, have the shape), and a PVR
loader beside the early pair.

### The record

In `include/kui/vmu_native_exit.h` and
`src/core/vmu_native_resolution_cache.c`. The prototype's text is
`make_proto2.py`.

- **Six family numbers**, 12 to 17, one per rule: `PVR_PAIR_ONLY`,
  `PVR_PAIR_LOADER`, `EARLY_LOADER`, `PVR_COMPACT_FIRMWARE`,
  `FAMILY_FILL`, `PVR_CLEAR_POOL`.
- **Six rows** in `kui_vmu_native_exit_shape_valid`, each stricter than
  today's rows: beside the entry count and the unused words they fix the
  distance between the pair's two entries (54, 48, or 8 for the early
  pair) and between the loader and its thunk (106, 112 or 76), and each
  wants a first entry that is not zero. Four new relation flags in the
  row's spare bits do this.

  | Family | Entries | Must be zero | Pair distance | Thunk |
  |---:|---:|---|---:|---:|
  | 12 | 2 | third, fourth, thunk | 54 | none |
  | 13 | 3 | fourth | 54 | loader + 106 |
  | 14 | 3 | fourth | 8 | loader + 106 |
  | 15 | 4 | none | 54 | loader + 76 |
  | 16 | 3 | fourth | 48 | loader + 106 |
  | 17 | 3 | fourth | 54 | loader + 112 |

- **`kui_vmu_native_exit_window`** gives 8 for the first entry of family
  14, as for the other early-pair families.
- **Record kind 6**: "exit family 12 or higher". The kind is derived from
  the record's content, so it needs no field: the kind function tests the
  family first, and `decode()` accepts 6 beside the five kinds it knows.
- **The detector epoch stays 8.** Records of families 1 to 11 come from
  the unchanged first pass and mean what they mean today. A new epoch
  would make every other module miss every record K-UI hands it.
- An older stage or worker refuses such a record three times over: the
  unknown kind, the unknown family in the shape check, and the worker's
  own shape check of its configuration. It is not meant to see one (next
  part).

### K-UI's check

In `src/apps/games_native_cache.inc` (`native_cache_prepare_repeat`) and
the headers it uses.

1. **What the module accepts.** A new 16-byte record in the module's
   entry area: `"KUIXRL01"`, version 1, and a word with one bit per
   accepted family (bit 0 for family 12 up to bit 5 for family 17).
   K-UI reads it at payload offset `0x150`. Another version is no
   record. Bits K-UI does not know are ignored. The offset is the slot
   of a record that only the Windows CE Armada module carries
   (`"KUIAVM01"`), and a regular-game reader cannot be one. The entry
   source puts the new record into that slot's existing section, with a
   build error if both are asked for, so the linker script every module
   shares (`src/loader/retail_entry.ld`) keeps its rules. The existing
   record at `0x1f0` is left alone on purpose: K-UI compares all 16 of
   its bytes, so one more flag there would make today's K-UI refuse some
   games on the new reader.
2. **Two passes.** Where the check today builds the record on a miss, it
   calls a new entry point of the record builder with the rule bits: the
   module's bits and K-UI's own, and none unless the module is the
   combined reader. With no bit it is today's call. Inside, the exit
   check of a program with an SDK allocator (the three-window call in
   `discover()`) runs today's function first, and the second pass only
   where that fails. Nothing else is run twice or changed: the
   program-extent step before it keeps today's rules (three programs of
   the corpus fail there, 4 Wheel Thunder E and U and Memories Off 2nd
   Making Disc; none is in group B), and so does the path for reviewed
   programs without an SDK allocator. The rule argument exists in K-UI's
   build only, carried the way `GUI_DIGEST_ARG` carries the digest
   argument through the same functions today.
3. **The deferred start-up.** A second-pass result is refused where
   `kui_vmu_native_deferred_maple_startup` holds for the program (the
   design in short).
4. **Admission.** `kui_native_reader_admits_sdk_proof` refuses a record
   of family 12 or higher unless the module is the combined reader and
   publishes that family's bit and K-UI knows the rule. The clause
   stands before the function's early return for ordinary records, which
   accepts for every module. Fresh records and the repeat-launch store
   both pass through it.
5. **Where a record of family 12 or higher is kept.**
   - *The repeat-launch store* (`0:/KUI/GMCACHE`; written after the
     first launch K-UI admitted, read before the next): as for every
     program. Its key holds the program's hash and the reader file's
     build, size and checksum, and nothing of K-UI. So a stored record
     is replayed and passes admission (item 4) on every launch, and a
     rule is never changed under its number. A K-UI from before round 1
     does not know kind 6: it misses and refuses as today.
   - *The saved-proof file and its alias* (`KUI/VMU/native-cache`; two
     writers, `native_cache_prepare_repeat` and
     `native_cache_alias_publish`): never. Both are used with Virtual
     VMU On only, where the CD music reader is not offered; a condition
     on the family keeps it so in both.
6. **Other builders get no rule.** The physical-disc VMU launcher
   (`src/apps/disc_vmu_launcher.c`) builds a record with no admission
   call, and the Smash Pack route (`src/apps/games_native_owner_cache.inc`)
   reads a saved one. Both keep today's call.
7. **Everything after is today's:** the pool rules and their sentences,
   the seed, the launch. With CD music Off these discs stay where they
   are today, because only the CD music reader publishes the record.
8. **Two log lines**, beside the lines the check writes today:
   "Native reader: exit rule family N" where a record of family 12 or
   higher passes admission, fresh or stored, before the pool rules; and
   "Native reader: exit rule family N is not accepted" where admission
   refuses one. They tie a console note to a rule, also for a disc that
   the pool rule then refuses.

To withdraw a rule after a console result, K-UI drops its bit: fresh and
stored records of that family are then refused, with no new reader.

### The reader

Module `KUI/apps/games/retail-native-cdda.kui`, Test 104's switches and
one new one.

- The six rows, the window function and kind 6, so that its stage
  replays K-UI's record and its worker accepts the configuration.
- The 16-byte record with all six bits.
- Nothing else, and no rule code. The stage links the exit check
  (`src/core/vmu_native_exit.c`) for its own discovery, and that object
  must come out as today's. The stage's own discovery, used when K-UI
  handed it no record, keeps today's rules: it stops with its report as
  today. The installer is not changed: it arms `count` entries with the
  window function's sizes, and it already places a hook on a
  halfword-aligned second entry (families 2, 3 and three programs of
  family 9 have a PVR pair today). The fourth entry of family 15 is
  armed with the others; the early arming of a fourth entry stays
  family 6's alone.
- The switch must reach the stage's, the worker's and the entry's
  compile flags. It is off in the recipe's comparison sub-builds: they
  are started without the command line's variables, so a switch that is
  off by default is off there.
- Room: the rows and the window function are a few dozen bytes in the
  stage and in the worker. The worker has 1,600 bytes free after Test
  104 (1,504 if the EDC round's report row goes in first); the low
  readers do not include this code.

### Two build conditions, and every other module unchanged

- **The record forms** (the rows, the window, kind 6, the entry record):
  one switch, off by default. On in K-UI's build, for every object of
  it, and in the CD music reader's recipe.
- **The rule code** (the second pass, the builder's new entry point,
  K-UI's use of them): a K-UI-only condition, set in K-UI's own recipe
  (`Makefile.dc`) the way `KUI_GUI_DIGEST_REUSE` is set there today for
  the record builder's objects, and on in host tests. It is never set in
  a reader's recipe, and it needs the first.

With both off the preprocessed source is today's, so every other module
rebuilt from the new source must come out byte for byte. The K-UI
delivery rule asks for that comparison by hand (`docs/gui-lines.md`,
rule 1: rebuild each line's delivered modules from the merge and compare
their bytes); `tools/check_gui_lines.py` itself checks only that the
build holds every line's commits. The modules to compare are each line's
delivered ones in `docs/gui-lines.json`; K-UI's bound inputs keep their
recorded hashes. With the forms on and the rule code off, the exit
check's object in the reader's stage is today's, function for function.

### Commits

Source commits, in this order, each with its host tests; documentation
commits apart.

1. Groundwork with no rule: the two conditions, the rows, the window,
   kind 6, the entry record with no bit set, K-UI's reading of it, the
   builder's new entry point with no rule in it, admission's clause, the
   deferred start-up's refusal, the two conditions on where a record is
   kept, the two log lines. Nothing changes for any program.
2. to 7. One rule each, a to f: its code, its bit in K-UI and in the
   reader, its authored fixtures.
8. The US Toy Commander's route (its own commit, K-UI only; plan, "What
   stands in the way", row "The US Toy Commander still takes its old
   adapter").
9. The K-UI's line "music plays with MANATEE or NAMIHEI drivers only"
   (`src/apps/games_retail.c`), out of date since Test 93.

Whether the six rules go out in one delivery is decision 1.

### Host checks

- **Authored fixtures and mutations** for each rule in the exit check's
  tests (`tests/test_vmu_native_exit.c`, `test_vmu_native_exit_shape.c`,
  `test_vmu_native_early_compact.c`, `test_vmu_native_firmware_exit.c`,
  `test_vmu_native_resolution_cache.c`): the rule's shape passes; each
  condition it names, broken alone, refuses; two rules' shapes in one
  image refuse; a record of each new family with one field wrong fails
  the shape check; the first pass is called with no rule; a second-pass
  result for a program with the deferred start-up is refused; rule d's
  question is not asked beside a PVR or an ordinary loader.
- **The existing tests in both states.** They hold today's table
  (`tests/test_vmu_native_exit_shape.c` takes family 12 for an invalid
  one). With the forms off they pass unchanged; with the forms on, in
  their extended form.
- **The owner's programs**, all 426, read in place: the production build
  gives `full-path.json` again. Same 122 records with the same digests;
  the same 14 new ones with the same families, entries and digests; no
  other program resolved; each of the 14 under its one bit alone
  (`single-rule.txt`). This is the original-backed check; the input
  inventory with full hashes is `docs/evidence/cd-audio-corpus-2026-11-20`.
- **K-UI's launch check on the host** (`tests/test_games_native_cache.c`):
  a module without the record gets today's answer for a rule-only
  program; with it, READY, a filled seed and the repeat-launch record
  handed back for publishing; that record read back, replayed and
  admitted; the same record with K-UI's bit dropped, or with a module
  that lacks the bit, refused with its log line; a rule-admitted program
  that the pool rule refuses still logs its family; no file under
  `KUI/VMU/native-cache` in any of these.
- **The reader's stage and worker take each new family.** The stage's
  replay and the worker's shape check, built for the host with the
  reader's flags (forms on, rule code off), accept an authored record of
  each family 12 to 17 and refuse each with one field wrong. In the
  built module the table of 17 rows is found in the stage and in the
  worker.
- **Other modules byte for byte** from the merged source, per line of
  `docs/gui-lines.json` (the comparison by hand, above), and
  `python3 tools/check_gui_lines.py`.
- **The packaged reader through K-UI's production admission path**, and
  the linked checks of a reader round as in Test 104's record: room,
  `make test-game-vga`, the VGA handoff in the module K-UI selects.
- **Both conditions off at Test 104's label:** Test 104's delivered file.

### Console tests

Virtual VMU Off, Background loading New (X), CD music On, cold boot from
the copied files, K-UI's Diagnostics first line confirmed first.

| What | Discs | Looks for |
|---|---|---|
| The reader is the baseline still | POD SpeedZone, PAL Toy Commander and one ordinary game, where the build comparisons show the music's paths unchanged (the owner's and my agreement of 5 December); otherwise Test 104's seven | As Test 104 |
| Rule a | Monaco Grand Prix 2 On-line, Seimataisen, Boku no Tennis Jinsei (music); Kanon; Gundam Battle Online or its Trial | Offered, starts, music where the game plays it, report saved |
| Rule a, the pool rule | Motto Pro Yakyuu Team wo Tsukurou | Refused before launch with the sentence it shows today (by the code "Only standalone New can take this game, but it has no CD music.", as Toy Racer showed in Test 102). New is the Diagnostics log: "exit rule family 12" and "SDK pool 512 KiB cannot spare the 284 KiB lease", where today it says "SDK not recognized" |
| Rule b | Close To | As rule a |
| Rule c | Giga Wing, each region the owner has | As rule a |
| Rule d | Toy Racer | Offered and starts; music expected with drop-outs |
| Rule e | F1 World Grand Prix for Dreamcast (disc 431) | As rule a |
| Rule f | Boku Doraemon | Offered and starts (one short audio track) |
| The exits, once per rule | One disc of each rule | The game's soft reset (A+B+X+Y+Start) ends in the reader's page, not in a restart or a black screen |

A disc the owner does not have is simply left out: each rule is judged
by its own discs.

| If the console shows | It means | Then |
|---|---|---|
| Every disc of a rule starts, plays and stops in the reader's page | The rule holds | It stays |
| A disc of the 14 is refused before launch | The sentence on screen is the same for every cause (it is chosen first, wherever the SDK's SCI family is found), so the Diagnostics log decides. "SDK not recognized": no rule admitted this program; the owner's copy differs from the corpus copy, or the K-UI or the reader is not the one delivered. "exit rule family N is not accepted": K-UI and reader are not the pair delivered. "exit rule family N" and a pool line: the pool rule, as for Motto | The program's size and hash against the corpus record; K-UI's first Diagnostics line; the reader's build in the log |
| A disc starts and stops after the bootstrap with the stage's report | K-UI's check gave no answer (the program could not be read, or the launch is one its check does not cover), or the stage did not take K-UI's record; the stage's own discovery keeps today's rules and refused | The Diagnostics log of that launch; a diagnosis (strongest model, max) |
| A soft reset restarts the console or leaves a black screen | An exit the rule did not account for | That rule's bit is dropped in K-UI; a diagnosis (strongest model, max) |
| A regression game differs from Test 104 | The new reader, not a rule: the rules never run for those games | Compare builds; the stage and worker differ only in the rows |

## Can the reader do without the exit hooks?

Read in the low reader and the worker
(`src/loader/vmu_native_background_resident.c`,
`src/loader/retail_resident.c`, `src/loader/vmu_native_passive.c`).

**What a game's exit does without hooks.** It reaches the firmware's
menu call, which the low reader catches already: it shows RETURN, waits
and restarts the console. The worker's stop is not run, so the music is
not silenced first and no report page comes.

**What a second program does without hooks.** Nothing stops the load.
The new program's start-up takes the memory the worker runs from. Quake
III Arena showed this on the console (Test 89): a restart.

**What it would take to make that safe:**

- A rule in the low reader that knows a read aimed at the program's own
  start, or below it, for what it is: another program coming in. Reads
  into the program's working memory must stay allowed.
- The low reader's menu return made to reach the worker's stop.
- A record form without exits, in K-UI and the reader.
- Room: the low readers have 24 and 12 bytes free.
- A program that replaces itself from memory, without a disc read, is
  seen by neither way.

**What it would give in group B:** 23 discs, 9 more than round 1's 14:
the four whose exit window the scanner refuses, the two Aero Dancings,
MagForce Racing E, Dragons Blood and F1 World Grand Prix (disc 432). Ten
discs trip a hook window, and the controller, start-up and release hooks
are needed either way. The six launcher discs stay out.

**Answer.** Not for round 1. It trades the reader's clean stop for nine
discs and needs room that is not there. It belongs with the larger
design (the roadmap's step 6), which needs an answer for exits anyway:
119 of the 305 programs of groups C to F fail the exit check too (C 12,
D 17, E 53, F 37). The rule for
reads aimed at the program's own start is worth having in any case, for
discs such as Unreal Tournament and Quake III whose own loader passes
the exit check.

## AUDIO64: which programs share a port picker

A first look, as the plan asked. Method: the SDK's AUDIO64 library names
its functions in its error texts, so each function can be found in a
program without symbols; then who calls the library's port picker, and
who opens ports directly, is counted from outside and inside the
library's code (`am_census.py`, `am_classes.py`; one row per program in
`audio64.txt`).

**The shared picker is the library's own.** It hands out the lowest free
port from a table inside the library; the port's number is the channel.
It was read in two builds of the library (in Toy Commander PAL and in
Spec Ops Omega Squad) with the same logic and table layout, and it occurs
in 12 compiled shapes across 118 programs. A game that lets it pick
reaches ports 62 and 63, the two the music needs, only when the lower
ports it may use are all taken.

| Who picks the ports | All | A | B | C | D | E | F |
|---|---:|---:|---:|---:|---:|---:|---:|
| The library's picker only | 53 | 3 | 2 | 8 | 1 | 38 | 1 |
| The library's picker, and ports opened by the game's own code | 22 | 9 | 0 | 5 | 0 | 8 | 0 |
| The game's own code; the picker is linked but not called | 23 | 8 | 1 | 1 | 0 | 13 | 0 |
| The game's own code; no picker linked | 25 | 0 | 2 | 2 | 1 | 15 | 5 |
| The picker is linked; no caller found | 20 | 1 | 0 | 5 | 3 | 11 | 0 |
| No picker, no open found | 11 | 0 | 0 | 3 | 0 | 8 | 0 |
| No library texts in the startup program | 19 | 4 | 3 | 1 | 5 | 6 | 0 |
| All | 173 | 25 | 8 | 25 | 10 | 99 | 6 |

What follows:

- **75 programs let the library pick** (the first two rows). If console
  runs show their music losing its ports, one rule can serve them all:
  mark ports 62 and 63 taken in the library's own table, found through
  the picker's own code. No such run exists yet; group A's three
  library-only programs are Arabian Nights, one NFL Blitz 2000 and Spec
  Ops Omega Squad.
- **48 programs open ports from their own code** (rows three and four).
  Each needs its own reading where its music drops out, as Toy Commander
  had ([port study](cdda-toy-commander-port-study.md)).
- **Toy Ranger J carries Toy Commander's allocator**, the same code at
  other addresses. It is a third program for the rule the reader already
  has: its addresses and a witness, a module-only round.
- **Toy Racer has a later version of that engine.** Its start-up sets
  the range its sounds may use to all 64 ports. A rule for it needs its
  own short reading.
- **50 programs are not classed** (rows five to seven): no caller found
  by this method, or the startup program holds no library texts (the
  sound code may sit in a second program on the disc).

## Decisions for the owner

Each with my recommendation; none blocks the EDC study.

1. **Round 1 as one delivery with the six rules as six commits, each
   judged by its own discs (recommended), or one rule a delivery.** The
   discs each rule admits are disjoint, the record names the rule, the
   rules run only where today's check has already refused, and a rule is
   withdrawn in K-UI alone. One delivery is one console sitting instead
   of six. This follows the owner's decision of 4 December for round 1's
   two other items.
2. **Rule c held as family 1 holds the same loader today (recommended:
   three Giga Wings), or with the whole-body closure as well (Giga Wing E
   only).** The closure refuses the J and U discs over seven halfwords
   that are data words read by a nearby load, the scanner's false alarm
   again. With the later data-word proof the closure would pass them too.
3. **The six launcher and browser discs left out (recommended).**
4. **Toy Racer's port rule and Toy Ranger's addresses as later module
   rounds, each with its own reading (recommended).** Until then Toy
   Racer is offered and plays with drop-outs.

## What comes after round 1 for these discs

- **The data-word proof for the scanner:** up to 11 more discs of group B
  with no new exit rule (the 12, less Sega GT PAL), and Giga Wing J and U
  under the stricter standard. Its own study: the scanner guards every
  hook. Studied in [cdda-data-word-proof.md](cdda-data-word-proof.md):
  10 of the 12 would be offered (11 with a `mova` read counted), and the
  two Sakatsuku discs of group C; Giga Wing J and U are not cleared by it.
- **An ordinary pair with the compact loader** as a seventh rule: Sega GT
  PAL with the proof above, and four discs of groups D and E once their
  other gates open (Cyber Troopers Virtual-On, Guilty Gear X, Surf Rocket
  Racers E and U).
- **The restart routines** (25 programs, 4 in group B): their own
  reading.

## Not established

- Anything on the console. No rule has run on a Dreamcast.
- That the owner's discs of the 14 are the corpus copies. A different
  pressing can have another program.
- The sentence each of the 14 shows where it is refused. By the code it
  is the standalone sentence wherever the SDK's SCI family is found
  once; the corpus table has that family for all 39 of group B, and one
  console launch (Toy Racer, Test 102) showed it.
- How long the second pass takes on the console. It is one more exit
  check, on programs that are refused today.
- Whether any of the 14 starts a second program in normal play, and what
  the game then shows. The loader is hooked where there is one (rules b,
  c, d, e, f); rule a's seven have none in their startup program.
- Whether the six short-of-proof arrangements are safe beyond what the
  check proves: the check proves shapes, the census and the windows, as
  it does for today's families.
- The 50 AUDIO64 programs the census could not class, and how many ports
  a game that uses the library's picker holds at once.
- Toy Racer's port use beyond its start-up range; what a rule for it has
  to change.
- Whether the entry record's slot at `0x150` suits every checker of
  packaged modules. If one objects, another free slot serves; the slot is
  this spec's choice, not a requirement.
- The data-word proof's design, and how many of the 12 it takes.

## The independent read

One fresh reader checked this spec against the code and the tables after
it was written. It found no wrong count. Each finding was checked in the
code again before it was taken; they changed the spec in these places:

- The stage runs the exit check again for a program with the deferred
  start-up, so K-UI refuses a second-pass result there.
- The sentence on screen is the same for every cause of a refusal:
  Motto's console row and the diagnosis table now go by the Diagnostics
  log, and its lines are specified.
- "One switch" could not be on in the reader and keep the reader free of
  rule code: two build conditions, and the second pass as an entry point
  of its own.
- The repeat-launch store keeps rule records; the saved-proof file has a
  second writer; two other builders must never get a rule; admission's
  clause must stand before an early return.
- Rule d's question is asked beside the compact loader only (measured
  afterwards, `rule-d-question.txt`); rule c names the call the loader
  must make; rule e's remark on the pairs was too wide; three programs
  fail at the extent step.
- That each of the 14 gives the same record under its one rule alone had
  no table: `single-rule.txt`.

## Effort for the next steps

| Step | Effort |
|---|---|
| Round 1's source from this spec (commits 1 to 9, host checks) | High |
| Its build comparisons, packaging and record | Medium |
| Reading its console result | Strongest model, max, only if a rule fails; otherwise medium |
| The data-word proof's study | Strongest model, max |
| Toy Racer's port reading | Strongest model, max |

Ultracode off for each.

## Evidence

`docs/evidence/cdda-b2-study-2026-12-05` (its README lists every file
and how to run it again). Tables: `group-b.txt`, `full-path.txt`,
`full-path.json`, `single-rule.txt`, `rule-d-question.txt`,
`scanner-sources.txt`, `audio64.txt`, `audio64-classes.json`. They hold
titles, counts, offsets and digests.
No program bytes are in the repository; the programs were read in place
in the session's scratch folder, and the disassembly read for this study
stayed there.
