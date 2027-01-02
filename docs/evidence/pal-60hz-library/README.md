# Evidence behind the study of the European library

For [the study](../../pal-60hz-automatic-study.md) and [the full list](../../pal-60hz-library.md).
Made on 2 January 2027 on a PC. Only the two `console-` files hold results from the owner's
console.

The games' files are private: they were read in place, and none is in the repository. A change is
given as in K-UI's own lists: address, old halfword, new halfword. The scripts' paths are those of
the machine they ran on.

## Results

| File | What it holds |
|---|---|
| `library.tsv` | One line for each of the 328 discs: product, version, program, size, CRC-32, group, change, why the speed is right, the picture on a US and a European console as sold, movie files, the rate the movie player was started with, and the K-UI reader that starts the disc today |
| `console-record.tsv` | The 56 European discs that have run on the owner's console: how the study sorts them, the pictures a second they ran at, what the record says, and where it says so |
| `console-picture-rate.tsv` | The same measure for 150 discs of all regions, with the numbers it comes from |
| `changes.txt` | The 97 changed programs, every halfword written out |
| `rows-for-the-60hz-list.inc` | The same as rows for `include/kui/game_tv60_catalog.inc`: 97 programs, 106 disc releases, 1,114 halfwords |
| `changes-short.txt` | The same in the form the scripts read. `stub` and `stubh` stand for the one in six routine |
| `reading-notes.txt` | What was read in each program, with addresses |

`60i525 480 lines y18` means: 60 Hz interlaced TV timing of 525 lines, 480 of them shown, the
first at line 18.

The rows also hold the games that K-UI has already (Giga Wing, Monaco Grand Prix On-line, South
Park Rally, Speed Devils) and Rogue Spear, which is built and parked. They are equal to K-UI's own.

**Corrected since the first upload of this folder (commit 15e05b2b).** That list must not be built.

- POD 2 was missing. It starts at 60, and its main menu puts it back at 50.
- Nine titles had changes that were too short: ECW Anarchy Rulz, ESPN International Track & Field,
  Fighting Vipers 2, NHL 2K, Psychic Force 2012, Record of Lodoss War, Sega GT, Soul Fighter and
  Who Wants to Be a Millionaire. Most of them show their own 50/60 page on a US console too, or keep
  an answer that puts them back at 50.
- Army Men, Coaster Works, Heavy Metal and Shenmue ask 50 or 60 and now have an answer in the list.

## The picture rate on the console

K-UI's CD music readers write a report, `STREAM.TXT`. While music plays, such a reader looks at its
buffer once for every controller transfer that ends. These games start one transfer for every picture.

    pictures a second = looks that read the card / seconds of music taken
    seconds of music  = KiB taken x 1024 / 176,400

The looks are the third value of the report's row `CD C VIS TICK HB`, the KiB the second value of its row
`CD O HB KB SKIP` (both in hexadecimal). `concollect.py` gathered every saved report of every branch and of
the owner's uploads. `conhz.py` read them: 353 reports with at least 5 seconds of music, 150 discs.

- **The measure holds.** 84 US and Japanese discs have at least 20 seconds of music that never ran dry.
  83 of them give 57.6 to 60.1. The other one is NBA Showtime with 45.4: it plays many short pieces,
  and the reader fills its buffer for each of them. NFL Blitz 2001 does the same. Games like these
  cannot be measured this way.
- A short run comes out a little low, because the buffer is filled before the music starts. Giga Wing,
  with 7 to 10 seconds, gives 55.4 (US), 55.7 and 56.8 (Japan) and 47.3 (Europe).
- **52 European discs could be measured.** 11 ran at 47.3 to 50.1, and all 11 are on the list for
  their picture. 41 ran at 57.1 to 60.7. All 31 that the study calls right by themselves are among them.
- Monaco Grand Prix On-line was at 50.1 on 5 December, before K-UI had its change, and at 59.9 after.

**For the tests after a build.** A game with only a new picture has to give 60. A game with one in six has to
give 50, although the TV runs at 60, because it also starts its controllers 50 times a second.
`pollhz.py` counted that in the emulator: Snow Surfers and UEFA Dream Soccer start 60 transfers a second as
sold and 50 with the change, PenPen and Deadly Skies 50 in both.

`conrecord.py` puts the measure beside the written record. The owner reported a low or shifted picture
for ten of the eleven, and never said anything about the eleventh, Soul Fighter.

## For the build

These are the readers that K-UI e253e01639cb ships. The new ones have to come from the same
recipes, so that everything that runs during play stays the same bytes.

