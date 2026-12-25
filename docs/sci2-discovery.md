# SCI2 card comparison

The [current card check](storage-testing.md#sci2-card-check) compares two
protected SCI2 sessions. This page records the earlier cross-driver check.
On build `87b4aa55c47e` (4A and 4B), [two Dreamcast checks](sci2-native-menu.md)
agreed on 64 sectors of the owner's exFAT card.
The test ZIP replaces only `KUI/boot.kui` and `KUI/runtime.kui`.
Keep a copy of that pair before installation. Use the usual CD for a cold
boot and check the build in Diagnostics. A menu restart can select a bank.

## Original console procedure

1. With music playing and the SCI SD card installed, open Diagnostics.
   Press R for Storage tests, then Up from Preset to reach SCI2 card check.
   Press A to open and A to run. Expect PASS, 64 matching sectors and
   zero SCI writes **during the check**. Repeat once. Boot totals include
   ordinary startup work and the original SCI comparison reads.
2. In GD Play press Y for Options. Read the Virtual VMU preference and
   slot. Note Region-free, change it, wait for confirmation and use X to
   reload. Check it after a cold boot, then restore the original choice.
   If this disc normally prompts for a virtual card, the picker can also
   be inspected and dismissed. GD Play can launch automatically otherwise.
3. In Games press START and run Scan box art. Browse folders and repeat
   the comparison. Note any unexpected audio drop or storage error.
   A changed CRC after writes to the card is possible.
4. If a power-off warning appears, photograph the result and switch off.
   Leave the card installed until power is off. For ordinary issues when
   storage is healthy, Diagnostics Y saves the log separately.

## What changes in 4A

The menu uses shared media sessions for the region setting, virtual VMU
preference preview, local cover cache and Wi-Fi firmware package. The
preview is read-only. The Wi-Fi updater checks for conflicting SCI pin
ownership before and after storage selection. Launch preparation retains
its own path. No reader or boot CD change is needed.

The GUI counts actual calls in the original SCI adapter, including failed
calls and split reads. Reusing an open card adds no open. Counts saturate
at UINT32_MAX. The values describe driver calls, not sectors. They exclude
SCI2, SCIF, IDE and the separate experimental async engine. The worker
logs changes by job, including opens, reads, writes, identity requests
and syncs. Key jobs include 59 for local artwork, 64 for FTP, 77 and 78
for Wi-Fi and 105 through 107 for GD Play. The separate comparison has
its own job and takes its counter baseline after prior work releases
the card. Counters reside in RAM. Saving a log is a separate operation.

## What 4B proves

SCI2 starts independently without a prior identity. It reads capacity,
addressing mode and a CRC-checked CID. The protected volume has no write
or sync callback. K-UI checks the selected extent and the mounted FAT32
or exFAT filesystem, including the declared size and end of the cluster
heap. It samples the first 64 logical sectors and checks identity again.
After release the original SCI path independently reads identity,
geometry, volume boundaries and the same sectors. Comparison uses every
byte. CRC32 is shown for repeatability. Two 32 KiB buffers exist only
during the check. The result contains no CID.

The check is a sample, not a full filesystem verification. It refuses
conflicting owners and other transports. A disagreement or unsafe release
halts storage until power-off. Success grants no permission to write.
In this build ordinary sessions used the original SCI identity and handback
checks. [Batch 4C](sci2-native-menu.md) moved them to SCI2.

## Build and host evidence

- The clean SH-4 distribution build passed 1,556 admission checks.
  `python3 tests/test_sci2_gui_link.py` verified the linked diagnostic,
  menu routes and separate launch dependencies. The reader input digest
  remained `e3d7cf57769b1e0c4da15976ea06eaa81cded40a1d1c01feb1ea584da958f273`.
- `make test-sci2-gui-scans` passed, including 207 gate cases, 140
  read-only comparisons across FAT32 and exFAT with whole volumes and
  MBR partitions, and 16 cover-session cases. Faults included a volume
  one sector too large, swapped cards, a changed final byte, cancellation
  and failed release. Both Wi-Fi fixture suites and 44 existing cover
  cases passed.
- GD Play region and VMU preview tests passed with both route settings.
  Host checks also passed for 860 VMU image and import scenarios,
  capture and verification, FTP, audio, updater recovery and shell input.
- The ZIP's extracted GUI passed eight complete boot loads and two
  double-corruption refusals on host images. No console timing was
  measured here.

The GUI payload is 4,043,960 bytes and the runtime image uses
8,172,388 bytes before dynamic allocations. These figures
are distinct from the console's live RAM display.

Archive `KUI-SCI2-4AB-17DEC2026-1548CST-87b4aa55c47e.zip`

SHA-256 `bbe7f3817141d719436f516c474847d1e8bc5e29ab936977f05412a5334fa828`
