<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Deep Fighter's RET page: diagnosis

19 December 2026, about 22:00 CST (20 December UTC). Opus at max effort,
with the owner's go-ahead for this step. Host reading and host emulation
only. No source change, no build for delivery, no console run. Evidence:
[evidence/cdda-deep-fighter-ret-2026-12-20](evidence/cdda-deep-fighter-ret-2026-12-20/README.md).

Tags: [program] read in the owner's programs or IP.BIN files (addresses
and short facts only); [code] K-UI's source or a module's bytes;
[record] an earlier K-UI document; [console] the owner's run; [count]
computed on the host (a scan, a count or a run of the host model);
[inference] reasoning, not a reading.

## The finding in short

1. **The game exits by itself.** Deep Fighter's own `main` calls the
   BIOS menu (system function 1). K-UI's resident answers that call with
   the RET page. In this build nothing else shows RET. [code] [program]
   [count]
2. **Why.** At its start the game checks that the disc in the drive is
   Deep Fighter disc 1 of 2. It asks the BIOS's disc check (system
   function 2), then reads the current disc's header at `8C008100`. The
   real BIOS writes that header there. K-UI's resident answers "unchanged"
   and writes nothing. So `8C008100` still holds the boot record's track
   table, the parse finds no "1/2" in it, and the check fails for disc 1
   and for disc 2. The game then leaves for the menu. [program] [code]
   [record] [count]
3. **All four discs.** The four programs share this code. Each checks its
   own product number. Each fails the same way. Region, VMU, memory and
   the RAM map play no part. [program] [count]
4. **Not the map build.** The production standalone reader's source
   (`5032d31d211d`) answers function 2 the same way and loads the IP the
   same way. The same RET is expected there. Every other Games reader
   answers function 2 without writing the header, by code and record.
   [code] [record] [inference]
5. **Fix.** Make the resident's function 2 answer also write the booted
   disc's 256-byte header to `8C008100`, as the BIOS does (option A). In
   the host model that lets all four programs pass their start check.
   What comes after is not known. [count] [inference]

**Confidence.** High that this check fails under K-UI on all four discs
and leads to RET: it is the program's own logic, and from the start-up
init to the exit no made-up value decides the model's path except the
disc check's answer, 0, which is what K-UI gives. Medium-high that it is
what happened on the console: the host cannot run the engine start to
its end, so an earlier failure on the console is not excluded. Nothing
points to one. See "Not established".

## The evidence

### 1. What the console showed

- K-UI `cc6766ddcea1`. The standalone slot held the map build
  `51494846b661` (payload CRC `1ECE2350`). Background New (X), CD music
  Off, Virtual VMU Off, RAM patches Off, cold boot. [console]
- Discs 226 (E T17704D 05, CRC-32 `A0CB8AAD`), 228 (E T17704D 09,
  `6244609A`), 230 (E T17704D 18, `2C76F727`) and 232 (U T17705N,
  `B30FAF5A`). The owner ran disc 1 of each. [console]
- One photo: `RET`, `BUILD 51494846B661`, RAM row
  `00000000 FFFFFFCC FFFFFFFF 7FFCFFFF`, LOW row
  `00000000 00000000 9C000000 FFFFFFFF`. The owner says all four discs
  showed the same page. [console] [record: `part-b/rows.txt`]
- Decoded: above the program's end (`8C424000`) the game wrote only
  `8C42A000`–`8C42E000` (8 KiB pages) and something in each 128 KiB page
  of `8C480000`–`8C4C0000`. Everything else up to `8CFE0000`, outside
  the stage's window `8CE00000`–`8CE40000`, still held the stage's
  pattern. [console] [record: `part-b/decode.txt`]

### 2. Who can show RET in this build

- The rebuilt map module equals the delivered bytes (SHA-256
  `1023d060…2b847`). [code: `reader-ret-sites.txt`]
