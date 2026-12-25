<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: what is left after the 24 December batch

Written 24 December 2026 (CST), for the owner's question: "Well what's wrong with the remaining ~50-60 discs when
we're done here? Do they have to be studied individually? Can they be specc'd here individually and I just test them,
painfully one by one, when they're all built?"

**Brought up to date 25 December 2026.** Every cause has a study page now, and each was read a second time. It is all
computer work. Nothing new has run on a console.

Sources: the study pages linked in the rows, [the per-game triage](cdda-per-game-triage.md) and its
[table](evidence/cdda-per-game-triage/outputs/triage.tsv), [accepted-progress.md](accepted-progress.md) and
[shelved.md](shelved.md). Discs are counted by version: 183 have four or more CD audio tracks. In 14 of those the
start program never asks for one ([study](cdda-dreamcast-browser-study.md), section 7).

## The count

| | Discs |
|---|---:|
| Done: 95 by the owner's own runs, 17 copies of heard games (expected to play, not run) | 112 |
| In the batch of 24 December: Looney Tunes 1, round B1's six, round B2's seven, Deep Fighter 4, Virtual-On 2, Yamazaki, Cleopatra Fortune | 22 |
| **Left after it, if all 22 work** | **49** |

| Where the 49 stand | Discs |
|---|---:|
| Fix being built now | 27 |
| Fix known, not built: Guilty Gear X and its sample (they wait for a launch), Speed Devils Online (Europe; it needs files) | 3 |
| Not worth a build, or no fix yet: What's Shenmue, Idol Janshi | 2 |
| Not a CD music fault (section C) | 17 |

Speed Devils Online (US) is one more disc, outside the 183 and the 49. Its fix is being built too.

## The short answers

- **What is wrong:** 14 causes, not 49, and Idol Janshi apart.
- **What the owner decided on 24 December:** build every fix that needs no launch first, and "One shared file" for Star
  Gladiator 2, its trial and both Plasma Swords.
- **What comes:** one K-UI and one ZIP with all of these fixes and Cleopatra Fortune's. It is not finished.
- **How to test:** one disc for each game first, and its other versions only after that one plays. That is about 14 first
  launches by cause instead of 49.
- **Yield** [estimate]: the pages' own odds add up to about 15 of the 27. About half of new discs play at their first
  run [record: base-rates].

## A. Its own fix (13 discs, 7 causes)

All 13 are **being built**. "Odds" is the estimate that the first launch plays with music. Cause 8 moved to section C.
The other causes keep their numbers.

| Cause | Discs | What is wrong | The fix | Odds [estimate] |
|---|---:|---|---|---|
| 1 ([study](cdda-nine-mb-programs-study.md)) | 4 | **Star Gladiator 2 trial and Star Gladiator 2 (J), Plasma Sword (E, U).** The trial played on 19 December. Star Gladiator 2 freezes after the Capcom logo; the cause is not known. Plasma Sword (U) is in too many pieces on the card. Plasma Sword (E) starts its memory twice | One shared reader file `m`, which replaces the old one. Its report says where a frozen game stands | Trial 0.9; Plasma Sword (U) 0.5, (E) 0.4, or 0.75 once the U plays; Star Gladiator 2 0.25 |
| 2 ([study](cdda-4-wheel-thunder-study.md)) | 2 | **4 Wheel Thunder (E, U).** The file ends in 32 KB that the game never uses, so K-UI cannot tell where the program stops | Three K-UI rows for each disc; the everyday reader stays | U 0.65; E 0.9 if the U plays |
| 3 ([study](cdda-v-rally-study.md)) | 2 | **Test Drive V-Rally (U), V-Rally 2 EE (E).** The game hands out all memory itself, so there is no place for the reader | Reader file `vr` makes a place: less work room for memory cards | 0.5; 0.65 once a round B1 game plays |
| 4 ([study](cdda-hidden-start-study.md)) | 2 | **Marionette Handler (J), Seventh Cross Evolution (U).** Each mixes library parts in a way K-UI does not know, and each has a second fault behind that | Reader file `w`, and one K-UI row for each | Marionette Handler 0.55 to 0.6; Seventh Cross 0.65 |
| 5 ([study](cdda-stunt-gp-study.md)) | 1 | **Stunt GP (E).** Three refusals. New: its two controller buffers overlap | Seven small changes, in the shared file of game rows | 0.6 |
| 6 ([study](cdda-rogue-spear-study.md)) | 1 | **Rogue Spear (E).** A launcher copies the game over the reader. The game then reloads itself before every mission | Reader file `r`: starts the game directly and carries the changes into each fresh copy | Menus 0.6 to 0.7; a mission 0.4 |
| 7 ([study](cdda-shutokou-trial-study.md)) | 1 | **Shutokou Battle trial (J).** It holds its start-up code twice, and the second copy runs after every race. With CD music Off it was K-UI's own refusal, not a fault of the game | Reader file `t`, and its old K-UI row back | 0.55; 0.65 once Tokyo Xtreme Racer (U) plays |

