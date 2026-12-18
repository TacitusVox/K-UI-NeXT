# From executable checksum to first game read

The launcher tests end with a prepared module. This separate host replay takes each 1,056-byte SDK record extracted during launch preparation, the matching original IP and program, and the exact linked stage and resident verified inside the packaged reader. The record digests for all six games also matched the prior separate menus. A clean rebuild from the R3 source bundle reproduced these logs byte for byte.

The entry is the CRC call in the stage after the original game has been loaded. The model runs the checksum, cleanup, profile selection, preparation, real return trampoline, cached program SHA and SDK checks, handoff edits, heap setup and subsequent game instructions. The ordinary survey lookup is modeled as file missing. The dedicated survey tests cover file claims separately. Firmware transfer to the owner bootstrap is simulated by entering its expected return path. Hardware timing, screen output, firmware execution and real SD reads are outside this replay.

All six first-read logs end on GD command 17 at FAD 45166 for one sector. The general test uses an authored four-track manifest to reach that request. No monitored game writes entered the resident, reader allocation or its header before that point. The model stops before serving the request. It verifies stack and cache-control state on startup, the two MagForce selection checks and Marionette port count. The Rush test also checks all four early region and video decisions.

## UEFA extension

The separate UEFA run uses the supplied eight-track geometry, boot LBA 548184 and synthetic ISO directory sectors reconstructed from the owner's inventory. It models the card return bytes and runs the linked transfer logic. The first arena begins at 8C23DBE0, with the reader at 8C23DC00. The secondary allocator starts at 8C28CC20. In all three runs the program completes six directory reads before requesting two sectors at LBA 306736. That asset, CD/DATA.BNR, is unavailable. The program requested it with the reader signature intact and zero observed game writes to the protected areas. A black screen afterward remains possible.

## Reproduction

The launcher/combined replay accepts an optional PRIVATE_RECORDS_DIR naming a new absolute directory to keep local SDK records. Keep those private. Use the paths to the rebuilt A, B and compact checkouts. Each input directory contains the matching numbered .ip and .bin files from the user's original archives. The PAL archive supplies the UEFA directory inventory.

```sh
bash run.sh "$A" "$B" "$COMPACT" "$INPUTS_A" "$INPUTS_B" "$PRIVATE_RECORDS_DIR" "$PAL_STARTUP_30"
```

The SH-4 host model comes from docs/evidence/cdda-f1-study-2026-12-11/emu.c at the reader revision. run.sh reads it directly from Git. The replay uses the original program, a simplified hardware model and an authored storage map. A separate exploratory Viva run could not get past an indeterminate return in this model and is excluded. See A/Viva for an independent, narrower test.
