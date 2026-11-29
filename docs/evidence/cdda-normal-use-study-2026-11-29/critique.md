# The completeness critic's review of the plan, as returned

Severity is the critic's own: blocking, important or minor. `docs/cdda-normal-use-plan.md` says what was done with each.

**Verdict.** The plan's best-sourced claims hold, but its first build is not ready and option C's later builds are harder than it says. Claims I re-checked and found correct: the installed worker has 384 bytes free and Test 90's has 64; the delivered worker calls the music from two sites (8c10457e, 8c10461c); the fast site does run in Toy builds, and there is no call or read-ahead tick in the Virtual VMU On full completion [host build, code]. The makefile does tie report saving and the CD music switches to the Toy worker, the production auxiliary does refuse the sliced low reader, and the installed read-ahead only continues the open card stream. HEAD contains Main 31279870 and the CE line [git ls-remote]. S0 is the right next step and can run with no build, once it is packaged (Virtual VMU Off, a copy of launch-timing.txt after each launch, the cable noted). Build 91 is not fully defined: the arena room it counts on is also Toy Commander's 64-sector resume staging, the shorter window is a second behaviour change for every title, and the image's interface, alias, proofs and host gates are not given. This blocks 91 only. Build 93 as 'the installed worker plus call sites' is contradicted by the code: the installed worker refuses an auxiliary over 0x3000 bytes, the report stage works only with Virtual VMU Off, and the switches cannot be combined. It also stacks several changes. The plan's claim that Main's 09b8bdbd is 'not in any delivered reader' is wrong: it has run in the Toy workers of Tests 84 to 90. Three owner decisions are missing: C departs from the roadmap's step 5 ('into the Background module that ships'); it needs an updater catalog change or a manual-only module; and it brings in a rebuild-from-CRC data policy that the roadmap's shared lessons reject. The game counts should be labelled as upper bounds: about 50 MANATEE games of the 82 (not 72), 3 or 4 new AUDIO64 games (not 10), and 97 or fewer for option B (not 125). Step 5 looks like 9 to 12 console rounds, not 7. I agree that console rounds and owner decisions set the pace, not build speed. Not established: whether any of 93's games needs slot A1; what the call sites actually cost in the installed worker (no link done); whether any owed reader rule is closed (my searches found none); how Sega Smash Pack and Quake III US are actually routed; which display Tests 85 to 89 used. I edited nothing in the repository (git status is clean) and left build/m90 unchanged (e33fec99). My files are /home/user/K-UI-NeXT/build/review7/critic/reach82.py, /home/user/K-UI-NeXT/build/review7/critic/m90-worker.dis and /home/user/K-UI-NeXT/build/review7/critic/t89-reports-now.txt.

## Gap 1 (blocking)

Build 91 cannot be built from the plan as written, and the room it counts on is not free. The plan gives 91's question, games, report rows and failure signs, but does not define the change itself.
(a) Room. The plan takes 11-12 KiB 'from the window: 62 -> about 57 raw sectors'. But the first 150,528 bytes of the arena (64 raw sectors x 2,352) are also the staging area for Toy Commander's verified-resume requests. That staging writes raw sectors starting at the arena's first byte (toy_wire_ahead.inc:116-117 and 152-163; toy_resume_verify.inc:8-17 and 59-73). toy_resume_write and toy_resume_retry are linked into build/m90's auxiliary. A shorter window therefore frees nothing that staging cannot reach; only the 52 bytes below the ring are truly free [code; host build, nm].
(b) A second behaviour change. The window's request limit is AHEAD_SLOTS-2. With 57 slots, requests of 56-60 sectors move to the sliced large-request path, for every title (toy_movie_ahead.inc:20-21, 438, 664-670). This contradicts the plan's 'the only new change in 91 is the move' [code].
(c) Not specified:
- how the worker and the auxiliary call the image;
- how the stage proves it (today it proves the mail on whole cache lines, vmu_native_passive_stage.inc:112, and the hook descriptor);
- a third relocation file and its bounds;
- the I-cache flush after the copy;
- which address alias the moved state uses. The worker's bss is uncached P2 (0xac10c200-0xac1113c0), while toy_resume_data uses the cached P1 alias. Changing the alias changes the heartbeat's masked time, which 91 itself measures [host build, code].
(d) Also not named: the interface the installed worker will reuse in 93, the host gates, and which parts must stay byte-identical.

