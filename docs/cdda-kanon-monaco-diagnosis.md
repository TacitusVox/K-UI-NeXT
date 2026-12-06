# Kanon and Monaco after round 1: what is known, and one diagnostic reader

5 December 2026. Read on the computer only: no build and no console run were
made for this page. Labels: [console] the owner's result; [program] read in
the game's own program, which is never committed; [code] this repository's
source; [inference] reasoned, not measured.

## Kanon (T20105M), rule a

What is known:

- Under both New readers Kanon leaves by itself right at the start
  [console]. The CD music reader (`f178e0bc09d5`) shows its page for a
  caught exit, code `0x100`. The standalone New reader (`e5af01888606`, CD
  music Off) shows its RET page: the game left by the firmware's menu
  return. So the exit rule is not the cause.
- The standalone reader's page: last disc call EXEC (function 2), last
  command DMAREAD (17), 10 sectors at LBA 288,060 (`0x4653C`) to
  `0x0C92A000` [console]. That LBA is inside TITLE.PAK.
- Kanon's memory pool runs from `0x8C255420` to the end of RAM. Its cache
  pool, 7,168,000 bytes, is the top of RAM, `0x8C92A000` to `0x8D000000`.
  The read above was the first load into that cache, and nothing was asked
  of the disc after it [program, console].
- Every fatal error of Kanon's own leaves for the firmware's menu at once in
  a release run (its debug flag at `0x8C1972D0` is 0), so the game never
  shows why [program]. Its common error routine formats the message on its
  stack and calls the exit routine (`0x8C05DDE4`) from `0x8C017950`, with the
  text at the stack pointer plus 12 [program]. Six other places call the
  same exit [program].
- Kanon's disc loader waits 20 frames (about 1/3 s) for an open, a seek or a
  request to be taken, and 1,200 frames (about 20 s) for a read to finish
  [program].
- Ruled out earlier: the lid, the AFS timeout, the stream command 28.

Not known: which of the seven calls ran, and why. The candidates:

1. The read was refused, or its end was not seen in time, and the loader
   gave up.
2. A fatal error after the read: memory (the reader's 290,816-byte lease is
   taken from the head of Kanon's pool, so Kanon has that much less and an
   allocation may fail), or the data read.
3. Nothing to do with the New readers: Kanon has never run through K-UI on
   record.

Free checks (a few minutes of the owner's time, no usage):

- Kanon with Background loading Off (Standard). If it starts, the New
  readers are the cause (their lease or their reading). If it leaves too,
  they are not.
- With CD music On, the time from the reader's screen to the page: at once,
  about 1/3 s, or about 20 s.

## The diagnostic reader (spec)

One reader file: the CD music reader from round 1's recipe with a new build
ID and one source commit. No K-UI change: it runs with K-UI `f178e0bc09d5`,
which is on the owner's card. Nothing changes before a hooked exit; every
other game runs as in round 1.

The change, in the worker only:

1. `kui_vmu_native_passive_terminal` (`src/loader/vmu_native_passive_hooks.S`):
   after interrupts are masked and before the stack is switched, store PR
   and r15 in two new worker words (the exit's return address and stack
   pointer). The game never comes back from this exit, so r1 is free.
2. The page for a caught exit (`report()` in
   `src/loader/vmu_native_passive.c`, the suite's persistent-probe page),
   for error `0x100` only: a line `EXIT PR SP` with both words, then 256
   bytes from that stack pointer as hex rows, then the same bytes as text
   (letters and digits; any other byte as a space). Read the bytes through
   the cached address the game used, not the uncached one: the data cache
   writes back, so the newest stack bytes may not be in RAM yet. Only when
   the stack pointer is a multiple of 4 and all 256 bytes lie in
   `0x8C000000` to `0x8D000000`; otherwise one line, `EXIT SP OUT OF RAM`.
3. Every other code: the page as it is.

What one Kanon run then shows: PR names the caller when the hook took the
start of the exit routine; otherwise the saved return addresses are among
the 256 bytes. If the common error routine ran, its message is in those
bytes (plain letters or Japanese text; the hex rows carry it either way).

Checks: the host render of the page (`KUI_VMU_NATIVE_REPORT_HOST_RENDER`)
shows every line on one page; the worker's free room after the change
(round 1 left 1,408 bytes); the linked worker differs from round 1's only
in the hook, the page and the build ID; `make test-game-vga` and
`tools/check_native_test_vga.py`; `python3 tools/check_gui_lines.py
--installed-has` with K-UI `f178e0bc09d5`'s change. No independent read
unless the owner asks for one.

Delivery: a module-only manual-copy ZIP with
`KUI/apps/games/retail-native-cdda.kui`, round 1's file in `CONTROL/`, and a
README whose first lines say what is needed back (a photo of Kanon's page)
and ask the owner to confirm the Diagnostics page's first line (K-UI
`f178e0bc09d5`) first. Kanon is named by product number T20105M and the
version in its IP.

Effort: the build from this spec, high; packaging and records, medium;
ultracode off. Reading the photo: medium, unless it opens a new question
(then the strongest model at max).

## Monaco (T-45006D50, PAL), rule a

What is known:

- CD music reader: a restart, with no page and no report [console]. Its
  launch record (slot 9) is on the card [console]. The reader's stage writes
  that record once the program is loaded and prints a survey line on its
  screen as it does [code], so the stage's screen was up then, if only
  briefly, and the program (2,092,772 bytes, `0x8C010000` to `0x8C20EEE4`)
  had been read.
- After that the stage installs the low reader, enters the game's
  bootstrap 2, comes back, finds the game's parts, arms its hooks, and the
  game starts [code]. Each refusal read in that stage ends on a page
  ("PROBE REFUSED - PHOTO THEN POWER OFF") [code], so a silent refusal there
  is not the answer. What is left is a crash, in the stage or in the game
  after the CD music reader's hooks [inference].
- Not the cause, by the records: the disc's 21 tracks (18 audio, 21
  extents), since Seimataisen (27 tracks, 27 extents) and Boku no Tennis
  Jinsei (26 tracks, 28 extents) start [console]. The stage, `0x8CE00000`
  to `0x8CECD768`, does not overlap Monaco's program, its zeroed data (to
  `0x8C493D20`) or the lease (from `0x8C493D40`) [code, program], and the
  reader keeps no fixed area between them [code].
- Monaco's program is 334 KB larger than that of any game that started in
  round 1 (POD SpeedZone, 1,758,340 bytes) [console].
- Standalone New reader (CD music Off): the bootstrap screen comes, then the
  whole picture distorts and stays black [console]: a later point. A PAL
  game that switches to 50 Hz on a television or VGA box that cannot show
  it looks like this [inference; Giga Wing PAL's low picture was its own
  50/60 Hz choice].

Not known: the point of the restart, and whether Monaco starts under any
reader.

Free checks:

- With CD music On: film the screen from the launch to the restart. The
  last lines on the reader's screen tell which part ran last.
- Monaco with Background loading Off (Standard).
- The display: VGA box or television cable, and whether it shows a 50 Hz
  picture. With CD music Off, left 60 s on the black screen: does anything
  come?

No reader change is proposed for Monaco until those are back. The film
decides the next step; any diagnostic for it is its own step, asked first.

## Not measured

Nothing on this page was run. The Kanon candidates, the memory reading and
Monaco's crash are inferences until the free checks and the diagnostic
reader's photo are back.

## The owner's answers, later on 5 December

- Kanon and Monaco still fail with Background loading Off and CD music
  Off (Standard) [console]. So neither failure is caused by the New
  readers or the CD music reader: Kanon's candidate 3 holds, and the
  lease-memory reading (candidate 2's memory part) is ruled out for it.
- Both fail within a couple of seconds after the bootstrap completes
  [console].
- Display: regular TV cables [console]. Monaco's distortion on a PAL
  50 Hz switch stays possible; not established.

## As built, 5 December 2026

The owner asked for the diagnostic reader. Source commit `2980b8725376`
(switch `TOY_EXIT_STACK`, off by default); build `2980b8725376`, payload
CRC `9af03444`, 353,944 bytes, SHA-256 `a61dca0f…19b48`.

- With the switch off at label `f178e0bc09d5` the source gives round 1's
  delivered file byte for byte (SHA-256 `1c64649e…51794`).
- Linked worker against round 1's: only the terminal hook (24 to 36
  bytes), `report` (1,164 to 1,436) and the new 8-byte witness differ,
  besides a compiler table's renamed label. The auxiliary and both low
  readers are the same bytes. Worker room: 1,408 to 992 bytes free.
- The hook's machine code stores PR, then r15, into the witness before
  the stack switch, as the spec says.