## B. Shelved before, or thought to lack a piece (19 discs, 7 causes and Idol Janshi)

14 of the 19 are **being built** (causes 9, 10, 12, 14 and 15).

| Cause | Discs | What is wrong | The fix and its state | Odds [estimate] |
|---|---:|---|---|---|
| 9 ([study](cdda-sound-memory-games-study.md)) | 5 | **Roadsters (E, U), Centipede (U), Hydro Thunder (E, U).** They load sound files straight into sound memory, and the reader refuses that | Being built: reader file `sm`. The game's own loading routine goes through main memory instead | Hydro Thunder (E) 0.6 to 0.65, (U) 0.5; Centipede 0.5 to 0.55; Roadsters 0.25 to 0.35 each |
| 10 ([study](cdda-large-programs-study.md)) | 4 | **Incoming (E, U), L.O.L., Expendable (J).** None is too large. K-UI could not hold two of the games whole to check them. One block in Expendable misses by 160 bytes beside the small reader | Being built: K-UI checks them in pieces. Incoming and Expendable are in the shared file of game rows; L.O.L. keeps the everyday reader | Expendable 0.7; Incoming (U) 0.6, (E) 0.9 if the U plays; L.O.L. 0.5 |
| 11 ([study](cdda-unknown-sound-driver-study.md)) | 3 | **Guilty Gear X and its sample, What's Shenmue.** Guilty Gear X fails for four reasons in a row: controllers, its own memory manager, the sound driver, and the form of its music request | **Not built.** Guilty Gear X waits for Tokyo Xtreme Racer (U) and TrickStyle (U), the sample comes after it. What's Shenmue is not worth a build | Guilty Gear X 0.4; 0.5 to 0.6 once round B1's form works |
| None (same study) | 1 | **Idol Janshi.** It was under cause 11 by mistake. It uses a sound driver the reader knows. K-UI finds no memory pool in it | **Not built.** It belongs to the games that need a home for the reader outside the pool | None given |
| 12 ([study](cdda-speed-devils-music-study.md)) | 3 | **Speed Devils (E, J, U).** The music repair is in the everyday reader since. The menu pictures are garbled because a 128 KB block no longer fits | Being built: rows in the shared file of game rows | U 0.8; E and J 0.75 each, 0.9 once the U plays |
| 13 ([study](cdda-speed-devils-online-study.md)) | 1 | **Speed Devils Online (E).** A launcher copies the real game over the reader. The U has the same fault | K-UI starts the game itself. U: being built. E: **not built**, it needs its `SDO.BIN` and `GINSU.INI` | U: a race with music 0.45, 0.6 if the files show that all fits; E 0.9 if the U plays |
| 14 ([study](cdda-jet-coaster-dream-2-study.md)) | 1 | **Jet Coaster Dream 2.** The reader does cause the missing picture: the block for the drawing lists misses by 16,736 bytes. It is not the cable | Being built: one number, in the shared file of game rows | 0.85 |
| 15 ([study](cdda-freestyle-study.md)) | 1 | **Freestyle Scooter.** At every screen refresh it writes a zero into the memory where every reader lives | Being built: that write is switched off, in the shared file of game rows | 0.7 |

