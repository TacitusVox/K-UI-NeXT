# K-UI Disc Ripper review and cleanup

14 December 2026 · Local branch `cleanup/disc-ripper` · [Source baseline 2a1679b](https://github.com/TacitusVox/K-UI-NeXT/commit/2a1679b417c54506844a5b88a06f32fdf46ed69f)

**The highest-impact fixes concern when K-UI calls a rip or a repair complete.** A completed Quick Resume could publish changed saved bytes despite end readback being enabled. An in-place repair of an imported dump could finish with a sector still unresolved. Both cases now have regression tests on FAT32 and exFAT.

This review follows the optical drive, local and PC destinations, capture, checkpoint selection, verification, export, repair, salvage and desktop verification. It includes the settings, progress reports and benchmarks that exercise those paths. The changes leave the game readers, boot sequence, updater, UI layout and installed files alone. The drive adapter is shared code.

## Cases that changed the result

| Priority | What could happen | New behavior and test |
| --- | --- | --- |
| High | A CRC-only job stopped after the last track checkpoint. After one byte changed, Quick Resume checked sizes, skipped the requested readback and wrote final metadata. | GDI and BIN/CUE both refuse the changed job with zero writes. A full prefix check that already verified the entire job is still sufficient. See `test_capture_integrity_images.py`. |
| High | A failed sync while stopping could appear to be a clean Stop. An unreadable checkpoint could be confused with a damaged record. | A sync, checkpoint or close failure takes precedence over Stop. I/O errors halt selection. A readable torn record can still fall back to a valid older one. The original FatFs fault test already stopped on close. The explicit read check removes that dependency. |
| High | The final hole in a repair could be left unresolved, particularly when revisiting an imported GDI. Retained CD descriptors could disagree with the repair output. | Repair checks outstanding sectors before completion, checks existing CUE and GDI bytes before reuse, preserves disc numbering, and checks the repaired bytes against the completion receipt. See `test_repair_copy_images.py` and `test_capture_repaired_images.py`. |
| High | A drive command could return success with an incomplete DMA transfer. Audio has no sector parity to detect stale bytes. | The adapter checks the reported byte count. A short result is retried through the existing fallback. If firmware ownership cannot be released, the adapter blocks further use pending reset. See `test_disc.c`. |
| High | Conflicting storage reads could be forgotten if a scan later stopped or hit a read error. | The conflict marker survives those exits. If the marker cannot be saved reliably, recovery is blocked for the rest of that boot. A subsequent clean recheck is still necessary for a marked job. |
| Medium | A newer salvage header with a valid CRC and unsupported reserved fields could hide an older resumable job. The PC verifier could miss disagreement at an intermediate journal boundary. | Discovery, Resume, completion and revalidation share header checks. The PC tool checks each committed prefix and the reconstructed original data. An altered prefix that passed the old tool now fails at sector 31 in the test fixture. |
| Medium | With one retry allowed, a failing DMA request and the PIO fallback could try the same starting sector three times. Nondefault limits could disappear from progress. | One initial attempt and one retry now mean two total attempts. The supported limits of 1, 5, 10, 20 and 50 are honored in configuration, capture, progress and the benchmark. |
| Medium | The PC receiver timed out while the drive was busy. Stop could cut off the final checkpoint. | An established session can idle for 15 minutes between requests. Negotiation and partial frames retain 15-second limits. Stop allows one shared 15-second window to finish mounted I/O. A stale local selection cannot silently choose a PC job. |

## What was simplified

- **Capture and drive.** DMA and PIO share validation and retry logic. The benchmark and normal capture use one adapter for serializing IDE transfers on the shared bus. One operation emits one DMA summary. The final 150 sectors of a GD track near leadout still use the existing single-sector policy.
- **Hashing and progress.** One rolling SHA-256 state follows the active track. Completed digests live in the checkpoint. On Resume, the committed prefix rebuilds the state for the partial track. Progress accumulates actual saved bytes, including 2048-byte output. The two CRC passes around a storage write remain intentional. They catch changes to a live source buffer.
- **Files and references.** One track writer serves all three manifest schemas. Publication and repair verification use the same descriptor encoding. Catalogue matching indexes track numbers once and rejects ambiguous duplicates. A direct CRC-only manifest's all-zero SHA field is handled as absent for comparison.
- **Exports.** CSO and ZSO write blocks sequentially with batched index updates. CHD batches map entries. Verify decodes existing files, compares their contents with the source and checks their lengths and hashes without running the compressor. Cooked GDI is handled only by the dedicated writer.
- **Recovery.** Imports and recovery share geometry, anchor selection and audio checks. A repeated constant 16-bit sample cannot identify a disc. Retained repair checkpoints with the same generation must agree byte for byte. Discovery reads the salvage directory once, and the worker reuses its idle candidate buffer for short drive recovery probes.

## Measured effects

These are host observations. They do not establish a Dreamcast throughput improvement.

| Measurement | Baseline | Cleaned-up code |
| --- | ---: | ---: |
| Static zero-initialized storage in `capture.c`, GCC x86-64 at `-O2` | 215,968 bytes | 205,760 bytes |
| Temporary allocation to preserve buffers during an identified salvage recovery | 78,160 bytes | 0 additional bytes |
| Opens of `patches.bin` by the PC verifier on a 512-target fixture | 1,025 | 2 |
| Attempts at the failed starting sector with one DMA retry | 3 | 2 |
| Send calls for a 4 KiB write in the simulated 8 KiB transmit window | 3 | 1 |
| Send calls for a 16 KiB write in that model | 4 | 3 |

The 1,025-block CSO/ZSO fixture now requires two backward index writes. The CHD test counts compressor calls and requires zero additional calls during Verify. The 10,208-byte static reduction applies to the capture translation unit only. The PC transport uses 80 additional bytes of frame staging space.

## Compatibility and test coverage

The baseline and updated host builds generated **144 byte-identical files in 14 paired FAT32 captures**. Each of the seven formats ran once with Mode 1 data and both hashes and once with Mode 2 data and CRC32. The two cases per format cover a subset of possible settings.

| Output | Files compared across the two cases | Verify of original | Resume from original |
| --- | ---: | --- | --- |
| Raw GDI | 20 | Zero writes | Exact |
| BIN/CUE | 22 | Zero writes | Exact |
| CSO | 16 | Zero writes | Exact |
| ZSO | 16 | Zero writes | Exact |
| CHD | 22 | Zero writes | Exact |
| GDI 2048 export | 28 | Zero writes | Exact |
| Direct GDI 2048 | 20 | Zero writes | Exact |

Uninterrupted comparisons include both checkpoint slots. For interrupted jobs, Stop can add a checkpoint, so the comparison checks every published file and excludes only the checkpoint slots. The harness uses a fixed test build ID. Real releases record their own ID.

### Host tests

- All 16 capture, benchmark, destination, catalogue and settings integration suites passed, along with all 20 shipped configuration files. Faults included truncated tracks, changed source buffers, wrong sector addresses, stale metadata, read/write/sync errors, card-full conditions, Stop and disc changes.
- The drive and capture adapter tests covered short transfers, cancellation, failed command recovery, ownership, timing and rollback. The drive replies were simulated.
- The recovery runs covered 214 repair cases, 110 Advanced CRC scan cases, 56 legacy imports and 38 saved-identity cases across FAT32 and exFAT. The repair suite includes equal and conflicting checkpoint pairs. A conflict must leave the output untouched.
- Salvage coverage includes 442 filesystem cases, plus 42 completion, 60 session, 74 read-trial and 124 revalidation cases. The largest target map contained 8,208 entries.
- The PC destination passed 21 tests, including fragmented TCP transfers and real FAT32/exFAT volume images on loopback. The desktop dump verifier passed 14 tests. Independent zlib, LZO1X and MAME checks exercised the exported files. Native host fixtures used AddressSanitizer and UndefinedBehaviorSanitizer.
- MAME 0.251 and 0.276 each passed five CHD checks. The optional libchdr decoder was unavailable. In the mixed-track test, MAME 0.276 split CUE extraction dropped 75 audio frames before the last high-density data track. The GDI path in `tools/game_image_import.py` retained every audio sample with both versions.

## Remaining limits and practical decisions

**For valuable discs, use full Resume and enable end readback.** Existing defaults remain CRC32 with end readback off. Quick Resume plus disabled readback intentionally trusts the saved prefix CRC and size. A full Verify checks storage against the capture. A catalogue match is a separate outcome. Direct 2048 output discards raw data framing and cannot be compared with a raw dump catalogue.

Strict acquisition remains Mode 1 only. Ordinary Mode 2 relies on its supported EDC checks. The CD path still relies on a declared single-session source. The ripper preserves returned audio bytes without drive-offset correction, jitter correction or subchannel recovery.

There was no SH-4/KallistiOS toolchain or console attached for this pass. The remaining acceptance work is a target build and a VA1 comparison using the same disc, drive, SD card, SCI settings and verification options. Compare clean capture throughput and retry counts, stop and resume at a track boundary, check a mixed data/audio title, and verify a damaged-disc repair on a copy. The historical `docs/evidence/t6a-dma-probe-2026-09-20.txt` log records 75,264 bytes for 32 sectors twice. This supports the DMA length check on that setup. Other firmware revisions, physical IDE/CF and live PC adapters still need hardware coverage.
