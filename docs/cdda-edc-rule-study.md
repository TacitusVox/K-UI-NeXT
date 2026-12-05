# CD music reader: the rule after repeated EDC failures (study, and the round's written spec)

Status: **host study, 5 December 2026. Nothing built for a console,
nothing delivered.** Baseline: Test 104 (`1693ca28a8cd`) with K-UI
`8e1161da2808` ([record](cdda-background-test-104.md)). This is the EDC
rule of the [plan](cdda-coverage-plan.md) (1c, step 7), for the CD music
reader at `KUI/apps/games/retail-native-cdda.kui`. Every number here is a
reading of the computer's model of the reader, of scratch builds of a
prototype, or of console reports already in the repository; none is a new
console result. Evidence and tools:
`docs/evidence/cdda-edc-study-2026-12-05`.

The owner, 5 December 2026: "do the B2 study first. Upon conclusion of
that study, do the EDC study. Don't build either zip, just finish the
studies."

Labels: [code] read in the source, [model] counted on the computer's
model of the whole reader, [build] measured in scratch builds of the
prototype (none is a delivery), [console] counted in the owner's report
files kept under `docs/evidence`, [record] taken from an earlier record,
[inference] reasoned and not measured.

## The answer in short

Words used below. A **sector** of a raw image is 2,352 bytes: 2,048 of
game data, and around them an address, a checksum over the data (the
**EDC**) and parity. A **window** is this reader's read-ahead: when a
game's read begins where its last one ended, the reader starts receiving
the sectors behind it from the card in one stream, ahead of the game's
asking, and serves the game's next reads from what it has. The **plain
path** is the reader without a window: each read fetched when the game
asks for it. A sector's EDC is **stale** when it does not agree with the
sector's data although the data is right.

- **What goes wrong without the rule.** A window accepts a sector only if
  its EDC agrees. The plain path does not look at the EDC. On an image
  whose sectors carry no valid EDC, every read that follows another opens
  a window; the window fetches its first sector nine times, gives up, and
  the read is then done by the plain path. The game gets the right data
  either way. But each such read costs about seven times the card traffic
  and six of the game's calls where one would do [model]: 55 to 85 ms a
  read on the console by my estimate [inference], which is 7 to 11
  seconds for every megabyte a game loads in reads of four sectors.
- **It has never happened on the owner's console.** The 95 console
  reports of Tests 68 to 98 hold 3,621 windows; none was given up for an
  error [console]. The rule is a guard against images not yet met. Its
  first duty is to change nothing on the images that work.
- **The rule.** Three windows in a row, each given up at a sector that
  failed its check when the reader read it whole the slow, checked way,
  with no sector accepted between them: the disc is no source of windows
  until the game is launched anew. Every read then takes the plain path,
  which is the path a read takes today when it does not follow another.
- **What it is in code.** Six lines in one function that runs only when a
  window stumbles. The row of three is kept in a word the reader already
  has; "no more windows" clears a flag the reader already asks. 72 bytes
  of the auxiliary's 416 free; every other function of the auxiliary is
  the same instructions, and both low readers are the same bytes [build].
- **Measured on the model.** On an image with every EDC stale, 41 reads
  of four sectors: today 40 windows opened and given up, 2.6 million card
  bytes, 241 calls; with the rule 3 windows, 0.56 million, 56 calls. On a
  good image: the same counts with and without the rule, to the byte.
- **What it does not do.** It does not read such an image through a
  window: the game plays, without read-ahead. It does not act on a stale
  sector that lies among good ones: there the windows fail as today while
  the game's reads come up to it, 2 to 21 of them by the size of the
  reads [model], because each accepts good sectors before it fails. And
  it holds for the session: a stale stretch that three reads in a row
  start in ends the windows for the rest of that session, on the good
  part of the disc as well.
- **The round, when the owner asks for it:** two source commits (the
  rule; the test number and one report row), an optional third (a
  test-only build that forces the failure, for one launch), one
  module-only delivery against K-UI `8e1161da2808`, three games.