- Page lines, counted from the source (no host render was run): the
  page starts at row 108 with a 22-pixel pitch, 16 rows before it wraps;
  each exit page uses 14 (FAULT 2, FRAME 2, EXIT 2, seven hex rows of
  five words, the page line). The text line was left out: it did not fit
  beside 128 bytes of hex; the hex carries the same bytes.
- `make test-game-vga` and the recipe's VGA check pass;
  `tools/check_gui_lines.py --installed-has` passes for `f7ebaa8e` and
  `37157824` (installed K-UI `f178e0bc09d5`).
- Delivered: `KUI-CD-Music-Exit-Diagnostic-05DEC2026-1347-CST-2980b87.zip`,
  418,543 bytes, SHA-256 `ca840c7f…23becd`. Packager, README, inventory
  and hashes in `evidence/cdda-exit-stack-diagnostic/`. Not run on a
  console. No independent read (not asked for).

## The diagnostic's result, Kanon, 5 December 2026

Two photos of the page, reader `2980b8725376` [console]:

    FAULT CODE AT VALUE EXPECT RESULT
    00000100 8C4E78A0 8C4E78A0 8C255440 00000000
    FRAME PR SR COPY PR SR
    8C1D1EC8 8C07646A 600001F1 00000000 00000000
    EXIT PR SP BYTES FROM
    8C005AF4 AC007FB8 00000000   (page 2: 00000080)
    EXIT SP OUT OF RAM

Reading:

- The exit's return address `0x8C005AF4` is in the reader's own low
  resident, just after its call to the worker's terminal inside
  `kui_vmu_observe_low_failure` (`0x8C005AD0`) [build, the linked
  resident]. The stack pointer `0xAC007FB8` is the resident's own stack,
  uncached, under `0x8C008000` (so the page refused to read it, as
  specified: it is not a cached RAM address of the game).
- *Corrected by the study below:* so Kanon's page did not come from
  Kanon's exit routine. It came from the low resident's failure path,
  which round 1 also showed as `0x100`. **Wrong:** the failure path was
  entered from the resident's return hook, where Kanon's exits are
  patched to jump; the page is Kanon's own exit, as round 1 read it.
  That path has two callers in this reader [code]: the destination guard
  (`native_background_map`: the game asked for disc data where the guard
  refuses it: outside RAM, or over the reader's lease) and the resident's
  reader fault (`report_fault`, `retail_resident.c`). Which one is not
  shown: `kui_vmu_observe_low_failure` does not keep its caller.
- The FRAME row's PR `0x8C07646A` is in Kanon's program, after a call to
  `0x8C096A2E` [program]; what the worker's FRAME row holds at this exit
  is not established here.
- Kanon also fails with everything off (Standard), which has neither this
  guard nor a lease [console]. Whether the Standard failure has the same
  cause is not known.

Not established: which caller, and the address or function that was
refused. The low residents have 0 and 32 bytes of room [record], so
recording that there is its own design question. Monaco: nothing new.

## Study: which way the page was reached, 5 December 2026

Read on the computer only; no build and no console run. Sources: the
linked low residents of build `2980b8725376` [build], the source [code],
Kanon's program and the startup bundle the owner made on 20 November
[program, bundle].

**The page is Kanon's own exit.** Settled by the stack pointer:

- Only the SCI resident fits the page: its failure routine
  (`kui_vmu_observe_low_failure`, `0x8C005AD0`) calls the worker's
  terminal at `0x8C005AF0`, which returns to `0x8C005AF4`, the page's
  EXIT PR. In the other resident that address is mid-routine [build].
- The routine has three callers in the linked resident [build]: the
  destination guard (`native_background_map`, `0x8C005CFC`), a reader
  fault (`0x8C006EA4`) and the return hook (`kui_vmu_observe_return_hook`,
  `0x8C0074F8`). The return hook sets the stack to `0xAC007FE0` and jumps
  to the routine, which saves r8 to r14 and PR (32 bytes) and takes 8
  more: `0xAC007FB8`, the page's SP exactly. The other two run inside
  functions that have already pushed onto the stack, so they arrive
  lower [build].
- Two things jump to the return hook [code]: the game's exits that the
  rule found, patched at the stage (`vmu_native_passive_stage.inc`, line
  599), and the heap hook's own fault path. The fault path first sets the
  status to FAILED (5); the routine calls the worker's terminal only at
  INSTALLED (4), so it cannot have made this page [code].
- So Kanon jumped into one of its two patched exit routines
  (`0x8C05DDE4`, `0x8C05DE1A`). The patch is `mov.l` into r0 and
  `jmp @r0` (`kui_vmu_native_patch_encode`), so PR still held Kanon's
  return address when the failure routine saved it [code].

**Where the cause is waiting.** The failure routine saved Kanon's PR
and r8 to r14 on the resident's stack, at `0xAC007FC0` (PR) up to
`0xAC007FDC` (r8). Nothing runs there after it: interrupts are masked
and the page runs on the worker's own stack. Kanon's error routine
(`0x8C0178FE`) formats its message into a buffer on its stack, keeps
the buffer's address in r12 (`0x8C017920` to `0x8C017938`), and exits
from `0x8C017950` when its debug flag is 0 [program]. If that is the
exit taken, the saved PR is `0x8C017954` and the saved r12 points at
Kanon's message. The diagnostic page did not read these words: it
accepted only a cached stack address, by its spec.

**Withdrawn the same day: "the card's Kanon has five tracks".** I
quoted the wrong launch record. The line `TRACKS 5 RAW 3 COOKED 0 AUDIO 2
HDAUDIO 1 MAPPED 2 OTHER 0 EXTENTS 6` is Boku Doraemon's (T41802M), not
Kanon's. Kanon's own record reads `TRACKS 6 RAW 3 COOKED 0 AUDIO 3
HDAUDIO 2 MAPPED 3 OTHER 0 EXTENTS 6` [console]: the same six tracks as
the library's copy. The owner sent the descriptor with a view of its
folder (the descriptor and six track files) [owner]:

    6
    1 0 4 2352 "Kanon (Japan)01.bin" 0
    2 600 0 2352 "Kanon (Japan)02.raw" 0
    3 45000 4 2352 "Kanon (Japan)03.bin" 0
    4 166909 0 2352 "Kanon (Japan)04.raw" 0
    5 178386 0 2352 "Kanon (Japan)05.raw" 0
    6 206436 4 2352 "Kanon (Japan)06.bin" 0

K-UI's parser accepts exactly the count on the first line
(`src/core/game_image.c`), and the track mapper gives each line its own
slot (`map_tracks`, `src/apps/games_retail.c`) [code]. Kanon's image is
not a lead.

### What would settle it

The free check is done (above). What remains is one more diagnostic
reader file (spec below): one Kanon launch would name the exit call and
show Kanon's own message. Not built; the owner decides.

### Spec: the second diagnostic page

Same switch and reader as `2980b8725376`, one source commit, the page
only. For code `0x100`, when the saved SP lies in the resident's hook
stack (physical `0x0C007F00` to `0x0C007FE0`):

- Read through the uncached address, as the resident wrote them: the
  game's PR at SP+8, then r14, r13, r12, r11, r10, r9, r8 at SP+12 to
  SP+36. The builder confirms these offsets against the linked resident's
  prologue (seven pushes r8 to r14, PR, then 8 bytes).
- Show `GAME PR R14 R13 R12 R11` and `R10 R9 R8 PAGE` (two rows each).
- Then 128 bytes per page from the game's r12, read through the cached
  alias of its address (the buffer is on the game's stack, maybe still in
  the cache), when all 256 bytes lie in RAM; otherwise one line,
  `R12 NOT IN RAM`.
- Leave out the FRAME row on these pages (the controller driver's last
  completion, not this exit) to fit: FAULT 2, GAME 2, R10 2, seven hex
  rows and the page line, 14 of the 16 rows.
- Any other SP: the page as it is now.

Checks as for the first: switch off gives round 1's file; only the page
differs in the linked worker; room; `make test-game-vga`; installed-K-UI
check. Effort: build high; packaging and records medium; reading the
photo medium.

### Not established

- Which exit call Kanon made, and its message.
- Monaco: unchanged; the free checks listed above still stand.

## The second diagnostic, as built, 5 December 2026

The owner asked for it after the five-track lead was withdrawn. Source
commit `ff94e8353a22` (same switch `TOY_EXIT_STACK`), build
`ff94e8353a22`, payload CRC `e8fc5c7c`, 354,360 bytes, SHA-256
`91d22693…512e87`. The page, for code `0x100` with the saved SP in the
resident's hook stack (physical `0x0C007F00` to `0x0C007FB8`): FAULT,
`GAME PR R14 R13 R12 R11`, `R10 R9 R8 SP FROM`, then seven rows of 128
bytes from the game's r12, in memory order (four bytes to a group),
and the page line: 14 rows. The FRAME row is left out on that page;
any other SP gives the first diagnostic's page.

- With the switch off at label `f178e0bc09d5` the source still gives
  round 1's file byte for byte (SHA-256 `1c64649e…51794`).
- Linked worker against the first diagnostic's: `report` (1,436 to
  1,652 bytes), a new `toy_exit_saved` (72) and a compiler table's
  renamed label differ. The auxiliary is the same bytes; both low
  residents differ only in the build ID. Worker 49,792 to 50,144 bytes:
  room 992 to 640 bytes free.
