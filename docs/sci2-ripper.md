# SCI2 disc capture and verification

The Dreamcast GUI uses SCI2 by default on local SCI cards for fresh raw
2352-byte GD captures and compatible saved jobs. The existing SCI driver
selects the card and identifies saved jobs. SCI2 pins the card identity,
compares reads, and takes exclusive ownership of the bus. A writable
handoff also checks a scratch file through both drivers. If a DMA release
cannot be confirmed, the GUI blocks card access, including log writes,
and shows the first failure on screen.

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

The diagnostic CD, gameplay readers, VMU, converted captures, PC targets,
other storage transports and repair workers retain their prior routes.
Set `KUI_SCI2_RIPPER=0` for a comparison GUI. Run
`bash tests/run_sci2_ripper.sh` for the host bus, card, DMA, gate, session
and FAT32/exFAT tests. The hardware tests in that script model the registers.

## Console evidence, 15 December 2026

A five-track Frogger 2 US capture on exFAT measured 1,285 KiB/s for capture
and 1,485 KiB/s for automatic readback before the display adjustment.
The following display build (664f14038a15) refreshed consistently during
capture and the observed part of readback. The estimated 10–20 KiB/s
cost is an observation from an incomplete run. The saved-file additions
(f1c83f6431a3) have host coverage. Console validation of standalone
verification, Resume and Advanced CRC is pending.
