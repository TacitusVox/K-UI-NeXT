<!-- SPDX-License-Identifier: GPL-3.0-only -->
# S3 repeat launches on the combined GUI

15 December 2026. [Retained after console timing](evidence/cdda-s3-zero-tail-store/console-2026-12-15/README.md).
Use GUI `ed3f706939ec` with CD music `713ffc33dbcf`. S3 adds repeat caching to the combined launcher from Main `72ae7bfa1f48`.
The installed build and its [GitHub source](#main-integration) share one tree.
Keep `58dc682931a2` available for rollback.

## What changed

Some reviewed programs end in zero padding. The launcher identifies the
program by its shorter prefix but reads the complete executable from disk.
Previously it repeated the work of finding the program extent and SDK
on every launch. After a successful fresh check, S3 saves one record in a
separate namespace. The lookup key binds the full executable hash and the
reader and launch parameters. The stored prefix digest, prefix length and
whole length must belong to the same reviewed row. A failed check falls
back to the existing path. The first launch still does discovery. A hit
still reads and hashes the file and checks the saved proof.

See [the spec](cdda-s3-zero-tail-store-spec.md#16-s3-on-the-combined-build-15-december-2026).
Commit `94fbb250` updates the baseline, `d567cf8d2503` changes code and
tests, and `ed3f706939ec` records the reader input digest. No reader,
compatibility rule, SCI driver or user setting is replaced.

## Completed console test

`KUI-CD-Music-s3store-15DEC2026-0715-CST-ed3f706939ec.zip`
SHA-256 `18766ab909cbea70feed1a95ae7dfbed0da6628eb2febea1b140fbe94eade644`

With the console off, copy only `KUI/boot.kui` and `KUI/runtime.kui` to
the same paths on the existing exFAT card. Preserve the cache, timing log,
banks and all other files. The owner chose one appended timing log. The
package therefore leaves the survey file alone. Boot from the CD and
verify `ed3f706939ec` in Diagnostics. Menu restart may select a different
bank.

Use CD music On, Background loading New (X) and Virtual VMU Off. Cold boot
before each launch. Reach the title and check music. Run the PAL pairs in
this order. The times below come from the
[previous run](evidence/kui-launch-prep-speed/console-2026-12-15/README.md).
The last column adds `phase.mde_extent` and `detail.sdk_discovery` from
two different phases. It measures previous work, not an S3 prediction.

| PAL game | Launches | Previous preparation | Extent plus discovery |
| --- | --- | ---: | ---: |
| Dave Mirra Freestyle BMX | 1 and 2 | 11,324 ms | 2,111 ms |
| Star Wars Demolition | 3 and 4 | 10,744 ms | 1,753 ms |
| Vigilante 8 Second Offense | 5 and 6 | 11,211 ms | 2,263 ms |

Copy `KUI/apps/games/launch-timing.txt` once. Note whether each reached
the title with music. If a launch stops or reboots, save the log and note
which launch failed. No video, manual reporting gesture or control run.
To roll back, copy both files from `CONTROL/KUI/` to `KUI/` and cold boot.

Check the GUI, selected module path, build `713ffc33dbcf`, CRC `E9CBD75C`,
program size and settings before comparing `total.action_to_ready`.
On a fresh pair, expect `metric.sdk_cache_hit` to change from 0 to 1
and no extent or discovery call on the hit. Two hits can reflect an
existing entry. Preserve it. These times end before the reader takes over.
They cannot establish time to title, audio or in-game performance.

## Verification

The [evidence directory](evidence/cdda-s3-zero-tail-store) contains the
GUI size and identity checks, branch checks, reader comparisons, packaged
file identities, host fixtures and lookup probes.

- The distribution candidate was built from clean source at
  `ed3f706939ec92074d17fce82f9b861f6f82a59a`. Both GUI line checks included
  native and Windows CE work. Restoring the accepted KOS banner and newlib
  member order reproduced all 3,914,804 bytes of the accepted GUI with and
  without the disabled change. The rollback is the original archived file.
- S3 reaches only `games_retail.c` and `vmu_native_heap.c`. Code grew
  1,280 bytes within the existing alignment gap. The package grew 48
  bytes. The runtime retains 105,980 bytes of memory margin.
- All four native and 24 Windows CE reader comparisons matched. The real
  CD music and CART packages passed 140 routing cases across FAT32 and
  exFAT. The synthetic suite passed 142 cases.
- The independent read of commit `d567cf8d2503` covered sections 3.5 and
  3.6, including the write gate, repeat checks and old GUI. No blockers
  were identified. Synthetic tests exercised fresh publication, identical
  repeat seed, bad records, changed bytes, fallback and rollback.
- The initial [metadata check](evidence/cdda-s3-zero-tail-store/lookup.md)
  was followed by a [full original-program run](evidence/cdda-s3-zero-tail-store/replay/README.md)
  on 15 December. With the complete `713ffc33dbcf` payload, host admission
  held at 196 of 426 and repeat hits rose from 188 to 194. All 420 other
  programs kept both results unchanged. Rollback and reopening under S3
  matched in all 426 cases. The older reader fixture separately reproduced
  the archived answers. These checks cover preparation and saved records.
  Only the three PAL pairs were timed on the Dreamcast.
- The launch preparation, timing, VGA and all 16 exit-rule build states
  passed. LeakSanitizer could not initialize on the first standalone
  prefix run. The native cache target passed with leak detection off,
  retaining address and undefined behavior checks. Both logs are in the
  source ZIP. This run gives no leak result.
- The original witness test stopped on the same obsolete literal loop
  assertion on the accepted GUI and S3. The scan index uses
  `KUI_SCAN_FOR` there. Its new S3 switch checks pass before that point.

## Main integration

The original console label stays `ed3f706939ec`. The local and published
commits have different metadata. Their Git trees match at each step.

| Step | Local commit | GitHub commit |
| --- | --- | --- |
| Baseline update | `94fbb250` | `2f7990d042f2` |
| S3 code and tests | `d567cf8d2503` | `f49081d62515` |
| Reader input digest | `ed3f706939ec` | `ef116912ef63` |

The delivered tree is `3d9389f8a77b304715e144c7c84a483dfb73509e`.
The installed ledger and replay script use the published source so a
fresh clone has the requisite commits. The release and test logs retain
the build ID observed on the Dreamcast.

Integration commit `22c87a9e8d81` tracks the two zero-tail build switches
for the GUI heap object. Previously an incremental build could reuse the
disabled object after turning S3 back on. The reader input digest includes
Makefile.dc, so its value changed. All individual distribution pins stayed
identical. No reader recipe, game rule or updater changed.

For the local comparison only, the build ID and clean-source flag were
held at their original values. With a custom ID the normal build marks
the source unverified, which changes main-runtime.o. With identity held
constant, switching S3 on, off, on and on again in one build directory
rebuilt the heap object on both transitions and skipped it on the last
build. All three enabled GUI packages matched the [original hash](evidence/cdda-s3-zero-tail-store/size.txt).
The disabled payload matched the archived control after accounting for
the build ID in three strings and two pairs of SH-4 literals. The staged
GUI passed all 1,556 manifest checks. No comparison binary was distributed.

The [source witness test](../tests/test_games_native_witness.py) now
checks the indexed scan, the original word and bounds, the zero-tail
fallback and the exact host-only flag list. Review of the four changed
source ranges confirmed the same required discovery before refreshing
their pins. All five pins remain active. The separate Group E exit
experiments have no part in this change.
