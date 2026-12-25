# SCI2 shared GUI storage

**16 December 2026 · host checks for the original handoff build**

For current builds see [SCI2 storage](sci2-closeout.md). This page records
the earlier transition from SCI to SCI2. Current shared sessions check
identity, geometry and the volume sample through SCI2 from the first read.
A refused session never retries on original SCI.

The manual test build is `a8131c10cc94` from commit `a8131c10cc948577eb246c86739f95de4b4e4e79` on
`codex/sci2-shared-storage`. Its parent line is main at `84ac74cf35fc`.
The only replacements are identical physical copies of `KUI/boot.kui` and
`KUI/runtime.kui`. All 70 distribution files match the original manifest.
The ZIP includes the individual file hashes in `inventory.json`.

| Item | Value |
| --- | --- |
| Test package | `KUI-SCI2-Storage-16DEC26-2038CST-a8131c10cc94.zip` |
| ZIP SHA-256 | `4760388c51282f160804252a33546ef9425d4e828d28f2f218e668bb4b315ad0` |
| Each physical GUI SHA-256 | `9dda1585b24b9f2033303f3e05d02c216bc529509d64ea264715a80a09b5d644` |
| Payload CRC32 | `c0506bfa` |
| GUI memory image | 8,384,708 bytes within the 8 MiB limit |
| Unchanged reader inputs SHA-256 | `e3d7cf57769b1e0c4da15976ea06eaa81cded40a1d1c01feb1ea584da958f273` |

## What uses the shared sessions

The SD runtime enables `KUI_SCI2_STORAGE_GUI=1` with the existing SCI2
ripper. The switch can be disabled for comparison. The network scan and
ripper have their own switches. SCIF and IDE/CF retain their own drivers.

* File Manager uses protected sessions for browsing and viewing. File edits
  use a writable session. Music preload, player reads, pictures, themes,
  settings, screenshots, reports, system maintenance and updater storage
  also use the shared interface.
* Games browsing reuses a mount across eligible jobs. Music and previews
  can stay active with bounded two-sector receive windows, starting with the
  first partition read. A scan gives up the browsing mount before taking
  its own. A stopped scan can still finish its report with Stop held.
* VMU Manager uses the new SD path for backup, import, inspection, restore
  and virtual card management. Existing identity checkpoints query the
  live card. Single-save operations that require SD protection finish that
  step before changing the physical VMU. Bulk operations retain counts of
  completed saves on failure. Maple and in-game VMU handling are unchanged.
* Recovery, repair and saved-read tools use checked sessions. Local
  converted captures and CD audio capture join raw GDI. Resume and Verify
  use the existing capture handoff. Repaired output must match its receipt
  when reopened read-only. The PC destination reads its configuration on
  a protected local session and requires release before connection.
* Quick, Compare, Soak and eligible advanced benchmark rows measure SCI2.
  A measured session must sync, close and return the same card before a
  separate SCI2 session saves history. Its preflight checks the original
  identity again. Measurements exclude this work. History, details, JSON
  and CSV distinguish drivers. SCI2 uses a versioned result. Older GUIs
  skip those records and reserve their IDs. Existing SCI records still work.

## Original SCI use in a8131c10cc94

Build `a8131c10cc94` used original SCI for discovery, independent volume
checks and card handback. The gate compared 8 sectors for read-only
mounts and 64 for writable mounts. Write protection survived remounts.
An uncertain release could halt storage until power-off. The GUI never
replayed a refused handoff or an ambiguous write on the other driver.

Original SCI also handled saved-rip selection, trial verification, the
async probe and jobs ineligible for handoff. [Batch 4C](sci2-native-menu.md)
moved shared sessions to native SCI2. [Batch 4D](sci2-special-paths.md)
extended that policy to saved jobs, capture and the normal card check.
Launch preparation, loader probes and game readers kept their own paths.

## Host checks

* The SH-4 distribution candidate compiled from a clean code tree. All active
  GUI lines were contained. The runtime package and 1,556 admission checks
  passed. The cold-boot harness compared the entire loaded payload including
  its transport marker on FAT32 and exFAT. It covered the primary file, a
  missing or corrupt primary and the recovery copy, with zero boot writes.
* `bash tests/run_sci2_network_gate.sh` passed 207 simulated cases under
  ASan and UBSan. They include card swaps, protected writes, audio guards,
  timeout and sync faults, stopped reports, history handback and quarantine.
  `bash tests/run_sci2_games_scan.sh` and the media batch tests passed.
* `bash tests/run_sci2_ripper.sh` passed, including 16 format and filesystem
  combinations, failed handoffs and repaired-receipt checks. The salvage
  session, revalidation, saved-read and repair-copy suites passed 448 checks.
* Host filesystem fixtures covered File Manager, music, storage results,
  VMU backup and import, and 140 maintenance cases. These exercise application
  behavior independently of the simulated driver. They cannot establish
  console bus timing, throughput or long-session behavior.

## Original console procedure

With the console off, save the existing two GUI files together off-card.
Merge only the ZIP's KUI folder into the existing installation. Cold boot
from CD. Menu Restart can choose a saved bank. Leave banks and selectors
in place. Check for `a8131c10cc94` on the first Diagnostics line.

1. Press R in Diagnostics, choose Quick under Storage tests and start it.
   Look for SCI2 in X Details, verification after remount and zero errors.
   Confirm that History and baseline shows the same SCI2 run.
2. With music playing, browse folders and copy an expendable file with File
   Manager. Check that music resumes. Reopen the copy after a cold boot and
   compare it with the source.

For an optional VMU check, inspect an existing backup and create another in
a fresh folder. No game launch, restore or deletion is needed. If storage
halts, note the operation and error and power off before removing the card.
To roll back, restore both prior GUI files together and cold boot again.
