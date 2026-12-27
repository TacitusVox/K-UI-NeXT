<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Plan: boot disc version 5 (rows 4 to 12 of the list)

Written 25 December 2026 (CST). **Step 1 is built and checked on a PC (commit dd67953e); see
[2.18](#218-step-1-as-built-25-december-2026) for where the build differs from this plan. Not run
on a console. Step 2 is not built. Nothing burned.**

This is the plan for the rows you picked on 25 December ("Plan rows 4 to 12") from
[the list](boot-disc-study.md), with your two rules of the same day built in. It rests on the source
at commit dc00f72d, on the disc you have (version 4, build f846ecf18e03) and on
[the times your console gave on 25 December](boot-disc-measure.md#the-result-25-december-2026).
It ends at one burn.

Marks on figures and claims:

- **(25 Dec)** measured on your Dreamcast on 25 December, or worked out from those times alone
- **(PC)** measured on a PC
- **(code)** read in the source, not run
- **(estimate)** worked out, not measured
- **(design)** a choice made in this plan
- **(owner)** your words

## 1. For you

### What the new disc does

| Row | What you notice |
|---|---|
| 4 | No "Starting K-UI in 3...". K-UI is loaded the moment the picture shows, with a progress bar. B opens the boot menu, X starts the spare K-UI, Y opens the log, at any moment of the load. Holding B while switching on goes straight to the menu. |
| 5 | A read that fails, or a card that was nudged: the disc starts the card again and reads again by itself. If that does not help it tells you which file failed and why, and waits. You may pull the card, clean it, put it back and choose Try again. No power switch, except when the console's own port is at fault. |
| 6 | The disc carries the whole K-UI folder, twice. A new page "K-UI on this disc": start K-UI from the disc, put K-UI on a card, compare a card with the disc, check the disc itself. |
| 7 | If the card holds `KUI/bootdisc.kui`, the disc hands over to it. A later repair of the boot program is then a file, not a CD. Holding B while switching on keeps the disc's own program. |
| 8 | The hand-over to K-UI takes under 0.1 s instead of 0.9 s (with row 12), and the load is a little quicker. |
| 9 | A smaller boot program: it loads faster from the CD, and it cannot write to a card at all. The write tests, the installer and the checks live in a second program that is loaded when wanted. |
| 10 | The disc accepts a K-UI file up to 8 MiB. No gain today; the disc just stops being the ceiling. |
| 11 | Messages that name the file and the reason. A log page you can read. Left and right on the first page no longer change the card port by accident. |
| 12 | The picture stays up while K-UI is handed over. The black pause before K-UI's first screen gets about 0.9 s shorter (estimate). |

### Your two rules

> "I like the option for someone to boot K-UI completely off the disc, but I don't want it to be
> the only option. I like being able to remove the disc from the console after it boots."
> (owner, 25 Dec)

Both are fixed rules of this plan (design):

1. **The card stays the normal way.** With nothing pressed the disc starts K-UI from the card, as
   today. "Start K-UI from this disc" is a menu choice. It is never started silently: when the card
   has no K-UI, or no card answers, the disc says so, offers it, and waits for A. A loose contact
   must not quietly start a K-UI that has no games and no settings.
2. **The disc can come out once K-UI is up, whichever way it started.** Everything that was started
   runs from memory, and K-UI has no code that opens a file on the boot disc (code). Taking the
   disc out once K-UI is up, as you do today, stays exactly as it is. The disc has to stay in only
   while a job from the page "K-UI on this disc" runs, or while the disc's own tools are loaded;
   those screens say so until "Done".

### K-UI started from the disc: what it can do

Read in the code; not run on a console.

| The card | What you get |
|---|---|
| Has the K-UI folder, same version as the disc | Everything, as if started from the card. |
| Has the K-UI folder, another version | K-UI from the disc with the card's game readers and settings. K-UI checks every reader before it uses it, so some games may refuse to start until the versions match. The page shows both versions before you choose. |
| Has no K-UI folder | Menus with default settings. No games from the card (their readers are in the folder), no menu music, themes, guides or dump lists. "Put K-UI on this card" fixes that once, in about 2 to 4 minutes (estimate), and from then on the card is the normal way. |
| No card at all | Menus with default settings; nothing can be saved. An original game in the drive can only be started the console's own way (K-UI's "Boot through the console BIOS"), because K-UI's own disc starter is a file in the folder. |

Two things to know:

- The disc's K-UI is the version of the burn day. Once your card has a newer K-UI the disc can
  still start its own, or replace the card's with it when you ask for that. "Repair" only works
  between equal versions.
- The last line of the table could be closed: a K-UI that carries its small disc starter inside
  itself could start an original game with no card. That is a change to K-UI and to its packing
  tool, not to the boot disc, and it is **not part of this plan**. Say so if you want it looked at.

### Times

From the disc's first read to K-UI's first instruction, nothing pressed:

| | Time | Mark |
|---|---|---|
| Today's disc | about 9.8 s | 25 Dec |
| New disc, three pictures as today | about 5.1 s | 25 Dec, estimate |
| New disc, one picture | about 4.3 s | 25 Dec, estimate |
| While `KUI/bootdisc.kui` is on the card, on top of that | 0.4 to 0.8 s | estimate |
| "Start K-UI from this disc" | 6.5 to 7.5 s | 25 Dec, estimate |

Where the time goes is in [the list](boot-disc-study.md#where-the-time-goes-today). The console's
own start (logo, licence screen) comes before all of this and no CD can shorten it.

### What I need from you

None of these blocks the first build. Each is a build option, not a redesign.

| # | Question | If you say nothing |
|---|---|---|
| 1 | Three boot pictures, or one? Three cost 0.8 s on every start (25 Dec). My advice: one, and you choose which. | Three, as today. Decided before the final build. |
| 2 | Which K-UI goes on the disc? | The newest K-UI whose ZIP you have run on your console on the day of the burn. No K-UI is built for the disc. |
| 3 | May the disc replace a card's K-UI with its own version when you ask for it twice, with the old files kept in a folder? Settings, saves and games are never touched. | Yes. |
| 4 | Do you use a card formatted as ext4, or a CF/IDE adapter? | Both stay. ext4 costs 46 KB (PC); neither has run on a console. |
| 5 | Is there a `KUI/recovery.kui` on your card today? | The README asks you to rename it for the test and put it back after. |
| 6 | How many blank CDs are left, and has this console ever read a CD-RW? | One burn, after two tests from the card. |
| 7 | How much room is free on your card, and do you have a spare card? | The folder test uses a small test pack and needs about 15 MB free. With a spare card the real "new card" case can be tried. |
| 8 | Look at the SCI2 port first? It saves 0.29 s per start (25 Dec), but changes which card wins on a console with two adapters. | No. Order as today. |

### How it is proven, and how often you go to the console

Three visits (design). Every fault found adds one.

1. **The new start, from the card.** Today's disc starts the new program when you press X at the
   picture. A page in it makes it behave as if the CD had started it. One start of K-UI to watch,
   one takeover test, a fault drill that runs by itself, the card pulled twice.
2. **The K-UI folder, with the final bytes.** The same way, with exactly the program that goes on
   the CD. The folder is tried as a file on the card: start K-UI from it, put it into a test
   folder, spoil two files there and repair them, compare. Today's disc is read once more.
3. **The new disc.** First start, the disc's own check (about 2 minutes), K-UI from the disc with
   no card and the disc taken out.

Several changes are tried in one visit, as in the list you picked from. Each is its own commit, so
one that misbehaves can be taken out alone. For the two parts of the hand-over that have no
forerunner in the project, the test page has a switch back to today's way, so that visit 1 can go
on if one of them fails.

Before each visit you get the screens as pictures, drawn on the PC by the program's own code.

### What stays unproven until the burn

- **The console finding the new program on the disc.** The 3 KB starter's code is not touched;
  only its table of positions, sizes and checksums is filled in anew, as from version 3 to 4. On the
  PC the starter itself is run against the finished image.
- **The very first contact with the card after power on.** The commands are those of today's disc,
  line for line. The routine that takes in the card's data was rewritten on 19 December; it runs in
  the K-UI you use, but has never made the first contact. Pulling the card in visit 1 rehearses it;
  if that shows any difference, the disc keeps the old routine.
- **The start straight after the licence screen without clearing the sound and video memory
  (row 12).** From the card, today's disc has already cleared both before the new program starts.
  The sound chip is still stopped by the same call in the same place; only the clearing is left
  out, and K-UI clears both itself. A wrong picture for a moment or a click is the worst I can see.
- **The folder at its place on a real disc.** Every file carries a checksum that is tested before
  the file is used or copied, and the folder is there twice.
- **The burn itself.** PC verify after burning, then the disc's own check.

### The way back

Today's disc is not touched and keeps working with every card. The new tools program works under
both discs. Each ZIP has a `2-BACK` folder that puts today's Card tools back.

### Effort for each step

Under the project's standing rule. Which model is named in the chat, not here.

| Step | Effort |
|---|---|
| Reading this plan once more with fresh eyes before anything is built | high |
| Build of step 1 (the new start) and of step 2 (the folder) | high, ultracode off |
| ZIPs, records, counts | medium |
| A console run that stops without a named cause | max; the strongest model only with your word |

---

## 2. For the builder

### 2.1 Ground rules

- **Reader inputs are not edited.** Among them `src/bootstage/*`, `tools/boot_disc.py`,
  `tools/runtime_package.py`, `Makefile.dc`, `src/core/runtime_image.c`, `src/core/data.c`,
  `src/core/storage_policy.c`, `include/kui/runtime.h`, `include/kui/storage.h`,
  `include/kui/media.h`, `include/kui/boot_image.h`, `src/dreamcast/platform.h`. After every commit
  the reader digest of `tools/stage_distribution.py` must still equal `reader_inputs_sha256` in
  `config/distribution.json`.
- **K-UI's bytes stay the same.** `src/dreamcast/main.c`, `src/core/runtime_file.c` and
  `src/core/boot_volume.c` are not edited at all. `src/dreamcast/sci2_session.c` and
  `src/dreamcast/disc.c` are edited only under the new switch. None of these files uses `__LINE__`
  or `assert` (PC), so added lines cannot move K-UI's bytes; all the same K-UI is built at the
  parent and at the new commit with one build ID and the two payloads are compared.
- **No K-UI is built for this work.** The folder on the disc comes from one delivered ZIP (2.9).
  So `tools/check_gui_lines.py` has nothing to check here.
- **The old boot programs stay as they are** until the last commit: variants `ro`, `rw`, `v4`,
  `measure` in `config/sci2-bootstrap.mk`, their tests and the CI job. Files they share with the
  new programs (`boot_storage.c`, `boot_sd.c`, `sci2_session.c`, `disc.c`) change only under
  `#if KUI_BOOT5`.
- **The card start sequence is not edited:** `sci2_sh4_open()`, `configure()`, `sci2_card_init()`
  and `identify()` in `src/experimental/sci2/`. Nothing is added to it at the first contact.
  `card.c` and `sh4.c` have not changed since the list was written (PC: last commits 6df45621 and
  9ae58dc9, 19 December).
- **No large cache call from KallistiOS.** Its `dcache_purge_range()` does nothing from 39,936
  bytes on in code built with `-Os` (25 Dec). Use `ocbp`/`ocbwb` line by line, or the address
  array as in 2.6. `tests/test_sci2_boot_link.py` refuses the other form.
- **One behaviour change per commit** (2.13); records and evidence in separate commits; every claim
  marked host-checked or console-run. Manual-copy ZIPs, names with the CST stamp and the build,
  an exact inventory, a `2-BACK` folder, and the test list in the chat with each ZIP.
- Evidence goes to `docs/evidence/boot-disc-v5/`.

### 2.2 Two programs from one source

| | Disc program | Tools program |
|---|---|---|
| Variant | `disc5` | `tools5` |
| Writes to a card | Never. `KUI_BOOT_READONLY=1`; no writing routine is linked (link test). | Yes, through the existing confirmed write route. |
| On the CD | Three checked copies, `KUIBOOT1.BIN` to `KUIBOOT3.BIN`, flat. | Inside the folder pack as `tools.kui`. |
| On a card | `KUI/bootdisc.kui` (row 7). For the rehearsal: `KUI/recovery.kui`. | `KUI/tools.kui` |
| Holds | Start, loader, retries, takeover, pack reader, "Start K-UI from this disc", read-only Diagnostics (card check, log), the rehearsal page. | Write test, save log, benchmark, optical check, installer, compare, disc check. |
| Title | "K-UI Bootloader v5" | "K-UI Card tools v5" |

(design) New code lives in a new directory, `src/bootdisc/`, with its own `main.c`. Today's boot
programs are 404 lines (read-only) to 471 lines (writing) of the 8,301-line `src/dreamcast/main.c`
that K-UI is built from (PC count), reached through conditionals four deep. A separate main keeps
K-UI's file untouched and lets the dead parts go. Likewise the screens: `src/bootdisc/ui.c` (pure
menu logic) and `src/bootdisc/draw.c` (pure drawing with the existing font), so that
`src/core/boot_ui.c` and `src/dreamcast/boot_draw.c` stay as the old programs need them.

Suggested files: `main.c`, `ui.c`, `draw.c`, `load.c` (2.5), `exec.c` and `exec_asm.S` (2.6),
`wraps.c` (2.7), `pack.c` (2.9), `install.c` (tools only, 2.9), `rehearse.c` (2.10). New headers:
`include/kui/boot_origin.h`, `include/kui/boot_fault.h`, `include/kui/boot_pack.h`. Reused as they
are: the card drivers, `src/core/boot_image.c` (file order only), `src/core/boot_volume.c`,
`src/core/ext4_boot.c`, FatFs, `src/apps/boot_splash.c`, and the directory walk of
`src/bootmeasure/disc_table.c` (console-run on 25 December), extended to look up one more name.
The new main defines what the linked modules call from it (`kui_log`, `kui_cancelled`,
`kui_ui_set_hz`, `kui_cpu_census_mark`).

Build: a new `config/boot5.mk` that includes `Makefile.dc`, so `config/sci2-bootstrap.mk` is left
alone. Flags `-DKUI_SCI2_BOOT=1 -DKUI_BOOT5=1` and today's private flags for the three card
objects; for `disc5` also `-DKUI_BOOT_READONLY=1` and `-include config/boot-readonly.h`; for
`tools5` `-DKUI_BOOT5_TOOLS=1`; `-Os`, `--gc-sections`, and the four `--wrap` options of 2.7.
`BOOT_PICTURES=1|3` chooses the pictures (question 1). The same start flags for KallistiOS as
today's boot program.

Size (estimate, from today's link map of `ro`: 281,392 bytes with a 32 KB picture): disc program
about 0.26 MB without pictures, about 0.5 MB with one, about 0.9 MB with three; tools program
about 0.45 MB. Parts to drop, sizes from the list's notes and not measured again: number printing
with fractions 7,950 bytes (use the whole-number print family), serial code that cannot run 6,265,
the writing half of the ext4 library 9,448. The build records the size of every object from the
link map; nothing here is promised to the byte.

### 2.3 Two records

**Transport record** (exists, `kui_storage_boot_marker`, `src/dreamcast/boot_sd.c`): tells a
program which card port it was loaded from. Exactly one per program, as today.

**Origin record** (new, `include/kui/boot_origin.h`): initialised data, 4-byte aligned, exactly one
in each of the two new programs and none in K-UI.

| Word | Meaning |
|---|---|
| `magic1`, `magic2` | two fixed words |
| `version` | 1 |
| `role` | 1 disc program, 2 tools program (fixed in the file) |
| `origin` | 0 none, 1 takeover, 2 menu |
| `request` | 0 none, 1 put K-UI on the card, 2 compare, 3 check the disc, 4 save the log, 5 open the tools menu, 6 stop at the menu |
| `pack` | 0 none, 1 this disc, 2 the file `KUI/disc-pack.bin` (rehearsal) |
| `target` | 0 `KUI`, 1 `KUITEST` (rehearsal) |
| `buttons` | B, X and Y pressed so far, so that a tap is not lost in a hand-over |
| `log_address`, `log_bytes`, `log_crc` | a log handed over in memory, or 0 |
| `check` | the complement of the sum of the words above |

The loader fills `origin` to `log_crc` and `check` in the loaded copy in memory, never in a file,
exactly as it fills the transport record. What a program does when it starts:

| Role | Transport record | Origin | Who started it | What it does |
|---|---|---|---|---|
| disc | unset | none | the CD's starter | acts as the disc: loads at once |
| disc | set | none | today's disc (X) | menu, no automatic load; the rehearsal page is shown |
| disc | set | takeover | a version 5 disc, as `bootdisc.kui` | acts as the disc on the known port; never looks for `bootdisc.kui` |
| tools | set | none | today's disc (Card tools) | its menu |
| tools | any | menu | a version 5 disc program | the job named in `request` |

A file in a K-UI role (`boot.kui`, `runtime.kui`, `recovery.kui`) that carries an origin record is
refused as "a boot program, not K-UI". `boot.kui` as a loader that takes over ends with this disc;
`bootdisc.kui` replaces it. A program loaded for the takeover must have role 1, for the tools
role 2; the loader checks this before anything is started. Today's `KUI/tools.kui` and the
measuring program carry no origin record, so a version 5 disc passes them by and uses its own
tools program.

### 2.4 Start and screens (rows 4, 9, 11)

Order in the disc program's `main()` (design):

1. `kui_storage_boot_begin()` as today; read the origin record.
2. `vid_set_mode(DM_640x480 | DM_MULTIBUFFER, PM_RGB565)`, clock, first log lines.
3. Switch the button latch on (below).
4. Draw the first picture with the status line. 115 ms (25 Dec).
5. `kui_disc_stop()`, 5 to 10 ms (25 Dec). It carries no data.
6. `kui_vmu_lcd_startup()`, not waited for, as today.
7. Acting as the disc: B held or pressed opens the menu, X starts the spare, otherwise the load
   begins now. Not acting as the disc: the menu.

The worker thread for Diagnostics is made when the menu first opens, not before the load.

**Buttons during an automatic load.** Only B (menu), X (spare K-UI) and Y (log) act. A, Start and
the arrows do nothing, so a touched stick does not stop a start. (Today any button but A pauses
the countdown; there is no countdown any more.) A button already held at the first look counts.
The load runs on the main thread in pieces of about 88 ms (25 Dec), so a short press between two
looks would be lost. A handler added with `vblank_handler_add()` therefore ORs the controller
state the library already holds into one word 60 times a second; it calls nothing that can wait.
The loader reads and clears the word with interrupts off, between pieces.

**Progress.** In the place of today's countdown panel, `box(32,16,576,64)`: one text line and a
bar 544 pixels wide that grows by one step per piece (about 31 for today's K-UI). The bar is drawn
straight into the frame on show (`vid_get_start(vid_mode->fb_curr)`); a whole redraw costs about
40 ms (25 Dec) and is done once per file, not per piece. Under it, once:
`B Menu   X Spare K-UI   Y Log`. After a takeover the line reads "Boot program from the card,
build ...".

**Menu.** Six rows of 36 pixels in today's left panel:

| Row | Does |
|---|---|
| Start K-UI | card: `runtime.kui`, then `recovery.kui` (as today) |
| Spare K-UI | card: `recovery.kui` only (X; today's "Recovery") |
| K-UI on this disc | a page: Start K-UI from this disc; Put K-UI on this card; Compare this card with the disc; Check this disc |
| Card tools | the tools program's menu |
| Diagnostics | read only: the card port (left and right act here only); Check the card (reads every K-UI file with all checks and times, starts nothing); the log; Rehearsal (shown only when started from a card) |
| Help | paths, keys, what to do when it will not start |

The tools program is taken from the card (`KUI/tools.kui`) when that file is a version 5 tools
program, and otherwise from the pack on the disc. One rule for the menu row and for the jobs.

**When K-UI did not start** the disc shows a page, not a line. Example (design):

```
K-UI did not start from the card (SCI2).
  KUI/boot.kui       damaged: its checksum is wrong
  KUI/runtime.kui    could not be read (2 tries)
  KUI/recovery.kui   not on the card
If it keeps failing: take the card out, put it back, then Try again.
> Try again
  Start K-UI from this disc
  Boot menu
```

With no card: "No card answered on SCIF, SCI2 or IDE. Put the card in and choose Try again."
The reasons come from one list, `include/kui/boot_fault.h`:

| Fault | Text | Next |
|---|---|---|
| no device | no card answered on this port | next port; after all ports, once more, then the page |
| card start | the card answered before and does not start now | page |
| other card | another card is in the slot | page; Try again accepts it |
| layout unsupported, ambiguous, invalid | the card's partitions: a kind this disc does not know; two it cannot choose between; a damaged table | page |
| no file system | no FAT32 or exFAT on the card | next port, else page |
| file missing | not on the card | next file |
| read | could not be read (n tries) | 2.5 |
| checksum | damaged: its checksum is wrong | next file |
| not K-UI, too big, no record, boot program, wrong role | not a K-UI file; larger than 8 MiB; older than this disc can start; a boot program, not K-UI; not the right kind of program | next file |
| memory | not enough memory | page |
| port, drive, write | "Power off." with the port's own reason | stop |

**Row 11.** The status line and key hints get a panel behind them, so they do not sit on the
picture's credit lines. The log page breaks lines at words when drawing (the shared log code is
left alone) and never adds "..." where text goes on. Left and right change the card port only on
the Diagnostics page. A card with a partition of a kind the disc does not know gets its own
message; what is accepted is not widened (`kui_select_volume()` in `src/core/data.c` is K-UI's own
choice and a reader input).

Every page is drawn on the PC by a small program like today's `tests/render_boot.c`, and the
pictures go to the owner with each ZIP.

### 2.5 Loading and getting over a fault (rows 5, 8, 10)

`src/bootdisc/load.c` replaces `kui_bootstrap_start()` and `kui_runtime_read()` for the new
programs. The file order is today's and comes from `kui_boot_image_mode_path()`: unattended
`boot.kui`, `runtime.kui`, `recovery.kui`; Start K-UI `runtime.kui`, `recovery.kui`; Spare
`recovery.kui`. The port order is today's: SCIF, SCI2, IDE on Auto, or the one that is known.

**One file, read whole** (row 8). One buffer from `aligned_alloc(32, ...)`, the file read from
byte 0 in pieces of 131,072 bytes. That is 256 sectors, the most the card driver repeats after a
late answer (code). After the first piece the 64-byte header is checked by the loader's own rules
(below); a wrong file costs one piece. Each piece is checksummed and searched for the two records
while it is still in the cache, with aligned 32-bit loads, the search running on in the one buffer
across piece borders. At the end: the file checksum, exactly one transport record (the exception
for old K-UI files on SCIF stays as in `accept_image()`), and no origin record in a K-UI role.
The whole-piece load is console-run: 2.83 s against 2.98 s (25 Dec, `load_whole()` in
`src/bootmeasure/measure.c`). The search is an estimate: 0.03 to 0.06 s against 0.16 s.

**Limits** (row 10), checked in the loader, not in `kui_runtime_header()`: magic `KUIRUN1`,
version 1, header 64 bytes, payload at most 8 MiB and equal to the file's size less 64, both
addresses `0x8c010000`, memory at least the payload and at most 14 MiB, header checksum, a build of
12 hex digits. Before the hand-over, as in `bootstrap.c` but with the real payload size where
today the constant 4 MiB stands: the source aligned and above `0x8c010000`, its end at least
64 KiB below the stack, the destination's end at least 64 KiB below the stack. A file on an ext4
card keeps today's reader and its 4 MiB limit. The games' return to K-UI and K-UI's restart keep
4 MiB; that is separate work.

**Getting over a failed read** (row 5). The rule today: any failed read after a card has answered
sets a flag that nothing clears, and the menu says "Storage halted. Power off." (code:
`kui_sci_native_error()` and `kui_boot_sci_close()` in `boot_storage.c`). The new rule, for
sessions that only read:

- A failed read ends the session. The port is handed back; if that works, the card is started
  again from nothing by the unchanged start sequence, the file system is mounted again, and **the
  whole file is read again from byte 0**. Nothing is patched and no bad block is passed on ("never
  mask a bad CRC" in `reader.c` stays true).
- A file is read at most twice: the first read and one repeat. Then the next file. `boot.kui` and
  `runtime.kui` are the same K-UI in two places on the card, so the next file is a further try.
- Starting the card again: up to five whole start sequences, waiting 0, 50, 150, 300 and 500 ms
  before them, with B, X and Y live. It must be the same card (same identity as before). Another
  card is taken only when the owner chooses Try again.
- A wrong file checksum after reads that all passed their block checks goes to the next file at
  once: a second read would bring the same bytes.
- After the last file the page of 2.4. If a card answered on a port and could not be read, the
  loader does not go on to another port by itself; if the card simply has no K-UI, it does, as
  today.
- When nothing answers on any port the round is made once more after 150 ms, then the page.
- An image is started only if its session ended cleanly: the card's identity read again at the
  end, and the port handed back. Otherwise that counts as a failed read.
- The worst case is a card on which every read fails late: six reads, about 17 s (estimate). The
  screen says what it is doing all the time, and B stops it.

**What still stops everything** ("Power off"), as today: the port itself in an unknown state; any
fault in a session that writes; IDE, which keeps today's rule in full (a stuck device shares the
bus with the drive); a drive that did not end a data transfer cleanly.

**Why this is safe** (code). The card port driver ends every transfer in `finish()`
(`src/experimental/sci2/sh4.c`) and marks the port lost on any state it does not expect; closing
the port marks it lost when its registers cannot be put back (`sci2_sh4_close()`). The console
makes the clock itself, so a pulled or silent card only delivers idle bytes: the transfer still
ends properly, and the fault is the card's, not the port's. A card that fails a block check is
brought to rest by the driver's own stop command (`close_read()` in `card.c`); one that does not
answer that either is marked as in an unknown state, which a start from nothing puts right. So
"port lost" and "card in an unknown state" are told apart already; today both end in the same
halt.

The changes, all under `#if KUI_BOOT5`:

- `sci2_session.c`: the function below, and `kui_sci2_port_lost()`, which returns
  `session.port.poisoned`. Three places ask the drive on the card's behalf: `drive_usable()`,
  `kui_sci2_boot_raw()` and the check at the top of `kui_sci2_close()`. For a session that only
  reads they ask `kui_boot_card_halted()` instead.

```c
/* Reading boot sessions only. True when the port is back at rest; the card
 * may be in any state and is started again from nothing. */
bool kui_sci2_boot_retire(void) {
    if(session.writable || session.writes.calls) return false;
    if(session.active) (void)kui_sci2_close();
    if(session.active || session.port.poisoned) return false;
    quarantined=false;
    return true;
}
```

- `boot_storage.c`:
  - a flag `read_failed` beside `stopped`, which stays final;
  - `kui_sci_native_error()`: for a reading session whose port is not lost it sets `read_failed`;
    in every other case `stopped`, as today;
  - `kui_boot_card_halted()` (new): `stopped`, or a drive fault after a data command (below);
    `kui_boot_sci_open()` asks it for a reading session where it asks `kui_boot_storage_halted()`
    today;
  - a failed open for reading is no halt unless the port is lost; the session is retired, and the
    caller hears "no device" (nothing answered) or "card start" (a card answered before, or
    answered and then failed);
  - `kui_boot_sci_end()` (new, for reading sessions in place of `kui_boot_sci_close()`) returns
    clean, read failed, other card or halted. A failed session is retired without one more card
    command. A sound one gets today's identity check and close; a failure of either counts as a
    failed read; an identity that was read and differs is "other card";
  - `kui_boot_card_forget()` (new) clears the remembered identity; it is refused once a writing
    session has been opened in this run.
- `boot_sd.c`, `failed()`: a failed read on SCIF sets `read_failed`; the restart is
  `sd_shutdown()` and the whole `sd_init` again. IDE is unchanged. SCIF has no adapter on the
  owner's console as far as this plan knows: host-tested only, and said so in the record.

**The drive** (fault 3 of the list). Today a drive that neither stops nor can be called off halts
the card too. New: the programs count the drive commands that carry data (reading the pack, the
disc check, the optical check). While that count is zero, a drive fault only switches the disc
entries and IDE off for this run, because a stop carries no data and nothing can still be written
into memory. Once a data command has been issued, a drive fault stops everything, as today.
Sessions that write keep today's rule whatever the count. K-UI's own rule about such a drive is
K-UI's and is not changed; the fault has never been seen (25 Dec: the drive stopped in 0.01 s).

Not added: a stop command sent to the card before a restart (the list had it). The driver has
already tried it by then, the first contact must stay as it is, and the one state it would help
(a card left in the middle of a transfer without losing power) cannot be made by hand for a
console test. The page's hint covers it: taking the card out and putting it back starts it from
nothing.

### 2.6 The hand-over (row 8)

Today `arch_exec()` switches both caches off and then copies K-UI into place, every instruction
fetched from memory: 135 ms per MiB, 0.52 s for K-UI (25 Dec). With the source read through the
cache the same loop takes 19.8 ms per MiB, 0.08 s (25 Dec).

`kui_boot_exec(image, bytes)` in `src/bootdisc/exec.c` follows `arch_exec_at()` of the pinned
KallistiOS step for step:

1. `irq_disable()`.
2. Copy the template to a buffer on the stack and fill in its values: source (cached address),
   destination `0xac010000`, words (bytes rounded up to 4), `_arch_old_stack`, the cached address
   of the copy loop and the uncached address of the tail.
3. `dcache_wback_range()` and `icache_sync_range()` on that small buffer, as KallistiOS does
   (well under the size at which its cache calls misbehave).
4. `arch_shutdown()`.
5. Restore SR, VBR and FPSCR with KallistiOS's three statements.
6. Jump to the buffer through its uncached address (`| 0x20000000`).

It differs from `arch_exec_at()` in four places: the buffer is entered through its uncached
address; every changed cache line is written to memory before the copy; the caches are switched
off after the copy, not before it; and the write-back of the whole image is left out, because the
copy reads the source through the cache.

The template (`exec_asm.S`), in the order it runs:

| Where | What |
|---|---|
| uncached | Write 0 to the 512 entries of the operand cache's address array, `0xf4000000 + 32 i`. Each write first writes a changed line back to memory, then marks it empty. It is the loop of the disc's own starter (`src/bootstage/stage1_entry.S`) and of KallistiOS's `cache_write_ccr`, which run on every start today. |
| uncached | `CCR = 0x090b`, eight `nop`: both caches on and emptied, every write through the cache also goes to memory. The value and the sequence the starter uses first thing on every start. (KallistiOS runs with `0x090d`, where a write can wait in the cache.) |
| uncached | Load source, destination and count; jump to the copy loop at its cached address. |
| cached | The copy loop, KallistiOS's own six instructions, byte for byte as measured on 25 December: source through the cache, destination through the uncached address. |
| cached | Jump to the tail at its uncached address. |
| uncached | `CCR = 0x0808` (both caches off and emptied), eight `nop`. |
| uncached | `r15 = _arch_old_stack`, `lds.l @r15+,pr`, jump to `0xac010000`: the end of KallistiOS's template. |

**Why the 512 writes cannot be left out.** The boot program's own data lies where K-UI is copied
to, and the last bytes the loader wrote into K-UI's image may still wait in the cache. Emptying
the cache without them would lose those bytes; leaving the cache as it is would let a waiting
line be written to memory later, on top of K-UI. After the 512 writes no line is waiting, the
mode that follows lets none arise, and the template stores only through the uncached address
anyway. For the same reason the saved return address on the old stack is in memory when it is
read with the caches off. The copy runs forward and the destination lies below the source, so
every source word is read before its place can be written.

**PC test** (`tests/test_boot_exec.py`): the assembled template run in `tests/sh4_mini.py` with a
model of the operand cache (the model of 25 December,
`docs/evidence/boot-disc-measure/console-2026-12-25/cache_model.c`, explained the measuring
program's fault exactly). Cases: sizes of 4 bytes, 36 bytes and K-UI's; changed lines planted in
the source, over the destination and over the saved return address; a source that overlaps the
destination, 36 bytes and 4 KiB above it. At the end: destination equal to source, `CCR = 0x0808`,
stack and return address right, no changed line left. **The same template without the 512 writes
must fail**, or the test proves nothing. The link test requires `kui_boot_exec` in both new
programs, lets only `rehearse.o` refer to `arch_exec` (2.10), and compares the loop's bytes with
KallistiOS's as it does today for the measuring program.

**Console.** Every rehearsal start of K-UI goes through this hand-over. A mistake shows at once
and every time; the rehearsal page then switches to today's way (2.10), and the build that is
burned keeps whichever way has run on the console.

Not assembled and not run. The table is a design, not tested code.

### 2.7 No needless clearing (row 12)

Both new programs are linked with `--wrap` for four library routines. The library itself is not
changed; nothing else in the programs calls them (code).

| Routine | The library does | The new programs do |
|---|---|---|
| `spu_init()` | sets the sound memory mode, stops the sound processor, clears 2 MiB (278 ms), loads an idle program, starts it, sleeps 10 ms, sets the CD audio levels | sets the mode, `spu_disable()` |
| `vid_init()` | sets the video mode, clears 8 MiB (103 ms) | clears the first 614,400 bytes (one frame, about 8 ms, estimate), then sets the mode |
| `spu_shutdown()` | `spu_disable()`, clears 2 MiB | `spu_disable()` |
| `vid_shutdown()` | sets the mode again, clears 8 MiB | nothing: the picture stays until the next program's own start |

Times: 25 Dec. `spu_disable()` stops the sound processor and silences all 64 channels (code). The
boot programs play no sound. Every program the disc starts is a KallistiOS program that runs its
own full start: K-UI, the tools program, a takeover program. K-UI's own start sequence is not
touched and takes exactly as long as today; it starts the sound first and the video after it
(code), so the picture stays up for the first part of K-UI's start. A takeover or tools start
shows black for about 0.1 s until that program has drawn its own picture.

For the rehearsal the two wrappers of the hand-over can call the library's own routines through
`__real_spu_shutdown()` and `__real_vid_shutdown()` (2.10).

Gain: about 0.38 s less black before the picture and 0.38 s less between the load and K-UI
(25 Dec).

### 2.8 Takeover (row 7)

Only when the program acts as the disc, its origin is not "takeover", and B is neither held nor
pressed: in the first card session, before `boot.kui`, look for `KUI/bootdisc.kui`. Absent: one
directory lookup. Present: load it by 2.5 (so a failed read is repeated), and require role 1 and a
build other than the running one. Then fill in the port, origin "takeover", the buttons pressed so
far and the log, and hand over. On any fault the disc goes on with its own program and writes one
log line.

A hung `bootdisc.kui` is passed by holding B while switching on; Help says so. The file is not in
the updater's list of software paths (code: `software_path_v2()`), and the folder pack never
contains it (2.9). It reaches a card by hand only.

Cost while the file is there (estimate): its read, 0.2 to 0.6 s for 0.26 to 0.9 MB; the second
start of a program and its picture, about 0.2 s.

### 2.9 K-UI on the disc (row 6)

**The pack.** One block, stored in `KUIPAD1.BIN` and again in `KUIPAD2.BIN`. Both files exist on
today's disc as 64 MiB of zeros each and keep their names and sizes, so the three program copies
keep their distance. Sectors are 2,048 bytes; numbers little-endian.

| Part | Content |
|---|---|
| Head | `KUIPACK1`, version 1, bytes of the head and of the whole pack, number of files, K-UI's build, date and time (CST), SHA-256 of the ZIP the tree came from, checksum of the table, checksum of the head |
| Table | per file: path under `KUI/` (80 bytes), offset, bytes, CRC-32 |
| Files | as they are, each from a sector border, `tools.kui` first, `runtime.kui` second, the rest by path. Files with the same content share one place (`boot.kui` and `runtime.kui`). |

At most 64 MiB and 512 files. Today's folder: 138 files, 38.6 MB, about 34.5 MB in the pack (PC).

**The pack tool** (`tools/pack_boot_disc.py`, new) takes a delivered ZIP and its SHA-256, checks
the hash, and packs its `KUI/` tree byte for byte, with one exception: `tools.kui` is the tools
program built with the disc program, in place of the version 4 Card tools the ZIPs carry today.
The pair is burned together, and the new tools program also works under today's disc. The tool
refuses: any path outside the updater's list of software paths (`software_path_v2()` in
`tools/update_package.py`); `recovery.kui`, `bootdisc.kui`, `bootdisc-test.kui`, `disc-pack.bin`;
a tree whose `boot.kui` and `runtime.kui` differ. It writes a list of every file with size and
SHA-256 next to the pack, and names the exchanged file in it. An option makes the small test pack
for the rehearsal: `tools.kui`, the K-UI file and a few small files, about 6 MB.

**Finding it at run time.** As the measuring program found the disc's starter on 25 December:
`kui_disc_prepare_launch()`, the data track from the table of contents, `kui_disc_measure_begin()`,
the volume descriptor at the track's sector 16, the root directory, then `KUIPAD1.BIN` by name
and its first sector. The two read functions in `disc.c` are built today only for the measuring
program; the new switch builds them too. No address is patched into the program, so the bytes
tested from the card are the bytes that are burned. Today's disc answers "This disc carries no
K-UI folder". Reads are 16 sectors per command, as measured (608 to 679 KiB/s, 25 Dec). If a read
fails or a file's checksum is wrong, the same file is taken from the second pack.

One reader with two sources: the disc, and for the rehearsal the file `KUI/disc-pack.bin`.

**In the disc program.**

- *Start K-UI from this disc*: read `runtime.kui` from the pack through the checks of 2.5, fill in
  the card port if a card answered in this run (the path of every start today), else leave it
  unset and K-UI looks itself; hand over. Before A the page shows the disc's K-UI build and date
  and, if a card answers, the build of the card's `KUI/runtime.kui`.
- *Put K-UI on this card*, *Compare*, *Check this disc*: load the tools program (2.4), fill in
  origin "menu", the request, the pack source and the port, hand the log over, and start it.
  From the pack about 1.1 to 1.3 s (estimate).

**In the tools program.**

*Compare* reads every file of the pack's table on the card and sorts it:

| Class | Meaning |
|---|---|
| same | the checksum matches the disc's |
| missing | not on the card |
| damaged | a `.kui` file that fails its own header or checksum, or a file of length 0 |
| other | everything else that differs: a sound `.kui` of another build, or another file whose content differs |

It shows the counts, the card's K-UI build and the disc's build and date. Build numbers have no
order, so it does not say which is newer. A full card takes about 26 s (estimate). It writes
nothing and opens no writing session.

*Put K-UI on this card* runs Compare first, then offers one of:

| The card | Offer |
|---|---|
| No `KUI/runtime.kui` and no `KUI/boot.kui` | **Put K-UI on this card**: every file of the pack. |
| Its K-UI has the disc's build | **Repair**: missing files are added, damaged files are replaced. Files of class "other" are listed and left alone. |
| Its K-UI is sound and of another build | Nothing is repaired: files from another version are not a repair. **Replace the card's K-UI with the disc's**, asked twice: every file of the pack that differs or is missing. |
| Neither K-UI copy can be read | **Replace**, as above. |

Rules for every write:

- Only paths named in the pack. Never a file outside `KUI/`; never settings, saves, banks,
  activation records or games; never `recovery.kui` or `bootdisc.kui`.
- An explicit port: the one handed over, shown on the screen, or chosen with left and right. Auto
  never writes, as today.
- Only a single FAT32 or exFAT volume, as today's write tests. Anything else gets a message. The
  disc does not format a card.
- Room first: the bytes to write, rounded up to clusters, plus 1 MiB. Too little: both numbers
  are shown and nothing is written.
- Three passes. **Copy**: every file goes to `KUI/from-disc/<path>` and is synced. **Check**:
  every copied file is read back from the card and its checksum compared (once more from the
  second pack if wrong, then stop). **Swap**, only when all are good: the card's file, if any, is
  moved to `KUI/replaced-NN/<path>` and the new one into its place; `runtime.kui` and then
  `boot.kui` come last, so one of the two is whole at every moment. The swap is a matter of
  seconds; until it starts, the card's K-UI is untouched.
- Nothing is deleted. The installer overwrites only its own work folder and removes it when empty.
  `NN` is the first unused number from 01 to 99.
- A run that was cut off is finished by running it again: Compare sees what is still missing.
- At the end the result is saved as a report, and the screen offers "Start K-UI now".

Reading comes from the disc in runs of about 1 MiB between writes, so the drive does not seek for
every piece. Time for an empty card (estimate): about a minute of reading at the measured speed;
writing 35 to 85 s at 400 to 1,000 KiB/s (the project's write tests on record ran at about 800 to
1,200 KiB/s; a file-by-file copy with its directory updates has not been timed); the read-back
about 25 s. Together **2 to 4 minutes**.

*Check this disc* reads the three program copies against the starter's table and every file of
both packs against its checksum, and reports speed and errors: about 2 minutes (estimate).

### 2.10 The rehearsal page

Shown only when the disc program was started from a card with origin "none", that is by today's
disc. Its code is in the burned program too, so that the program tested is the program burned; it
cannot be reached when the CD starts it.

| Entry | Does |
|---|---|
| Start as the disc would | sets "acting as the disc" with the port unset and runs the automatic start: takeover lookup, `boot.kui`, `runtime.kui`, `recovery.kui`, the hand-over |
| Start as the disc would, test takeover file | the same, looking for `KUI/bootdisc-test.kui`, with the request "stop at the menu", so that the result can be read |
| Hand-over: new, or as today's disc | two switches, both "new" at first: the copy (2.6, or `arch_exec()`), and the clearing (2.7, or the library's own routines). For visit 1 only: if K-UI does not appear, the visit goes on with today's way, and the part at fault is known |
| Fault drill | four runs without the hand-over, each with one planted fault: one read fails once; one read fails twice; one byte of the first file is wrong in memory; the first file is treated as missing. Each prints what it expected and what happened. |
| Pull the card | twice: at rest, and while a read runs. Each time it shows the page of 2.4, asks for the card back, and loads without the hand-over |
| K-UI folder from the test file | the page of 2.9 with the pack source `KUI/disc-pack.bin` and the target `KUITEST/` |
| Spoil the test folder | in `KUITEST/` only: moves one file away and changes one byte of another, so Repair has something to do |
| Save log | hands the log to the tools program, which saves `diagnostics.txt` and shows its path |

`KUI/bootdisc-test.kui` is a second build of the disc program with another build ID, padded past
4 MiB by a test script (the packing tool refuses such a file, and stays as it is). Its menu shows
"Started through takeover" with its size. One file proves rows 7 and 10: no K-UI of that size can
exist today.

Planted faults and the two switches are set from this page only, by flags that nothing else sets.

**The log handed over in memory.** The disc program cannot write, so it copies its log to
`0x8cd00000` (only if its own heap ends below that), with length and checksum in the origin
record. The next program checks and takes it first thing in `main()`. The hand-over's 512 writes
put it into memory. The log is at most 115,500 bytes (code).

### 2.11 Tools on the PC

- `tools/pack_boot_disc.py` (2.9).
- `tools/rebuild_boot_v3.py`: `build()` takes the two spacers as an optional input; without it the
  output is today's, byte for byte. `layout()` keeps rewriting only what it rewrites today. The
  checks in `tools/boot_disc.py` (`verify()`, `check_layout()`) do not ask for empty spacers (code),
  so that reader input stays untouched. Encoding costs 0.58 ms per sector (PC), about 10 s for the
  pack's 16,850 sectors; it is encoded once and written into both places.
- `tools/software_distribution.py`: a `V5` entry beside `V4`; `KUI/tools.kui` becomes the tools
  program, and the disc program is kept with its hash under `resources/boot-disc/`. Last commit.
- `docs/boot-recovery.md` and the release's install text: the version 5 menu and keys. Last commit.

### 2.12 Tests on the PC

| Test | What it must show |
|---|---|
| `tests/run_sci2_boot.sh` (`tests/test_sci2_boot.c`) | For the new programs an expected end per planted fault, in place of "every fault halts": read fault once, recovered; twice, next file; card gone, page; other card, page; port fault, stop; drive fault before and after a data command; any fault while writing, stop. The old programs' expectations stay. |
| New loader test | The checks of 2.5 against real K-UI files and against planted damage in every header field; 8 MiB accepted, one byte more refused; B at every piece border. |
| `tests/test_boot_exec.py` | 2.6, with the failing run without the 512 writes. |
| `tests/test_sci2_boot_link.py`, new variants | Disc program: no writing routine linked, one transport record, one origin record with role 1, `kui_boot_exec` present, `arch_exec` referred to by `rehearse.o` alone, the title, no large cache call. Tools program: role 2. K-UI: no origin record. |
| Pack tool test | Build, read back, every file's hash; each refusal of 2.9; the exchanged `tools.kui` named. |
| Installer test | Against real FAT32 and exFAT images on the PC: empty card; same version with one file missing and one damaged; another version; too little room; the write stopped after every single write and run again. The end state is always "all files match" or the card's K-UI as it was plus the work folder. |
| `tests/test_rebuild_boot_v3.py` | With a pack: every sector checked, the directory compared field by field with version 4's, the starter run against the image (`tests/test_boot_stage1.c`), every file of both packs read back by hash. Without a pack: today's result. |
| K-UI and readers | K-UI's payload unchanged; the reader digest unchanged. |
| Screens | Every page rendered to a picture. |

Slow tests are split into parts that run side by side.

### 2.13 Commits, in order

Each is one behaviour change. Step 1 ends in visit 1, step 2 in visit 2. Several commits go into
one visit, as the list's order has it. That is not the reader rule of one console comparison per
change; it keeps the visits few, and a commit at fault is taken out or mended alone.

| # | Commit | Rows |
|---|---|---|
| 1 | The two programs build from `src/bootdisc/`, behaving as today's read-only and writing programs do (three-second wait, today's halt rule, `arch_exec`) | 9 |
| 2 | Start and hand-over without clearing | 12 |
| 3 | The hand-over | 8 |
| 4 | The loader: whole pieces, its own checks and limits, the record search | 8, 10 |
| 5 | Card restart, repeats, the fault page | 5, 11 |
| 6 | Load at once, the bar, the button latch | 4 |
| 7 | Menu rows, log page, port keys | 11 |
| 8 | Origin record, takeover | 7 |
| 9 | Rehearsal page: start as the disc would, the two switches, fault drill, log hand-over | test only |
| 10 | Pack tool and pack reader (disc and file) | 6 |
| 11 | Start K-UI from the pack | 6 |
| 12 | Installer, compare, disc check | 6 |
| 13 | The disc builder takes the pack; its test | 6 |
| 14 | Distribution tool, documents; the old variants and their CI job go if the owner agrees | all |

### 2.14 Console visits

No K-UI file is in any of these ZIPs and no K-UI change is needed. Each README names the K-UI
build the Diagnostics line should show: the one installed on the card.

**Visit 1** (after commit 9). ZIP:

| File | What | On the card |
|---|---|---|
| `1-COPY/KUI/recovery.kui` | the disc program | new; an existing one is renamed first |
| `1-COPY/KUI/tools.kui` | the tools program | replaces today's Card tools file |
| `1-COPY/KUI/bootdisc-test.kui` | the takeover test, 4.2 MiB | new |
| `2-BACK/KUI/tools.kui` | version 4's Card tools | restores |

Test list (it goes into the chat with the ZIP):

1. Control: one normal start with today's disc, nothing pressed. It shows the card and K-UI are
   as before, so that anything odd afterwards belongs to the new program.
2. Switch on, press X at the picture: the new menu, "started from the card".
3. Diagnostics, Rehearsal, Start as the disc would. Watch: the picture stays, the bar fills, K-UI
   appears; no sound, no torn frame. If K-UI does not appear: switch off, X again, set
   "Hand-over" to today's way, repeat, and note which setting worked.
4. X again, Rehearsal, the test takeover file: a menu that says "Started through takeover". Start
   K-UI from it.
5. X again, Rehearsal, Fault drill: four lines, each "as expected".
6. Rehearsal, Pull the card: follow the screen, twice.
7. Rehearsal, Start as the disc would, and press B halfway: the menu at once. Start K-UI from it.
8. X again, Diagnostics, Check the card; then Rehearsal, Save log.

Bring back: the `diagnostics.txt` the screen names. Afterwards delete `KUI/recovery.kui` and
`KUI/bootdisc-test.kui` and put your own spare back; while they are on the card it has no spare
K-UI.

**Visit 2** (after commit 13), with the bytes that will be burned. The ZIP is that of visit 1
with the final programs, plus `1-COPY/KUI/disc-pack.bin`: the small test pack of about 6 MB, or
the full one of about 34.5 MB if the card has room or a spare card is used. The small one leaves
only the amount untested; the full bytes are read back from the image on the PC.

1. Control: as in visit 1.
2. X, Rehearsal, K-UI folder from the test file, Start K-UI from the folder: K-UI comes up.
3. X, Rehearsal, the same page, Put K-UI on this card (it goes into `KUITEST/`): all files missing,
   A, then "all files match".
4. Spoil the test folder, then Repair, then Compare: two files put right, all match.
5. K-UI on this disc, Check this disc, with today's disc: three copies good, "no K-UI folder".
6. Rehearsal, Start as the disc would, and the Fault drill, once more with the final bytes.
7. Save log. Bring back `diagnostics.txt`. Afterwards delete `KUITEST/`, `KUI/disc-pack.bin`,
   `KUI/recovery.kui` and `KUI/bootdisc-test.kui`.

The image is sent after this visit has passed.

**Visit 3** (the new disc).

1. Switch on, press nothing: K-UI. Watch for a wrong picture or a noise.
2. Hold B while switching on; K-UI on this disc; Check this disc (about 2 minutes).
3. No card in the console: the page offers it; Start K-UI from this disc; take the disc out.
4. With a spare card, if there is one: Put K-UI on this card, then start from it.
5. Card tools, Save log. Bring back `diagnostics.txt`.

### 2.15 The burn

- The image is built once, from the exact disc program that ran in visit 2. Its SHA-256, the
  program's and the pack's file list go into the record.
- On the PC before burning: the image read back whole; the 3 KB starter run against it; the
  directory compared with version 4's; every file of both packs read back by hash.
- Same burner, same discs and same speed as version 4. Verify after burning.
- Version 4's disc is kept.

### 2.16 Where this plan differs from the list

- The file is read from byte 0 in 128 KiB pieces. The list had a first sector and then pieces; one
  kind of read is simpler, and a wrong file still costs only one piece.
- Up to five card starts in about a second, where the list had three. No stop command is sent to
  the card before a restart (2.5).
- New files for the main program and the screens instead of more conditionals in the shared ones.
- The hand-over writes every changed cache line to memory before the copy, which the list did not
  spell out, and uses the starter's cache mode for the copy.
- "Repair" and "Replace" are two offers with different rules, because a card's K-UI can be another
  version than the disc's. The list had one. The installer copies and checks everything before it
  swaps anything.
- K-UI from the disc is told the card port when a card answered in this run; the list left it
  unset always.
- A drive fault leaves the card usable only while no data command has been issued. IDE keeps
  today's rule in full.
- Buttons other than B, X and Y no longer stop an automatic start.
- `boot.kui` is K-UI and nothing else; a boot program in that place is refused.
- The disc program is tried as `KUI/recovery.kui` (X), because Card tools is taken by the tools
  program.
- From row 3, which was not picked, one part is here because row 6 needs it: the check of the CD.
  The file viewer and the choice of K-UI versions are not.

### 2.17 Not checked for this plan

- Nothing was built, assembled or run. The hand-over, the retire function and the installer are
  designs. The one thing measured for it is the disc builder's encoding speed (PC).
- No file-by-file write to the card over SCI2 has been timed; the install time is an estimate.
- Disc reads longer than 16 sectors per command were not measured; the plan keeps 16.
- Whether `tests/sh4_mini.py` knows every instruction of the template; it is a test tool and may be
  extended.
- SCIF and IDE on a console. Whether the owner has an SCIF adapter.
- How K-UI behaves on the console when it is started with no card, or as the disc's K-UI with
  another version's readers and settings: read in the code only.
- What a card does that is left in the middle of a transfer without losing power and does not
  answer the stop command. The plan starts it from nothing up to five times and then asks the
  owner to take it out and put it back.
- The pictures' cost was measured for three pictures; the figure for one is worked out from the
  size.
- K-UI's own time from its start to its first screen has never been measured, so the black pause
  that remains is not known, only how much shorter it gets.

### 2.18 Step 1 as built (25 December 2026)

Commits 80f55eb7 to dd67953e on `claude/great-darwin-yjmgfi`. The record of the build, its checks
and the visit 1 ZIP is [docs/evidence/boot-disc-v5](evidence/boot-disc-v5/README.md). Everything
below is **(PC)** or **(code)**; nothing has run on a console.

**Your answers of 25 December (owner), and how they are built in.**

| # | Answer | Built in as |
|---|---|---|
| 1 | "I don't see a problem with the three boot pictures if it costs less than a second." | three pictures stay (`BOOT_PICTURES=3`) |
| 2 | "Newest one" | step 2: the K-UI on the disc is the newest K-UI you have run on the console on burn day |
| 3 | "Yes" | step 2: the disc may replace a card's K-UI when asked twice, the old files kept |
| 4 | "Both stay" | ext4 and CF/IDE stay |
| 5 | "I guess?" | the visit 1 README says to rename an existing `KUI/recovery.kui` first and put it back after |
| 6 | "I have at least a couple dozen blank CDs left but I want to conserve them. Never tried a CD-RW" | still one burn, after two card visits |
| 7 | "I have spare cards. My default is 128gb. But let's keep this pretty trim?" Made clear the same day: "I meant to just keep K-UI pretty trim, or rather not to bloat it out of proportion." | the loader's 8 MiB limit is headroom, not a size to grow into. K-UI e842d183f6c4 is 4,112,636 bytes, 81,668 below version 4's 4 MiB; later menu work looks at K-UI's size first. (First read wrongly as "keep the test small".) |
| 8 | "SCI2 first, then SCI" | read as: on Auto ask the card port (SCI, with the SCI2 driver) first, then the serial adapter (SCIF), then IDE. The boot programs have no old SCI driver. Commit 9c54f03d |

**Where the build differs from the sections above.**

- 2.4, 2.5: on Auto the ports are asked in the order SCI, SCIF, IDE (answer 8). Version 4 asks
  SCIF first.
- 2.4: Y during a start stops it and opens the log; B from there goes to the menu, X starts the
  spare.
- 2.5: a drive fault keeps version 4's rule (the page "Power off"). The finer rule of 2.5 ("no
  data command yet: the card is unaffected") is left for step 2: the independent read found four
  more places it would have to reach (finding 2 below).
- 2.5: "other card" is a result of opening the card, not of the check at the end of a session
  (finding 3). The five restarts stop on it; Try again takes whatever card is in the slot.
- 2.5: when a file could not be read twice and no later file can be started, the page names the
  unread file, whatever is wrong with the later ones.
- 2.5: on ext4 a missing file cannot be told from a damaged one: version 4's ext4 reader is kept
  as it is and reports both the same way.
- 2.2: the new main file also defines `kui_sci2_transfer_begin` and `kui_sci2_transfer_end`,
  which the list in 2.2 leaves out.
- 2.13: the commits came in the order 1, 2, 3, 4, the port order, 6 and 7 together (screens and
  the start at once), 5 (card restart), 8, 9.
- 2.10: the rows are called "Start like the disc", "Start: test takeover", "Hand-over",
  "Clearing", "Fault drill", "Pull the card", "Save log". The two switches are two rows. "Pull the
  card" is one row, used twice. The drill reads K-UI five times: once clean, to learn which file
  a sound start loads, then the four planted faults; the fourth puts a name no card has in front
  of the others. The planted fault sits 300 KiB into a session, not in a named byte.
- 2.10: the test takeover file's menu says "Started through takeover, as asked: stopped at this
  menu." Its size is not on the menu; the handed-over log, shown on its log page, has the line
  with the file's bytes.
- 2.12: the loader's checks run against real files in `tests/run_boot5_files.sh` (both programs,
  the test takeover file, version 4's Card tools, and any K-UI named on its command line). The
  card port's faults run in `tests/test_boot5_card.c` (26 cases) and the restart rule in
  `tests/test_boot5_session.c`.

**The independent read of 2.5 and 2.6** (one fresh reader, read-only, before the build). Seven
findings; none was in the hand-over's design.

| # | Finding | What was done |
|---|---|---|
| 1 | `boot_sd.c` is on the load path; ending a session and starting the card again could not be reported through it | built: under `KUI_BOOT5` the session ends cleanly there, and `boot_storage.h` has getters for the last open and end results |
| 2 | the drive rule fails at four places 2.5 does not list (`kui_boot_storage_halted()` sets a mark, the identity check asks the drive) | not built; version 4's rule kept, see above |
| 3 | "other card" cannot come from the end-of-session check | built as a result of the open |
| 4 | read literally, an empty card port would count as a failed read and Auto would stop there | built with the test kept: only a card that answered, or a pinned card, counts |
| 5 | the stop command is sent in `finish_burst()` and `stop_stream()`, not where 2.5 says | wording only; no behaviour change |
| 6 | "256 sectors, the most the driver repeats" does not apply: that repeat is not in the boot programs | the reason is dropped; the size stays |
| 7 | 2.6's two precedents never had a changed cache line to write back; the one that has is `src/loader/native_return_hardware.S`. "A mistake shows at once" is not true of one lost line | the design stands; `tests/test_boot_exec.py` runs the hand-over on a cache model with changed lines over the source, the destination and the return address |

**Not measured, not checked.**

- Nothing has run on a console.
- The serial adapter's restart (KallistiOS's `sd_shutdown`, then `sd_init`) is checked through a
  double only.
