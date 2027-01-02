CHAMPIONSHIP SURFER: SHORTER SLOWDOWN AFTER A LOST BYTE
Reader 0148eafcadc1. Prepared 1 January 2027, 01:15 CST.
One launch. Not run on a console yet; PC checks only.

WHAT THIS IS
When a byte from the card is lost, the reader goes on at half speed
for a while. That was 16 blocks, up to 64. Here it is 2, up to 16.
It is Surfer 3 (a743badcc034) with only that changed. The movies'
data should come in time, so their sound should run short less.
If it works, the same setting can go into every Windows CE reader.

COPY
 1. Copy the KUI folder onto the card and let it merge. It replaces
    one file:
      KUI/apps/games/ce-cdda-28ed98cbb3b9.kui, 174,316 bytes
 2. Do not copy 2-BACK now.
 3. Start the console cold from the K-UI CD.
This ZIP has no K-UI. Any of these will do: 3.0 RC2 a41ab75b56b9,
fd3df5a0f801, or the pack games test's 3a1d5ff7043f.
Leave KUI/apps/games/ce-boot.kui as it is: it stays the one of
31 December, 27923cdf4ae7.

TONIGHT'S THREE TESTS, ON ONE CARD
Copy all three ZIPs first; they replace different files. Then:
   1. Toy Commander     its own README
   2. this one          the same settings as Toy Commander
   3. the pack games    last: they need other settings, and their
                        last-launch files copied right afterwards
Power off and on between the games.

THE GAME
   Championship Surfer (US), T41403N V1.002, GDI
   0WINCEOS.BIN 3196C7E7
SETTINGS
   Games, Options, Background loading: On - New (X)
   Games, Options, CD music: On
   Games, Options, RAM patches: Off
   VMU tools, "Use virtual VMU": Off

THE RUN
 1. The launch screen should name reader 0148eafcadc1.
    If it says STREAM.TXT IS FULL: power off, save that file on your
    PC, copy the KUI folder inside 3-BLANK-REPORT of the Toy
    Commander ZIP onto the card, and launch again. This test needs
    the saved report: the photo does not show the slow share.
 2. Touch nothing. Let the Mattel logo, the Krome logo and the
    whole surfing intro play, about 1 minute 45 seconds.
 3. At the title press A, B, X, Y and Start together. Wait until
    it says the report is saved, or not saved.
 4. Take one photo of the whole GAME RETURN screen, with the SFD
    and SHORT lines and the three movie rows sharp.

WHAT TO LISTEN FOR
 - the Mattel logo: is the repeated sound gone, rarer or the same?
 - the intro: crackles or repeats, and does the picture stall?
Late pictures are not expected to get better with this one.

NO CONTROL
Only Surfer's own reader file changes. Your saved Surfer 3 run is
the comparison.

IF IT FAILS
Take a photo of the screen it stops on, every line sharp.

BRING BACK
 1. The photo.
 2. KUI/SURVEY/STREAM.TXT (one copy after all the tests is enough)
 3. One line: Mattel, Krome, the intro, how they sounded.

AFTERWARDS
If it was no worse you can leave it on the card. To go back to
Surfer 3, copy the KUI folder inside 2-BACK.
