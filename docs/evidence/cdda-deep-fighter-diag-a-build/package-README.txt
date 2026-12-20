Deep Fighter diag A (standalone New reader a23c0014c59d)
Two launches, CD music Off: Deep Fighter disc 1, then Speed Devils.

FIRST, BEFORE ANYTHING ELSE
Cold boot and check the Diagnostics top line as you always do. It
should read:
   Running K-UI 3.0 RC1 SD runtime build 8132389774cc
This ZIP brings no K-UI. If the line names another build, stop and
tell me which before running anything. No photo is needed.

WHAT THIS ROUND IS
Nothing here has run on a console yet. Host checks only.
This is a diagnostic build, not a fix. Deep Fighter is still
expected to stop with GD STOP. On 19 December three pressings
stopped on the same read of TEXTURE.PAK with IMAGE READ FAILED, but
the page did not say why. Reader a23c0014c59d is reader
2397bf1951ca (fix A, the one you ran) with a fuller stop page. It
adds a STEP row naming the step that ended the read, and three
rows of card stream totals.
Every other reader stays exactly as it is.

What changes:
1. KUI/apps/games/retail-native-standalone.kui is replaced by reader
   a23c0014c59d (72,860 bytes).
2. RESTORE/ holds a copy of reader 2397bf1951ca (72,884 bytes), the
   standalone your 19 December runs used. Do not copy it now; it is
   your way back.

WHAT I NEED BACK, IN THIS ORDER
1. KUI/apps/games/launch-timing.txt from the card, as it is. Send
   this one first: it names the reader that ran each launch.
2. A photo of the whole Deep Fighter stop page, every row readable.
   No videos.
3. For Speed Devils, one line: did it start, how far did you race,
   and what stopped it if anything. A photo of any page.
4. If K-UI refuses a game: the refusal text exactly as the page
   shows it. Then on the Diagnostics page press Y to save the log,
   and send me that diagnostics.txt.

THE STEPS
 1. Power off. Put the card in the computer.
 2. Keep your own backup of the card's
    KUI/apps/games/retail-native-standalone.kui if you want one.
 3. Copy KUI/apps/games/retail-native-standalone.kui from this ZIP
    to KUI/apps/games/ on the card, replacing what is there. Do not
    copy RESTORE/. Keep every other file on the card.
 4. Card check: KUI/apps/games/retail-native-standalone.kui is
    72,860 bytes.
 5. Cold boot from the K-UI CD. Diagnostics, top line names build
    8132389774cc.

THE RUNS (one launch each)
Settings for both:
   Games, Options, Background loading: On - New (X)
   Games, Options, CD music: Off
   Games, Options, RAM patches: Off
   VMU tools, "Use virtual VMU": Off
Cold boot from the K-UI CD before each launch.
 T1  Deep Fighter disc 1 (Europe, T17704D 05 V1.002, CRC-32 A0CB8AAD)
     Look for: the GD STOP page, likely at the same read as before
     (LBA 0005750D, COUNT 00000008). Photograph the whole page.
     If it does not stop, play on and note how far you got.
 C1  Speed Devils (US, T17702N V1.004, CRC-32 5CC79176)
     The control. Look for: it boots and races.

WHY THIS CONTROL
The new step is recorded only when a read fails. But every read
start now clears STEP, three unused counters are gone, and the
reader's memory moved a little. Speed Devils played on the
standalone reader on 7 December and works the reader hard, so it
shows the changed reader still serves a game. Host checks show
every other reader's bytes unchanged.

READING THE PAGE (for your interest; I will decode the photo)
Rows: BUILD a23c0014c59d, GD STOP, FN CMD, LBA COUNT DEST, then:
 STEP                 one word
 SD DMA PIO CMD KEEP  DMA blocks, PIO blocks, read starts, reuses
 SD OVR CRC TOK FOR   overruns, CRC errors, token errors, DMA taken
                      by another channel
 SD FIX AHEAD DEFER   overrun repairs, repairs ahead, deferred
Read the last four digits of STEP as F I S R:
 R  the step's result      S  the step
 I  1 = failed in the background, 0 = inside the game's disc call
 F  1 = the card bus had locked up
STEP ends in:
 0010 or 1010  the card bus did not open (1010: and it locked up)
 0029          no card extent covers the read's first block
 x037 / x137   the card bus was reset (F=1: a bus fault; F=0: a
               stream register check)
 x033 / x133   nine failures; last: the card refused the command
 x034 / x134   nine failures; last: no data token in time
 x035 / x135   nine failures; last: CRC error
 x036 / x136   nine failures; last: receive overrun
 x032 / x132   nine failures; last: DMA busy (not expected)
 x04C / x14C   a sector header in the image is wrong
 x049 / x149   no card extent covers the next block
 00000000      a refusal, not a failed image read
Digits 5 and 6 are a hint only: 84 is idle; 20, 10 or 08 added
means an SCI error flag was still set. One edge case: if a failure
in the background is followed by an accepted non-read request, a
later refusal page can show an old STEP. The FN CMD row tells them
apart.

AFTER THE RUNS
Keep reader a23c0014c59d until I read the result, or put back
RESTORE/KUI/apps/games/retail-native-standalone.kui (or your own
backup) if anything misbehaves.

The timing file should name reader a23c0014c59d, payload CRC F6E10287.
