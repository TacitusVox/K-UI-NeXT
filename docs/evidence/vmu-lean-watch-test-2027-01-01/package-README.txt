TINY VIRTUAL VMU: THE WATCH TEST
PARKED. RUN THIS AFTER K-UI 3.0, NOT NOW.
Test reader 036c5b91b917. Prepared 1 January 2027, 19:38 CST.
Not run on a console yet; PC checks only.

WHAT THIS IS
A Standard reader that watches how a game talks to the controller
port and counts. It shows whether K-UI can later answer for a
memory card in any game with a much smaller virtual VMU.
It is not a virtual VMU, it has no saves, and it writes nothing
to the SD card.

BEFORE YOU START
It was made from the Standard reader of 3.0 RC2
(retail-physical.kui, 9209cc9e1e42, 100,284 bytes). Ask for a check
first: if 3.0 brought a newer one, this ZIP must be made again.
It has no K-UI in it and needs no change to K-UI.

COPY
 1. Save the card's own KUI/apps/games/retail-physical.kui on your
    PC.
 2. Copy the KUI folder inside 1-TEST onto the card and let it
    merge. It replaces that one file, now 106,548 bytes.
 3. Start the console cold.

SETTINGS, FOR ALL THREE GAMES
   Games, Options, Background loading: Off - Standard
   Games, Options, CD music: Off
   Games, Options, RAM patches: Off
   VMU tools, "Use virtual VMU": Off
One controller in port A. NO memory card in it, no rumble pack,
and nothing in ports B, C and D.

THE GAMES, ONE LAUNCH EACH
 1. NFL Blitz 2000 (US), T-9703N, CRC 8781A65E or 3209E0DF
    The control: K-UI knows how this game reads the controller.
 2. Shenmue disc 1 (US), MK-51059, CRC 9A677FA4 or F637B35D
    The one that matters most: K-UI does not know its way.
 3. Sonic Adventure 2 (US), MK-51117. Its CRC is on the page.
    It may copy the console's ROM over the place the small VMU
    would use. Leave this one out if time is short.

THE RUN
 1. The launch screen should say VMU WATCH TEST - NO SAVES and
    WATCH INSTALLED.
    If it says WATCH NOT USED, take a photo of that screen. It
    stays for 30 seconds and the game then starts normally. That
    is the whole result for that game. Sonic Adventure 2 may do
    this.
 2. Play for three minutes, with a menu and some movement. Do not
    save. The game may show a memory card for two seconds, twice.
    That is part of the test.
 3. Hold A, B, X, Y and Start. Take a photo of the page; it stays
    for 60 seconds. The BUILD line should say
    036C5B91B917.
 4. Wait. LEFT BY WATCH should appear at the bottom, and ten
    seconds later the console restarts.

WHAT TO LOOK FOR
 - picture, sound and controls as usual
 - LEFT BY WATCH came up, and the console came back
 - a freeze or a restart during play: say when it happened

BRING BACK
 1. One photo for each game.
 2. One line for each game: how it played, and how it ended.

AFTERWARDS
Put back the file you saved in step 1 of COPY. The folder
2-PUT-BACK has the 3.0 RC2 one if you need it. Do this before
normal play: the test reader shows its page for a minute every
time you leave a game.
