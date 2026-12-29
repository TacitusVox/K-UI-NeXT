<!-- SPDX-License-Identifier: GPL-3.0-only -->
# The independent reads before the build, 25 December 2026

Seven readers, one for each group. None of them had built what they read. Each read the source, ran the tests on the
owner's programs, read in place, and put deliberate mistakes into the source to see whether a test finds them. All on
the computer; nothing here has run on a console. All seven say: ready, with notes. No reader file had to change. What
they asked for went into one round of repairs in K-UI and its tests (see the [record](../../../cdda-fixes-delivery.md)).

The odds are estimates. "First suspect" is what to look at first if the disc fails.

| Group | Deliberate mistakes | Not found by a test | Reader file rebuilt to the same bytes |
|---|---:|---:|---|
| File rows: Speed Devils, Jet Coaster Dream 2, Freestyle Scooter | 32 | 2 | yes |
| File rows: Stunt GP, Incoming, Expendable; K-UI: L.O.L. | 33 | 6 | yes |
| File sm: the games that load into sound memory | 25 | 4 | yes |
| File m: Star Gladiator 2 and Plasma Sword | 41 | 12 | yes |
| Files w and t: Marionette Handler, Seventh Cross Evolution, Shutokou Battle trial | 59 | 8 | yes |
| Files r and vr: Rogue Spear, V-Rally | 66 | 3 | yes |
| K-UI only: 4 Wheel Thunder, Speed Devils Online | 75 | 15 | no reader file |
| Together | 331 | 50 | |

## File rows: Speed Devils, Jet Coaster Dream 2, Freestyle Scooter

| Disc | Starts | With music | Verdict | First suspect if it fails |
|---|---:|---:|---|---|
| Jet Coaster Dream 2 (Japan, T41201M, CRC-32 9CAE595A) | 0.92 | 0.85 | Ready. The one changed number only makes the first memory block smaller. The game's own count of 60,000 stays as it was. K-UI answers READY on a first and a repeat launch (host check). | The cause of the black picture was read from the program and never seen on a console. If it stays black with the line MEMORY FIT: T41201M, that reading is not complete. |
| Freestyle Scooter (Europe, T40214D 50, CRC-32 E3BBD1F1) | 0.75 | 0.7 | Ready. Both changed places are the two writes into the reader's memory. The launch record covers all 849,824 bytes, so the list is applied. READY on a first and a repeat launch (host check). | Something new after the start. This game has never been seen running from K-UI. Second suspect: a level that needs the 2.3% of memory the reader takes; that would show no message. |
| Speed Devils (US, T17702N, CRC-32 5CC79176) | 0.95 | 0.8 | Ready, and the one to run first. All 20 changed half-words sit where the page says. The CRC-32 afterwards is 0537D641, as on the page. | No music: the serial route repair did not act. STREAM.TXT says so. For pictures: the menus have about 60 KB of memory left in the model. |
| Speed Devils (Europe, T17702D 50, CRC-32 18EB83DA) | 0.93 | 0.75 | Ready, but run it only after the US disc plays. 20 half-words, plus one for 60 Hz on a TV cable. The game's timing follows the real picture mode, so 60 Hz does not change its speed. | The same as the US disc. Then the picture's position on a TV cable, if the 60 Hz change does not act. |
| Speed Devils (Japan, T17702M, CRC-32 6D8D7037) | 0.93 | 0.75 | Ready, but run it only after the US disc plays. All 20 half-words match. The CRC-32 afterwards is 3E5490C7, as on the page. | The same as the US disc. |

**Findings**

- **should fix**, src/apps/games_retail.c, texts cdda_trial_file and cdda_trial_refused (lines 1412-1416). When the reader file is missing or wrong, the text says to copy 'its file to KUI/apps/games, or set CD music Off'. It does not name the file. The second way out is wrong for Freestyle Scooter, which does not start with CD music Off either. Effect: Nothing breaks and the launch is refused as it should be. But the owner is not told that the file is retail-native-cdda-rows.kui, and may spend a Freestyle launch with CD music Off. Advice: Before the K-UI build, name the reader's path in the text. If the text stays as it is, put the file name and 'CD music Off does not help Freestyle' in the README and the test list.
- **note**, tests/test_games_native_rows_route.py and Makefile line 198. The Makefile runs this test without the reader file. In that form a wrong payload size (376892 for 376828) and a wrong build label in trial_rows both pass. With --module and the packed file, the wrong size is found. Effect: A later slip in these pins would show only as a refusal on the console. Today's pins are right: with --module the test passes and matches all five programs. Advice: Run the test with --module and the exact file from the ZIP as a step of packing.
- **note**, src/apps/problem_report.c, module_headers(). The list of reader files in the problem report has the everyday reader but not retail-native-cdda-rows.kui. Effect: A problem report cannot show whether the rows file is on the card, or which one. The code change predates this branch. Advice: Rely on launch-timing.txt for these discs. Add the file to the list when K-UI is next changed for the report.
- **note**, docs/evidence/cdda-rows-build/build.sh and its README. The script has no execute bit. The README's line 'build.sh rows EMPTY_DIR' ends in 'Permission denied'. Effect: Only someone who repeats the build is stopped. With bash in front it gives the same bytes. Advice: Write 'bash build.sh rows EMPTY_DIR' in the README.
- **note**, docs/evidence/cdda-rows-build/recipes/rows. The recipe does not turn on TOY_GD_STOP_PAGE. The Freestyle page (6.6) says it is worth turning on in a reader shared by several first launches. Effect: If a disc call stops one of these games, the page may not name the call, and a second build could be needed. Advice: No change needed now. It changes the part that stays beside the game, so it would need its own checks. Keep it as the next step if a stop page comes.
- **note**, The shared list of nine discs. Checked: each row is chosen by product, version, area, size and CRC-32 together. No row fits two programs, and the order does not matter. The route test refuses two routes for one disc. The start-up part ends at 8CED8408, below its limit of 8CFE0000. Effect: None. The discs do not disturb each other. Advice: None.
- **note**, src/loader/native_game_vga_stage.inc. Only the memory rows use the program's own full size. The low-area list and the 60 Hz list still use the size from the launch record. If a record left out the end of a program, those two would show their line and change nothing. Effect: None for these discs: the pages say the records of Freestyle and Speed Devils cover the whole program, and the launch check shows no shortened size for them. Advice: Remember this when a new disc is added to either of those two lists.