| File | Build | SHA-256 begins | How it was built |
|---|---|---|---|
| `retail-native-standalone.kui` | 8ba142e721b5 | 0ea34d21fde4 | `tools/build_standalone_runs.py --revision ab14b1b1` |
| `retail-native-cdda.kui` | 39945c20773a | 3690f71fe1cf | [late-reread fix](../../late-reread-fix.md) |
| `retail-physical.kui` | 9209cc9e1e42 | 3110e06f0b1e | `tools/build_sci4_physical.py --revision 9209cc9e1e42` |
| `retail-native-dual.kui` | 5032d31d211d | 8afd7790c74c | `tools/build_vga_sd.py`, `tools/build_startup_fixes.py` |

K-UI a62e35df81ee, the newest on 2 January, still has these four.

- **One line of code has to change.** The list's code is `include/kui/game_tv60.h` and one call in
  `kui_native_vga_handoff()` (`src/loader/native_game_vga_stage.inc`). It checks product, version, area,
  size, CRC-32 and every old halfword, then the cable and the console, and changes all or nothing. The
  call hands over `exec_bytes`. The combined New reader has made that 6 bytes smaller for Code: Veronica
  by then, so the sizes differ and nothing is changed, after the screen has said that it was. Hand over
  `native_tv60_profile->bytes`, as the call for the memory list does under
  `KUI_GAME_MEMORY_FIT_OWN_SIZE`. The call for the VGA list has the same fault with the same game.
- `tools/build_startup_fixes.py` put the list into six readers on 6 December. The New and the
  Standard reader were replaced after that, so the tool no longer finds its own starting files for
  them. The step has to be repeated on the recipes above.
- The start-up part grows by about 13 KB. `stagegrow.py` ran the repository's placement
  model over 851 programs with the end of that part where it is and 14 KB higher, for the combined
  New reader and for the everyday CD music reader: no answer changed. The CD music readers' wider
  rules (early and unusual sound libraries) are not in that model. Check their own games again.
- K-UI admits rebuilt New, Standard and everyday CD music readers by their capability records. It
  knows the readers of single games by size and checksum (`src/apps/games_cdda_trials.inc`).
- **Rogue Spear in French and German** (entries 288 and 289) start a launcher through New, and the
  game is the second program. They need a direct start of their own, as the English disc has.
- **Street Fighter III: 3rd Strike** has a row, but K-UI starts programs up to 12 MiB only
  (`KUI_RETAIL_EXEC_MAX_BYTES`), and this one has 14,329,888 bytes.
- Only read, never seen working: European Super League and Chicken Run. Charge 'N Blast was seen for
  4 seconds only.

## How the list was tried

- **K-UI's own code with these rows** (`rows-test.c`, `rows-test.py`), over the programs of 969 European,
  Japanese and US discs: 118 changed exactly as in the emulator runs, 851 left alone, none wrong.
- **K-UI's whole hand-over code** (`stage.c`, `stage-run.py`), built from K-UI 642b95e4 with its memory,
  low memory and controller port lists switched on. As the code is now 109 discs are changed and the nine
  of Code: Veronica are not. With the changed line all 118 are. With a VGA cable, or on a European
  console, nothing is written.
- **Places that readers change themselves** (`hookchk.py`): controller driver, heap, ways back to the
  console. K-UI's own search for them was run on the 97 programs with every rule on, and the lists for
  single games were added. That gives 1,242 places in 93 programs. No row touches one.
- **The 50/60 pages and the stored answers.** Most pages wait for a data file that was not collected. For
  the test that wait was left out, or the page was called directly. With the shorter changes of the first
  list the page came up again in ECW Anarchy Rulz, Fighting Vipers 2, NHL 2K, Psychic Force 2012, Lodoss
  War and Soul Fighter, and the test on ESPN's page left the picture at 50. With the present ones they
  stay at 60. POD 2's menu goes to 50 as sold and stays at 60 with its row. The added places of Sega GT
  (the way to the web browser) and Who Wants to Be a Millionaire (the options page) were read only.
- **The processor's rule** that the emulator does not enforce (`slotchk.py`): no row breaks it.

## The one in six routine

The games' library has a vertical-blank handler in the program itself. It calls the function that
counts pictures and wakes the game. The routine goes between the two and lies in unused padding
close by, 12 to 14 halfwords long with its own counter:

- It counts down from six. On five blanks it jumps on to the library's function.
- On the sixth it starts again at six and returns. In the form that changes the call (`stub`) it
  also confirms the interrupt, as the handler would. The other form (`stubh=ADDRESS`) changes the
  stored address of the function instead.
