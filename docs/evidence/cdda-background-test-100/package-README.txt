K-UI Test 100 - the CD music reader: the game's own channel list

WHAT TEST 99 SHOWED, AND WHAT THE STUDY FOUND
- Test 99 was the best yet (almost 19 minutes of music), but the game
  still took the music's channels 7 times, for about 25 seconds each.
- Reading your two Toy Commander programs showed why. The game keeps
  its own list of 64 sound channels and never asks the sound driver
  which are busy, so marking them busy there could not work. A sound's
  channel is not freed when the sound ends: it stays with the toy that
  made it, and the game keeps adjusting it. In a busy level the list
  fills up and every new sound takes the oldest entry, sooner or later
  one of the music's two channels.

WHAT TEST 100 CHANGES
Only the CD music reader file. From the moment the game starts, the
reader keeps the music's two channels marked as taken in the game's
own list. The game then never gives them to a sound, and never takes
them back. It does this only for your PAL and US Toy Commander
programs, which it recognises exactly; no other game is touched.

If this is right, the music should play through every level, in the
ones that were mostly silent too. The short breaks (a few a minute)
are a separate cause and are still there: they are next.

Checked on the computer against your two game programs themselves:
the reader marks exactly the two entries and nothing else. If anything
misbehaves, go back to the CONTROL file (Test 99's).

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
This round is Toy Commander only: no Mr. Driller run, no Check
executable, no last-launch files.

A. On the computer
 1. Copy this archive's KUI/SURVEY/STREAM.TXT over the card's.
 2. Copy this archive's KUI/apps/games/retail-native-cdda.kui over the
    card's. Keep the CONTROL folder on your computer: it is Test 99's
    file, for going back.

B. On the console
 3. Cold boot. Diagnostics, top line: build 8e1161da2808 as above.
 4. VMU tools: set "Use virtual VMU" to Off.
 5. Home, File Manager. At the card's top folder (the path reads /),
    press Y (New folder), type T100 with A on the keys, and press Start.
 6. Games, your PAL Toy Commander, Options:
       Background loading: On - New (X)
       CD music: On
 7. VMU in port A. Launch. Play 20 to 30 minutes: the title screen,
    the opening movie, the menus and at least two missions, if you
    can the ones where the music cut out before. Pause the game once
    or twice for a few seconds. Save to the VMU once. Listen to the
    music the whole time (see below). Then save the report while
    music plays: controller in port A, both triggers and A+B+X+Y for
    about three seconds. The two report pages say REPORT SAVED TO SD.
    Press Start: the console restarts into K-UI.
 8. Keep the timing file: File Manager, KUI, apps, games,
    launch-timing.txt, X (Actions), "Copy to another folder", B until
    the path reads /, open T100, Y (Copy here), A (Copy). Check that you
    copy launch-timing.txt, not another file.
 9. PAL Toy Commander again at once, two or three minutes: report,
    Start, timing file (step 8).
10. Back to normal play: VMU tools, "Use virtual VMU": On, and for each
    game you play normally, CD music Off.

C. What to send
11. KUI/SURVEY/STREAM.TXT, as it is.
12. The T100 folder (the timing files).
13. Your list.

WHAT TO LISTEN FOR IN TOY COMMANDER
- Does the music still cut out for many seconds anywhere? Try the
  levels that were mostly silent before. If it does, which level, and
  for about how long?
- When the music stops for a moment, does it come back by itself?
- The game's own sounds and voices: are they all there? The game now
  has 62 channels of its own, not 64. Listen for a sound effect
  missing, cut short or garbled, or a short sound that keeps repeating.
- Any stutter, short breaks or chirps in the music?
- The movies, the play and the VMU saves: as in Test 99?
If the music stops for good, note what had just happened, and save the
report soon after.

WHAT IS EXPECTED, AND NOT A FAULT
- The report pages on screen are headed TOY TEST 81. The saved report
  says TEST 100.
- Diagnostics says "CD music reader: music plays with MANATEE or
  NAMIHEI drivers only". That K-UI text is older than this file.
- Short breaks in the music, a few a minute. They are next.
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
Copy CONTROL/KUI/apps/games/retail-native-cdda.kui (Test 99's file)
over the card's.

FILES IN THIS ARCHIVE
KUI/apps/games/retail-native-cdda.kui
  Replaced. The CD music reader, Test 100, build 07c486869f56, payload
  CRC32 39EA3398, 349,484 bytes. Its saved report says TEST 100.
KUI/SURVEY/STREAM.TXT
  Replaced. A new blank report file, 154,112 bytes, ID
  B1F074E8F7BD496939D337B0F8A756A5.
CONTROL/KUI/apps/games/retail-native-cdda.kui
  For going back only. Test 99's delivered file, build a7625b8b30dc,
  payload CRC32 3BF52493, 349,452 bytes.
INVENTORY.json
  The files above with their full hashes, and what stays on the card.

Nothing else is in this archive: no K-UI, no other reader, no updater
package, game data or save data. Your K-UI, readers, games, saves and
settings are retained.

This file passed its host and linked checks. It has not run on a
console.

SHA256SUMS.txt verifies every file in this archive.
