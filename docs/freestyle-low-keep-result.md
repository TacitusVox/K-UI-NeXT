<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Freestyle Scooter (PAL): the low-area keep on the console

Status: **shelved by the owner, 9 December 2026** ("Record freestyle as
shelved"); [shelved.md](shelved.md). None of the options below is started.

Recorded 9 December 2026, 12:33 CST. Readers: build `116aa23527c4`
([freestyle-low-keep-spec.md](freestyle-low-keep-spec.md), As built).
K-UI: the owner's own check of the Diagnostics first line; the README names
`2ef39f4e2f3c`; K-UI's log of the route-3 control names it too. The
owner's answers to the first report added at 12:52 CST. Diagnosis from the
page and the code only; nothing built.
Transcript and decoding:
[evidence/freestyle-low-keep-2026-12-09/console-2026-12-09.txt](evidence/freestyle-low-keep-2026-12-09/console-2026-12-09.txt).

Tags: [console] the owner's reports and photos; [code] this repository and
the delivered build; [program] the game's machine code, read statically;
[inference].

## In short

- **Route 3** (Background New, CD music On): a stop page from the CD music
  reader, build `116AA23527C4` [console]. Before the fix this route
  restarted with no page.
- **The reader was still in place**, so the game most likely ran past its
  clear: the list worked on this route [inference, below].
- **The stop is the reader's own.** It stopped one of the game's disc
  calls. The page does not say which call, or why [code].
- **Route 2** (Background New, CD music Off): a black screen [console].
  Before: a restart. No page.
- **Route 1** (Background Off, CD music Off): restarts, as before
  [console].
- **On every route the game showed none of its own screens.** The last
  screen before each failure was the usual one at the end of bootstrap 2
  [console].
- **The controls played** on all three routes, with Virtual VMU Off
  [console]. So each route's reader runs an ordinary game; the failures
  are Freestyle's.
- **The route-3 reader is the delivered one:** K-UI's log of the route-3
  control names the copied `retail-native-cdda.kui`, build
  `116aa23527c4`, payload CRC `CFA8F7E1` [console, record].
- **The `LOW AREA KEPT` line was not noticed.** Whether it was drawn is
  not known. Where it shows: below.

## What the owner reported (9 December)

- "Freestyle scooter threw the blue screen" (two photos of the page)
- "CD music on and background reader on"
- "With both off the console reboots. With just CD music off I get a
  black screen"

Answers to the first report (12:52 CST), verbatim:

1. The line: "I don't know where this line was supposed to show. Didn't
   take a picture quickly enough. I didn't see it?"
2. Virtual VMU: "Virtual VMU has been off for like a week"
3. Before each failure: "Just what was usually on the screen - the end of
   bootstrap 2"
4. The controls: "Control games worked"
5. `launch-timing.txt`: "Launch timing was there, but I just had to run
   the control games so I'm not sure it's currently useful."

- How long before each failure was not given.
- The file is the route-3 control's (Ms. Pac-Man): each launch overwrites
  it. It still names the K-UI build, `2ef39f4e2f3c`, and the route-3
  reader: `0:/KUI/apps/games/retail-native-cdda.kui`, build
  `116aa23527c4`, payload 363,168 bytes, CRC `CFA8F7E1`. Those match the
  delivered file's payload. So K-UI took the copied file, not a saved bank.
  No log names the route-1 and route-2 readers.

## Route 3: the page, row by row

| Row | Value | Meaning |
|---|---|---|
| BUILD | `116AA23527C4` | The delivered CD music reader. Its file holds the build's SD resident byte for byte, so the addresses below are exact [code] |
| FAULT CODE | `0x100` | The worker had no error of its own. The stop came in from the low resident [code] |
| AT, VALUE, EXPECT | `A05F6C18`, 0, `FFFFFFFF` | Not a failure: the worker's last routine read of the controller port's DMA status (idle). `FFFFFFFF` means "unknown" [code] |
| SP | `8C007F7C` | Names the caller of the stop: the disc dispatch (next section) [code] |
| GAME PR … R8 | `8C006D8A` … | Old stack words, not the game's registers (below) |
| FROM, dumps | `8C00F608`, `8C039D00` | Designed for Kanon. Page 1 is the game's interrupt table; page 2 is game code. Neither names the call |

### Which code stopped [code]

The SD resident has three ways into its stop routine
(`kui_vmu_observe_low_failure`). Each leaves a different SP:

| Way in | Stack | SP on the page |
|---|---|---|
| The game's exit (menu) hook | from `AC007FE0` | `AC007FB8` |
| The destination check, inside the disc service | below `8C007F5C` | lower still |
| **The disc dispatch's own stop** | from `8C007FD0` | **`8C007F7C`** |

So the game made a disc call, and the dispatch stopped on it. In this build
that stop has three causes. The other readers' stop pages name the call;
the CD music reader sends all three to this page without it:

1. **Image read failed:** a card read failed while no CD music stream was
   running.
2. **Request rejected:** the game asked for a disc command this reader
   refuses, or gave parameters it refuses.
3. **Function unsupported:** a disc function this reader does not handle
   (functions 6 and 7, which move stream data; 5 and 11 with a callback;
   12 and above).
   *Corrected 25 December 2026:* none of the three is needed to explain the
   stop. No start-up call is refused. The game was writing zeros into the
   reader's memory at every screen refresh
   ([study](cdda-freestyle-study.md)).

### The register rows hold old words [code]

- These rows were made for Kanon's exit, whose stack is uncached. This
  stop runs on the cached stack, and the page reads the memory behind the
  cache.
- So the rows show an older copy of the same stack slots, not the stop's
  own words. The stop's return address would be `8C006EAA`, not the
  `8C006D8A` shown.
- The copy is the disc service's saved registers from one status poll:
  function 1, request 22, status buffer `8C00F1F8` on the game's stack.
- Requests are numbered from 1, so the game had made at least 22.
- Whether that poll is the call that stopped is not known. If it is, the
  cause was a card read failure (1), the only stop a status poll can reach
  [inference].

## Did the list work on route 3? [inference]

- With the earlier CD music reader `36d3b303a1cd`, Freestyle restarted
  with no page about 2.5 s after the hand-over: the game had cleared the
  reader ([freestyle-scooter-reboot.md](freestyle-scooter-reboot.md)).
- The new reader differs from that one only in the stage's list and its
  build label (check 6).
- This time the reader's own code ran the stop, so its code was intact.
- So the game ran past the clear, which only the list skips.
- **Not proven:** the `LOW AREA KEPT` line was not noticed. A card read
  failure before the clear would look the same on this page.

## Where the line shows [code]

- The reader draws it on its own text screen, after the image checks.
  The checksum line, `BOOT BYTES`, `STORAGE BLOCKS READ`,
  `READER INSTALLED BEFORE BOOTSTRAP 2` and `ENTERING OWNER BOOTSTRAP 2`
  follow it.
- A native reader does not repaint that screen after bootstrap 2 unless
  it stops. So the line stays up until the game takes the display: the
  last screen the owner saw before each failure.
- It is one line among the stage's others, and easy to miss. A short
  video of that screen would catch it.

## Routes 1 and 2

- **Route 2, black screen:** no reader page. The game or the reader was
  waiting. Before the fix it restarted, so the game probably got past its
  clear here too [inference, weak].
- **Route 1, restart:** the same as before the fix. Virtual VMU was Off
  (the owner's answer), so Standard used `retail-physical`, which has the
  list. So either the list did not apply, or the game failed another way
  after it [inference].
- **The game showed none of its own screens** on either route before
  failing [console]. Kanon played on both, so the readers run an ordinary game
  there [console].
- **Not one shared refusal:** no reader in this ZIP takes a stream read
  [code]. A refusal on route 1 or 2 shows that reader's stop page.
  Neither route showed one, so they failed in some other way.

## What the game does next [program, inference]

- The disc holds four Sofdec movies (LOGO, INTRO, OUTRO, CREDITS). The
  program carries CRI's Sofdec 2.28 and ADX.
- Its disc library has entries for a stream read (command 28) and for
  stream data moves (function 6). No reader in this ZIP takes these. Only
  the Windows CE builds do.
- Whether the game uses them was not traced. A logo movie straight after
  start-up would be a natural first user, but that is a guess.
  *Corrected 25 December 2026:* nothing in the program streams
  ([study](cdda-freestyle-study.md)).

## Not known

- Whether `LOW AREA KEPT: T40214D 50` was drawn on each route.
- How long after the end of bootstrap 2 each failure came.
- Which disc call stopped route 3, and why.
- What route 2 waits on, and what restarts route 1.
- Which readers routes 1 and 2 used: no log names them (the README's
  routes say `retail-physical` and the standalone).

## Options (not started)

1. **Name the call on route 3:** a CD music reader whose stop page adds
   the disc function, command, parameters and refusal reason, as the other
   readers already print. Spec first, then one build round, then one
   Freestyle launch on route 3. The same console session could add one
   filmed Freestyle launch on routes 1 and 2 (readers unchanged) to catch
   the `LOW AREA KEPT` line there.
2. **Study** what Freestyle does after its clear, against each route's
   reader: which call each one stops or waits on.
3. **Shelve Freestyle** ([shelved.md](shelved.md)). The list matches only
   this one program [code].