**Mistakes that no test found**

- A wrong payload size for the reader file in trial_rows (376892 instead of 376828), when the route test runs without --module, as the Makefile does. With --module it is caught.
- A wrong build label for the reader file in trial_rows (4f931ddd3516 instead of 4f931ddd3515), when the route test runs without --module. I did not try this one with --module.

**Not checked**

- Nothing here ran on a console.
- The rebuild of the accepted readers, the launch check over all 426 programs and the VGA run on the merged tree. Others do these.
- The start-up models and the memory model of the three pages. I read their results and did not run them again.
- The stage proof and the launch check on the real programs. I read the result files.
- I did not build the everyday reader. I compared the parts in the packed files: five of the parts that stay beside the game are the same bytes as in 1897440c59f4 except for the build label. The sixth, worker.bin (5,316 bytes), is not in either file as it is, so there I rely on the evidence's own comparison.
- Other builds: no K-UI exists yet for this branch, so no K-UI was checked with the packed file.
- The rows of the other four discs' programs: Stunt GP, Incoming (Europe and US) and Expendable (Japan). The second reader takes them.

## File rows: Stunt GP, Incoming, Expendable; K-UI: L.O.L.

| Disc | Starts | With music | Verdict | First suspect if it fails |
|---|---:|---:|---|---|
| Stunt GP (Europe), T22904D 50 V1.001, 350C57B6 | 0.7 | 0.6 | Ready. Identity, all 7 changed halfwords and every word of the launch record are right, read from the program with my own code. Each changed word has only the users the page names. | The start itself: this game has never run beside a reader. The moved controller send buffer at 8C23F400 comes first (no controller, or a page with code 5). After that, a silent restart when a file is too large for memory. |
| Incoming (US), T12503N V1.000, 2BDD1F10 | 0.7 | 0.6 | Ready. The record equals what the program does: pool 8CAFC640 + 5,257,664 bytes, start-up call 8C050328. The last six bytes belong to a routine that nothing in the file names or calls. | Room while the language's sound bank loads. English leaves about 262,000 bytes. German and Italian do not fit. |
| Incoming (Europe), T40701D-50 V1.002, 03BAB3EF | 0.7 | 0.6 | Ready. The same as the US disc, with its own addresses: pool 8CAFB120 + 5,263,072 bytes. | The same as the US disc. Launch it only after the US disc plays. |
| Expendable (Japan), T15003M V1.001, D1F8F4F2 | 0.8 | 0.7 | Ready. Each of the two size words (9,000,000 to 8,672,320) has one user. The built reader applies the row with the full file size, so the trap the page describes is closed. | A level that needs more than the smaller block or the free memory around it: a black or broken picture after the start. |
| L.O.L. (Japan), T2106M V1.001, B71E6D11 | 0.7 | 0.5 | Ready. Only K-UI changes; the disc stays on the everyday reader 1897440c59f4. The record is right: pool 8C54F580 + 2,296,448 bytes, ending at 8C780000. | The map code it loads from the disc, which nobody has read. It may ask for more of the 2.0 MB pool, or play a streamed sound on the music's two channels. |

**Findings**

- **should fix**, src/apps/games_native_large_rows.inc, tests/test_games_native_large_rows.py, tools/native_large_rows.sh. A wrong address in a launch record is not noticed by the committed test when the record's own checksums are made to match. I did this for Stunt GP and Incoming (Europe), and the test passed even with the real programs. Only the table tool found it. That tool needs K-UI's make log and the owner's programs. Effect: The table on this branch is right: the tool makes it again byte for byte. But another branch adds a record for Plasma Sword (Europe) to the same table. A slip in that merge could reach the console, where the reader would hook a wrong address. Advice: After the merge, run tools/native_large_rows.sh --check with the make log of the K-UI that will be delivered. It takes about 10 seconds. Keep the output as evidence.
- **should fix**, Makefile, target test-native-viva-stack. No make target runs tests/test_games_native_large_rows.py. That was already so before this branch. It is the only regular test of who may take a launch record. It found 15 of the 18 mistakes in K-UI's look-up and in the records that I ran it on. Effect: A later change could open a record to the wrong reader, or drop the SHA-256 check, and the make tests would still pass. Advice: Add one line that runs it without programs. It takes about 46 seconds.
- **should fix**, Makefile.dc, GUI_LARGE_FIT (default 1). No regular test notices a K-UI built with GUI_LARGE_FIT=0. The table tool stops at once with that K-UI's make log: Incoming gives POOL_OVERLAP. Effect: Both Incoming discs would be refused with 'K-UI could not check this game's whole program for CD music', and a launch would be wasted. Advice: Run docs/evidence/cdda-rows-build/launch_check.sh with the merged K-UI's make log before packing the ZIP.
- **note**, src/apps/games_retail.c lines 1413-1416, cdda_trial_file and cdda_trial_refused. The texts for a missing or wrong reader file say 'Copy its file to KUI/apps/games' but do not name the file. They are older texts. Now nine discs share one file, and the ZIP will hold several such files. Effect: The owner cannot tell from the screen which file is missing. Advice: Name retail-native-cdda-rows.kui with its discs in the README and the test list. Later the text could show the name; K-UI has it at hand.
- **note**, docs/cdda-stunt-gp-study.md 6.1, docs/cdda-large-programs-study.md 6.1. The pages still name retail-native-cdda-gp.kui and retail-native-cdda-lp.kui. The built file is retail-native-cdda-rows.kui, as the main session decided. The code, the route and the evidence all use the right name. Effect: Someone who reads the page beside the ZIP may look for a file that does not exist. Advice: One line on each page when the build is recorded.
- **note**, src/apps/games_native_cache.inc, native_cache_scan_large and native_cache_large_admit. Three checks can be removed without any test noticing: the CRC-32 comparison for programs read in pieces, the record's own digest at launch, and the refusal of a pool that meets the reader's start-up memory. Effect: None today. The SHA-256 comparison still guards the first. The table test checks the other two for each of the seven rows directly. Advice: Nothing before the launch.

