# Batch 4D for the SD menu

Build `03120be49edf` on `codex/sci2-shared-storage` follows the
[4C test](sci2-native-menu.md). The owner restored BANGAI-O and
completed Quick storage test 20 on 4C. On 4D, standalone Verify halted
after a successful stream CRC. [4D R2](sci2-verify-retry.md) added one
guarded read retry. The Verification section covers host checks of 4D.

## Original 4D console procedure

1. With power off, keep the old pair of GUI files for rollback. Replace
   only `KUI/boot.kui` and `KUI/runtime.kui` on the 4C card. Boot from
   the usual CD and confirm `03120be49edf` in Diagnostics.
2. Keep ADPCM playing. Before launching games, press R in Diagnostics
   for Storage tests. Press Up from Preset, then A twice for SCI2 card
   check. Run it again. Expect 64 matching sectors and **zero** legacy
   opens, reads and writes since GUI startup. Repeat after each group
   below. The CRC can change when a job modifies the sampled volume.
3. Use BBA FTP to upload and download a disposable binary in a fresh
   folder. Compare SHA-256. Stop FTP, start browser sharing, download
   a permitted file and compare again. Record both FTP rates.
4. Scan local artwork. Start an internet media scan, stop after a title,
   wait for READY and inspect `KUI/media/last-scan.txt`. Rerun and let it
   finish. Check that completed assets are retained and the report updates.
5. Rip Frogger 2 locally to a new GDI folder. Stop during track 3 and
   wait for READY. Resume that exact job and finish with the normal end
   readback setting. Run standalone Verify, then Advanced CRC on the
   finished job. Check `KUI/recovery` for the evidence. A successful
   trial removes its own new file under `KUI/SCI2`. Record speeds and
   any audio gaps. No VMU deletion, overwrite or restore is required.

Check the counters before launch preparation or **Check executable**.
Those paths can use original SCI even before a game runs. Record the last
operation if a menu task increases the counters. If storage halts, power
off without forcing another write. Never swap a powered card.
For an ordinary issue while storage is healthy, Diagnostics Y saves a log.
To roll back, restore both previous GUI files together and cold boot.

## What changed

- BBA FTP and browser sharing use the same guarded native SCI2 reads.
  Browser sharing uses a protected disk. The serial adapters still require
  free SCI pins and compatible storage. Explicit SCIF and IDE keep their
  existing storage adapters.
- Games scans keep the same card identity and volume across retries and
  final report publication. One local lookup may retry after an isolated
  read timeout and a clean controller release. A write, another mutation
  or an uncertain release disqualifies it. Stop can preserve completed
  findings only after checking the card again.
- Capture selects saved jobs read-only. The trial compares a 512 KiB
  reference plus four seeks across fresh bounded and streaming sessions.
  Writers reserve a new scratch file, check its guards, write a pattern
  and verify through a protected view. Cleanup revalidates the size,
  cluster, guards and payload before removal. Interruptions can leave
  scratch evidence behind. No prior scratch file is reused.
- Optical prefetch waits until the first real card write has completed
  its live identity check. The ordinary overlap then remains available.
  Local Verify stays read-only through the result screen. Use Diagnostics
  Y separately if a log is wanted. Advanced CRC still has permission to
  publish evidence and manage recovery guards after the writer checks.
- The normal card check uses two protected SCI2 sessions and reports
  actual legacy counters. It samples the start of the volume and cannot
  certify an entire card. Build with `KUI_SCI2_SPECIAL_GUI=0` for the
  previous cross-driver comparison and asynchronous probes.

## Verification

- `make test-sci2-special` covers FTP, browser exports, capture adapters,
  scratch failures and Advanced CRC. `make test-sci2-native` covers the
  VMU manager and includes 704 new session cases across FAT32 and exFAT.
  The harness covers both whole volumes and MBRs, changes to identity and
  geometry, Stop, sync, short I/O, CRC and unsafe controller release.
- `make test-sci2-gui-scans` exercises the Games workers, reports and
  previous comparison paths. Additional runs covered eight capture
  formats on both filesystems, VMU images and imports, updater recovery,
  music, menu dispatch, Wi-Fi updates and the diagnostic configurations.
- `python3 tests/test_sci2_gui_link.py` checked the SH-4 link map. Only
  the approved launch objects reference the legacy connect entry point.
  The shared transport dispatcher still supports SCIF and IDE. The boot
  CD and standalone Card tools run separately. Game launches, readers
  and reader binaries are unchanged.
- Reader input SHA-256 remains
  `e3d7cf57769b1e0c4da15976ea06eaa81cded40a1d1c01feb1ea584da958f273`.
  The GUI passed 1,556 distribution checks. Boot tests on host images
  completed eight payload loads and refused both double-corruption cases.

Archive `KUI-SCI2-4D-17DEC2026-1641CST-03120be49edf.zip`

SHA-256 `b032c0fcf0bf5e04df6b070dbb241805827aa80c2ac21f6aaa5f22a212da56f8`

GUI payload 3,993,876 bytes, CRC32 `5872ae83`.
