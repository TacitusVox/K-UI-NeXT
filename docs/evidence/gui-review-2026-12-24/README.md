# K-UI menu review, 24 December 2026: the reviewers' reports

These are the raw reports of a review of the main K-UI, everything except the
game readers. The source reviewed is Main `d4db8232`; every line number in the
reports refers to that commit.

Each `read-<AREA>.json` is one reviewer's report. Each `check-<AREA>.json` is a
second reviewer's attempt to refute it. Where the two disagree, the check wins.

| Area | What it covers | Report | Second check |
| --- | --- | --- | --- |
| FRAME | Main loop, redraw rules, copy to the screen | yes | not finished |
| DRAW | Software drawing of every page | yes | not finished |
| SHELL | Menu pages and button handling | yes | yes |
| SCAN | How Games finds and lists games | yes | not finished |
| ART | Covers, previews and manuals | yes | not finished |
| AUDIO | Background music and menu sounds | yes | yes |
| STORE | Card sessions, small saves, reports | yes | not finished |
| TOOLS | File Manager, VMU tools, backups | yes | not finished |
| START | Startup, settings, themes, K-UI's size | yes | not finished |
| NET | Internet scan, FTP, updater pages | yes | not finished |
| PREP | Launch preparation before a reader runs | not finished | not finished |

What the owner approved from these reports is in
[the menu work list](../../menu-work-list.md). What was built, and what was not, is in
[the record of the changes](../../menu-changes-2026-12-25.md).

The second checks marked "not finished" were dropped on 24 December to save effort. Each
change that was built from those reports was checked by itself instead: it has its own
tests, and every source line was written or read by the reviewing model. Findings that
nothing was built from are leads, not facts, except in SHELL and AUDIO.

How to read them:

- A finding without a second check is one reviewer's claim. It is not a
  verified defect.
- Read counts and instruction counts were measured on a PC with the production
  code. Times in seconds or milliseconds are estimates unless the text names a
  console record. Nothing here was run on a Dreamcast.
- Paths under `/tmp` name scratch folders of the review session. They are not
  kept.