- Whether a card that is still sending data accepts the first start command.
- How long the card port takes to give up when a card sits in a serial adapter instead.
- The log hand-over and the rehearsal page's wiring in `main.c` run on the console only; their
  parts (the record's words, the planted faults, the page's buttons) are checked on the PC.
- `tests/test_sci2_boot_link.py ro` (the old read-only variant) failed before this work and still
  does: `sci2_sh4_tx_finish` is linked through `sci2_sh4_close()`. Not touched.


### 2.19 Step 2 as built (27 December 2026)

The record of the build, its checks and the visit 2 ZIP is
[docs/evidence/boot-disc-v5-visit-2](evidence/boot-disc-v5-visit-2/README.md). Everything below is
**(PC)** or **(code)**; nothing of it has run on a console.

**Your answers since step 1 (owner), and how they are built in.**

| Answer | Built in as |
|---|---|
| "Four new pictures" (27 December) | Lighthouse, Coast Road, Red Umbrella, Night Desk in place of version 4's three; each start picks one, all with the same chance |
| "Yeah do that for the boot disc" (26 December) | a stick push moves in one direction only, by K-UI's own rule |

**Where the build differs from the sections above.**

- 2.3: the origin record has version 2, with the words `pack` and `target`. Visit 1's programs have
  version 1 and are not taken for programs that know a folder.