- It uses only registers that a called function may change.

So the picture hardware runs at 60, and the game counts 50 pictures a second. `skip6.py` finds the
place by its code and refuses a program in which it is not unique.

**A rule the emulator does not enforce:** a delayed branch must not have a branch, a PC-relative
load, `mova`, `trapa` or `ldc ..,sr` in its slot. `slotchk.py` checks all changes for it. Early
forms of the changes for Outtrigger and Chicken Run broke it and were replaced.

## By hand, with K-UI as it is

K-UI's RAM patches page writes two aligned 32-bit words into a program at its start (Standard
reader, CD music Off). `byhand.py` finds the changes that fit, 51 programs of 39 titles, and sends
each pair through K-UI's own code. `bhrun.py` ran them in the emulator as typed: each shows
a 60 Hz picture. For Fighting Vipers 2 and Soul Fighter the changes were rewritten to fit two words.
The values themselves are in the owner's project files.

## How the runs were made

The emulator is Flycast, built without a window and with its interpreter. It was extended to write
down every change of the picture registers with the place in the program that made it, every
address that was run, and how often chosen functions were called. Region, TV standard and cable of
the console were set from outside. Flycast is under the GPL-2, and its changed files are not here.

`mkdisc.py` makes a disc from a startup folder: the disc's own programs, and all other files as
zeros. That is why most games stop at their first loading screens.

## Scripts

All are in `scripts/`.

| Scripts | What they do |
|---|---|
| `mkdisc.py`, `one.sh`, `try.py`, `tr.py`, `allchg.py`, `summ2.py`, `pict.py`, `cls.py` | Discs, runs as sold and changed, and the pictures they showed |
| `skip6.py`, `slotchk.py`, `size.py` | The one in six routine, the processor rule, the size of the list |
| `cmp2.py`, `ratio.py`, `putback.py`, `same.py`, `sh.py`, `cg.py` | First speed check: a European program against its Japanese or US version, function by function |
| `fltset.py`, `datdif.py`, `datint.py`, `datall.py` | Second speed check: every decimal and whole number of both programs, and how many stand in a 5 to 6 relation |
| `divs.py`, `clk.py` | How a program counts time, where there is no other version |
| `cmp6.py`, `vgaspeed.py`, `vgalist.py` | Calls a second of the game's own functions: as sold, at 60, with one in six; the same on VGA with K-UI's list |
| `mvhz.py`, `movrate2.py` | The rate that the movie player is started with |
| `mv.py`, `drop.py` | Every 50 Hz picture number in a program, and whether a run got there |
| `sites.py`, `sites2.py`, `sitef.py`, `sitec.py`, `alive.py`, `gate.py`, `gatef.py` | Second reading: every place that can set a picture, and whether a US console can get there |
| `cvr.py`, `cvd.py`, `covfrac.py`, `stuck.py`, `old.py`, `step.sh`, `go.sh` | How far a run got, where it waits, and runs with the wait left out, old change against new |
| `rts.py`, `hookchk.py`, `hooks.c`, `hooks-flags.txt`, `tailchk.py` | Test changes that make a function return at once, the places that readers change, programs whose size the reader makes smaller |
| `paths.py`, `res.py`, `flow.py`, `m2.py`, `cfgp.py`, `fns.py` | Parts that the scripts above share |
| `cvlist.py`, `cvtab.py` | Code: Veronica's clocks and its table of clear times |
| `route.py`, `routes.py`, `x4.py`, `addrd.py`, `stagegrow.py` | Which K-UI reader starts a disc, by K-UI's own checks and lists |
| `mkrows.py`, `rows-test.c`, `rows-test.py` | The rows, and K-UI's own code run with them |
| `stage.c`, `stage-build.sh`, `stage-run.py`, `stage-vga.py` | K-UI's hand-over code, built for a PC and run with the rows |
| `concollect.py`, `conhz.py`, `conrecord.py`, `console-src.txt` | The saved reports, the picture rate on the console, and the record of the owner's runs beside the sorting |
| `pollhz.py` | Controller transfers a second in the emulator, as sold and with a change |
| `byhand.py`, `byhand-test.c`, `bhrun.py`, `mkbyhand.py` | The values for the RAM patches page |
| `table.py`, `mkout.py`, `mkdoc.py`, `verify.py`, `studycheck.py`, `sumry.py`, `mkcf.py` | The sorting table, the files above, the full list as a document, and every count in the study again |
