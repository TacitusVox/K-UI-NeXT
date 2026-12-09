# Console base rates for discs newly admitted to the CD music reader since Test 91 (label: rates)

Documents only. No programs read. All paths are relative to `docs/`.
Labels: [doc] quoted record (file:line), [count] my tally over those records, [inference], [estimate].

## 1. Per disc: newly admitted by a K-UI rule, run on the console

"First" = first console run with CD music On after the rule admitted it. "Rounds" = console runs after the first, counted to the eventual outcome.

| Disc (tracks) | Rule | First run with CD music On | Eventual | Cause where no music | Cite |
|---|---|---|---|---|---|
| Giga Wing E, J T1208M, U (4+) x3 | R1 c | Play | Play (PAL picture: game's 50/60 choice; TV catalog) | - | cdda-b2-round-1.md:225-227, 247-248 |
| Toy Racer PAL (4+) | R1 d | Play, 1 dry in 160 s; game took neither channel | same | - | cdda-b2-round-1.md:221-222 |
| F1 WGP J T3001M V2.002 (4+) | R1 e | Play, 55 s, no dry (first launch was the wrong disc V1.011, refused) | same | - | cdda-b2-round-1.md:234-237, 242-243 |
| Boku no Tennis Jinsei (4+) | R1 a | Runs, silent | open (with Bangai-O cause) | stream ports | cdda-b2-round-1.md:229-230 |
| Seimataisen (4+) | R1 a | Runs, no CD asked | same | asks no CD | cdda-b2-round-1.md:228-229 |
| Gundam Battle Online (short) | R1 a | Runs, no CD asked | same | asks no CD | cdda-b2-round-1.md:228-229 |
| Close To (1-3) | R1 b | Runs, no CD asked | same | asks no CD | cdda-b2-round-1.md:223-224 |
| Boku Doraemon (short) | R1 f | Runs, no CD asked; soft reset -> 0x100 page | H2-A (1 round): soft reset restarts, no page; still 0 PLAY | asks no CD | cdda-b2-round-1.md:223-224, 243-246; cdda-h2a-result.md:13-16, 38 |
| Kanon (1-3) | R1 a | Leaves at start (0x100); same with CD music Off | after 4 more runs (3 exit diagnostics, then leftover clear da41b0f76480) starts and runs; no CD asked by the save | fails with Off too (leftover memory word) | cdda-b2-round-1.md:230-233, 251-253; cdda-leftover-memory-clear.md:274-276; cdda-handoff-2026-12-05.md:10-20 |
| Monaco GP 2 PAL (4+) | R1 a | Restarts, no report; Off: picture distorts, black | after 3 more runs (leftover clear: reboots; low-check e224: restart; hook put-back a33a7ad: "Monaco actually played", report with CD W/O/C rows nonzero); picture fixed by TV catalog (2 tries) | fails with Off too (start-up stack over low reader) | cdda-b2-round-1.md:233, 254-255; cdda-leftover-memory-clear.md:280-285; cdda-hook-putback.md:519-527; evidence/cdda-hook-putback/console-2026-12-05/reading.txt:6-8; pal-60hz-tv-catalog.md:318-323 |
| Giga Wing J 6107358 (4+) | data-word | Play, no dry | same | - | cdda-data-word-round-2.md:147-148 |
| Shin Honkaku Hanafuda (4+) | data-word | Play, no dry | same | - | cdda-data-word-round-2.md:147-148 |
| POD 2 PAL (4+) | data-word | Play, no dry (picture offset) | same | - | cdda-data-word-round-2.md:147-150 |
| Donald Duck, Lodoss J T27903M, Rayblade Trial, Tantei Shinshi Dash, Yume no Tsubasa (1-3/short) x5 | data-word | Run, no CD asked | same | asks no CD | cdda-data-word-round-2.md:151-153 |
| Sakatsuku Tokudaigo 1, 2 (C; one CD track) x2 | data-word | Reader stop page (pool at 8CE80000 inside stage) | A2 K-UI refusal (not run); B1 hang; pool-watch run: lease starves pool (short 178,272 B) -> shelved 7 Dec; K-UI refuses, Off plays | lease starves pool (and stage placement) | cdda-data-word-round-2.md:154-159; cdda-sakatsuku-b1-delivery.md:3-7; cdda-sakatsuku-pool-watch-delivery.md:134-152; shelved.md:15 |
| Unreal Tournament US (4+) | data-word | Restarts after bootstrap; Off works | open, not run again | launcher copies game over the lease (Quake III's case) | cdda-data-word-round-2.md:160-161, 172-174; cdda-unreal-diagnosis.md:11-17; cdda-unreal-round-3-delivery.md:253 |
| Unreal Tournament PAL (4+) | UT round 1 (K-UI) | Low failure page (stack at top of RAM) | stack fix: RETURN at 2nd heap start; round 2: music through level change, slow, 0x30; round 3: several matches with music, one of 10 min. Music first heard on 3rd run, good on 4th | heap restart at level change (+ stack, free-check cost) | cdda-unreal-round-1-delivery.md:4-6, 64-77; cdda-unreal-stack.md:10-12; cdda-unreal-round-2.md:4-10; cdda-unreal-round-3-delivery.md:4-7, 168-184 |
| Heisei Mahjong J (4+) | D-1 D1 | Stops in first frame (0x100) | H1 (1 round): plays, choppy, ring dry 37 times in 71 s; next step a measurement - open | heap restart, then dry ring (bus contention, model) | cdda-d1-round.md:135-147; cdda-h1-result.md:38-42, 59-63, 92-101 |
| Speed Devils US (4+) | D-1 D2 | Stops after Sofdec intro (code 1) | S: menu, race hangs; RAM map run; 5b: races load, no music, garbled menu -> shelved 8 Dec | controller driver restart, then lease starves pool at a race, then SCI entries wiped at 2nd mode change | cdda-d1-round.md:137-148; cdda-d1-s-result.md:18-30; cdda-coverage-plan.md:32-49; cdda-speed-devils-5b-result.md:24-37; shelved.md:16 |
| Speed Devils PAL E (4+) | D-1 D2 | First run on S: menu, then black at race load | shelved with US | as US | cdda-d1-s-result.md:18-23; shelved.md:16 |

Admitted but not run on the console [doc]: Gundam BO Trial (cdda-b2-round-1.md:228 names only two rule-a discs that ran... Trial not reported); Motto Pro Yakyuu (admitted by rule a, then refused by pool rule; works Off) cdda-b2-round-1.md:55, 238-239, 248-249; L.O.L. and Yamazaki (offered by the proof, then refused before launch by other K-UI checks: 5.5 MB program, track map) cdda-data-word-round-2.md:162-164; Speed Devils J, Space Channel 5 J x2, UFC E and U x2 (D-1 records, unrun) cdda-d1-round.md:278-279, 297-298.
Route change, not a rule: US Toy Commander, plays 130 s, no dry (cdda-b2-round-1.md:219-220).

## 2. Rates [count]

27 discs admitted by a rule and run with CD music On (R1 12, data-word 11, UT round 1 1, D-1 3).

| Outcome | First run | Eventual |
|---|---:|---:|
| Music played | 8 | 11 (+ Monaco, UT PAL, Heisei) |
| Ran, asked for no CD track (music unknown) | 9 | 10 (+ Kanon) |
| Silent: no two stream ports | 1 | 1 |
| Stopped / restarted / hung | 9 | 0 |
| Shelved | - | 4 (Sakatsuku 1, 2; Speed Devils US, E) |
| Open, no further run | - | 1 (UT US) |

- Of the 17 that asked for music (27 less the 10 that asked none): 8 played first time (47%), 11 eventually (65%); of the 11, Heisei still runs dry (not "covered" by the plan's definition, cdda-coverage-plan.md:150-153). 1 silent (ports), 4 shelved, 1 open.
- Of the 27: 8 (30%) music at first run; 11 (41%) eventually.
- Fix rounds to music for the 3 rescued: Heisei 1 (H1), Monaco 3 (one a diagnostic) + 1 for the picture, UT PAL 3 (music on the 2nd fix round, good on the 3rd). Kanon took 4 runs to start (3 diagnostics + 1 fix) and then asked no music. Shelved after: Sakatsuku 2 runs after the first (B1, pool watch; A2 not run), Speed Devils US 3 (S, RAM map, 5b).
- Every disc that played at its first run carries MANATEE (Toy Racer: both drivers, game took neither channel) [doc, tally.txt section 8 driver column].
- Causes of the 9 first-run stops: heap/driver restart 3 (Heisei, UT PAL partly, SD US); lease starves pool 3 (Sakatsuku x2, SD E on S - plus SD US after S); fails with Off too 2 (Kanon, Monaco); launcher over the lease 1 (UT US); UT PAL's first stop was the stack at top of RAM (other).
- Further console runs per first-run stop: Kanon 4, Monaco 3, UT PAL 3, SD US 3, Sakatsuku 2 (both discs in the same runs), Heisei 1, UT US 0, SD E 0 (shelved with US). 16 runs over the 9 stops; 3 of the 9 ended with music, 1 started with no music asked, 4 shelved, 1 open.

## 3. Group A sweep (Stage 1a) and later group-A runs

4 Dec first sitting [doc cdda-background-test-102.md:362-377; cdda-coverage-plan.md:303-311]: play 4 (F1 WGP US, F1 WGP II PAL, Jah-Mong, Zusar Vasar); silent ports 1 (Coaster Works US); no CD asked 1 (Kitahe, screen fault open); fail with Off too 4 (Dorimaga GD 1, DreamOn 4, Generator, Panzer Front; cdda-coverage-plan.md:624-628); launched, no report 1 (Spec Ops US).
Later: Spec Ops US - H1 plays, music cut by AUDIO64 history (61 guards lost) -> fix A: clean, 1 guard in 295 s; covered (cdda-fix-a-result.md:4, 21, 65-71). Sengoku Turb F.I.D - H2-A run: page 0x100 when its menu starts a part: disc of several programs (cdda-h2a-result.md:17-22). Rayblade (game) - H2-A: no page, 0 PLAY (cdda-h2a-result.md:13, 38).
Sweep rate [count]: of 13 group-A discs first run since Test 102 (11 + Sengoku, Rayblade), 4 played at first run; 5 eventually (Spec Ops after 2 rounds).

## 4. Group A standing now (114 discs, 9 Dec, tally.txt section 1 and 8)

4+ tracks (64) [count, from cdda-coverage-plan.md:313-325 updated with sections 1-3 here]:

| Standing | 4+ discs |
|---|---:|
| Play (heard / reported) | 24 (13 of the old 45 + 11 newly admitted) |
| Regional copies and trials of games that play, not run | 10 |
| Silent: no two stream ports (3 run, 4 not; + Boku no Tennis run) | 8 |
| Asked for no CD music (Maken X x3, Kitahe, Seimataisen) | 5 |
| On own adapters (MDK2 x2) | 2 |
| Fail on every reader / CD music Off too (3 demo discs, Panzer Front, Quake III x2, Smash Pack) | 7 |
| Disc of several programs (Sengoku Turb) | 1 |
| Shelved (Speed Devils E, J, U; J not run) | 3 |
| Refused before launch by other K-UI checks (L.O.L., Yamazaki) | 2 |
| Open: restart (UT US) | 1 |
| Not tried (Toy Ranger) | 1 |
| Total | 64 |

1-3 tracks (30) and short (20): none heard playing. Run with no CD asked: 10 (Close To, Donald Duck, Kanon, Lodoss J, Yume; Doraemon, Gundam BO, Rayblade, Rayblade Trial, Tantei). Earlier records: Nasubi no Heya played 1.5 s and slow (Test 88, coverage-plan:289-290); Shadowman and The Nomad Soul (Omikron) made no CD play where the owner played them (coverage-plan:145-147). Not run: the rest, including Space Channel 5 x2, UFC x3, Gundam BO Trial.

## 5. Discs heard playing today (24)

The eleven of 4 Dec (coverage-plan:105-109): POD SpeedZone, ChuChu Rocket, KOF Dream Match 1999, Mr. Driller, Tetsuman, Sega GT, Toy Commander PAL, F1 WGP (US), F1 WGP II (PAL), Jah-Mong, Zusar Vasar.
Since: Toy Commander US (b2-round-1:219-220), Toy Racer PAL (221-222), Giga Wing E/J T1208M/U (225-227), F1 WGP J V2.002 (242-243), Giga Wing J 6107358, Shin Honkaku Hanafuda, POD 2 (data-word-round-2:147-150), Monaco GP2 PAL (hook-putback:519-527; report CD rows nonzero; by ear not stated), Unreal Tournament PAL (unreal-round-3-delivery:168-184), Spec Ops US (fix-a-result:12-24, 65-71), Heisei Mahjong J (h1-result:38-42; choppy, ring dry 37 in 71 s - not covered).
= 11 + 13 = 24. Strictly "covered" (heard, no dry): 22 (excludes Heisei; Monaco by report only) [inference from coverage-plan:150-153].

## 6. Could not settle
- Monaco: no record says the music was heard by ear; the report shows CD music activity.
- Whether Rayblade restarted through H2-A; whether Kanon/Seimataisen/etc. use CD music later in play.
- Gundam BO Trial: no record of a run found.
- UT US: no run since 6 Dec; K-UI still offers it [doc tally section 8 lists it in A]; on the console it would restart [inference from the diagnosis].
