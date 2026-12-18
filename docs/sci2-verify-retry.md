# SCI2 4D R2 console test

Build `f9d19c37f152` follows [4D](sci2-special-paths.md) on
`codex/sci2-shared-storage`. The owner [confirmed a fresh rip and standalone
Verify](game-media-reuse.md) on R2 with no visible retry notice. That run
does not establish whether a timeout can be recovered on hardware.

## Standalone Verify

On 4D the stream CRC passed when the disc finished ripping. The owner immediately
ran **Verify saved files**. The menu remained responsive during a storage
halt with the message “No log. Power off. SCI2 read / timeout”. Music stopped.
The stream CRC covers the capture stream. The saved files still need a
complete readback. The message identifies an SD read timeout and leaves
the initiating hardware condition unknown.

R2 permits one retry during the read-only part of standalone Verify.
The unchanged fast path reads normally. On a timeout, the same card
must still be ready after a clean multi-block stop and deselection.
The bus, DMA and drive must be idle. Stop, poison, a controller fault
or a changed identity rules out a successful recovery. The session holds
the transfer and audio permissions across the operation. It checks the
live card ID before and after reading the entire original range again
with bounded reads and block CRCs. The limit is 256 sectors per request.

The previous buffer's hash cursor survives the reread. Its DMA callback
is suspended while the destination is replaced. The normal file digest
checks still have to pass. A second timeout or an unsafe state ends the
operation. No retry applies to writes, Resume, inline rip checks, VMU
operations or game readers. If the controller provided a specific fault,
it retains priority. Otherwise a failed timeout can show the physical
sector after L and the block count after n.

## All missing media

The last title could stay on screen for minutes. The original run has
no timing evidence to distinguish a slow final asset from the closing
steps. R2 shows the active step and adds a timer after three seconds
without a new message or byte count. Diagnostics records the last asset
time separately from network close, artwork, SD release, card preparation,
report publication and final synchronization. Existing HTTP timeouts and
report file format are unchanged.

A scan still checks for old artwork before making downloads. The SCI2
worker skips the second pass when no cover was installed or changed.
This includes detecting a changed link even when its pixels already
existed. During cleanup, directory lookups reuse temporary storage.
Reference records are still read and validated. The temporary cache is
discarded before the sweep. Tests with 256 selectors and links recorded
1,641 sector reads on FAT32 and 1,477 on exFAT, with the shared artwork
retained and one confirmed orphan removed. These counts cover one changed
inventory pass. They cannot predict elapsed time on the Dreamcast.

## Original R2 console procedure

1. With power off, keep the old GUI pair for rollback and replace both
   files from the ZIP. Cold boot from CD and confirm the build ID.
2. Keep music on and use **Verify saved files** with the existing completed
   rip. Record the final verification message and whether it mentions one
   SD read retry. A clean pass without a retry is useful.
3. If storage halts, photograph the full screen and power off. Leave the
   card inserted until power is off. Do not attempt to force a log write.
4. On success run **All missing media** twice. If there is a delay, note the
   active message. On healthy storage, save Diagnostics with Y and retain
   the scan report before starting another scan.
5. For an optional exact repeat use a different folder and enough free space.
   Start standalone Verify immediately after a new rip's stream CRC passes.

## Host evidence and package

- 64 standalone Verify cases on each filesystem, including repeated
  timeouts, failed identity checks, Stop, CRC failures and unsafe states.
- The SPI and DMA model injected a missing response or data token after a
  partial transfer. A clean stop allowed a byte-exact 128 KiB reread.
  Failed stops and single-block timeouts stayed ineligible.
- Capture handoff, FTP, native storage, VMU, importer, media scan, audio,
  browser, updater and Advanced CRC regression checks passed. These
  included cancellation during network close and failed report sync.
- Both GUI configurations compiled. The SH-4 link check and 1,556
  distribution checks passed. Host cold-boot tests loaded the full GUI
  eight times and refused both double-corruption cases.

The archive supplies only the two identical GUI files, README and inventory.
Reader inputs match 4D. No game reader or bootstrap code changed.

- Archive `KUI-SCI2-4D-R2-17DEC2026-1757CST-f9d19c37f152.zip`
- SHA-256 `119601840465d6d5ab3cfb7d666717385b2b7a329ab5efec1abcd63d708f8f03`
- Source `f9d19c37f152f56e3bab423c61417def1a11de40`
- GUI payload CRC32 `75bdfac7`