- **Five decisions are the owner's**, each with my recommendation
  ([below](#decisions-for-the-owner)): whether "for the session" is
  right; whether to add the one forced launch; and three later options.

## What the check is, and what the plans owe

The window receives its sectors in a stream in which bytes can be lost,
and it rebuilds lost bytes from the sector's parity. The EDC is how it
knows a sector arrived right, or was rebuilt right. The owner, 29
November: "Game data through the window is rebuilt only where the
sector's parity and EDC also agree", and "Only doing raw tracks for now.
I really want to perfect the raw tracks before we try tricks to get the
rest of the performance". The check stays as it is; this round does not
loosen it.

The plain path reads whole card blocks with the card's own checksum on
each (CRC16) and hands on the 2,048 data bytes. It does not look at a
sector's EDC. In the reader as this recipe builds it the EDC is checked
in two places only [code]: by the window (`toy_wire_ahead.inc:446`,
`:468`), and by the low reader's separate path for the verified title's
movie files (`toy_resume_verify.inc:49`). On the model's stale images
the plain path delivered every read exact [model]. So an image whose EDC
fields are not valid plays on the plain path and is refused, sector by
sector, by the window.

What the plans say:

- The FMV reader's plan, Known limits
  ([plan](fmv-stream-reader-plan.md)): "**Images without a valid EDC.**
  The window checks each sector's EDC and the installed reader does not.
  On a raw image without it every read behind another opens a window
  that fails first. A rule that stops opening windows after a few in a
  row have failed is owed with the standing-stream rule, before the
  reader is anyone's default."
- The plan of 29 November ([plan](cdda-normal-use-plan.md), row 92): "The
  rule after repeated EDC failures: stop opening windows after a few in a
  row have failed | Nothing heard or seen changes".
- The coverage plan: "**Still owed from the last plan:** the rule after
  repeated EDC failures, the rule for whose the timer is, and the module
  for normal use", and "the EDC rule (no more windows after a few in a
  row fail), a round each". The timer rule is Test 104.

## What the reader does today when a sector fails [code]

Files: `src/loader/toy_movie_ahead.inc` (the window),
`src/loader/toy_wire_ahead.inc` (its stream and its checks),
`src/loader/native_readahead_aux.c` (which request gets a window).

1. **Which requests can have a window.** `suite_raw`
   (`native_readahead_aux.c:510`) answers yes for a read of 2,048-byte
   sectors on a raw track with a 16-byte header, if the disc is a source
   of windows: `C.suite_source` is 1. The reader's start copies that flag
   from what the launch found (`:249`): 1 for a raw data track on an SCI
   card, where the screen says "SCI STREAM READ AHEAD READY". This is the
   only place the flag is asked in this build
   (`source-flag-uses.txt`).
2. **When one is opened.** `toy_movie_ahead` opens a window for such a
   request if it begins where the read before ended, the reader's own
   interrupt route is in place and the card is not busy
   (`toy_movie_ahead.inc:784-806`). `toy_ahead_begin` sets the window's
   counters to zero (`:211`).
3. **Two ways of receiving.** `toy_wire_seek`
   (`toy_wire_ahead.inc:553`) brings the card to the window's place by
   *programmed* reads: block by block, each checked by its CRC16, with no
   byte lost. Where the low reader already stands at the window's next
   block, the *stream* takes over (`:566-570`): faster, and bytes can be
   lost in it. On a good image a window costs one programmed block and
   the stream brings the rest [model]. A window's first sector always
   takes the full EDC (`toy_wire_sector`, `:429`).
4. **A sector that fails.** `toy_ahead_write` marks the window
   (`k->bad`), and `toy_wire_rewind` is called (`:661` from the stream's
   side, `:600` from the seek). It stops the stream; sets a **mark** at
   the sector (`k->solid`, `:373`): the stream may not take over again
   until that sector has been accepted from programmed reads
   (`:566-567`); counts one stall; and begins the read again at the
   sector's first byte. The comment there: "every rewind gains a sector".
   On a sector whose stored EDC is stale it gains nothing.
5. **Nine tries.** Stalls are counted while no sector is accepted. The
   ninth sets the window's error (`++k->stalls>TOY_WIRE_STALL_LIMIT`, the
   limit is 8, `:376`). On a stale sector that is one delivery by the
   stream and eight programmed reads of the same sector: nine failed
   checks and nine read commands to the card [model].
6. **The window is given up** (`toy_movie_ahead.inc:841-844`) and the
   request goes to the plain path, which reads the same sector and hands
   on its data. A second window for the same request is barred
   (`A.failed_token`).
7. **Nothing is remembered.** The next read that follows another opens
   the next window.

Beside this: behind an accepted sector, the sectors that follow in the
stream take a lighter check, and one in sixteen of them the EDC as a
sample (`:435-457`). One failed sample turns the lighter check off for
the rest of the session (`k->light_off`). That is today's behaviour and
this round leaves it.

## Measured today, on images with a stale EDC [model]

The computer's model of the whole reader (the real low reader, auxiliary
and stream on a modelled card; `tests/test_toy_wire_integration.c`) with
one scenario added for the study: a raw track of 300 sectors some of
which carry a stale EDC, read by requests that follow each other. Every
request's data was compared with the image and was exact in every run.
`out/totals.txt`; one table a run in `out/`.

| Image, and the game's reads | Reader | Windows opened | Given up | Reads served from a window | Programmed blocks | Card bytes | Game's calls |
|---|---|---:|---:|---:|---:|---:|---:|
| Good, 41 reads of 4 | today, rule | 1 | 0 | 40 | 1 | 561,266 | 41 |
| Every EDC stale, 41 reads of 1 | today | 40 | 40 | 0 | 1,800 | 2,354,898 | 241 |
| | rule | 3 | 3 | 0 | 137 | 276,937 | 56 |
| Every EDC stale, 41 reads of 4 | today | 40 | 40 | 0 | 1,775 | 2,626,314 | 241 |
| | rule | 3 | 3 | 0 | 138 | 561,769 | 56 |
| Every EDC stale, 15 reads of 16 | today | 14 | 14 | 0 | 623 | 1,326,392 | 113 |
| | rule | 3 | 3 | 0 | 138 | 713,473 | 47 |
| 40 stale sectors behind 90 good ones, 61 reads of 4 | today | 17 | 16 | 49 | 690 | 1,933,551 | 113 |
| | rule | 8 | 8 | 21 | 334 | 1,350,431 | 73 |
| The same, 16 reads of 16 | today | 5 | 4 | 12 | 172 | 993,201 | 34 |
| | rule | 4 | 4 | 5 | 171 | 857,013 | 41 |
| One stale sector, 61 reads of 4, at four places | today, rule | 1 to 7 | 0 to 6 | 59 or 60 | 1 to 246 | the same | the same |
| Two failed windows, then good sectors, 13 reads of 4 | today, rule | 3 | 2 | 10 | 90 | 413,688 | 23 |
| Three reads in a row that start on stale sectors, then good ones, 41 reads of 4 | today | 4 | 3 | 37 | 138 | 735,179 | 56 |
| | rule | 3 | 3 | 0 | 138 | 561,769 | 56 |

Read by request (`out/all-r4-today.txt`, `out/all-r4-rule.txt`): the
first read costs 12,394 card bytes and one call. On the stale image each
later read costs today 62,897 to 67,541 bytes, 40 to 49 programmed
blocks and 6 calls: the window's first sector fetched nine times, then
the plain read. With the rule the second, third and fourth read cost that,
and every read after them 9,288 to 9,804 bytes and one call.