- 2.5: the finer drive rule ("no data command yet: the card is unaffected") is **not** built.
  The fault has never been seen, and the rule would have to reach four more places. Version 4's
  rule stays: the page "Power off".
- 2.9: newer ZIPs carry only the files a round changes, so the pack tool takes several ZIPs, each
  with its SHA-256; a later one goes over an earlier one.
- 2.9: Card tools is taken from the card first and from the disc's folder when the card has none that
  fits. "Check this disc" on a disc without a folder needs the card's.
- 2.9: when a long read fails, the file's own sectors are read by themselves, and only then the second
  copy.
- 2.9: Compare and Check save no report: they promise to write nothing. Put, Repair, Replace and Spoil
  save one. "Save the log" is in the Card tools menu.
- 2.9: every run copies into a work folder that did not exist before (`from-disc`, else `from-disc-2`
  and so on) and takes it back when it ends before the first file moves. One that a power cut left is
  never written to again and never deleted (finding 1 below).
- 2.9: an install is refused on another card than the one compared: the first sector of the card's
  volume, which holds its serial number, must be the same.
- 2.4: "Card tools" takes the card's, else the disc's. When the disc has no folder, the page names the
  card's fault.
- 2.10: one more row, "Folder: test file".

**A limit found here.** On exFAT, a power cut in the last seconds of an install can fall into the
middle of a folder entry that lies across two sectors: 4 of 232 cuts in the test. K-UI is whole
then, but FatFs reads nothing behind that entry, and the second run asks for a check of the card on
a computer. On FAT32 it did not happen.

