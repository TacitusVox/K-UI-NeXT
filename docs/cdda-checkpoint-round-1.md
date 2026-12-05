# CD music: checkpoint of round 1, 5 December 2026

Before a new CD music reader is designed, the owner asked that the current
one never be lost: "Make a checkpoint or something so we can always go back
to it". This page is that checkpoint. It is the way back until the owner
accepts a replacement.

## What is kept

Round 1 (`docs/cdda-b2-round-1.md`): K-UI and CD music reader
`f178e0bc09d5`, the files the owner ran on 5 December 2026. The three exit
diagnostics are round 1's reader with a page added for a caught exit; this
checkpoint is round 1 itself.

| File | Build | Bytes | Payload CRC32 | SHA-256 | Kept in the project |
|---|---|---:|---|---|---|
| `KUI/apps/games/retail-native-cdda.kui` | `f178e0bc09d5` | 353,464 | `ABE8FA2E` | `1c64649e0c3b16c14fef4b1724795ac16e3ab5583453fb0857a121caf0451794` | `docs/evidence/cdda-b2-round-1/retail-native-cdda-f178e0bc09d5.kui` |
| `KUI/boot.kui`, `KUI/runtime.kui` (the same file) | `f178e0bc09d5` | 3,847,860 | `ADDF6248` | `df546ca83e47cd20326e4718b1dba61e0317676a245e2a03f4d6e8a75b669194` | `docs/evidence/cdda-b2-round-1/kui-runtime-f178e0bc09d5.kui` |

- **Source:** commit `f178e0bc09d5c8974bdd30aa32d643dea3229bf3`.
- **Where it lives:** branch `claude/hopeful-franklin-iw92h9`, from the
  commit that adds this page. Its history holds the source commit; its tree
  holds the exact bytes above, round 1's records and this checkpoint's
  packager. A tag `cdda-round-1-checkpoint` was made, but this session may
  push only its own branch and GitHub refused the tag (HTTP 403), so there
  is none on GitHub. The branch is never rewritten; to keep the checkpoint
  if the branch is ever deleted, the owner can add that tag on GitHub at
  the commit that adds this page.
- **First delivered as** `KUI-CD-Music-Round-1-05DEC2026-0948-CST-f178e0b.zip`
  (SHA-256 `c1b9168d1ff1dfd0dbd2b208efb0a48d82306a1371716af2d4391127b2018fe1`).

## The restore archive

`KUI-CD-Music-Checkpoint-Round-1-05DEC2026-1506-CST-f178e0b.zip`, 5,884,930
bytes, SHA-256
`29da994717d18e9f6f0ee6e62aa6225c688220528b9540f1ec5d53348af1bb37`, sent to
the owner on 5 December 2026. (A first build two minutes earlier named the
tag in its README and was never sent.) It holds the three files above, `README.txt`,
`INVENTORY.json` and `SHA256SUMS.txt`: no report file, `CONTROL/`, updater
package, activation record, bank or user data. Round 1's reader writes no
report into a report file of another round and otherwise runs the same, so
the card's `KUI/SURVEY/STREAM.TXT` stays as it is.

`docs/evidence/cdda-checkpoint-round-1/package.py REPO OUTDIR` makes it
from the committed bytes. It checks them against round 1's delivered hash
list and the build and CRC of each runtime envelope, then reads the archive
back. Run again later, it gives a new name and time; the three software
files are the same bytes. Its README, inventory and hash list are kept
beside it.

## Going back

- **The owner:** the archive's README. If the Diagnostics first line names
  `f178e0bc09d5`, copy only the reader. If it names another K-UI, ask
  first: a newer K-UI may carry other work (the Windows CE line's).
- **A later session:** fetch the branch, then run the packager from that
  checkout. To rebuild instead of copying, the
  recipes are in the restore archive's inventory. On 5 December 2026 the
  reader recipe at the third diagnostic's source, with its switch off and
  label `f178e0bc09d5`, still gave round 1's file byte for byte.

## How later rounds use it

Every later CD music reader package carries round 1's reader in
`CONTROL/`, as the diagnostics did, until the owner accepts a replacement.
A new reader that does worse is set aside and the next change starts again
from this checkpoint, not stacked on the failed one.
