# WinCE and SCI handoff · 31 December 2026

**Work paused after Championship Surfer 4.** This branch preserves the last test state, including diagnostics. It has no release approval. Its parent project revision is [5b96ac29cf6f](https://github.com/TacitusVox/K-UI-NeXT/tree/5b96ac29cf6fa42bd85161de2177ce62fe5c680b), the source used by these experiments. Preserve later changes on other branches when integrating individual edits.

## Where to resume

Read the [console comparison](surfer-summary.md) and [decoded counters](surfer-counters.json) first. On the two Dreamcast runs, visits to the audio shortfall path rose from 130 to 262. The live movie alone went from 83 to 212 with 845 valid observations in each run. The counters can include multiple visits per interruption and the final drain. The cause remains open. Keep Surfer 3 as a comparison. Surfer 2 also matters because its Mattel logo was subjectively better.

| US Championship Surfer | Reader ID | Original files |
|---|---|---|
| Surfer 2 | `7a221eb9a7b5` | [Console](console/KUI-WinCE-CD256-Surfer2-31DEC2026-1259-CST-7a221eb9a7b5.zip) · [Source](source/KUI-WinCE-CD256-Surfer2-Source-Checks-31DEC2026-1259-CST-7a221eb9a7b5.zip) |
| Surfer 3 | `a743badcc034` | [Console](console/KUI-WinCE-CD256-Surfer3-31DEC2026-1430-CST-a743badcc034.zip) · [Source](source/KUI-WinCE-CD256-Surfer3-Source-Checks-31DEC2026-1430-CST-a743badcc034.zip) |
| Surfer 4, experimental | `e99469d31003` | [Console](console/KUI-WinCE-CD256-Surfer4-31DEC2026-1500-CST-e99469d31003.zip) · [Source](source/KUI-WinCE-CD256-Surfer4-Source-Checks-31DEC2026-1500-CST-e99469d31003.zip) |

Use the individual kit instructions and the original installation backup for rollback. Do not overlay multiple test kits or replace an active recording file with a blank template. Preserve a copy of the installed software before any experiment.

## Research and builds

- [Reader milestones](milestones.md) explains the Quartz, Sofdec and CD music paths, plus the outstanding Spirit of Speed and Surfer issues.
- [Build and evidence index](INDEX.md) pairs 35 sets of readers with their source kits. It also links the Flycast harnesses, reports, decoder studies, CHD scanning utilities and blank recorders. Open HTML reports locally.
- [Additional research](research/README.md) includes the memory study, Flycast instrumentation, offline audio cursor and video scanner tests. Neither prototype is part of Surfer 4.
- [Reader history](snapshots.json) identifies the Git trees reconstructed from the archived patches. Every reader commit represents a full snapshot built on the same base. Earlier diagnostic changes may disappear in the next snapshot. Armada SFD1 and the multi-variant SCI experiment have independent source kits. The final handoff commit adds only this directory.

The standard Quartz reader, CD256 reader and Surfer trials have different deployment scopes. For music-enabled testing across the eight CD256 titles, use the original CD256, SnoCross and Wave2 kits as documented. The later Intro and Surfer packages cover selected targets only.

## Verify a checkout

From the repository root, run the integrity check. With full history available, add `--history` to rebuild the tracked trees from the source patches in a temporary Git index. The working files and staging area stay in place.

```bash
python3 -B docs/wince-handoff/verify.py --history
```

To reproduce just the last kit check, start in the repository root with a fresh temporary directory and Python assertions enabled.

```bash
H="$PWD/docs/wince-handoff"
D="$(mktemp -d)"
K="$D/kit"
ZIP="$H/console/KUI-WinCE-CD256-Surfer4-31DEC2026-1500-CST-e99469d31003.zip"
unzip -q "$H/source/KUI-WinCE-CD256-Surfer4-Source-Checks-31DEC2026-1500-CST-e99469d31003.zip" -d "$K"
python3 -B "$K/verify.py" "$ZIP"
```

For a compiler rebuild, the kit expects the original Git base with the full patch applied. Prepare a disposable worktree from that revision. Read the extracted `REBUILD.md` for the KOS toolchain, FatFs dependency and the remaining commands. The branch tip already contains the changes.

```bash
export REPO="$D/reader"
git worktree add --detach "$REPO" 5b96ac29cf6fa42bd85161de2177ce62fe5c680b
git -C "$REPO" apply --index "$K/reader.patch"
git -C "$REPO" -c core.abbrev=8 diff --binary HEAD | cmp - "$K/reader.patch"
```

## Evidence boundary

The Waits archive contains only the original control and test modules plus a new note and checksums. It omits the recording template and rollback modules. Other archived packages retain their original bytes. The public reports omit game frames from the disc study, the full disc filename browser and the unrelated skipped-title list. Counters and measurements are distinct from game content. The earlier K-UI interface images remain in the lab material. Private disc images, recordings containing game RAM, dumps, saves, game executables, and raw SD logs stay out of this branch. Replay of original-backed tests requires locally supplied inputs. Package validation and patch replay do not repeat Flycast or Dreamcast gameplay.
