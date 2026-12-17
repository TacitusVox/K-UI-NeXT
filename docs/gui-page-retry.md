# Reading the backup list and internet scan

Test GUI `88ac3c40a770` follows [90c57584be05](gui-backup-sort-scan.md).
The console feedback describes the earlier build. The new build has host
and SH-4 checks. A physical console run is pending.

## VMU list

Small bars used to mark other visible rows whose full title matched the
selected one. A different selection could clear all of those marks, and
two long titles could look identical after clipping. The exact cause of
any flicker while the selection stayed still is unknown.

The list now highlights only the selection. **Same title 2 of 12** means
the second entry among twelve with that title, including other pages.
Different slots, settings and character saves can share a display title.
Check the folder, time and filename for the exact file. Backups retain
their order and identity. Image rows stay separate. The summary comes
from the sorted index with no additional SD reads.

Open **VMU tools → Backups & restore**, move among the Silver or Toy
Commander copies, then move to another title. Use **X** to refresh.
The selected path should remain the same if the file is still present.
You can do this check without writing a save.

## Re-Volt manual

The reported 17/56 KiB pause is consistent with an incomplete transfer.
On the earlier build the counter updated only after bytes were accepted
by the filesystem and could lag the actual progress. The screen alone
cannot show why the next bytes were late.

The Games scan uses the mounted filesystem. On an SCI card, sector writes
go through the regular SCI driver. The SCI2 capture writer is inactive.
No reader or storage driver changes are required.

- **Games checked** counts finished checks. Cached games can count before
  a connection is needed. A stalled first game stays at zero. A failure
  on the first game still produces a report.
- A 96 KiB temporary RAM buffer lets a typical page finish receiving
  before writing it to SD. The twelve previously measured Re-Volt pages
  were each below 88,000 bytes. Larger pages can stream in chunks. If
  the scratch allocation fails, K-UI uses the streaming path.
- The 90-second initial idle allowance accommodates slow page generation.
  Once the page body starts, the next 15 seconds without incoming wire data
  trigger a fresh page request when the retry budget permits. The timer
  measures inactivity, so a slowly progressing page can take longer.
  Each page can retry once, up to three retries for a book. A server or
  connection failure can use only the first retry. Earlier completed
  pages remain in the temporary book. A repeated failure can fall back
  to the original PDF for reading on a computer.
- Cancellation, rate limiting and card errors never request another page
  automatically. Cancelled partial books are discarded. Completed files
  remain in place. A later scan restarts an incomplete book.
- The last newly downloaded KDM in this scan can serve another title
  with the exact same Archive item identifier and page count. Each game
  gets its own file. The staged copy must match the received book's CRC,
  including the offset table, and pass the viewer's page checks before
  publication. K-UI never propagates an arbitrary existing manual. This
  hint expires when another book is downloaded or the scan ends.

## Repeating the check

In **Games → START → Scan from internet**, choose **All of /Games** with
**Manuals** on. To isolate the manual, turn off **Box art** and **Previews**.
All three retail Re-Volt editions use the US English book. Completed KDMs
are reused. No manual deletion is required. If a scan stalls, **B** requests
a safe stop. Save `/KUI/media/last-scan.txt` before starting another scan.

A synthetic three-disc library used the exact regional product codes.
On FAT32 and exFAT, page 2 stalled after 17,796 of 56,410 bytes. The
download took 13 page requests, including one retry. Two copies were
made locally. The SHA-256 of each of the three independent files matched
a separately generated expected book. A second scan opened zero network
connections. The 81 HTTPS cases include the production TLS and host BBA
socket path with controlled delays. These checks reproduce the symptom
without establishing the cause on the console.

The SH-4 build uses the same reader input fingerprint as the previous GUI.
The installation ZIP contains only instructions and two GUI aliases.
