# SCI2 menu and distribution checks

The menu build is `d213e874433e`. The [V4 CD-R](sci2-boot-candidates.md) was
confirmed on the console before this change. On 17 December the owner confirmed both
console checks below on this menu build. The owner also reported slow
browsing in the separate [Virtual VMUs list](virtual-vmu-browser.md).
These checks did not measure game launch times or CD music.

## Use the manual copy

Power off and back up the files you are replacing. Merge the supplied
`KUI` folder into the existing one. Keep the rest of the card intact.

| File | Build | Purpose |
| --- | --- | --- |
| `KUI/boot.kui` | `d213e874433e` | Automatic startup from CD |
| `KUI/runtime.kui` | `d213e874433e` | Start K-UI and fallback. Identical to the first file |
| `KUI/tools.kui` | `f846ecf18e03` | V4 Card tools on the physical card |

Cold boot from your current V3 or V4 disc and check the GUI build in
**Diagnostics**. Restart K-UI can select an older bank. Keep the existing
games, readers, settings, music, media and saves. To undo the change,
restore the original files together with power off. If there was no
previous Card tools file, it is safe to remove just the new one.

1. Open Games and check the last selection. Browse the VMU backup titles
   and page through the list. This checks the shared startup read and index.
2. In Files, page forward and back in a populated folder. Check that the
   first page and sort order are correct after returning.

No game launch, save restore, deliberate card failure or new CD is needed.

## When the card stops responding

The SD GUI keeps the first serious storage error on screen when a log
cannot safely be saved. Failed data transfers include the operation,
starting physical LBA and block count. This range alone cannot identify
a bad sector. A transmit timeout retains the call count and time.
A busy session can recover. If the banner says to power off, photograph
the message and power down before moving the card. The existing Verify
read retry and the refusal to replay writes are unchanged.

## Measured menu work

The first frame retains its own storage check before the drive stops.
After that, the worker reads system settings, the Games cursor and the
VMU hub preference on one protected mount. Previously it also opened a
write-capable Games session for the last two reads. The worker publishes
the cursor and preference after release. Failed release discards them.
A missing preference can still be read when the hub opens. No filesystem
handle is shared across the drive stop or with another worker.

| Host case | Before | After |
| --- | ---: | ---: |
| Startup worker storage sessions | 2 | 1 |
| 63 backup rows on exFAT, device reads | 2,133 | 281 |
| 63 backup rows on FAT32, device reads | 2,161 | 282 |
| Files short backward seek, directory passes | 2 | 1 |

The 96 MiB fixtures contain 60 saves and three image entries. The index
can keep up to 32 sectors in memory during that walk. If allocation fails,
it reads normally. The buffer is released on success, cancellation and
error. Page turns continue to use the sorted index without SD reads.
Restore, preview, image verification and writes do not reuse its sectors.
Files keeps eight sorted rows and handles a missing or near-start anchor
without rewinding. Console timing remains unmeasured.

## Distribution and automation

The [distribution builder](../tools/software_distribution.py) uses the
pinned Card tools payload and [original disc layout](../resources/boot-disc/README.md)
to reproduce the approved three-copy V4 CDI. It checks the full SHA-256
before delivery. Earlier V3 packages still verify. Installing an updater
bank leaves the physical files and disc alone.

The [SCI2 workflow](../.github/workflows/sci2.yml) runs independently on
pull requests, main pushes and manual dispatch. Its host job exercises
native I/O, failure handling, VMU and file operations, browsing, scans,
capture, Verify, Advanced CRC, boot fallbacks and distribution checks.
The SH-4 job inspects the linked GUI and builds a separate V4 test image
with the source revision. That image exercises the build and recovery
tests. Public bundles use the pinned V4 from the console run.

Local checks passed for both SH-4 GUI channels and both temporary full
distributions, including 1,556 admission checks per GUI. Both distributions
had 137 managed files. The reader inputs, game modules, boot stages and
FTP code are unchanged. The independent workflow has not run on GitHub
for this local build.

The host exercised 804 VMU cases, 26 File Manager cases and eight storage
report cases across FAT32 and exFAT. Cold startup from the manual ZIP
passed eight full GUI loads and four Card tools loads with no card changes.
The test refused two cases with both GUI files corrupted. The V4 disc
test recovered distributed damage and refused unrecoverable damage.

## Delivery record

- Manual ZIP `KUI-SCI2-Menu-17DEC2026-2245CST-d213e874433e.zip`
- SHA-256 `629388b5f316645f5649d88d5c878d3d3e62988b81e174399529cfd6321efd5d`
- Source in the build archive `d213e874433e9ad6b90979f3f186ba32aebde08f`
- Identical tree on main [`93e9c96962f2`](https://github.com/TacitusVox/K-UI-NeXT/commit/93e9c96962f27607bfbbd83360b4a57ca50ee352)
- Payload CRC32 `1ce395d4`
- Reader inputs `e3d7cf57769b1e0c4da15976ea06eaa81cded40a1d1c01feb1ea584da958f273`