**Mistakes that no test found**

- Programs read in pieces: CRC-32 not compared. Nothing notices; the SHA-256 comparison still protects.
- The record's own digest not checked at launch. Nothing notices; the table test checks it for each row.
- The refusal of a pool that meets the reader's start-up memory removed from the record path. Nothing notices; no row has such a pool.
- Stunt GP's record with a wrong lock address and new checksums. The committed test misses it, with and without the real program; tools/native_large_rows.sh --check finds it.
- Incoming (Europe)'s record with a wrong lock address and new checksums. The same.
- K-UI built with GUI_LARGE_FIT=0. No regular test finds it; the table tool does, with that K-UI's make log.

**Not checked**

- Nothing ran on a console. The linked start-up part was read and tested on the host but did not run.
- I read, but did not run again, the builder's launch check, the trial of the launcher on a card image, and the stage proofs.
- The memory use in play (levels, catalogue, sound banks) is taken from the pages. I checked only the pool sizes and the changed words.
- L.O.L.'s map code and the discs' other files are not on hand.
- The map slots depend on how the files lie on the owner's card.
- I built no reader or K-UI with a deliberate mistake in the assembler part. The tests on my own build confirm that its words and rows are right.
- The rebuild of the accepted readers, the 426-program run, the VGA run and the merged K-UI belong to others. The other five discs in this file belong to the second reader.

## File sm: the games that load into sound memory

