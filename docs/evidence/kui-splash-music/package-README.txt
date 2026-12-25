K-UI: the menu music starts on time after the splash

FIRST, BEFORE ANYTHING ELSE
After copying (step 2 below), cold boot and check the Diagnostics
top line as you always do. It should read:
   Running K-UI 3.0 RC1 SD runtime build 080868ab4032
If it names another build, stop and tell me which before running
anything. No photo is needed.

WHAT THIS ROUND IS
You found the menu music was late at start-up, and every action
pushed it further back. Two causes, both fixed in this K-UI:
1. The first song is read from the card in the background. Any
   action (opening a page, starting a job) stops that read so the
   action gets the card at once. The read then started again from
   the first byte. Now it keeps what it has read and carries on
   from there.
2. The first song was read only after the Games page had finished
   its own card work (art, layout). Entering Games straight from
   the splash put all of that first. Now the first song goes first.
   Later songs still load quietly while one plays, as before.

What changes:
1. A new K-UI (KUI/boot.kui and KUI/runtime.kui, the same file),
   build 080868ab4032. It replaces a95d29752500.
No reader changes. The CD music readers on the card stay as they
are. No start-up order, splash or chime timing change.

WHAT I NEED BACK
One line per check below: how long until the menu music started,
roughly, and anything odd. If a game launch fails: on the
Diagnostics page press Y to save the log, and send me that
diagnostics.txt. No videos, no photos unless a stop page appears.

READ THIS FIRST
- Keep menu music On, as you normally have it.
- Cold boot the K-UI CD before each check. Never use Restart K-UI
  from the menu: that can start an older K-UI saved on the card.

THE STEPS
 1. Power off. Put the card in the computer. Keep a copy of the
    card's KUI/boot.kui and KUI/runtime.kui (K-UI a95d29752500)
    in a folder on the computer. They are your way back.
 2. Copy these to the card:
       KUI/boot.kui    -> KUI/boot.kui
       KUI/runtime.kui -> KUI/runtime.kui
    Keep every other file on the card.
 3. Cold boot from the K-UI CD. Diagnostics, top line names build
    080868ab4032.
 4. The checks, cold boot before each:
    1  Press B at the splash and go straight into Games, as you
       did when you found this. The menu music should start within
       a few seconds.
    2  Press B at the splash, go into Games, and keep doing things
       (move around, open a game's page, back out). The music
       should not keep getting pushed back.
    3  Let the splash play out, then the menu as usual. The music
       starts as before.
    C  Re-Volt (US, T-8109N) - the control. Settings: Background
       loading New (X), CD music On, RAM patches Off, Virtual VMU
       Off. Let the menu music play, then launch. The menu music
       keeps playing into the launch, and a race plays with CD
       music, as last round.

WHY C (THE ONE CONTROL)
The change also frees a held, half-read song when an SD game
launch releases the menu songs. Re-Volt shows an ordinary launch
still keeps the menu music and still plays with CD music.

GOING BACK
Power off. Copy your backup KUI/boot.kui and KUI/runtime.kui back
over the card's, both together. Cold boot.

FILES IN THIS ARCHIVE
KUI/boot.kui, KUI/runtime.kui
  K-UI 080868ab4032, identical files, 4,021,948 bytes each,
  payload CRC32 9BDA5F85.
INVENTORY.json, SHA256SUMS.txt
  What changed and what stays, with every file's hash.

NOT IN THIS ARCHIVE, AND NOT TOUCHED
Every reader, adapter and helper under KUI/apps (the CD music
reader 78b9fec622e6, the Expendable reader 1ad3ccc4bb61, the CART
reader and the trial files), the Windows CE and Smash Pack modules,
saved K-UI banks and their selection records, the report file,
settings, virtual VMU cards, saves and games. No updater package.
