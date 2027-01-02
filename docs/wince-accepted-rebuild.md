<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Do the accepted Windows CE readers still rebuild?

1 January 2027. Host builds only, nothing run on a console. First part of item 3 of [the roadmap](https://claude.ai/artifact/1i9XkHVj5TuCfBns7AHRXW); it closes point 4 of [the pickup note](wince-pickup-2026-12-31.md#open). Nothing went to Main.

**Yes, from the sources of the everyday candidates. From the two newest sources (Surfer 3, and the end of the branch) the shipped files come out different, in two label rows of the error page and nothing else.**

## Which readers count

| Group | Files | Where the record is |
|---|---|---|
| **Shipped and accepted:** the generic reader `91b0540103f0`, Armada with CD music and VMU, and 22 CD music readers | 24 | `config/distribution.json`, [accepted progress](accepted-progress.md), [provenance](distribution-maintenance.md#rc1-reader-provenance) |
| **Newer, and worked on the owner's console:** CD256 `cf9c7e21b842` for 4x4 Evolution (US), Taxi 2, Sno-Cross (US and Europe); `f8aeff3c3a14` for Spirit of Speed 1937 (US), one clean run | 5 | the handoff's `milestones.md`, [the pickup note](wince-pickup-2026-12-31.md#where-it-stands) |
| **Newer, no console result found:** the generic Quartz reader `27923cdf4ae7`, CD256 for Greatest Arcade Hits 2 and Railroad Tycoon II | 3 | the same |

The shipped group is accepted as a set; not each of its games has its own console result. The last group is not accepted. It was built because the everyday reader may be chosen from it.

Not counted: the Surfer readers (Surfer 3 rebuilt already, [record](https://github.com/TacitusVox/K-UI-NeXT/blob/claude/project-thread-h67inw/docs/wince-sofdec-window-build.md)), the 49 CD music modules of `227448f3f7fa` (console-run in part, never recorded as accepted), and the Smash Pack files (own recipes and records).

## Result

Complete files compared, all bytes.

| Built from | What | Identical |
|---|---|---|
| each reader's own snapshot | the 8 newer readers | **8 of 8** |
| `40ba6fe7`, CD256 | the 24 shipped readers | **24 of 24** |
| `a1f58754`, Quartz | the same | **24 of 24** |
| `ab548f9f`, Surfer 3 | the same | **0 of 24** |
| `094f567e`, end of the handoff branch (Surfer 4's source) | the same | **0 of 24** |
| `ab548f9f` with the old label rows | the same | **24 of 24** |
| `094f567e` with the old label rows | the same | **24 of 24** |

Every file with its checksums: [the newer ones](evidence/wince-accepted-rebuild/handoff.csv), [the shipped ones](evidence/wince-accepted-rebuild/shipped.csv).

## What differs, and why

`c1637d4a` (the source of `f8aeff3c3a14`) changed two rows of the error page in `src/loader/retail_resident.c`, `stream_lines()`. Surfer 3 and everything after it inherit that.

| | Shipped | Newer sources |
|---|---|---|
| Row 1, last name | `CH2 LATE` | `SLOW OK` |
| Row 2, first name | `DMAORBAD` | `SLOW ERR` |

- **The new names are the right ones** [code]. With the slow spell on, those two counters hold the blocks read at the slower clock and those lost there (`src/loader/sci_stream.h`). All 24 shipped readers have it on, so their error page names two numbers wrongly.
- **The change was meant for the new readers, but its condition is `KUI_CE_SCI_SLOW_AFTER_OVERRUN`,** which the shipped recipes set too. The row above it is limited to the 256 KiB readers; these two are not.
- **Nothing else moves them.** The files keep their sizes. The changed names shift a few text addresses, and so the build's checksums. With that one source file taken from `40ba6fe7`, all 24 are the shipped bytes again, from both sources.
- It is text on a page shown after a stop. No reading, timing or music code is different.

## What it means for the next step

- **CD256 or Quartz as the base:** no open question about the shipped readers.
- **Surfer 3 or later as the base:** either keep the better names and record the 24 files as changed in text only, or limit the two rows to the new readers. The second is a one-line condition and lets the 24 stay as they are. It is not done here: that is a source change and belongs to the step that chooses the base.
- `reader_inputs_sha256` in `config/distribution.json` must be updated with the chosen base. It still holds `410724d4…`; the sources give `6e8b4361…` (Quartz), `487d07ba…` (Surfer 3) and `71c87fb3…` (end of the branch). `tools/stage_distribution.py` refuses to stage until then.

**Not checked:** the readers of the regular games. The handoff changes files they share (`retail_async.c`, `retail_resident.c`, `sci3.c`), and no rebuild of them from these sources is on record. That is needed before the merge into Main, not for the choice of a reader.

## How it was built

- KallistiOS `fcfa7d869471`, GCC 15.2.0, binutils 2.45.1, Newlib 4.6.0, built from source with `tools/setup_kos.sh` (`gnu_mirror=ftp.gnu.org`, because the default mirror is blocked here). The same versions as [Surfer 3's rebuild](https://github.com/TacitusVox/K-UI-NeXT/blob/claude/project-thread-h67inw/docs/wince-sofdec-window-build.md).
- The recipes are `tools/rebuild_distribution_wince.py`'s for the 24, and the kits' own build scripts' for the 8. Each build has the delivered file's build ID and starts from clean objects.
- **The 24 carry "K-UI V2.0.0" in their launch line,** the version when they were built. The build sets that one line of `include/kui/version.h` back, as on [17 December](evidence/sci2-reader-comparison-2026-12-17/version-replay.md). With today's `3.0.0-rc.2` none of them can match.
- The handoff's own check passes: 156 files, 84 archives, 31 source versions replayed.

Again: [rebuild.py](evidence/wince-accepted-rebuild/rebuild.py), from a checkout that has `codex/wince-reader-handoff`.

```sh
source .deps/kos/environ.sh
E=docs/evidence/wince-accepted-rebuild/rebuild.py
python3 -B $E /tmp/rb/handoff handoff KITS      # KITS: the handoff's console ZIPs unpacked, one folder each
python3 -B $E /tmp/rb/shipped shipped 40ba6fe7 a1f58754 094f567e+labels ab548f9f+labels 094f567e ab548f9f
```