- The resident's prologue in this build is the one the page assumes
  (r8 to r14, PR, then 8 bytes: PR at SP+8, r14 to r8 at SP+12 to
  SP+36). The linked range check accepts physical `0x0C007F00` to
  `0x0C007FB8`; the first photo's SP, `0xAC007FB8`, is its upper end.
- `make test-game-vga` and the recipe's VGA check pass;
  `tools/check_gui_lines.py --installed-has` passes for `f7ebaa8e` and
  `37157824` (installed K-UI `f178e0bc09d5`).
- Delivered: `KUI-CD-Music-Exit-Diagnostic-2-05DEC2026-1413-CST-ff94e83.zip`,
  419,019 bytes, SHA-256 `18ebf6e4…f320c7`. Packager, README, inventory
  and hashes in `evidence/cdda-exit-regs-diagnostic/`. No host render of
  the page; not run on a console; no independent read (not asked for).

## The second diagnostic's result, Kanon, 5 December 2026

Two photos, reader `ff94e8353a22`, CD music On, New (X) [console]:

    FAULT  00000100 8C4E78A0 8C4E78A0 8C255440 00000000
    GAME PR R14 R13 R12 R11
           8C017954 00000000 00000261 8C00EF58 8C061FEA
    R10 R9 R8 SP FROM
           00000080 8C04BD94 00000000 AC007FB8 00000000 (page 2: 00000080)
    page 1, from r12: 44435465 78744C69 6E652829 20666169 6C656420
                      416C6C6F 63617465 5265736F 75726365 21009899 ...

- The exit is the first one in Kanon's error routine (return address
  `0x8C017954`: the debug flag was 0), as the study predicted.
- r12 holds the message, in ASCII: **`DCTextLine() failed AllocateResource!`**
  The rest of both pages is older stack contents.
- So Kanon's text library could not get a resource it allocates at
  start. Kanon fails under all three readers; what this resource is
  (main RAM, video RAM or sound RAM) and what K-UI or the readers take
  of it is not yet known. Next: a study of `DCTextLine` and
  `AllocateResource` in Kanon's program (needs the owner's Kanon bundle
  in a new session). Not started; the owner decides.

## Study: what ran out, 5 December 2026

Read on the computer only; no build and no console run. Sources: Kanon's
program from the owner's 20 November bundle [program], the second
diagnostic's photos [console], this repository [code].

**What AllocateResource takes.** One cell of Kanon's character cache: a
table of 609 records of 16 bytes at `0x8C1A6C68`, in Kanon's own memory
that its start-up code clears (`0x8C0DCB00` to `0x8C255400`); 609 is a
constant in the program (`0x8C04BB88`). A record in use holds 1 at +12;
the line keeps the record's number at +0x1F0 + 4 x character [program].
Its only caller is the text line's layout routine (`0x8C0425E4`), whose
only caller is the routine that lays out every line of a text set
(`0x8C0417EC`, returning to `0x8C0418C0`) [program]. So it is not heap
memory, video RAM or sound RAM, and nothing of K-UI or the readers is in
that table [program, code].

**One line took all 609 cells.** The layout frees the line's cells, then
takes one cell per character while its byte position is below the
line's length word (line + 0); r13 counts the characters. The photo's
r13 is `0x261`, 609, and the error routine leaves r13 alone: this one
line held every cell and asked for a 610th [console, program].

**The length word was not one Kanon set.** Only SetText (`0x8C0423BC`)
writes it: it copies at most 49 bytes and stores their length, so at
most 49. The constructor (`0x8C042190`) leaves it unset [program]. So
when the layout began, the line's length word was 610 or more and its
active word (line + 0x40) was not 0: both written over after SetText,
or the set's pointer led to memory that was not that line.

**The line was in RAM, not a missing object.** The layout writes each
character's width (16.0, bytes `00 00 80 41`) at line + 0x44 + 4 x
character, over the bytes it reads as characters from line + 8 on. At
character 609 it reads bytes 609 and 610, which are bytes 1 and 2 of the
width it wrote for character 137: `0x00`, `0x80`. The photo's r10, the
character being placed, is `0x0080` [console, program]. A zero pointer
would have read the console's boot ROM instead, which is not here to
compare, so this is strong evidence, not proof. Kanon's allocator stops
with its own message (`myMalloc(%dB,%s,%dL)`) when memory runs out, so a
failed allocation would not have reached this message [program].

**What could have written over it.** Program facts; none is established
as the cause:

- A line has 40 glyph records but SetText takes 49 bytes, and the plain
  call (`0x8C042380`) lays out byte by byte. A 41- to 49-byte text
  writes glyph records past the line's end. Kanon's heap takes blocks
  from the top of a free block (32-byte header, 32-byte units; a line
  takes `0x2CA0` bytes), so the overflow lands in the block above: in a
  set, the previous line's count, text, positions, cell numbers and
  glyph records, not its length or active words. Not this failure by
  itself. The fixed texts in the program are at most 40 bytes; texts
  from the disc (TITLE.PAK, SCRIPT.PAK) were not read.
- A text set has 33 per-line flags (+24) before its line pointers
  (+0x9C); a set of more than 33 lines zeroes earlier pointers. That
  gives a zero pointer, against the r10 reading.
- A line or set used after it was freed and its memory reused, for
  example when a screen changes while a load ends sooner than on a
  GD-ROM drive. Not looked for.

**What the readers occupy.** The table and the heap are Kanon's own;
Standard, with no lease, fails the same way [console]. No reader memory
is known to overlap the line; that was not checked at run time.

### Spec: the third diagnostic page

Kanon only. Same switch (`TOY_EXIT_STACK`), reader recipe and checks as
the second; a new build ID; one source commit; the page only. With the
switch off the source still gives round 1's file byte for byte.

For code `0x100` with the saved SP in the hook stack, the FAULT, GAME and
R10 rows stay as they are; FROM now shows the address of that page's
bytes. Bytes are read through the cached alias, as now.

- Page 1: 128 bytes from the game's r12 + `0x410`, when they lie in RAM;
  otherwise `R12 NOT IN RAM`. In Kanon's frames these are the error
  routine's saved PR and r8 to r14 (r11 the byte position, r14 the line,
  at r12 + `0x42C`), the message pointer, the layout routine's saved
  registers (its caller's PR, r13 the line's number in its set, r14 the
  set), and the set routine's caller at r12 + `0x468` (which screen).
- Page 2: the word at r12 + `0x42C` (the line). When line - 32 to
  line + 96 lies in RAM: 128 bytes from line - 32 (Kanon's heap block
  header, then the line's length word, character count, 50-byte text,
  active word and first widths); otherwise `LINE <value> NOT IN RAM`.
- On another game's `0x100` exit these offsets show other bytes; nothing
  else changes.

What each answer would mean:

- Header + 4 = 357 (units) and readable text: a live line whose length
  and active words were written over; next, find the writer.
- Another size, or file or picture data: the set used a freed line;
  next, the screen (page 1) and what it waits for.
- Floats where the text should be: an overflow from the line below;
  next, the text over 40 bytes.
- `LINE 00000000`: a zero pointer after all.

Checks: switch off gives round 1's file; the linked worker differs only
in the page code; room (640 bytes free now); `make test-game-vga` and
the recipe's VGA check; `tools/check_gui_lines.py --installed-has` for
`f7ebaa8e` and `37157824`; packaging as the second
(`KUI-CD-Music-Exit-Diagnostic-3-...`). Effort: build high; packaging and
records medium; reading the photos strongest model, max (a wrong reading
costs a console round).

### Not established

- What wrote over the line, or whether the set's pointer was stale.
- Whether Kanon starts from this image anywhere else (another loader or
  an emulator): a free check for the owner, not asked yet.
- Monaco: unchanged.

## The third diagnostic, as built, 5 December 2026

