# K-UI review of the SCI2 changes

This review covers Main at `2e732f6e29c8` and the menu candidate
`d213e874433e`. The owner confirmed both menu checks, then reported much
faster Virtual VMU browsing on `67db511b7a9d` on 17 December.

## 1. Reader preservation

The [reader comparison](evidence/sci2-reader-comparison-2026-12-17/README.md)
found no change across the FTP commit in 30 tested builds. The [follow-up](evidence/sci2-reader-comparison-2026-12-17/version-replay.md)
reproduced all 24 Windows CE releases by using their original launch
label in a scratch build. The identical difference at the parent of the
FTP change had the same cause.

## 2. Commit size and reversibility

GitHub reports the following totals against each commit's parent. Counts
include documentation and tests.

| Commit | Files | Added lines | Removed lines |
| --- | ---: | ---: | ---: |
| [9f368071](https://github.com/TacitusVox/K-UI-NeXT/commit/9f368071b049af1a5d2993a122595fd55060356a) | 181 | 53,621 | 3,158 |
| [e1ef0017](https://github.com/TacitusVox/K-UI-NeXT/commit/e1ef001700a047fbe27bef91b6765d60b5ef8d5e) | 49 | 2,740 | 586 |

Commit `9f368071` combined VMU restore, regional scanning, SCI2 transfers, the
H.264 decoder, 20 guides and updater-managed previews. Commit `e1ef0017` changed
14 source files, 11 headers, one tool, 21 tests and two Markdown files.
Both combined behaviors and documentation. A whole-commit revert would
affect all of them. Reversing one feature requires selecting its changes
and checking dependencies. The Virtual VMU series separates snapshot
reads, active previews, page reuse, test changes and documentation.
The original public commits remain intact.

## 3. Scope of the project instructions

The opening of [AGENTS.md](https://github.com/TacitusVox/K-UI-NeXT/blob/2e732f6e29c8101aec5f0c1b82e27f6965d0043a/AGENTS.md)
describes earlier startup and Games integrations. Its broad exclusions for
menus, startup, branding and updater work can be read as permanent.
The opening now identifies the earlier integrations and scopes those
exclusions to the work in which they were given. The owner
later directed work in all four areas. Standing rules still apply,
including one behavior per source commit, separate evidence commits,
preserving reader configurations and distinguishing host checks from
console results.

At the time of integration, main `2e732f6e29c8` already contained
the native branch `claude/hopeful-franklin-iw92h9` at `7df019a8c8ab`
and the Windows CE branch `claude/great-darwin-yjmgfi` at `3f757bc2ac0a`.
The console-tested ZIPs retain their original build labels. In
`gui-lines.json`, `source` names the identical Git tree published on main
and `build_source` records the commit in the corresponding source bundle.

## 4. Which launches the evidence covers

- The [38 Background launches and 140 CD music routes](https://github.com/TacitusVox/K-UI-NeXT/blob/2e732f6e29c8101aec5f0c1b82e27f6965d0043a/docs/gui-priority-fixes.md)
  were host fixtures for GUI `6dae1d88593d` on FAT32 and exFAT. The CD
  music fixtures included S5 `713ffc33dbcf` and CART `be05b52800ec`.
- [Earlier console reports](https://github.com/TacitusVox/K-UI-NeXT/blob/2e732f6e29c8101aec5f0c1b82e27f6965d0043a/docs/evidence/cdda-s5-cached-route-bind/console-2026-12-14/README.md)
  identify S5 with GUI `5e555cf70a86`. The [six PAL timing records](https://github.com/TacitusVox/K-UI-NeXT/blob/2e732f6e29c8101aec5f0c1b82e27f6965d0043a/docs/evidence/cdda-s3-zero-tail-store/console-2026-12-15/README.md)
  identify GUI `ed3f706939ec` and `retail-native-cdda.kui` build
  `713ffc33dbcf`, payload CRC32 `E9CBD75C`. They show preparation times and
  repeat cache hits. Timing stops before the reader takes over.
- On 16 December the owner [launched Toy Commander](https://github.com/TacitusVox/K-UI-NeXT/blob/2e732f6e29c8101aec5f0c1b82e27f6965d0043a/docs/gui-save-safety.md)
  on GUI `294ba8445a11` to check save deletion and recovery across a cold
  boot. The report gives no CD music setting, reader identity or timing.
- The reviewed records include no console launch timing or confirmed CD music run for
  `6ff6c3cfcae9` or `d213e874433e`. The two later menu checks covered
  Games selection, backup browsing and Files paging. They leave game
  playback unmeasured. The later browsing report covers the new menu.


The same hardware question remains for `67db511b7a9d`. If S5 is installed,
Dave Mirra Freestyle BMX PAL (T8120D-50) is a previous comparison title.
Use Background New (X), CD music On and virtual VMU Off. Listen to the title
music and save the latest block of `KUI/apps/games/launch-timing.txt`.
Check the actual reader ID and payload CRC. The GUI ZIP leaves readers
untouched. The timing report alone cannot establish audible playback.
