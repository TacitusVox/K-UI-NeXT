<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Frozen movies in Resident Evil 2 and KISS Psycho Circus (1 January 2027)

**Solved for Resident Evil 2: the next build, `6cbe941db366`, passes on the console ([record](screen-wait-build/README.md)).** This page
is the first try.

**Status: FAILED on the console in Resident Evil 2 (US, disc 1, 1 January 2027).** The intro froze and stuttered hard from the Capcom
logo on, far worse than before. The report was saved this time, so the hold works. Not run in KISS. Mike went back to the older files.
The cause and the correction that holds in the emulator: [emulator/](emulator/README.md), [its own movies](emulator/real-films/README.md),
`docs/wince-screen-wait.md`.

`KUI-WinCE-Movie-Freezes-01JAN2027-1449-CST-5b054bec2fa4.zip`, 565136 bytes, SHA-256
`4b0808ff3eb19e5f59e8044e7fa6a48df8ffa05b31e30df61c1f33040f65518b`.

## Reported

Readers `96caf34c4214`. Resident Evil 2: picture stands still from the driver's bite on, sound goes on, no report saved. KISS (US):
everything stopped at the intro movie, no report. KISS (Europe): black after bootstrap 2, with CD music On and Off. Nightmare
Creatures II (Europe): works.

## Causes

| | Cause | How sure |
|---|---|---|
| Resident Evil 2, picture | First taken for the Sofdec player's timer running ahead of late data ([study](../../wince-sofdec-clock.md)). **Wrong: the game's own loop keeps the processor busy while it waits for the screen, and the picture decoder gets none** | The game's own program and player in Flycast, and the thread rows of the console's report |
| Resident Evil 2, no report | The hold was looked for only by the music's worker, which starts with the first CD music command ([study](../../wince-report-any-time.md)) | From the source |
| KISS (US) | **Out of memory**: the CD music reader takes 985 KiB, and the scene after the menu leaves 844 ([kiss/](kiss/README.md)) | The game's own disc in Flycast, with and without that memory |
| KISS (Europe) | **It asks for a 50 Hz European picture, which a US console does not have, and ends.** Not the CD music ([kiss/](kiss/README.md)) | The game's own disc in Flycast, both ways |

Nothing points to the slow window of 2 and 16 blocks: it was not on in KISS (Europe), and the player's fault needs late data of any origin.

## What the ZIP is

Three readers from `5b054bec2fa4` with `KUI_CE_SOFDEC_CLOCK=1 KUI_CE_REPORT_TICK=1`, all else as in `96caf34c4214` (Resident Evil 2 and
KISS US: window 2 and 16; KISS Europe: 16 and 64), and those three older files to go back to.

## Checks

- With both switches off, the three files build byte for byte as delivered.
- All linked checks pass (layout, instructions, stack, pinned bodies). Host suites of the reader, driver and report pass. Two tests fail
  the same way at the parent commit: `test-ce-gd-completion-lifecycle`, `test-ce-virtual-vram-copy`.
- The stage's own search, run on the host over the three US discs' real programs, finds the one place in each. No European KISS program
  was at hand.
- Flycast, Windows CE of Tomb Raider Chronicles and Championship Surfer, the report code linked in alone: the report is composed 3.0 s
  after the hold in a running game, 4.6 s with the game's own controller polling cut off. The card write was not part of that.
- One independent read: five points, all taken (a bad sector could have ended the launch in the search; the worker could have asked the
  controller outside the interrupt; and three smaller ones).
- Not done: the three readers as a whole in an emulator. Only these games' startup files are at hand. **This is why the fault was missed:
  the sound clock had been tried only in games that sleep while they wait for the screen.**

## What the report will say

`M`: places known, blocks changed, refused, files, KiB. `K`: where it ended, free pages then and fewest. `I`: the last eight PCs. `T`: where each
thread waits. `L`: the libraries' bases.
