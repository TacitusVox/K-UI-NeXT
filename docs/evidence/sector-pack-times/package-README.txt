Compressed sector timing program, build 2915a9fe3786
One visit, about a minute. No game to start, no video needed.

WHAT THIS IS
A small program that runs from your card and times how fast your
Dreamcast unpacks game data in three formats: LZ4, LZO and a ZX0 type.
It takes 200 small pieces from each of up to three games in your Games
folder, packs them in memory, unpacks them and checks every one. The
numbers decide which format compressed games should use. It has never
run on a console. It was only checked on a PC.

It changes nothing on your card except that it saves its own report,
in one new folder under KUI/probes. The report holds times and sizes,
no game names and no game data. It is not a way to play compressed
games. That does not exist yet.

THE STEPS
 1. Power off. Put the card in the computer.
 2. Copy the KUI folder from 1-NEW onto the card's KUI folder. It
    replaces one file, KUI/tools.kui. The file's size is then
    1,052,632 bytes. Do not copy 2-BACK.
 3. Card back in the console, in the SCI adapter you play from. Your
    usual K-UI boot disc in the drive. Power on.
 4. While it says "Starting K-UI in 3...", press B.
 5. Go down to "Card tools" with the D-pad and press A.
 6. Hands off. The page is called "Compressed sector times" and starts
    by itself. The text stands still for some seconds at a time. That
    is part of the measuring.
 7. Wait for FINISHED. Then switch off.

WHAT TO SEND BACK
The file diagnostics.txt from the folder that the last page names:
  Saved: /KUI/probes/p.../diagnostics.txt
If the last page asks for a photo instead, send the photo.

IF SOMETHING GOES WRONG
- Nothing moves for two minutes: take a photo of the page, then power
  off.
- "No game image in /Games": it used K-UI itself instead. Send the
  report anyway.
- You want to stop: press B. "Card tools" starts it again.

TO GO BACK
Copy the KUI folder from 2-BACK onto the card's KUI folder. That is
your usual Card tools file, build f846ecf18e03. There is no hurry:
nothing starts the timing program except "Card tools".

NOTHING ELSE CHANGES
This ZIP changes no game, no reader and no K-UI file.
