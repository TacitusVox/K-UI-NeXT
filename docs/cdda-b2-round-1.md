# CD music round 1: six exit rules, a new K-UI and reader

Status: **built and delivered 5 December 2026; run on the console the
same day** ([result](#on-the-console-5-december) below). K-UI and CD music reader, build `f178e0bc09d5`, one manual-copy
archive. Baseline and `CONTROL/`: Test 105's reader (`0b7ba38f8142`,
[record](cdda-background-test-105.md)) and K-UI `8e1161da2808`
([Test 91](cdda-background-test-91.md)). The spec is
[the B2 study](cdda-group-b-exit-study.md), "Round 1's spec"; this page
says what was built and measured and where it departs from the spec.
Evidence: `docs/evidence/cdda-b2-round-1/`.

The owner, 5 December 2026: "Build B2 round 1 then tell me what we have
left before CDDA is done".

## What changed

With CD music On and Background loading New (X), K-UI checks a game's
program before launch. One part is the *exit check*: where the game's
exits are, so the reader can stop cleanly there. Thirty-nine of the
owner's 426 CD audio programs fail only that part (group B). The study
found six more arrangements of exit code, each built from pieces the
check already knows, that cover 14 of the 39.

- **K-UI** runs today's exit check first, unchanged. Only if it fails,
  and only if the selected reader publishes a 16-byte record
  (`KUIXRL01`, payload `0x150`), it runs the check once more with the
  rules that both it and the reader hold. A result must come through
  exactly one rule. It is a record of family 12 to 17, kind 6. A program
  with the deferred controller start-up gets no such result.
- **The CD music reader** gets no rule code. Its stage's record decoding
  and its worker's shape check take the six new families, and its entry
  publishes the record. Its report label stays `TEST 105`.
- **The US Toy Commander** (748,444 bytes, CRC32 `cdc493b3`), with
  Virtual VMU Off, now takes the CD music reader, as the PAL one does.
  With Virtual VMU On it keeps its adapter, which has a virtual VMU.
- **One Diagnostics line** now names AUDIO64 beside MANATEE and NAMIHEI.

| Commit | What |
|---|---|
| `54e34656` | Groundwork with no rule: the two build conditions, the rows, the window, kind 6, the entry record, K-UI's reading of it, the second pass with no rule in it, admission's clause, the deferred start-up's refusal, the two log lines |
| `cb13bcf7` | Rule a, family 12: the PVR pair alone |
| `6bfaef80` | Rule b, family 13: the PVR pair with an ordinary loader |
| `34f5d2c4` | Rule c, family 14: the early pair with an ordinary loader |
| `71756d50` | Rule d, family 15: the PVR pair, one compact loader, the firmware check |
| `5d4f451a` | Rule e, family 16: the ordinary pair, an ordinary loader with a filled tail |
| `37157824` | Rule f, family 17: the PVR pair and loader, one data word of the loader's own table |
| `a148f332` | The US Toy Commander's route (K-UI only) |
| `f7ebaa8e` | The driver line (text only) |
| `f178e0bc` | The distribution's record of reader sources, after the comparisons below. No source change |

The fourteen programs, each by exactly one rule:

| Rule | Programs |
|---|---|
| a | Boku no Tennis Jinsei, Seimataisen, Gundam Battle Online, its Trial, Kanon, Monaco Grand Prix Racing Simulation 2 (PAL), Motto Pro Yakyuu Team wo Tsukurou (then refused by the pool rule: 512 KiB cannot spare the 284 KiB lease) |
| b | Close To |
| c | Giga Wing, PAL, Japanese and US |
| d | Toy Racer (PAL) |
| e | F1 World Grand Prix for Dreamcast (Japanese, T3001M) |
| f | Boku Doraemon |

## Delivered

`KUI-CD-Music-Round-1-05DEC2026-0948-CST-f178e0b.zip` (SHA-256 `c1b9168d1ff1dfd0dbd2b208efb0a48d82306a1371716af2d4391127b2018fe1`), manual copy. No updater package,
activation record, bank or user data.

| File | Build | Bytes | Payload CRC32 | SHA-256 |
|---|---|---:|---|---|
| `KUI/boot.kui`, `KUI/runtime.kui` (the same file) | `f178e0bc09d5` | 3,847,860 | `ADDF6248` | `df546ca8...9194` |
| `KUI/apps/games/retail-native-cdda.kui` | `f178e0bc09d5` | 353,464 | `ABE8FA2E` | `1c64649e...1794` |
| `KUI/SURVEY/STREAM.TXT` (blank report file, 100 slots) | ID `53D8118E04A469AC74D910B0BC1EA01E` | 154,112 | | `b5c2d7f6...4866` |
| `CONTROL/KUI/apps/games/retail-native-cdda.kui` (Test 105's bytes) | `0b7ba38f8142` | 353,260 | `078F71A7` | `2729962b...f677` |
| `CONTROL/KUI/boot.kui`, `CONTROL/KUI/runtime.kui` (Test 91's K-UI, to go back) | `8e1161da2808` | 3,847,644 | `5A44A8E5` | `6c70b800...60fa` |

Full hashes and the retained files:
[inventory](evidence/cdda-b2-round-1/package-INVENTORY.json),
[README](evidence/cdda-b2-round-1/package-README.txt). The delivered
files are kept as `docs/evidence/cdda-b2-round-1/kui-runtime-f178e0bc09d5.kui`
and `retail-native-cdda-f178e0bc09d5.kui`; the next round's `CONTROL/` is
made from them.

## Measured on the computer

- **The owner's 426 programs, read in place**
  ([result](evidence/cdda-b2-round-1/corpus-426.txt)). The production
  build gives the study's result again: the same 122 records with the
  same digests under no rule, under each rule alone and under all six;
  the same 14 new programs with the same family, entries and digest,
  each under its one bit alone; every record replays; none has the
  deferred start-up; no program is resolved by one rule alone and not
  by all six. This is the original-backed check. The programs are not
  in the repository.
- **Host tests in three build states** (`make test-native-exit-rules`,
  [counts](evidence/cdda-b2-round-1/host-tests.txt)): neither condition
  (every other module's build), the record forms alone (the reader's
  stage and worker), and both (K-UI's launch check). Each rule's shape
  passes; each condition it names, broken alone, refuses; two rules'
  shapes in one image refuse; a record of each new family with one
  field wrong fails the shape check and the replay; today's fixtures
  get no result from the second pass under any of the 64 rule sets.
- **The reader**
  ([builds](evidence/cdda-b2-round-1/builds.txt)). With the new switch
  off at Test 105's label: Test 105's delivered file, byte for byte.
  With it on at one label: both low readers, the VMU profile, the small
  worker and the auxiliary are the same bytes; the worker's shape check
  and the stage's record decoding differ; the stage's exit-check object
  is the same object. The 17-row table is once in the worker and twice
  in the stage (its own and the embedded worker's); the entry's record
  is at payload `0x150`.

  | Place | Test 105 free | This round free |
  |---|---:|---:|
  | Auxiliary, main code | 348 | 348 |
  | Auxiliary, front page | 2,600 | 2,600 |
  | Worker | 1,504 | 1,408 |

- **Other modules, before the round and after it**
  ([list](evidence/cdda-b2-round-1/other-modules.txt)). All 24 Windows
  CE reader recipes, the installed New reader's recipe, Test 84's and
  the Standard physical reader: the same bytes. With neither condition
  set the touched shared sources give the same C tokens as before
  ([tokens](evidence/cdda-b2-round-1/tokens-conditions-off.txt)); the
  one header that differs does so in a part K-UI alone compiles.
- **The K-UI** ([checks](evidence/cdda-b2-round-1/kui-checks.txt)).
  `tools/check_gui_lines.py` passes (Main `31279870`, the Windows CE line
  `3f757bc2`, this line). Built from a clean worktree of the delivered
  commit (`source_dirty: false`); payload 3,847,796 bytes and memory
  8,215,556, which is 216 and 224 more than the installed K-UI and under
  the 4 MiB and 8 MiB limits. The Standard build manifest check passes
  (1,556 checks). Engine revision 3 by the updater's own rule; no
  updater source differs from the installed K-UI's. Against the
  installed K-UI's objects, 265 are identical and 5 differ: the three
  this round's sources build, and two that differ in the build label
  alone.
- **Linked, on the delivered reader.** The linked checks with both
  stack audits, VGA (`tools/check_native_test_vga.py` and `make
  test-game-vga`, 64 profiles), the package test, and K-UI's own launch
  path on FAT32 and exFAT card images (`make
  test-games-native-cdda-route`): 96 cases with the test's own module,
  94 with the packaged reader and 94 with Test 105's file (two cases
  need a module older than either). The installed K-UI
  `8e1161da2808` admits the new reader as well. Main has not moved
  (`31279870`).
- **One independent read** before packaging: nothing blocks
  ([read-out](evidence/cdda-b2-round-1/independent-read.txt)). Three
  low notes, none changed: the US Toy Commander's program is read
  twice; one path reads the cache folder without admission's clause,
  where no record of a new family can be; kind 6 stands in for kinds 4
  and 5. Its one doubt, whether the built worker gives Giga Wing's
  family the 8-byte window, was settled by disassembly: it does.

## Where this departs from the spec

- **The baseline is Test 105**, not Test 104: Test 105 was built,
  delivered and passed between the spec and this round. "Both
  conditions off" was compared at Test 105's label.
- **The distribution's record of reader sources**
  (`config/distribution.json`) had to be written again before the K-UI
  would build, in a commit of its own after the comparisons above. The
  spec does not name it. It is the K-UI's build commit, so K-UI and
  reader carry its label; the source is `f7ebaa8e`'s.
- **The US Toy Commander with Virtual VMU On** keeps its adapter. The
  spec says only that its route changes; the CD music reader has no
  virtual VMU, and its adapter has one. Its program is read twice on
  the new route, as any program of that size already is.
- **The rules' fixtures** are in a test file of their own
  (`tests/test_vmu_native_exit_rules.c`), beside the additions to the
  five files the spec names.
- **The archive carries the old K-UI** in `CONTROL/`, so going back
  needs no other archive.
- **Two checks in the packaging script were wrong and were corrected**
  before the archive was made: the engine check now uses the updater's
  own rule (the marker's name also stands in the code that looks for
  it), and the reader's label is checked by its build line (the number
  105 is written at run time).
- **The README asks for no launch list and no times**: three things
  only, named at its top (the report file, one line a game, a photo of
  Diagnostics after a refusal).

## Not established

- Anything on a console. No rule has run there, and no record of a new
  family has reached a reader's stage or worker outside host tests.
- That each game's exits are all found. The rules were derived from
  these 14 programs' code; the soft reset is the console's check.
- Whether the 14 play their music. Toy Racer needs a port rule (music
  with drop-outs is expected). The others' sound drivers are in the
  corpus record, not heard.
- K-UI's time for the second pass on a first launch. It runs once more
  over the program; it was not timed on the host or the console.
- What 96 fewer bytes of worker room do. Test 105 took 96 as well and
  no rate moved.
- `tests/test_asm_audit.py` and the recipe's older test collection
  (`toy-wire-host-tests`) fail as in Test 105's record; not run here.

## Console test

Virtual VMU Off, Background loading New (X), CD music On, cold CD boot,
K-UI `f178e0bc09d5` confirmed on Diagnostics first. The discs and what each
outcome means are the [spec's tables](cdda-group-b-exit-study.md#console-tests);
the [README](evidence/cdda-b2-round-1/package-README.txt) carries them in
the owner's words. In short: the three known games once each; the US Toy
Commander once; each new game launched and its report saved; Motto Pro
Yakyuu refused, with a photo of Diagnostics; a soft reset once per rule.

Reading the result: medium effort if every rule's discs start, play and
leave by the report pages; the strongest model at max for a refusal, a
stop after the bootstrap or a failed soft reset. Ultracode off.

## On the console, 5 December

[Reading](evidence/cdda-b2-round-1/console-2026-12-05/reading.txt),
[the owner's notes](evidence/cdda-b2-round-1/console-2026-12-05/owner-notes.txt),
[reports](evidence/cdda-b2-round-1/console-2026-12-05/reports.txt).

- **The known games:** POD SpeedZone, PAL Toy Commander and ChuChu
  Rocket as before; no ring run dry. The owner: "maybe even smoother
  than before".
- **The US Toy Commander** plays on the reader (130 s of music, no ring
  run dry).
- **Rule d, Toy Racer:** plays; one ring run dry in 160 s. The game took
  neither of the music's channels in this session.
- **Rule b (Close To), rule f (Boku Doraemon):** start and run; neither
  asked for CD music in its session.
- **Rule c, the three Giga Wings:** start and play. The PAL disc's
  picture sits low on the owner's NTSC set (top third black); whether
  that is so with CD music Off is not known.
- **Rule a:** Seimataisen and Gundam Battle Online run (no CD music asked
  for). Boku no Tennis Jinsei runs with no music: the game leaves no two
  stream ports free, the cause already listed for Bangai-O. **Kanon**
  ends on the reader's page with code `0x100`: the game reached one of
  its exits by itself, and the hook caught it. Why it leaves is not
  known. **Monaco Grand Prix** restarts with no report.
- **Rule e has not run.** The library has two F1 World Grand Prix discs
  under T3001M. The rule covers V2.002; the owner launched V1.011, one of
  the 25 still refused, and Diagnostics shows that refusal. The README
  did not say which disc.
- **Not reported:** the soft reset on any rule, and Motto Pro Yakyuu's
  refusal.

**Later the same day** (the owner's answers and two more report files):
rule e's disc (T3001M V2.002) starts and plays, 55 s of music with no
ring run dry. The soft reset on rules a, b, c, e and f ends on the
reader's page with code `0x100`: the exit was one the rule had found and
the reader caught it. That page has no restart in this test build; the
README was wrong to promise the report pages there. Kanon leaves right
at the start; Monaco restarts before the bootstrap screen. The PAL Giga
Wing's picture is the game's own 50/60 Hz choice. Motto Pro Yakyuu works
with CD music Off. [Handoff note](cdda-handoff-2026-12-05.md).

With CD music Off (Background loading New, the standalone New reader
`e5af01888606`): Kanon leaves right at the start there too (its "RET"
page, last read inside TITLE.PAK), so the exit rule is not the cause.
Monaco shows the bootstrap screen, then the picture distorts and stays
black. [Reading](evidence/cdda-b2-round-1/console-2026-12-05/reading.txt).

Open after this round: why Kanon leaves and Monaco restarts (a reading
of their two programs; the strongest model at max, ultracode off).
