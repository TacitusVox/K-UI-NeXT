# R3 optional survey verification

One blank STREAM.TXT can record six launches across the three trial reader builds in this host model. A successful launch-sector write reserves a slot even if the user skips the report or the game stops before the report gesture. A launch alone cannot tell us whether the game reached its menu or played music.

## Scope

The supplied 100-slot blank was compared byte for byte against the generator, copied to a fresh FatFs RAM disk and looked up through the production stage. The script uses the repository's SD fixture, adapting the build label for each trial. It includes the production launch, report seed and two-sector report writer. The game identities, track maps, card, worker state, and report contents are test inputs. No game files or console logs are needed. The stage and worker checks in linked.py verify packaging only. Physical SCI timing, gesture recognition, actual report formatting, resets and gameplay remain untested.

The runs cover FAT32 and exFAT, each partitioned or unpartitioned and sequential or fragmented. The test checks every sector of the RAM disk for unexpected changes and remounts the file after each launch. It injects a timeout on the second report write for slot 002. With the same file still present, the next launch must use 003. The parser must return this sequence and the 94 unused slots.

| Slot | Synthetic trial input | Expected report |
|---|---|---|
| 000 | T2204M | Saved |
| 001 | T40208N | Skipped |
| 002 | T15104N | Interrupted |
| 003 | T15101D-50 | Saved |
| 004 | 9D-0800-50 | Skipped |
| 005 | MK-5109505 | Saved |

No writes are expected for an absent file, malformed header, full file, second save to a completed slot, or an overlap with game data at any of the next slot's three sectors. The supplied optional file stays under Desktop in the ZIP so copying KUI alone cannot overwrite an existing survey. Save an existing file before replacing it. Keep only one copy of a particular survey ID on the card.

## Reproduction

Use a Linux host with GCC, Bash, Python, readelf and the R3 repository dependencies, including FatFs. The scripts create temporary data only. The commands below assume the current project worktree layout. Replace the paths with corresponding local trees or build output directories as needed. The final three source comparison arguments to check.sh are optional.

```sh
bash recheck/survey/evidence/check.sh recheck/AB recheck/STREAM.TXT recheck/A abbuild/B abexp/small
python3 recheck/survey/evidence/linked.py recheck/delivery/*.zip recheck/STREAM.TXT \
  recheck/A/build/fix-1523735084fd abbuild/B/build/fix-65376f42d237 abexp/small/build/exp
```

The source tree for this run was 07f863a119b8. The source comparison covers the survey stage, shared core, report seed, report writer, relevant wire headers and parser. The host build enables both address and undefined behavior sanitizers and the optional CLEAR record fields. See results.log and linked.log for the outcomes.
