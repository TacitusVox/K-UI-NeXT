<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Reader B startup replay

This host test checks how the original game startup programs and linked B reader interact after bootstrap. It stops just before the first sector read. It cannot establish whether a game boots on a console, plays audio or remains stable in gameplay.

## Run locally

Use the B source repository at commit `65376f42d237`, the matching unstripped reader build directory and a private directory of extracted game files. Set `SH_NM` to the absolute path of `sh-elf-nm` if it is outside PATH. Bash, Git, tar, Python 3 and a host C compiler are required. Set `SOURCE_REF` to select another Git revision when needed.

```sh
bash run.sh /path/to/B /private/games /path/to/B/build/fix-65376f42d237
bash run.sh /path/to/B /private/games /path/to/B/build/original-B
```

Supply the original 32 KiB IP block as `ID.ip` and the extracted startup executable as `ID.bin`. Use the numeric IDs below. Pass a subset of IDs after the build directory to limit the run. The build directory must contain stage.elf, stage.bin, resident-sci.elf, resident-sci.bin and retail-native-dual.kui. The script checks that the stage is the packaged payload at offset 8256 and includes the resident. For the original comparison, use the original linked reader version `24cd3c22df29` with the same B GUI source.

| ID | Program | Role |
|---|---|---|
| 1026 | Rush 2049, European beta 9D-0800-50 | Target |
| 1370 | UEFA Dream Soccer, European MK-5109505 V1.003 | Target |
| 1066 | San Francisco Rush 2049, European retail T-9709D-50 | Control |
| 425 | F1 Racing Championship, European retail 17706D-50 | Control |

The host GUI route harness uses the earlier Reader B observation adapter and compile flags from the launch and repeat checks. It builds first and repeat launch records in disposable scratch space. The script checks the game digest, both records and their pins and loads the resolved fields into the stage. It runs the repository's F1 SH-4 integer model with linked resident initialization, heap hook arming, put-back snapshot, game startup, allocator, linked installer, low map binding, worker and GD calls. The revised reader's Rush preparation runs before arming. UEFA preparation runs from the linked installer. The script supplies the launcher state directly and skips the earlier GUI-to-stage transfer and display calls.

The model supplies a synthetic four-track map and idle card, hardcoded display register values and simulated firmware replies. The synthetic factory-region bytes at A021A000 and system information function 3 agree. Code 00211 represents a European console and 00110 a US console. The PCTRA and PDTRA inputs use cable 3 for TV and cable 0 for VGA. All four programs run with European TV settings. The Rush beta also runs with US TV and VGA. The test checks four live instructions after reader preparation, observes the game’s actual video selection and stops at a game-requested exit or at the first read request. A PAL selection of 122, US TV selection of 56 and US VGA selection of 49 refer to numbers in the game’s code. Cache behavior, real interrupts, hardware timing, media contents, most floating-point operations and actual device transfers remain outside the model. The store counters cover writes made by instructions in the original program image after the heap initializer returns. They exclude normal stores from the resident and worker.

## Interpret the logs

A successful endpoint consists of command 17 requesting one sector at FAD 45166, intact worker magic, no recorded game writes to the reserved reader areas and zero unknown instructions. Original UEFA instead hits the 1,000-call cap with a cleared worker. The revised UEFA startup keeps the secondary allocator away from the worker. With the original reader, the Rush beta reaches the first read under European TV settings. On US TV it requests an exit before the heap hook. On US VGA it takes the alternate area-check path and issues a read to a different address. The revised reader continues past the area check under all three settings and requests the sector at the same destination. The retail Rush control is tested on European TV only. See the sibling rushprobe directory for a separate scratch writer test. Hardware stability remains unverified.

The included logs contain only module digests, numeric case IDs and execution measurements. No game files, extracted game data, launch records or card contents are distributed.
