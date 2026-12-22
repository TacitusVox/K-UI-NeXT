K-UI run probe by Michael Goers - one launch of Dead or Alive 2
Built 20 December 2026. Test module bfc0db8dabdd. Your K-UI does not change.

WHAT THIS IS
A measuring module, not a faster reader. It is the stand-alone New reader
that ran Dead or Alive 2 on SCI3 on 20 December, plus a counter: now and
then, between two of the game's disc calls, it lets the SD card keep
sending without stopping and counts how far it got before the game's own
work cut it off. The numbers decide whether Background reading at wire
speed is worth writing up for this game. The game reads as before. Loads
may be a little slower, since each count ends with one extra card restart;
that is expected and is not a result.

WHICH K-UI
The one you have now: the Diagnostics page's first line shows build
8132389774cc (or the test K-UI 90dc5a7618f5, if that is still installed).
Either one runs this module.

SETTINGS
Dead or Alive 2: Background loading New (X), Virtual VMU Off, CD music Off.

STEPS
1. Power off. Copy KUI/apps/games/retail-native-standalone.kui from your
   SD card to your computer, so you can put it back at the end.
2. Copy KUI/apps/games/retail-native-standalone.kui from this package
   onto the card over that file.
3. Cold boot. Launch Dead or Alive 2 and play through the first fight
   (character select, the load, and one whole match).
4. Press A+B+X+Y+Start to reach the return page (press again if the first
   press reaches the game's menu). Photograph the whole page. It should say
   BUILD BFC0DB8DABDD and have three new rows above the SD rows:
     RUN ARM IRQ FOR SKIP BYTES
     CUT KB 0 1 2 4 8 16 32 FULL
     LIVE KB 0 1 2 4 8 16 32
   The numbers are in hex and packed two to a column; I decode them.
5. Power off and put your own retail-native-standalone.kui back.
   (RELEASE-COPY/ holds the release's file, build 5032d31d211d, in case
   the backup is lost.)

No control launch is needed: the SCI3 run of 20 December is the comparison
for play, and the counts have nothing to compare against.

IF SOMETHING GOES WRONG
A stop page, a black screen or a freeze: press the return combination once,
photograph any page that appears, and put your own file back. Nothing else
on the card is changed by this module.

WHAT TO SEND BACK
- The return-page photo.
- Whether the game played as usual, and any stop page.
