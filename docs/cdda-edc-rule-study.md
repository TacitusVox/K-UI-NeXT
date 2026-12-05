# CD music reader: the rule after repeated EDC failures (study, and the round's written spec)

Status: **host study, 5 December 2026, corrected the same day after one
independent read. Built and delivered the same day as Test 105
([record](cdda-background-test-105.md)); the text below is kept as
written before the build, except the measured column under Room.**
Baseline: Test 104 (`1693ca28a8cd`) with K-UI `8e1161da2808`
([record](cdda-background-test-104.md)). This is the EDC rule of the
[plan](cdda-coverage-plan.md) (1c, step 7), for the CD music reader at
`KUI/apps/games/retail-native-cdda.kui`. Every number here is a reading
of the computer's model of the reader, of scratch builds of a prototype,
or of console reports already in the repository; none is a new console
result. Evidence and tools: `docs/evidence/cdda-edc-study-2026-12-05`.

The first form of this spec is commit `f0fe8b99`. One independent read
found that its rule would not act for a game whose disc calls come about
a frame apart ([below](#the-independent-read)). The rule here is the
corrected one. The owner stopped further measuring on 5 December, so some
things were measured on the first form only: each place says which, and
[Not established](#not-established) gathers them.

The owner, 5 December 2026: "do the B2 study first. Upon conclusion of
that study, do the EDC study. Don't build either zip, just finish the
studies."

Labels: [code] read in the source, [model] counted on the computer's
model of the whole reader, [build] measured in scratch builds of the
first form's prototype (none is a delivery), [console] counted in the
owner's report files kept under `docs/evidence`, [record] taken from an
earlier record, [inference] reasoned and not measured.

## The answer in short

Words used below. A **sector** of a raw image is 2,352 bytes: 2,048 of
game data, and around them a header with the sector's address, a checksum
over the data (the **EDC**) and parity. A **window** is this reader's
read-ahead: when a game's read begins where its last one ended, the
reader starts receiving the sectors behind it from the card in one
stream, ahead of the game's asking, and serves the game's next reads from
what it has. The **plain path** is the reader without a window: each read
fetched when the game asks for it. A sector **fails as stored** when the
window's check refuses it although its data is right: its EDC does not
agree with its data (a stale EDC), or its header carries another address
than its place on the track.

- **What goes wrong without the rule.** A window accepts a sector only if
  its header and its EDC agree. The plain path looks at neither. On an
  image whose sectors fail as stored, every read that follows another
  opens a window that cannot accept its first sector; the window is
  given up and the read is then done by the plain path. The game gets the
  right data either way. But each such read costs about 59 ms if the game
  calls the disc back to back, and about a quarter of a second if its
  calls come a frame apart [model]: 7 seconds, or 30 to 36, for every
  megabyte loaded in reads of four sectors.
- **It has never happened on the owner's console.** The 95 console
  reports of Tests 68 to 98 hold 3,621 windows; none was given up for an
  error [console]. The rule is a guard against images not yet met. Its
  first duty is to change nothing on the images that work.
- **The rule.** A window that holds nothing for the game, and whose next
  sector has failed its check twice running, the second time read whole
  by the slow, checked way, is given up there. Three such windows in a
  row, with no sector accepted between them: the disc is no source of
  windows until the game is launched anew. Every read then takes the
  plain path, which is the path a read takes today when it does not
  follow another.
- **What it is in code.** One condition and four statements in one
  function that runs only when a window stumbles. The row is kept in a
  word the reader already has; "no more windows" clears a flag the reader
  already asks.
- **Measured on the model.** On an image where every sector fails as
  stored, 41 reads of four sectors: today 40 windows opened and given up,
  1,775 slow block reads, 2.6 million card bytes; with the rule 3
  windows, 19 block reads, 0.5 million bytes. The same at every pace of
  the game's calls down to ten rounds a second. On a good image: the same
  counts with and without the rule, to the byte.
- **What it does not do.** It does not read such an image through a
  window: the game plays, without read-ahead. It does not act on one
  failing sector among good ones: there the windows fail as today while
  the game's reads come up to it. It holds for the session: a failing
  stretch that enough reads in a row begin in ends the windows for the
  rest of that session, on the good part of the disc as well. And it is
  not reached by a game that calls the disc fewer than about ten times a
  second while it waits: that game pays a quarter second a read, as
  today.
- **Not measured for the corrected rule:** its size and room, the
  function-by-function comparison, the linked checks, the report's fit
  and the wrong versions. The first form's figures are given and marked.
  The round's build measures them.
- **The round, when the owner asks for it:** two source commits (the
  rule; the test number and one report row), a third (a test-only build
  that forces the failure, for one launch), one module-only delivery
  against K-UI `8e1161da2808`, three games.
- **Six decisions are the owner's**, each with my recommendation
  ([below](#decisions-for-the-owner)).

## What the check is, and what the plans owe

The window receives its sectors in a stream in which bytes can be lost,
and it rebuilds lost bytes from the sector's parity. The check is how it
knows a sector arrived right, or was rebuilt right. The owner, 29
November: "Game data through the window is rebuilt only where the
sector's parity and EDC also agree", and "Only doing raw tracks for now.
I really want to perfect the raw tracks before we try tricks to get the
rest of the performance". The check stays as it is; this round does not
loosen it.

What each path checks [code]:

| | Sync pattern | Mode byte | Header address | EDC |
|---|---|---|---|---|
| The window (`toy_wire_ahead.inc:468`; `src/core/hash.c:160-187`) | yes | must be 1 | must be the sector's place | must agree |
| The plain path (`src/core/retail_cursor.c`, `header_byte`) | yes | must be the track's | not looked at for Mode 1 | never looked at |

The plain path reads whole card blocks with the card's own checksum on
each (CRC16) and hands on the 2,048 data bytes. So two kinds of image
play on the plain path and are refused, sector by sector, by the window:
one whose EDC fields are stale, and one whose headers carry other
addresses. Both were run on the model and give the same counts
(`out/addr-all-r4-*.txt` beside `out/all-r4-*.txt`). A sector with
another mode byte than the track's is refused by the plain path too; such
an image does not play, and is not this rule's case.

Beside the window, the EDC is checked in one more place: the low reader's
separate path for the verified title's movie files
(`toy_resume_verify.inc:49`).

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
  for normal use". The timer rule is Test 104.

## What the reader does today when a sector fails [code]

Files: `src/loader/toy_movie_ahead.inc` (the window),
`src/loader/toy_wire_ahead.inc` (its stream and its checks),
`src/loader/native_readahead_aux.c` (which request gets a window).

1. **Which requests can have a window.** `suite_raw`
   (`native_readahead_aux.c:510`) answers yes for a read of 2,048-byte
   sectors on a raw track with a 16-byte header, if the disc is a source
   of windows: `C.suite_source` is 1. The reader's start copies that flag
   from what the launch found (`:249`). This is the only place the flag
   is asked in this build (`source-flag-uses.txt`).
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
   takes the full check (`toy_wire_sector`, `:429`).
4. **A sector that fails.** `toy_wire_rewind` is called (`:661` from the
   stream's side, `:600` from the seek). It stops the stream; sets a
   **mark** at the sector (`k->solid`, `:373`): the stream may not take
   over again until that sector has been accepted from programmed reads
   (`:566-567`); counts one stall; and begins the read again at the
   sector's first byte. On a sector that fails as stored it gains
   nothing.
5. **Nine tries, if the game's calls come fast enough.** The ninth stall
   with no sector accepted sets the window's error
   (`++k->stalls>TOY_WIRE_STALL_LIMIT`, the limit is 8, `:376`). On a
   failing sector that is one delivery by the stream and eight programmed
   reads of the same sector: 40 to 49 programmed blocks [model]. Those
   are read in the game's own disc calls only: the seek runs in the
   foreground (`:558`), once in a call, for 1.5 ms at most
   (`TOY_REFILL_TICKS`), which is one or two blocks.
6. **Or a quarter second.** A request that waits for a window keeps it
   only while the window has grown within a quarter second
   (`toy_wire_stay`, `toy_wire_ahead.inc:899-913`); otherwise the window
   is dropped as "waiting" (`toy_movie_ahead.inc:743-776`). A window
   stuck at a failing sector does not grow. So where the game's calls are
   too far apart for nine tries in a quarter second, every such window
   ends this way and never reaches its stall limit.
7. **The window is given up** (`toy_movie_ahead.inc:841-844`) and the
   request goes to the plain path, which reads the same sector and hands
   on its data. A second window for the same request is barred
   (`A.failed_token`).
8. **Nothing is remembered.** The next read that follows another opens
   the next window.

Beside this: behind an accepted sector, the sectors that follow in the
stream take a lighter check, and one in sixteen of them the EDC as a
sample (`:435-457`). One failed sample turns the lighter check off for
the rest of the session (`k->light_off`). That is today's behaviour and
this round leaves it.

## Measured, on images whose sectors fail as stored [model]

The computer's model of the whole reader (the real low reader, auxiliary
and stream on a modelled card; `tests/test_toy_wire_integration.c`) with
one scenario added for the study: a raw track of 300 sectors some of
which fail as stored, read by requests that follow each other. Every
request's data was compared with the image and was exact in every run.
126 tables in `out/`, their totals in `out/totals.txt`. "Rule" is the
corrected rule; "first form" is the rule of commit `f0fe8b99`.

### At the model's own pace

Nothing takes time here, so every window ends by its tries.

| Image, and the game's reads | Reader | Windows opened | Given up | Reads served from a window | Card bytes | The rule's word | Still a source |
|---|---|---:|---:|---:|---:|---|---|
| Good, 41 reads of 4 | today, rule | 1 | 0 | 40 | 561,266 | 0 | yes |
| Every sector failing, 41 reads of 1 | today | 40 | 40 | 0 | 2,354,898 | | |
| | rule | 3 | 3 | 0 | 215,071 | `33` | no |
| Every sector failing, 41 reads of 4 | today | 40 | 40 | 0 | 2,626,314 | | |
| | first form | 3 | 3 | 0 | 561,769 | | no |
| | rule | 3 | 3 | 0 | 499,903 | `33` | no |
| Every sector failing, 15 reads of 16 | today | 14 | 14 | 0 | 1,326,392 | | |
| | rule | 3 | 3 | 0 | 651,607 | `33` | no |
| 40 failing sectors behind 90 good ones, 61 reads of 4 | today | 17 | 16 | 49 | 1,933,551 | | |
| | rule | 10 | 10 | 21 | 1,382,213 | `43` | no |
| The same, 16 reads of 16 | today | 5 | 4 | 12 | 993,201 | | |
| | rule | 5 | 4 | 12 | 953,161 | `21` | yes |
| Two failed windows from the start, then good sectors, 13 reads of 4 | today | 3 | 2 | 10 | 413,688 | | |
| | rule | 3 | 2 | 10 | 373,648 | `22` | yes |
| Three reads in a row from the start on failing sectors, then good ones, 41 reads of 4 | today | 4 | 3 | 37 | 735,179 | | |
| | rule | 3 | 3 | 0 | 499,903 | `33` | no |
| Good reads with their window, then the game reads on inside a failing stretch, 21 reads of 4 | today | 12 | 10 | 10 | 1,148,552 | | |
| | rule | 6 | 5 | 9 | 669,799 | `43` | no |

Every sector failing, 41 reads of four, in detail: today 1,775 programmed
blocks and 360 failed checks (nine a window); the first form 138 blocks
and 27 failed checks; the rule 19 blocks and 6 failed checks (two a
window). By request (`out/all-r4-f60c1-rule.txt`): the first read costs
12,394 card bytes. Today each later read costs 62,897 to 67,541 bytes
and 40 to 49 programmed blocks. With the rule the second, third and
fourth read cost 45,199 to 45,715 bytes and 5 to 7 blocks, and every read
after them 9,288 to 9,804 bytes and no block of a window.

### At the pace of a game's calls

The independent read's main finding was that the model's own pace hides
the quarter second of step 6. So the scenario was given a clock: a
programmed block of the window costs 1.22 ms (the console's figure for a
block alone, `docs/cdda-dry-rings-study.md`) or 1.77 ms (the median of
the window's seek in console reports, `console-seek-time.txt`); the
game's loop comes round a set number of times a second while a read is
pending, and makes one disc call a round or two. The stream's bytes and
the plain path's blocks cost no time in it. **The times say which way a
window ends; they are not console times.**

Every sector failing, 41 reads of four sectors (`out/all-r4-*`):

| The game's loop while a read is pending | Today: how the 40 windows end; model time | First form | Rule |
|---|---|---|---|
| Back to back, two calls a round | 40 by error; 2.36 s | 3 by error, then none; 0.19 s | 3 by error, then none; 0.04 s |
| 60 rounds a second, two calls | 40 by error; 9.69 s | 3 by error, then none; 0.74 s | 3, then none; 0.09 s |
| 60 rounds a second, one call | 40 waiting; 11.46 s | as today: never reached | 3, then none; 0.82 s |
| 50 rounds a second, two calls | 40 waiting; 10.52 s | as today | 3, then none; 0.10 s |
| 30 rounds a second, two calls | 40 waiting; 10.75 s | as today | 3, then none; 0.14 s |
| 60 rounds a second, one call, the slower block | 40 waiting; 11.23 s | as today | 3, then none; 0.93 s |
| 10 rounds a second, two calls | 40 waiting; 12.62 s | as today | 3, then none; 0.34 s |
| 5 rounds a second, one call, the slower block | 40 waiting; 24.48 s | as today | as today: not reached |

- With one call a round every read takes two rounds of the loop by
  itself, on any image (a good image read that way: 61 reads, 122
  rounds). That is most of the rule's 0.82 and 0.93 s: 88 and 94 rounds
  for 41 reads, against today's 642.
- Today a read behind another costs 46,040 ticks (59 ms) back to back,
  and 189,271 to 223,730 ticks (0.24 to 0.29 s) at sixty rounds a
  second: the quarter second of step 6, or nine tries that take about as
  long.
- Reads of sixteen sectors (`out/all-r16-*`): the same picture. At sixty
  rounds and one call with the slower block: today and the first form 14
  windows, all waiting; the rule 3 by error, then none.
- In earlier quick runs that are not among the tables, the rule was
  reached down to 6 to 15 rounds a second, by the block's time and the
  calls a round; the first form only with two calls a round at sixty
  rounds or faster and the faster block.
- A good image gives the same counts and the same model time with and
  without the rule at every pace run (`out/good-*`).

### One failing sector among good ones

`out/single-*`. Where the lighter check passes it unsampled it is not
noticed at all (`out/single-45070-*`). Where a check meets it, the window
fails there after serving the sectors it had accepted; the next read
that follows opens the next window, which receives up to the same sector
and fails again, until the game's reads are past it.

| The game's reads | Failed windows for the one sector, at two places: today | With the rule | Card bytes today, at the two places | With the rule | The good image read the same way |
|---|---|---|---|---|---:|
| 121 reads of 1 | 17, 21 | 18, 22 | 2,348,281; 3,002,517 | 2,372,235; 3,028,019 | 471,148 |
| 61 reads of 2 | 9, 11 | 10, 12 | 1,409,689; 1,783,383 | 1,424,289; 1,808,885 | 471,148 |
| 61 reads of 4 | 5, 6 | 5, 6 | 1,189,511; 1,378,641 | the same | 716,912 |
| 15 reads of 16 | 2, 2 | 2, 2 | 830,131; 871,031 | the same | 716,912 |

- In reads of four and of sixteen the rule changes no count, and its
  word stays 0. In reads of one and of two it gives one window more (the
  word reads `21`: two windows counted, the row at one) and about one
  percent more card bytes. The windows go on in every one of these runs.
- Paced, the same holds: in reads of four identical counts at both paces
  run; in reads of one, 10 failed windows against 9 at sixty rounds and
  two calls, 7 against 6 at sixty rounds, one call and the slower block,
  where the rule's run took 246 rounds against today's 252.

### Short runs of failing sectors, read one sector at a time

| Image | Today | With the rule |
|---|---|---|
| Two failing sectors side by side | 19 windows, 18 failed, 118 reads served | 20 windows, 19 failed, 118 served; word `32`; the windows go on |
| Three side by side | 20 windows, 19 failed, 117 served | 20 windows, 20 failed, 50 served; word `43`; the windows end |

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
  sector failed nine times running. The reports cannot say whether one
  ever failed twice running.
- Sectors through the lighter check: 320,260; through the EDC: 64,686;
  sampled sectors that failed the EDC: 0.

So the path "a window is given up for an error" has never run on the
owner's console. From Test 99 on the report prints none of these rows;
they were left out for room.

How often games call while they wait [record]: in Evolution and
Evolution 2 a wait ended by the game's next disc call lasted 10.1 ms and
9.8 ms on average in Test 79, and 15.1 ms in Test 80
(`docs/toy-wire-stream-test-79.md:311`, `:348`;
`docs/toy-wire-stream-test-81.md:46-58`). That is about where the first
form stops being reached in the model, and well inside what the rule
reaches. No other game's pace is on record.

## The rule

### The text

In `toy_wire_rewind` (`src/loader/toy_wire_ahead.inc`), between the line
that clears `k->loose` and the line that sets `k->solid`:

    #if KUI_TOY_WIRE_SHUT
        /* Test 105: the sector to be accepted next has failed its check
         * again, and this time the low reader read all of it (the mark of
         * the rewind before stands at it): it fails as the card holds it,
         * and reading it once more cannot help. A window that holds no
         * sector for the game is given up here, not at its stall limit.
         * And the row of such windows: one more, or none if a sector was
         * accepted since the last of them (the address of the sector
         * accepted last then stands here). */
        if(why==KUI_TOY_WIRE_STOP_SECTOR && k->solid==A.verified+1u &&
           A.verified==A.first && !A.error) {
            k->head_fad=k->head_fad<KUI_TOY_WIRE_SHUT_AFTER?k->head_fad+1u:0u;
            k->report.shut=((k->report.shut&~UINT32_C(15))+16u)|k->head_fad;
            /* At three the disc is no source of windows for the rest of
             * the session: every request is then one the dispatcher does
             * not select, as on a disc whose data track is not raw. */
            if(k->head_fad==KUI_TOY_WIRE_SHUT_AFTER)C.suite_source=0u;
            A.error=true;
        }
    #endif

This is the prototype's text (`rule_prototype.py`), which every "rule"
table here was run with.

### What counts

- `why==KUI_TOY_WIRE_STOP_SECTOR`: this rewind is for a sector's failed
  check. While the mark stands only the seek calls the rewind, and with
  this reason; the term is there so that the condition reads as what it
  means.
- `k->solid==A.verified+1u`: the mark of the rewind before stands at this
  very sector. So the sector has failed twice running at least, and the
  stream cannot have taken over since (`:566-567`): every byte of the
  delivery that just failed came by programmed reads, each block checked
  by its CRC16. What failed is what the card holds, not what the wire
  did to it.
- `A.verified==A.first`: the window holds no sector the game has not
  been given (`A.first` moves on as sectors are given,
  `toy_movie_ahead.inc:457`, `:511`). It is a window just opened, or one
  that has handed over all it accepted. A window that still holds
  sectors is left as today: the game takes them while the window goes on
  trying. Without this term one failing sector among good ones cost two
  to five times today's failing windows
  ([the rejected forms](#two-forms-that-were-rejected)).
- `!A.error`: the window is not already given up for another cause.

A window that ends any other way does not count: by a block the card
cannot deliver, by the quarter second, by a read elsewhere, or at its
stall limit while it still holds sectors.

### The window is given up there

`A.error=true` makes the function return at its next line but one
(`if(A.error)return;`, today's line), and the window is given up by the
path that gives it up today after the ninth stall
(`toy_movie_ahead.inc:841-844`). The request goes to the plain path. So
on an image with such a sector the difference from today is this alone:
a window that holds nothing is given up at the second failed check
instead of the ninth, or instead of a quarter second later.

### The row

The reader keeps the address of the sector it accepted last (`head_fad`
in `struct toy_wire_keep`, `toy_wire_ahead.inc:80`), for the lighter
check: a sector takes it only if its address is that one plus one
(`:435`). A sector's address is 150 at least. **The row is kept in that
word:** 0 to 3 there say that no sector was accepted since that many
counted windows.

- At the reader's start the word is 0.
- A counted window makes 0, 1, 2 into 1, 2, 3, and an address into 0.
  So from the reader's start the third counted window ends the windows.
  After accepted sectors the first counted window only begins the row,
  and the fourth ends them.
- An accepted sector writes its address there, as today (`:481`). That
  ends the row, and no line is added where sectors are accepted.
- With 0 to 3 in the word no sector can take the lighter check: the word
  plus one is never an address. The first sector of every window takes
  the full check anyway.
- The statistics reset does not touch the word.

### At three

`C.suite_source=0u`: the disc is no source of windows any more.
`suite_raw` then answers no for every request, none is selected, no
window is opened. There is no new gate: every request takes the branch a
request takes today on a disc whose data track is not raw.

- For a request outside the verified title's movie files that is the
  path a read takes today when it does not follow another [code,
  `native_readahead_aux.c:611-661`].
- For the verified Toy Commander the low reader's separate path for its
  movie files goes with the flag too; its movies are then read by the
  plain path ([below](#the-verified-titles-movie-files)).
- The stores happen in the foreground only: the seek does not run in an
  interrupt (`:558`).
- The reader's start sets the flag again and zeroes the row
  (`native_readahead_aux.c:249`, `:259`). Measured
  (`out/restart-6-rule.txt`): after a new start the word is 0 and the
  flag 1; three more counted windows end the windows again.

**Why three, and the row begun at none.** Read one sector at a time,
one failing sector gives two counted windows and leaves the row at one;
two side by side give three and leave it at two; three side by side end
the windows [model, the tables above]. In reads of four sectors or more
a single failing sector, or two, counted no window at all in these runs.
So ending the windows takes three reads in a row that begin at failing
sectors with nothing accepted between them, beyond the one that begins
the row.

### The report's word

`shut`, a word in the reader's report block, in the place of `parity`: a
word that builds with the lighter check never write (`:486` is compiled
only without it). An anonymous union; no member of the block moves.

Bits 0 to 3: the row as the last counted window left it (3: no source any
more). From bit 4: counted windows. `33`: three counted, the windows
ended. `21`: two counted, the row at one. Like every counter of the
report it begins anew at the statistics reset.

### The statistics reset

The report's gesture zeroes the report's counters
(`toy_wire_reset(false)`), the word among them. It does not touch the row
or the flag. Measured (`out/gesture-2-rule.txt`, `out/gesture-4-rule.txt`):

- A reset between the second and the third counted window: the third
  still ends the windows. The word then reads `00000013`.
- A reset after the windows have ended: every counter and the word read
  0, the flag stays 0, no window is opened. A report that shows `ST` 0
  beside `SRC` 0 on a raw disc says: the rule acted before these
  statistics began.

### Why it cannot act on a good image

Each counted window needs a sector that fails the window's check after
it was read whole from the card by blocks whose CRC16 agreed. A byte
damaged on the wire fails the CRC16, not the sector's check, and the
block is read again [code]. And three such windows must follow each
other with no sector accepted between them.

- The model's own scenarios (468,386,124 checks) pass with the corrected
  rule compiled in, and its word is 0 at every step of every one of them
  (`whole-test-corrected.txt`). They include sectors damaged on the
  wire, an image without parity, a block stored wrong once, and a block
  nothing can read. The line-for-line comparison of the log with today's
  was made for the first form and for the form without the third term
  (245 lines, equal), not for the final form.
- Damaged card blocks on a good image (`out/crc-good-*`): one window
  given up for an error, the same with and without the rule; the word 0.
- The good image: the same counts with and without the rule at every
  pace run.
- The rule now acts at a sector's second failed check, where the first
  form waited for the ninth. The console's reports show 211 failed
  checks and cannot show whether any was a second one. By the code it
  cannot be on a good image; the new row's `ST` on the three games is
  the console's check of that.

### What it does, by image

| Image | Today | With the rule |
|---|---|---|
| Good | Windows as measured in Tests 77 to 104 | The same, to the byte in the model |
| Every sector fails as stored | Every read that follows another opens a window that fails: nine tries, or a quarter second where the game's calls are further apart | The first three such reads: two tries each. Then the plain path for the session. Below about ten calls a second: as today |
| A failing stretch among good sectors | Failed windows while the reads come up to it, as for one failing sector; then one for every read that follows another inside it; windows again behind it | The same on the way to it; inside it the fourth counted window ends the windows for the session, behind the stretch too. In reads of sixteen a stretch of 40 did not end them |
| One failing sector among good ones | None where no check meets it; else 2 to 21 failed windows by the reads' size, each time the game's reads pass it | The same, or one window more (reads of one or two sectors). The windows go on |
| A sector damaged on the wire, a block the card cannot deliver | Read again; at worst the window is given up at the stall limit | The same; not counted |

### The verified title's movie files

The model's fixture is the verified Toy Commander (PAL, by its program's
length), whose movie files have a path of their own in the low reader.
That path checks each sector's EDC itself, and a request whose sector
fails there is begun again on the plain path [code:
`toy_resume_verify.inc:49`, `:200-206`]. With a movie file laid over the
failing track and played by 13 refills of 13 sectors (`out/movie-*`):

- Good image: one window, all 13 refills served from it, 573,971 card
  bytes; the same with and without the rule.
- Every sector failing, today: 13 windows opened and given up, 581
  programmed blocks, 1,169,840 card bytes, 325 polls of the game. Each
  refill goes three ways: the window fails, the movie path fails at its
  own check (13 of 13), the plain path delivers.
- With the rule: 3 windows, 17 blocks, 516,156 bytes, 60 polls; the
  movie path fails 3 times and is not chosen once the disc is no source.
  Data exact in both.

How that movie looks on a console either way is not established.

### What the rule does not bound

- **A failing sector among good ones, and the way to a failing
  stretch.** The windows that fail on the way hold sectors, and are left
  as today: 2 to 21 failed windows by the reads' size [model], each time
  the game's reads pass the sector. An image with many such sectors far
  apart pays that at each of them
  ([decision 4](#decisions-for-the-owner)).
- **A game that calls the disc rarely while it waits.** The second check
  needs the sector read whole by programmed reads, 5 to 7 blocks at one
  or two a call. Below about ten calls a second the quarter second ends
  the window first, uncounted. That game pays a quarter second a read on
  such an image, as today. The new row's `WT` shows it.
- **The lighter check.** After one failed sample it is off for the
  session, as today.
- **Scope in time and place.** The rule holds for the session and the
  whole disc, not for one track or one stretch.
- **The data.** Nothing changes in what the game is given, on any image.

### Two forms that were rejected

- **The first form** (commit `f0fe8b99`): a window counted when it is
  given up at its stall limit, the ninth try, and not given up earlier.
  At the model's own pace it ends the windows after three (138
  programmed blocks, 27 failed checks). Paced, it was reached only with
  two calls a round at sixty rounds a second or back to back. In the
  other six paces run every window ended waiting and every count was
  today's.
- **Given up at the second failed check whatever the window holds** (the
  rule without `A.verified==A.first`). On one failing sector among good
  ones it opened far more failing windows than today: in reads of four,
  15 failed windows against today's 6 and 1 at two places (2,166,015 and
  2,206,515 card bytes against 1,378,641 and 898,042); in reads of one,
  58 against 21 (6,217,991 bytes against 3,002,517), and paced 45
  against 9. Those tables were not kept; these totals are what is
  recorded of them.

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
  stamp (`Makefile.vmu-native-toy-suite:924`) names both new switches,
  so that a change of either builds anew.
- The round's recipe is Test 104's (`switches.txt`) with
  `TOY_WIRE_SHUT=1`.
- With the switch off the source builds Test 104's delivered file byte
  for byte. The files changed are the test modules' own
  (`include/kui/toy_wire_report.h`, `src/loader/toy_wire_ahead.inc`,
  `src/loader/toy_suite_report_save.inc`, the recipe); no shared reader
  source is touched, and `make test-toy-test-switches` passes unchanged
  [build, on the first form's trees].

### Commit 1: the rule

The one behaviour change.

`include/kui/toy_wire_report.h`, ahead of the report's struct:

    #ifndef KUI_TOY_WIRE_SHUT
    #define KUI_TOY_WIRE_SHUT 0
    #endif
    #if KUI_TOY_WIRE_SHUT && !KUI_TOY_WIRE_CLEAN
    #error "Test 105 keeps its word where CLEAN builds keep none, and its row where they keep the address accepted last"
    #endif
    /* Test 105 (SHUT): windows that held nothing and were given up one
     * after another at a sector that failed its check when the low reader
     * read it, with no sector accepted between them, after which no
     * window is opened. */
    enum { KUI_TOY_WIRE_SHUT_AFTER = 3 };
    _Static_assert(KUI_TOY_WIRE_SHUT_AFTER >= 1 && KUI_TOY_WIRE_SHUT_AFTER <= 15,
                   "the row is kept in four bits of the report's word, and below any sector's address");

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

`src/loader/toy_wire_ahead.inc`: the rule's text [above](#the-text), and
the comment at `head_fad` in `struct toy_wire_keep` says the word's
second use (0 to `KUI_TOY_WIRE_SHUT_AFTER`: the row).

Nothing else: no line in `toy_ahead_write`, in `toy_wire_sector`, in
`toy_ahead_begin`, in `toy_movie_ahead`, in the dispatcher or in the
statistics reset.

With it, in the same commit: the host scenarios, a target that runs the
wrong versions against them (as `toy-wire-whose-mutation-check` does for
Test 104), both under "What the build must show". Commit 1 alone still
reports `TEST 104`; it is never delivered by itself.

### Commit 2: the test number and one report row

No change in what a game gets.

- The recipe's test number: the next free one, 105 if this round is
  built before any other of this reader (`TOY_WIRE_TEST := 105` under
  `TOY_WIRE_SHUT`, ahead of `TOY_WIRE_WHOSE`'s line).
- One row behind `CD TF A B`
  (`src/loader/toy_suite_report_save.inc`), six values, which is the
  most `toy_report_short` prints:

      CD E OW ER WT BAD ST SRC

  | Value | Holds |
  |---|---|
  | `OW` | Windows opened for ordinary reads (`other_windows`) |
  | `ER` | Windows given up for an error of any kind (`drops[KUI_TOY_WIRE_DROP_ERROR]` plus `stats.abandoned`) |
  | `WT` | Windows dropped because the request waiting for them saw no growth for a quarter second (`drops[KUI_TOY_WIRE_DROP_WAITING]`) |
  | `BAD` | Sectors that failed their check (`check_bad`) |
  | `ST` | The rule's word (`shut`) |
  | `SRC` | 1 while the disc is a source of windows; 0 once the rule has ended that, or if it never was one (`suite_source`) |

  `WT` stands where the first form had the failed samples (`LB`): it is
  the count that shows a game calling too rarely for the rule.
- `ER` is not exact. It adds two counters kept for two moments, and the
  model shows one window counted by both, with damaged card blocks
  (`out/crc26-all-*`: 4 windows, `ER` 5). The independent read adds that
  `stats.abandoned` has a second place where it is counted and that a
  window in error can be cleared without a count in three places (its
  line numbers are under [The independent read](#the-independent-read);
  I did not check them). In every run with failing sectors alone `ER`
  was the windows given up. `ST` and `BAD` are the rule's own evidence.
- `tools/toy_cdda_report.py` reads the row and says it in words, and
  still reads Test 104's reports. The report's fit check gets the row;
  its fixed expectations of the last rows become conditional on the
  switch.
- The worker only: the auxiliary, both low readers and the stage's own
  objects are commit 1's byte for byte.

### Commit 3: the forced launch's build

A test-only switch, `TOY_WIRE_SHUT_CONTROL` (refused without
`TOY_WIRE_SHUT=1`), 0 by default and 0 in the delivered main file:

    if(KUI_TOY_WIRE_SHUT_CONTROL || raw[15]!=1u || !kui_sector_edc_valid_at(raw,lba+150u)) {

in `toy_wire_sector` (`toy_wire_ahead.inc:468`), and the row's label
`CD EC OW ER WT BAD ST SRC` in that build. Every sector that takes the
full check is answered as failed, as on an image whose sectors fail as
stored. No sector is ever accepted. The image's data is good, so what the
plain path then reads is right. On the model
(`out/control-good-r4*.txt`), at its own pace and at two paces of the
game's calls: 3 windows, 3 given up for an error, none waiting, 6 failed
checks, the word `33`, the flag 0.

With the switch off the module is commit 2's, byte for byte [build, the
first form].

### Room

**Not measured for the corrected rule.** The four scratch builds started
for it, the unchanged Test 104 source among them, all stopped with an
error while run side by side; the cause was not looked into and they
were not repeated, by the owner's instruction. What follows is the first
form's [build] (`prototype-builds.txt`, `compare-functions.txt`), at
Test 104's label. The corrected rule differs from it by one comparison
and one more store in the same function.

| Place | Test 104 free | First form, with its row | Test 105 as built |
|---|---:|---:|---:|
| Auxiliary, main code | 416 | 344 (the rule: 72 bytes) | 348 (68 bytes) |
| Auxiliary, front page | 2,600 | 2,600 (not touched) | 2,600 |
| Kept block | 8 | 8 (the word is in `parity`'s place) | 8 (not measured apart) |
| Private stack | 1.61 times | 1.61 times | 1.61 times |
| Worker | 1,600 | 1,504 (the row: 96 bytes) | 1,504 |
| Report text | 181 places at the widest | 102 (910 of 1,012) | 102 |

The round's build measures every row anew and records it. Study B2's
round 1 counts on the worker's room after this row if this round goes
first ([study](cdda-group-b-exit-study.md), "The reader").

### What the build must show

**Every new switch off.** Test 104's delivered file, byte for byte, at
its label (353,068 bytes, SHA-256
`b2e4db4ae0699638108d8b05f1bc309866b1985ba5e62435a913ed84ff4b28f2`).

**Commit 1 beside Test 104, at one label.**

- Both low readers, the VMU profile and the worker: equal in every byte.
- The auxiliary, function by function
  (`docs/evidence/cdda-background-test-103/compare_linked.py`):
  `toy_wire_rewind` differs and no other function's instructions do. Its
  constants, its exports and its context are equal. (First form: 81
  functions, the one changed from 164 to 236 bytes, 63 others moved by
  72 bytes.)
- The flag's uses in the auxiliary as compiled: set at the start, asked
  in `suite_raw`, cleared in `toy_wire_rewind`, and nowhere else.
- Room: every row of the table above, measured.

**Commit 2 beside commit 1.** The auxiliary equal in every function. The
worker: the report's one function (`toy_report_wire`) and the row's
text; its other functions equal.

**The model on the computer.** New scenarios in
`tests/test_toy_wire_integration.c`, on a track some of whose stored
sectors fail their check, with the game's loop paced where the row says
so. Each checks every request's data, and the counts the study measured:

| Scenario | Must show |
|---|---|
| Every sector failing by a stale EDC, and by another header address; reads of 1, 2, 4 and 16 sectors | Three windows, two failed checks each, then none; the word `00000033`; the flag 0; afterwards no programmed block of a window |
| The same with the loop at sixty rounds a second and one call a round, and at ten rounds with two | Three windows given up for an error, none waiting; `00000033`; the flag 0 |
| 40 failing sectors behind good ones; reads of 4 | The windows end inside the stretch (`00000043`); none behind it |
| The same in reads of 16 | `00000021`; the flag 1 |
| One failing sector at the four places of `out/single-45*`, reads of 4; and in reads of 16 | The same counts as with the switch off; the word 0; the flag 1 |
| One failing sector in reads of 1 and of 2 | One window more than with the switch off; `00000021`; the flag 1 |
| Two failing sectors side by side, reads of 1 | `00000032`; the flag 1 |
| Three side by side, reads of 1 | `00000043`; the flag 0 |
| Two failed windows from the start, then good sectors | `00000022`; the flag 1; windows serve again |
| Three reads in a row from the start on failing sectors, then good ones | `00000033`; the flag 0 at the third |
| Good reads, then the game reads on inside a failing stretch | `00000043`: the first counted window only begins the row |
| The statistics reset between the second and third counted window, and after the third | `00000013`; afterwards all counters 0, the flag 0, no window |
| The reader started anew after the windows ended | The word 0, the flag 1; three more counted windows end them again |
| The verified title's movie over a failing track | Three windows, then the plain path; data exact |
| A good image, at the model's own pace and paced | The same counts as with the switch off |
| Damaged card blocks on the failing image, so that a window reaches its stall limit by them | That window is not counted; the windows end one window later |
| Damaged card blocks on a good image | One window given up for an error; the word 0; the flag 1 |

The model's existing scenarios pass with the switch on, with the same
log as with it off, and the word is 0 in every one of them.

**Wrong versions**, each told apart by a scenario above. Two were run on
the corrected rule (marked); the others are reasoned from its tables and
are for the round to run. The first form's fifteen were run on the first
form (`wrong-versions.txt`, 13 told apart).

| Wrong version | Told apart by |
|---|---|
| Counted at the stall limit, not given up early (the first form) [run] | Every sector failing, at sixty rounds a second and one call a round: 40 windows waiting |
| Without "holds nothing" [run] | One failing sector, reads of 4: more failed windows than with the switch off |
| Without the mark of the rewind before | Every sector failing: three failed checks, not six; and the model's own scenarios with sectors damaged on the wire: the word not 0 |
| Without the give-up | Every sector failing: one window and its tries, not three windows of two |
| The limit at two; at four | Two failed windows, then good sectors; every sector failing |
| The row begun at one over an address | Two failing sectors side by side, reads of 1; good reads, then inside a failing stretch |
| The row not ended by an accepted sector | One failing sector, reads of 1: the word `22`, not `21` |
| The flag not cleared; set to another value than 0 | Every sector failing: a fourth window |
| The word's count stepped by one; the word without the row | Every sector failing: not `00000033` |

Two terms no run of the reader can tell from the rule, and they are not
on the list: `why==...` (the mark implies it) and `!A.error`.

**The report.** At its widest it holds every CD row and its end mark,
with and without the movie rows, by the fit check. The tool reads the new
row and reads Test 104's console reports as recorded.

**Linked, on the delivered file.** As Test 104: `toy-wire-linked-check`
with both stack audits; `tools/check_native_test_vga.py` and
`make test-game-vga`; `toy-wire-package-test`; the loader's fix-up run
over the built image (`tests/test_toy_cdda_page_relocate.c`); the
installed K-UI's admission of the module;
`python3 tools/check_gui_lines.py --installed-has 72ffad13`; Main merged
first if it has moved from `31279870`. One independent read of the
commits against this spec before packaging; it is also the corrected
rule's first.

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
- A blank `KUI/SURVEY/STREAM.TXT`, listed in the inventory as a report
  file and not as software; README.txt, INVENTORY.json with the changed
  and retained files, SHA256SUMS.txt. No KUP, no bank, no user data.
- The README tells the owner to confirm first that Diagnostics' first
  line reads K-UI build `8e1161da2808`, and to boot cold from the CD.

### Console test

The decisions it answers: does the reader with the rule leave the games
as Test 104 left them? And, with the forced launch: is the rule reached
at a real game's pace of calls, and does a window that is given up, which
no console run has had, come out as the model says?

- **Three games**, by the owner's rule of 5 December for a round whose
  comparisons show the shared paths unchanged
  (`docs/accepted-progress.md`): POD SpeedZone, Toy Commander (PAL, a
  real VMU in A, nine or ten minutes; it is owed its first run on Test
  104's code as well), and one ordinary game. Virtual VMU Off,
  Background loading New (X), CD music On. A first launch and a repeat
  launch of each, with K-UI-to-bootstrap and bootstrap-to-game noted
  apart, and the report saved. The record names the K-UI build, the
  module's path, its build and its payload CRC.
- What counts: each starts and plays as before by ear and at its speed;
  no ring runs dry; no play refused or lost; no first error; rates
  inside Test 104's. In the new row: `OW` above 0, `ER` 0, `ST` 0, `SRC`
  1. `BAD` may be above 0 (sectors damaged on the wire and read again,
  as in Tests 68 to 84), and `WT` may be a few (14 in 3,621 windows
  before).
- **The forced launch**: one game with the `FORCED/` file, a few
  minutes, the report saved. Best a game whose disc calls are on record,
  Evolution or Evolution 2. Expected by the model: the game starts and
  plays, with its music; its loading may be slower than usual (no
  read-ahead). The row, under the label `CD EC`: `OW` 3, `ER` 3, `WT` 0,
  `BAD` 6, `ST` 33, `SRC` 0.

| The owner sees, the report shows | It means | Then |
|---|---|---|
| The three as Test 104; `ER` 0, `ST` 0, `SRC` 1 | The rule changes nothing where images are good | Test 105 is the baseline |
| A game's row shows `ST` above 0 with `SRC` 1 | A sector failed its check twice running, read whole the second time, and the windows went on | A diagnosis (strongest model, max): on a good image the code should not allow it. If the image has such sectors, decision 4 is then the question |
| A game's row shows `SRC` 0 on a disc that had windows in Test 104 | The rule ended the windows on that image | The same diagnosis before anything is concluded |
| `ER` above 0 with `ST` 0 | Windows given up for another cause (the card, the stream) | A diagnosis from the report; `CONTROL/` on that game first |
| The rates are clearly worse and the row is as expected | The moved code costs more than Test 104's move did | `CONTROL/` on two games before anything is concluded |
| Forced: the row as expected, the game plays | The rule is reached at that game's pace, and the give-up path works on the console | Nothing further; the `FORCED/` file is not kept on the card |
| Forced: `OW` a few above 3, `ST` 33, `SRC` 0 | Some windows ended for another reason before their second check | No fault; the counts say which |
| Forced: `OW` and `WT` rise together, `ST` 0, `SRC` 1 | That game calls too rarely for the rule; each window ends by the quarter second, as today | The rule needs a second way in for such games; a study before any change |
| Forced: the game hangs, or its data is wrong | Today's give-up path fails on the console. That would be so without the rule as well | A diagnosis (strongest model, max); the rule then matters more, not less |

## Decisions for the owner

1. **Give a window up at the second failed check, as specified, or keep
   the first form?** The first form changes less: it only counts, at the
   ninth try. But it was not reached in the model wherever the game's
   loop came round fifty times a second or slower, or made one call a
   round, and the two games on record call about that often. **My
   recommendation: as specified.** It is the form that acts at every
   pace run but the slowest, and it changes nothing for a window that
   holds sectors.
2. **For the session, or a way back?** As specified, the windows stay
   ended until the game is launched anew. The cost: on an image that is
   good except for a stretch in which enough reads in a row begin, the
   rest of the session has no read-ahead (`out/three-starts-*.txt`: 37
   reads served from a window today, none with the rule). A way back
   would try one window again after a growing number of reads. It needs
   more state, more code in the auxiliary and tests of its own; it was
   not prototyped. **My recommendation: for the session.** It is what
   the plans owe, it is the least code, and the new row shows whether
   the rule ever acts in ordinary play.
3. **The forced launch?** One more commit, one more file in the ZIP, one
   launch. **My recommendation: yes.** After the independent read it is
   the only console proof that the rule is reached at a real game's
   pace. The three games cannot reach it.
4. **Later, only if the new row shows it: a bound for a failing sector
   among good ones.** The rule leaves that case as it is today. Two ways
   would bound it: a count of all such windows in a session, in a row or
   not; or keeping the place of the sector that failed and ending the
   next windows short of it. Neither was prototyped. **My
   recommendation: neither in this round.** No image of that kind is
   known, and the new row shows one at once (`ER` rises while `SRC`
   stays 1).
5. **Later, only if such images turn out to matter:** reading an image
   whose sectors fail as stored through the window, with the block
   checksums alone. A different design (nothing could be rebuilt from
   parity there, by the decision of 29 November). No recommendation
   before an image shows up.
6. **Optional: a small tool for the PC** that counts, for each image in
   a folder, the sectors whose EDC does not agree or whose header
   carries another address. **My recommendation: only if the new row
   ever reads other than `ST` 0.**

Which round is built first, this one or study B2's round 1, is the
owner's too. Neither needs the other. **My recommendation: this one
first.** It is small and module-only, it gives Toy Commander's owed run a
place, and its row would then be in every report of B2's new discs. If
new games matter more to the owner right now, B2's round 1 can go first
without loss.

## Not established

- That any image in the owner's library has a sector that fails as
  stored, or how common such images are anywhere.
- Anything on a console. Nothing was built for one.
- For the corrected rule: its size, the room it leaves, the function
  comparison, the linked checks, the report's fit, and its wrong
  versions beyond the two run. The first form's are measured.
- The line-for-line comparison of the whole test's log, for the final
  form.
- An independent read of the corrected rule. The first form had one.
- How often games call the disc while they wait. Two games are on
  record. The model's paces say which way a window ends; they are not
  console times.
- That a window given up for an error comes out on the console as in the
  model. It has never happened there.
- How many windows a failing sector among good ones costs on a console.
- What moving the auxiliary's functions by the rule's bytes does to
  timing. Test 104 moved the main code by 400 bytes and no rate moved;
  the three games' rates are the check.
- How the verified title's movies look on an image with failing sectors.
- Why the scratch builds of the modules stopped
  ([Room](#room)).

## Left out on purpose

- **Two earlier forms of the first rule** with a word or a gate of
  their own (`compare-functions.txt`): 120 and 132 bytes and more
  functions changed.
- **A count of windows not opened** after the rule has acted. It needs a
  gate.
- **A second way in for games that call rarely**, counting windows that
  end waiting without having grown. Not prototyped; the forced launch
  and `WT` say whether it is needed.
- **The way back**, **a bound for a failing sector among good ones** and
  **reading such images through the window** (decisions 2, 4, 5).
- **State by track or by stretch.**
- **The old rows** of Tests 77 to 98. The one new row carries what this
  rule needs.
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

One read of commit `f0fe8b99` against the code, by a reader that had not
seen the study's reasoning. Its report is not in the repository; what it
found and what was done:

| Finding | Checked by me | Done |
|---|---|---|
| The first form is not reached by a game that calls about once a frame: the quarter second of `toy_wire_stay` ends each window before its ninth try | Yes: in the code, and in the model once the scenario had a clock | The rule now acts at the second failed check and gives the window up there |
| The text and the code did not say the same about how the row begins | Yes | The row begins at none over an address; said exactly under "The row" |
| "(or the track's sectors not Mode 1)" is wrong: the plain path refuses such a sector | Yes, `src/core/retail_cursor.c` | Removed. The other real kind, another header address, was found and run |
| The report fit check holds fixed expectations of the last rows (`tests/test_toy_cdda_report_whose.c:102`, `:109-110`, `:123`) | No | Commit 2 makes them conditional |
| `toy-wire-host-tests` already stops at `tests/test_toy_wire_report.c:423` on today's source with Test 104's switches | No | The round runs it on the untouched source first and records what it finds |
| The flag can be 2 (`toy_movie_iso_stage.inc:193`) | No | `SRC` is printed as a number; the round's read confirms what this recipe can set |
| `stats.abandoned` is also counted at `native_readahead_aux.c:1791`; a window in error can be cleared without a count by the audio's yield (`toy_cdda_aux_card.inc:265-273`), a failed request (`toy_movie_ahead.inc:637`) or a port fault (`:781-783`) | No | `ER` is described as not exact |

The corrected rule has had no independent read. The round's read before
packaging is its first.

## Effort for the next steps

| Step | Effort |
|---|---|
| This study and spec | strongest model, max (done) |
| The commits and their checks, from this spec | high |
| The independent read before packaging | high |
| Packaging, the record, the delivery | medium |
| Reading the console result | medium if the three are as Test 104 and the rows are as expected; strongest model, max for a diagnosis if anything differs |
| Ultracode | off throughout |

## Evidence

`docs/evidence/cdda-edc-study-2026-12-05/` (`README.md` first): the
console tables, the model's 126 tables for the corrected rule and their
totals, the prototype tool, the whole test's result for the corrected
rule, and, for the first form only, its builds, function comparisons,
linked checks, log comparison, report fit and wrong versions.
