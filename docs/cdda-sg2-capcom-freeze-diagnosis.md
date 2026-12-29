<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Star Gladiator 2: the stop at the Capcom logo (diagnosis)

20 December 2026 (CST). Host reads only. Nothing was built or delivered,
and nothing here ran on a console. Evidence, scripts and a rerun are in
[evidence/cdda-sg2-capcom-freeze-2026-12-19/](evidence/cdda-sg2-capcom-freeze-2026-12-19/).

Tags: [code] K-UI source; [program] the game's own code, read on the host;
[host] a host computation; [console] the owner's console files and words;
[count] a count from files; [inference]; [not established].

## Summary

- **The health minute is the game's own limit** [program]. The health
  screen ends by itself after 600 + 3000 frames, 60 s at 60 Hz, unless
  Start is pressed after the first 10 s. So record 58 ran at normal speed.
  A2's five minutes was about a fifth of normal speed, if Start was not
  pressed [inference].
- **The screen after the logo** [program]. When the logo ends, the game
  goes to mode 2's sub-screen 3 and loads its files. Both Standard pages
  fit a disc read there, by their stack pointer and last command. The J's
  stop on M also leaves the logo's last frame on screen [inference].
- **The Standard pages are card read errors that the Standard reader does
  not retry** [code]. The reader reads in small steps, one per game exec
  call. The page names the exec call whose step failed, not the file.
- **Reader M would show a page for an image read error in this game**
  [code]. No page came, so M did not detect one.
- **Leading cause.** Not established. Two causes fit:
  - damage in the J's copy that the readers' header check cannot see;
  - a game wait with no time limit that M's drive answers keep open.
  Confidence: weak for each. The trial's run on M makes card damage
  unlikely for the trial; its Standard page is most likely a transient
  card error [inference].
- **Next step.** First a check with no launch: the console's Advanced CRC
  scan of the J's folder (section 6). Then, only if that scan is clean, one
  launch of the J on M with a report save at the frozen logo.
  *Corrected 25 December 2026:* the card scan is no longer the first step.
  The first step is the build of a new reader file, which says where the
  game stands when it freezes ([study](cdda-nine-mb-programs-study.md)).

## 1. What the console shows

- **A2, 19 December** [console]: the J on reader M `914a28b493c2` (CRC
  `53B8770E`), K-UI `cc6766ddcea1`, Virtual VMU Off. About five minutes on
  the health screen. Then the next screen froze. No page and no report.
- **Record 58** [console]: the J on M, K-UI `8132389774cc`, CD music On,
  New (X), Virtual VMU Off. The owner: "Regular Star Gladiator freezes at
  the capcom logo after about a minute of the safety warning (In
  Japanese)." No page and no report.
- **A1** [console]: the trial (CRC `780DCABA`) played on M with music. Its
  report is in slot 001.
- **Records 53 and 55** [console]: Background New with CD music Off
  refused both discs in preparation. The text was not logged.
- **Records 54 and 56** [console]: on the Standard route
  (`retail-physical.kui` `5032d31d211d`, child `F8807CB16561`), both discs
  started and later stopped on IMAGE READ FAILED:
  - J: FN 2, CMD 0x11 (DMA read), REJECT 0, SP `8C00F328`, PR as
    transcribed `8C8D186A`;
  - trial: FN 2, CMD 0x10 (PIO read), REJECT 0, SP `8C00F340`, PR
    `8C8D1A6A`.
- **Not known**: the owner's answers to the four questions in
  [cdda-all-tests-diagnosis.md](cdda-all-tests-diagnosis.md) section 4.1,
  and whether this console ever ran this copy of the J.

## 2. The game's path from the health screen to the screen after the logo

### 2.1 Boot and the health screen

- **Stack base** [program]. Both discs' IP.BIN bootstrap loads r15 from
  `8C00E0F4`, which holds `8C00F400`. The code at `8C804EAC` pushes PR and
  calls the main loop `8C806BC0`. The main loop calls each mode with 40
  more bytes pushed. K-UI's entry restores every word it pushes [code:
  `retail_stage.S`].
