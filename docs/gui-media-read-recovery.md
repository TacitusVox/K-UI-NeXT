# Internet scan SD read recovery

Dreamcast test build `f4274bf02227` includes the [70-clip H.264 catalogue](gui-avc-catalogue.md).
It can replace either `e38ccd5911b7` or `e914ef44946e` directly. Back up the
existing GUI files with the console off and copy the three matching files
from the package into the existing `/KUI` directory. Leave your reader
files, media, games, settings and saves in place.

## What to check

Cold boot and confirm `f4274bf02227`. Open **Games → START → Scan from internet**.
Choose **All games**, the usual missing-artwork setting, **Manuals** and
**Previews**, then **Start scan**. Leave the card inserted. The count is
the number of finished games. It excludes a game whose artwork check
was interrupted. Completed downloads should be reused.

| Result | Meaning |
|---|---|
| Normal completion | The scan did not need this recovery. |
| SCI2 read recovered | A local SD read timed out. K-UI verified the card again and retried the interrupted lookup. A successful scan report is marked **Completed (SD retry)**. |
| SCI2 SD read timed out | K-UI could not safely continue. For a repeat occurrence, open **Diagnostics** and press **Y** before powering off. Keep the diagnostic log. Use **Start scan** for a new pass. |
| Power off | Stop. Power off the console. Avoid trying to save logs or retry storage in that session. |

**Retry failed downloads** only uses recorded connection failures. A
terminal storage error suppresses report publication. Any previous
`/KUI/media/last-scan.txt` still belongs to the earlier scan.

## Evidence and limits

The reported screen on `e38ccd5911b7` showed an SCI2 read timeout with
70 games complete. One installed, 186 present and 23 unavailable assets
account for 210 checks. Artwork for *Kita e. Photo Memories* was the step
shown when the job stopped. The exact failing sector and underlying
reason are unknown. The download server and the artwork itself cannot
be diagnosed from this message.

Only the internet media worker requests the retry. It checks for a latched
storage failure before and after each asset, including lookups that would
otherwise return an apparent hit. The one allowed recovery requires the
specific SCI2 read timeout, no connection request for this asset, and a
disk mutation counter advanced once by the failed read alone. A prior
write in the lookup, an additional I/O error, cancellation, a controller
fault or an unsafe release prevents recovery.

The worker closes any previous network session, releases the filesystem,
and closes the failed SCI2 session. It requires an unblocked handoff and
the usual new guarded volume comparison. The new card ID, sector count,
addressing mode, partition layout, start and size must match the original
before mounting. The worker drops stale identity and sharing hints and
repeats only the interrupted lookup. It never replays a download or a write.
The SCI2 driver, FTP, game loaders, disc capture, VMU and decoder are unchanged.

Host checks used synthetic data. The 71-game replay reproduced the
reported counts with the old worker. A single fault in the new worker
finished with 71 games, 1 installed, 189 present and 23 unavailable.
A repeated fault stopped at 70. A fault during a network request was
not retried. FAT32 and exFAT image tests checked the actual storage and
report paths, including network teardown and a byte-identical earlier
report after two timeouts. Gate and session tests exercised a failed
single-sector read with safe and unsafe close. The SH-4 GUI uses
8,387,076 bytes within its 8,388,608-byte budget. No physical
console run is claimed.

To rerun the main host checks, use the following commands.

```sh
make test-sci2-gui-scans
make test-bba-media
bash tests/run_sci2_covers.sh
```
