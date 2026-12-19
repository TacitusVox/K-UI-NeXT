# Native CD music C–L · December 16, 2026

**All ten builds and their original Git history are here.** The 16 target releases have host results only. For hardware evidence from the earlier working Re-Volt E1b build, see the [console report](docs/evidence/cdda-c-l/ReVolt-E1b/README.md), [decoded results](docs/evidence/cdda-c-l/ReVolt-E1b/decoded.txt) and [raw survey](docs/evidence/cdda-c-l/ReVolt-E1b/STREAM.TXT.gz).

These independent experiments start from the Re-Volt fixes. The application files in the root checkout retain the main baseline at `187cea66d55a`. The experimental code lives in the [bundle](docs/evidence/cdda-c-l/Source/KUI-CDDA.bundle) and [patches](docs/evidence/cdda-c-l/Source/Patches). For later A/B work see [Revision 3](https://github.com/TacitusVox/K-UI-NeXT/tree/codex/cdda-ab-r3).

## Porting references

Both ZIPs are the original copies supplied to the porting team. The owner authorized public release of the 4B Git bundle and the earlier console survey. Older privacy labels and build instructions inside the archives describe the original delivery.

- [KUI-CDDA-4B-Crosscheck.zip](docs/evidence/cdda-c-l/supplements/KUI-CDDA-4B-Crosscheck.zip) contains the incremental `Desktop/Source-4B.bundle`, its 25 refs, reader comparisons and a read-only diff helper. Start with `START-HERE.md`. The bundle needs parent `58a04960e5a9cbd572cd660c7f8ce1cb54d1a6c0`. All 13 packaged SCI readers (A–L and Re-Volt control Z) matched their originals byte for byte. The 4B A/B copies predate R3.
- [KUI-CDDA-Earlier-Evidence.zip](docs/evidence/cdda-c-l/supplements/KUI-CDDA-Earlier-Evidence.zip) contains the 14-slot `Console/STREAM.TXT`, a decoded slot table, the 4 Wheel Thunder study, the Cleopatra Fortune controller study and selected earlier host evidence. Slots 000–004 repeat the E1b report above. Slots 005–013 cover Toy Commander and the original A reader. No C–L console runs appear in this survey.

Use 4B for comparison only. E and Z share a 4B menu, so their menu diff is empty. The PAL Hydro Thunder reader changes are in [E.patch](docs/evidence/cdda-c-l/Source/Patches/E.patch) at `247d7006651a`. For the remaining comparisons, check the J/K extension at payload `0xF0` (bits 0 and 1), E/K's separate PAL and US sound paths, and L's bit 11 exclusion from exit family 23.

The [supplement checksums](docs/evidence/cdda-c-l/supplements/SHA256SUMS) cover both ZIPs. They are independent of the original 21-part handoff and its restore script.

```sh
(cd docs/evidence/cdda-c-l/supplements && sha256sum -c SHA256SUMS)
```

## Start a review

Read [the integration notes](docs/evidence/cdda-c-l/Source/INTEGRATION.md) for interactions between selector values, capability bits, cache versions and memory reservations. Compare each letter independently with the current code. Applying these patches in sequence can combine incompatible experiments. Start from `e47ba8ed1130854d9b1601b625633ac99f5952c0` for each source comparison. The bundle itself requires the earlier base `7df019a8c8ab3b31cc1cd935f1a70007adfa0209`.

## Original menu and reader pairs

The IDs are the first 12 digits of the actual source commits. CRC32 identifies the reader payload. [KITS.tsv](docs/evidence/cdda-c-l/KITS.tsv) gives full commits, branch tips, both CRCs, component hashes and ZIP hashes. [RELEASES.tsv](docs/evidence/cdda-c-l/RELEASES.tsv) maps the 16 target releases and 20 control entries to disc IDs, checksums and the original run instructions.

| Kit | Target releases | Menu ID | Reader ID | Reader CRC32 | What the test covers |
| --- | --- | --- | --- | --- | --- |
| [C](docs/evidence/cdda-c-l/Source/Patches/C.patch) | Lake Masters Pro DC+ JP | 03257f9f6577 | 03257f9f6577 | F5F03156 | Test the 13-input controller layout through casting and an area change. |
| [D](docs/evidence/cdda-c-l/Source/Patches/D.patch) | Yamazaki JP, Rogue Spear EU | 1926a68fb9b8 | 1926a68fb9b8 | 6729E20C | Check long file maps. The optional Rogue Spear check ends at the launcher. The second executable was unavailable. |
| [E](docs/evidence/cdda-c-l/Source/Patches/E.patch) | Hydro Thunder EU | d485bb93f67b | 247d7006651a | E8718BC6 | Check the early sound load, speech, effects and music through a second race. |
| [F](docs/evidence/cdda-c-l/Source/Patches/F.patch) | Vanishing Point US and EU | 0ccfad3329b7 | 0ccfad3329b7 | E87B4DDF | Check startup memory clearing, a race and a restart. |
| [G](docs/evidence/cdda-c-l/Source/Patches/G.patch) | Cool Boarders Burrrn! JP | b3ece7eaa825 | b3ece7eaa825 | AC340624 | Retry in-game and start another run. |
| [H](docs/evidence/cdda-c-l/Source/Patches/H.patch) | Vigilante 8 Second Battle JP | c4035efd4aab | b945d92b2d6a | 6485DBA2 | Return to the title and start a second match. |
| [I](docs/evidence/cdda-c-l/Source/Patches/I.patch) | Disney Magical Racing US and EU, Centipede US | 3a739b73687d | 3a739b73687d | 85293AD3 | Check the startup stack, controller pointer and first transition. |
| [J](docs/evidence/cdda-c-l/Source/Patches/J.patch) | Airforce Delta US and JP, Deadly Skies EU | 462a757c02f1 | f9f17ea86b5e | 8F2F8357 | Check controller input and music from the menu into a mission. |
| [K](docs/evidence/cdda-c-l/Source/Patches/K.patch) | Hydro Thunder US | f87129fa4b17 | f87129fa4b17 | 82551664 | Check the US startup and sound load through a second race. |
| [L](docs/evidence/cdda-c-l/Source/Patches/L.patch) | Redline Racer JP | 273f0f6037af | 273f0f6037af | D8E7B67E | Check input and music through a race and restart. |

**E, H and J use different menu and reader IDs.** E keeps the Re-Volt menu. H and J use later menu checks with earlier readers. K requires `GUI_HYDRO_US=1` for the GUI. E and K handle different Hydro Thunder regions. Each kit rolls back to the original E1b pair, with menu CRC32 `19F784EE` and reader CRC32 `74721B53`.

The letter links open each patch. For H and J also see the separate reader diffs for [H](docs/evidence/cdda-c-l/Source/Patches/H-reader-only.patch) and [J](docs/evidence/cdda-c-l/Source/Patches/J-reader-only.patch). Check [BUILDS.tsv](docs/evidence/cdda-c-l/Source/BUILDS.tsv), [MODULES.tsv](docs/evidence/cdda-c-l/Source/MODULES.tsv) and the [reader recipe](docs/evidence/cdda-c-l/Source/rebuild-reader.sh) before using a build. Some branch tips contain documentation added after compilation.

## What the results establish

The [original matrix](docs/evidence/cdda-c-l/Source/MATRIX-426.tsv) compares 426 startup programs. Across the ten independent C–L variants, 13 targets newly reached `READY` relative to the 199-program baseline. D tested two longer disc maps and E tested sound loading on an already eligible title. The three had no change in launcher eligibility. Rogue Spear's second executable was unavailable. The 220 figure in the original notes includes A and B.

`READY` means the host prepared a launch. The record has no C–L Dreamcast passes for boot, input, playback or game transitions. The US and European Hydro Thunder sound tests used models. Existing Re-Volt console results belong to E1b.

## Import the original commits

Use a full K-UI clone on this branch. These commands add local tracking refs without switching your checkout or pushing to a remote. The [14 refs](docs/evidence/cdda-c-l/Source/branches.txt) include the original Re-Volt baseline, the first A/B work and the wheel study. [The historical verification log](docs/evidence/cdda-c-l/Source/bundle-verification.log) lists the build commits.

```sh
(
  set -eu
  D="$PWD/docs/evidence/cdda-c-l"
  B="$D/Source/KUI-CDDA.bundle"
  (cd "$D" && sha256sum -c --quiet review.sha256)
  git bundle verify "$B"
  git fetch --atomic --no-tags --no-write-fetch-head "$B" \
    'refs/heads/integration/*:refs/remotes/cdda-morning/*'
  while read -r sha ref
  do
    name=${ref#refs/heads/integration/}
    test "$(git rev-parse "refs/remotes/cdda-morning/$name")" = "$sha"
  done < "$D/Source/branches.txt"
  git show e47ba8ed1130:docs/evidence/cdda-group-e-round-1b/console-2026-12-15/README.md
)
```

## Recover the exact ten test ZIPs

From the repository root, use a fresh destination for the [restore script](docs/evidence/cdda-c-l/restore.sh).

```sh
sh docs/evidence/cdda-c-l/restore.sh ../KUI-CDDA-C-L
```

The script joins 21 archive parts into the exact handoff ZIP, verifies its SHA-256, extracts the full source and evidence directory, and checks all ten original ZIPs in `../KUI-CDDA-C-L/originals/`. It uses `sh`, `sha256sum`, `unzip`, `tar` and `xz`. No compilation or SD card access is involved. The complete handoff SHA-256 is `e7883fe6bd3cc9b2a139b937a3c3e8ccd608c547fba47eb51821c7b534c78b93`.

The extracted files preserve the archive as first delivered, including historical privacy notes. The owner subsequently authorized public sharing of the complete handoff, the Git bundle and the Re-Volt report. The copies directly visible on this branch are a selection for review. Each original kit includes a blank survey and a rollback to E1b. Back up any existing report and menu files before a manual trial.