The owner asked for it. Source commit `c6cac9e5d0d9` (same switch
`TOY_EXIT_STACK`), build `c6cac9e5d0d9`, payload CRC `2fbab25b`, 354,424
bytes, SHA-256 `2b12924e…b22240`. The page, for code `0x100` with the
saved SP in the hook stack: FAULT, `GAME PR R14 R13 R12 R11`,
`R10 R9 R8 SP FROM` (FROM is the address of the bytes shown), seven rows
of 128 bytes, the page line. Page 1 from the game's r12 + `0x410`; page 2
from the word at r12 + `0x42C` minus 32, or `LINE NOT IN RAM` and the
word. Any other SP gives the first diagnostic's page.

- With the switch off at label `f178e0bc09d5` the source still gives
  round 1's file byte for byte (SHA-256 `1c64649e…51794`).
- Linked worker against the second diagnostic's: only `report` (1,652
  to 1,760 bytes) and a compiler table's renamed label differ. The
  auxiliary is the same bytes; both low residents differ only in the
  build ID. Worker 50,144 to 50,272 bytes: room 640 to 512 bytes free.
- `make test-game-vga` and the recipe's VGA check pass;
  `tools/check_gui_lines.py --installed-has` passes for `f7ebaa8e` and
  `37157824` (installed K-UI `f178e0bc09d5`).
- Delivered: `KUI-CD-Music-Exit-Diagnostic-3-05DEC2026-1445-CST-c6cac9e.zip`,
  419,117 bytes, SHA-256 `2b43a5e7…3c60bd`. Packager, README, inventory
  and hashes in `evidence/cdda-exit-frames-diagnostic/`. No host render
  of the page; not run on a console; no independent read (not asked
  for).

## The third diagnostic's result, Kanon, 5 December 2026

Two photos, reader `c6cac9e5d0d9`, CD music On, New (X) [console]. The
FAULT, GAME and R10 rows are the second diagnostic's, value for value.

Page 1, from `0x8C00F368` (Kanon's frames; words as stored):

    error routine: PR 8C04277E  r8 0  r9 8C04BD94  r10 80  r11 261
                   r12 10C  r13 261  r14 (the line) 8C87AFC0
    message 8C04BD94, locals 8C1A9268 8C1A9268 (the last cell record)
    layout:        PR 8C0418C0, saved r8 to r12 0,
                   r13 (line number) 7, r14 (the set) 8C0EE4E0
    set routine:   PR 8C01E2FE, saved r8 to r13 0, r14 8C1437AC

Page 2, from `0x8C87AFA0` (32 bytes before the line), as bytes:

    "/chu" 65 01 00 00 "rocket! (usa) (en,ja,fr,de,es)/c" 00
    "uchu rocket! (usa) (en,ja,fr,de,es).gdi" 00 ... 00
    then 00 00 80 41 (16.0) repeated

Reading [console, program]:

- Every prediction of the study holds: the byte position r11 is 609,
  equal to r13 (byte-by-byte layout); the layout was called by the
  set's routine (`0x8C0418C0`); the cells ran out at the last record.
- The line is line 7 of a text set kept in Kanon's own data
  (`0x8C0EE4E0`), drawn by the routine returning to `0x8C01E2FE`. It is
  a live heap block of Kanon's line size: the header's size word is
  `0x165`, 357 units.
- **The line was never given text.** Its text is empty: a single 0 at
  line + 8, which the constructor writes. Every other byte of the text
  area is older memory, which SetText would have cleared (it zeroes 50
  bytes first).
- **Its length word is K-UI's leftover memory.** The bytes around and in
  the line are a lowercased path to the owner's Chu Chu Rocket disc
  image, `.../chu chu rocket! (usa) (en,ja,fr,de,es)/chu chu rocket!
  (usa) (en,ja,fr,de,es).gdi`: K-UI's own data, left in RAM when the game
  started. The length word reads `de,e`, `0x652C6564` (about 1.7
  billion). The constructor never sets the length; Kanon relies on that
  memory holding something harmless.
- With the length 0 the layout takes no cell at all, whatever else
  happens to the line. So zeroed memory there would avoid this failure.
- Not established: what made the line active (line + 0x40) without
  SetText. In the program only SetText sets it in this class; the
  constructor clears it. The layout clears it again, so the photo shows
  0. Whatever it was, a zero length would have made it harmless.
- Not established: what a disc boot leaves at that address. Kanon works
  as a release, so it is something harmless there; zero is the likely
  case, not measured.

Why every reader fails: they all start the game with K-UI's memory left
as it was. The New readers' lease and the CD music reader play no part.

Next (the owner decides): a design for clearing the memory K-UI leaves
behind before a game starts. It is shared start-up code for every reader
and every game, so it needs its own study: which ranges (the game's
free memory above its program, less the reader's resident parts,
lease and the running stage), the time it adds to each launch, and
the console comparison the launch policy asks for.

The owner asked for it on 5 December 2026, with round 1 kept as a
checkpoint first ([cdda-checkpoint-round-1.md](cdda-checkpoint-round-1.md)).
The design, for the CD music reader only: zero the memory from the
program's end to the stage (`8CE00000`) right after the program's
checksum, with its time in the launch record:
[cdda-leftover-memory-clear.md](cdda-leftover-memory-clear.md). Not built.

## Monaco: the study's inputs, 5 December 2026

The owner made `Monaco-startup.zip` with `tools/kui-cdda-startup-bundle.py`
(extractor version 2) from "Racing Simulation 2 - Monaco Grand Prix On-Line
(Europe).gdi", raw 2352-byte data. It is kept in the session's scratch
folder only, never committed. A later session needs it uploaded again.

| File | Bytes | SHA-256 | Note |
|---|---:|---|---|
| `1ST_READ.BIN` | 2,092,772 | `daa1baecf40a2358b79934a050615ec5601ef0c708c68f196d3749cb020e63ad` | CRC32 matches the card's launch record (377,076,673); not scrambled |
| `IP.BIN` | 32,768 | `8fc3debf7628adde5e05dfabfb43c9e60c2e8648634db97914e42157e2edf367` | T-45006D50 V1.002, 2001-06-05, area E; CRC32 matches the record |
| `DATAB/SOUND/MANATEE.DRV` | 33,288 | `8631470a329d0675ff07e2b62ba67c030c628e37d2bbc5fb793e0e5f068e8385` | the game's sound driver |

What the bundle settles before any study:

- **No second program.** The disc's 545 files hold two `.BIN`:
  `1ST_READ.BIN` and `DATAB/CIRCUITS/REALHIST.BIN` (19,808 bytes, which
  the program names as circuit data). No GIN files, no other executable.
  So Monaco is not Quake III's case (a loader whose second program
  overwrites the reader).
- **The program:** its first instructions set CCR and jump to its start-up
  at `8C18DCE0`. Libraries named in it: Shinobi 1.73 (October 2000),
  Ninja, Kamui 1.10, CRI ADX/SFD/MWGSC, and NexGen's network stack
  (NexGenOS, IP, PPP, PPPoE, modem and DC LAN 1.2, November 2000): an
  on-line game with its own network system; it reads the flash
  (`KATANA_FLASH____`).

What the start-up touches between `8C18DCE0` and the reboot is the
study, next.

## Monaco: the study, 5 December 2026

Static only: Monaco's program (above) read instruction by instruction beside
K-UI's sources. Nothing was run. [code] is Monaco's machine code or K-UI's
source, [console] the owner's reports, [inference] reasoning.

### Why the restart shows nothing

- Monaco's SDK hardware set-up (syHwInit at `8C19EFC0`, the first call in
  sbInitSystem at `8C110020`) copies its own exception and interrupt stubs
  to `VBR+0`, `+0x100`, `+0x400` and `+0x600`, with VBR left at the
  bootstrap's `8C00F400`. It then points every slot of its handler table,
  events `0x040` to `0x800`, at one default handler, `8C1BEB34` [code:
  installer `8C1BEC4C`, table loop at `8C1BEDDE`]. Later the SDK replaces
  single slots as it adds handlers: the timers and the video chip write
  their own, and the chain functions add (`8C19E7CC`) or remove
  (`8C19EAD4`, which puts the default back) [code].
- The default never returns to the game. It blocks interrupts (SR.BL),
  saves every register, and calls a debug printer that acts only for four
  development-kit events (`0x300`, `0x340`, `0x380`, `0x3C0`; its text is
  "ADDRESS CHECKER TRAP"). Then it restores the registers and jumps to
  `0xAC000010` [code: `8C1BEB34` to `8C1BEC16`]. That is the system return
  the project already found as this SDK family's default
  ([native-zr-family.md](native-zr-family.md)). On the owner's console it
  is a restart [console: "a hard reboot"; the mechanism is inference].
