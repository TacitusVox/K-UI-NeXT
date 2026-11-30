K-UI Test 95 - the CD music reader: Toy Commander's music no longer dies

WHAT TEST 94 SHOWED (your report file of 30 November)
- The music came back after the game borrowed its channels: 12 of 14
  times in your long session (the other two times you paused, a new
  track started, or you saved the report first).
- The game's own sound effects were fine.
- But the music died during missions. Even while it plays nothing on
  them, the game keeps changing the pitch of the two channels the music
  uses, many times a second. Each change made the reader restart the
  music, and after 8 restarts in one track it gave up on that track.
  Pausing and unpausing reset the count, which is why the music came
  back briefly.

WHAT TEST 95 CHANGES
Only the CD music reader file. This round does not replace your K-UI.
- If the game changes the music channels' pitch while the music has
  been playing for a second or more, the reader puts the pitch back and
  restarts the music. This no longer counts toward giving up.
- If the music has only just started, or the game keeps changing the
  pitch, the music steps aside instead, the way it does when the game
  borrows a channel. It comes back once a second has passed with no
  pitch change and nothing of the game's playing on its channels.
So the music should no longer die for a whole track. Where the game
keeps changing those channels for a long time, the music stays quiet
until it stops, without stuttering. The report counts how often this
happens and how long it lasts.

For Mr. Driller and the other games nothing should change.

READ THIS FIRST
- BEFORE YOU COPY ANYTHING: cold boot your card as it is now, open
  Diagnostics on the Home screen and press UP until the top line. It
  must read
     Running K-UI 3.0 RC1 SD runtime build 8e1161da2808
  (Test 91's K-UI). With any other build, stop and tell me: this file
  needs that K-UI.
- Your card's KUI/apps/games/retail-native-dual.kui was still a test
  file last time (348,876 bytes, Test 90's). It does not affect this
  round, but your own reader (290,104 bytes, or 313,696 bytes if you
  installed Main's VGA reader) belongs there for normal play.
- Cold boot the K-UI CD every time (never Restart K-UI from the menu).
- Same TV and cable as before. If you use VGA, say so.
- KUI/SURVEY/STREAM.TXT is a new blank report file with 100 slots (ID
  below). Copy it over the old one as it is: do not open and save it
  in an editor. You have sent me the old one already.
- Toy Commander saves to a real VMU here (Virtual VMU is Off). Put a
  VMU in controller port A BEFORE you launch (never plug or unplug a
  VMU while a game runs).
- Keep a short list as you go: for each launch, in order, the game,
  and anything you saw or heard.

WHAT TO DO (about 45 minutes, one trip to the computer)

A. On the computer
 1. Copy this archive's KUI/SURVEY/STREAM.TXT over the card's.
 2. Copy this archive's KUI/apps/games/retail-native-cdda.kui over the
    card's. Keep the CONTROL folder on your computer: it is Test 94's
    file, for going back.

B. On the console
 3. Cold boot. Diagnostics, top line: build 8e1161da2808 as above.
 4. VMU tools: set "Use virtual VMU" to Off.
 5. Home, File Manager. At the card's top folder (the path reads /),
    press Y (New folder), type T95 with A on the keys, and press Start.
 6. Games, your PAL Toy Commander, Options:
       Background loading: On - New (X)
       CD music: On
 7. VMU in port A. Launch. Play 20 to 30 minutes: the title screen,
    the opening movie, the menus and at least two missions. Pause the
    game once or twice for a few seconds. Save to the VMU once, and
    load once if the game offers it. Listen to the music the whole
    time (see below). Then save the report while music plays:
    controller in port A, both triggers and A+B+X+Y for about three
    seconds. The two report pages say REPORT SAVED TO SD. Press Start:
    the console restarts into K-UI.
 8. Keep the timing file as before: File Manager, KUI, apps, games,
    launch-timing.txt, X (Actions), "Copy to another folder", B until
    the path reads /, open T95, Y (Copy here), A (Copy). Check that you
    copy launch-timing.txt, not another file.
 9. PAL Toy Commander again at once, two or three minutes: report,
    Start, timing file (step 8).
10. Mr. Driller (Background loading On - New (X), CD music On): about
    three minutes where the music plays, report, Start, timing file.
11. PAL Toy Commander, Options, Advanced, Check executable. When it
    says "Executable preparation passed. The game was not started.",
    open Diagnostics and photograph the newest lines: one reads
       CD music reader 8b886f19c13e CRC32 79C2C618 ...
    (Test 94's file would say b2748fb1cfe3 CRC32 71577FB9).
12. Back to normal play: VMU tools, "Use virtual VMU": On, and for each
    game you play normally, CD music Off.

C. What to send
13. KUI/SURVEY/STREAM.TXT, as it is.
14. The T95 folder (the timing files).
15. KUI/apps/games/last-launch-a.txt and last-launch-b.txt.
16. Your photos and your list.

WHAT TO LISTEN FOR IN TOY COMMANDER
- Does the music still die for the rest of a track? Or does it come
  back by itself after a while? About how long is it gone, and how
  often does that happen? Note when it happens (a mission, a menu,
  near which toy or event).
- The game's own sounds and voices: are they all there? Listen for a
  sound effect missing, cut short or garbled, or a short sound that
  keeps repeating on one side.
- Any stutter, short breaks or chirps in the music?
- The movies, the play and the VMU saves: as in Test 94?
If the music stops for good, note what had just happened, and save the
report soon after.

WHAT IS EXPECTED, AND NOT A FAULT
- The report pages on screen are headed TOY TEST 81. The saved report
  says TEST 95.
- Diagnostics says "CD music reader: music plays with MANATEE or
  NAMIHEI drivers only". That K-UI text is older than this file.
- The music stops for a while when the game uses its channels or keeps
  changing them, and comes back by itself.
- With Virtual VMU On, K-UI refuses a game whose CD music is On and
  names the setting (as before).

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build: stop and tell me.
- A refusal for one of the games: photograph Diagnostics, press Start
  then A to save a report, and go on with the next game.
- SAVE FAILED on the report pages: photograph both pages and go on.
- A stop page: photograph it and note what you did just before.
- A hang, a crash or silence: if the game still reacts, save the
  report first. Power off, copy the CONTROL file over the card's,
  launch that game once more the same way, and note both in your list.

GOING BACK
Copy CONTROL/KUI/apps/games/retail-native-cdda.kui (Test 94's file)
over the card's.

FILES IN THIS ARCHIVE
KUI/apps/games/retail-native-cdda.kui
  Replaced. The CD music reader, Test 95, build 8b886f19c13e, payload
  CRC32 79C2C618, 349,420 bytes. Its saved report says TEST 95.
KUI/SURVEY/STREAM.TXT
  Replaced. A new blank report file, 154,112 bytes, ID
  387D2619AA44879B5BC634B78328D99B.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  For going back only. Test 94's delivered file, build b2748fb1cfe3,
  payload CRC32 71577FB9, 349,292 bytes.
INVENTORY.json
  The files above with their full hashes, and what stays on the card.

Nothing else is in this archive: no K-UI, no other reader, no updater
package, game data or save data. Your K-UI, readers, games, saves and
settings are retained.

This file passed its host and linked checks. It has not run on a
console.

SHA256SUMS.txt verifies every file in this archive.