**One stale sector among good ones** (`out/single-*.txt`), the same with
and without the rule in every run:

- Where the lighter check passes it unsampled it is not noticed at all:
  its data is right (`out/single-45070-*.txt`).
- Where a check meets it, the window fails there after serving the
  sectors it had accepted. The next read that follows opens the next
  window, which receives up to the same sector and fails again, and so
  on until the game's reads are past it. A window holds up to 62 sectors
  (`AHEAD_SLOTS`, `toy_movie_ahead.inc:14`), so this begins about 60
  sectors before the stale one. In the model about every third read
  opened a window that failed:

  | The game's reads | Failed windows for the one sector, at two places | Card bytes, against the good image read the same way |
  |---|---:|---:|
  | 121 reads of 1 | 17, 21 | 2,348,281 and 3,002,517 against 471,148 |
  | 61 reads of 2 | 9, 11 | 1,409,689 and 1,783,383 against 471,148 |
  | 61 reads of 4 | 5, 6 | 1,189,511 and 1,378,641 against 716,912 |
  | 15 reads of 16 | 2, 2 | 830,131 and 871,031 against 716,912 |

  The game's reads were served from the windows meanwhile, all but the
  one that holds the stale sector. The first failure in these runs was a
  sampled one, which turns the lighter check off: every later window
  then checks that sector in full. (At a third place, in reads of four,
  one window failed and the sample never met the sector:
  `out/single-45090-*.txt`.)

## What the console has shown [console]

`console-window-rows.txt`: every console report in the repository that
carries the window's counts, each once. 58 files, 95 reports, Tests 68 to
98.

- Windows opened for ordinary reads: 3,621 in 83 reports. Dropped for an
  error: 0. (Dropped because the game sent a command that is not a read:
  1,138; because of a read elsewhere: 2,376; a waiting read: 14.)
- Reads served from a window: 88,468 in 95 reports. Windows abandoned
  behind the pump: 0.
- Sectors that failed their check: 211, in 26 of 32 reports that print
  the count. None of those reports gave a window up for an error, so no
  sector failed nine times running. (A sector damaged on the wire is
  right when read again.)
- Sectors through the lighter check: 320,260; through the EDC: 64,686;
  sampled sectors that failed the EDC: 0.

So the path "a window is given up for an error" has never run on the
owner's console, with any game or image. From Test 99 on the report
prints none of these rows; they were left out for room.

## What a failed window would cost on the console [inference]

No console run has one, so this is worked out. A failed window reads 40
to 49 programmed blocks [model]. A programmed block alone was measured at
1.22 ms [console, `docs/cdda-dry-rings-study.md`]. The window's seek, with
its card commands and its wait for the first block, came to 1.36 to 1.90
ms a block in the 21 console reports that have 50 such blocks or more
(median 1.77; `console-seek-time.txt`). That gives about **55 to 85 ms
for a failed window**, behind which the read itself is done as today.

- Today, on an image with every EDC stale: that much on every read that
  follows another. A megabyte loaded in reads of four sectors is 127 such
  reads: 7 to 11 seconds more. In reads of sixteen: about 2 to 3 seconds.
- With the rule: three failed windows, about 0.16 to 0.26 seconds, once a
  session.
- One stale sector among good ones that a check meets, with and without
  the rule: 2 to 21 failed windows by the size of the game's reads
  [model], and each also receives again the sectors between the game's
  place and the stale one. By the same times, and 0.64 microseconds a
  byte for the stream at its best [console,
  `docs/cdda-dry-rings-study.md`], that is about 0.2 to 3 seconds of
  card work each time the game's reads pass the sector, spread over
  reads that are still served. How many of the game's reads open a
  window that fails depends on how they fall in time; the model's share
  is not a prediction for the console.

## The rule

### What counts

A window that is given up at its stall limit by the failed check of a
sector the low reader has just read whole by programmed reads. In
`toy_wire_rewind`, before the mark is set anew:

    why==KUI_TOY_WIRE_STOP_SECTOR && k->solid==A.verified+1u &&
    k->stalls>=TOY_WIRE_STALL_LIMIT && !A.error

- `k->solid==A.verified+1u`: the mark of the rewind before stands at this
  very sector. That rewind was for this sector's check and began it again
  from its first byte, and the stream cannot have taken over since
  (`toy_wire_ahead.inc:566-567`). So every byte of the sector that just
  failed came by programmed reads, each block checked by its CRC16: what
  failed is what the card holds, not what the wire did to it. And the
  sector has failed twice running at least.
- `k->stalls>=TOY_WIRE_STALL_LIMIT`: eight stalls are counted and no
  sector was accepted since. This rewind is the ninth, and the ninth
  gives the window up. Where nothing else stalls the window, the nine
  are nine failed checks of the one sector.
- `!A.error`: the window is not already given up for another cause. With
  it clear, the stall count is exactly eight here.
- `why==KUI_TOY_WIRE_STOP_SECTOR`: the rewind is for a sector's check.
  While the mark stands only the seek can call the rewind, and the seek
  passes this reason, so the term decides nothing; it is there so that
  the condition reads as what it means.

A window given up for any other cause does not count: a block the card
cannot deliver, a stream that cannot be handed back, a request the window
cannot serve. Nor does a window whose ninth stall is a sector the stream
delivered: the mark does not stand at it. Measured
(`out/crc26-all-rule.txt`): eight stalls for damaged blocks, then a stale
sector from the stream; the window is given up and not counted.

### The row