- So once that set-up has run, two things restart the console: any CPU
  exception (a bad address, an illegal instruction, a floating-point
  fault, a trap), and any interrupt the game has no handler for. The path
  goes neither through the exit pair the reader hooks (rule a) nor through
  the firmware vectors `8C0000E0` and `8C008300`. So the reader sees
  nothing: no page and no report [code].
- A fault in the reader's own code while it blocks interrupts (SR.BL)
  resets the CPU directly, with the same result [code: an SH-4 exception
  taken with SR.BL set resets the CPU].
- This is the SDK's ordinary behaviour, on a disc boot too. It explains
  why Monaco's failure is a silent restart. It does not tell which event
  fired.

### Monaco's start-up, up to the reader's hook

| Step | Where | What it does | Against what every reader keeps |
|---:|---|---|---|
| 1 | `8C010000` | sets the cache control register, jumps to the start-up | none |
| 2 | `8C18DCE0` | fills `8C00C000`–`8C00F3FF` with the stack marker `SEGA` | every resident and service stack ends below `8C00C000` (DOA2's marker, already allowed for in `retail_loader_layout.h`) |
| 3 | `8C18DD20` | zeroes `8C20EF00`–`8C41EE00` and its uninitialised data `8C41EE00`–`8C493D20`; copies 12 bytes | all below the stage at `8CE00000` |
| 4 | `8C106240` (main) | takes a 16,392-byte frame; the stack is about `8C00B3B0` at the hook | inside the hook's checked window, `0C008100` to `0C00F400` (Rayman's case) |
| 5 | `8C0CED40` | reads the cable (port A bits 8 and 9) and sets 50 Hz | **withdrawn** ("read only"): it takes a 16,384-byte frame of its own, and the frames of its calls are written inside the low reader's area; see "Monaco: the start-up stack reaches the low reader" below |
| 6 | `8C10CE06` → `8C10F4A0` | stops all three timers and restarts timers 0 and 1 at Pφ/4; timer 2 stays stopped | the readers read timer 0 only; step 7 puts it back at the SDK's Pφ/64 before the hook |
| 7 | `8C19EFC0` (syHwInit) | interrupts masked (IMASK 15), every interrupt priority 0, the serial port's pins, the system bus, Maple, G2 and PVR DMA defaults (none started), the vectors and table above, the cache, timer 0 | the SDK's normal set-up; it writes nothing in the readers' areas |
| 8 | `8C110086` | calls the heap initializer `8C18F5E4` through the slot the lease readers hook; the pool is `8C493D40`–`8D000000` | the initializer writes the pool's first header and its own list only; it does not clear the pool, so the stage at `8CE00000` is whole when the hook goes back into it |
| 9 | `8C110090` → `8C193FB2` | first video register write (`A05F80E8`), then the rest of the picture set-up: 50 Hz on a television cable | after the hook |

Also checked [code]:

- No instruction writes into the low resident area (`8C004000` to
  `8C008000`) or the firmware vectors; every literal there is data.
  (True of addresses the code names. The stack names none, and it does
  reach that area: see below.)
- Nothing writes into `8CE00000`–`8D000000` before step 8. The SDK's DMA
  defaults name `0CFF0000` without starting a transfer.
- The flash is read through the firmware's flash call (syCfg, `8C1A4F18`),
  as other SDK games do. The NexGen network drivers use the broadband
  adapter's bridge registers; when they first run was not traced.
- Before main, `8C18E0F6` uses a small registry at `8C00FC00`. Its
  pointer at `8C00FFF0` is zero on entry, as on a disc boot, and no reader
  keeps anything there.
- `8C1BEF46` converts an address (store queue to RAM); it writes nothing.

### What differs between the readers

- Standard and the standalone New reader (`e5af01888606`, a demand reader
  with no lease) are done with their stage once the game starts. Under them
  Monaco shows the bootstrap screen, then within a couple of seconds the
  picture distorts and stays black [console]. Monaco sets 50 Hz on a
  television cable (mode `0x7A`; VGA gets 60 Hz, mode 1) [code], which
  fits that picture on the owner's NTSC set. Whether the game keeps
  running behind it is not established.
- Only the CD music reader runs again inside Monaco's start-up. At step 8,
  with interrupts blocked (SR.BL, IMASK 15), its hook calls Monaco's
  initializer, goes back into the stage, takes its lease from the pool's
  bottom through Monaco's own allocator, places and starts the worker, and
  returns [code: `vmu_maple_observe_boot.S`,
  `vmu_native_heap_probe_stage.c`].
- From then on its worker and its card callbacks run inside Monaco, on
  Monaco's vectors. The two serial slots (`VBR+0x25C`, `+0x260`) hold the
  reader's callbacks; every other slot holds the default [code]. K-UI's own
  finder, built for the host (`tools/native_sci_family_probe.c`) and run on
  Monaco's program, finds its vector family: stub `8C1CB614`, common
  handler `8C1CB6A0`, and as the original, where a serial event that is
  not the reader's is passed on, the default `8C1BEB34` [code, host run].
  So such an event restarts Monaco. Which low reader the launch picked was
  not read from its launch record.
- Every refusal in that section ends on a page ("PROBE REFUSED", "MAPLE
  OBSERVER STOPPED") [code]; none was seen [console]. Monaco's picture
  changes only at step 9, after the hook [code]. The owner describes the
  CD music reader's restart as coming right after the bootstrap screen,
  with no mention of the distorted picture seen under the other readers
  [console]. So the restart most likely comes at the hook or in the next
  few calls, before Monaco's first picture [inference].
- Round 1's reader restarted Monaco "before" the bootstrap screen, the
  leftover-clear reader "after" it [console]. The clear keeps K-UI's screen
  up about 0.17 s longer (10 to 11 VB) before the game starts. Both fit one
  restart point right after the game starts [inference].

### Candidates for the CD music reader's restart (none established)

1. A fault inside the hook's blocked section: the stage's heap checks, the
   allocation, or the worker's placement or start. That resets the CPU
   directly. What in Monaco's case would cause it is not known.
2. An interrupt or exception from the worker or its callbacks after the
   hook, reaching Monaco's default. It could be a serial event passed on as
   foreign, or an interrupt the reader enables that has no slot of its own.
3. Monaco's own next calls failing with the reader in place and ending in
   an exception. One example is a shortage of the memory the lease takes (a
   few hundred KiB from the bottom of an 11.4 MiB pool). Monaco's
   allocations after the hook were not examined.

A fourth, found later the same day, is in "Monaco: the start-up stack reaches the low reader" below:
Monaco's start-up stack writes into the reader's low area before the
hook.

Ruled out [code]:

- a menu return or a hooked exit, since each shows the third diagnostic's
  page;
- a write by Monaco into the stage before the hook, or into the firmware
  vectors (a write into the reader's low area was listed here too:
  **withdrawn**, see "Monaco: the start-up stack reaches the low reader" below);
- a second program (Quake III's case);
- the timer changes above (the stack was listed here too: **withdrawn**,
  see "Monaco: the start-up stack reaches the low reader" below).

### Not measured

Everything here is static. Not examined:

- Monaco's code after step 9;
- its allocations after the hook;
- when its network drivers first run;
- the firmware's code at `0xAC000010` (its effect is taken from the
  console result).

### Free checks (no build)

- CD music On: film the screen from the launch to the restart. If K-UI's
  screen goes straight to the Dreamcast logo, the restart comes before
  Monaco's first picture (candidate 1 or 2, near the hook). If a distorted
  or black picture comes first, it comes later.
- Background loading Off (Standard), on the black screen: is there any
  sound, such as music, or menu sounds when buttons are pressed? Sound
  means Monaco runs, and the black picture is its 50 Hz picture on this
  set.
- If a VGA box is ever at hand: Monaco picks 60 Hz there, so its picture
  would show whether it runs under the readers.

### A diagnostic, if the owner asks (not designed, not built)

Superseded by the spec in "Monaco: the start-up stack reaches the low reader" below; the catch
below is kept there as an appendix, not in that build.

A CD music reader built from the leftover-clear reader's source with two
additions:

- The stage's progress lines at the hook ("COLD 20 HEAP INITIALIZER
  RETURNED" to "COLD 22 HEAP ALLOCATION VERIFIED", an existing switch) show
  how far the blocked section got before a direct reset. Whether the CD
  music reader's build accepts that switch is for the spec.
- A catch for Monaco's default: when the lease is taken, every slot still
  holding the default (not the two serial slots) points at a reader page.
  The page shows the event code, the address it came from, SR and PR, and
  then stops. Where that page lives (the worker or the low reader) and its
  room are for the spec.

It would answer which event restarts Monaco, and where. It costs a written
spec, a build, packaging and one console launch with a photo.

## Monaco: the start-up stack reaches the low reader, and the diagnostic's spec, 5 December 2026

Static: Monaco's program [program] read beside this repository's linked
build of `da41b0f76480` [code]; nothing was run. It withdraws two lines of
the study above. The owner, before it: "The film is not going to tell you
anything. It reboots immediately after the bootstrap handoff." The owner
then asked for this spec. No build is made from it without the owner's
word.

### Where Monaco's stack goes before the hook [program]

- The start-up stack begins at the bootstrap's `8C00F400`. main
  (`8C106240`) takes 16,392 bytes; step 5 is entered at about `8C00B3E4`.
- Step 5, `8C0CED40`, saves PR at `8C00B3E0` and takes 16,384 bytes more
  (`mov.w` of `0xC000`, then `add r0,r15`, at `8C0CED42`). Its stack
  pointer is `8C0073E0`: below IP.BIN (`8C008000`), inside the area every
  low reader occupies (`8C004000` to `8C008000`).
- **Withdrawn** (see "The low-area check's result, Monaco" below: the 16
  KiB are written, filled with 0xFF by the flash routine): Those 16 KiB
  are not written in step 5. Their address goes to the
  system configuration's work pointer (`8C191220` stores it at
  `8C1FD958`; `8C191232` clears it before step 5 returns), and the flash
  routine below never uses that buffer (`8C1A4F18` does not read r5).