## C. Not a CD music fault (17 discs)

| Discs | What is wrong |
|---:|---|
| 10 | Demo and magazine discs whose menu starts other programs: Sengoku Turb F.I.D., DreamOn 1 and HW2, Dreamcast Express Extra, Dreamcast Generator (J), Dreamcast Magazine 3, 5 and 8, Visual Park, and Dreamcast Browser 2.62 (U), which was cause 8. The browser never asks for a CD track, so no build is worth it ([study](cdda-dreamcast-browser-study.md)) |
| 6 | They fail with CD music Off too: Quake III (E, U), Panzer Front, DreamOn 4, Dreamcast Magazine 1, Dreamcast Generator (U) |
| 1 | Sega Smash Pack plays on its own files already |

## The batch itself: where each piece stands

| Piece | Discs | State on 25 December | What it waits for |
|---|---:|---|---|
| Looney Tunes ([record](cdda-looney-tunes-run-delivery.md)) | 1 | ZIP sent | one launch |
| Deep Fighter ([record](cdda-deep-fighter-run-reader.md)) | 4 | ZIP sent; it does not bring music yet | one launch, then its own memory map |
| The six refused games, round B1 ([record](cdda-b1-delivery.md)) | 6 | ZIP sent | six launches |
| The next seven, round B2 ([study](cdda-b2-seven-games-study.md)) | 7 | specced | B1 working, and a memory map of each disc (three first, one for each game group) |
| Virtual-On, US and Japan ([study](cdda-virtual-on-study.md)) | 2 | specced | B1 working, and one memory map of the Japanese disc |
| Yamazaki ([record](cdda-yamazaki-delivery.md)) | 1 | ZIP sent | one launch |
| Cleopatra Fortune ([study](cdda-cleopatra-study.md), [build](evidence/cdda-cleopatra-build/README.md)) | 1 | reader `2109d2a0ef78` built and read (25 December); not in a K-UI yet | the next K-UI and ZIP, then one launch |

## The order of launches

One launch for each disc, and no repeat.

1. **What the owner already has:** Looney Tunes, Deep Fighter, and round B1's six. Tokyo Xtreme Racer (U) and TrickStyle
   (U) answer the most for the others. Then Yamazaki.
2. **The next ZIP, discs that wait for nothing:**
   - Cleopatra Fortune, Jet Coaster Dream 2, Freestyle Scooter, Stunt GP, Speed Devils (U), 4 Wheel Thunder (U).
   - Incoming (U), with the console's language on English, Expendable (J) and L.O.L.
   - The Star Gladiator 2 trial and Star Gladiator 2.
   - Marionette Handler and Seventh Cross Evolution. Marionette Handler and the Shutokou Battle trial lean on the same
     piece, which no console report has shown at work. Launch one of them first.
   - **Hydro Thunder (E) first and alone** in its group. If it stops before its title, Hydro Thunder (U), Centipede and
     both Roadsters wait.
3. **The next ZIP, discs that wait for a result or a file:**
   - Shutokou Battle trial: best after Tokyo Xtreme Racer (U).
   - Rogue Spear, Test Drive V-Rally: after round B1's first result.
   - Plasma Sword (U): after Yamazaki. Before it, copy track 3 (33.6 MB) again while the old file is still there.
   - Speed Devils Online (U): only after the files of the European disc have been read.
4. **Other versions, only if the first one plays:** Speed Devils (E, J), 4 Wheel Thunder (E), Incoming (E), Plasma
   Sword (E), V-Rally 2 (E).
5. **Later builds:** Guilty Gear X, if Tokyo Xtreme Racer (U) or TrickStyle (U) plays. Round B2 and Virtual-On, after
   B1 plays, with their memory maps: each is 10 to 15 minutes of play and of little use if B1's form fails.

## Not established

- The odds. They are estimates from reading and host runs, and guesses from earlier first runs.
- Why Star Gladiator 2 freezes, and why Roadsters rebooted.
- Whether a fix works on the console. None of the new ones has run there.