- **Boot mode `8C866C00`, state 1** [program]:
  - It loops on the memory-card check (`8C8AD5C6`) until it returns 0 or
    0xFF.
  - It then loops every frame on the soft-reset check (`8C89F720`), the
    per-frame work (`8C866280`) and the health screen (`8C8A2280`), until
    the health screen returns 0xFF.
  - State 7 then starts mode 2.
- **The health screen `8C8A2280`** [program]:
  - State 1 counts 600 frames (`0x258`).
  - State 2 counts 3000 frames (`0xBB8`), or ends at once on Start (mask
    `0x800`) on either of two pads.
  - So it lasts 10 s to 60 s at 60 Hz [host].
- **What this means** [inference]. Record 58's minute is the normal limit,
  so the game ran at normal speed. A2's five minutes is about 12 loop
  passes a second, if Start was not pressed. Both runs stopped at the same
  place after the health screen, so the slow run is not needed for the
  stop.

### 2.2 Mode 2 and the logo

- **Mode 2 `8C860200`, first frame** [program]. It runs the sound set-up
  `8C85D782`, which stops eight ADX handles. It then picks sub-screen 7 if
  byte 12 of `8C5F19E0` is 1, else sub-screen 2, the logo.
  *Corrected 25 December 2026:* the eight handles belong to the sound
  library, not to the logo's tune ([study](cdda-nine-mb-programs-study.md)).
- **Sub-screen table** [program]: 2 → logo (J `8C861A20`, trial
  `8C861940`); 3 → J `8C861D76`, trial `8C861D72`; 5; 7 → J `8C862254`,
  trial `8C862274`; other → J `8C861E60`, trial `8C861E80`.
- **The logo, state 0** [program]. It loads `cap_logo.bin` to `8C020000`
  through the loader (J `8C85E5D8`, trial `8C85E538`). The loader calls,
  in order:
  1. the drive-ready wait `8C806AB0`;
  2. gdFsOpen, the size call and gdFsRead for (size + 2047) / 2048 sectors;
  3. gdFsClose.
  It checks no return value.
- **The logo, state 1** [program]. It calls the overlay at `8C020000` every
  frame. Start leaves through `8C85E040`, `8C8C773A`, `8C862E28` and
  `8C8C65F8`.
  *Corrected 25 December 2026:* that branch needs A+B+X+Y with Start. It is
  the reset, not a skip of the logo
  ([study](cdda-nine-mb-programs-study.md)).
- **The logo, state 2** [program]. Ninja teardown (`8C8D0A10`,
  `8C8D0ABC`), then sub-screen 3: the first screen after the logo.
- **The jingle** [inference]. Sound command 0x100 starts `CAPCOM.ADX`
  (`8C85D3C0` → `8C8C7F64`). No code in 1ST_READ sends 0x100, so the
  overlay sends it through its export table.
- **The overlay's own work** [not established]. `CAP_LOGO.BIN` is not in
  the bundle, so its reads and its end condition were not read.

### 2.3 Disc reads on this path

| File | J (LBA, bytes) | Trial (LBA, bytes) | Source |
|---|---|---|---|
| `CAPLOGO/` (11 files) | 463615 to 463865 | 464128 to 464378 | [count] |
| `CAP_LOGO.BIN` | 496440, 5660 | 496867, 5660 | [count] |
| `CAPCOM.ADX` | 496443, 286938 | 496870, 286938 | [count] |
| `BT_WARN.PVR` | 543841, 1048608 | absent | [count] |
| `1ST_READ.BIN` | 544354 | 544354 | [count] |

- All these files are in the last track (J: LBA 463615 to 549150) [count].
- Which files sub-screen 3 loads was not read [not established].
  *Corrected 25 December 2026:* they are read now: `SYU_01.DAT` to
  `SYU_07.DAT` and one sound bank ([study](cdda-nine-mb-programs-study.md)).

### 2.4 Waits that can hang with no page