| Disc | Starts | With music | Verdict | First suspect if it fails |
|---|---:|---:|---|---|
| Hydro Thunder (Europe), T-9702D-50 V1.009, 571 | 0.65 | 0.6 | Ready. Run it first and alone. READY with record e5b57fb8. All 32 changed halfwords agree with the program and do what the page says. | A disc read of another kind into sound memory. The page would show WHICH B, with DEST and COUNT. |
| Centipede (US), T40602N V1.004, 131 | 0.55 | 0.5 | Ready. READY with record b7593320. The 40 halfwords are applied with the row's own size, because K-UI names 3,201,376 of 3,332,420 bytes. | Memory: the reader's lease of 290,816 bytes comes out of the game's pool. That would be a hang with no page. |
| Hydro Thunder (US), T-9702N V1.002, 573 | 0.5 | 0.45 | Ready. READY with record 98c55141. The start-up pool row agrees with the program. The start-up part accepts the record without the K-UI switch (the builder's replay, which I read but did not rerun). | Its own memory copy writes every sector to sound memory without waiting for the sound bus. Look for wrong or missing game sounds. |
| Roadsters (US), T22901N V1.007, 1019 | 0.35 | 0.3 | Ready. READY with record 4a8c7aa6. The 34 halfwords agree. The second pool start is covered by its existing row. | The earlier reboot is not explained. The new page only catches the game's own way out, not a processor fault with exceptions blocked. |
| Roadsters (Europe), T22901D 50 V1.010, 1018 | 0.35 | 0.3 | Ready. READY with record 8aed6e06. The 34 halfwords are those of the US version, apart from addresses. | The same unexplained reboot as in the US version. |

**Findings**

- **note**, include/kui/game_memory_fit_catalog.inc, Hydro Thunder (US) rows. The new code uses the game's ordinary memory copy for every sector that goes to sound memory. That copy runs with interrupts open and does not wait for the sound bus. The untouched routine did this only for the last piece of a bank. The other four discs use the library's own sound-memory write, which waits. Effect: Not a proven fault. The game's sounds could arrive damaged, or the console could stall for a moment beside the CD music. Advice: None before the launch. If its sounds are wrong while the European disc is right, look here first.
- **note**, src/apps/games_retail.c, cdda_trial_file, cdda_trial_refused and the checksum text. The three refusal texts say 'set CD music Off'. For these discs that is no way out: with CD music Off they still stop at the read into sound memory. The missing-file and wrong-file texts also do not name retail-native-cdda-sm.kui. Effect: An owner without the file, or with the wrong one, could spend a launch with CD music Off for nothing. Advice: Name the file in the README and say that CD music Off does not help these discs. The texts are shared with older readers and may stay.
- **note**, src/core/vmu_native_layout.c and vmu_native_heap.c, KUI_NATIVE_HYDRO_US. Hydro Thunder (US) is now also READY with the everyday CD music reader file. Before, K-UI refused it. This is in the builder's launch-check.txt; I did not rerun that part. Effect: With CD music On its own route always takes the new file, so this is harmless there. On a route without this reader the game may now start and stop later, instead of being refused at once. Advice: None. Say in the README that this disc needs CD music On.
- **note**, src/loader/retail_resident.S, TOY_EXIT_PAGE. A+B+X+Y+Start, or any other quit to the console's menu, now ends on the 0x100 page and stays there. The page shows the game's own caller. I checked the five GAME PR values for A+B+X+Y+Start against the programs, and they are right. Effect: The owner must switch the console off after such a page. K-UI does not come back by itself. Advice: Say so in the README and the test list.
- **note**, docs/evidence/cdda-sound-memory-games-study/exit_page.py. On a reader built without TOY_EXIT_PAGE the script prints 'a restart, no page' but ends with success. Effect: A check that reads only the exit status would miss a lost exit page. The delivered file is right: I read its linked code and ran the script on it. Advice: Later: make the script fail when it sees the restart. It is not needed for this launch.
- **note**, src/core/vmu_native_layout.c, pd109_from_bound. The second look for the controller call has no test of its own. A change of its 'exactly one call' limit passes the tests I ran. Effect: No effect on the five discs: the code as written demands exactly one call. Only a later edit could slip through. Advice: Rely on the run over all 426 programs on the merged tree, or add a small test later.
- **note**, Reader room, worker. By the builder's figures 1,024 bytes are left below the worker's stack, against 2,112 in kit I. The worker file is 55,328 bytes, below the page's limit of 56,032. Effect: Within the limit the page sets. The next addition to this reader has little room. Advice: None now.

**Mistakes that no test found**

- The second controller look allows two calls instead of one (src/core/vmu_native_layout.c). The layout test, the witness test and the launch check of Hydro Thunder (US) all pass.
- GUI_HYDRO_US set to 0 in Makefile.dc. The witness test passes. The launch check notices: Hydro Thunder (US) is UNSUPPORTED.
- The K-UI switch given to vmu_native_layout.o only, not to vmu_native_heap.o. The witness test passes. The launch check notices: UNSUPPORTED.
- The exit page's jump put back to the silent restart (TOY_EXIT_PAGE lost). No source test notices. exit_page.py prints the restart but ends with success. Only the route test with --module fails, because the file's checksum changes.

**Not checked**

- Nothing ran on a console. The odds are estimates.
- The later US pressing of Hydro Thunder (V1.020): its disc is not on hand. Its rows use the European program's values.
- The run over all 426 programs, the VGA run and the rebuild of all accepted readers. I rebuilt only the everyday CD music reader 1897440c59f4 and kit I's e2ee7a3bd001; both keep their bytes.
- The full exit-rules script. I ran only the start-up row test and the layout test in its state hydro.
- The builder's replay for Hydro Thunder (US) and the everyday reader's before-and-after launch check: I read their results, I did not rerun them.
- The timing of the sound bus while the reader plays music.
- The cause of Roadsters' earlier reboot.
- The target of one function pointer in the sound library's write routine; the game sets it at run time.
- Roadsters (Europe): I compared its new code with the US version by halfwords and references, not by a full reading.

## File m: Star Gladiator 2 and Plasma Sword

| Disc | Starts | With music | Verdict | First suspect if it fails |
|---|---:|---:|---|---|
| Star Gladiator 2, trial (Japan), 6107181 V1.000, CRC-32 780DCABA | 0.93 | 0.88 | What it relied on in its own program is the same: the six halfwords, the launch record 5e42e69a, the pool at 8C922B60 and the published extension bits 4. The fifth start row does not match it, so the second-start code stays idle. What changed is the reader under it. Compared with the old file m (914a28b493c2) it now has the new card driver, runs and their fixes, a map of 224 places instead of 160, and the report lines. None of these has run with this disc on a console. If it fails now, suspect the new base first. | The new base (card driver and runs) with this game |
| Star Gladiator 2 (Japan), T1204M V1.002, CRC-32 3235BBF6 | 0.9 | 0.25 | All values are right on the program. Nothing in this branch repairs the stop after the Capcom logo, and its cause is still not known. The launch is for the saved report. The report lines gave the right place in the linked code on this program, and they fit in the report. | The same stop after the logo: a damaged copy, or a wait with no time limit |
| Plasma Sword (US), T1207N V1.001, CRC-32 0B9BD71C | 0.85 | 0.5 | All values are right on the program. As it lies on the owner's card it needs at least 263 of 224 map places, so K-UI refuses it until track 3 is copied again. It fits with track 3 in 93 pieces or fewer. It then takes the same way past the logo as Star Gladiator 2. | Track 3 still in more than 93 pieces, then the wait after the logo |
| Plasma Sword (Europe), T7005D  50 V1.001, CRC-32 F28415D1 | 0.7 | 0.4 | All values are right on the program, both blanks in the product included. The fifth start row matches the program: slot 8C8636B8, load 8C86361C, return 8C86362C, register 2. The game's own memory shut-down (8C8C6F3A) is empty, so the reader's memory stays in place until the second start. The linked code passes four starts in a row. This pair of mechanisms has never run on a console. | The second start of memory, controller and sound after the 50/60 Hz screen |

**Findings**

- **should fix**, tests/test_native_track_capacity.py and .c (commit 2cea429f); docs/evidence/cdda-nine-mb-build/results/kui-tests.txt. No test in the tree reaches the new text that names the file to copy again. The five sizes used (37 tracks with 49, 25 or 26 pieces, 99 tracks with 59 or 60) reach the new check only where 2 x tracks is more than the map. I changed the words of the text and the test still passed. I also changed the call that the US disc takes (data files fit, music files do not) to count data pieces only. The capacity test and the 144 route cases still passed. kui-tests.txt says the test names track 3 where a copy can help. That is not so. Effect: The code is right today: I read it, and the builder's map-slots.txt shows the right text for 132 pieces. But a slip in the merge could give the owner a wrong count or a wrong instruction for Plasma Sword (US), and no test would notice. Advice: Add 37 tracks with 90 pieces to the list. On the 160-place map the data files then need 129 and all files 163, so the text is checked. Add one route case where the data files fit and the music files do not. Correct the line in kui-tests.txt.
- **should fix**, src/apps/games_retail.c, background_map_refusal; tests/test_games_native_cdda_route.py, R5. A disc with more than 80 tracks on the everyday reader (160 places), whose data files alone do not fit, now gets "Use a reader with more map slots." Before, it got "A fresh copy may reduce fragmentation." The commit message says such a disc keeps the text it had. That is true only when its data files do fit. Effect: The old advice was wrong for CD music, but the new one is something the owner cannot do: K-UI chooses the reader. No launch is lost, and none of these four discs gets it. Advice: For the CD music reader, end this case with the text that already exists: "Set CD music Off and Background loading Off". Change R5 with it.
- **note**, tests/test_toy_freeze_rows.py (commit b712777e). Five mistakes in the report lines pass the test: the first place never taken, the first place taken again at every hold, CNT and RES swapped, N and LBA swapped, and the search not ending at the end of the stack. The test calls the function itself and does not run the button handling. It fills the disc words with one value, so their order is not seen. Effect: The source is right: line A is taken when the buttons are first held, line B when the report is written. Only a later change could break it unseen. Advice: Give the disc words different values, and run toy_suite_finish_gesture once in the linked code. This can wait.
- **note**, src/apps/games_cdda_trials.inc, the row for Plasma Sword (Europe). The tree's tests do not notice a wrong product (one blank instead of two), version or area in this row. The size, CRC-32 and SHA-256 are checked. Only the evidence script trial_row.c reads the disc's own boot sector. Effect: The row is right: the boot sector says T7005D  50, V1.001, area E. A slip in the merge would send the disc to the wrong reader or to none. Advice: Run docs/evidence/cdda-nine-mb-build/checks.sh once on the merged tree and compare trial-rows.txt.
- **note**, docs/cdda-nine-mb-programs-study.md section 6 and the build README. The builder's deviation is right: the four lines take at most 293 bytes, not 281. I placed lines of that size into 21 saved reports of the newest base. All four fit every time. In one report of a game with its own extra rows, the last three old rows then dropped out. The other reports kept every row. The report tool reads such a report without an error and prints the new lines as they stand. Effect: None for these four discs is expected. Advice: None needed.
- **note**, src/apps/games_retail.c, the two texts for a disc's own reader file. With the old file m on the card, K-UI says that this game's own CD music reader does not match and to recopy its file to KUI/apps/games. It does not name retail-native-cdda-m.kui. The text is older than this branch. Effect: The owner may not know which file is meant, now that several discs have a reader of their own. Advice: Name the file in the test list and the package README. Send the new K-UI and the new file m together.

**Mistakes that no test found**

- The words of the new text that names the file to copy again, changed
- The call for a disc whose data files fit and whose music files do not (the US disc's way), counting data pieces only
- The Europe row's product with one blank (tree tests; the evidence script trial_row.c reads it)
- The Europe row's version changed
- The Europe row's area changed
- The report's first place never taken
- The report's first place taken again at every hold
- CNT and RES swapped in the Q line
- N and LBA swapped in lines A and B
- The search for the game's place not ending at the end of the stack
- The lower limit for S addresses removed (harmless: it only reads low memory)
- Standalone New counting every file: not settled. The capacity and route tests did not notice, and tests/test_games_retail.py stopped on a missing file in my run

**Not checked**

- Nothing ran on a console.
- The other accepted readers and the everyday reader were not rebuilt by me. The builder says the everyday reader comes out the same with the new switches off.
- The 426-program run, the VGA run and the Windows CE recipes: done by others on the merged tree.
- The builder's launch-path run, launch answers at both memory limits and 224-place map run were read, not run again.
- What CAP_LOGO.BIN does, and why Star Gladiator 2 stops after the logo: the file is not on hand.
- Whether the game writes into the reader's memory through old pointers between the two starts of Plasma Sword (Europe).
- The controller and sound path across that second start: the test has no interrupts, controller or drive.
- Leaving the game to the console's menu beside this reader.
- How many pieces Plasma Sword (Europe) is in on the owner's card.
- The US cases of tests/test_native_heap_restart.py: that program is not on hand.

## Files w and t: Marionette Handler, Seventh Cross Evolution, Shutokou Battle trial

| Disc | Starts | With music | Verdict | First suspect if it fails |
|---|---:|---:|---|---|
| Marionette Handler (Japan), T2201M V1.002, CRC-32 2A88BA17, reader w f82e93563063, rule D17 | 0.8 | 0.6 | Ready. The row's five callers, both slot words and the program identity are right. The launch record 09e40bd9bdfdb63a replays with the reader's own switches, and the second-start row binds on the real program at slot 8C018D18. | The replay of the DIRECT32 pool start. It runs at the first screen change and has never run on a console. A stop there shows error 31 to 36. |
| Seventh Cross Evolution (US), T41301N V1.000, CRC-32 84379C0C, reader w f82e93563063, rule D18 | 0.75 | 0.35 | Ready. The memory row changes one halfword at offset 0x114886 from A000 to 0000, which is what the controller driver's lock pointer needs. The record 1d99ab5846065f86 replays with the reader's own switches. | The memory row not acting: a page with AT 8C14D75C and VALUE AC14D760. Little CD music is expected in ordinary play, so no music is not a failure by itself. |
| Shutokou Battle trial (Japan), 6107134 V1.002, CRC-32 8001924A, reader t 2d1c156bc592 | 0.75 | 0.55 | Ready. The second start-up copy's slot 8C010418, load, return 8C01038C and delay instruction are right. The record ff52c72de4577640 replays, and the guard refuses a reader file without the row. | The same DIRECT32 replay, at the change from the first part to the second. After that, the sound driver. |

**Findings**

- **note**, src/loader/native_heap_restart_worker.inc, the DIRECT32 replay (readers w and t). This piece of the reader has never run on a console. Marionette Handler and the trial both depend on it. Effect: If it is wrong, both discs stop at their second pool start with error 31 to 36. My host replay on the real programs passes, but that is not a console result. Advice: Nothing before the launch. If the ZIP is run in order, Marionette Handler or the trial answers it for both.
- **note**, src/loader/native_heap_restart_worker.inc, step 2. Five returns are now accepted, but a stop page still gives only the first one as EXPECT. Effect: A page with error 31 and AT at the return address shows a sixth caller in VALUE. EXPECT 8C0154DC does not mean that only that caller is allowed. Advice: Say so when a page is read. No code change.
- **note**, Makefile.dc line 640, early-rows line of the K-UI build stamp. No test notices if a change of GUI_EARLY_ROWS stops forcing the K-UI objects to rebuild. The line itself is right today. Effect: None for a K-UI built from a clean checkout, which is the rule for deliveries. Advice: Optional: pin the line in tests/test_games_native_witness.py.
- **note**, src/core/vmu_native_layout.c, rule D17. No test notices if two guards go: the rule runs only when no other layout was found, and its row refuses when a wrapper was already found. Both guards are right today. Effect: None. The rule is tied to one whole-file SHA-256, and for that program both guards change nothing. Advice: None needed.
- **note**, src/loader/native_heap_restart_stage.inc, native_routine_ok. The check that a caller goes through R2 or R3 has no test of its own. Taking it out changes no result. Effect: None. The callers are pinned by address and each JSR must use the register its load names. Advice: None needed.
- **note**, Makefile.vmu-native-toy-suite, TOY_SEVENTH_CROSS_FIT, TOY_TWIN_START and TOY_HEAP_CALLERS. The refusals for TOY_SEVENTH_CROSS_FIT without TOY_MEMORY_FIT and TOY_TWIN_START without TOY_HEAP_DIRECT have no test. The TOY_HEAP_CALLERS=1 line in the build record has none either. A Seventh Cross switch that does not reach the start-up part is seen only by tests/test_stage_memory_fit.py on a new build. Effect: None for the two delivered files: both rebuild to the same bytes. It could matter for a later combined file. Advice: Run tests/test_stage_memory_fit.py --seventh-cross on any later file that carries the row.

**Mistakes that no test found**

- Reader start-up part: a caller through a register other than R2 or R3 allowed (no effect, the callers are pinned by address)
- Recipe: the TOY_HEAP_CALLERS=1 line left out of the build record
- Recipe: the Seventh Cross switch not given to the start-up part. The source tests miss it. tests/test_stage_memory_fit.py refuses a build without the switch, which I checked on file t
- Recipe: TOY_SEVENTH_CROSS_FIT allowed without TOY_MEMORY_FIT
- Recipe: TOY_TWIN_START allowed without TOY_HEAP_DIRECT
- Rule D17 run although another layout was already found (no effect, the program is pinned whole)
- Rule D17's row used although a wrapper was already found (no effect, the program is pinned whole)
- Makefile.dc: a change of GUI_EARLY_ROWS no longer forces a K-UI rebuild

**Not checked**

- Nothing here ran on a console. All results are host checks.
- The rebuild of all accepted readers, the 426-program run, the VGA run, the Windows CE recipes, the reader-inputs hash, gui-lines and the K-UI build: done by others on the merged tree.
- The merged K-UI: I read this branch alone, not beside the other fix branches.
- Free room is from the builder's evidence, not measured again: worker 1,728 bytes free against 1,856 in 1897440c59f4; start-up part 1,080,696 (w) and 1,080,568 (t) against 1,081,784.
- Pool use during play, sound channels 62 and 63, map slots, timer and serial port use, and disc reads into sound memory: I relied on the two study pages for these.
- The two pool-restart tests that need the US Unreal Tournament program: it is not here. The builder's PAL substitute passes.
- docs/evidence pad_serial.sh: it needs a study folder that is not on this branch.

## Files r and vr: Rogue Spear, V-Rally

| Disc | Starts | With music | Verdict | First suspect if it fails |
|---|---:|---:|---|---|
| Rogue Spear (Europe, T45002D-05 V1.001), starts RELEASE.BIN CRC-32 CDA7D79C | 0.6 | 0.5 | ready with notes; run it after a game of round B1 has played | The fixed place for the reader, which has never run on a console. After that, the first mission: the game loads itself again there, and its heap is 0x47000 bytes smaller. |
| Test Drive V-Rally (US, T15110N V1.001), CRC-32 4F65A454 | 0.6 | 0.5 | ready with notes; run it before V-Rally 2 | The fixed place for the reader. After that, the memory-card library, which now has room for cards of 256 KB only. |
| V-Rally 2 Expert Edition (Europe, T15105D 50 V0.002), CRC-32 9AD00B70 | 0.6 | 0.5 | ready with notes; same reader file and same changes as the US disc | The same as the US disc: the fixed place, then the card library. If the US disc passes, this one most likely does. |

**Findings**

- **should fix**, Makefile.dc, GUI_ROGUE_SPEAR_OBJECTS; tests/test_games_native_b1_route.py (plan). No test notices if src/core/native_direct_start.c is built into K-UI without Rogue Spear's switch. I left the object out of the list and test-native-direct-start, the B1 route test and the witness test all passed. tests/test_games_native_cdda_route.py, which the evidence script names as the direct start's own test, does not mention Rogue Spear. The branch itself is right: make -n shows the switch on native_direct_start.o, vmu_native_heap.o and games_retail.o. Effect: If the merge lost this, K-UI would not skip the launcher and would then refuse the disc with 'This copy's program is not the one its CD music reader was made for'. That would cost the launch. Advice: No change to the reader or to K-UI's code. In the merged tree, check once that the K-UI contains RELEASE.BIN and the launcher's SHA-256 (it starts 08547757). Adding native_direct_start to the test's list of objects would keep it checked.
- **note**, tests/test_native_direct_start.c lines 74 and 75. The test looks at the first and last byte only of Rogue Spear's launcher SHA-256. I changed the fourth byte and nothing failed. I compared the whole value with the owner's launcher file by my own code: it is right. Effect: None today. A later slip in this value would refuse the disc. Advice: Compare all 32 bytes, if the file is touched again.
- **note**, Makefile.dc, the error 'GUI_ROGUE_SPEAR=1 needs GUI_B1_ARENA=1'. No test notices if this error is removed. By hand it works: GUI_B1_ARENA=0 with GUI_ROGUE_SPEAR=1 stops the build. Effect: None for a normal build. Both switches follow GUI_B1_ARENA. Advice: None needed.
- **note**, src/loader/vmu_native_heap_probe_stage.c and include/kui/game_memory_fit_catalog.inc, Rogue Spear. V-Rally has a stop page, HEAP START NOT MOVED, if its memory changes would not apply. Rogue Spear has none, and its page does not ask for one. If its changes did not apply, only a line on the boot screen would say so, and the game's heap would start on top of the reader. Effect: I found no way to reach this: K-UI checks the size, CRC-32 and SHA-256 first, and the start-up part replays a record that proves the whole program. Advice: None before the launch. The owner should look for the line MEMORY FIT: T45002D-05.
- **note**, docs/evidence/cdda-rogue-spear-build/results/relaunch.txt. This disc's own GINXFER.BIN (8,436 bytes) is not on hand. The game's restart before each mission was tried on the host with the copy from two other discs (CRC-32 688C64ED). That run ends after the copy, before the second start. I read the second start in the program: it does not write to the reader's place 8C3D9500 to 8C420500, and the changed words are carried onto the fresh copy. Effect: If this disc's file differs, the first mission is where it would show: a black screen or a restart after the menus worked. Advice: None before the launch. If the first mission fails, ask for GINXFER.BIN from the disc.
- **note**, K-UI's texts for a missing or wrong reader file (older code). The texts are plain and correct, but they do not name the file. They say 'Copy its file to KUI/apps/games' and 'Recopy its file'. Effect: The owner would have to look up which file is meant: retail-native-cdda-r.kui for Rogue Spear, retail-native-cdda-vr.kui for both V-Rally discs. Advice: Name both files and their games in the ZIP's README and in the test list.
- **note**, src/core/vmu_native_heap.c, the fixed places. All three discs put the reader at a fixed place, as round B1 does. No game with a fixed place has run on a console yet. Effect: A fault in that shared part would fail all three discs with one cause. Advice: Hold these launches until one B1 game has played, as both pages say.

**Mistakes that no test found**

- Rogue Spear's launcher SHA-256 in src/core/native_direct_start.c with a wrong fourth byte: tests/test_native_direct_start.c and tests/test_games_native_cdda_route.py both passed.
- native_direct_start.o left out of GUI_ROGUE_SPEAR_OBJECTS in Makefile.dc: the direct start test, the B1 route test and the witness test passed.
- The error 'GUI_ROGUE_SPEAR=1 needs GUI_B1_ARENA=1' removed from Makefile.dc: the B1 route test passed.

**Not checked**

- Nothing here ran on a console.
- The whole K-UI was not linked here. I read the direct start of Rogue Spear in K-UI's code and tested its table, but I did not run the whole path from the launcher to RELEASE.BIN; no test on the branch does.
- Whether this disc's own GINXFER.BIN is the same as the copy from the two other discs.
- How much memory the largest Rogue Spear missions and the longest V-Rally races need. Rogue Spear's heap and V-Rally's have less room to spare than on the disc.
- The rebuild of the other accepted readers, the run over 426 programs and the VGA run: others do these on the merged tree.
- The mistakes in the start-up part and in the memory changes were tried against the host tests, not by building a wrong reader each time.

## K-UI only: 4 Wheel Thunder, Speed Devils Online

| Disc | Starts | With music | Verdict | First suspect if it fails |
|---|---:|---:|---|---|
| 4 Wheel Thunder (US), T-9708N V1.002, 4WT.BIN 3,661,856 bytes, CRC-32 F2B0FA3C; started as 3,629,088 bytes, CRC-32 7375AAB7 | 0.8 | 0.65 | Ready. The real launcher, run on the PC with the real tables, the disc's real boot sectors, track positions and program, and the packaged reader 1897440c59f4, answers READY. The second launch, from the stored record, is READY too. The record is ad2bbbce, the page's. The reader's own code, with the everyday reader's switches, accepts it. | Memory in a race. The reader keeps 290,816 bytes at the bottom of the game's pool. A freeze, crash or restart at a race load with no page points there. Option B of the page (section 6) is the answer. |
| 4 Wheel Thunder (Europe), T-9706D-50 V1.002, 4WT.BIN 3,662,048 bytes, CRC-32 E20F1DC8; started as 3,629,280 bytes, CRC-32 3AD7C449 | 0.76 | 0.6 | Ready, but launch it only if the US disc plays. READY on the first and the second launch. The record is 89db0b04, the page's. It is the same program with addresses 192 bytes higher. | The same as the US disc: memory in a race. If the US disc plays, the odds here are about 0.9. |
| Speed Devils Online (US), T17718N V1.002, SDO.BIN 1,523,980 bytes, CRC-32 2520A748 | 0.75 | 0.45 | The K-UI change is ready. The launch must wait until the European disc's files are read (page, 9.5). The real launcher skips the disc's launcher, starts SDO.BIN and answers READY with exit rule family 19, layout rule D19 and allocator syMalloc 2.01. The record is 1cbe6c1a, the page's. It is made again at every launch, as planned. | No room for a large picture or a sound table: a reader page with FAULT CODE 00000100 and an SP that starts with 8C007F. The page has 224,320 bytes of room. Once the files show that everything fits, the odds are about 0.8 and 0.6. |

**Findings**

- **note**, docs/cdda-speed-devils-online-study.md, sections 9.5 and 9.8 (newest text on claude/hopeful-franklin-iw92h9). The page makes this launch wait for the European disc's files. The branch holds an older copy of the page. Effect: If the game goes into the same ZIP and is launched at once, a picture without room can stop it and cost a launch. Odds without the files: 0.75 starts, 0.45 music. With them: 0.8 and 0.6. Advice: Take the newest page in the merge. In the test list, say that Speed Devils Online is not to be launched until the files are read.
- **note**, The ZIP and its README. The two 4 Wheel Thunder rows and Speed Devils Online need the everyday CD music reader, build 1897440c59f4, 375,408 bytes, payload CRC-32 A06FCA2A, at KUI/apps/games/retail-native-cdda.kui. The branch brings no reader. Effect: All my launches ran on this reader. I did not try another one. Advice: Name this file and build in the README and in the test list, or put the file in the ZIP.
- **note**, src/apps/games_retail.c, short start refusal text. The text for a changed 4 Wheel Thunder disc ends with 'Set CD music Off'. With CD music Off and Background loading New, both discs are still refused, now with 'Background loading cannot recognize this game's system library. Set Background loading Off'. Effect: The owner needs two steps. Each text is true and the second one names the next step. The page chose this wording, and the direct start uses the same one. Advice: Nothing now. It shows only on a disc image that is not the reviewed one.
- **note**, tests/test_games_native_cdda_route.py and tests/test_native_short_start.c. The short start's launcher cases use made-up rows and one launch. No test in the branch runs the real tables with the real discs, or the second launch from the stored record, through the launcher. Effect: A wrong value in the table would show only on the console, as a refusal. I ran exactly this on the PC for all three discs: 7 launches, all READY where they should be. Advice: Nothing before the launch.
- **note**, Makefile.dc, KUI_NATIVE_SHORT_START, GUI_POOL_BUFFERS and GUI_SWAP_ROOT. No test checks that the K-UI build sets these three switches. I found this by reading and did not try it as a mistake. Effect: A merge that lost one of them would still pass the host tests. The disc would then be refused on the console. Advice: After the merge, look at the compile lines of games_retail.o, vmu_native_heap.o, vmu_native_layout.o and vmu_native_resolution_cache.o, or run the page's admission check on the merged tree.
- **note**, src/core/vmu_native_layout.c, layout rule D19. D19 runs for every program that no earlier layout rule takes. It has no list of programs. It runs last, needs exactly one match, and is never stored. Effect: Another program could newly get a record. The builder's evidence says none does. In SDO.BIN the form occurs exactly once. Advice: Keep the 426-program run on the merged tree as the check.

**Mistakes that no test found**

- src/core/native_short_start.c: a wrong byte in the US program's SHA-256. No test holds the true value. The value itself is right: I checked it against the real file.
- src/apps/games_retail.c: only the launch map gets the shorter size, not metadata.boot_bytes. Harmless: after that line only the EXP reader's check reads it.
- src/apps/games_retail.c: the short start without its 'RAM patches are off' condition.
- src/apps/games_retail.c: the short start without its 'not Smash' condition. The table names only two other discs, so it cannot matter today.
- src/apps/games_retail.c: the guard for 'the shortened program was not hashed in full' removed. By reading, a prepared launch always has the full hash here.
- src/core/vmu_native_heap.c, start row: the heap family check removed.
- src/core/vmu_native_heap.c, start row: the check that the caller's load names the first jump removed. The common lines after it check the same thing.
- src/core/vmu_native_heap.c, start row: the limit of 8 bytes between the first jump and its load removed.
- src/core/vmu_native_heap.c, start row: the limit of 16 bytes between the second routine and its load removed.
- src/core/vmu_native_layout.c, D16: the check that both cells lie inside the program removed.
- src/core/vmu_native_layout.c, D16: the search window cut from 16 to 14 bytes. With the real programs all needed loads are found with 16.
- src/core/vmu_native_layout.c, D16 pass: the controller driver family check removed.
- src/core/vmu_native_layout.c, D19 pass: run without the gate of the later layout rules.
- src/apps/games_native_cache.inc, D16 guard: the 'dual' and 'rows allowed' conditions removed.
- src/apps/games_native_cache.inc, D16 guard: the 'full proof' condition removed.

**Not checked**

- No console run and no K-UI build. The branch has none, and I built none.
- The reader itself was not rebuilt or run. Its code, with its own switches, was run on the PC for the record, the place of its memory and the start-up stack.
- The reader's live checks at the game's start (controller buffers, heap start) were not run again. For 4 Wheel Thunder I read the study's result. For Speed Devils Online I relied on the builder's stage check and my own reading.
- How much memory a race uses in either game, and how often it reads the disc while music plays.
- The 426-program run, the readers' rebuild, the VGA check and check_gui_lines on the merged tree. Others do these.
- The full tests/run_native_exit_rules.sh with all its states. I ran five focused tests with the newest state's switches, and the 158-case launcher test unchanged: all passed.
- The merge with the other fix branches: rule numbers, Makefile lines and list order may collide there.
- The European Speed Devils Online disc. It has no row yet.
