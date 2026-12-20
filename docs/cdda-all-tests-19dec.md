# CD music: every pending test in one archive

Delivered 19 December 2026, 18:42 CST:
`KUI-CD-Music-All-Tests-19DEC2026-1842-CST-cc6766ddcea1.zip`
(6,441,866 bytes, SHA-256
`104ca6e1b989583b8a04820514c50121363055037e55d623313421ee86121f17`;
[evidence](evidence/cdda-all-tests-19dec/README.md)). Host checks only;
nothing in it has run on a console.

## Why one archive

The owner, 19 December: run B's files were on the card but not yet run,
and they asked for every pending test in one ZIP. They also reported that
the trimmed SCI2 driver (the SCI2 driver optimization thread, branch
`claude/project-thread-inrmqp`) works, and that its 5 s artwork-save wait
must stay. That line was not in K-UI `6cb08771e479`, so it was merged
(`cc6766dd`) before the K-UI build.

## What it is

| Path | Build | Payload CRC | Status |
|---|---|---|---|
| `KUI/boot.kui`, `KUI/runtime.kui` | `cc6766ddcea1`, 4,038,816 bytes each | `249766F7` | changed: the K-UI |
| `KUI/apps/games/retail-native-cdda-m.kui` | `914a28b493c2` | `53B8770E` | added: design M |
| `KUI/apps/games/retail-native-cdda-v.kui` | `639839a7adba` | `7584908E` | replaced: V′ replaces V `eefb4ae97ab7` |
| `KUI/apps/games/retail-native-standalone.kui` | `51494846b661` | `1ECE2350` | test-only: the B1 map build, as in the B1 map round's ZIP |
| `KUI/SURVEY/STREAM.TXT` | ID `4890D0F2FBCE5C8C03156B2EC464D4CB`, 100 slots | | a new blank report file |

Retained: the standard reader `78b9fec622e6`, the kit files C, D, F, G,
H, I, J and L (bound unchanged), the Expendable and CART readers, the
combined module, and every other file. The owner keeps their own K-UI
and standalone backups; no CONTROL copy.

K-UI `cc6766ddcea1` = K-UI `3b9385f0698b` + design M's N1 (`7ad39aa8`) +
Looney Tunes round A + Viva V′ (`b00a8895`) + the SCI2 cleanup line
through `6df45621` (`cc6766dd`).

## Host checks

- Against K-UI `6cb08771e479` built with the same ID, only the four SCI2
  objects differ (debug sections stripped). Every game route object is
  identical, so the ltv-build route, trial and reader checks carry over.
- The SCI2 source equals the SCI2 thread's at `6df45621`. The reader
  inputs record is unchanged (`84dc63cc…`).
- `--verify-gui`: 1556 checks. SCI2 GUI link test: PASS.
  `check_gui_lines.py`: every line contained.
- The B1 admission harness gives the same answers with `cc6766dd` as
  with `3b9385f0698b` and as the B1 round's record: the map build is
  admitted on the standalone route, 128 map slots.
- The independent reads of design M and of Looney Tunes A + Viva V′:
  ready to package.

## The runs

- **Part A, CD music On, New (X), Virtual VMU Off, RAM patches Off:**
  Star Gladiator 2 trial (J) `780DCABA`, Star Gladiator 2 (J)
  `3235BBF6`, Plasma Sword (U) `0B9BD71C` on M; Looney Tunes Space Race
  (EU) `BDDED551` on the standard reader; Viva Rock Vegas (PAL)
  `148A42B9` on V′. The optional Looney Tunes CD music Off reference
  launch is left out: with the map build on the card it would run the
  map build.
- **Part B, CD music Off:** the B1 map round's 9 needed and 4 optional
  discs, as in [cdda-b1-map-round.md](cdda-b1-map-round.md). The owner
  restores their own standalone backup afterwards (the card's reader
  was `5032d31d211d`, not the B1 ZIP's CONTROL copy).
- **No control** [design]: each Part A game takes its own reader or row;
  Part B changes only the standalone file.

## Not established

- Anything on a console.
- The SCI2 host unit tests were not rerun here.