- **The drive-ready wait `8C806AB0`** [program]. It has no time limit. It
  repeats while the drive status (gdFs +84, GD function 4) is 0 (busy):
  *Corrected 25 December 2026:* this is not the only one. There are five
  kinds of wait without a limit on this way
  ([study](cdda-nine-mb-programs-study.md)).
  1. request the drive state (+88: a GD request, then exec);
  2. spin while the status handle's state is 4. The spin only reads the
     handle's state field (`8C8C57A4` reads +80). That field changes only
     when the gdFs server runs elsewhere: in the gdFs V-blank callback
     `8C8C40BC`, when the gdFs mode is not 1 [program]. So this spin
     depends on GD calls made from the V-blank interrupt [inference].
  The bytes are the same in both discs [host]. A drive status stuck at
  busy, or a state field that never leaves 4, would hang here for ever
  with the previous frame on screen [inference].
- **gdFsRead** [program]. It retries a refused request up to 20000 times
  with a 50000-loop delay, then waits. The wait calls the gdFs server. It
  gives up with -21 after 1200 V-blank ticks (20 s) with no growth in the
  handle's byte count. The tick is counted by the gdFs V-blank callback
  `8C8C40BC`, which also runs the server when the gdFs mode is not 1.
- **gdFsClose** [program]. A handle still busy (state 2, 3 or 4) goes to
  the stop `8C8C57D2`:
  1. a loop that calls the server directly while the read is pending;
  2. then GD function 8 (abort) with the request id;
  3. then the wait above.
- **The logo loader** [program]. It ignores errors. A failed overlay load
  would still be called at `8C020000` [inference].

### 2.5 Maple and devices on this path

- **Known** [program]. The boot's card check runs before the health
  screen. The soft-reset check reads the pads every frame (A+B+X+Y+Start
  resets during the boot).
- **New from this step**: none. Both stops came after the card check and
  the health screen [console, program]. So the devices are not needed to
  explain the stop [inference].

## 3. The pages' callers

### 3.1 PR: the exec wrapper

- **Trial** [program]. `8C8D1A6A` is the return address in the trial's
  driver+64 function `8C8D1A62`: push PR, call the GD exec wrapper.
- **J** [program]. Its driver+64 is `8C8D1B62`, returning to `8C8D1B6A`.
  The transcribed `8C8D186A` lies inside a function's closing pops, so it
  cannot be a return address. The photo's "B" was very likely read as "8"
  [inference].
- **Meaning** [program]. Every gdFs exec call passes through this one
  function, so PR names no file or screen.

### 3.2 How the Standard reader makes this page

- **One step per exec** [code: `retail_resident.c` `step()`,
  `retail_gd.c` `execute()`]. A read is served in paced steps, one per
  game exec call (GD function 2). The page appears right after the step
  that failed.
- **So the page's SP** [code] is the stack pointer of whichever exec call
  ran the failing step. That can be any gdFs server call while the read is
  pending.
- **CMD and REJECT** [code: `retail_gd.c`]. CMD is the last GD request the
  game made. A request made while another command is owned is refused and
  sets REJECT. REJECT 0 therefore means the read was the last request, and
  nothing was requested after it.
- **No retry** [code]. A card CRC, token or time-out error on one block, a
  stored sector whose sync or mode byte is wrong, or an extent miss ends
  the read with an IO error. The reader checks sync and mode only, not the
  sector's EDC [code: `retail_image.c` `data_header`].

### 3.3 The call paths that fit each page

- **Method** [host]. `sg2_chains.py` walks the code reachable from the main
  loop, counts the bytes pushed at every call, and lists every path to the
  exec wrapper whose SP equals the page's.
- **Page SP to bytes pushed** [host]: J `8C00F328` = 216 bytes below
  `8C00F400`; trial `8C00F340` = 192.
- **Paths that do not fit** [code, program]:
  - paths ending in gdFs +88, +92 or +100: each makes its own GD request
    first, which would change CMD or set REJECT;
  - paths through the stop after its abort: GD function 8 cancels the
    pending read in K-UI, so no step runs there;
  - a PIO request for the J (CMD 0x11) or a DMA request for the trial
    (CMD 0x10);
  - the trial's logo-overlay path: the overlay goes to `8C020000`, so its
    read is a DMA read.
