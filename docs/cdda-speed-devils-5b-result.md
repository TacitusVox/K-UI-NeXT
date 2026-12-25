<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Fix 5b: the console result (Speed Devils US, 8 December 2026)

Status: **diagnosis, 8 December 2026. Documentation only: nothing was built
and nothing new was run.** It reads the owner's first run of the CD music
reader `5aeb3aa09710`
([spec](cdda-speed-devils-5b-spec.md), [delivery](cdda-speed-devils-5b-delivery.md)).

Read on the session model at max effort. Two agents read the music and the
textures, and a third and fourth checked each reading independently,
trying to refute it. The strongest model was not used: that needs the
owner's go-ahead. Evidence: `docs/evidence/cdda-speed-devils-5b/console-2026-12-08/`.

Tags:
- [console]: the owner's words, photos and report file;
- [code]: this repository's source;
- [program]: Speed Devils' machine code, read privately on the computer
  (no game bytes are in the repository);
- [record]: earlier docs;
- [inference] and [estimate].

## The result

The owner, 8 December 2026 [console]: "Didn't seem to play any music.
Also, the textures are really screwed up in the main menu...though it seems
they're fine in game. See what you can do, or if you'd recommend putting
this on a "shelve" list and continuing on with the other games, while we
have Fable tackle the games we're having trouble with"

- **Two photos** [console]:
  - Select Car: the Bel Ray car's texture is coloured noise;
  - Select Track: the track preview is garbled;
  - the menus' text is drawn correctly on both.
- **Races load and play.** That was 5b's question, and the answer is yes
  for the races played. Under S, with the same lease and no edit, every
  race hung as it loaded ([S result](cdda-d1-s-result.md)). So the edit ran
  [inference]: the stage's `MEMORY FIT` line was not photographed.
- **The report file**, slot 004: build `5aeb3aa09710`, Speed Devils US
  [console]. Slots 000 to 003 are older launches with no report saved.
- **Not sent:** the Diagnostics first line, which races were played, and
  whether the photos were taken before or after the first race.

## In short

- **No music: not caused by 5b.** The reader loses its SCI route at the
  game's second mode change, on the way to its menus, and nothing puts it
  back. From then on the music's card stream is refused every time. S had
  the same fault, but S's runs saved no report and nobody reported its
  menus' music ([1](#1-why-no-music)).