**The independent read** (one fresh reader, read-only, before the build): eight findings, all fixed.

| # | Finding | Fix |
|---|---|---|
| 1 | a power cut in the middle of a rename can leave a file of `from-disc` and one of K-UI at the same place on the card; a later install wrote over it, and K-UI was damaged (36 cuts on the PC) | a new work folder per run; the test installs again after every such cut |
| 2 | on the serial adapter and IDE, a compare of one card could be carried out on another | the card's first sector is compared |
| 3 | "Card tools" did not fall back to the disc, though the page says so | it does |
| 4 | on an ext4 card each opening of "K-UI on this disc" kept up to 4 MB of memory | freed |
| 5 | after a failed install the page drew a file name out of freed memory | not drawn |
| 6 | B while the card starts gave "the card did not answer" | "Stopped" |
| 7 | after a compare, Try again did not take a new card | it does; after a write the page says why not |
| 8 | Try again after X did not try the spare again | it does |

**Found while building a disc on the PC.** No version 5 disc could be built: the shared check in
`tools/boot_disc.py` looks for the only volume descriptor, and the new programs and K-UI contain the
same bytes. `tools/rebuild_boot_v3.py` now finds the track before the first program copy. A disc
image with the visit's small folder was then built and read back with the console's code. No image was
sent.

