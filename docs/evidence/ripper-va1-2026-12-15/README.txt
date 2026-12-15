K-UI Disc Ripper | Dreamcast VA1 | 8657f2aa252a | 15DEC2026-0837-CST
Private test on Main baf5f5faf86c with the original SCI driver.

INSTALL ON YOUR EXISTING CARD
1. Power off. Keep a PC backup of your current KUI/boot.kui and
   KUI/runtime.kui. Copy just those two files from the top-level KUI
   folder of this ZIP. Merge into the existing folder. Keep all other
   files in place, including saved banks, settings and readers.
2. Cold boot from your boot CD. Check Diagnostics shows 8657f2aa252a.
   A menu restart can choose a saved bank. If the ID differs, stop here.
   Leave CD music 713ffc33dbcf / E9CBD75C and CART be05b52800ec / 248E4A31
   alone. This test does not run a game or require a reader swap.

ONE DISC, ONE JOB
3. Use your SanDisk exFAT card with free room for a fresh dump (2 GiB
   free is ample), the usual SCI connection and a clean retail GD-ROM
   with data and audio. Open Disc Ripper. Use a local destination.
   Press Left while idle to clear any saved-job selection.
4. Start > Capture settings. Choose raw GDI, CRC32, Read back saved files
   On, 10 retries, Strict Off. A saves. Keep the usual DMA setting.
   Existing bench.cfg overrides can take precedence. Keep your original
   preferences handy so you can restore them afterwards.
5. A, release, A for New. Once an audio track has finished and the next
   large data track is underway, press B once. On a typical three-track
   disc this is early in track 03. Wait for READY and the report save.
   If it reports failure or asks for a reset, stop and send that report.
6. Leave the disc and destination alone. Press X for normal Resume.
   Wait through the full readback and automatic report save until READY.
   Look for SAVED DATA VERIFIED. A database match is a separate result.
7. Send the two newest KUI/probes/p####/diagnostics.txt files, from
   Stop and Resume. Keep their folders or rename them stop.txt and
   resume.txt. No video, photo, disc files or separate Verify run needed.

ROLLBACK
Your two backed-up files restore the exact previous GUI. CONTROL/KUI
contains a second option, the clean Main baf5f5faf86c GUI from before
ripper integration. To use it, copy both files to KUI/ and cold boot.
No control run is requested. Never copy CONTROL itself onto the card.
The inventory lists both pairs and the unchanged reference modules.
This is a GUI-only overlay for an existing K-UI install.