- **The menu textures: the cause is not established**
  ([2](#2-the-menu-textures)).
  *Corrected 25 December 2026:* the cause is known. With the reader's 284 KB
  taken out, the 128 KB block that the pictures pass through no longer fits.
  5b's channel 0 cut is ruled out. The first menu visit is hit as well as
  the menus after a race. Checks 1 to 5 are not needed any more
  ([study](cdda-speed-devils-music-study.md)).
  - 5b's channel 0 cut is unlikely to be the cause, but it is not ruled
    out.
  - The menus after a race are the likelier place. No lease run reached
    them before 5b.
  - One answer from the owner, with no build, separates these.
- **Recommendation: shelve Speed Devils with CD music On**
  ([4](#4-what-can-be-done-the-owner-decides)). It is playable with CD
  music Off, without its CD music. Getting it right with CD music On needs
  a new reader change for the music and two to four more console rounds.
- **Three earlier records are corrected** ([3](#3-what-this-corrects)).
  One correction matters for H2: its games may need the same music fix.

## 1. Why no music

### The report [console]

| Row | Value | Meaning |
|---|---|---|
| CD P | 2 PLAY, 0 ended, 92 laps | The game asked for music twice |
| CD O | off, reason none; 0 key-ons; 0 KiB | The output never started. Under 1,024 bytes reached its ring (KB counts bytes ÷ 1,024) |
| CD C | 0 blocks handed on; 2 by programmed transfers; 2 waits | The stream never began. Two blocks were read the slow way, probably one for each PLAY |
| CD C DCL | 12,972, ERR 0 | Streams refused, with no error recorded |
| CD C HB | 12,974 card heartbeats | DCL = 12,974 − the 2 waits: every heartbeat that wanted music was refused |
| CD T, CD TF | 0 streams with a timer, 2 without; TMU1 running, TMU2 with its interrupt bit set | Both timers barred (see below) |
| CD E | 2 read-ahead windows, 0 sectors failed | Most likely the timer row's two streams; the code does not pair them one to one |

### The chain [code, program]

1. **The refusal** (`src/loader/toy_cdda_aux_card.inc:149-167`). The
   take-over is refused unless the reader's `armed` word is 0x10. The first
   error is kept only when that gate is open. ERR 0 with 12,972 refusals
   means the gate was shut every time: `kui_wire_start` was never reached.
2. **The gate** (`src/loader/retail_async.c:283-327`). `hook()` sets
   `armed` to 0x10 only while the reader's SCI route is whole: its cookie,
   the game's vector base, and both slots VBR+0x25C and +0x260 holding the
   reader's entry. Otherwise `armed` is 0 and the SCI level stays 0.
3. **What empties the slots** [program, US]. Each mode change (`8C01D8E0`)
   runs the system start `8C01D6E0`. Its first call (`8C01D704` →
   `8C0E196C`) clears ICR and the interrupt priorities IPRA, IPRB and IPRC.
   It then
   calls `8C0F9410`, whose loop (`8C0F956A`–`8C0F9586`) writes the default
   handler `8C0F98F8` into VBR+0x1C8 to +0x2C0. That covers both SCI slots.
4. **The route is bound once** [code, program]. The stage binds it at the
   game's heap call (`8C01D726`), which runs only in the first system start
   (flag `8C0D0650`). Every later mode change empties the slots again and
   skips the heap call.
5. **Nothing binds it again** [code]. On a lost route the resident only
   lowers the level (`src/loader/retail_async.c:1825-1837`). The one table
   re-arm (lines 205-246) is the Windows CE reader's.

**When.** The route lasts from the bind, in the first system start (mode
6), to the second mode change (mode 5), before the menus [program]. Both
music take-overs came after that. The two read-ahead windows need the
route, so they ran before it [code]. Whether they served the intro movie
was not established.

**There is no slower path** [code]. Programmed transfers only bring the
card to the segment's next block (`toy_cdda_aux_card.inc:186-226`). Once
the low reader stands behind that block, every heartbeat goes straight to
the refused take-over. So the music stops for good, not thinly.

### The timers [console, program, code]

- **TMU1** is the game's own free-running counter. The first mode change
  starts it (`8C0A3A80`, called at `8C01D912`), and nothing stops it.
- **TMU2** has its interrupt bit set (TCR2 0x0020) but is stopped.
  [inference] This is most likely left by K-UI's own uptime timer
  (KallistiOS runs it on TMU2, `src/dreamcast/sci_async_probe.c:34`), not by
  the game. POD SpeedZone shows the same word.
- **The timer rule bars both.** That is not a second blocker. POD
  SpeedZone had the same row and no timer, and played 152 s of music
  [record: Test 104's console reports]. Without a timer only Test 101's
  fixed wait is skipped.

### Not caused by 5b [code, record]

- **No music, wire, hook or route source changed** from S (`8e900dc4`) to
  5b (`5aeb3aa0`). Apart from documents, tests and tools, the changes are:
  - the memory-fit files and the stage's two calls;
  - the RAM-map diagnostic's code, which only its own recipe compiles;
  - the Makefiles and the reader-inputs record.
- **5b's workers differ from S's only in the build label**
  ([delivery](cdda-speed-devils-5b-delivery.md)).
- **S's result already recorded the lost route.** It did not see the
  effect: S's runs hung at the first race load, and no report was saved.
- **The music path did not garble the textures.** It wrote under 1 KiB,
  into its ring in the sound chip's memory (`0x015000`).

### The fix, F1 (not built)

- **What.** In the CD music reader's auxiliary, put both slots back when
  all of these hold:
  - the cookie and the vector base are the reader's own;
  - both slots hold exactly the default that the bind found there;
  - no interrupt visit, loan or hook is active.
- **How, in order:**
  1. mask interrupts;
  2. write the entry into both slots;
  3. write each slot's cache line back (the slots sit in different 32-byte
     lines);
  4. read both back uncached;
  5. only then call `hook()`, which raises the level.
- **Never touch** a slot that holds anything else, such as a game's own
  SCI handler.
- **Room** [estimate]: about 50 to 80 bytes in the auxiliary's front page,
  which had about 2,600 free in S's linked maps. It needs no resident or
  worker room.
- **Reach** [code]. F1 brings back more than the music: the route also
  gates the read-ahead windows and the resident's own paths for the game's
  reads (`src/loader/retail_async.c:789-794`, 1509, 1549).
  - Under S and 5b, Speed Devils' menus and race loads ran with the route
    lost.
  - With F1 they would run with it whole, which has never been run with CD
    music On.
  - So F1 is one behaviour change with its own console round: menu, race,
    menu, on the same K-UI.
- **Which games it touches:** those whose SDK refills its vector table
  after the heap call. How many of the 426 programs do that was not
  counted.
- **A possible glitch after F1** [program, inference]. Each system start
  restarts TMU0 (`8C0E0D54`), and the music player's clock is TMU0's count.
  A play that stands across a mode change may jump ahead. The 92 laps may
  come from this, but that is not shown.
- **Other places considered:**
  - the shared resident: it has no free bytes, and every reader would
    change;
  - a game patch in the stage: a title-specific opt-in, against
    AGENTS.md's shared-mechanism rule.

  Neither is recommended.

## 2. The menu textures

### What changes with 5b [program]

- **Only the allocator reads the two edited words** (`8C01E11E`, `8C01E124`,
  `8C01E12A`, `8C01E132`). Channel 1 is taken only at a race start
  (`8C0209D4`).
- **Before any race,** 5b differs from S in two things:
  - channel 0 is 2,048 bytes smaller;
  - every later block in the pool sits 2,048 bytes higher.
- One caveat: the attract demo may run a race before the first menu visit.
  Its path (`8C0230CC`) was not resolved.
- **After a race,** the channel 1 cut makes the largest free block
  smaller [inference, from the study's layout]:
  - about 11.45 MB after a race under 5b;
  - about 11.71 MB after a race, unedited;
  - about 11.60 MB before the first race, with the lease.

  So a menu that needs between 11.45 and 11.60 MB at once would fail only
  after a race under 5b. Whether the menus ever need that much was not
  read: it would take several of the 2D menu engine's blocks at once. No
  lease run reached the menus after a race before 5b.

### Channel 0 at boot still fits [program, inventory, inference]

- **The count:** 334,720 bytes of fixed pieces, 54,933 of dictionaries,
  480 for the camera file and 68 bytes for each of 195 skins come to
  403,393.
  - About 14,350 to 14,400 bytes are left under 5b, and about 16,400
    unedited.
  - The camera file, `MODECAM.BIN`, is 488 bytes: 8 + 96 × 5. It gives
    exactly 480.
- **The skins.** The 195 is still an inference: the car file is not local.
  The 12 cars' files give 22.6 to 27.2 bytes per `.SKN` file.
- **A correction to the 5b spec.** Its inputs, 1,460 bytes per car and at
  least 12 per skin, allow at most 407 skins, not 404. At 407 skins the cut
  would leave channel 0 short by 62 bytes. The skin files point to 195,
  far below either bound.

### Who takes from channel 0 after boot [program]

- **No statically reached code does.** The current channel is 0 from boot
  until the first menu ends. Every menu loader that takes pieces names its
  own channel:
  - the car model and its skin (`8C08016E`): the car channels (slot + 4, or
    8);
  - the 3D menu data (`8C0188A0`): channel 3;
  - the texture files (`8C017BD6`, `8C0580BA`): channel 10, which is a
    plain allocation from the pool;
  - the scratch routine in menu states: a plain allocation.
- **After a race** the current channel stays 1, the block given back.
  Channel 0 is never current again.
- **Not excluded.** Over 150 indirect calls are unresolved. They include the
  camera-record callbacks that `MODECAM` installs (`8C02DF00`, `8C02FE54`,
  `8C02E6C0`), and some of them reach a piece taker.
- So the channel 0 cut is an unlikely cause, not an excluded one.

### What a failed allocation does [program]

- A refused piece or allocation returns 0, and the callers go on:
  - the fit check is at `8C01E26C`; refusal returns 0 at `8C01E2BE`;
  - the skin re-upload's 128 KiB buffer (`8C015BD0`) is not checked.
- The data would then be read from, or written to, address 0. That could
  show as coloured noise. But no failing allocation is shown, and what a 0
  buffer would really show is not certain.
- An overlap in RAM or video memory fits the photos as well.
- One cause has to explain both the 3D car skin and the 2D track preview.

### Ruled out, as far as the record goes

- **The music path:** see section 1.
- **The read-ahead windows:** only two ran, before the route was lost,
  with 0 failed sectors. After that the game's reads went through the
  plain low reader, as under S. With this reader, that path was never
  exercised in the menus after a race before 5b.
- **The stage's TV and VGA code:** Speed Devils is not in the TV 60 Hz
  catalog, and the stage runs once, before the game.
- **The scratch routine:** channel 1 only in race states 7 and 8, a plain
  allocation otherwise.
- **Not checked, low likelihood:**
  - the reader does not clear memory above `8CE00000` (the report's CLEAR
    row);
  - if the game reads its own uncleared memory there, the 2 KiB shift
    changes what it finds.

### What would separate the causes

| Check | Build | If garbled | If clean |
|---|---|---|---|
| **1. The owner's answer:** was Select Car (Bel Ray) noise on its very first visit after power-on, before any race or attract demo? Does the noise change with another skin, or after leaving and coming back? | None | Before a race: the boot state, so the channel 0 cut, the 2 KiB shift or the lease | Clean before, noise after a race: the layout after a race, so the channel 1 cut with the lease, or what the race leaves behind |
| 2. US, CD music Off, Select Car and Select Track before and after a race | None | Not the reader's edit or lease | The lease or 5b |
| 3. US, S's reader (CONTROL), Select Car without starting a race | None | The lease, not 5b | – |
| 4. PAL with 5b, which has no channel 0 edit, before and after a race | None | Not the channel 0 cut | – |
| 5. Fix 5a: the channel 1 edits alone | A reader build | Not the channel 0 cut | The channel 0 cut |

## 3. What this corrects

- **[S result](cdda-d1-s-result.md):**
  - "From the menu on, the music falls back to the slower path" is wrong.
    There is no slower path, and the music stops for good.
  - "The game uses neither TMU1 nor TMU2" is wrong for TMU1, the game's
    own counter.

  Both now carry a note.
- **[H2 spec](cdda-h2-spec.md), 5.12 and its table rows.** It called H2-B
  (putting the SCI entries back, F1 here) "not needed by these games". It
  rested on S's wrong line, and on "the music kept playing", which no run
  reported.
  - In an H2 game whose start again refills the SDK vector table, the music
    stops for good after that start.
  - The H2 spec left that refill unread for each of its six programs.
  - So H2-B may be needed for their music. The spec now says so.
- **[5b spec](cdda-speed-devils-5b-spec.md):**
  - its reading table expected music; it should have carried S's lost
    route;
  - its "at most 404 skins" is 407 by its own inputs;
  - "only the boot routine takes from it" holds on static paths only.

  It now carries a note.
- **H1 is not touched by this** [record, inference].
  - Unreal Tournament's music played across several level changes (round
    3), so its level change keeps the route.
  - H1's two games, Heisei Mahjong J and Spec Ops U, use UT's heap code.
  - Whether their engines refill the table at a restart was not read.

## 4. What can be done (the owner decides)

**Recommended: shelve Speed Devils with CD music On.**
- It is playable with CD music Off, without its CD music: the owner's "It
  does work with CD Music off" (S round), and four races in the RAM-map
  round [record].
- The music needs F1, a new reader change. Its reach is wider than the
  music, so it needs its own round.
- The textures' cause is not known. Placing it takes the owner's answer
  (check 1) and probably one or two runs (checks 2 to 4). Then a fix still
  has to be designed.
- That is two to four more console rounds for one game, with other games
  waiting.
- **When it is picked up:**
  1. check 1;
  2. checks 2 and 3, as check 1 points;
  3. F1 as its own round;
  4. the textures' fix last.

**Either way:**
- **Keep 5b installed, or put S back.** For every other game the two are
  the same: the workers differ only in the label, and the memory fit
  applies only to the three Speed Devils programs [code]. Keeping 5b lets
  H1 build on 5b's source, as the H2 spec planned. With CD music Off,
  neither changes Speed Devils.
- **F1 may come back before Speed Devils does.** H2's games run their
  whole system start again. If that start refills the vector table, their
  music stops after it, and F1 is what brings it back.
  - A read-only check of the six programs settles it before H2's build.
  - That check is not part of this step.

### Model and effort for each step

| Step | Model and effort | Ultracode |
|---|---|---|
| Add the shelved row (documentation) | Session model, low | Off |
| H1 round: remove the DRIVER RESTARTS row (its own commit), then H1 from its spec, with checks and package | Session model, high | Off |
| Does each H2 program's start refill the vector table (read-only)? | Session model, high | Off |
| Speed Devils' textures, if picked up | The strongest model at max effort, but only with the owner's go-ahead for that step: it uses the owner's strongest-model usage | Off |
| F1: short design | The strongest model at max effort with the owner's go-ahead, or the session model at max | Off |
| F1: build, checks, package | Session model, high; the ZIP at medium | Off |

## Not measured

Left unmeasured, by the owner's rule on usage:
- **The photos' timing,** the Diagnostics line, the stage's `MEMORY FIT`
  line, and which races were played.
- **PAL and JP.** Neither was run with 5b.
  - Only the US program was read for the music's chain.
  - PAL and JP each have one table fill and one IPRB write. Their call
    paths were not read.
- **The menus' memory.** Not read:
  - their peak in the pool, including the 2D menu engine's blocks (its
    picture files are 1.28 to 3.76 MB);
  - whether the race's small blocks stay after a race;
  - the unresolved indirect calls.
- **F1** is not built. Whether the music's stream works once the route is
  whole is likely, from the two windows and POD, but not shown.
- **How many of the 426 programs** refill their vector table after the
  heap call.
- **Who set TMU2's interrupt bit,** and whether K-UI's hand-over clears it.
- **What the 92 laps mean.**
- **No strongest-model review.** The second readings were by the session
  model.

## Related

- [cdda-speed-devils-5b-spec.md](cdda-speed-devils-5b-spec.md) and
  [cdda-speed-devils-5b-delivery.md](cdda-speed-devils-5b-delivery.md):
  the fix.
- [cdda-d1-s-result.md](cdda-d1-s-result.md): S's result, where the lost
  route was first read.
- [cdda-h2-spec.md](cdda-h2-spec.md): H1's readiness and H2.
- [cdda-speed-devils-fix-study.md](cdda-speed-devils-fix-study.md): the
  layout these figures come from.
- [shelved.md](shelved.md): the owner's shelved list.