**Not measured, not checked.** Nothing of step 2 has run on a console. Not known: how long an install
of a whole K-UI folder takes, how fast a CD-R gives it, the serial adapter and ext4 on a real card. The wiring in
`main.c` (findings 3 to 6 and 8) is not run by a PC test; it was read again after the change.


## Visit 1: what came back, 27 December 2026

Program `dd67953ed0af`, card with K-UI `34d0631a92ed`, console run by the owner on 26 December, 20:22 to 20:26. The saved log
covers the visit's steps 5 to 8:

| Step | What the log shows | |
|---|---|---|
| 5. Fault drill | 4 of 4 "AS EXPECTED": one failed read, two failed reads, one wrong bit, a missing file | passed |
| 6a. Card out, then start | "Not started: card did not start" after five tries; card back in: started in 308 ms and read whole | passed |
| 6b. Card out while reading | the same page; card back in: started in 309 ms and read whole | passed |
| 7. B while the bar fills | "KUI/boot.kui: stopped", back at the menu | passed |
| 8. Check the card, Save log | all K-UI files whole; the log handed over in memory and saved | passed |

- **Speed:** a whole K-UI (4,114,528 bytes) is read and checked in 3.03 to 3.10 s; about 1,480 KiB/s from the card, about 1,300 with the
  checksum.