- The calls' own frames are written below it, in this order:
  - `8C1912F0` saves r14 at `8C0073DC` and PR (`8C0CED5A`) at
    `8C0073D8`, and reserves `8C0073D4`. The work pointer is set, so it
    calls the flash routine.
  - `8C1A4F18` saves r14 (`8C30881C`), r13, r12, r11 and PR (`8C19130E`)
    from `8C0073D0` down to `8C0073C0`, then reserves 60 bytes,
    `8C007384` to `8C0073BF`, as the place `8C1C1C5C` reads the flash
    into. Its calls (`8C1C1ACC`, `8C1C1BD0`, `8C1C1C5C`, `8C1C1CD8`,
    `8C1A4F04`) go lower, to about `8C0072EC`–`8C007340` at the deepest
    [estimate: an approximate walk of their frames].
  - Then `8C117864` (the cable read) saves PR (`8C0CED6A`) at
    `8C0073DC`, over `8C1912F0`'s r14.
- So at the hook the words `8C0073C0` to `8C0073DF` hold Monaco's saved
  registers, and the words below hold whatever the flash calls left, down
  to about `8C0072EC`–`8C007340`.

### What the CD music reader keeps there [code]

Monaco's launch record says `READER 1`: the low reader with the SDK
serial route. In the linked build of `da41b0f76480`
(`build/lc-da41b0f76480/resident-sci.elf`):

| Address | What |
|---|---|
| `8C0072A8`–`8C0072E3` | the menu hook |
| `8C0072E4`–`8C00739D` | `kui_retail_sdk_sci_entry`, the serial interrupt entry |
| `8C00739E`–`8C0073E7` | `__udivsi3`, the compiler's division helper |
| `8C0073E8`–`8C0074F7` | the heap hook |
| `8C0074F8`–`8C007DE7` | the rest of the reader's code and constant data |
| `8C007E00`–`8C007E7F` | its variables; the stack guard word is at `8C007E80` |

- The serial entry is the callback the stage writes into Monaco's two
  serial slots at the hook (the descriptor's callback, `8C0072E4`). It
  runs on the card's serial interrupts. Its first four instructions set
  SR.BL and IMASK 15, so a fault after them resets the CPU at once.
- The division helper has one caller in the reader: the progress count of
  `kui_retail_gd_progress`, inlined into `report` (`retail_async.c`, line
  1102). It divides only while a disc read is pending, so it runs on
  Monaco's disc reads.
- **Withdrawn** (see "The low-area check's result, Monaco" below: step 5
  writes up to `8C00B3DF`): The heap hook, everything above it, the
  variables and the guard are out of reach: the highest byte step 5's
  calls write is `8C0073DF`.

### What follows [inference]

Superseded by "The low-area check's result, Monaco" below: the restart
comes at the hook itself, because the hook's own code is overwritten.

- By the hook, step 5 has written over the division helper's words
  `8C0073C0` to `8C0073DF` for certain, and probably over most of the
  serial entry. Nothing is expected to run them before the hook: the
  bootstrap enters with interrupts masked (IMASK 15), syHwInit masks them
  again, the serial slots get the reader's entry only at the hook, and no
  disc read is made before step 8 [program, as in the study; not traced
  instruction by instruction].
- After the hook, the first serial interrupt or the first disc read runs
  those bytes as code. With SR.BL set the fault resets the CPU; without
  it, Monaco's default handler restarts the console. Either way a restart
  with no page, which fits "immediately after the bootstrap handoff".
- On a disc boot nothing in this area is used once the game runs; that is
  why the low readers use it, and Monaco works as a release.
- `retail_loader_layout.h` already allows for start-up stacks in IP.BIN's
  area (`8C008000` to `8C00F400`: DOA2's marker, Rayman's window).
  Monaco's is the first known to go below it.
- Not established: that the console really holds these bytes at the hook
  (the diagnostic below looks); Monaco's deepest stack later in the game;
  the low layouts of the Standard reader and the standalone New reader
  (`e5af01888606`) in this range. Their failure (the picture distorts and
  stays black) may be this same cause or the 50 Hz picture. The owner's
  set did show the PAL Giga Wing's picture, sitting low (round 1), which
  weakens the picture reading without ruling it out.

### The diagnostic (spec, not built)

The question: did Monaco's start-up change the reader's low code before
the hook, where, and with what?

**Base:** `da41b0f76480`'s source and recipe (round 1's, with
`TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1`). One stage-only change under a
new switch, `TOY_LOW_CHECK=1`. It defines `KUI_STAGE_LOW_CHECK=1` for the
stage's objects only, as `TOY_LEFTOVER_CLEAR` does, and is named in the
build's switch record. Nothing else sees it.

1. **Snapshot.** Immediately before `kui_retail_bootstrap_enter()` in
   `retail_stage.c` (after `install_resident()`, its two lines and any
   pause): copy the selected low reader's linked bytes, from
   `KUI_RETAIL_RESIDENT_ADDRESS` for `resident_bytes`, into a static
   buffer in the stage's memory of `KUI_RETAIL_LOW_ASYNC_LIMIT` minus
   `KUI_RETAIL_LOW_RESIDENT_ADDRESS` bytes (16,000). The stage lies above
   `8CE00000`, which nothing in Monaco writes before the hook and the
   leftover clear does not touch. The build checks that both linked low
   readers fit; the stage also stops with a page before the bootstrap if
   one does not.
2. **Compare.** In `kui_vmu_observe_stage_install`, right after its SR
   and status check and before "COLD 20": compare the same range word by
   word twice, through the cached view (what the CPU sees) and the
   uncached view (what memory holds, which an instruction fetch gets).
   Count the changed words in each. From the cached view, collect runs:
   changed words less than 32 bytes apart join one run.
3. **If anything changed:** a page, then the stage's usual stop:
   - `LOW AREA CHANGED BEFORE HEAP HOOK`
   - `READER` (the low reader the launch chose) and `SP AT HOOK`
     (`c->entry_sp`)
   - `CHANGED WORDS CPU` and `CHANGED WORDS MEMORY`
   - `RUNS`, `FIRST` (the lowest changed word) and `LAST` (the highest)
   - up to four runs, each with its start and end
   - `WORDS 8C0073C0` and `WORDS 8C0073D0`: four words each, cached view
   - `GUARD`: the word at `8C007E80`
   - `LOW AREA CHANGED - PHOTO THEN POWER OFF`
4. **If nothing changed:** `LOW AREA UNCHANGED AT HEAP HOOK` and `SP AT
   HOOK`, held 180 frames (`retail_display_pause(180)`, 3 s), then on
   exactly as `da41b0f76480` goes.
5. Nothing else changes: nothing is written into the low area, and the
   worker, the auxiliary, both low readers and K-UI are the same bytes.

**Predicted** (**wrong**, see "The low-area check's result, Monaco" below:
no page could come) [inference, from the above]: the page comes, with one run;
`FIRST` about `8C0072EC`–`8C007340`; `LAST` `8C0073DC`. `WORDS 8C0073C0`:
`8C19130E`, then three of main's registers. `WORDS 8C0073D0`: `8C30881C`,
an unknown or unchanged word, `8C0CED5A`, `8C0CED6A`. `SP AT HOOK` about
`8C00B3B0`; `GUARD` `4B554947`. The memory count can be lower than the
CPU count if some of those lines are still only in the cache.

