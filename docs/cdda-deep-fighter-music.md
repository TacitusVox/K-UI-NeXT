# Deep Fighter: when it plays CD music, and why the audio menu goes quiet

27 December 2026. A read of the US program (disc 1), for the owner's report: music was heard only in the audio menu, and after a game over not there either.
Nothing was built or changed. Tags: [program] read in the game's code; [run on the PC] the game's own routines run in a small simulator; [report] the console's saved report; [inference].

## Short answer

- **The early silence is the game's own.** The first missions ask for no CD music on disc 1. The music comes in later missions, at set moments [program].
- **The audio menu's silence after a game over can be made by the game's code alone**, with a drive that answers everything correctly [run on the PC]. In the US and German sessions the game asked for no play after the game-over tune, up to the save,
  and the reader had no fault noted [report]. That this is the path the owner met is an [inference].
- No fault of the reader was found. No fix is proposed.
- **The owner, the same day: "Count Deep Fighter done".**

## When the game asks for music

A track number in the program goes through a table (`8C175640`) to a track of disc 1 or disc 2, or to none [program]. Only disc 1's are listed.

| Moment | Disc 1 track |
|---|---|
| Audio menu, one second after the music slider moves | 14 |
| Game over | 13, 22 s, once |
| One of the two ends of a mission (`8C082210`) | 12, 7 s, once |
| 1st mission in the table | asks for a track that only disc 2 has: silence |
| 2nd mission | none, apart from the end tune |
| 3rd mission | 5, near a certain place |
| 4th mission | 6 |
| Later ones, for example 7th, 8th, 12th, 15th to 17th | 5, 6, 10, 11, 19 |

The missions are taken in the order of the table at `8C17BE94`; its last number rises from row to row. That this is the order of play is an [inference]. Some tracks are chosen while the game runs, so the list is not complete.

## The audio menu after a game over

The game keeps two notes: what its music is doing, and what it was doing when it was last paused. Moving the slider first calls "continue", which copies the second note over the first (`8C051646`). It does so even when nothing is paused.
If the music was playing at the last pause and was then stopped for good, "continue" brings back "playing" with nothing playing. Then [run on the PC, [scenes](evidence/cdda-deep-fighter-music/scenes.txt)]:

1. The first move of the slider starts nothing, however long one waits.
2. A second move starts a slow fade: the tune begins about 4 seconds after it.
3. A move within those 4 seconds starts the wait again, so playing with the slider can keep it silent.

Without such a pause the tune comes one second after a move, after a game over too. Mission music is not affected: a mission clears the note first.

A pause during the game-over tune is needed for this. The game has a screen that pauses the music and does not continue it itself (`8C0CD360`, called from the menus). That a game over leads there was not traced.

## The console's counts fit

"Paused 13 to 38 times" in [the console round](evidence/cdda-deep-fighter-build/README.md) are most likely the game's stop calls: it stops the music two or three times at every change of scene, and its stop reaches the reader as a pause [inference].
The music's level was full at the save [report]. The one overwritten edge is still not explained; it costs one short break.

## Not done

Only the US program was read, not the three European ones, and not disc 2. The simulator runs the music routines, not the game around them. No mission with music has been heard on the console.

## Check without a new build

In the audio menu after a game over: move the music slider one step, wait 5 seconds, move it one step again, and wait 10 seconds with hands off. If the tune then fades in, this is the cause.