- The whole module holds one NUL-delimited `RET` string. It sits in the
  low resident's image. Only `kui_retail_menu_return` loads it.
  [code: `reader-ret-sites.txt`]
- Only the menu hook reaches `kui_retail_menu_return`. The hook is
  installed at the BIOS system vector `8C0000E0`. It takes that branch
  when R4 = 1 (function 1, the BIOS menu). [code]
- The reader's own stops print `GD STOP` (three places in
  `kui_retail_resident_dispatch`). The resident never calls through
  `8C0000E0` itself; it only saves the old entry and installs the hook.
  [code]
- So RET means some code called function 1. The page does not print the
  caller in this build (that needs `KUI_NATIVE_OCRAM_BOOTSTRAP`). [code]
- This settles the map round's open question. The Early SDK CART
  round's RET-like page was the CD music worker's exit page borrowed by a
  GD stop. This reader has no such path. [code] [record]

### 3. The game's path to the exit (226; the others alike)

- `main` (`8C11FAFA`) sets up the heap, moves its stack to the top of a
  32 KiB block (`8C42B6E0` in the model) and starts the RenderWare
  engine. Then it calls the outer game routine `8C092DA0`. When that
  returns, `main` shuts down and calls function 1 at `8C11FBB2`. Its
  engine-failure path ends at the same call. [program]
- The outer routine first calls the start-up init `8C085700`. If that
  returns 0, the outer routine returns at once. [program]
- The start-up init waits for the drive, then calls the identity check
  `8C141D46` with the product `T17704D 05` and disc 1 (`8C08577A`). If
  that fails, it tries disc 2 (`8C0857E4`). If both fail, it returns 0
  (`8C0859BA`). The init has no exit of its own before the check, and
  the model takes none. [program] [count]
- After a passed check it allocates a large block and clears 512 KiB of
  it. If that allocation fails it also exits. [program]
- The game has 19 places that load or branch to its menu-exit routine
  (`8C183140`). The page cannot tell them apart; the model reaches
  `main`'s. [program: `sites.txt`] [count]

### 4. The identity check

- `8C141D46` loops: an idle helper (`8C183FE0`), then `8C183148`, which
  purges the operand cache and jumps through `8C0000E0` with R4 = 2.
  It repeats while the answer is negative (busy). A positive answer
  (disc changed) makes the check return 0, a failure. [program]
- On 0 it parses the current header (`8C186656`, which reads
  `8C008100`). It needs a valid "N/M" disc field at `+0x2B` (digits, by
  the game's character table), then compares the product number at
  `+0x40` and N with the caller's. [program]
- The program has a twin parse of `8C008000`, the booted header
  (`8C186640`), and an accessor that returns both addresses. So the game
  treats `8C008000` as the boot copy and `8C008100` as the current disc.
  [program] [inference]

### 5. What K-UI leaves at `8C008100`

- The stage reads the image's 16 IP sectors, unchanged, to `8C008000`
  and checks their CRC. Its comment: "The owner's IP metadata/TOC stay in
  place throughout." [code: `retail_stage.c`]
- The resident answers function 2 with `rts; mov #0,r0` and writes
  nothing (`KUI_RETAIL_NATIVE_DISC_CHECK=1`, no session controls).
  [code: the map build's switches and its linked hook, in
  `reader-ret-sites.txt`]
- So `8C008100` holds the IP's bytes from offset `0x100`: `TOC1` and the
  track table. At `+0x2B` they are `01 02 1B 04` (226, 232),
  `01 7A 58 04` (228) and `01 5D 54 04` (230), not "1/2". [program]

### 6. What the BIOS leaves there

- After a zero answer, Windows CE's GD driver copies 256 bytes from
  `8C008100` as the current disc's block. [record:
  `windows-ce-polling-review-2026-10-02.md`]
- Flycast's BIOS model reloads 7 sectors from the disc's start to
  `8C008100` on function 2. [record: same file]
- Deep Fighter parses `8C008100` right after its function 2 call.
  [program]