**Reading the result:**

| The page | Reading | Next (each asked first) |
|---|---|---|
| Changed: one run ending at `8C0073DC`, the predicted words | Step 5's stack wrote over the reader's code: the cause | a fix, designed and specified first (below) |
| Changed, elsewhere or other words | another writer in the low area; the runs say where | a static study of those addresses |
| Unchanged, then the restart | the low area was whole at the hook; the restart comes later | the catch for Monaco's default (appendix), its own spec |
| Unchanged, and Monaco plays | not predicted; the 3 s hold is the only difference | record and ask |
| No page, then the restart | the restart came before the hook's stage side | a study of what runs between the bootstrap and the hook |

**The build's checks** (nothing more without asking):

1. Switch off: at label `da41b0f76480` the source gives the delivered file
   byte for byte (SHA-256 `b2bd8ea7…`, payload CRC `307800FA`).
2. Switch on: the worker, the auxiliary, both low readers and the worker
   image the same bytes as the switch-off build; only the stage differs.
3. The comparison on the host, from the same C source: nothing changed;
   one word; Monaco's predicted pattern with one unwritten word inside
   (one run); two areas more than 32 bytes apart (two runs); more than
   four runs (the count right, the first four shown); cached and
   uncached views that differ.
4. The linked stage: the snapshot is the last call before the bootstrap
   entry, after every stage write into the low area; the comparison is
   the first call after the SR and status check; the buffer lies in the
   stage's memory above `8CE00000` and below
   `KUI_RETAIL_STAGE_MEMORY_END`; both low readers fit it.
5. `make test-game-vga` and the recipe's VGA check.
6. `python3 tools/check_gui_lines.py --installed-has f7ebaa8e 37157824`:
   PASS (K-UI `f178e0bc09d5` installed).
7. One independent read of the diff.

**Delivery:** a module-only manual-copy ZIP against K-UI `f178e0bc09d5`:
`KUI/apps/games/retail-native-cdda.kui` (the diagnostic) and
`CONTROL/KUI/apps/games/retail-native-cdda.kui` (`da41b0f76480`, the
reader that fixed Kanon, to put back after the test). Named like the last
one: `KUI-CD-Music-Low-Check-<date>-<time>-CST-<label>.zip`. The README's
first lines: send back a photo of the page (or say that none came),
`KUI/SURVEY/STREAM.TXT`, and a photo of Diagnostics' first line, which
must name `f178e0bc09d5`.

**The console test:** one launch of Monaco Grand Prix Racing Simulation 2
On-line, T-45006D50, V1.002 (PAL), with CD music On and Background
loading "On - New (X)". Then the `CONTROL/` file goes back.

**Cost:** a build from this spec, its checks, packaging, one launch and a
photo.

### Appendix: the catch for Monaco's default (not in this build)

For "unchanged, then the restart". At the hook, only for Monaco's exact
program and only when the bytes are the expected originals, replace the
first 12 bytes of the default handler at `8C1BEB34` with
`mov.l @(4,pc),r0` (`D001`), `jmp @r0` (`402B`), two `nop` (`0009`) and,
at `8C1BEB3C`, the address of a reader entry. That entry reads the event
code (r4), the interrupted PR, PC, SR and stack pointer from the common
handler's frame (r15 plus 216, 220, 224 and 228), and TEA, EXPEVT and
INTEVT; it shows them on the runtime fault page and stops. The patch is
written back from the operand cache (OCBP) and the instruction cache is
reset (CCR.ICI) from uncached code. Its own spec and checks when asked.

### If the cause is confirmed: directions for a fix (not designed)

- Keep live low code out of a start-up stack's reach: link the low reader
  so that its top, next to IP.BIN, holds only what runs before the game
  (the stage-time set-up), with the serial entry, the division helper and
  the disc hook at the bottom. How deep a game's stack may go still needs
  a bound.
- Check the low area at the hook and put the reader's bytes back from the
  stage's copy. Only the lease readers have a hook (not Standard or the
  standalone New reader), and it does not cover a deep stack later in the
  game.
- A host sweep for this kind of failure over every program: large frames
  on the start-up path before the hook, and how far below `8C008000` they
  reach. It needs the programs uploaded again.

Each is its own study and console comparison, asked first.

## The low-area check as built, with the put-back, 5 December 2026

Built from the spec above. At the owner's request ("Also try that obvious
fix") the same reader also carries the second fix direction, the put-back,
so this round stacks two changes: the check (`TOY_LOW_CHECK`) and the
put-back (`TOY_LOW_REPAIR`). Not yet run on a console.

**Source:** `523b48f5` (the check), `fb6389a2` (the put-back), `e224d4a9`
(the reviewer's fixes, below). Evidence and packager: `3f8137ae` and the
commit after this record.

**What it does.** The stage copies the low reader's linked bytes (16,000
bytes of stage memory, the length recorded) as the last step before
bootstrap 2. At the heap hook, before anything else but the control
block, it compares them with RAM (uncached, first) and with the CPU's
cached view.
- Unchanged: one line, "LOW AREA UNCHANGED AT HEAP HOOK", with the stack
  pointer, for 3 s; then the reader goes on as before.
- Changed: the page "LOW AREA CHANGED BEFORE HEAP HOOK" (reader, bytes,
  stack pointer at the hook, changed words in each view, runs, first and
  last, up to four runs, the words at `8C0073C0` and `8C0073D0`, the
  guard) for 10 s; then the differing words are written back, the span is
  published (written back from the operand cache, instruction cache reset
  from uncached code), and compared again. All zero: "PUT BACK" for 2 s
  and Monaco goes on. Anything left: "LOW AREA REPAIR FAILED" and a stop.

**The file:** `KUI/apps/games/retail-native-cdda.kui`, 356,416 bytes,
SHA-256 `e1a1a23166af83f1422ca463ab70a916945e11ee78ffde332957a738181ccbab`,
build `e224d4a93bf9`, payload 356,352 bytes, CRC `b9885a17`. Copy in
`docs/evidence/cdda-low-check/retail-native-cdda-e224d4a93bf9.kui`.

**The ZIP:** `KUI-CD-Music-Low-Check-05DEC2026-1822-CST-e224d4a.zip`,
421,979 bytes, SHA-256
`2204d0d5299240474261a2215cffaaae34cbd35bf598d2c1e9965e516c97b802`.
`CONTROL/` holds `da41b0f76480` (SHA-256 `b2bd8ea7…`, CRC `307800fa`).
README, inventory and sums in `docs/evidence/cdda-low-check/package-*`.

**Checks run, all PASS:**
1. Switches off at label `da41b0f76480`: `b2bd8ea7…`, the delivered
   reader byte for byte.
2. Same label with and without the switches: worker, auxiliary, both low
   residents and the maple worker identical; only the stage differs.
3. `tests/test_stage_low_check.py --build build/lr-e224d4a93bf9`: seven
   host cases of the comparison; in the linked stage the copy is 16,000
   bytes in stage memory, both residents fit in whole words, no call
   between the copy and bootstrap 2, the length recorded before it; at the
   hook only the control block, the refusal page and the stop come before
   the comparison; RAM compared before the cached view; the put-back
   publishes and compares again right after.
4. `make test-game-vga`.
5. `tools/check_gui_lines.py --installed-has f7ebaa8e --installed-has
   37157824` (K-UI `f178e0bc09d5` installed).
6. One independent read. Its findings, fixed in `e224d4a9`: the cached
   pass ran first, so its write-backs would have made RAM match and the
   MEMORY count could never differ (now RAM first); the page lacked the
   READER row (added); the test did not check the order of the views
   (added).

**Not checked, left unmeasured by the step's scope:** a host test of which
words the put-back selects, and a linked check of the publish call's
arguments (begin and length). Both were in the reviewer's list; adding
them is a further pass to ask for first.

