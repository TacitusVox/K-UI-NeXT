# SCI2 disc capture and verification

For local SCI cards, K-UI uses SCI2 from [saved-job selection through
verification](sci2-special-paths.md). It checks the card and volume and
compares bounded and streaming reads on fresh SCI2 sessions. Before a
writable job it also verifies a new scratch file through a protected view.
If storage halts, photograph the first failure and power off with the
card in place. Do not force a log write.

| Operation | Behavior |
| --- | --- |
| Fresh raw GDI | Overlap optical reads with isolated SD writes. Read the saved tracks back when verification is enabled. |
| Verify from the ripper | Match a completed job to the disc. The SCI2 session is read-only, including the handoff. |
| Resume | Elect and recheck the checkpoint and recovery guards, check the prefix using the original hash mode, then append the missing data. |
| Advanced CRC | Scan a folder without optical identification. The scanner can write reports and recovery information but leaves track data alone. |

For a normal raw GD capture with CRC32 and end readback off, K-UI
checks the stream during capture, publishes the GDI and manifest, and
can compare the track CRCs with the installed catalogue. The preflight
still verifies its small scratch file. The saved tracks are read in full
when end readback is on, when SHA-256 requires it, or when the user
selects Verify. An explicit `end_readback` in `bench.cfg` takes precedence
over the saved setting.

**Host verification, 15 December 2026.** The SCI2 adapter tests cover
both CRC32 settings. A six-track FatFs fixture on FAT32 and exFAT recorded
zero track bytes reread with automatic readback disabled. Both metadata
files were present after remount. With readback enabled, explicit Verify,
or SHA-256, the engine read all 16,494,576 track bytes.

CRC32 verification can overlap hashing the previous buffer with the next read.
SHA-256 remains serial. The display tracks phase progress and estimates the
time left from a separate rate. On an unsafe release, power off before
using the card again.

[Standalone Verify](sci2-verify-retry.md) permits one bounded reread after
an eligible timeout and clean stop on the same card. This recovery applies
only to reads in that operation. Game readers are unchanged.

Run `bash tests/run_sci2_ripper.sh` and `bash tests/run_sci2_special_rip.sh`
for host checks of the adapters and protected capture sessions. Hardware
tests in these scripts use models.

## Trouble with the drive or the card

Changed 2 January 2027 (CST), not yet run on a console:

- **A slow drive.** A read may take 30 s and its stop 5 s, as in salvage
  (before: 5 s and 1 s). After 3 s the screen names the sector. B still
  stops at once. An answer that arrives with the deadline counts.
- **DMA.** A failed DMA read turns DMA off for 2,048 clean sectors, then it
  is tried again, at most three times per start. Before, one failure meant
  slow reads until the next reboot.
- **A sector that will not read.** A quarter second between retries, from
  the second on. When all fail, one drive restart. The rip goes on only if
  the track layout and the last good data sector are the same as before.
  Otherwise it stops with the job saved, as it always did.
- **A card that pauses.** An accepted data block may keep the card busy for
  about 5 s (before: 1.25 s). Stops, syncs and refused blocks keep the
  short limit. The log counts the long pauses.

## Console evidence, 15 December 2026

A five-track Frogger 2 US capture on exFAT measured 1,285 KiB/s for capture
and 1,485 KiB/s for automatic readback before the display adjustment.
The following display build (664f14038a15) refreshed consistently during
capture and the observed part of readback. The estimated 10–20 KiB/s
cost is an observation from an incomplete run. The saved-file additions
(f1c83f6431a3) had host coverage. The owner later [confirmed a fresh rip
and standalone Verify](game-media-reuse.md) on 4D R2. That report covers
neither Resume nor Advanced CRC.
