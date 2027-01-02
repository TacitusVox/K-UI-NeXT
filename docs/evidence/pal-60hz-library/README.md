# Evidence behind the study of the European library

For [the study](../../pal-60hz-automatic-study.md) and [the full list](../../pal-60hz-library.md).
Made on 2 January 2027 on a PC. **Nothing here ran on a console.**

The games' files are private: they were read in place, and none is in the repository. A change is
given as in K-UI's own lists: address, old halfword, new halfword. The scripts' paths are those of
the machine they ran on.

## Results

| File | What it holds |
|---|---|
| `library.tsv` | One line for each of the 328 discs: product, version, program, size, CRC-32, group, change, why the speed is right, the picture on a US and a European console as sold, movie files, the rate the movie player was started with, and the K-UI reader that starts the disc today |
| `changes.txt` | The 92 changed programs, every halfword written out |
| `rows-for-the-60hz-list.inc` | The same as rows for `include/kui/game_tv60_catalog.inc`: 92 programs, 101 disc releases, 1,089 halfwords |
| `changes-short.txt` | The same in the form the scripts read. `stub` and `stubh` stand for the one in six routine |
| `reading-notes.txt` | What was read in each program, with addresses |

`60i525 480 lines y18` means: 60 Hz interlaced TV timing of 525 lines, 480 of them shown, the
first at line 18.

The rows also hold the games that K-UI has already (Giga Wing, Monaco Grand Prix On-line, South
Park Rally, Speed Devils) and Rogue Spear, which is built and parked. They are equal to K-UI's own.

## For the build

These are the readers that K-UI e253e01639cb ships. The new ones have to come from the same
recipes, so that everything that runs during play stays the same bytes.

| File | Build | SHA-256 begins | How it was built |
|---|---|---|---|
| `retail-native-standalone.kui` | 8ba142e721b5 | 0ea34d21fde4 | `tools/build_standalone_runs.py --revision ab14b1b1` |
| `retail-native-cdda.kui` | 39945c20773a | 3690f71fe1cf | [late-reread fix](../../late-reread-fix.md) |
| `retail-physical.kui` | 9209cc9e1e42 | 3110e06f0b1e | `tools/build_sci4_physical.py --revision 9209cc9e1e42` |
| `retail-native-dual.kui` | 5032d31d211d | 8afd7790c74c | `tools/build_vga_sd.py`, `tools/build_startup_fixes.py` |

- `tools/build_startup_fixes.py` did this step on 6 December for six readers. The New and the
  Standard reader were replaced after that, so the tool no longer finds its own starting files for
  them. The step has to be repeated on the recipes above.
- The list's code is `include/kui/game_tv60.h` and one call in
  `src/loader/native_game_vga_stage.inc`. It needs no change. It checks product, version, area,
  size, CRC-32 and every old halfword, then the cable and the console, and changes all or nothing.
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
- Only read, never seen working: European Super League, Chicken Run, and the six answers marked
  `page-read` in `changes.txt`. Charge 'N Blast was seen for 4 seconds only.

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
reader, CD music Off). `byhand.py` finds the changes that fit, 46 programs of 34 titles, and sends
each pair through K-UI's own code. `bhrun.py` ran all of them in the emulator as typed: each shows
a 60 Hz picture. For Fighting Vipers 2 the three changes were rewritten to fit two words. The
values themselves are in the owner's project files.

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
| `cvlist.py`, `cvtab.py` | Code: Veronica's clocks and its table of clear times |
| `route.py`, `routes.py`, `x4.py`, `addrd.py`, `stagegrow.py` | Which K-UI reader starts a disc, by K-UI's own checks and lists |
| `mkrows.py`, `rows-test.c`, `rows-test.py` | The rows, and K-UI's own code run with them: 111 discs changed exactly as in the emulator, 858 left alone, none wrong |
| `byhand.py`, `byhand-test.c`, `bhrun.py`, `mkbyhand.py` | The values for the RAM patches page |
| `table.py`, `mkout.py`, `mkdoc.py`, `verify.py`, `sumry.py`, `mkcf.py` | The sorting table, the files above, the full list as a document, and every count in the study again |
