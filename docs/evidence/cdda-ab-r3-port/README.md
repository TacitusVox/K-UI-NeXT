# CD music A+B revision 3, ported as is: evidence

See [`docs/cdda-ab-r3-port.md`](../../cdda-ab-r3-port.md). All checks here are
host checks. Nothing in this folder was run on a console.

- `kui-boot-85eb1c0e71b1.kui`, `kui-runtime-85eb1c0e71b1.kui`: the K-UI
  pair (identical). Built from `85eb1c0e` in a clean worktree with
  `../cdda-group-e-round-1/kui_build.sh`. Payload CRC32 `7A026ECC`,
  4,022,468 bytes, SHA-256 `96ed41ea…e379c`. Output:
  `outputs/kui-build.txt`.
- `retail-native-cdda-a3-1523735084fd.kui`,
  `retail-native-cdda-b3-65376f42d237.kui`,
  `retail-native-cdda-exp3-1ad3ccc4bb61.kui`: ChatGPT's three trial
  readers. Each was rebuilt from its own R3 source commit
  (`cdda-r3/A-reader`, `cdda-r3/B-reader`, `cdda-r3/A-compact`, imported
  from the R3 bundle). Each used R3's recipe and label. Each is byte for
  byte the SHA-256 R3 recorded. `outputs/reader-builds.txt` lists the
  recipes, sizes, hashes and published words.
- `outputs/reader-builds.txt` also shows the accepted reader
  `d485bb93f67b` rebuilt from `45d8fcdb` (`a721a646…51a2`, unchanged).
- `outputs/port-split.txt`: the linked port-split test on the standard
  reader (7 rows, 30 edits) and the compact reader (8 rows, 31 edits).
  It also holds the host test. Reader A has a ninth row (MagForce) from
  its own source. This tree's test does not know that row.
- `outputs/step0-*.jsonl` and `.log`: the step 0 harness
  (`../cdda-group-e-round-1b-port/step0b.sh`) over the 426 programs on
  `85eb1c0e`. `FORM3_DEF` adds R3's GUI switches (island pair, MH2
  layout and wrapper, direct tail, Viva start, exit j, each with its
  `_ALLOWED`). Compare with
  `../cdda-group-e-round-1b-port/outputs/step0-newreader.jsonl`:
  - `std`: the standard reader `d485bb93f67b`. Three programs change.
    MagForce US and Marionette Handler 2 J go UNSUPPORTED → READY.
    Viva Rock Vegas PAL goes UNSUPPORTED → READER_TOO_OLD. K-UI sends
    the first two to trial reader A, so this pairing does not occur.
    Every other decision and record is unchanged.
  - `A`: those three, plus Expendable US, Expendable J and Millennium
    Soldier EU (POOL_OVERLAP → READY).
  - `B`: the same three as `std`. UEFA EU and Rush EU beta stay
    UNSUPPORTED ("SDK not recognized") in this harness.
  - `guiB`: the same harness and reader B on ChatGPT's own AB-gui tree
    (`07f863a1`). It gives the same 426 decisions as `B`. So this K-UI
    decides as R3's does. The harness does not reach R3's B route.
  - The compact reader: the harness refuses to load it. It accepts only
    the standard compact lease, and this reader has the 0x37000 title
    lease that only the Expendable route uses. Not modelled here.
- `outputs/verify-gui.txt`: `stage_distribution.py --verify-gui`, 1,556
  checks. The stage is the standard staged set plus `d485bb93f67b` at
  `apps/games/retail-native-cdda.kui`. It is identical to the 1b
  round's stage.
- `outputs/test-shared-game-launch.txt`: `make test-shared-game-launch`
  at `4df26cbc`, exit 0, 31 PASS lines. This is after the witness pin
  for R3's direct-tail relay lines.
- `package.py`, `README.template.txt`: the manual-copy archive. The
  `package-*` files are the archive's README, inventory and sums.
