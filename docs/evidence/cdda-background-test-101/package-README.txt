K-UI Test 101 - the CD music reader: the short breaks in the music

WHAT TEST 100 SHOWED, AND WHAT THE STUDY FOUND
- In Test 100 the game never took the music's channels again. What
  was left were the short breaks: 192 in your long play, about ten a
  minute, each a little over a tenth of a second.
- A break comes when the reader has to start reading the music from
  the card again several times in a row, and the music it holds in
  hand (a fifth of a second) runs out meanwhile.
- It starts again when one block of music arrives from the card with
  two bytes missing. One missing byte it can repair. Two it cannot.
- Bytes go missing while the game sends its sound commands, which
  come in short bursts. After the first lost byte the reader carried
  on at once, into the rest of the same burst, and lost a second.

WHAT TEST 101 CHANGES
Only the CD music reader file, and one rule in it. After a lost byte
the reader now waits 2.6 thousandths of a second before it carries
on, so the rest of the burst has passed. The music has the time to
spare. Every game on the CD music reader gets this rule; the movie
reader is not changed.

If this is right, the short breaks should be gone or nearly gone:
none, or one or two in a long play.

This was worked out with a model on the computer that matches Test
100's counts. It has not run on a console. If the game's commands
come differently than the model takes them, the breaks may stay as
they were, or be more. Then go back to the CONTROL file (Test 100's)
and send me the report all the same: it will say which it was.

READ THIS FIRST
- BEFORE YOU COPY ANYTHING: cold boot your card as it is now, open
  Diagnostics on the Home screen and press UP until the top line. It
  must read
     Running K-UI 3.0 RC1 SD runtime build 8e1161da2808
  (Test 91's K-UI). With any other build, stop and tell me: this file
  needs that K-UI.
- Cold boot the K-UI CD every time (never Restart K-UI from the menu).
- Same TV and cable as before. If you use VGA, say so.
- KUI/SURVEY/STREAM.TXT is a new blank report file with 100 slots (ID
  below). Copy it over the old one as it is: do not open and save it
  in an editor. You have sent me the old one already.
- Toy Commander saves to a real VMU here (Virtual VMU is Off). Put a
  VMU in controller port A BEFORE you launch (never plug or unplug a
  VMU while a game runs).
- Keep a short list as you go: for each launch, the levels you played
  and anything you saw or heard, above all where the music cut out.

WHAT TO DO (about 35 minutes, one trip to the computer)
This round is Toy Commander only (step 10 is an extra, if you have
the time): no Mr. Driller run, no Check executable, no last-launch
files.

A. On the computer
 1. Copy this archive's KUI/SURVEY/STREAM.TXT over the card's.
 2. Copy this archive's KUI/apps/games/retail-native-cdda.kui over the
    card's. Keep the CONTROL folder on your computer: it is Test 100's
    file, for going back.

B. On the console
 3. Cold boot. Diagnostics, top line: build 8e1161da2808 as above.
 4. VMU tools: set "Use virtual VMU" to Off.
 5. Home, File Manager. At the card's top folder (the path reads /),
    press Y (New folder), type T101 with A on the keys, and press Start.
 6. Games, your PAL Toy Commander, Options:
       Background loading: On - New (X)
       CD music: On
 7. VMU in port A. Launch. Play about 20 minutes, as in Test 100:
    the title screen, the opening movie, the menus and the same
    missions as last time if you can, so that the two reports compare.
    Pause the game once or twice for a few seconds. Save to the VMU
    once. Listen to the music the whole time (see below). Then save
    the report while music plays: controller in port A, both triggers and A+B+X+Y for
    about three seconds. The two report pages say REPORT SAVED TO SD.
    Press Start: the console restarts into K-UI.
 8. Keep the timing file: File Manager, KUI, apps, games,
    launch-timing.txt, X (Actions), "Copy to another folder", B until
    the path reads /, open T101, Y (Copy here), A (Copy). Check that you
    copy launch-timing.txt, not another file.
 9. PAL Toy Commander again at once, two or three minutes: report,
    Start, timing file (step 8).
10. Only if you have the time (not needed): King of Fighters Dream
    Match 1999, Background loading On - New (X), CD music On, two or
    three minutes of a fight, then the report and the timing file as
    above. It read blocks again more often than any other game, and
    should now do so far less.
11. Back to normal play: VMU tools, "Use virtual VMU": On, and for each
    game you play normally, CD music Off.

C. What to send
12. KUI/SURVEY/STREAM.TXT, as it is.
13. The T101 folder (the timing files).
14. Your list.

WHAT TO LISTEN FOR IN TOY COMMANDER
- The short breaks in the music: are they gone? If some are left,
  about how many, and in which levels?
- Does the music cut out for seconds anywhere, or stop for good? (It
  should not: Test 100 ended that.)
- Does the music sound right otherwise: no chirps, no repeats, no
  jumps forward?
- The game's own sounds and voices: all there, as in Test 100?
- The movies, the play and the VMU saves: as in Test 100?
If the music stops for good, note what had just happened, and save the
report soon after.

WHAT IS EXPECTED, AND NOT A FAULT
- The report pages on screen are headed TOY TEST 81. The saved report
  says TEST 101.
- Diagnostics says "CD music reader: music plays with MANATEE or
  NAMIHEI drivers only". That K-UI text is older than this file.
- A short break in the music now and then. Tell me if there are
  more than a few.
- With Virtual VMU On, K-UI refuses a game whose CD music is On and
  names the setting (as before).

IF SOMETHING GOES WRONG
- Diagnostics names another K-UI build: stop and tell me.
- SAVE FAILED on the report pages: photograph both pages and go on.
- A stop page: photograph it and note what you did just before.
- A hang, a crash or silence: if the game still reacts, save the
  report first. Power off, copy the CONTROL file over the card's,
  launch that game once more the same way, and note both in your list.

GOING BACK
Copy CONTROL/KUI/apps/games/retail-native-cdda.kui (Test 100's file)
over the card's.

FILES IN THIS ARCHIVE
KUI/apps/games/retail-native-cdda.kui
  Replaced. The CD music reader, Test 101, build 25e890cc3fde, payload
  CRC32 73C9B1A8, 349,484 bytes. Its saved report says TEST 101.
KUI/SURVEY/STREAM.TXT
  Replaced. A new blank report file, 154,112 bytes, ID
  B5C84DD0B181DB5878BE6C8CF8952E80.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  For going back only. Test 100's delivered file, build 07c486869f56,
  payload CRC32 39EA3398, 349,484 bytes.
INVENTORY.json
  The files above with their full hashes, and what stays on the card.

Nothing else is in this archive: no K-UI, no other reader, no updater
package, game data or save data. Your K-UI, readers, games, saves and
settings are retained.

This file passed its host and linked checks. It has not run on a
console.

SHA256SUMS.txt verifies every file in this archive.