- So, on a console, `8C008100` holds the booted disc's IP header after
  function 2. [inference from the three]
- Each disc's own header gives "GD-ROM1/2" (disc 1 of 2) and its product
  number. [program: `sites.txt`]

### 7. The model runs

The host model is the F-1 study's SH-4 model (made-up values for hardware,
firmware and floating point are marked). It runs the four programs at the
addresses `find_sites.py` finds by pattern (226 also by hand). [count]

- **The check alone**, 16 runs (4 discs × disc 1, 2 × two answers):
  - K-UI's answer (r0 = 0, nothing written): the check returns 0 for
    disc 1 and disc 2 on every disc.
  - The BIOS's answer (the disc's start copied to `8C008100`): disc 1
    returns 1 and disc 2 returns 0 on every disc, as it should.
  - The only branches on a made-up value are the two tests of the
    function 2 answer (`8C141D62`, `8C141D66` in 226). Both answers give
    r0 = 0 there, which is what K-UI's resident returns.
  [count: `check-runs.txt`]
- **The start from the entry**, both answers. The engine start, the idle
  helper and the skeleton end are skipped (see the evidence README for
  why). [count: `start-runs.txt`]
  - K-UI's answer, all four discs: start-up init, check disc 1, parse,
    check disc 2, parse, return 0, `main`'s exit call, function 1. The
    function 1 caller is `8C11FBB6` (226, 230), `8C11FEF6` (228) and
    `8C11FDD6` (232). From the start-up init to function 1 the only new
    made-up branches are the two answer tests in each check.
  - The BIOS's answer, all four discs: the check passes for disc 1. The
    run goes on, allocates the block and clears it (`8C50A000`–
    `8C58C000`). It stops about 2.6 million steps later at a jump through
    a made-up value, a model limit.
- **226 with nothing skipped**: the model's engine start fails after about
  50 million steps (no interrupts or video). `main` then exits by its
  engine-failure path, through the same call. [count:
  `start-226-nothing-skipped.txt`]
- The Python model of the parse agrees: K-UI's memory gives an invalid
  disc field on all four; the header gives disc 1 of 2 and a matching
  product. [count: `sites.txt`]

### 8. The console's rows against the model

- LOW row: the console wrote `8C42A000`–`8C42E000`. In the LOW row's
  range (`8C424000`–`8C470000`) the model writes exactly these pages
  before the exit, with or without the engine start. They hold `main`'s
  new stack. [console] [count]
- RAM row: the console wrote in both pages of `8C480000`–`8C4C0000`. The
  model's engine start writes `8C48A000`–`8C49C000` before it fails, and
  nothing in `8C4A0000`–`8C4C0000`. That fits a console engine start
  that ran at least as far as the model's; the rows do not say which
  code wrote there. [console] [count] [inference]
- Above the program's end the console wrote no 512 KiB run. The heap
  starts there, and the code after a passed check clears 512 KiB of a
  heap block. So the console did not pass the check, or did not reach
  it. [console] [program] [inference]
- These rows fit the check failing. They also fit an engine start that
  failed later on the console. The host cannot tell these apart.
  [inference]

### 9. All four discs

- The four programs have the same routines at shifted addresses (226 and
  230 at the same ones). Each checks its own product number with disc 1,
  then disc 2. [program: `sites.txt`]
- Each IP says "GD-ROM1/2". All four boot records hold `TOC1` at
  `+0x100`. [program]
- So the check fails on every disc, whatever the region or language.
  [count] [inference]

### 10. The production standalone and the other readers

- At `5032d31d211d` (the owner's installed standalone, per the combined
  round's `launch-timing.txt`) the menu hook's source and the stage's IP
  load are identical to the map build's. Its recipe
  (`Makefile.native-standalone-general`, which includes the DOA2 recipe)
  sets `KUI_RETAIL_NATIVE_DISC_CHECK=1` and no session controls.
  [code: `reader-modules.txt`] [record: `cdda-b1-map-round.md`]
- The repository's production standalone module (screen label
  `e5af01888606`) holds the same hook instructions and one `RET`
  string. [code: `reader-modules.txt`]
