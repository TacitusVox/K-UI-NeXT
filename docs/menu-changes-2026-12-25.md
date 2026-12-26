# K-UI menus: what changed on 24 and 25 December 2026

This is the record of the menu work that followed the
[review of 24 December](evidence/gui-review-2026-12-24/README.md). What the owner approved
is in [the menu work list](menu-work-list.md).

**Status.** 116 commits change the program or its tests, one change each, since the
reviewed source; the thread's branch holds them up to `ec989550`. Checked on a PC only:
the complete test suites, the 582 reference pictures of the menu pages, and a Dreamcast
build that fits (4,044,732 of 4,194,304 bytes of file, 8,063,268 of 8,388,608 bytes of
memory). Nothing here has run on a console, and no K-UI with these changes has been
built for delivery. The game readers' inputs are unchanged.

## New functions

| Where | What it does | Notes |
| --- | --- | --- |
| Games, START, "Scan games" | One scan replaces "Scan box art" and "Scan from internet". It reads the folders, then each disc's own art and title, then downloads what is missing | Without a connection it finishes the discs and says so |
| the same, "Scan for" | "New or unfinished" skips the games an earlier scan finished, so it also continues a stopped scan | The list is `/KUI/media/scanned.idx`; an older K-UI ignores it |
| the same, "Connection" | "Off" reads the discs and downloads nothing | |
| A scan or Retry | Goes on past a failed download, an unreadable game and a game or folder that is gone; each gets a row in the results | It still ends after a card failure |
| Home, X on Games | Opens the launch page of the game that was highlighted last, also after a restart | A starts it, as always |
| Launch page, X | Opens the game's manual | |
| Games, START, "Delete this game" | Deletes the one folder that holds the highlighted game, after showing how much it holds | Saves, box art and settings stay. Disc sets, loose images and folders with anything else in them are refused |
| "Card space", in Games, START, and in File Manager, X | Measures the folder that is shown and lists its 64 largest items, largest first. A marks, X shows only the marked ones and asks, A deletes them in one job, B goes back | Each item is compared with the card again right before it goes; one that changed stays whole. Nothing in the top folder of the card, neither file K-UI needs to start, and no save folder can be marked. See [Card space](files.md#card-space) |
| File Manager, LEFT and RIGHT | Turn a page | |
| File Manager, top of the page | Shows the free space; copying shows how much is done | |
| File Manager, folders that hold saves | A second question before they are deleted, moved or renamed | File Manager only, not FTP |
| Music, A on your own song | Plays on through its folder: in order, shuffled or repeat one; L and R step in it | There is a silence between songs while the card is read. See [playing a folder](music-folder.md) |

## Speed

Counts from a PC with the production code. They are not times on a console.

| What | Before | After |
| --- | --- | --- |
| Menu at rest: full repaints in ten seconds | 250 | 10 |
| Drawing ten pages once, SH-4 instructions | 28.7 million | 16.0 million |
| Safe area picture squeeze of 16 pixels, SH-4 instructions | 3.6 million | 1.5 million |
| First library scan, 1,000 folders, card reads, FAT32 / exFAT | 409,311 / 467,287 | 9,309 / 12,435 |
| Refresh library, 1,000 folders, card reads, FAT32 / exFAT | 442,530 / 502,892 | 68,288 / 75,981 |
| Opening the saved list of 1,000 games, PC instructions | 61.0 million | 24.5 million |
| Search and back to the full list, 1,000 games, PC instructions | 29.6 million | 7.0 million |
| A on a three-track game among 300 folders, card reads, FAT32 | 643 | 71 |
| Hover clip: card sectors before its first picture | 707 | 78 |
| File Manager, counting 1,000 game folders, card reads, FAT32 / exFAT | 144,311 / 162,733 | 1,672 / 1,830 |
| Virtual VMU list with 1,000 box-art records, card reads, FAT32 | 155,362 | 1,973 |
| Finding the number of the next saved report among 300, card reads, exFAT | 10,464 | 415 |

Also: a page turn paints the new page once instead of the old page under WORKING first; a
held direction shows every page that arrives; the covers of the neighbouring pages load
while a page rests; a file change outside `/Games` no longer makes Games read the card
again; a card without favorites or renamed games keeps 232 KB more memory free.

## Faults repaired

- A stereo song could abort K-UI as it started.
- A folder with more than 1,024 items blamed the card, and one overfull folder kept the
  whole library from opening.
- One damaged cover file dropped the Games session.
- One failed song read ended or narrowed the music; now it is tried again.
- One press of B could count twice while a direction was held, and a button could act on
  the next row instead of the one on screen.
- A manual page too large for free memory ended the manual; now it opens more slowly.
- A completely full log saved stray bytes at its end.
- Notices that were cut off, hidden behind the footer line, or blamed the wrong thing.

## What to look at on the console

In this order; the first five matter most. Use copies of games for the two deletes.

1. The full card: how long Refresh library and a scan of all games take.
2. A scan with the cable out: it reaches the last game and shows how many files still need
   a connection. Then stop a scan with B and start "New or unfinished".
3. Games, page turns with L and R while a hover clip plays, and a held direction in each
   layout.
4. "Delete this game" and "Card space": first B, then A. Then look at the Games list, the free
   space and the game's save.
5. A music folder: the silence between two songs, and whether covers and clips in Games
   wait while the next song loads.
6. Home, X straight after a restart; X on the launch page for a game with a manual, B, A.
7. File Manager on the large exFAT card: does it take noticeably longer to open? The free
   space is now measured first.
8. Saving a long log while music plays: any gap in the sound?
9. The analog stick gives one direction at a time now: how does it feel?

## Questions for the owner

| Question | What it does now |
| --- | --- |
| Should "Scan for" start at "New or unfinished"? | It starts at "All of /Games". That is slower, but asks again for media that was not available last time |
| Should A on Home say when the last game is gone? | X says so. A opens Games and highlights the first row without a word |
| Should FTP also ask before it deletes the save folders? | It does not |
| Should a clip that failed for lack of memory be tried again by "New or unfinished"? | It counts as finished |
| Should an empty "New or unfinished" scan keep the last report? | It replaces it with an empty one |
| Hidden files in a game's folder: should "Delete this game" refuse then? | They are counted on the question and go with the game. A hidden folder makes it refuse |
| Should the next boot disc get the one-direction stick too? | It would, with the next disc build |
| After four failed song reads in a row, should K-UI try again later by itself? | It waits for L, R, Clear cache or a settings change |

Smaller choices of wording are in the commit messages.

## Found, not repaired

- When memory runs out while the newer of the two files with renamed games and custom art
  is read, the older one is loaded without a word, and the next save can overwrite the
  newer titles. This is older than the work of these two days.
- A subfolder with more than 512 disc images may still keep `/Games` from opening. One
  reviewer's claim; not confirmed.
- A cover the owner assigned by hand that is missing or damaged still ends the Games
  session on each visit to that game.
- A second large song chosen by hand is refused while a large one plays ("Not enough cache
  space"). Folder playback does not have this limit.
- After a disc set's Disc 1 is deleted, a scan with an old list still ends at Disc 2.
- "Delete this game": B pressed at the moment after A on the question stops it, as it should, but
  the message then says "The item or card changed. Review it again." Nothing is deleted. Read in
  the source, not tried.
- A File Manager job that is stopped before it begins leaves the page without rows. It says
  "Stopped before listing; press R to list this folder again." This is older than this work.

## Recommended, not built

Of eighteen harder changes from the review, the eight with the most to gain were made. The
others were left out to save effort, some also for the reason given.

| Change | Finding | Why it was left |
| --- | --- | --- |
| Deleting a game folder in about a tenth of the time (50 games: an estimated 1 to 2 minutes instead of 8 to 18) | TOOLS-H5 | Changes a setting of the card driver that every part of K-UI shares (`config/ffconf.h`) |
| File Manager scrolls without reading the folder again for every eight rows | TOOLS-H3 | Helps mostly in folders with several hundred items |
| Games updates its list in place after a delete instead of reading `/Games` again (about 2 minutes for 1,000 games) | STORE-U9 | Large change |
| A stopped background scan keeps what it has found | SCAN-H4 | The kept part could go stale |
| 512 instead of 400 sectors kept during a scan | SCAN-H7 | 58 KB more memory; helps only near 1,000 games |
| Fewer progress notes on the card during a scan | SCAN-H5 | They show where a failed scan stopped |
| The highlighted game is saved with fewer card operations | STORE-H2, SCAN-H10 | Lower gain |
| An idle check does not wait for the card | FRAME-H3 | Lower gain; changes how two parts of K-UI share the card |
| No repaint during launch preparation when nothing changed | FRAME-H2 | Lower gain |
| The page under a full-width question is not drawn | DRAW-H8 | Lower gain |
| The full-screen preview uploads only the picture | ART-H13 | Lower gain |
| "Games using this card" without a full scan | TOOLS-B2 | Lower gain |

## On the console, 25 December 2026

The owner wrote on the evening of 25 December in Chicago (26 December UTC, the date the code
comments, the commits and the folder `resources/incoming/2026-12-26` carry).

The owner copied `KUI-CD-Music-All-Fixes-25DEC2026-0439-CST-e842d183f6c4.zip` and went through
the nine points of "What to look at on the console" [console, the owner's report; no log file]:

- "The menus are MUCH more responsive." "It's a LOT smoother now!" "One through nine look great!
  ... No noticed issues and everything is as described."
- "It took less than 3 seconds to scan ~35 games for me."
- Sega Rally started as before. Virtua Cop 2 has not been run on this K-UI yet; the owner will run
  it with the 36 discs of the CD music round.

Not timed: the card held about 35 games, not the full card the first point asked for.

**The owner's answers to the questions above.** The owner numbered seven answers for eight
questions; they are matched here by what each says, and the fourth question has no answer.

| Question | Answer (owner) | What follows |
|---|---|---|
| "Scan for" starts at "New or unfinished"? | "Scan should start at New or Unfinished" | to build |
| A on Home says when the last game is gone? | "It'd be a nice addition, yeah" | to build |
| FTP asks before it deletes the save folders? | "I don't need FTP to do that." | stays |
| A clip that failed for lack of memory is tried again? | no answer | stays: it counts as finished |
| An empty "New or unfinished" scan keeps the last report? | "Do not keep the last report in this instance. Only completed scans" | read as: stays, the new report replaces the old one |
| Hidden files in a game's folder | "Fine with the default behavior" | stays |
| The next boot disc gets the one-direction stick? | "Yeah do that for the boot disc" | to build, with the disc |
| After four failed song reads, try again later? | "K-UI should not try again" | stays |

On "Recommended, not built" below: "I like all those recommended features but let's put a pin in
it until next reset."

## Asked for on 25 December

| What | The owner's words | State |
|---|---|---|
| Games, START: "Refresh library" above the scan row | "I'd prefer \"Refresh Library\" be above \"Scan Games\"" | built, `3fd6fdf8` |
| A better name for "Scan games" | "\"Scan the internet or locally for game content\" perhaps? Might be too wordy" | built, `dabe1778`: the row is "Get game art and info", its hint "Scans the discs, then the internet, for game content." |
| "Developer tests" last, "Delete this game" right above it | "I don't want it to be one of the first choices you see"; not last, because Up from the first row lands on the last | built, `3fd6fdf8` |
| "Scan for" starts at "New or unfinished" | "Scan should start at New or Unfinished" | built, `1ee95e26` |
| A on Home says when the last game is gone | "It'd be a nice addition, yeah" | built, `f1061ecb`; silent with a tab or search left from earlier, or with no game on the card |
| Six more menu songs | [the record](../resources/music/README.md) | built, `d4fd1f85`: in the NeXT soundtrack |
| The first song after a start is picked at random | "Having the same first song every boot is boring." | built, `2caa104d`: drawn from the chosen soundtrack with the clock and the timer; the rest follows in order |
| The one-direction stick on the boot disc | "Yeah do that for the boot disc" | not built; goes with step 2 of the disc |
| Four more pictures for boot disc 5, one picked at random | asked first what it costs in speed; see below | not built; the owner has not said which pictures |
| A scan that starts by itself | an idea, not a request: "I'd consider making the games scan automatic when you open \"games\", or even start the scan on boot before the screen is drawn" | not built; pinned with "Recommended, not built" |

The clip that failed for lack of memory: "I'm fine with that \"counts as finished\" answer." (owner, 25 December).

### K-UI `2caa104d983b`

Packaged as `KUI-Menu-Songs-25DEC2026-2137-CST-2caa104d983b.zip` (18,778,915 bytes, SHA-256
`619a7352c1b2cd735df3a4fb9e3785ce08839d2f2432dbaf2f523891375235f0`),
[the record](evidence/kui-menu-songs/README.md). `boot.kui` and `runtime.kui` are 4,113,552 bytes each, 916 more
than `e842d183f6c4` (4,112,636) and 80,752 below 4 MiB. Launch code, readers and routes are the ones of
`e842d183f6c4`. That ZIP was never sent: the same menus go out in K-UI `91586fca9239`, 26 December, with one new reader
file ([record](evidence/cdda-sg2-room-build/README.md)). Not run on a console yet.

**What more pictures cost on the disc.** The disc program already picks one picture by the clock
and unpacks only that one (115 ms [console, 25 Dec]), so the number of pictures does not change
that. Each picture makes the program longer, and the CD reads it at about 620 KiB/s [console].
The plan's figures (5.1 s with three pictures, 4.3 s with one) give about 1.9 s for each MB
[estimate].

| Choice | Program | From the disc's first read to K-UI [estimate] |
|---|---:|---|
| today's three | 912 KB | about 5.1 s |
| the four new ones in place of the three | about 965 KB | about 5.2 s |
| all seven | about 1,616 KB | about 6.4 s |

**The songs.** They are card files in `/KUI/apps/music/`, so K-UI's own file grows only by their
names. The card's music folder grows by 9.0 MB, and so does the K-UI folder on the disc. A song
is read whole into memory before it plays; the largest goes from 1,488,434 to 1,664,834 bytes.

## Before the next K-UI is built

Main has moved to `5bd21d3b` (the CD music line with the run readers), and the K-UI the owner
runs is `9697e21d4a05` from that line. Main and this branch both change
`src/dreamcast/main.c` and `src/apps/music.c`. A trial merge stops there: both sides change
the same part, Main to free the menu's songs before the launch of a large game, this branch
to play a folder of songs. So the next K-UI needs that merge, a look at how the two work
together, and the complete tests, as "One K-UI for every thread" in `AGENTS.md` says. This
branch is on the list in `docs/gui-lines.json`, so the check before any other thread's K-UI
delivery asks for it too.