**Reading the result** follows the spec's table. A page, then Monaco
running, means the stack wrote over the low reader and putting it back is
enough for the start. A page, then the same restart, means the write was
real but the put-back is not the whole answer (a later write, or the
cause is elsewhere). No page means the low area was intact at the hook,
and the cause is elsewhere (the appendix's catch is then the next step).
**Withdrawn** (that last reading): no page also comes when the hook itself
is overwritten, which is what happened; see the next section.

## The low-area check's result, Monaco, 5 December 2026

The owner filmed one launch of Monaco Grand Prix Racing Simulation 2
On-line (T-45006D50, V1.002, PAL) with reader `e224d4a93bf9` and wrote:
"Yeah that did nothing. Figure this out". No `STREAM.TXT` and no
Diagnostics photo came back, so K-UI `f178e0bc09d5` and the selected
module are the README's precondition, not confirmed; the launch's
settings were not stated. Evidence (the owner's words and the video
reading; the video is not kept):
`evidence/cdda-low-check/console-2026-12-05/`.

### The video [console]

- The stage's lines come as usual, the last "ARMING HOOK" at 6.07 s. The
  page then stays as it is, with no further line where the next one would
  go (row 416, inside the picture on this set). At 6.73 s, 0.66 s (about
  40 frames) later, the picture breaks and the console restarts.
- Neither of the check's outputs came: no "LOW AREA UNCHANGED AT HEAP
  HOOK" line, no "LOW AREA CHANGED BEFORE HEAP HOOK" page. The spec's row
  is "No page, then the restart": the restart came before the stage's side
  of the hook, and the next step is a study of what runs between the
  bootstrap and the hook. Below is that study: static, Monaco's program
  read beside the delivered build; nothing was run.

### What runs between the bootstrap and the hook [program]

1. main (`8C106240`) first calls step 5, `8C0CED40`. It saves PR, takes
   16,384 bytes (`8C0CED42`–`8C0CED44`) and passes the new stack pointer,
   `8C0073E0`, to `8C191220` (`8C0CED4A`), which stores it as the system
   settings' work pointer at `8C1FD958`.
2. `8C0CED56` calls `8C1912F0`. It loads that pointer into r5
   (`8C191302`) and calls `8C1A4F18` with r4 = 0 (`8C19130A`).
3. `8C1A4F18` leaves r5 as it is and calls `8C1C1ACC` with r4 = 2
   (`8C1A4F24`–`8C1A4F2A`): open flash partition 2, the system settings,
   with that work buffer.
4. `8C1C1ACC` gets the partition's place and size from the firmware's
   flash call (`8C1CC274`), reads its first 64 bytes (`8C1CC288`) and
   checks them: `KATANA_FLASH____` (`8C1C1674` against the string at
   `8C1F96BC`), the partition number, and a type of 0 or 1. When they
   hold (a formatted settings partition: every console that keeps its
   date and language), it records the work pointer in its state
   (`8C1C1B32`), fills the buffer with 0xFF for the partition's size, 16
   KiB (`8C1C1BAC`–`8C1C1BB4`, the byte loop at `8C1C16C0`), and then
   (`8C1C17AA`) reads the header into the buffer's first 64 bytes and the
   block map, the partition's last 64-byte block, into its last 64 bytes.
5. So from step 5 on, `8C0073E0`–`8C00B3DF` holds the header
   (`8C0073E0`–`8C00741F`), 0xFF, and the block map
   (`8C00B3A0`–`8C00B3DF`). The calls' own frames lie below it, down to
   about `8C0072EC`, as found before.
6. Steps 6 and 7. In step 7, syHwInit's cache set-up (`8C19DE08`, run
   uncached from `8C19EFD8`) first writes every data-cache line back and
   empties it (`8C19E64C`, a write to each entry of the cache's address
   array), then loads the cache control register and resets both caches.
   Monaco's own saved return addresses sit in unwritten cache lines at that
   moment and survive it, so the lines are written back first [code;
   inference]. Memory, not only the cache, holds the fill by step 8.
7. Step 8 (`8C110084`–`8C110086`): Monaco loads the slot at `8C1100FC`,
   which the stage armed with the reader's heap hook `8C0073E8`, and calls
   it. There it finds the header's bytes 8 to 63 (`LASH____` and the
   partition's fields), then 0xFF.

### What the fill covers in the reader [code]

From `build/lr-e224d4a93bf9/resident-sci.elf` (the same low reader as
`da41b0f76480`):

| Address | The reader's | At step 8 |
|---|---|---|
| `8C0072A8`–`8C0072E3` | menu hook | not reached; the frames end about `8C0072EC` [estimate] |
| `8C0072E4`–`8C00739D` | serial entry | the flash calls' frames, from about `8C0072EC` [estimate] |
| `8C00739E`–`8C0073E7` | division helper | frames to `8C0073DF`; the header's first 8 bytes |
| `8C0073E8`–`8C0074F7` | heap hook | the header's bytes 8 to 63, then 0xFF |
| `8C0074F8`–`8C007DE7` | return hook, lease, finish, constants | 0xFF |
| `8C007E00`–`8C007E7F` | variables: hook state, the menu original, the control block (`8C007E20`), the heap original (`8C007E60`) | 0xFF |
| `8C007E80`–`8C007FDF` | guard and hook stack | 0xFF |

### Why nothing showed, and the restart [code; inference where marked]

- The check and the put-back are in the stage, and the heap hook calls
  them. The hook's code was gone before Monaco called it, so neither ran.
  Had the code survived, its variables would not have: the control block
  reads 0xFFFFFFFF, not armed.
- The CPU runs the header's bytes and the 0xFF as code. The first
  undefined instruction or bad address raises an exception [which one:
  inference]. Step 7 pointed Monaco's handler table at the default
  `8C1BEB34`, which jumps to the system return `0xAC000010`: the restart,
  with no page (as in "Why the restart shows nothing" above).
- The 0.66 s from "ARMING HOOK" to the break covers the stage's last work
  (the leftover clear, about 0.17 s, and the copy), Monaco's steps 1 to 7
  and the firmware's restart. The split was not measured.
- It fits every CD music reader result on Monaco so far: round 1 and the
  leftover-clear reader both restart before Monaco's first picture [as
  before, inference for the point].

### Withdrawn

- In "Where Monaco's stack goes before the hook": "Those 16 KiB are not
  written in step 5 … (`8C1A4F18` does not read r5)". It does not read r5
  itself, but it passes r5 on unchanged to `8C1C1ACC`, which fills the
  buffer and reads into it.
- In "What the CD music reader keeps there": "The heap hook, everything
  above it, the variables and the guard are out of reach". All are
  written.
- "What follows" and the spec's prediction: the restart comes at the hook
  itself, not at the first serial interrupt or disc read after it; the
  predicted page (one run ending at `8C0073DC`) could not appear.
- In "The low-area check as built": "No page means the low area was
  intact at the hook". No page came because the hook itself was
  overwritten.

### Not established

- Standard and the standalone New reader, where the picture distorts and
  stays black: their low layouts in this range were not read. If code of
  theirs that runs during play sits above `8C0072EC`, the same fill
  reaches it; the 50 Hz picture is the other reading.
- Monaco's stack later in play. Its other large frames are 11,660 bytes
  (`8C01CF60`), 6,288 (`8C080620`) and 6,028 (`8C1475E6`, `8C146F2A`)
  [program, a scan of frame sizes]. Whether any reaches below `8C008000`
  depends on call depth, not traced. Monaco's other flash-settings reads
  stay out of the low area: `8C01B082`, `8C01B0F0` and `8C115350` take 16
  KiB from the heap; `8C125248`'s three callers pass no buffer, so it
  takes the heap too; main's `8C106324` uses main's frame, above
  `8C008000` [program].
- Other games: whether any other program puts a start-up work buffer or
  frame in `8C004000`–`8C008000` before its hook. A sweep needs the
  programs uploaded again.

### Directions for a fix (none designed or built)

1. **Enter the hook from out of reach and put the reader back first.**
   The stage arms the slot with a small entry in the stage's memory
   (whole at the hook in Monaco; the installer already runs there)
   instead of `8C0073E8`. With interrupts blocked, the entry copies the
   reader's area back from the stage's copy, writes it back from the
   cache, resets the instruction cache from uncached code, and then
   enters the reader's own heap hook as now. The copy in `e224d4a93bf9`
   holds the linked bytes only (15,848); the variables the stage sets
   when it arms the hook, and the guard, must come back too. How, and
   whether the check's page stays as a first step, is for the spec. It
   applies to every lease game, not only Monaco. It covers writes before
   the hook, not writes during play. **Specified** (the owner's choice, 5
   December): [cdda-hook-putback.md](cdda-hook-putback.md). Not built.
2. **Monaco only:** give step 5 another buffer with a patch for Monaco's
   exact program. Smaller, but a title rule.
3. **Keep the reader's top clear:** no room. The low reader is 15,848 of
   the 16,000 bytes, and nearly all of it is used after the hook.
4. **A host sweep** of every program for start-up frames and work
   buffers below `8C008000` before the hook, to tell how many games share
   this. It needs the programs uploaded again.

Each is asked first.