The reader keeps the address of the sector it accepted last (`head_fad`
in `struct toy_wire_keep`, `toy_wire_ahead.inc:80`), for the lighter
check: a sector takes it only if its address is that one plus one
(`:435`). A sector's address is 150 at least. **The row is kept in that
word:** 1, 2 or 3 there say that no sector was accepted since that many
counted windows in a row.

    k->head_fad=k->head_fad<KUI_TOY_WIRE_SHUT_AFTER?k->head_fad+1u:1u;

- At the reader's start the word is 0: no sector accepted, no counted
  window.
- A counted window makes 0, 1, 2 into 1, 2, 3, and an address into 1.
- An accepted sector writes its address there, as today (`:481`). That
  ends the row, and no line is added where sectors are accepted.
- With 1 to 3 in the word no sector can take the lighter check: the word
  plus one is 2 to 4, never an address. The first sector of every window
  takes the full EDC anyway.
- The word is read in one place and written in one place today (`:435`,
  `:481`). The statistics reset does not touch it.

### At three

    if(k->head_fad==KUI_TOY_WIRE_SHUT_AFTER)C.suite_source=0u;

The disc is no source of windows any more. `suite_raw` then answers no
for every request, none is selected, no window is opened. There is no new
gate anywhere: from then on every request takes the branch a request
takes today on a disc whose data track is not raw.

- For a request outside the verified title's movie files that is the
  path a read takes today when it does not follow another [code,
  `native_readahead_aux.c:611-661`]: the dispatcher calls the same two
  functions. `toy_movie_ahead` returns without a window, as it does
  today for such a read (it is told the request is not selected, where
  today it finds that the request does not follow,
  `toy_movie_ahead.inc:784-799`), and `toy_resume_deliver` gets the same
  arguments and declines as today.