**Fix asked for.** Before building, write 91's design:
- the image's offsets and one source of room: leave Toy Commander's verified resume out of this module, cap the staging below the image, or name another source;
- static asserts that staging, window, stream state and tables, keep, ring and image are disjoint;
- the stage's proof of the image's entry and bounds, and its relocation;
- for each moved object, keep the alias the worker uses today (the uncached state and the mail on its proved lines);
- the worker/aux-to-image interface that 93 will reuse unchanged.
Either measure the window shrink alone (a 57-slot build against Test 89 in one session), or declare it part of 91 and add a game that makes requests over 55 sectors. Name the gates:
- the linked call-site test and both stack-bound tests through the image;
- toy-wire-linked-check and toy-cdda-parts-check;
- make test-toy-test-switches (vmu_native_passive.c and the stage sources are shared production text);
- make test-game-vga plus tools/check_native_test_vga.py;
- toy-wire-package-test on the packaged bytes;
- the report test;
- a build from nothing done twice;
- a byte comparison showing both low residents equal to Test 90's apart from the build string.
The README should tell the owner not to launch Toy Commander on this module.

## Gap 2 (important)

Option C's 93 ('the installed worker in place of the Toy worker, with music calls'; 'worker: call sites only') is contradicted by the code, and it stacks several behaviour changes.
(a) The installed worker refuses the Toy auxiliary. reader_readahead_exports admits an auxiliary only if image_end <= load + KUI_NATIVE_RA_AUX_IMAGE_BYTES, which is 0x3000 in the installed compact layout. Test 90's auxiliary is 26,592 bytes. So kui_toy_cdda_card_window and kui_toy_cdda_card_tick, which pass through that check, would never reach it (vmu_native_reader_capture.inc:62-71 and 86-98; native_readahead_layout.h; Test 82 Known limit 6) [code; host build size].
(b) The switches cannot be combined today. Under TOY_WIRE_VMU=1 the makefile strips every -DKUI_TOY_% flag from the worker (Makefile.vmu-native-toy-suite:485). Every CD music switch needs TOY_WIRE_SAVE=1 by way of MIXED_PAD and ROOM (lines 492, 506, 522), and SAVE refuses TOY_WIRE_VMU (line 448) [code].
(c) No report with Virtual VMU On. The report stage claims a STREAM.TXT slot only in READER_ONLY mode ('SURVEY OFF / NOT THE NEW (X) READER', toy_survey_stage.inc:103-104), and Virtual VMU On is mode NORMAL (games_vmu_card.inc:154). Without a stage change, 93 has no report [code].
(d) The Toy save gesture uses the same held_report_gesture() and the same 180 frames as the installed worker's terminal fail(0x4f) (vmu_native_passive.c:774-786 and 2716-2723) [code].
(e) The '100-200 of 384 bytes' for the call sites is an inference. The helpers and gate alone weigh about 170 bytes in Test 90 (stack_room 52, card_window 64, card_tick 56, plus the consumer gate) [host build sizes, weight report].
The audio card path 'the console has proved' has run only behind the Toy worker.

**Fix asked for.** Before committing to C, link the installed worker with the call sites and gate as a measurement. Give the image its own auxiliary admission, using the Toy layout's bound, rather than widening the installed worker's check. Split 93 into one-change rounds:
- 93a: the installed worker with call sites in place of the Toy worker, Virtual VMU Off, the report written by the image, against 92 in the same session;
- 93b: the stage's report claim with Virtual VMU On, proved on the host beside the durable-card stage;
- 93c: Virtual VMU On with music, and a save, power cycle and reload.
Choose a save gesture that cannot reach the installed 180-frame stop. Re-estimate the rounds.

## Gap 3 (important)

