# The runs' three fixes

24 December 2026. The independent reads ([cdda-run-review.md](cdda-run-review.md)) found three faults in the accepted
run code. The owner chose "Fix first, then Main". This is the build, its checks and its console round. **Not run on a
console yet.**

## What changed

One switch, `KUI_CDDA_RUN_FIX=1` on `Makefile.vmu-native-toy-suite-sci3-test`, reaches the worker's player
(`toy_cdda_run.inc`) and nothing else. Its default, 0, gives the accepted bytes.

1. `efe929f4`: no run while a read stands below what the window already delivered. Single blocks write the same bytes again
   until it is past them.
2. `a210ba78`: every 256th call that finds the single block still coming, with no run armed in between, goes to the low reader
   with a wait for one block. That wait has a limit. An interrupt never waits.
3. `0da0b5e2`: only the 64 card blocks before the rate rule's mark are held off, not every lower block.

They cost 60 bytes and the worker had none left ([cdda-run-build.md](cdda-run-build.md)), so the region now counts a sector's
header as output, at most 24 bytes further up. That only moves the raw bytes away from the output. A new host
test holds it to spec 7.5 on every track form, against the bytes the cursor writes.

## The readers [host]

| Reader | Games | Accepted | With the fixes | Payload CRC |
|---|---|---|---|---|
| standard | every other game | `5feb45896865` | `1897440c59f4` | `A06FCA2A` |
| cart | CART, Super Speed Racing | `3f236a39e576` | `39128c094353` | `571751CA` |
| exp | Expendable, Millennium Soldier | `64aaf27f67c3` | `8bcc660ce96e` | `19FBF849` |
| f | Vanishing Point | `5f4ca741dcf0` | `43846b92db87` | `7C034775` |
| g | Cool Boarders Burrrn | `7fafa36ce7f1` | `85afe0144d57` | `AC7ACD9D` |
| h | Vigilante 8 Second Battle | `da3eaa4922b6` | `74331c5ed4bb` | `C007F0C5` |
| i | Disney's Magical Racing Tour | `e9718a3d2e29` | `e2ee7a3bd001` | `9928BF9A` |
| c | Lake Masters Pro | `41f8a3f1c956` | `0c291a75ec0c` | `2A2A8947` |
| l | Redline Racer | `b8f5f7ae4986` | `398ae0c8307d` | `43D3D59A` |
| v | Viva Rock Vegas (PAL) | `8a2a75445dff` | `c957e13a1490` | `18F6C7AE` |
| s | Looney Tunes Space Race (EU), not packaged | `3064c5959abc` | `5708ddc599b8` | `23B04C67` |
| j | Airforce Delta, Deadly Skies | `4c43369e3437` | `c8cc4d6aa6c2` | `8A8857D4` |

Each has the size of the accepted one. Hashes: [reader-builds-run-fix.txt](evidence/cdda-run-fix/reader-builds-run-fix.txt).

K-UI `9697e21d4a05`: each pinned path takes the fixed file beside the earlier ones, and the messages for a missing or wrong
reader of a game's own say what to copy or switch off. Built as `55e8593d95a2` was. It adds one docs commit of
`claude/great-darwin-yjmgfi` (`ffac8603`).

## Checks [host]

- **The accepted bytes stay.** The 15 readers without runs and the 12 accepted runs readers rebuild byte for byte from this source
  ([15](evidence/cdda-run-fix/results/delivered-readers.txt), [12](evidence/cdda-run-fix/results/accepted-runs-readers.txt)). The reader-inputs hash
  is `ec932bad…`.
- Two builds of each new reader gave the same bytes. Against the accepted ones: worker the same size, helper the same bytes, low
  reader the same but for the build label, deepest stack 1.55 times in hand (CART 1.60)
  ([parts](evidence/cdda-run-fix/results/parts-vs-accepted.txt)).
- **Fault 1:** the reviewer's twelve given-back reads. Accepted code: wrong data in ten of them. With the fixes: none in any
  ([before](evidence/cdda-run-fix/results/given-back-before.txt), [after](evidence/cdda-run-fix/results/given-back-after.txt)).
- **Fault 2**, on the linked standard reader in the reviewer's SH-4 model: the SCI stopped inside a single block hung 180 of 180
  reads before. Now a brief stop recovers in 120 of 120, and an SCI held off ends on the fault page in 60 of 60, as without
  runs ([results](evidence/cdda-run-fix/results/sim-stopped-sci.txt)).
- **Fault 3**, same model: a file in descending pieces gets 98% of its blocks by runs, 31% before; with interrupts masked 0.79 MB/s,
  0.45 before ([results](evidence/cdda-run-fix/results/sim-scattered-file.txt)).
- 2,160 random reads with aborts, VMU loans, bad and lost blocks, and music beside reads: no wrong byte, no hang, no stray store
  ([results](evidence/cdda-run-fix/results/sim-random-and-music.txt)).
- `toy-cdda-run-host-tests` with the switch off and on, `test-game-vga`, `test-shared-game-launch`,
  `test-gui-launch-preparation`, the CD music route test with the new standard and CART files (142 cases), `test_stage_distribution.py`,
  `--verify-gui` (1,556 checks), `test-shell`, `test-music`, `test-ui-rate`: pass.
- The launcher code with the real files: all 19 trial pressings stage their file and refuse a wrong one; CART's and Expendable's paths take
  both their files and refuse each other's ([trial](evidence/cdda-run-fix/results/trial-route.jsonl), [lease](evidence/cdda-run-fix/results/lease-route.txt)).
- `check_gui_lines.py` fails on `codex/gui-priority-fixes` alone, as before.

Not checked: any console; the fixes have had no read by a second person; the model's times are not the console's.

## The round

Four launches, one each: UEFA Dream Soccer (standard; the one game whose runs met bad blocks), CART, Expendable, Airforce Delta. The
launches of earlier the same day are the comparison. If they pass, the owner has already said the line goes to Main.

ZIP: `KUI-CD-Music-Run-Fixes-24DEC2026-1644-CST-9697e21d4a05.zip`, 16,884,051 bytes, SHA-256
`689730bf8b0783d0e36de2d8537aa13cfee8bca521e763012373198a44c877df`.