- For the verified Toy Commander the low reader's separate path for its
  movie files goes with the flag too; its movies are then read by the
  plain path ([below](#the-verified-titles-movie-files)).
- The store happens in the foreground only: the seek does not run in an
  interrupt (`:558`).
- The reader's start sets the flag again and zeroes the row
  (`native_readahead_aux.c:249`, `:259`). So the rule holds from its
  third counted window to the end of that launch.

**Why three.** One stale sector among good ones, passed once, can bring
the row to 2 at most [code]: every window that fails on the way to it
has accepted sectors, which leaves the row at 1, however many they are;
and if a read begins exactly at it and opens a window, that one fails
with nothing accepted (2). The read after that begins behind it. In the
model's runs the row stayed at 1 for a single stale sector. Three needs
three windows in a row that accept nothing.

### The report's word

`shut`, a word in the reader's report block, in the place of `parity`: a
word that builds with the lighter check never write (`:486` is compiled
only without it). An anonymous union; no member of the block moves.

    k->report.shut=((k->report.shut&~UINT32_C(15))+16u)|k->head_fad;

Bits 0 to 3: the row as the last counted window left it (3: no source any
more). From bit 4: counted windows. Like every counter of the report it
begins anew at the statistics reset.

### The statistics reset

The report's gesture zeroes the report's counters
(`toy_wire_reset(false)`), the word among them. It does not touch the row
or the flag. Measured (`out/gesture-2-rule.txt`, `out/gesture-4-rule.txt`):

- A reset between the second and the third counted window: the third
  still ends the windows. The word then reads `00000013`: one counted
  window since the reset, the row at three.
- A reset after the windows have ended: every counter and the word read
  0, the flag stays 0, no window is opened. A report that shows `ST`
  0 beside `SRC` 0 on a raw disc says: the rule acted before these
  statistics began.

### Why it cannot act on a good image

Each counted window needs a sector that fails the EDC, or carries
another mode byte than 1, after it was read whole from the card by blocks
whose CRC16 agreed. A byte damaged on the wire fails the CRC16, not the
EDC, and the block is read again. So what fails is the sector as the
card holds it. And three windows in a row must end that way with no
sector accepted between them.

- The model's own scenarios (468,386,124 checks) with the rule compiled
  in: the same log as today, line for line, and the word is 0 at every
  step of every one of them (`whole-test.txt`). They include sectors
  damaged on the wire, an image without parity, a block stored wrong
  once, and a block nothing can read (its window is given up at the
  stall limit; not counted).
- The good image above: the same counts with and without the rule.
- The console: 3,621 windows, none given up.

### What it does, by image

| Image | Today | With the rule |
|---|---|---|
| Good | Windows as measured in Tests 77 to 104 | The same, to the byte in the model |
| Every EDC stale (or the track's sectors not Mode 1) | Every read that follows another: one sector fetched nine times, then the plain read | The first three such reads as today; then the plain path for the session |
| A stale stretch among good sectors | Failed windows while the reads come up to it, as for one stale sector; then one for every read that follows another inside it; windows again behind it | The same on the way to it; inside it the third counted window in a row ends the windows for the session, behind the stretch too |
| One stale sector among good ones | None where no check meets it; else 2 to 21 failed windows by the reads' size, each time the game's reads pass it | The same; the row reaches 2 at most |
| A sector damaged on the wire, a block the card cannot deliver | Read again; at worst the window is given up at the stall limit | The same; not counted |

### The verified title's movie files

The model's fixture is the verified Toy Commander (PAL, by its program's
length), whose movie files have a path of their own in the low reader.
That path checks each sector's EDC itself, and a request whose sector
fails there is begun again on the plain path [code:
`toy_resume_verify.inc:49`, `:200-206`]. With a movie file laid over the
stale track and played by 13 refills of 13 sectors (`out/movie-*.txt`):

- Good image: one window, all 13 refills served from it; the same with
  and without the rule.
- Every EDC stale, today: 13 windows opened and given up, 1,169,840 card
  bytes, 325 polls of the game: about 25 polls and 87 to 92 KB a refill.
  Each refill goes three ways: the window fails, the movie path fails
  at its own check (13 of 13), the plain path delivers.
- With the rule: 3 windows, 574,410 bytes, 82 polls; after the third,
  about 2 polls and 30 KB a refill, by the plain path alone (the movie
  path is not chosen once the disc is no source). Data exact in both.

How that movie looks on a console either way is not established.

### What the rule does not bound

- **A stale sector among good ones, and the way to a stale stretch.**
  Each window that fails on the way accepts sectors first, so the row
  never passes 1 there: 2 to 21 failed windows by the reads' size
  [model], with and without the rule, each time the game's reads pass
  the sector. An image with many such sectors far apart pays that at
  each of them, and its windows go on
  ([decision 3](#decisions-for-the-owner)).
- **A stale sector the game reads again and again.** If three reads in a
  row that follow another begin at stale sectors, the same one or not,
  and no window accepts a sector between them, the windows end.
- **The lighter check.** After one failed sample it is off for the
  session, as today; every sector then takes the full EDC.
- **Scope in time and place.** The rule holds for the session and the
  whole disc, not for one track or one stretch.
- **The data.** Nothing changes in what the game is given, on any image.

## The round's spec

### The switch

One new switch, `TOY_WIRE_SHUT` (`KUI_TOY_WIRE_SHUT`), 0 by default.

- The recipe (`Makefile.vmu-native-toy-suite`) refuses it without
  `TOY_WIRE_WHOSE=1`: it is built on Test 104's recipe and has been
  measured on no other. The header refuses it without the lighter check
  (`KUI_TOY_WIRE_CLEAN`): the word's and the row's places are free only
  there.
- Its flag goes to `FLAGS`, `NATIVE_FLAGS`, `TOY_MOVIE_TEST_FLAGS` and
  `TOY_WIRE_TICK_FLAG`, as `TOY_WIRE_WHOSE`'s does. The recipe's switch
  stamp names it when it is on.
- The round's recipe is Test 104's (`switches.txt`) with
  `TOY_WIRE_SHUT=1`.
- With the switch off the source builds Test 104's delivered file byte
  for byte. The files changed are the test modules' own
  (`include/kui/toy_wire_report.h`, `src/loader/toy_wire_ahead.inc`,
  `src/loader/toy_suite_report_save.inc`, the recipe); no shared reader
  source is touched, and `make test-toy-test-switches` passes unchanged
  (it passes in the prototype's trees, `prototype-builds.txt`).

### Commit 1: the rule

The one behaviour change. The text below is the prototype's, which every
measurement here was made with (`rule_prototype.py`).

`include/kui/toy_wire_report.h`, ahead of the report's struct:

    #ifndef KUI_TOY_WIRE_SHUT
    #define KUI_TOY_WIRE_SHUT 0
    #endif
    #if KUI_TOY_WIRE_SHUT && !KUI_TOY_WIRE_CLEAN
    #error "Test 105 keeps its word where CLEAN builds keep none, and its row where they keep the address accepted last"
    #endif
    /* Test 105 (SHUT): windows given up one after another at a sector that
     * failed its check when the low reader read it, with no sector accepted
     * between them, after which no window is opened. */
    enum { KUI_TOY_WIRE_SHUT_AFTER = 3 };

In the struct, in the place of `uint32_t parity;`:

    union {
        uint32_t parity;          /* 1: a sector that arrived whole has consistent parity; 2: not */
        /* Test 105 (SHUT), in CLEAN builds, which never write the word
         * above. Bits 0-3: the row as the last such window left it (at
         * 3 the disc is no source of windows any more). From bit 4:
         * such windows. Counted from the reader's start or the last
         * statistics reset, as every counter here. */
        uint32_t shut;
    };

`src/loader/toy_wire_ahead.inc`, in `toy_wire_rewind`, between the lines
that clear `k->loose` and the line that sets `k->solid`:

    #if KUI_TOY_WIRE_SHUT
        /* Test 105: the window is about to be given up at a sector that
         * failed its check when the low reader read it whole (the mark of
         * the rewind before stands at it). One more in the row, or the
         * row's first if a sector was accepted since the last such window:
         * the address of the sector accepted last then stands here. */
        if(why==KUI_TOY_WIRE_STOP_SECTOR && k->solid==A.verified+1u &&
           k->stalls>=TOY_WIRE_STALL_LIMIT && !A.error) {
            k->head_fad=k->head_fad<KUI_TOY_WIRE_SHUT_AFTER?k->head_fad+1u:1u;
            k->report.shut=((k->report.shut&~UINT32_C(15))+16u)|k->head_fad;
            /* At three the disc is no source of windows for the rest of
             * the session: every request is then one the dispatcher does
             * not select, as on a disc whose data track is not raw. */
            if(k->head_fad==KUI_TOY_WIRE_SHUT_AFTER)C.suite_source=0u;
        }
    #endif

And the comment at `head_fad` in `struct toy_wire_keep` says the word's
second use. A static assertion that `KUI_TOY_WIRE_SHUT_AFTER` is below
150 belongs beside it.

Nothing else: no line in `toy_ahead_write`, in `toy_wire_sector`, in
`toy_ahead_begin`, in `toy_movie_ahead`, in the dispatcher or in the
statistics reset.

With it, in the same commit: the host scenarios and the wrong versions
under "What the build must show".

### Commit 2: the test number and one report row

No change in what a game gets.

- The recipe's test number: the next free one, 105 if this round is
  built before any other of this reader (`TOY_WIRE_TEST := 105` under
  `TOY_WIRE_SHUT`, ahead of `TOY_WIRE_WHOSE`'s line).
- One row behind `CD TF A B`
  (`src/loader/toy_suite_report_save.inc`), six values:

      CD E OW ER BAD LB ST SRC

  | Value | Holds |
  |---|---|
  | `OW` | Windows opened for ordinary reads (`other_windows`) |
  | `ER` | Windows given up for an error of any kind (`drops[KUI_TOY_WIRE_DROP_ERROR]` plus `stats.abandoned`) |
  | `BAD` | Sectors that failed their check (`check_bad`) |
  | `LB` | Sampled sectors that failed the EDC (`light_bad`) |
  | `ST` | The rule's word (`shut`) |
  | `SRC` | 1 while the disc is a source of windows; 0 once the rule has ended that, or if it never was one (`suite_source`) |

  The first four are counts the reader has kept all along and stopped
  printing with Test 99.
- `ER` adds two counters that today's code keeps for two moments: a
  window found in error when a call of the game's arrives, and a window
  whose error arises in the visit at hand. A window whose error arises
  in an interrupt's visit is counted by both: that visit cannot end the
  card's read, so the window stays for the game's next call, which
  counts it again [code: `toy_movie_ahead.inc:721-760`, `:841-844`,
  `:178-179`]. The model shows it once, with damaged card blocks
  (`out/crc26-all-*.txt`: 4 windows, `ER` 5). A window the rule counts is
  given up in the foreground, and in every run with stale sectors alone
  `ER` is the windows given up. So `ER` 0 means none, and a larger `ER`
  can count a window twice.
- `tools/toy_cdda_report.py` reads the row and says it in words, and
  still reads Test 104's reports. The report's fit check gets the row
  (`tests/test_toy_cdda_report_whose.c` expects `CD T` and `CD TF` as
  the last rows today).
- The worker only: the auxiliary, both low readers and the stage's own
  objects are commit 1's byte for byte.

### Commit 3, only if the owner wants the forced launch

A test-only switch, `TOY_WIRE_SHUT_CONTROL` (refused without
`TOY_WIRE_SHUT=1`), 0 by default and 0 in the delivered main file:

    if(KUI_TOY_WIRE_SHUT_CONTROL || raw[15]!=1u || !kui_sector_edc_valid_at(raw,lba+150u)) {

in `toy_wire_sector` (`toy_wire_ahead.inc:468`), and the row's label
`CD EC OW ER BAD LB ST SRC` in that build. Every sector that takes the
full EDC is answered as failed, as on an image without a valid EDC. No
sector is ever accepted, so none takes the lighter check. The image's
data is good, so what the plain path then reads is right.

With the switch off the module is commit 2's, byte for byte [build].

### Room, measured on the prototype [build]

`prototype-builds.txt`, `compare-functions.txt`. All at Test 104's label,
so that the files can be compared with it.

| Place | Test 104 free | With the rule and the row |
|---|---:|---:|
| Auxiliary, main code | 416 | 344 (the rule: 72 bytes) |
| Auxiliary, front page | 2,600 | 2,600 (not touched) |
| Kept block | 8 | 8 (the word is in `parity`'s place) |
| Private stack | 1.61 times | 1.61 times (1,044 deepest, 1,100 with the gate, of 1,776) |
| Worker | 1,600 | 1,504 (the row: 96 bytes) |
| Report text | 181 places at the widest | 102 (910 of 1,012) |

- The module: 353,068 bytes (Test 104), 353,132 with the rule, 353,260
  with the rule and the row.
- With the verified title's five movie rows, the widest report leaves
  four of them out whole (Test 104: three); every CD row and the end mark
  hold (`report-fit.txt`).
- Study B2's round 1 counts on the worker's 1,504 if this row goes in
  first ([study](cdda-group-b-exit-study.md), "The reader").

### What the build must show

**Every new switch off.** Test 104's delivered file, byte for byte, at
its label (353,068 bytes, SHA-256
`b2e4db4ae0699638108d8b05f1bc309866b1985ba5e62435a913ed84ff4b28f2`).

**Commit 1 beside Test 104, at one label.** The prototype's readings,
which the round's build must give again or explain:

- Both low readers, the VMU profile and the worker: equal in every byte.
- The auxiliary, function by function
  (`docs/evidence/cdda-background-test-103/compare_linked.py`): 81
  functions in both; `toy_wire_rewind` differs (164 to 236 bytes); the
  other 80 are equal, 63 of them 72 bytes further on. Its constants, its
  exports and its context are equal.
- The flag's uses in the auxiliary as compiled: set at the start, asked
  in `suite_raw`, cleared in `toy_wire_rewind`, and nowhere else.
- Room: every row of the table above.

**Commit 2 beside commit 1.** The auxiliary equal in all 81 functions.
The worker: the report's one function (`toy_report_wire`, 1,300 to 1,380
bytes) and the row's text; its other 168 functions equal.

**The model on the computer.** New scenarios in
`tests/test_toy_wire_integration.c`, on a track some of whose stored
sectors carry a stale EDC. Each checks every request's data, and the
counts the study measured:

| Scenario | Must show |
|---|---|
| Every EDC stale; reads of 1, 2, 4 and 16 sectors | Three windows, nine failed checks each, then none; the word `00000033`; the flag 0; one call a read afterwards |
| 40 stale sectors behind good ones; reads of 4 and of 16 | The row begins anew after every window that accepted a sector; the windows end inside the stretch (word `00000083`, `00000043`); none behind it |
| One stale sector, at the four places of `out/single-45*`, and in reads of 1, 2 and 16 sectors (`out/single-r*`) | The same counts as with the switch off; the flag 1; the row never above 2 |
| Two failed windows, then good sectors | The word `00000022`; the flag 1; windows serve again |
| Three reads in a row that start on stale sectors, then good ones | The windows end at the third |
| The statistics reset between the second and third counted window, and after the third | The third still ends the windows (`00000013`); afterwards all counters 0, the flag 0, no window |
| The reader started anew after the windows ended | The flag 1, the row none, windows open again |
| The verified title's movie over a stale track | Three windows, then the plain path; data exact |
| A good image | The same counts as with the switch off |
| Eight stalls for damaged blocks, then a stale sector the stream delivers | The window is given up and not counted; the windows end one window later than without the damaged blocks |
| A window given up for a block nothing can read | Not counted |

The model's existing scenarios pass with the switch on, with the same log
as with it off, and the word is 0 in every one of them.

**Wrong versions**, each told apart by a scenario above. Measured on the
prototype against the study's tables (`wrong-versions.txt`):

| Wrong version | Told apart by |
|---|---|
| The limit at two | Two failed windows, then good sectors |
| The limit at four | Every EDC stale |
| Counted without the mark of the rewind before | Eight stalls for damaged blocks, then a stale sector the stream delivers (and by no other scenario) |
| Counted at every failed programmed read; one stall early; never | Every EDC stale; one stale sector |
| The row not begun anew over an address; not ended by an accepted sector; begun anew at none | A stale stretch behind good sectors; one stale sector |
| The flag not cleared; set to another value than 0 | Every EDC stale |
| The word's count stepped by one; the word without the row | Every EDC stale |

13 of 15 are told apart. The round's list has these and whatever its own
reading adds.

The other two are terms of the condition that no run of the reader can
tell apart from the rule, and they are not on the list: `why==...` (the
mark implies it) and `!A.error` (it differs only if the low reader's
cursor fails by itself in the very block that completes the failed
read; the window is given up either way).

**The report.** At its widest it holds every CD row and its end mark,
with and without the movie rows, by the fit check. The tool reads the new
row and reads Test 104's console reports as recorded.

**Linked, on the delivered file.** As Test 104: `toy-wire-linked-check`
with both stack audits; `tools/check_native_test_vga.py` and
`make test-game-vga`; `toy-wire-package-test`; the loader's fix-up run
over the built image (`tests/test_toy_cdda_page_relocate.c`); the
installed K-UI's admission of the module;
`python3 tools/check_gui_lines.py --installed-has 72ffad13`; Main merged
first if it has moved from `31279870`. On the prototype with the rule and
the row every linked check passes (`linked-check-rule-row.txt`). One
independent read of the commits against this spec before packaging.

### Package

A manual-copy ZIP, module-only, named
`KUI-CD-Music-Reader-Test-105-<DDMMMYYYY>-<HHMM>-<CST|CDT>-<build>.zip`
with America/Chicago time.

- `KUI/apps/games/retail-native-cdda.kui`: the rule and the row, built
  from the round's last source commit and labelled with it.
- `CONTROL/KUI/apps/games/retail-native-cdda.kui`: Test 104's delivered
  file, its exact bytes. Only if something differs.
- `FORCED/KUI/apps/games/retail-native-cdda.kui`, if the owner wants the
  forced launch: the same source with `TOY_WIRE_SHUT_CONTROL=1`. For one
  launch; the main file goes back afterwards.
- A blank `KUI/SURVEY/STREAM.TXT`, README.txt, INVENTORY.json with the
  changed and retained files, SHA256SUMS.txt. No KUP, no bank, no user
  data.
- The README tells the owner to confirm first that Diagnostics' first
  line reads K-UI build `8e1161da2808`, and to boot cold from the CD.

### Console test

The decision it answers: does the reader with the rule leave the games as
Test 104 left them? And, with the forced launch: does a window that is
given up, which no console run has had, come out as the model says?

- **Three games**, by the owner's rule of 5 December for a round whose
  comparisons show the shared paths unchanged: POD SpeedZone, Toy
  Commander (PAL, a real VMU in A, nine or ten minutes; it is owed its
  first run on Test 104's code as well), and one ordinary game. Virtual
  VMU Off, Background loading New (X), CD music On. The report saved in
  each.
- What counts: each starts and plays as before by ear and at its speed;
  no ring runs dry; no play refused or lost; no first error; rates
  inside Test 104's. In the new row: `OW` above 0, `ER` 0, `LB` 0, `ST`
  0, `SRC` 1. `BAD` may be above 0: sectors damaged on the wire and read
  again, as in Tests 68 to 84.
- **The forced launch**, if wanted: one ordinary game with the `FORCED/`
  file, a few minutes, the report saved. Expected by the model: the game
  starts and plays, with its music; its loading may be slower than usual
  (no read-ahead). The row, under the label `CD EC`: `OW` 3, `ER` 3,
  `BAD` 1B (27), `LB` 0, `ST` 33, `SRC` 0.

| The owner sees, the report shows | It means | Then |
|---|---|---|
| The three as Test 104; `ER` 0, `ST` 0, `SRC` 1 | The rule changes nothing where images are good | Test 105 is the baseline |
| A game's row shows `ST` above 0 with `SRC` 1 | That image has a sector that fails its check when read whole; the windows went on. `ST`'s count says how many windows it cost | The image is worth a look on the PC; decision 3 below is then the question |
| A game's row shows `SRC` 0 on a disc that had windows in Test 104 | The rule ended the windows on that image | Its counts say how (`BAD` in nines, `ST`); a diagnosis (strongest model, max) before anything is concluded, since no good image should do this |
| `ER` above 0 with `ST` 0 | Windows given up for another cause (the card, the stream) | A diagnosis from the report; `CONTROL/` on that game first |
| The rates are clearly worse and the row is as expected | The moved code costs more than Test 104's move did | `CONTROL/` on two games before anything is concluded |
| Forced: the row as expected, the game plays | The give-up path and the rule work on the console | Nothing further; the `FORCED/` file is not kept on the card |
| Forced: `OW` above 3 with `ST` 33 | Some windows ended for another reason before their ninth try | No fault; the counts say which |
| Forced: the game hangs, or its data is wrong | Today's give-up path fails on the console. That would be so without the rule as well, on any image with stale sectors | A diagnosis (strongest model, max); the rule then matters more, not less |

## Decisions for the owner

1. **For the session, or a way back?** As specified, the windows stay
   ended until the game is launched anew. The cost: on an image that is
   good except for a stretch in which three reads in a row start, the
   rest of the session has no read-ahead (`out/three-starts-*.txt`: 37
   reads served from a window today, none with the rule). A way back
   would try one window again after 64 further reads that follow another,
   then 128, 256 and so on: about twelve more failed windows in a long
   session on a wholly stale image, and windows again behind a stale
   stretch. It needs more state, more code in the auxiliary and tests of
   its own; it was not prototyped. **My recommendation: for the session.**
   It is what the plans owe, it is the least code, and the new row shows
   whether the rule ever acts in ordinary play. A way back can follow if
   it does on an image that is mostly good.
2. **The forced launch?** One more commit, one more file in the ZIP, one
   launch. **My recommendation: yes.** The give-up path is today's code
   and has never run on the console; the three games cannot reach it.
   One launch shows it there, and shows a session without windows
   playing with its music.
3. **Later, only if the new row shows it: a bound for a stale sector
   among good ones.** As specified, the rule leaves that case as it is
   today: failed windows while the game's reads come up to the sector, 2
   to 21 by the size of the reads in the model, each time they pass it,
   and read-ahead everywhere else. Two ways would bound it. A count of
   all such windows in a session (say eight, in a row or not) is a few
   lines more in the same function, and ends the windows for the session
   on such an image too. Keeping the place of the sector that failed and
   ending the next windows short of it keeps the read-ahead, and is more
   state and a change where windows are opened. Neither was prototyped.
   **My recommendation: neither in this round.** No image of that kind
   is known; the new row shows one at once (`ER` and `ST`'s count rise
   while `SRC` stays 1); and the choice between the two is better made
   with such an image in hand.
4. **Later, only if such images turn out to matter:** reading an image
   without a valid EDC through the window, with the block checksums
   alone. It would give those images read-ahead. It is a different
   design (nothing could be rebuilt from parity there, by the decision
   of 29 November) and not part of this round. No recommendation before
   an image shows up.
5. **Optional: a small tool for the PC** that counts, for each image in a
   folder, the sectors whose EDC does not agree. It would say today how
   common such images are in the owner's library. **My recommendation:
   only if the new row ever reads other than `ST` 0**; the row answers
   the same question game by game during ordinary play.

Which round is built first, this one or study B2's round 1, is the
owner's too. Neither needs the other. **My recommendation: this one
first.** It is small and module-only, it gives Toy Commander's owed run a
place, and its row would then be in every report of B2's new discs: the
first images of that kind would show at once.

## Not established

- That any image in the owner's library has a sector without a valid
  EDC, or how common such images are anywhere.
- Anything on a console. Nothing was built for one.
- What a failed window costs there. The estimate is worked out from
  seek times of good images.
- That a window given up for an error comes out on the console as in the
  model. It has never happened there.
- How many windows a stale sector among good ones costs on a console.
  The model's count depends on how its reads fall in time.
- What moving 63 functions of the auxiliary by 72 bytes does to timing.
  Test 104 moved the main code by 400 bytes and no rate moved; the three
  games' rates are the check.
- How the verified title's movies look on an image with stale sectors,
  with or without the rule.
- Every size, until the round is built; the prototype's are measured.

## Left out on purpose

- **Two earlier forms of the rule**, both prototyped and measured
  (`compare-functions.txt`). A word of its own, set to zero at every
  accepted sector, kept across the statistics reset, with a gate where
  windows are opened: 132 bytes, and five functions of the auxiliary
  changed, the one that takes in every sector among them. The row kept
  as here, with a gate and a count of windows not opened: 120 bytes, and
  the function that decides every request changed in half its
  instructions. The form specified changes one function that runs only
  when a window stumbles.
- **A count of windows not opened** after the rule has acted. It needs
  the gate.
- **The way back** (decision 1), **a bound for a stale sector among good
  ones** (decision 3) and **reading such images through the window**
  (decision 4).
- **State by track or by stretch.**
- **The old rows** of Tests 77 to 98 (why windows were dropped, the
  lighter check's counts). The one new row carries what this rule needs.
- **Padding the changed function** so that the functions behind it keep
  their place by cache line: 24 bytes of the 344. The rates are read
  first.
- **The shared window in the other readers.** The FMV reader's plan owes
  the same rule; the code is shared and the switch can serve it in a
  round of its own.

## Scope (AGENTS.md)

Games loading paths only: one reader file, its build and its checks. No
K-UI, menu, updater, startup or branding change; `f8807cb16561` and every
installed reader stay as they are. One behaviour change (commit 1), one
module-only manual-copy delivery against K-UI `8e1161da2808`, Test 104 as
the measured baseline. Evidence and records in commits of their own. No
game data, program or save is in the study's evidence or would be in the
package.

## The independent read

Not done at this commit. One independent read of this spec against the
code follows; its findings and the corrections they lead to are recorded
here.

## Effort for the next steps

| Step | Effort |
|---|---|
| This study and spec | strongest model, max (done) |
| The commits and their checks, from this spec | high |
| The independent read before packaging | high |
| Packaging, the record, the delivery | medium |
| Reading the console result | medium if the three are as Test 104 and the row is as expected; strongest model, max for a diagnosis if anything differs |
| Ultracode | off throughout |

## Evidence

`docs/evidence/cdda-edc-study-2026-12-05/` (`README.md` first): the
console tables, the model's 55 tables and their totals, the prototype
tool and its builds, the function comparisons, the flag's uses, the
linked checks, the whole test's log comparison, the report's fit, and the
wrong versions.
