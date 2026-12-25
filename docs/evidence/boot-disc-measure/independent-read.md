<!-- SPDX-License-Identifier: GPL-3.0-only -->
# The independent read, 25 December 2026

One read of the source by a second reader, on the stronger model at high effort, before the commit. The owner had
approved two such reads for this step; the second was not used. The reader got the source, the goal and four questions,
not our own conclusions. Nothing was run on a console.

**Found nothing for:** a hang, a crash, a write to the wrong place, or a drive or card left in a bad state, B at any
moment included; the start marks; the start from the card and from the disc. Not looked at by the reader: the card
driver with a very large request, and the worker's stack beyond a rough count.

| No. | Finding | What was done |
|---|---|---|
| 1 | The boot program searches the whole image for the card record after the load. That time was in no figure. | Timed on its own, in the log |
| 2 | Finding the volume and mounting it fell between two figures. | Timed on its own, in the log |
| 3 | The speed of CD copies 2 and 3 held the way to them. "Ready after" is from a disc at rest, which a boot start is not. | The speed now leaves out the first command, whose time is in the log. The record says the rest |
| 4 | K-UI's checksum is timed on a cold cache. Today's load checks each piece while half of it is still cached: perhaps 10 % less. | In the record |
| 5 | Interrupts and the menu thread stay on. The real hand-over and the starter run without them: a few percent at most. | In the record. The lower of two passes is taken |
| 6 | "Program" does not hold the clearing of the program's own memory, and "drive stop" is a stop at rest. | "main" and "stop at rest" on the page; the first in the record |
| 7 | The timed check was proven to be today's starter, not the burned one. | The link check now builds the whole starter and wants the burned disc's hash. It matches |

**Found after the read, in the part the reader had left out:** the card driver repeats a late answer only for requests
of up to 256 sectors. The whole pieces were 256 KiB, so on a card with large clusters one late answer would have ended
the job. They are 128 KiB now.
