# Large manual pages and Kanon

Test GUI `e38ccd5911b7` builds on `a4102428ac24`. Install the two identical
GUI files and the matching, unchanged preview.kav together. Keep existing
game readers and saves. See [AVC previews](gui-avc-previews.md) for the
build recipe, decoder dependencies and rollback procedure.

## Manual transfer

When a JPEG crossed the 96 KiB buffer, K-UI flushed part of the page to
SD. The previous check could only see the end of the image, so it dropped
the server hint. The next page used the public address and its longer
first-response allowance. K-UI now keeps the two bytes at each end over
all chunks, including split markers. Only a completed request with
matching JPEG markers and an exact page URL can teach the next request
a route. The low-memory fallback, whole-book validation, retry limits,
cancel handling and checks before publication remain in place.

A host replay used synthetic JPEGs with the 16 observed Toy Racer page
lengths. The old client used the public route six times and the direct
route ten times. The new one used one public and 15 direct requests.
This checks routing decisions. It cannot predict whether the remote
host will keep the connection open or how long a console scan will take.

## Preview transfer

Ogg downloads stop at a page boundary determined while reading. K-UI
shows received KiB because the full movie size can be much larger.
The US Generator Vol. 1 recording retained 4,228,655 bytes in a host
check. The 4,608,000-byte cap is unchanged. Indexed AVC transfers still
show their known totals.

For Kanon (Japan), T20105M, choose Games, START, Scan from internet,
Selected game, Previews, then Start scan. The new fallback uses a
[Japanese Dreamcast commercial](https://archive.org/details/Kanon_2000_NEC_Interchannel_JP.mpg)
starting three seconds in. Its first 1,278,232 bytes yielded a ten-second
KPV2 with sound in the host converter. The original seven H.264 releases
remain available. This build does not include the wider catalogue trial.

A normal scan keeps installed assets. Retry failed downloads handles
connection failures and skips newly mapped sources. No conversion on a
computer is required. Hardware timing and playback remain unverified.
