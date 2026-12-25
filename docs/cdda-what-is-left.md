<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: what is left after the 24 December batch

Written 24 December 2026 (CST), for the owner's question: "Well what's wrong with the remaining ~50-60 discs when
we're done here? Do they have to be studied individually? Can they be specc'd here individually and I just test them,
painfully one by one, when they're all built?" Documentation only. Nothing here was started.

Sources: [the per-game triage](cdda-per-game-triage.md) and its
[table](evidence/cdda-per-game-triage/outputs/triage.tsv), [accepted-progress.md](accepted-progress.md),
[shelved.md](shelved.md), and the records named in the rows. Discs are counted by version: 183 have a real CD
soundtrack.

## The count

| | Discs |
|---|---:|
| Done: 95 by the owner's own runs, 17 copies of heard games (expected to play, not run) | 112 |
| In this batch: Looney Tunes 1, round B1's six, round B2's seven, Deep Fighter 4, Virtual-On 2, Yamazaki, Cleopatra Fortune | 22 |
| **Left after it, if all 22 work** | **49** |

About half of new discs play at their first run [record: base-rates], so fewer than 22 is likely.

## The short answers

- **What is wrong:** about 15 causes, not 49.
- **Studied one by one?** By cause. Versions of one game share a fix, and some games share a cause.
- **Specced and built here, tested at the end?** The studies can all be written here. Building everything before any
  test is not recommended:
  - Many fixes stand on the same new piece. Round B1's place outside the game's memory carries B2, Virtual-On and
    V-Rally 2. If B1 fails, work built on it is lost.
  - With half of first runs failing, a long list of failures would not show which share a cause.
  - Some causes need one launch before a build can start (a RAM map, a report file).
- **Recommended:** write the studies here, build one cause at a time, test one disc per cause, and run its other
  versions only after the first one plays. That is about 15 first launches instead of 49.
- **Yield** [estimate]: about 10 of the 49.

## A. Its own fix (14 discs, 8 causes)

| Cause | Discs | What is wrong | First step |
|---|---:|---|---|
| 1 | 4 | **Star Gladiator 2 trial and Star Gladiator 2 (J), Plasma Sword (E, U).** 9 MB programs; the game's memory pool starts inside the program. Reader M handles it. **The trial played with music on 19 December** ([runs](cdda-all-tests-19dec.md)); M is not accepted. Star Gladiator 2 (J) freezes after the Capcom logo ([diagnosis](cdda-sg2-capcom-freeze-diagnosis.md)); Plasma Sword (U) is in too many pieces on the card; Plasma Sword (E) needs one more row ([read](cdda-plasma-sword-e-read.md)) | From the owner: the Advanced CRC scan of Star Gladiator 2 (J), then a fresh copy of Plasma Sword (U) |
| 2 | 2 | **4 Wheel Thunder (E, U).** K-UI cannot tell where the program ends; its controller set-up and exits are new kinds too | One study for both |
| 3 | 2 | **Test Drive V-Rally (U), V-Rally 2 EE (E).** They need a place for the reader. V-Rally's map showed none ([map round](cdda-b1-map-round.md)); V-Rally 2's photo is missing | V-Rally 2: the map photo. V-Rally: a way to make room, after B1 |
| 4 | 2 | **Marionette Handler (J), Seventh Cross Evolution (U).** K-UI cannot follow the way to the controller start-up | One study for both |
| 5 | 1 | **Stunt GP (E).** The memory pool K-UI finds takes in program data | A study |
| 6 | 1 | **Rogue Spear (E).** Its game program uses a memory allocator K-UI does not know, behind a launcher, with 98 tracks ([A1 spec](cdda-a1-direct-start-spec.md)) | A study |
| 7 | 1 | **Shutokou Battle trial (J).** Its row is built and switched off at the owner's word; the owner also found it does not work with CD music Off | The owner's word to look again |
| 8 | 1 | **Dreamcast Browser 2.62 (U).** Its controller set-up and start-up do not match any known form | A study, last |

## B. Shelved, or the reader lacks a piece (19 discs, 7 causes)