- **J: 24 paths, 7 fit** [host]:
  1. mode 2's first frame: sound set-up stopping an ADX handle, waiting on
     its pending read;
  2. sub-screen 3, the screen after the logo: gdFsClose of a still-busy
     DMA read (`8C861D76` → `8C86D3E0` → `8C85FF98` → `8C8B36C0`);
  3. and 4. sub-screen 7: a DMA read request or its wait (`8C85CF20`);
  5. to 7. three paths from main-loop callees not identified here
     (`8C807120`, `8C8A04E0`, which loads `ed_hya00.pvr`, and `8C8A23E4`).
  The logo's own overlay load fits only at 212 bytes (`8C00F32C`), and
  its close path only after the abort; neither fits [host].
- **Trial: 22 paths, 5 fit** [host]:
  1. sub-screen 3: a PIO read request's first exec (`8C861D72` →
     `8C85FF68` → `8C85CE80`);
  2. sub-screen 7: a PIO read request's first exec;
  3. mode 2's sound set-up waiting on a pending read;
  4. and 5. two paths from main-loop callees not identified here
     (`8C807120`, `8C8A20C4`).
- **Reading** [inference]. Sub-screen 3, the first screen after the logo,
  fits both pages. It is also where the J's run on M stopped, with the
  logo's last frame still shown. The other fitting paths are other screens
  or not identified.
- **Limits** [host]. The walk does not follow the overlay, callbacks or
  interrupt handlers. A listed path exists; a missed one may too. An
  earlier scratch graph took a literal-pool word for a call and listed a
  boot path that does not exist. This walk replaces it.

### 3.4 Which file and LBA

Not established. The page holds no LBA, and sub-screen 3's file list was
not read. Reading it would name the candidate files and their LBAs; that
step was not taken (section 7).

*Corrected 25 December 2026:* the file list is read now: `SYU_01.DAT` to
`SYU_07.DAT` and one sound bank ([study](cdda-nine-mb-programs-study.md)).

## 4. One cause for every route?

### 4.1 Each route