- The card's first contact after it was pulled worked both times. The rewritten routine stays.
- No serial card and no CF adapter are on this console, as expected.
- **Not in the log, by its nature:** steps 3 and 4, K-UI appearing after the new hand-over and the takeover test. Each ends the
  program that keeps the log. The owner is asked about them.

## Visit 2: what came back, 27 December 2026

Programs `3f17d416677a`, card with K-UI `bb1e4616e537`, console run by the owner on 26 December, 22:36 to 22:43. Two saved logs:

| Step | What the logs show | |
|---|---|---|
| 3. Put K-UI on the card (test folder) | 4 missing; 4 files written, read back and put in place in 23.6 s | passed |
| 4. Spoil, compare, repair, compare | 2 the same, 1 missing, 1 damaged; 2 files repaired in 5.9 s, the old ones kept in `KUITEST/replaced-01`; 4 the same | passed |
| 6. Fault drill | 4 of 4 "AS EXPECTED" | passed |
| 7. Check this disc | three program copies good, 541 to 581 KiB/s; then "CD is not ready", "Not finished: the drive did not get ready." | **failed** |

**Step 7 is a fault of ours, not of the drive or the disc.** [code; the drive's state is inferred] The check readies the drive, reads the three copies, and then
`disc_open()` readies it once more (`src/bootdisc/main.c:255` and `:259`), with no stop in between. The drive then still says that it is playing.
`kui_disc_prepare_launch()` takes that state for ready, but the table-of-contents routine it calls refuses it for a CD (`src/dreamcast/disc.c`, "CD is not ready").
- On the new CD the same would happen: the check would never get to the K-UI folder.
- Every other way to the disc readies it once, after a stop: starting K-UI from the disc and putting it on a card are not touched by this.
- The same would meet "Try again" after a failed read, and a second check without leaving the page.
- **The fix, built as `d13d6d010fee`** ([record](evidence/boot-disc-v5-visit-2b/README.md)): the check readies the drive once, and a drive in use is always
  stopped before it is readied again. It changes both programs, so step 7 and one start run again before a CD is burned.

**Not in the logs, by their nature:** steps 1, 2 and 5 (K-UI appearing from the test file, after "Start like the disc", and after the takeover test).
The owner is asked about them.

**27 December 2026: passed.** With `d13d6d010fee` the disc check ran to its end, "Program copies: all good. K-UI folder: none on this disc.", and
K-UI "booted as it should have" [console: `diagnostics.txt` and the owner's word]. The CD image was built from exactly those programs, with K-UI
`5ea69e1572cb` ([record](evidence/boot-disc-v5-image/README.md)). Next is visit 3 (2.14), with the burned disc.

**The disc itself, 27 December 2026:** burned, and "V5 bootdisc works great!" (the owner) [console]. No log of visit 3 came back yet.