None of these is started without the owner's word ([shelved.md](shelved.md)).

| Cause | Discs | What is wrong | First step |
|---|---:|---|---|
| 9 | 5 | **Roadsters (E, U), Centipede (U), Hydro Thunder (E, U).** The game has the disc loaded straight into sound memory. The reader's read for that rebooted Roadsters | STREAM.TXT from one Roadsters launch on that reader |
| 10 | 4 | **Incoming (E, U), L.O.L., Expendable (J).** The program is so large that the reader has no room | A study of a smaller reader; low odds |
| 11 | 4 | **Guilty Gear X and its sample, What's Shenmue, Idol Janshi.** Sound or memory code the reader does not know | One study for the sound driver the first three share |
| 12 | 3 | **Speed Devils (E, J, U).** Its second mode change wipes two of the reader's entries. The repair has since been built and accepted for Monaco; the menu pictures were garbled, cause not shown | Try the repair here |
| 13 | 1 | **Speed Devils Online.** Slow, then a crash at the start screen | One launch with CD music Off |
| 14 | 1 | **Jet Coaster Dream 2.** Its music plays; no picture on the owner's cable | One launch with CD music Off on the same cable |
| 15 | 1 | **Freestyle Scooter.** Does not start on any route; its start-up clears the memory every reader lives in | A filmed launch |

## C. Not a CD music fault (16 discs)

| Discs | What is wrong |
|---:|---|
| 9 | Demo and magazine discs whose menu starts other programs: Sengoku Turb F.I.D., DreamOn 1 and HW2, Dreamcast Express Extra, Dreamcast Generator (J), Dreamcast Magazine 3, 5 and 8, Visual Park |
| 6 | They fail with CD music Off too: Quake III (E, U), Panzer Front, DreamOn 4, Dreamcast Magazine 1, Dreamcast Generator (U) |
| 1 | Sega Smash Pack plays on its own files already |

## The batch itself: where each piece stands

| Piece | Discs | State on 24 December | What it waits for |
|---|---:|---|---|
| Looney Tunes ([record](cdda-looney-tunes-run-delivery.md)) | 1 | ZIP sent | one launch |
| Deep Fighter ([record](cdda-deep-fighter-run-reader.md)) | 4 | ZIP sent; it does not bring music yet | one launch, then its own memory map |
| The six refused games, round B1 ([record](cdda-b1-delivery.md)) | 6 | ZIP sent | six launches |
| The next seven, round B2 ([study](cdda-b2-seven-games-study.md)) | 7 | specced | B1 working, and a memory map of each disc (three first, one for each game group) |
| Virtual-On, US and Japan ([study](cdda-virtual-on-study.md)) | 2 | specced | B1 working, and one memory map of the Japanese disc |
| Yamazaki ([record](cdda-yamazaki-delivery.md)) | 1 | ZIP sent | one launch |
| Cleopatra Fortune ([study](cdda-cleopatra-study.md)) | 1 | specced | nothing: a larger build (a new controller driver), then one launch |

## A sensible order, when the owner wants it

1. The owner's launches: Looney Tunes and Deep Fighter, then round B1's six.
2. **Yamazaki.** Built and sent on 24 December ([record](cdda-yamazaki-delivery.md)). It does not need B1 to work.
3. **After B1 plays:** the memory maps of B2's discs and Virtual-On (J), then one build, which the nine can share. The
   maps can be taken earlier, but each is 10 to 15 minutes of play and is of little use if B1's form fails.
4. **Cleopatra Fortune.** Seven commits, for one disc with 37 tracks. The most work of the batch for each disc.
5. Then the 49: cause 12 (Speed Devils ×3), whose missing piece now exists; cause 9 (the sound-memory read), one cause
   for five discs; causes 2, 4, 5 and 6 as paper studies, which need no launch; cause 3 after B1.

Builds from these specs: Opus, high effort. The map ZIP and all packing: Opus, medium. Ultracode off, except for a paper
study of several causes at once.

## Not established

- The odds. They are guesses from earlier first runs.
- Whether games that share a cause here share a fix. A study says that.
