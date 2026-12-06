# CD music, option A2: the K-UI that refuses Sakatsuku before launch

Status: **delivered 6 December 2026, 09:28 CST. Not run on a console.** Design
B1 replaced it at 13:12 and was withdrawn the same day
([the B1 delivery](cdda-sakatsuku-b1-delivery.md#withdrawn)). A2 is again the
K-UI to run: the B1 archive's `CONTROL/` folder holds its bytes.
Spec and reasons: [the Sakatsuku diagnosis](cdda-sakatsuku-diagnosis.md#option-a2-the-build).
Evidence: `docs/evidence/cdda-a2/`.

The owner, 6 December 2026: "I kind of want to not deal with those two
games again, so build A2 so we can figure out how to fix it for those two
games". Making them play with CD music (option B) is a later step, not
started.

## What changed

One code commit, `0d54cb6e`: K-UI only.

- For either Background reader, K-UI works out the memory the reader's
  stage would take from the game: the lease and its two 32-byte headers
  from the bottom of the SDK pool, or the whole arena for an arena pool.
  If it meets `8CE00000`..`8CF00000` (any RAM alias), K-UI refuses before
  launch. A span ending exactly at `8CE00000` is admitted.
- The check comes after the program-overlap and pool-size checks. Its
  refusal is routed as a small pool's: the standalone New reader where it
  takes the game, otherwise the line names the setting.
- No saved proof is published for such a pool, and no saved mapping hint
  is used for it.
- Log line: `Native reader: SDK pool at %08X meets the reader's memory
  (8CE00000-8CF00000)`.
- Not changed: the Standard reader, every module, every other refusal,
  menus, start-up, branding, updater.

## Delivered

`KUI-CD-Music-Sakatsuku-A2-06DEC2026-0928-CST-0d54cb6.zip`, 11,360,336
bytes, SHA-256 `deefa327914121648f9925f44aaf05a29697b56f06d2f86a6fbc6a6fd5e3d4b0`.

| File | Build | Bytes | SHA-256 | Payload CRC32 |
|---|---|---|---|---|
| `KUI/boot.kui`, `KUI/runtime.kui` (identical) | `0d54cb6e4771` | 3,856,780 | `73ad8bf7…09de07` | `B9451E92` |
| `CONTROL/KUI/` (to go back) | `f7ed1419c4bc` | 3,856,104 | `c04a8cc3…fd4df` | `CD3D4E56` |

Not in the archive and unchanged: the CD music reader `b3fd7835b486`, the
report file, every other module, banks, settings, cards, saves, games.
README, inventory and sums: `package-README.txt`, `package-INVENTORY.json`,
`package-SHA256SUMS.txt`.

## Checked on the computer

| Check | Result |
|---|---|
| `tools/check_gui_lines.py` in the clean worktree | Main `31279870`, this line and the Windows CE line `3f757bc2` contained |
| Reader-inputs record | Unchanged (`b7beda1f…`) |
| K-UI build, package, verify, `stage_distribution.py --verify-gui` | Pass (`gui.txt`) |
| Object comparison against the installed K-UI rebuilt at `f7ed1419` | The rebuild is byte-identical to the delivered `f7ed1419c4bc`. 267 objects identical; `main-runtime.o` and `games_library.o` differ only in the build-ID text; `games_retail.o` holds the change |
| Corpus, K-UI's own function over 426 programs (`sweep_a2.txt`) | Refuses exactly Sakatsuku 1 and 2, the two the CD music reader's placement check refuses. On the New reader it refuses none. It refuses no program a reader places. Every field of the earlier sweep is unchanged |
| `make test-games-native-cache` | 150,093 checks pass, with the new stage-window cases |
| `make test-games-native-cache-hint` | 1,688 checks pass |
| `make test-shared-game-launch` | Exit 0; every PASS line, no failure |
| `make test-native-exit-rules` | Pass in each build state |
| `make test-games-native-cdda-route` (synthetic, and with the delivered reader `b3fd7835b486`) | Pass: 96 cases with the synthetic reader, 94 with `b3fd7835b486` |

## On the console (asked for in the README)

- The Diagnostics first line names `0d54cb6e4771`.
- Sakatsuku 1 and 2, CD music On, New (X): refused at once, with no
  bootstrap. The line is either "Only standalone New can take this game,
  but it has no CD music. Set CD music Off" (the standalone New reader
  takes it) or "This game's SDK pool lies where the CD music reader has to
  run. Set CD music Off and Background loading Off". Then with that
  setting: does it start and play?
- No change: POD SpeedZone with CD music On, and one game from round 2
  that played with CD music.

## Not established

- Not run on a console.
- Which of the two lines Sakatsuku shows. That depends on the standalone
  New reader's SDK family check, which was not run on these programs.
- Sakatsuku with CD music Off on this K-UI. The owner reports both discs
  work with CD music Off (6 December 2026, K-UI build not stated).
- Programs outside the CD-audio corpus. A2 assumes every stage reaches
  `8CF00000`. A future pool that a reader would place between its stage's
  end and `8CF00000` would be refused.

## Effort

| Step | Model and effort |
|---|---|
| This build and its packaging | High, then medium |
| Reading the console result | Medium |
| Option B's study, if wanted | The strongest model at max |
| Ultracode | Off |