- The owner's installed `5032d31d211d` bytes are not in the repository.
  They were not read. [record]
- The map build adds only the RAM fill and the page's rows. The fill
  starts at the program's end (`8C424000` here), far above `8C008100`.
  [record: `cdda-speed-devils-ram-map-delivery.md`] [console]
- So the production standalone should show the same RET. [inference]
- Other readers: every installed Games reader's resident answers
  function 2 itself, "unchanged" [record: `cdda-disc-check-a1-spec.md`].
  With session controls (`Makefile.vmu-native-session-controls` only) it
  returns the changed flag and writes nothing. The Windows CE route
  answers 0 and writes nothing. A reader built with the switch off
  forwards to the BIOS, which would read K-UI's disc or an empty drive.
  [code] So no route writes Deep Fighter's header. [inference]
- Deep Fighter is refused for CD music (no heap initializer slot).
  [record: `library-compat-us.md`]
- What the host cannot show: any console run of Deep Fighter on another
  reader. There is none on record. [record]

### 11. Other programs that read the current header

- 48 of the 426 corpus programs name `8C008100`. [count:
  `corpus-header-readers.txt`]
- 15 use the SDK's current-header parse from code: Deep Fighter ×4,
  Alone in the Dark ×3 (040, 042, 046), Dave Mirra ×2 (206, 207),
  Dragonriders ×2 (283, 284), Sakatsuku Tokudaigo 1 and 2 (1033, 1035),
  J-League Pro Soccer Club Maker (596) and Sakatsuku File Download (597).
  [count]
- Only in Deep Fighter and Alone in the Dark is the routine around that
  use reached by a literal load or a branch (Alone in the Dark: 9
  places). For the others none was found; calls through tables are not
  followed. [count]
- Dave Mirra loops on function 2 at its start and passed it on the
  console under fix A1 (CD music reader). Its header parse has no caller
  found. [record: `accepted-progress.md`, A1 spec] [count]
- Alone in the Dark is refused for New (SDK heap family not resolved).
  [record: `library-compat-us.md`]

## Fix options, ranked

### A. The resident's function 2 answer also writes the header (recommended)

- **What.** In the `KUI_RETAIL_NATIVE_DISC_CHECK` branch of the menu
  hook, copy the booted disc's 256-byte IP header to `8C008100`, then
  return 0 as now. Behind a new switch, in the standalone recipe first:
  the owner ran Deep Fighter there, and CD music is refused for it. One
  behaviour change in one commit. [design] [record]
- **For the spec to settle.**
  - The source of the 256 bytes. `8C008000` is K-UI's CRC-checked copy,
    and games treat it as the boot copy [program]. A saved copy would
    survive a game that writes there, but costs low-resident space; the
    resident's `.bss` ends at `8C007EA0` and its stop stack starts at
    `8C007FF0` [code]. The size of the hook's new code must be measured.
  - Cached or uncached writes. Deep Fighter purges the operand cache
    before the call and reads through the cache after [program].
  - Routes to leave out: the Smash native menu and return loaders and the
    VC2 CE late route keep K-UI code at `8C008100`/`AC008100` [code].
    The CE route answers through its own path [code].
  - Whether to fill all 7 sectors, as Flycast's model does, or only 256
    bytes, as CE reads [record]. The parse needs `0x4A` bytes [program].
- **What it changes.** After a program's first function 2 call,
  `8C008100`–`8C0081FF` holds the header instead of the boot record's
  track table, as on a console [inference]. It reaches every program
  that calls function 2 on that reader. Host checks can show which.
- **Odds.** High for Deep Fighter's start check: the model passes disc 1
  on all four discs with this answer [count]. Unknown after it.
