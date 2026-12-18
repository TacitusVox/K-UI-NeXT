# Batch 4C on SCI SD

Build `c33a3e7bfd08` moves shared menu sessions to SCI2. The physical
transport remains SCI. Diagnostics in 4C compared SCI2 with original SCI.
The [current card check](storage-testing.md#sci2-card-check) uses SCI2 for
both reads.

On the preceding [4A and 4B build](sci2-discovery.md) two checks on the
owner's exFAT card agreed on the same 64 sectors. The owner [later
reported](sci2-special-paths.md) a BANGAI-O restore and Quick storage
test 20 on 4C.

## Original 4C console procedure

1. Keep both previous GUI files together for rollback. Replace only
   `KUI/boot.kui` and `KUI/runtime.kui`, then cold boot from the usual CD.
   Confirm the build in Diagnostics. Use the existing music and readers.
2. Press R for Storage tests. Press Up from Preset to select SCI2 card
   check, A to open and A to run. Repeat it with menu music playing.
   Expect PASS and zero legacy opens, reads and writes outside the
   comparison. The raw totals in the log include the comparison itself.
3. Browse Games, File Manager and the VMU backup list. Open a preview
   and cancel it. Try a reversible setting, save, cold boot and recheck
   it. Restore that setting. Check the counters again.
4. Back up a disposable save that already has an independent good copy.
   Note its folder and time. Cold boot, inspect that backup and check the
   destination. Only restore to an expendable spare VMU with enough space
   and no copy of the same save. Without a spare, stop at preview.
   Keep the original intact. Repeat the card check before launching any
   games. Optional tests include Quick storage test with History and
   Copy All between disposable cards.
5. If storage halts, photograph the screen and power off. Leave the card
   installed until power is off. Never force a retry or a log write.
   Report the last operation and counters with unexpected results.

## What the worker checks

A single worker routes an explicit SCIF or IDE/CF selection to its usual
adapter. An SCI SD session first opens a bounded read-only view, checks
the live CID, geometry, volume bounds and mounted filesystem, and samples
eight sectors for a reader or 64 for a writer. It unmounts and closes.
A fresh SCI2 controller session checks the same card and compares every
byte using the streaming reader, with its existing bounded fallback.
Both views start write-protected. Only a successful comparison may attach
write callbacks. The final extent and identity must still match.

The worker checks the live card before the first write and at release.
A successful write session includes a final sync and another identity
check. A failed release or changed card blocks subsequent access.
Benchmark results require another qualified session on the measured card.
Conflicting optical ownership refuses SCI SD access. Explicit selections
do not fall back to other devices.

## VMU Manager

- Preview and confirmation of restore, import and VMD extraction require
  the same SD identity and volume. File and destination checks still run.
- Guarded VMU sessions recheck the live CID before every SD write request.
  A successful card check never authorizes a later write.
- On SCI2, Copy All verifies its backup and releases the SD card before
  each physical save commit. It rechecks the original card on reopening.
  This can take longer. Keep the verified, remaining and unverified counts
  if a transfer stops. No automatic retry follows an uncertain write.

## Verification and scope of 4C

- `make test-sci2-native` exercised 876 native routing and fault cases,
  48 VMU scenarios plus two setup runs, and 78 guarded import cases.
  Host fixtures use FAT32 and exFAT with simulated hardware. They cover
  interrupted sync and release, full cards, changed CID or partition,
  fresh-process restore, backup bytes and preservation of other saves.
- The 860 existing VMU image and import scenarios, shared network and
  capture tests, music, updater recovery, 207 gate checks and 140
  independent card comparisons passed.
- Built the comparison configuration with `KUI_SCI2_NATIVE_GUI=0`, then
  re-enabled 4C. `python3 tests/test_sci2_gui_link.py` verified the actual
  SH-4 menu routing. The packaged candidate passed 1,556 checks, eight
  complete host boot loads and two double-corruption refusals.
- Reader input SHA-256 remains
  `e3d7cf57769b1e0c4da15976ea06eaa81cded40a1d1c01feb1ea584da958f273`.
  No launcher, reader, boot CD or standalone tool update is included.

The separate FTP, browser export, scan and disc capture paths scheduled
for 4D can still increase the legacy counters. Test those separately
from the zero-count menu checks. The existing boot CD precedes the GUI
counters. The diagnostic samples the volume and cannot validate every
sector or guarantee a physical card against power loss.

Archive `KUI-SCI2-4C-17DEC2026-1614CST-c33a3e7bfd08.zip`

SHA-256 `4ec943a1f413db9fb1a704a6bca18147566233acc4f85641c0f867e9cb1f0e71`

GUI payload 4,052,876 bytes, CRC32 `abd0d107`.
