# Looney Tunes fix L1: trial reader S, delivery

Delivered 19 December 2026, 21:56 CST:
`KUI-CD-Music-Looney-Tunes-Fix-19DEC2026-2156-CST-8132389774cc-08d46058a9ed.zip`
(6,166,723 bytes, SHA-256
`3066ef0f09d2f0a73abbd98a99a9d0bd1d11923510107b230b6fe5b6ccf507c4`).
Spec: [cdda-looney-tunes-l1-spec.md](cdda-looney-tunes-l1-spec.md).
Evidence: [evidence/cdda-looney-tunes-l1-build/](evidence/cdda-looney-tunes-l1-build/README.txt)
(checks H1–H16, the independent read `independent-read-s.md`,
`package.py`, the package README, inventory and sums). Host checks
only; nothing in it has run on a console.

## What it is

| Path | Build | Bytes | Payload CRC | Status |
|---|---|---:|---|---|
| `KUI/boot.kui`, `KUI/runtime.kui` (identical) | K-UI `8132389774cc` (source `81323897`) | 4,038,952 | `798849CA` | changed: replaces `cc6766ddcea1` |
| `KUI/apps/games/retail-native-cdda-s.kui` | `08d46058a9ed` | 380,164 | `8EA2F36E` | added: trial reader S |
| `KUI/SURVEY/STREAM.TXT` | — | 154,112 | — | a new blank report file, ID `7A3CB3394F9C096D9893920F937CBE38` |

- **Source** (branch `lts-build`, merged as `2c55d024`): `379c1c31` a
  no-change merge of Main `fa292790`; `c04a6a31` the memory-fit row under
  `TOY_SPACE_RACE_FIT`; `f70b3b77` the reader-inputs pin (now
  `cee213c4742da0ea1908f6c3fd2b19f8425f2bdd4424e0632e1d8bd70b6a410f`);
  `08d46058` S's recipe; `81323897` K-UI's `trial_s` and the T15108D row.
- **Retained:** the standard reader `78b9fec622e6`, the trial readers C,
  D, F, G, H, I, J, L, M and V′ (K-UI `8132389774cc` binds the same
  builds and CRCs [code: package.py]), the standalone reader (the map
  build while Part B runs), everything else.
- **Host checks** [count]: the 14 accepted readers rebuild to their
  delivered bytes at commits 1 and 3; against `cc6766dd` at the same ID
  only `games_retail.o` differs; every route over the 426 and kits C–L
  is unchanged; the B1 admission answers are unchanged; check_gui_lines
  passes at `81323897` and at the merge; VGA catalog equal to the
  standard reader's. The SH-4 model on S's linked edit returns
  `8C28D9C0` to the first request and reaches the display and Maple
  set-ups.
- **Independent read:** ready to package. It confirmed the builder's
  five corrections to the spec, none of which affects the run.
- **Behaviour change beyond Space Race** [code]: any other T15108D V1.001
  E pressing with a different launcher or game program is now refused
  with CD music On, as with every trial row.
- **No control** [design]: only Space Race (EU) takes S; host checks
  cover every other program.
- **Dates:** the spec and build evidence folders carry 2026-12-20 (UTC);
  the work was done on 19 December CST.

## The run

One launch, Looney Tunes Space Race (EU) T15108D V1.001, SPACERACE.BIN
`BDDED551`. New (X), CD music On, RAM patches Off, Virtual VMU Off. Look
for `MEMORY FIT: T15108D`, a title with music, and one or two races.
Bring back `launch-timing.txt` first, then `STREAM.TXT`.
Yield [estimate]: about 0.85 past start-up, about 0.5 a race with music.

## Not established

- Anything on a console.
- The game's peak memory use in play with 2% less heap. If a race needs
  it, the game freezes with no page.
