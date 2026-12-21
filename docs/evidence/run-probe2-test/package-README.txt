K-UI run probe by Michael Goers - second probe, one launch of Dead or Alive 2
Built 21 December 2026. Test module c48f9cad460c. Your K-UI does not change.

WHAT THIS IS
A measuring module, not a faster reader. It is the same stand-alone New
reader as the first probe, with one change in how it measures: while a
count runs, the game's "is it done yet?" calls no longer stop it. The
reader simply answers "still reading" and the game carries on, so each
count lasts until the game's own work cuts the card off, until 64 KiB
have arrived, or until the game asks for something new. That is what
the study "SCI4 inside the Background reader" needs to know. It counts
on one waiting call in sixteen (the first probe used one in eight).

The game reads as before. Loads will be a little slower, because the
game waits while each count runs and each count ends with one extra card
restart; that is expected and is not a result.

WHICH K-UI
The one you have now: the Diagnostics page's first line shows build
8132389774cc (or the test K-UI 90dc5a7618f5, if that is still installed).
Either one runs this module.

SETTINGS
Dead or Alive 2: Background loading New (X), Virtual VMU Off, CD music Off.
The same as the first probe.

STEPS
1. Power off. Copy KUI/apps/games/retail-native-standalone.kui from your
   SD card to your computer, so you can put it back at the end.
2. Copy KUI/apps/games/retail-native-standalone.kui from this package
   onto the card over that file.
3. Cold boot. Launch Dead or Alive 2 and play through the first fight
   (character select, the load, and one whole match).
4. Press A+B+X+Y+Start to reach the return page (press again if the first
   press reaches the game's menu). Photograph the whole page. It should say
   BUILD C48F9CAD460C and have three new rows above the SD rows:
     RUN ARM IRQ REQ PASS BYTES
     CUT KB 0 1 2 4 8 16 32 F LATE
     RDR IRQ CALL WAIT LVL INT
   The numbers are in hex and some are packed two to a column; I decode
   them. If the last SD row runs off the bottom of the screen, that is
   fine.
5. Power off and put your own retail-native-standalone.kui back.
   (RELEASE-COPY/ holds the release's file, build 5032d31d211d, in case
   the backup is lost.)

No control launch is needed: the first probe and the SCI3 run of
20 December are the comparison.

IF SOMETHING GOES WRONG
A stop page, a black screen or a freeze: press the return combination once,
photograph any page that appears, and put your own file back. Nothing else
on the card is changed by this module.

WHAT TO SEND BACK
- The return-page photo.
- Whether the game played as usual, how much longer the loads felt, and
  any stop page.