- **Cost.** Spec: Opus, high effort (it extends the accepted function 2
  answer). Build: high. Then one console run (below).

### B. The stage writes the header once, at launch

- **What.** Before the handoff, the stage copies the header to
  `8C008100`. No resident change. [design]
- **What it changes.** Every program on that reader sees the header from
  its first instruction, also those that never call function 2. On a
  console the track table is there until the first function 2 call
  [inference]. Whether any program reads it before then is not read.
  A program that later writes there would not get the header back.
- **Odds.** As A for Deep Fighter's start. A wider change.
- **Cost.** Spec high, build high, with broader host checks.

### C. A Deep Fighter title change

- **What.** Point the current-header parse at `8C008000` instead: one
  32-bit word per program, at `8C186778` (226, 230), `8C186AB8` (228)
  and `8C186978` (232). The pointer accessor loads the same word.
  [program: `sites.txt`]
- **What it changes.** Only these four programs. Host checks would show
  every other program unchanged, so no control is needed (owner's rule
  of 13 December). The disc-swap code would then always see the booted
  disc. [inference]
- **Odds.** As A for the start.
- **Cost.** The standalone reader has no patch seed: RAM patches are
  built only into the ordinary native stage (`Makefile.dc`) [code]. A
  title route for the standalone is new machinery: spec at Opus high,
  a larger build than A.

### D. No build: the owner's RAM patch (not recommended as the next step)

- **What.** One RAM patch slot: the word in C, value `8C008000`. [program]
- **Limits.** The GUI refuses RAM patches unless the selected module
  carries a blank patch seed; the standalone (Background New) does not.
  So this would run Deep Fighter on another reader, where it has no
  console record. RAM patches are themselves recorded as "console
  acceptance pending". Which settings pick a module with the seed is not
  checked here. A pass would not show that the standalone passes; a
  stop would not say why. [code: `games_retail.c` `fill_ram_patches`]
  [record: `audit-legacy-games.md`] [inference]
- **Cost.** No build. A medium-effort host check of the route first.

## Console run

None is needed for this diagnosis. The host settles the mechanism, and a
run of the unchanged reader would show the same page.

The next run should be fix A's, from its spec: Deep Fighter disc 1
(226, E T17704D 05, CRC-32 `A0CB8AAD`) on the standalone build with A,
Background New, CD music Off, Virtual VMU Off, RAM patches Off, cold
boot, one launch. It answers two questions: does the game pass its start
(no RET page), and how far does it play. The spec chooses its controls
(at most two).

## Not established

- **Whether the console reached the check.** The model cannot run the
  engine start to its end. The console's rows fit a failed check and also
  a later engine failure (section 8). Nothing points to the second.
- **What the console BIOS writes on function 2**, and how much. The
  record cites Flycast's model (7 sectors) and Windows CE's driver
  (256 bytes). The parse needs `0x4A` bytes.
- **What follows a passed check.** The model stops about 2.6 million
  steps later at a made-up jump. Later stops on the reader's GD service,
  the game's heap or elsewhere are not read.
- **Disc 2 and disc swaps.** The other check callers (a disc-swap state
  machine at `8C07CF0C`, and `8C0CCE48`/`8C0CCEA4` in 226) are not
  traced. The owner ran disc 1 only.
- **The owner's installed `5032d31d211d` bytes.** Not in the repository;
  source and the repository's module were read instead.
- **Other readers on a console.** By code and record only.
- **The other header readers.** Whether Alone in the Dark runs its check
  at start, and what it does on failure. For the other 8, whether their
  parse runs at all (table calls not followed).
- **Model skips.** The idle helper and the skeleton end were not run.
- **Option D's route.** Which settings select a module with a patch
  seed, and whether Deep Fighter runs there.

## Files

- [evidence README](evidence/cdda-deep-fighter-ret-2026-12-20/README.md):
  inputs with hashes, scripts, outputs, the model's limits and the rerun
  command.
