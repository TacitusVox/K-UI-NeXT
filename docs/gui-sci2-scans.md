# Reusing HTTPS connections and resuming manuals

Test GUI `f4f73ae2bdff` follows [6eb84c64a1a0](gui-manual-waits.md).
These changes cover the GUI and its storage jobs. Hardware testing is pending.

## Manual downloads

Previously K-UI remembered the Archive image server and sent
`Connection: close` for each image. Each page still needs a separate GET.
The scanner can now send successive requests over one authenticated
HTTP/1.1 connection. It never sends a second request before finishing
the first response. This avoids repeated DNS, TCP and TLS work while
the same server keeps the connection open. Page generation, redirects
and a slow transfer can still take time.

The connection belongs to one book and one network session. Only a
successful response with a complete Content-Length or chunked body
can leave it open. The scanner closes on a host change, a close signal,
unexpected buffered data, cancellation or failure. If an idle connection
closes just as the next request starts, it can reconnect once within
the same deadline before any HTTP response bytes arrive. The existing
[per-page retry limits](gui-manual-waits.md) still apply. The scanner
never appends a second response to a partial page.

The scan can retain a run of finished pages after a safe stop, exhausted
connection retries, a rate limit or a missing page. A later scan checks
the book identifier, page count, offsets, JPEG data and checksum before
asking for the first unfinished page. The first request on resume uses the
public address to discover the current server. The file under
`/KUI/media/pXXXXXXXX.kpr` is private working data, up to 4 MiB per
item including the index and checksum. A full book still needs staging
space while an earlier checkpoint exists. The viewer opens only a finished
KDM. A valid existing PDF stays in place during an upgrade.

Recovery is best effort. No new checkpoint is written for a failure on the
first page, insufficient space, a card fault or an oversized prefix. A
damaged or unrelated checkpoint is left alone. The ordinary download can
start over. A shared multi-disc set with a cached original PDF still uses
that PDF on the fast path. Checkpoint replacement on FAT is not atomic.
Wait for a safe stop before turning the console off. This feature cannot
recover pages discarded by older builds.

## SCI2 card access in the original scan build

[Batch 4D](sci2-special-paths.md) supersedes the handoff described below.
Current Games scans check the card through SCI2 from discovery through
report publication.

Standalone BBA FTP already uses SCI2 for eligible reads and writes. The
GUI now uses the same guarded card handoff for BBA media scans (including
Auto on an SCI card), BBA browser exports, local box art scans and explicit
library refreshes or rebuilds. Browser exports remain read-only.

The SCI card must be selected and active, with the drive available and
no pending disc read, reset or CD audio owner. Music playback can pause.
The existing gate verifies the card and volume before taking over.
One scan can remount the filesystem without releasing the card. Network
and file activity must finish before the bus returns to the original
driver. An unsafe release blocks further access and reports a power-off
instruction. The last-scan report uses the normal driver after a clean
return. The SCI2 engine, FTP data transfers, game launch, game readers,
ripper and VMU operations retain their existing code.

W5500 and Wi-Fi need the SCI bus for networking. Their storage paths and
the DreamPi scanner retain their previous behavior. To exclude the added
GUI storage jobs, build with `KUI_SCI2_NETWORK_GUI=0`. This leaves the
independent FTP and capture switches alone.

## Checks and limits

- The HTTPS fixture runs K-UI's TLS and BBA socket code. Its 101 cases
  include a three-request connection with chunked and fixed-length pages,
  orderly and silent closes, a close during the next GET, extra bytes,
  a different host and a truncated page.
- FAT32 and exFAT fixtures model Dave Mirra page 11 failing twice. A new
  process retrieves only pages 11 through 17, validates the whole book
  and reopens it offline. A 13-page test simulates page 11 missing and
  later becoming available. The SCI2 tests use simulated hardware.
- All 14 Vigilante 8 2nd Offense spreads resolved in the host check.
  MagForce Racing Europe uses the US book. Page 11 maps to image index
  10. The public address and both mirrors gave the same 52,551 bytes.
  Both mirrors allowed successive requests over a single client
  connection through the test proxy. Those measurements cannot locate
  a stall on a particular console or predict its speed.
- Run `make test-bba-media` and `make test-sci2-gui-scans` for host
  coverage. Run `bash tests/run_sci2_covers.sh` for local cover scans,
  catalogue remounts and cancellation. The archive includes boot simulation,
  stack and object comparison logs.

## One console check

On BBA with the SCI card selected and the drive idle, scan a selected
game that still needs a manual. Look for **Broadband Adapter + SCI2**.
After several pages, press **B**, wait for the stop to finish, then scan
that game again. Look for **Resuming page** and open the completed book
with **X**. If another delay occurs, record the page, status, time and
byte count. Leave completed books and all saves in place.
