<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Fix H2-A: the console result (Boku Doraemon, Rayblade, Sengoku Turb F.I.D, 9 December 2026)

Status: **run on the console, 9 December 2026.** Reader `201d5199b434`,
K-UI `945f4e0a836c` (the three new report slots name the reader; the owner
checks the Diagnostics line before every run). Settings: Background
loading New, CD music On, Virtual VMU Off. Spec:
[cdda-h2-spec.md, section 5](cdda-h2-spec.md#5-fix-h2). Delivery:
[cdda-h2a-delivery.md](cdda-h2a-delivery.md). Evidence:
`docs/evidence/cdda-h2a/console-2026-12-09/` (the report file, its
decoding, the owner's words, the stop page and its decoding).

- **Boku Doraemon and Rayblade played with no page.** A later run the
  same day settled Doraemon: **its soft reset started the game again
  through H2-A, with no page** (HEAP RESTARTS 1; section 3a). Whether
  Rayblade started again is not known (section 3).
- **Sengoku Turb F.I.D stopped on the reader's page when a menu entry was
  chosen. Not an H2-A failure.** H2-A's handler took the menu's start
  (HEAP RESTARTS 1). The menu then hands over to another program, and that
  program's read of a 4.8 MB file was refused because it covers the
  reader's memory. Sengoku Turb F.I.D is a disc of several programs, like
  Dorimaga GD Vol 1, DreamOn 4 and Generator.

The owner [console]: "I wasn't going to play the "trial" of Rayblade as it
was just like a 3 minute FMV. Boku Doraemon and Rayblade worked perfectly!
Sengoku Turb crashed as soon as I selected *something* in the main menu.
It was an emoji or something. I don't read Japanese. Anyway those pictures
are attached."

## Against the delivery's questions

| Game | Asked | Expected | Seen |
|---|---|---|---|
| Boku Doraemon, slot 010 | Into a stage, then A+B+X+Y+Start: does the game come back? | It starts again with no page | No page, "worked perfectly". Whether a soft reset was made in a stage is not said |
| Rayblade (the game), slot 011 | Through its return to the title and into a new game | No page | No page, "worked perfectly". Whether it reached its title again is not said |
| Rayblade trial | The same | No page | Not run ("just like a 3 minute FMV") |
| Sengoku Turb F.I.D, slot 012 | In play, A+B+X+Y+Start | It starts again with no page | A menu entry chosen: the reader's page, `0x100`, HEAP RESTARTS 1 |
| Music | Before and after each | Stops after a start again, until H2-B | Doraemon and Rayblade asked for no CD track (0 PLAY in each report). Sengoku: not reached |

## 1. The Sengoku page

The page, transcribed in `owner-notes.txt`; decoded field by field in
`stop-page.txt` against the delivered build's low resident
(`resident-sci.elf`) [console, code]:

| Field | Value | Read |
|---|---|---|
| FAULT | `0x100` | The terminal was reached with no error of the worker's own |
| HEAP RESTARTS | 1 | One start again went through H2-A's handler |
| PR | `8C005D00` | The return of the one call of the low failure in `native_background_map`: the low resident refused an address it was asked to map |
| R13 | 0 | The GD function: 0, a request |
| R14 | `0x856A3` | The request's sector (the FAD − 150), 546,467 |
| R12 to R8 | all 0 | **Stale.** R12 holds the request's FAD, `0x85739`, at that call. These five sit in the frame's second 32-byte line, which had not reached memory when the page read it uncached. PR, R14 and R13 sit in the first line. Most likely the copy-back cache [inference] |
| SP | `8C007F2C` | The low failure's frame, on the low resident's hook stack |
| AT, VALUE, EXPECT | 0, 0, `8C206FC0` | As the last free check left them: EXPECT is the lease's payload. Not from the stop |
| FROM, "R12 NOT IN RAM" | `0x410` | Kanon's diagnostic (R12 + 0x410); with R12 stale, it means nothing |

**Which check refused: the overlap with the reader's lease** [code]. The
map check makes three kinds of test:
- **Area, size and range.** The read's span had already passed `guest()`:
  nonzero, aligned, inside `8C008000` to `8D000000`. So these pass.
- **The worker's state:** installed, no installer, no stage stack, the
  lease valid, the worker's end the lease's. The low failure draws the page
  only if `native_resident_terminal` passes, and that makes these same
  tests. The page was drawn, so they passed.
- **The overlap.** What is left: the span met the lease's protected span,
  `8C206FA0` to `8C24DFC0`.

**The sector is ZERO.BIN's first** (the disc's file table): ZERO.BIN
starts at sector 546,467 and is 4,795,300 bytes. Read whole to any address
below `8C24DFC0`, it covers the lease. A program's usual place is
`8C010000` [inference: the loader that made the request is a disc file
that was not available, so its destination was not read].

## 2. What Sengoku's menu does [program]

Section 2.4 of the spec read the dispatcher `8C010B0A` as far as its system
start and took that for a start again. Read to its end, the start is the
first step of a hand-over. Every state except 9 and 15 (two movies,
`nekouta.sfd` and `staff.sfd`) and 14 (`sg_dpldr`, a path of its own, not
read) goes to `8C010C44`:
1. a stream is stopped (`8C01048C`);
2. the cable check; then the system start, whose heap call now goes
   through H2-A's handler;
3. the file named by the state is opened (the table at `8C0159E8`), and
   read whole to `8CE00000`, up to eight tries;
4. it is closed; the shutdown `8C011C0C` runs, ending with the caches off;
5. the menu jumps to `8CE00000`.

The states that reach `8C010C44` are 0 to 8, 10 to 13 and 16. The table
names their files: `loader_zero`, `loader_race`, `loader_bktb`,
`loader_pacfa`, `loader_mkp`, `loader_lab`, `loader_camera`,
`loader_char`, `loader_music`, `loader_novel`, `loader_vm`, `loader_pic`,
`loader_dot` and `loader_1st`. Each `LOADER_*.BIN` is 149,472 bytes.
- The soft reset calls state 16, `loader_1st`, so it hands over too. By
  its name, that loader loads the menu program again from the disc
  [inference].
- The menu program names no ZERO.BIN. Its strings name the loaders,
  `sg_dpldr.bin`, its pictures and movies, and `manatee.drv`. So the
  request for ZERO.BIN came from a loader [program, inference].

**So on the console** [console, inference]: the entry chosen started the
system (the count went to 1, with no stop of the handler's own), then
loaded its loader and ran it. The loader asked for ZERO.BIN, and the low
resident refused it. State 0's loader, `loader_zero`, fits the file by its
name [inference].

**Sengoku Turb F.I.D is a disc of several programs.** A reader with a
worker stops, by design, when a game loads another program over its
memory ([coverage plan](cdda-coverage-plan.md)). No row or handler in the
CD music reader can carry a hand-over. It needs a stage for the disc's
launcher, as Sega Smash Pack has: a design of its own, not planned.

## 3. Boku Doraemon and Rayblade

- **Both played with no page** [console]. Both reports were saved by the
  owner's finish gesture, so they cover each session [code].
- **Whether a start again ran is not in the reports.** The count shows only
  on a stop page; the saved report does not carry it [code]. Doraemon starts
  again only after a soft reset from scene 7 on, or at scene 11 or more
  ([spec 2.2](cdda-h2-spec.md#22-boku-doraemon)). Its earlier session (B2
  round 1) also played with no page until its soft reset, without
  reaching either. Rayblade's
  start again comes from a script, at a time not known. **So "no page"
  alone does not show H2-A at work in these two.** The owner's answer
  settles it (asked).
- **No CD music was asked for**: 0 PLAY, 0 PLAY2 in both reports [report].
  The reader's card served the game's data: 249 streams and 75 read-ahead
  windows (Doraemon), 433 and 151 (Rayblade). Each disc holds one CD audio
  track in its high-density area; where the game plays it is not known. So
  the prediction that the music stops after a start again (the
  vector-table refill) could not be seen here.

## 3a. Doraemon's soft reset (a second run, 9 December 2026)

The owner's words: "ABXY does kick back to the main menu. If I keep
hammering on it I get the blue screen. Not sure if you wanted that"
(two photos of one stop page). Transcribed and decoded in
`docs/evidence/cdda-h2a/console-2026-12-09/doraemon-soft-reset.txt`.

- **The soft reset worked [console].** A+B+X+Y+Start brought the game back
  to its main menu with no page. The page shown later counts HEAP
  RESTARTS 1: that start again went through H2-A's handler.
- **The later page is the game leaving, not a fault [program, code].**
  Code 0x100 is the reader's exit stop. PR 8C0100FA is the return of
  main's call of the SDK's leave (8C0600CC) after the shutdown 8C010520.
  Doraemon's restart function 8C010404 starts the game again only when
  its scene word is above 6; at the main menu it ends main and the game
  exits ([spec 2.2](cdda-h2-spec.md#22-boku-doraemon)). The
  delivery's README expected a return to K-UI here ("you were too
  early"); in this test build an exit ends on the reader's page instead.
- **Not seen:** whether the music changes after the start again (0 PLAY
  in the first report; this run saved no report).

## What this settles, and what it does not

- **Settled [console, code]:** on the console, H2-A's r2-form row bound at
  the launch, and the handler took one start again with no stop of its own
  (no 0x31 to 0x36). After it the menu went on: it read its loader through
  the reader and ran it.
- **Settled [console, code, program]:** Sengoku Turb F.I.D's stop is the
  reader's designed stop for a program loaded over its memory. It leaves
  the CD music plan's list with the other discs of several programs. Its
  H2-A row has nothing to carry; it is harmless and stays (no build is
  proposed).
- **Spec 5.9's decision table does not apply as written.** "If Doraemon
  passes and Sengoku fails: the case with no shutdown needs its own look".
  Sengoku's start is not a start again without a shutdown: it is the first
  step of a hand-over, with the shutdown after the load.
- **Not established:**
  - whether Doraemon or Rayblade started again in these sessions (asked);
  - the music after a start again: no game here asked for a CD track;
  - Sengoku Turb F.I.D with CD music Off. The other three such discs failed
    the same with it Off (the owner, 4 December); this one was not tried;
  - which way the stale line arose. The branch does not depend on it.
- **Not checked independently.** A multi-reviewer check of this decoding
  was refused by the session's permission check and not run. The decoding
  above is one reading; the code and program addresses are in
  `stop-page.txt` for anyone to repeat.

## What can be done (the owner decides)

- **Nothing to build for H2-A.** It stays in the CD music reader; its
  Sengoku row is harmless.
- **The owner's answer settles whether H2-A ran in Doraemon or Rayblade.**
  Did Doraemon come back after A+B+X+Y+Start in a stage? Did Rayblade
  reach its title again and go into a new game? If neither was tried: one
  Doraemon run with a soft reset well into play (scene 7 or later), no
  build.
- **Sengoku Turb F.I.D with CD music Off** (one launch, no build): of use
  to the owner as a player, not needed by the plan.
- **A stage for the discs of several programs** (about twenty discs): a
  design of its own, not planned.
- **H2-B waits.** No game run so far plays CD music after a start again.
  *Corrected 25 December 2026:* out of date. Since 14 December three discs
  have ([record](cdda-f1-later-round-2-delivery.md),
  [study](cdda-rogue-spear-study.md)).

| Step | Model and effort | Ultracode |
|---|---|---|
| Record the owner's answer on Doraemon and Rayblade | Session model, low | Off |
| A Doraemon soft-reset run, or Sengoku with CD music Off | No build | – |
| One independent check of this decoding, if wanted | Session model, high; ask first | Off |
| A stage for discs of several programs: study and design | The strongest model at max effort, only with the owner's go-ahead for that step (it uses the owner's strongest-model usage) | Off |
| H2-B's design, if a customer appears | The strongest model at max effort, with the owner's go-ahead | Off |

## Related

- [cdda-h2a-delivery.md](cdda-h2a-delivery.md): the build.
- [cdda-h2-spec.md](cdda-h2-spec.md): the study (sections 2.4 and 5.9 are
  corrected by this record).
- [cdda-background-test-102.md](cdda-background-test-102.md): the first
  discs of several programs, and the reader's stops for them.
- [cdda-coverage-plan.md](cdda-coverage-plan.md): where this leaves the
  plan.
