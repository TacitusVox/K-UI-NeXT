# The K-UI boot disc: what to pick before the next CD is burned

25 December 2026. Nothing was built and nothing in the project was changed for this list. It rests on
the source as it stands today (commit 4a864227), on the program that is on today's disc (version 4,
build f846ecf18e03) and on your console run of 24 December.

**Brought up to date the same afternoon** with the times your console gave
([the measuring program's result](boot-disc-measure.md#the-result-25-december-2026)). New figures in
rows 6 to 9, a new row 12, and the case for a new disc is stronger than this list first said.

**Picked on 25 December: rows 4 to 12**, with two rules from the owner: the card stays the normal
way to start K-UI, and the disc can come out once K-UI is up. [The plan](boot-disc-plan.md) is
written; nothing is built or burned. The pick settles questions 2, 5 and 7 of section 6 and most
of question 4; the plan lists what is still open.

Every figure carries one of these marks:

- **(console)** seen on your Dreamcast, 24 December unless another date is given
- **(25 Dec)** measured on your Dreamcast on 25 December, or worked out from those times alone
- **(PC)** measured on a PC, in this study or in the notes it started from
- **(code)** read in the program's source, not run
- **(estimate)** worked out, not measured

## 1. The answer

**Yes, one more CD is worth burning, once, and only after its program has run from your card.**
Three things can be had in no other way:

1. **No waiting.** From the disc's first read to K-UI's first instruction it is about 9.8 s today
   (25 Dec), and 3.0 s of it is plain waiting (code). A new disc can load from the first moment.
   With rows 8, 9 and 12 it saves about 4.7 s in all, and 5.5 s with one picture instead of three
   (25 Dec).
2. **A disc that gets over a fault.** Today one failed read, or a card that was nudged, ends in
   "Storage halted. Power off." (code). A new disc can start the card again, read again and offer
   another copy of K-UI, without the power switch.
3. **K-UI on the disc.** The disc has two empty stretches of 64 MiB each; the whole K-UI folder is
   38.6 MB (PC). A new disc can fill a new or damaged card without a PC and can start K-UI when the
   card has none.

**For speed alone:** pressing A on today's disc already skips the wait. A new disc still saves about
1.7 s against that, or 2.5 s with one picture (25 Dec). Whether that is worth a CD by itself is your
call; together with points 2 and 3 I would burn it.

**What today's disc can give from the card, without a burn:** press A when the picture appears
(row 1); keep a proven K-UI as a spare that X starts (row 2); a new Card tools program with a file
and log viewer, a choice of K-UI versions and a check of the CD (row 3). Everything else on this
list happens before today's disc reads its first file, so no file on the card can change it.

**One idea falls away:** a packed K-UI file. Counted on a PC, unpacking takes about as long as the
shorter read saves (section 5).

### Where the time goes today

| Step | Time | Mark | With a new disc |
|---|---|---|---|
| The 3 KB starter reads the boot program from the CD and checks it twice | 1.90 s | 25 Dec | 1.67 s, or 0.85 to 0.9 s with one picture (row 9) |
| The boot program starts, black screen | 0.45 s | 25 Dec | about 0.05 s (rows 9 and 12) |
| The picture is unpacked and drawn | 0.11 s | 25 Dec | the same |
| Fixed wait ("Starting K-UI in 3...") | 3.00 s | code | none (row 4) |
| Look for a card the old way, start the card | 0.33 s | console | the same |
| Read and check K-UI | 2.99 s, of which 2.82 s reading | 25 Dec | 2.83 s (row 8) |
| Search it for the card record | 0.16 s | 25 Dec | 0.03 to 0.06 s (row 8, estimate) |
| Jump: K-UI copied into place, sound and video memory cleared | 0.90 s | 25 Dec | under 0.1 s (rows 8 and 12) |
| **Total** | **about 9.8 s** | | **about 5.1 s, or 4.3 s with one picture** |

Read in whole pieces the card line runs at 97 % of what its clock allows (25 Dec; 12.5 MHz gives
1,526 KiB/s at most), so the read cannot be made faster than that. Not in the table, because nothing
has timed them: the console's own start (logo, licence screen), which no CD can shorten, the
starter's set-up of the drive, and K-UI's own start after the jump.

## 2. The list

### Possible with today's disc

| No. | What you get | What it costs | Risk | How it is proven |
|---|---|---|---|---|
| 1 | **Press A as soon as the boot picture shows.** K-UI starts about 3 s sooner. | Nothing. | None. A starts the file `runtime.kui`, waiting starts `boot.kui`; the two are the same file in every delivery (code). | Try it once. (code; no console record of it) |
| 2 | **A spare K-UI that X starts.** Copy a K-UI you trust to the card as `KUI/recovery.kui`. If a new K-UI hangs: switch on, press X at the picture. If both normal copies are damaged, the disc falls through to the spare by itself (code). | 4 MB on the card and one copy by hand whenever a K-UI has proven itself. No start-up time. No delivery contains this file today. | None for starting. A very old spare may not fit newer files on the card. | Try X once. (code) |
| 3 | **A new Card tools program** (file `KUI/tools.kui`, reached through Boot menu, Card tools): look into the card's folders and text logs without K-UI; pick which K-UI file to start, with its build, size and check result; a check of this CD (reads the three copies of the boot program and reports speed and errors); a readable log page; a fault drill. | About 1 MB on the card; 4 to 5 s to reach it; medium work. An unattended start stays exactly as it is. | Low. Nothing on the disc changes, and the disc refuses a damaged file by its checksum (code). | Running it from the card is the test. Its first version only measures (section 3, step 1). |

### Only with a new disc

| No. | What you get | What it costs | Risk | How it is proven before the burn |
|---|---|---|---|---|
| 4 | **No wait.** The card is started and K-UI loaded the moment the picture appears, with a progress bar. B still opens the boot menu, X still starts the spare, at any moment of the load. Gain: 3.0 s on every start without a button (code, console). | A small change, no size. You get about 3.2 s to reach for B instead of 6.6 s. | Low: the loading itself is untouched, only its start moves. | From the card, with a switch that makes the program behave as if the CD had started it. |
| 5 | **The disc gets over a fault by itself.** A failed read: the card is started again and the file read again, twice, then the next copy is tried. A card may be pulled, cleaned or swapped and A pressed. A drive that will not stop no longer blocks the card. | 1 to 2 KB, no start-up time. | Medium to low. It relaxes a rule that was made on purpose, but only for reading; nothing that writes to the card is loosened. | Fault drill from the card: the program makes a read fail and a checksum wrong on purpose, and you pull the card once at its menu. All on the console. |
| 6 | **K-UI on the disc.** The two empty stretches carry the whole K-UI folder, twice. (a) "Put K-UI on this card" fills a new card or repairs a damaged K-UI; settings, saves and games are never touched. (b) "Start K-UI from the disc" when the card has none, or with no card: K-UI then comes up with default settings (code). (c) "Compare the card with the disc" names a damaged file. | No start-up time and no larger burn: the space is burned today as zeros. 6 to 8 KB of code. The largest piece of work on the list. Reading K-UI from the disc takes 6 to 7 s instead of 3 s (25 Dec: 608 to 679 KiB/s). Filling a card takes 1 to 3 minutes: one minute of reading (25 Dec), the writing is an estimate. | Medium: new code that reads the CD and writes the card. The part of the disc the console itself reads is not touched; the folder sits inside two files that exist already. | CD reading: **proven on your console**, a program started from the card read all three program copies on today's disc without an error (25 Dec). The folder pack: rehearsed as a file on the card, installed into a test folder or onto a spare card. On the PC the finished image is read back file by file. |
| 7 | **A newer boot program on the card takes over.** If the card holds the file `KUI/bootdisc.kui`, the disc starts that instead of going on itself; holding B while switching on keeps the disc's own. A later repair of the boot program then needs a file, not a CD. | 1 KB. Nothing when the file is absent. While it is there about 1.8 s per start with today's parts, 0.4 to 0.8 s together with rows 8, 9 and 12 (25 Dec). | Medium to low: a file on the card can then change how the console starts. Guards: checksum, the B key, and only a program started from the CD looks for the file, so it cannot loop. | From the card with the same switch as row 4. |
| 8 | **A quicker jump and a tidier load**, 0.7 to 0.8 s together (25 Dec): K-UI copied into place with the cache on, 0.08 s instead of 0.52 s; the file read in whole pieces, 0.16 s less; the search for the card record done better, 0.10 to 0.13 s less (estimate). *Dropped, because they bring less than 0.1 s:* a cheaper checksum (the whole check costs 0.16 s) and the drive stop no longer in front of the load (0.01 s). | Small. | Medium for the jump: a mistake there shows at once and every time, so the card test catches it. Low for the rest. | Measured on your console (25 Dec). Then run from the card. |
| 9 | **A leaner boot program.** The write tests move into the tools program, which is loaded when wanted (from the card, or from the copy on the disc): 101 KB less and 2.6 MB less memory to clear (PC). Parts that can never run go: 15 to 25 KB (PC). Gain: 0.23 to 0.25 s less black screen before the picture; with one picture instead of three 0.8 s more (25 Dec: every 100 KB of the program costs 0.18 s at every start). | Small to medium work. Your choice on the pictures (section 6). | Low: it removes, it does not add. | Size report on the PC; the final program runs from the card. |
| 10 | **The disc stops being a ceiling.** It accepts a K-UI file up to 8 MiB instead of 4 MiB. No gain today: every game's return to K-UI and K-UI's own restart carry the same 4 MiB limit (code). But the disc will not be what stops K-UI growing later. | A number in the boot program only. | Low. | PC test and one oversized test file loaded from the card. |
| 11 | **Screen and small repairs.** Log page readable (a frame behind the key hints, lines broken at words, no "..." hiding text); messages that name the file and the reason; left/right on the first page no longer changes the card port unnoticed. | About 2 KB. | Low. | From the card. Most of it is also in row 3 today. |
| 12 | **No needless clearing** (new, found by measuring). The system library wipes the sound memory (0.28 s) and the video memory (0.10 s) each time a program starts and again each time it hands over. In one cold start that happens three times, 1.15 s in all (25 Dec). The disc's own program needs neither of its two: 0.38 s less black before the picture, 0.38 s less between the load and K-UI, and the picture can stay up until K-UI takes over. The third time is K-UI's own start; it is not part of this list. | Small, no size. The library stays as it is: it lets a program bring its own start and hand-over routine (code). | Low to medium. The sound chip is still stopped, and K-UI clears both memories itself when it starts (code). | From the card: the candidate starts and hands over in the same way there. |

## 3. The one disc I would burn

**Rows 4 to 12**, of row 8 the three parts that proved worth it. The licence
block at the front of the disc stays byte for byte, and the 3 KB starter the console loads first
keeps its code byte for byte; only the list of positions and checksums inside it is filled in anew,
as it was from version 3 to version 4. Two working discs prove those bytes, and no row touches them.

**Order, with every step run from the card on today's disc:**

1. **Measure, change nothing. Done on 25 December.** A Card tools program that writes down, on your console: how fast
   the drive reads the boot program off the CD, how long the drive stop takes, the picture, the jump
   the slow way and the fast way, the load in whole pieces against today's. One visit, no video
   needed; one video of a normal cold start (power button to K-UI's first screen, nothing pressed)
   would add the two times the program cannot see itself. Rows 3 and 11 come along.
   *[The result](boot-disc-measure.md#the-result-25-december-2026). It only measured; rows 3 and 11
   wait for your pick. No video was made and none is needed for the choice.*
2. **The new start.** Rows 4, 5, 7, 8, 10 and 12, run through Card tools with the
   "as if from the CD" switch: one start of K-UI without a button, the fault drill, the card pulled
   once.
3. **K-UI on the disc and the lean program.** Rows 6 and 9: the CD reading on today's disc, the
   folder pack as a file on the card, one install into a test folder or onto a spare card. Row 6
   hung on one question, whether a program started from the card can read this CD on your console.
   It can (25 Dec).
4. **The final bytes.** Exactly the program that goes on the disc, run once more from the card
   with all drills. On the PC: the image is built, read back whole, the console's 3 KB starter is
   run against it, and its directory is compared field by field with today's disc. Then one burn,
   with the same burner, discs and speed as version 4. On the first start the disc's own CD check
   reports its three copies.

**What stays unproven until the burn, and what keeps it small:**

- *The console finding and loading the new program.* The starter's code is unchanged; only its
  table of positions, sizes and checksums is new, as it was from version 3 to version 4. The one
  failed burn in this project (17 November) was a fault in exactly that starter; it is not touched.
- *The very first contact with the card after power on.* The commands sent to the card and the
  set-up of the port are the same, line for line, as on today's disc (compared). The routine that
  takes in the card's data blocks was rewritten on 19 December, after that disc. It runs in the
  K-UI you use now, but it has never made the first contact after power on. It is rehearsed by
  pulling the card and putting it back while the candidate runs.
- *The K-UI folder at its place on a real disc.* Every file carries a checksum that is tested
  before the file is used or copied; the folder is there twice.
- *The burn itself.* PC verify after burning, then the disc's own check.

Today's disc is not touched by any of this and keeps working whatever the new one does.

## 4. Faults in today's disc, worst first

| # | How you meet it | How sure | Way back today | Where the repair lives |
|---|---|---|---|---|
| 1 | One read from the card fails, or the card is nudged or swapped after it was seen once: "Storage halted. Power off." Nothing is tried again. | Sure (code). The run of 24 December had no failed read. | Power off and on, through the whole console start. | New disc only (row 5). |
| 2 | Both copies of K-UI on the card are missing or damaged: a message, and nothing more can be done at the console. | Sure (code). | A PC. With row 2 in place: X. | Today row 2; new disc row 6. |
| 3 | The drive does not stop within 3 s at start and cannot be called off: "Drive not released", storage halted although the card is fine. | Possible (code), never seen; it stopped in 0.01 s (25 Dec). | Power off and on. | New disc only (row 5). |
| 4 | Three seconds of waiting on every start. | Sure (code); it is the design. | Press A. | Today row 1; new disc row 4. |
| 5 | The log page: key hints and status lie on the picture's credit lines, long lines are cut after 76 characters in the middle of a word, "..." appears although the text goes on. | Sure (code; your photos). | Left and right shift the view. | Today row 3; new disc row 11. |
| 6 | One message, "runtime file I/O failed or file missing", for quite different causes: no KUI folder, a card layout the disc does not accept, two partitions it cannot choose between. | Sure (code). | The log page says a little more. | Today row 3; new disc row 11. |
| 7 | A card that carries any partition of a kind the disc does not know (an old FAT16 one as on cards of 2 GB or less, a swap or an extended partition) is refused as a whole, under the message of fault 6. | Sure for the disc (code). Whether K-UI itself would take such a card was not checked, so the repair is a plain message, not a wider rule. | Another card, or reformat on a PC. | New disc row 11. |
| 8 | A nudge left or right on the first menu page switches the card port from Auto to a single one; the next start fails as "unavailable" until it is set back. | Sure (code). | Left/right back to Auto, or power off and on. | Today row 3; new disc row 11. |
| 9 | K-UI is at 96.4 % of the 4 MiB limit: 149,572 bytes are free. (K-UI e842d183f6c4 of the same day, with the CD music fixes: 98.1 %, 81,732 bytes free.) A larger K-UI would be refused. It is a ceiling, not a trap: the packing tool already refuses to make such a file (code), and the games' return to K-UI has the same limit. | Sure (code). | Keep K-UI under 4 MiB. | Row 10 for the disc; the games' side is separate work. |
| 10 | A waits for nothing and starts `runtime.kui`; waiting starts `boot.kui`. Harmless while both are the same file. | Sure (code). | Nothing to do. | None needed. |
| 11 | Dead weight: about 0.13 MB of program that cannot run or is rarely wanted, and 2.6 MB of memory cleared on every start for four tests. | Sure: sizes (PC), 0.23 to 0.25 s at every start (25 Dec). | None. | New disc row 9. |
| 12 | Sound and video memory are wiped twice by the disc's own program and once more by K-UI, black time and a late K-UI. | Sure: 0.76 s of it in the disc's program (25 Dec). | None. | New disc row 12. |

## 5. What I would leave out, and why

- **A packed K-UI file.** Measured: K-UI packs from 4,011,260 to 2,943,999 bytes (PC), which saves
  0.70 to 0.75 s of reading at your card's speed (console). Unpacking it with the unpacker the
  project already has takes 117.7 million steps of the Dreamcast's processor (PC), 0.52 to 0.59 s at
  the pace at which your console unpacked the pictures (25 Dec). So at most 0.2 s is won, and it
  would change how K-UI's file looks to the updater and to the games' return path.
- **Changing the 3 KB starter or the licence block.** The starter checks the boot program twice, and
  slowly: 0.27 s (25 Dec), of which about 0.2 s could go. It is the only part no card test can cover,
  and two burned discs prove today's bytes.
- **The new program as a permanent go-between on the card** (today's disc starts it, it starts
  K-UI). It would cost about 1.8 s on every start with today's parts (25 Dec) and cannot change what
  today's disc does before it reads the card. It is the fallback if you decide not to burn.
- **Formatting a card on the console.** The file system code has it switched off (code), new cards
  come formatted, and one wrong press empties a card.
- **Packing the three pictures better without changing them.** Measured: 651,034 bytes become
  621,679 at best, 4.5 % (PC). Not worth new code.
- **Pictures in a lossy form.** Saves about 0.4 MB, 0.7 s of loading (25 Dec), but changes the
  pictures and needs another, slower decoder; perhaps 0.4 s would remain (estimate).
- **Starting a game straight from the disc, without K-UI.** That is K-UI's work; doing it in two
  places doubles the faults.
- **Changes inside the system library.** It is pinned. The one thing worth having there, an end to
  the repeated clearing, needs no change to it (row 12).

## 6. Questions only you can answer

1. How many blank CDs are left, and do you still have the version 3 disc? Has this console ever
   been tried with a rewritable CD (CD-RW)? Many Dreamcasts do not read them; if yours does, trial
   burns cost nothing. I do not know the answer for your console.
2. May the 3 s wait go (row 4)? The time to reach for B is then the 3.2 s of loading.
3. Three pictures on the disc, or one? Three cost 0.8 s of black screen on every start (25 Dec).
4. K-UI on the disc (row 6): do you want it, and which K-UI goes on it? May "repair" replace
   K-UI's program files on a card after asking you, never settings, saves or games?
5. May the write tests (card speed, capture) leave the disc's own program and live in the tools
   program, of which the disc carries a copy (row 9)?
6. Do you use a card formatted as ext4, or a CF/IDE adapter? Neither has ever run on a console,
   and ext4 costs 46 KB (PC). If not, they can go.
7. Do you want a card file to be able to take over from the disc (row 7)? It makes this the last
   CD, and it means a file can change how the console starts.
8. Is there a `KUI/recovery.kui` on your card today?

---

## 7. For the builder

General limits, valid for every row:

- **Reader inputs stay untouched:** `src/bootstage/*`, `tools/boot_disc.py`, `include/kui/runtime.h`,
  and also `include/kui/boot_image.h`, `include/kui/storage_policy.h`, `src/core/runtime_image.c`,
  `src/core/data.c`, `src/loader/stage_fast_crc32.h`, `src/core/native_return.c` (all in the
  reader-input list). No row needs to change one. New declarations go into new headers.
- **K-UI's bytes stay the same.** `src/dreamcast/main.c`, `src/core/runtime_file.c`,
  `src/dreamcast/sci2_session.c` and `src/core/boot_volume.c` are shared with K-UI. Boot-only
  changes sit under `#ifndef KUI_SD_RUNTIME` or a boot switch; K-UI is rebuilt before and after
  and compared.
- **The card start sequence is not edited:** `sci2_sh4_open()`, `configure()`,
  `sci2_card_init()`/`identify()` in `src/experimental/sci2/sh4.c` and `card.c`. `identify()` and
  `configure()` are identical to the burned disc's source (5f5ffd93 against HEAD), the only
  console-proven first contact after power on (304 ms). What did change on 19 December (3e193c51)
  is `payload()` in `card.c`: it takes in the CSD and single data blocks through the new
  `receive()` in `sh4.c`, which checks the port once per call instead of once per byte. K-UI has
  had it since 90dc5a76, always on a card the disc had already started. If the rehearsal shows any
  difference there, the disc can keep the burned disc's `payload()`.
- **The final program is tested as the exact bytes for the disc**, wrapped as `KUI/tools.kui`.
  The disc program must hold exactly one transport record (`boot_sd.c:27`), or today's disc
  refuses it (`kui_storage_patch_boot()`, `src/core/storage_policy.c`).
- **Never call KallistiOS's `dcache_purge_range()` on 39,936 bytes or more in the boot program.** It
  is built with `-Os`, and there that call does nothing. The new jump of row 8 is just the place for
  it. Clear line by line (`ocbp`) or through `0xf4000000`; `tests/test_sci2_boot_link.py` refuses the
  other form. [How it was found](boot-disc-measure.md#the-result-25-december-2026).
- Line numbers below are for HEAD 4a864227; the notes this study started from used 96568143
  (`main.c` has moved down by 400 lines or more since).

| Row | Where | What, sizes, limits, test |
|---|---|---|
| 1, 2 | no code | Row 2: `docs/boot-recovery.md` already describes the file; the delivery README can say when to refresh it. |
| 3 | `config/sci2-bootstrap.mk`, boot part of `src/dreamcast/main.c`, `src/core/boot_ui.c`, `src/dreamcast/boot_draw.c` | Step 1 build logs: `kui_disc_stop()` time (`main.c:7121`); picture inflate; CD read of the three program copies with stage 1's command sequence and sector mode (`src/bootstage/stage1_load.c` is the reference, read only), 16 sectors per command; a nibble-table CRC pass through the uncached alias as stage 1 does (`stage1_load.c:19-42`); a 4 MB copy cache off against cache on; `spu_memset_sq` of 2 MiB and the video clear; the K-UI load with today's 32,768-byte chunks and with aligned 256 KiB chunks. Viewer: `f_opendir`/`f_readdir` and the log pager. |
| 4 | `src/core/boot_ui.c` (`kui_boot_ui_init`: `autoboot_until = now + 3000`), boot `main()` in `main.c` (from 7013; drive stop 7121, countdown restarted 7128) and its loop (halt notice 8050, 33 ms sleep 8211), `boot_draw.c` countdown view | Request the automatic load at once when started from the CD. Keep: any button other than A stops the automatic start; B held cancels a load (`boot_cancelled()`); file order from `src/core/boot_image.c` unchanged (boot, runtime, recovery). Test: no-button start through Card tools with the CD switch; B and X during the load. |
| 5 | `src/dreamcast/boot_storage.c` (`kui_boot_storage_halted()` 31-33, `match_card()` 49-55, `kui_boot_sci_open()` 73-84, `kui_sci_native_error()`), `src/dreamcast/sci2_session.c` (`fail()`, `read_blocks()`, `open_boot_device()`), `src/dreamcast/boot_sd.c` (`failed()`), `src/dreamcast/bootstrap.c` (`bootstrap_load()` loop) | Read path only: on a failed read close the port, run the unchanged card start again (up to 3 tries of the whole sequence; `identify()` sends CMD0 once), compare the card identity, read the whole file again (a card left in the middle of a stream has to be brought to rest before the start sequence; this is where the console drill matters most); two automatic tries per file, then the next file, then a message with A. A changed card is accepted on an explicit A. `kui_disc_reset_required()` disables the disc functions, not the card. Keep: "never mask a bad CRC" in `reader.c` (a retry is a fresh start and a whole re-read, never a patched block); halt stays for writes and when the port cannot be restored (`quarantine`). Test: injected read error and CRC error, card pulled at the menu, on the console. |
| 6 | `tools/rebuild_boot_v3.py` (`build()` writes the two spacers; today `sector(bytes(disc.SECTOR)) * PAD_SECTORS`), a new pack tool, new boot-only source using `src/dreamcast/disc.c` and `kui_drive_init_bus()` | Pack: header with magic, count, per file path, offset, bytes, CRC32, header CRC; files stored as they are, sector aligned; at most 64 MiB; the software tree of one delivered ZIP and nothing else (no settings, saves, banks, games). Found at run time through the session's volume descriptor and root directory (the two spacer files), not through a patched address, so the tested program and the burned one are the same bytes. Spacers stay 64 MiB so the three program copies keep their distance. `layout()` keeps rewriting only the fields it rewrites today. K-UI from the pack goes through the same checks as `kui_runtime_read()`; the transport record stays unset. The installer writes only files named in the pack and never deletes; it belongs in the tools program (row 9). Test: PC build, parse back, SHA of every file; console: read test on today's disc against its own table, pack file on the card, install to `KUITEST/` or a spare card. |
| 7 | boot `main()` before the first load, `src/dreamcast/bootstrap.c` | Only when `!kui_storage_boot_from_card()` and B is not held: if `0:/KUI/bootdisc.kui` has a valid header and a build ID other than the disc's own, load and start it. A program started from the card never looks for it and refuses to start another boot program. Cost when absent: one directory lookup. Note AGENTS.md "cold CD boot uses the physical root files": this is a root file, but it is the owner's decision (question 7). |
| 8 | `src/dreamcast/bootstrap.c` (check 99-112, `arch_exec()` 117) and `main.c` (check 644-651, `arch_exec()` 7005), boot-only copy of `kui_runtime_read()` | Jump: KOS's trampoline (`.deps/kos/kernel/arch/dreamcast/kernel/execasm.s`) writes `CCR=0x808` and then copies with every instruction fetched uncached. Private routine: same shutdown, copy with the instruction cache on, source through the cached address, destination through the uncached one, then invalidate both caches from the uncached area and jump with the registers as `arch_exec` leaves them. PC count: a 4 MB copy is 4.0 million instructions. The plain loop with the source cached is enough: 19.8 ms per MiB against 7.0 with the store queues (25 Dec). Read: first sector, then aligned pieces of 128 KiB, 46 calls instead of 263 (25 Dec); the card driver repeats a late answer only up to 256 sectors. Record search: `kui_storage_patch_boot()` puts every word together from four bytes; a boot-only search by aligned words, piece by piece right after the checksum while the piece is still cached, and exactly one hit as today. |
| 9 | `config/sci2-bootstrap.mk` (`KUI_BOOT_READONLY`, sources), worker actions in boot `main.c`, `src/apps/boot_splash.c`, `tools/build_boot_v4.py` | The read-only switch exists in the source (`main.c:7044`); version 4 was built with it off. First program read-only, tools program with the tests, viewer and installer. Sizes from the notes, not measured again: four worker actions 101,370 bytes and 2,640,111 of zeroed memory; ext4 46,492; float printing about 7,950; unused KOS serial and DMA code 6,265; the write half of lwext4 9,448. Pictures: 229,288 + 226,133 + 195,613 = 651,034 bytes (PC). |
| 10 | `src/dreamcast/bootstrap.c:107`, `main.c:648-651` | The stack check uses `KUI_RUNTIME_MAX_BYTES`: `stack < KUI_RUNTIME_ADDRESS + KUI_RUNTIME_MAX_BYTES + 65536u`, that is 0x8c420000. Use the real payload size and a boot-only limit; validate the header in boot-only code instead of editing `kui_runtime_header()`. The same 4 MiB also sits in `src/core/native_return.c:33`, `src/core/update_handoff.c:24`, `main.c:648` and `tools/runtime_package.py:13`. |
| 11 | `src/dreamcast/boot_draw.c` (log page: panel `box(f,32,112,576,278,PANEL)`, hints at y 433 without a panel; `text()` adds "..."), `append_log_locked()` in `main.c:782-797`, `src/core/boot_ui.c:68-69`, `src/core/boot_volume.c:181` | Wrap at draw time in `boot_draw.c` so the shared log code stays as it is. Transport keys only on the Diagnostics page. Name the cause when `kui_boot_volume_scan()` answers unsupported, ambiguous or invalid; do not widen what it accepts without checking K-UI's own choice of volume (`kui_select_volume()` in `src/core/data.c`, a reader input). |
| 12 | boot program only: own `arch_auto_init()` and `arch_auto_shutdown()` (both weak in `.deps/kos/kernel/arch/dreamcast/kernel/init.c:147,231`), or the linker's `--wrap` for `spu_init`, `spu_shutdown`, `vid_shutdown` | Start: `hardware_periph_init()` calls `spu_init()` (2 MiB through the store queues, the idle ARM program, a 10 ms sleep) and `vid_init()` (8 MiB). The boot program plays nothing: `spu_disable()` is enough, and only the visible frame needs clearing. Hand-over: `hardware_shutdown()` calls `spu_shutdown()` and `vid_shutdown()`, which clear both again. Keep `spu_disable()`, the shutdown of Maple, G2 DMA, the CD driver, vblank and ASIC, and the video mode K-UI expects. Everything the disc starts is a KallistiOS program that clears both itself: K-UI, Card tools, `bootdisc.kui`. Test: no old sound, no torn picture, K-UI's chime as before. |

Effort under the project's standing rule, as a suggestion for each step: the measuring program
(step 1) high. The written plans for row 5 (a halt rule relaxed for reading), row 6 (a new area on
the disc, an installer) and the jump of row 8 have no accepted precedent in the project: max for
the plan, high for the build. Rows 4, 7, 9, 10, 11 and 12: high. Packing, records and counts: medium.

Measurements made in this study (the work files are not in the repository):

| What | Result | Mark |
|---|---|---|
| K-UI payload (build d4db8232e8f1, 4,011,260 bytes) packed with deflate, best level | 2,943,999 bytes, 73.4 % | PC |
| The same with the project's light packer (LZO) | 3,530,859 bytes, 88.0 % | PC |
| Unpacking the deflate form with the project's unpacker, SH-4 instructions | 117,735,622 (115,653,899 built for size) | PC |
| Unpacking the LZO form | 40,542,827 | PC |
| Today's checksum over the payload | 35,098,555 | PC |
| Unpacking one boot picture (614,400 bytes) | 17,236,873 | PC |
| Plain copy of the payload | 4,011,294 | PC |
| Three pictures, lossless, best other form | 621,679 against 651,034 bytes | PC |

Instruction counts are from an SH-4 emulator on the PC with one line per instruction; a branch and
the instruction behind it count once. Times on the console were taken from them at 1.0 to 2.0
processor cycles per counted instruction; the console's own figure for the checksum (at most
0.26 s for 35 million) fits the lower half of that range.

**Seen on the way, not part of this list:** K-UI hands over to a game's reader through the same
library routine (`main.c:8105`), so every game launch pays the same 0.38 s of clearing (25 Dec; code).
Leaving it out there would be a change to K-UI, not to a reader, but what a game expects to find in
sound and video memory has to be checked first, with console runs. K-UI's own start clears both once
more; its start sequence is fixed by your rule.

## 8. What I did not look at

- For the list itself: no console run, no emulator run of the disc, no build of the boot program, no
  test suite. The times of 25 December came after it.
- Times that nobody has measured: the console's own start, the starter's set-up of the drive, and
  K-UI's own start after the jump. The jump is put together from its measured parts, not timed whole.
- `tools/boot_disc.py`, the system library's start-up code, the file system libraries, the four
  test actions line by line (benchmark, capture, storage probe, report), most of
  `src/dreamcast/disc.c`, the VMU screen code, the font code, the SCI2 headers.
- The updater's bank folders, and how a version chooser should treat them.
- Whether K-UI itself accepts the cards of fault 7, and how K-UI behaves on the console when it is
  started with no card at all (read in the code only).
- How fast the card can be written, so the time to fill a card is a guess.
- Your photos, and what is on your card today.
