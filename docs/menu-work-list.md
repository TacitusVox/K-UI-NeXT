# K-UI menu work list

On 23 December 2026 the owner asked for a review of everything in K-UI except the
game readers. The reviewers' reports are in
[evidence/gui-review-2026-12-24](evidence/gui-review-2026-12-24/README.md). The speed
changes and the fixes from that review are being made on the thread's own branch, one
behaviour change per commit. This page lists what the owner approved beyond them.

On 24 December 2026 I proposed six changes. The owner's answer: "Add all of your
recommended changes to the list except from #5. I have a limited number of CDs, so if I'm
going to burn yet another one, I want [the strongest model at max effort] doing a deep dive
on the boot disc to add as much functionality and to tighten the code as much as possible."

Later that day the owner added two changes to the scan: "when scanning for internet media
there should be a refresh of the library first, because it errors if it looks for a folder
that is no longer there", and "Perhaps it can all be boiled into one function? Without an
internet connection it will just scan the discs."

**State on 25 December 2026:** Everything approved here is built and on the thread's
branch, checked on a PC. None of it has run on a console, and no K-UI with it has been
built for delivery. The record, with figures, console checks and open questions, is
[What changed on 24 and 25 December](menu-changes-2026-12-25.md). The boot disc study is
done as well; its list waits for the owner's choice.

## Approved

| # | What the owner approved | Findings |
| --- | --- | --- |
| 1 | File Manager gives a second, clearer warning before it deletes, moves or renames the folders that hold saves | TOOLS-U7 |
| 2a | One failed download no longer ends a box-art scan, and Retry includes it | NET-B1, NET-U3 |
| 2b | A scan continues where the last one stopped, and can look at new games only | NET-U1, NET-U2, NET-B2 |
| 2c | A scan reads the card's folders first, and a folder or game that is gone is skipped instead of ending the scan, in Retry too | found by the owner |
| 2d | One scan instead of two: Scan box art and Scan from internet become one | the owner's idea |
| 3 | Free card space: the largest games first, mark several items and delete them together, delete a game from its own options page | TOOLS-U2, TOOLS-U3, TOOLS-U4 |
| 4a | X opens a game's manual from its launch page | SHELL-U3 (the manual only) |
| 4b | Continue the last game from Home | SHELL-U10 |
| 6 | Play a whole folder of the owner's own songs | AUDIO-U2 |

### One scan instead of two (2d)

Built as "Scan games" in Library options. For all games it reads the folders, then each
disc's own art and title, then downloads what is still missing. Without a connection it
scans the discs and says so; that is not an error. Connection has an Off choice for a scan
of the discs only. "Selected game" and the quick Refresh library stay.

Until a K-UI with this is installed, START, then Refresh library before Scan from internet
avoids the error.

## The boot disc: a study of its own, before the next CD is burned

Change 5 was to load K-UI during the boot disc's three-second countdown (START-H1). It is
not to be made on its own. The boot disc gets one deep study first, for features as well as
speed. The owner gave the go-ahead on 24 December: it starts once the menu work on this page
is finished and pushed.

**Done on 25 December 2026:** [the K-UI boot disc, what to pick before the next CD is
burned](boot-disc-study.md). Nothing is built until the owner has picked from it.
The owner has approved its first step alone, [a program that only
measures](boot-disc-measure.md), run from the card.
On the same day the owner picked rows 4 to 12; [the plan](boot-disc-plan.md) is written, and
nothing for a new disc is built yet.

What it can start from:

- The owner's disc is [V4](sci2-boot-candidates.md), build `f846ecf18e03`, burned and
  working since 17 December.
- A new boot program can be tried from the card before a CD is burned: it is the same
  program as `KUI/tools.kui`. Press B during the countdown and choose Card tools. V4's
  program was accepted this way first. That route does not exercise the disc's first
  stage, the first card read after a cold start, or the automatic start.
- START-H1: the countdown and the 4.0 MB read run one after the other. The owner measured
  the card part on 24 December: [about 3.6 s](sci2-boot-candidates.md#load-time-on-the-console-24-december-2026)
  after the 3.0 s countdown. Overlapping them could save up to 3 s on a start without a
  button press (worked out, not tried). Pressing A during the countdown already skips it.
- START-H7: the image is read in chunks that start in the middle of a sector. The part in
  `src/core/runtime_file.c` reaches the boot disc only with a new CD.
- From the owner's photos of the log page: the key hints at the bottom are drawn over the
  backdrop's credit lines and are hard to read.

## Not approved

Every other idea in the reports is still a suggestion, including smaller preview clips,
noticing games that were added on a computer, and a card-space forecast before a scan.