- **Background New, CD music Off (records 53, 55)**: refused in
  preparation. The combined module has 64 map slots. The J needs 67 (66
  tracks plus one split piece), the trial 66 [count; the refusal text was
  not logged, so this is an inference from Plasma Sword's text]. Not a
  game failure.
- **Standard (records 54, 56)**: IMAGE READ FAILED in a read step [code].
  The trial's image read cleanly on M, apart from one sector that failed
  its check once and passed on the second read [console: slot 001]. On M
  the same console and card also had 1615 of 25188 stream blocks rebuilt
  after receive overruns (6.4%) and 15 blocks read again [console]. The
  Standard reader retries none of these [code]. So the trial's page is
  most likely a transient card error [inference, moderate]. For the J,
  transient or stored damage is not established.
- **M (A2, record 58)**: the J stopped after the health screen, at the
  logo, with no page. For this game M shows IMAGE READ FAILED on an image
  read error: it hides that page only inside another title's movie ranges
  [code: `native_readahead_aux.c` `suite_demand`, `toy_movie_iso_stage.inc`].
  So M detected no such error [inference from code].

### 4.2 Weighing the one minute against the five minutes

- Record 58's minute is the normal limit [program]. A2's five minutes was
  a slow run [inference]. Both runs had the same reader bytes and Virtual
  VMU Off [console]. Both stopped at the same place.
- So the slowness and the stop are separate. The stop happens at normal
  speed too [inference]. The cause of A2's slowness is not established.

### 4.3 The candidates, re-ranked for the stop

Section 2.4 of [cdda-all-tests-diagnosis.md](cdda-all-tests-diagnosis.md)
ranked causes of the slow run. For the stop:

1. **The J's copy holds bad data that passes the readers' check.** Weak to
   moderate.
   - Neither reader checks a stored sector's EDC. The Standard reader
     checks sync and mode only [code: `retail_image.c`]. M's EDC check is
     built only in suite mode 52, and M is mode 66 [code: `sci_stream.h`].
     Bad user data with good headers reaches the game unseen. A bad overlay
     or screen file would then crash or hang the game with no page
     [inference].
     *Corrected 25 December 2026:* M's read-ahead does check it, on some
     sectors. Also, a processor error restarts the console here. It does not
     freeze it ([study](cdda-nine-mb-programs-study.md)).
   - It fits the J on both routes only with a second cause for the
     Standard page, unless the damage also breaks a header there
     [inference].
   - The J is the only one of the two with a split track (67 extents)
     [console]. Which track is split, and where, is not established.
   - The scan in section 6 tests this with no launch.
2. **A game wait with no time limit that M's drive answers keep open.**
   Weak.
   - The drive-ready wait `8C806AB0` has no time limit and spins without
     calling the gdFs server [program]. The first load of sub-screen 3 may
     use it [not established].
   - What M returns for GD function 4 and the +88 state request at that
     moment, and how it answers GD calls from the V-blank interrupt, was
     not traced [not established]. The trial passes the same
     wait at its logo on M [console, program], so this needs something
     only the J does there, such as its CD music or a pending read.
3. **Design M's memory edits meet the screen after the logo.** Weak.
   Unchanged from the earlier ranking. The trial has the same kind of
   edits and plays [console, plasma study].
4. **The reader's own work fills each frame.** Weak for the stop: record 58
   ran at normal speed [program, console]. It may still explain A2's
   slowness [not established].
5. **The devices.** Weak for the stop: it comes after the card check and
   the health screen [program, console].

**Confidence:** no single cause is established. Candidate 1 is the
cheapest to test, and it needs no launch.

## 5. Checks of the owner's copy

- **What the host shows** [host]:
  - The rebuilt GDI text's CRC-32 equals the console's GDICRC for both
    discs (`312C7302`, `5E104122`). The method reproduced Looney Tunes'
    original GDI (`D7766DAC`).
  - The J's 66 track lengths all equal TOSEC's row "Star Gladiator 2 -
    Nightmare of Bilstein v1.002 (1999)(Capcom)(JP)[!]" [count].
  - Redump lists only track 66 for each disc. Its tracks are 225 sectors
    longer than the owner's GDI-layout files, so Redump's CRCs do not apply
    [count].
  - The trial has no TOSEC row [count].
  - BOOTCRC equals EXECCRC on the console [console]. So 1ST_READ is intact.
    Nothing else in the track files is checked on the host.
- **On the owner's computer** (no console time). Compute the CRC-32 of each
  of the J's 66 track files and compare with TOSEC's row in
  `data/known-dumps/tosec.db`. The two data tracks matter most:
  - track 3: 62,908,944 bytes, `454d148c`;
  - track 66: 201,178,320 bytes, `f01aec3e`.
  The trial has no known dump to compare.
- **On the console** (no launch). Disc Ripper > Advanced > Advanced CRC
  scan ([advanced-crc-scan.md](advanced-crc-scan.md)) on the J's own folder
  ("/Games/Two more/..."):
  - it checks every data sector's sync, FAD, EDC and P/Q parity;
  - it compares every track's length and CRC-32 with `/KUI/tosec.db`;
  - the J gives FULL TRACK MATCH if every track equals the TOSEC dump;
  - the trial gives STRUCTURAL ONLY, but its data sectors are still
    checked;
  - the report is `/KUI/recovery/scan-NNNN.txt`.
  The scan is in the current K-UI source [code: `src/core/recovery_scan.c`].
  Whether the owner's K-UI shows it was not checked.
- **Ripper "Y Verify"** does not apply. It is on the capture page and
  checks K-UI's own captures, not a copied GDI folder
  ([capture-test.md](capture-test.md)).

## 6. The smallest next step

### Step 1: the J's copy, with no launch

- One Advanced CRC scan of the J's folder. The trial's folder can be
  scanned too, for its data sectors only.
- Bring back `/KUI/recovery/scan-NNNN.txt`.
- **What it says:**
  - **Clean with FULL TRACK MATCH**: the copy is good. Candidate 1 is out.
    Go to step 2.
  - **Issues in a data sector or a data track's CRC**: the copy is bad.
    Re-copy that track from the owner's source and scan again. No K-UI
    change. Until a clean copy runs, the copy explains the page and the
    stop as well as anything else.
  - **Data sectors clean, but only audio tracks differ from TOSEC**: the
    data is intact. The GDI may simply have been made from another dump
    [inference]. Treat it as clean for this question and go to step 2.

### Step 2: one launch, only if step 1 is clean

- **Settings**: Star Gladiator 2 (J) `T1204M`, 1ST_READ CRC-32
  `3235BBF6`. CD music On, Background loading New (X), Virtual VMU Off,
  cold boot from K-UI. The owner confirms the K-UI build on the Diagnostics
  line first, as usual.
- **During the run:**
  - one bare controller in port A;
  - press Start once the health screen allows it (after about 10 s), to
    see whether it leaves at once;
  - at the logo, note whether the Capcom jingle plays and whether Start
    leaves the logo;
  - if it stops, hold the report save (both triggers and A+B+X+Y, no
    Start) for up to one minute, until the pages say REPORT SAVED TO SD.
- **Bring back**: `launch-timing.txt` first; `KUI/SURVEY/STREAM.TXT` if a
  report was saved; `diagnostics.txt` only if K-UI refused the launch.
- **What it says:**
  - **Start leaves the health screen at once, and the logo stops the
    same way**: the stop does not depend on speed or the health timer
    [inference].
  - **Start leaves a stuck logo**: the main loop still runs. The logo was
    waiting for its overlay or the jingle [inference].
  - **Start does nothing at the logo**: the main loop is held in a wait, a
    read or a crash [inference].
  - **A report is saved**: its read and GD counters show whether the game
    waits on the reader [inference]. A diagnosis of that report would
    follow.
  - **No report can be saved**: the reader's own heartbeat is stopped too,
    which points to a crash rather than a wait [inference].
    *Corrected 25 December 2026:* a processor error restarts the console
    here, so a freeze with no report does not point to one
    ([study](cdda-nine-mb-programs-study.md)).
- **Controls**: none. Nothing is built or changed, and no other game is
  affected.
- **Not proposed**: a second Standard launch of the J. It would show
  whether the page repeats with the same SP and CMD (stored data) or moves
  (transient). Ask the owner first if step 1 is clean and step 2 does not
  settle it.

### Fix options, only if a cause is confirmed

- **A bad copy**: re-copy the track. No K-UI work.
- **Transient card errors on the Standard route**: a bounded retry in the
  Standard reader's image read. That is a reader change for every
  Standard-route game: its own spec, a rebuilt cohort and console checks.
  Rough cost: one spec, one build round and two control launches. Not
  needed for M.
- **M's drive answers leave the game's wait open**: a fix in M's drive
  state. It needs a trace of M's answers first (section 7).

## 7. Not measured

Each was left out to keep to this step's questions.

- **What M returns for GD function 4 and the +88 state request** while CD
  music plays or a read is pending, and how it answers the gdFs server's
  calls from the V-blank interrupt. This would show whether `8C806AB0` can
  spin for ever on M.
- **Sub-screen 3's file list and whether its loads use `8C806AB0`.** This
  would name the files and LBAs behind both pages.
- **Which J track is in two pieces, and where the break falls.** This would
  show whether the files after the logo straddle it.
- **The overlay `CAP_LOGO.BIN`**: its reads and its end condition. It is
  not in the bundle.
- **The callees `8C807120`, `8C8A23E4` and `8C8A20C4`**, which hold fitting
  paths.
- **Whether the owner's K-UI build shows the Advanced CRC scan.**

## 8. Model and effort for the next steps

- **Step 1, recording the scan's result**: medium effort. The scan's report
  names any bad track.
- **Step 2, reading its files**: high effort if a report is saved (the page
  names counters, which then need tracing). Max only if it stops with no
  page and no report again.
- **Strongest model**: not needed for any step here. Using it would need
  the owner's go-ahead first.
- **Ultracode**: off.

## 9. Files

- This page.
- [evidence/cdda-sg2-capcom-freeze-2026-12-19/](evidence/cdda-sg2-capcom-freeze-2026-12-19/):
  `sg2_program.py`, `sg2_chains.py`, `sg2_known_dumps.py`, `sg2common.py`,
  `rerun.sh`, `README.md`, `outputs/` and `SHA256SUMS`.