The HEAD installed-recipe 'control' in 93 rests on a wrong premise and stacks a change that is owed on its own.
- The plan says Main's 09b8bdbd is 'not in any delivered reader'. In fact git merge-base shows it is an ancestor of every Toy build since Test 84 (4abc63b0, b9cff708, 0af5d9ce, a54a75c8, 9e105c4e, d4d58718, 43d9c8be).
- The delivered Test 90 worker's _kui_vmu_native_exit_shape_words is 0x16 bytes, the same as HEAD's installed-recipe worker, against 0x14 in the e79da8ce build. So the change has already run on the console in Tests 84-90, on the VMU-Off Toy path only [host build nm; git].
- accepted-progress.md (recipe note of 16 November) and the owed list in fmv-stream-reader-plan.md say the installed recipe must not be built 'from this source for anything' until its parts match the candidate's bytes or are 'reviewed and run on a console as a change of its own' [doc].
- HEAD's recipe also differs from f8807cb in its map, its stage and its Legacy strings.
- Decision 5 ('accept them with 93's same-session control') is unsupported, because the control is never compared with the owner's f8807cb file [inference].

**Fix asked for.** Correct the claim. Make 'HEAD's installed recipe (64-slot and 160-slot) against the owner's f8807cb file' a no-music round of its own, as the owed item asks: Virtual VMU On and Off, a save, power cycle and reload, and launch-timing.txt for each launch. Run it before 93 and 95 depend on it.

## Gap 4 (important)

Option C departs from the roadmap's step 5 and from the goal of one maintained build, while the plan says it 'matches the roadmap's own wording'.
- The roadmap says 'Into the installed reader: the player out of the Toy test module and into the Background module that ships' (universal-loader-roadmap.md:551-559). AGENTS.md sets the goal of 'one maintained, broadly compatible launcher build'.
- C leaves the shipped module without music and adds a second Background reader, with its own read-ahead (the Toy window, not the 192 KiB cache), its own low resident (sliced) and its own acceptance. The plan quotes only 'the menu's CD music setting choosing it' [doc].
- One cost is not listed. The window opens only raw-sector cursors (KUI_GAME_SECTOR_RAW at toy_movie_ahead.inc:202 and toy_wire_ahead.inc:366), and the FMV plan says cooked images have 'no parity for the window's repair'. A cooked image with CD music On would therefore have no read-ahead at all [code, doc]. The owner's image formats are not recorded.

**Fix asked for.** Present C to the owner as an amendment of step 5:
- it means two Background readers to maintain and accept;
- loading would depend on the CD music setting;
- C is the FMV plan's decision 7 (a new module file that a changed GUI routes to), and that is how the two readers would converge.
Add the cooked-image cost and the owner's image formats to decisions 1 and 2.

## Gap 5 (important)

A C module for normal use would bring in a data-integrity policy that the roadmap's shared lessons reject.
- The Toy stream hands on blocks with one lost byte rebuilt from the CRC16. For game data the byte is also confirmed by Mode-1 P parity or erasure fill, and by the EDC (toy_wire_ahead.inc:30-41 and 373-474; mode1_erasure.c) [code].
- Roadmap section 1 says 'Reject lost-byte-marked SCI receptions before payload delivery; preserve full block CRC, bounded same-LBA retries' (universal-loader-roadmap.md:602-603).
- The reach review lists the lost-byte quarantine as an accepted component, and AGENTS.md says to keep every SD block CRC check by default.
- A rebuilt audio block keeps only about 8 bits of its CRC16 as a check, because the CRC was used to solve the missing byte [inference].
The plan mentions the 6.25% rebuild rate only as a cost.

**Fix asked for.** Make this an explicit owner decision for 95. Alternatively, specify that game data in the normal-use module keeps the accepted quarantine (a re-read) and only audio uses the rebuild, and write that policy into the module's acceptance.

## Gap 6 (important)

Loading is not captured the way AGENTS.md asks, and C's loading comparison has no baseline.
- AGENTS.md asks for first and repeat launches, K-UI-to-bootstrap and bootstrap-to-game recorded separately, and the actual GUI, module path, build and payload CRC.
- The Toy launch record holds the build label only, with no module path or payload CRC (toy_survey.h:58-75) [code].
- K-UI's launch-timing.txt does name the GUI, module path and payload CRC. But it is rewritten on every native launch (FA_CREATE_ALWAYS, smash_launch_timing.c:257-258) and excludes the bootstrap [code].
- The f8807cb baseline's roughly 35-second bootstrap phase 'has no phase capture', and its repeat comparison is 'unavailable' (accepted-progress.md checkpoint; evolution2-f8807cb-measurement.md) [doc].
Yet 91 fails on 'slower loads', and C's first cost is a loading comparison.

**Fix asked for.** In every round, copy launch-timing.txt after each launch, and time bootstrap-to-game (for example by video of the progress captions) for first and repeat launches of the same games. In S0's session, add a no-build capture of the owner's f8807cb file: two or three games, first and repeat, both phases, so C has a baseline.

## Gap 7 (important)

C's new module file lies outside the updater's catalog and the Diagnostics module list; the plan's scope notes miss both.
- Any KUI/apps/games/*.kui is a valid software path for the GUI's read wrapper (update.c:108-131), so manual-copy ZIPs would work.
- But the updater's member catalog, include/kui/update_catalog.inc, is compiled into K-UI (update.c:7-11). The KUP and release tools require every module to be in it (tools/update_build_modules.py:262, tools/update_release.py:82).
- The problem report lists a fixed set of modules (problem_report.c:135-141) [code].
A normal-use CD music module and its A1 twin would need an updater-implementation change, which AGENTS.md excludes, or would stay manual-ZIP-only. The reach review's 'Updater: none, provided the files keep their existing paths' does not hold for C.

**Fix asked for.** Add to the owner's decisions: either authorize the catalog entries, an updater change with the current producer's checks, or accept a manual-only component. Add the new module to the Diagnostics and problem-report list as part of 94.

## Gap 8 (important)

93 can silently run a different reader, and its VMU setup is not defined.
- With Virtual VMU On, a game whose 'Virtual card slot' is A1 loads retail-native-dual-a1.kui (native_background_route.h:11-14; shell.c:1698-1699; games_retail.c:1252). The A2-only test module would then not run at all (Test 82 Known limit 8) [code, doc].
- Tetsuman cannot be played without a VMU (the owner, Test 90).
- A physical VMU in A2 stops the game by design.
- A physical VMU in A1 adds sub-unit frames to the batches, which then leave the fast path: controller_prepare admits only the port-A GETCOND and queries to empty ports (vmu_native_passive.c:2205-2250) [code].
- Test 82's Known limits 5 and 7 bear on 93's saves: a loan with a window open has never been timed on a console, and after a stream stop fails every later loan is refused [doc].
Whether any of 93's games needs slot A1 is not established.

**Fix asked for.** In 93's README:
- set each game's slot to A2, or deliver an A1 twin;
- name where the physical VMU goes for each game (none, or A1).
Report loans refused and stream-stop failures. Define whether music dropouts during a save count as failure.

## Gap 9 (important)

The reach figures for options A and C are not labelled as host-reading upper bounds, and several are inflated. My recount (host model over games.json, gates.json and kui-launch-checks-d41a04f/corpus.txt; script build/review7/critic/reach82.py):
- The 82 fall to 80 after K-UI's pool rule (the two Pro Yakyu discs).
- 11 of the 80 have only one HD audio track of 1,000 sectors or fewer.
- 60 of the 80 carry MANATEE (46 alone, 14 beside AUDIO64) without that short track. Among them:
  - Bangai-O x3 and Jet Coaster Dream 2 are silent by design [console];
  - Maken X x3 asked for no CD music [console];
  - Quake III PAL restarts the console [console];
  - The Nomad Soul is Omikron's PAL title, and Omikron's program had no play reference [doc, inference];
  - Sega Smash Pack Vol 1 runs on the Smash modules [inference].
  That leaves about 50 at most, not 56 + 16.
- The '10 AUDIO64-only' games include Toy Commander x2 and MDK2 x2, which stay on their exact adapters (MDK2 cannot be served), two Shadowman discs whose only HD audio is a 451-sector track, and Quake III US. New AUDIO64 reach among the 82 is about 3 or 4.
- B's 'up to 125' adds 28 programs that K-UI refuses for any lease ('the SDK pool overlaps the live executable', games_native_cache.inc:418-421). B is at most 97, before the 44 short-track discs, the 10 programs over 4.9 MB and any heartbeat gate.

**Fix asked for.** Label every reach row as a host-reading upper bound and subtract the cases above. State plainly that 6 games have played music on the console. Correct B to 97 or fewer.

## Gap 10 (important)

The owed reader rules are left 'not checked', so the estimate is low.
- The FMV plan's owed list has about eight items: a rule after repeated EDC failures; a timeout for a standing stream; the timer's owner checked by its registers; the report with a command pending; the reader's counts without the Toy worker; Toy Commander beside the installed worker; a stop page and fault report of the reader's own; and the installed recipe on this source (fmv-stream-reader-plan.md, 'What the reviews add').
- A search of the Test 83-90 write-ups and a grep of the stream sources found no closure of the standing-stream or EDC rules [doc search; code grep, not exhaustive].
The plan budgets 0-3 rounds for them. Once 93 is split (gap 2), the recipe round is added (gap 3) and the baseline capture is added (gap 6), 7 rounds for step 5 is low.

**Fix asked for.** List each owed item with its state, whether it needs a console round, and whether normal use of C needs it. Re-estimate step 5; by this accounting it is about 9-12 rounds [inference].

## Gap 11 (important)

The report has no room budgeted for the rows the plan asks for, and 92 is mis-stated.
- Test 90's report holds 1,007 of its 1,012 bytes at its widest (cdda-background-test-90.md, The report).
- 93 asks for heartbeats by completion kind, card loans and waits during a save; the cadence side build adds GD-call counts and a gap histogram.
- A report slot is two sectors, and more sectors 'mean a new file version and a seed that names them' (roadmap, the sound probe) [doc].
- 92 moves about 4 KB of report code into the image (toy_report text 2,772 and rodata 1,098, the write path about 328). That shortens the window by about 2 more sectors, a further loading change the plan does not mention.
- 92's question, 'saved without the Toy worker?', is wrong, because 92 still runs the Toy worker [host build sizes from the weight report; inference].

**Fix asked for.** For 92, 93 and the side build, either say which rows are dropped or plan the file-version change: the stage's claim, the worker's write, tools/toy_survey.py and tools/toy_cdda_report.py. Restate 92's question and count its window change.

## Gap 12 (minor)

S0 still needs a package, and its settings and one baseline figure are imprecise.
- 'No build' is still a module-only delivery. It needs both modules in separate folders with their SHA-256 (Test 89 8c699161...696e, Test 90 e33fec99...4760), a new blank STREAM.TXT with a new ID, and a README.
- The README should ask for the Diagnostics first line (aaaba0ea3640 or 53a33ec708ab; git shows both contain 4d4dcff77494) [git]; a list, launch by launch, of which file was on the card and which cable; the same part of each game; and Virtual VMU Off.
- Virtual VMU Off matters: the Toy modules stop at once with it On (FMV plan, Test 79), and the owner usually runs it On.
- Mr. Driller's Test 89 band is 6.38-6.39%, not 6.4-6.9% [console].
The current tools/toy_cdda_report.py decodes Test 89's STREAM.TXT exactly as its committed reports.txt [host], so a file with both modules' reports will decode.

**Fix asked for.** Write S0's README and ZIP as above. State Virtual VMU Off for S0, 91 and 92. Use 6.2-6.6% as Mr. Driller's band.

## Gap 13 (minor)

S0's 'both files about 6.5%' row blames VGA without support.
- The owner already had the VGA TV on 28 November ('some of the games we tested weren't working on VGA (I got a new old TV)').
- Test 90's README covered playing on a VGA cable, and Test 89 ran the same day.
- Test 90's cable was asked about and never answered [doc].
So VGA may not differ between Tests 89 and 90 at all. The sceptics also refuted 'floor plus in-run overruns' for ChuChu, POD and KOF, and found the model's re-read ratio too sensitive to timing to separate causes.

**Fix asked for.** Have that row say the doubling stays unexplained, and record the cable for every launch. Do not use the 6.25% floor or the model's ratio to tell the causes apart.

## Gap 14 (minor)

The lease statement is slightly wrong.
- native_dual_reader.h:48-56 admits 0x51000, 0x55000 and 0x47000.
- The actual route rule (native_background_route.h:22-23) takes 0x47000 without a session descriptor, and 0x51000 with one, for New (X) [code].
So 'a bigger lease would be refused by the installed K-UI' is overstated, though the 0x51000 path brings session controls and refuses more pools under the quarter rule.

**Fix asked for.** Correct the citation, and mention the 0x51000 path with its costs.

## Gap 15 (minor)

Extra games added to changed rounds could not be attributed. The plan puts step 3's unrun MANATEE builds and step 2's leftovers 'on any round', so they would first run on a changed module (91-93). A failure there could not be told apart from the change.

**Fix asked for.** Run them on the baseline file (Test 89's or Test 90's) in S0's session, or against a round's same-session control.

## Gap 16 (minor)

Two AUDIO64 details are missing. The roadmap's step 4 lets the seven early AUDIO64 builds use the driver's own count (at 0x18C) as the clock; the plan uses only TMU0 corrected. AGENTS.md also asks for runs against the originals that are available: the owner's AUDIO64 driver images are on this machine for host models, and the plan does not name them.

**Fix asked for.** Add both to the AUDIO64 build, together with the second reading of reading.md section 4.

## Gap 17 (minor)

Some routing and preservation points are missing from 94.
- What CD music On does with Background Legacy (Y), and with the fallback to the standalone reader, is not stated.
- The 'eleven retained files' are partly stale: the CE line has replaced its four modules (reach review).
- The One K-UI rule's step 'rebuild each line's delivered modules from the merge and compare their bytes' is not in 94.
- The plan also departs from the roadmap's order without saying so. The roadmap runs step 6's study beside step 3 because 'what it finds decides how 5 is built'; the plan builds 5 before the pool part of that study. This is harmless for C, since its lease does not change.

**Fix asked for.** Cover these in 94's definition, and state the order departure and why it does not matter for C.
