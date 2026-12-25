# Manual page downloads and recovery

Test GUI `6eb84c64a1a0` follows [f9c4ce8028ba](gui-scan-folders.md).
The reported wait on Dave Mirra Freestyle BMX was on page 11 of 17.
The on-screen count advanced about 1 KiB in 39 seconds. The page finished
about ten seconds later. There was no packet trace from that console.

## Reading the screen

Open **Games → START → Scan from internet** with manuals enabled.
The status line shows connection setup, waiting for page data or
receipt of the page. Elapsed seconds count the whole current attempt,
including redirects. K-UI updates this line while polling for network
data. DNS lookups and synchronous work can delay an update. The byte bar
counts authenticated body bytes and rounds down to whole KiB while the
page is in progress.

If a retry starts, the current page starts over. The previous pages stay
in the temporary book during that scan. Press **B** to stop safely.
Stopping discards an incomplete book. The next scan will reuse complete
books. To try this change, choose any game with a missing manual and an
available page source. If the Dave Mirra manual already opens, keep it.

## Fewer lookups

The first page uses the public Archive item URL. The client learns a
server address only from a successful buffered JPEG with matching end
markers and an exact HTTPS BookReader URL. The server, item, path, page
number and width must agree. The client keeps the address only for this
book. It requests the next page on that server using normal authenticated
HTTPS. The original address remains available if the host goes away, the
page is missing or the transfer stalls. After such a failure K-UI drops
the shortcut for the rest of the book. Ordinary cancellation, rate limits,
TLS validation failures and storage errors do not trigger that fallback.

## Slow transfers

The original 15 seconds of complete network silence still trigger
recovery once the body starts. Previously a few incoming bytes could
restart that timer over and over. Now, after data begins, K-UI also
checks for 2 KiB of new inbound data within 20 seconds. It counts
fragments of an encrypted record here so slower links can make progress
before a full record becomes available. The last attempt allows 60
seconds for those 2 KiB. Neither interval is a time limit on the full
page. The original address allows up to 90 seconds for the initial
response across redirects. A reused server gets 30 seconds when a
retry is available. The client checks these limits as it polls.

A retry discards any buffered portion of the current page and rolls back
any partial writes to that page's starting offset. The retry rebuilds
the original address and runs at most once for that page, within the
three-retry limit for the entire book. K-UI validates the assembled
book before installing it. Other downloads keep their existing policy.

## Host checks

All 17 Dave Mirra scans passed the production manual parser. Page 11 was
65,186 bytes. All pages fit the usual 96 KiB buffer. The direct and
original routes returned identical bytes for pages 10 through 12.
Host timings included a proxy. Most host time elapsed before the first
byte. This cannot identify the exact cause on the console.

A synthetic 17-page test exercised one redirect and 16 direct page
requests. That uses 18 HTTPS requests instead of 34 if each public
address redirects once. A second case interrupted page 11 after
1,024 bytes and recovered just that page. On simulated FAT32 and exFAT
cards both final books matched the expected SHA-256. Repeat scans
needed no network connection. Other tests exercised the production
TLS and BBA socket paths with simulated delays, cancellation, redirects,
low memory, invalid data and failed writes.

No physical Dreamcast timing has been measured for this candidate.
