# Native CD music A + B · Revision 3

**Start here for the 17 December 2026 tests.** This branch preserves the
experimental combined launcher built on [SCI2 menu 4B](https://github.com/TacitusVox/K-UI-NeXT/commit/58a04960e5a9cbd572cd660c7f8ce1cb54d1a6c0).
The in-game readers use SCI. The current menu on main has advanced since
this test. Keep the R3 baseline separate when reviewing new menu work.

Read the [technical notes](docs/evidence/cdda-ab-r3/source/README.md)
and [original console test sheet](docs/evidence/cdda-ab-r3/TEST-ORDER.txt)
first. R3 selects all three readers from one menu. For the original commits,
see [Restore the original commits](#restore-the-original-commits).

## Which code runs

The repository source at this branch tip is the R3 combined menu.
[The selector](src/apps/games_cdda_trials.inc) chooses a separate reader
for each supported pressing. The reader implementations come from three
different source revisions. Each patch below is relative to the same
4B base. Apply them independently, never in sequence.

| Component | Original build | Payload CRC32 | Source and coverage |
| --- | --- | --- | --- |
| Combined menu | `07f863a119b8` | `B305EF90` | [Menu changes](docs/evidence/cdda-ab-r3/patches/AB-gui.patch) for both physical menu aliases |
| A | `1523735084fd` | `FAF01299` | [A reader](docs/evidence/cdda-ab-r3/patches/A-reader.patch) for Marionette Handler 2 JP and MagForce Racing US |
| B | `65376f42d237` | `7DE5171C` | [B reader](docs/evidence/cdda-ab-r3/patches/B-reader.patch) for UEFA Dream Soccer Europe and Rush 2049 EU beta |
| A compact | `1ad3ccc4bb61` | `87521BD2` | [Compact reader](docs/evidence/cdda-ab-r3/patches/A-compact.patch) for Expendable US and Millennium Soldier Europe |

R3 keeps the B and compact R2 payloads. A changes MagForce voice
selection. The menu checks each private path, build, size, payload CRC
and pressing before launch. See [exact identifiers](docs/evidence/cdda-ab-r3/source/zip.json)
and [host routing changes](docs/evidence/cdda-ab-r3/patches/routes.patch).
The five SD files in the R3 installation ZIP matched their recorded hashes.
Both menu copies were identical. No install ZIP, game files, private reports or saves are provided here.

## Where to pick up

For a code review, inspect the [reader selection](src/apps/games_cdda_trials.inc)
and [launch checks](src/apps/games_retail.c) alongside each reader patch.
The executable CRC in the test sheet identifies the disc pressing. The
payload CRC in the table above identifies the reader. A matching menu ID
alone cannot confirm which reader ran.

The first checks are **Marionette Handler 2 JP** (A) and
**UEFA Dream Soccer Europe** (B). Use the original sheet for exact disc
codes, settings, order and stop conditions. Check the source module ID and
CRC in the launch report. The ordinary reader may still be on the card.

- [Marionette](docs/evidence/cdda-ab-r3/source/A/Marionette/README.md) requested two music ports in the model. [MagForce](docs/evidence/cdda-ab-r3/source/A/MagForce/README.md) still needs listening during heavy effects.
- [Expendable](docs/evidence/cdda-ab-r3/source/A/Expendable/README.md) had little memory headroom. The strict single-start check failed under deliberate stalls. The retry delivered the expected data.
- [UEFA](docs/evidence/cdda-ab-r3/source/relay/README.md) reached the missing `CD/DATA.BNR` request. [Rush](docs/evidence/cdda-ab-r3/source/B/Rush/README.md) reached the missing `TEXTF.LZS` request. The host models stop there.
- [Viva Rock Vegas](docs/evidence/cdda-ab-r3/source/A/Viva/README.md) remains on hold. Its race-start reset is unresolved.

The [launcher checks](docs/evidence/cdda-ab-r3/source/launcher/combined/README.md),
[boot results](docs/evidence/cdda-ab-r3/source/root/results.txt) and
[survey checks](docs/evidence/cdda-ab-r3/source/survey/README.md) are
host evidence. The archive makes no claim of audible music or stable
gameplay on the console.

## Restore the original commits

The [R3 Git bundle](docs/evidence/cdda-ab-r3/source/KUI-CDDA-R3.bundle)
contains 16 commits and [six refs](docs/evidence/cdda-ab-r3/source/refs.txt).
It requires the 4B base `58a04960e5a9cbd572cd660c7f8ce1cb54d1a6c0`.
Run these commands from the root of a full clone on `codex/cdda-ab-r3`.
They verify the archive and import its refs locally under `refs/remotes/cdda-r3/`.
Your checkout and the remote repository stay unchanged.

```sh
(
  set -e
  D="$PWD/docs/evidence/cdda-ab-r3/source"
  bundle="$D/KUI-CDDA-R3.bundle"
  (cd "$D" && sha256sum -c --quiet SHA256SUMS)
  git bundle verify "$bundle"
  git fetch --atomic --no-tags --no-write-fetch-head "$bundle" \
    'refs/heads/private/cdda-r3/*:refs/remotes/cdda-r3/*'
  while read -r sha ref
  do
    name=${ref#refs/heads/private/cdda-r3/}
    test "$(git rev-parse "refs/remotes/cdda-r3/$name")" = "$sha"
    printf '%s  %s\n' "$sha" "$name"
  done < "$D/refs.txt"
)
```

For an exact reader A checkout, run

```sh
git worktree add --detach ../cdda-r3-a refs/remotes/cdda-r3/A-reader
```

Use separate worktrees for `AB-gui`, `B-reader` and `A-compact`.
The `routes` ref contains the host routing checks. The `ledger` ref
records the historical delivery in `docs/gui-lines.json`. Build the
menu from `AB-gui` and leave the current installation record intact.

The [build recipes](docs/evidence/cdda-ab-r3/source/build) use the
original commit IDs. See the [rebuild results](docs/evidence/cdda-ab-r3/source/build/recompiled.txt)
for the original output hashes. Reproduction also depends on the
historical toolchain, distribution inputs and GUI tracking refs. The
4B menu predates newer main and SCI2 commits, so current tracking refs
can fail the original GUI check. A port to current main needs fresh
build IDs and validation.

## Verify the five source trees

From the branch root, run

```sh
sh docs/evidence/cdda-ab-r3/verify-source.sh
```

The script checks the evidence hashes and applies each patch independently
to 4B using a temporary index. It compares the resulting [tree IDs](docs/evidence/cdda-ab-r3/patches/trees.txt)
with the original source snapshots. You can run it before importing the bundle.

## Earlier test sheets

R3 supersedes the installation steps in these earlier test sheets.

- [17 December A](docs/evidence/cdda-ab-r3/history/17DEC-A.txt) and [17 December B](docs/evidence/cdda-ab-r3/history/17DEC-B.txt) list the separate kits with menu IDs `7bba5d4b5f54` and `b66b1b591353`. Their readers used the regular path. R3 uses dedicated paths.
- [Original A](docs/evidence/cdda-ab-r3/history/Original-A.txt) and [original B](docs/evidence/cdda-ab-r3/history/Original-B.txt)
- [Revision 2 notes](docs/evidence/cdda-ab-r3/history/R2.md) and [the R2 changeover review](docs/evidence/cdda-ab-r3/source/launcher/previous-R2/README.md)
