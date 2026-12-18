# A compact reader recheck

The exact private A compact module from 1ad3ccc4bb61 was tested on the host. Its SHA-256 is 4d968122785d7e9dcb1dbb3bc36e2e8c4fb03e208448e55360f0b9471ec53c36. No console build, source tree or updater was changed.

| Owner's edition | First actual read request from game | Start of 220 KiB worker allocation | Gap after largest modeled level request |
| --- | --- | --- | --- |
| Expendable US, 424 | 17, FAD 45166, one sector at 0c157760 | 8c4c5240 | 10,496 bytes |
| Millennium Soldier Europe, 742 | 17, FAD 45166, one sector at 0c157740 | 8c4c5220 | 10,528 bytes |

The gap includes allocation overhead. With the largest 65,537-byte level request held, a further 12 KiB returned null, then 10 KiB succeeded. Freeing both live temporary buffers let the largest request succeed again. There is little room for other simultaneous allocations. The earlier 284 KiB reader failed a smaller 20,481-byte startup font request after the large permanent blocks. This recheck covers the two named editions only.

## What ran

- Each run checks pinned input, executable, IP and GUI record hashes. The harness uses the project's SH-4 integer model and the actual linked background initializer, hooks and game startup. It loads the private GUI record, constructs a raw-track map and seeds the stage state. It skips the selector, file reads, GUI, and the earlier stage extraction path. Firmware information, timer and I/O are modeled.
- Both editions reached the first game-issued disc read without a game write into the reader, the header immediately below it or the low resident. This is the handoff to scripted checks. The game's first sector was not delivered. No simulated level load, complete game boot, real card timing or sound on a console is claimed.
- The two 28-track layouts each ran three times. Firmware and cable values were 00110/3 with a 56-slot map, 00110/0 with 160 slots, and 00211/3 with 160 slots. Fragment boundaries were synthetic. Track and file sizes came from the private inventories. The model gives the same result under these inputs, with zero unknown instructions. Display and cable compatibility still require hardware.
- After the first read request, a script drove PLAY, PAUSE and RELEASE through the linked GD service for tracks 4 through 27, then repeated after the memory stress. It verified 144 statuses per case and the corresponding track numbers. No starts were lost or refused. State transitions alone cannot establish audible playback.
- The intervening 53 calls use the game's real allocation and free routines under the installed hooks. The modeled requests include the graphics, sound and world blocks, both fonts, sound driver, all 21 DATA.DTA sizes one at a time, and a repeat of the largest. The script writes a distinct pattern into each successful allocation, checks overlap, stack restoration, and preservation of the long-lived payloads. Seven more calls check the pressure limit and recovery. It verifies the reader magic and GD vector before and after replay.
- Separate host output tests use each owner's MANATEE 1.01.3b, identical between these two releases, and its own game digest prefix. The driver startup and 3,528 interrupt calls ran in the ARM model. Two simulated minutes per edition gave one key-on, 6,970 checks and a maximum 153-frame clock difference on channels 61 and 62. Separate linked SH-4 checks covered 20,000 coding words, ring wrap and stack use. The auxiliary used at most 1,140 of 1,776 usable bytes. Behind the output gate the bound was 304 of 704 usable bytes.

## Reader layout and card test

The linked worker image is 52,992 bytes and the worker has 68 KiB including its state and stack. The 160-slot map and shared region occupy the next page. The auxiliary starts at offset 0x12000 including its front page. Its 30,656 image bytes fit below the private stack at 0x19900. The data area runs from 0x1a000 up to 0x37000. It holds 34 raw sectors, the stream state at data offset 79,968, block buffers starting at 81,920, retained counters at 84,992 and a 32 KiB ring at 86,016. The normal window serves at most 32 sectors per request. The separate staging limit is 36 sectors. The source asserts these layout limits in toy_wire_ahead.inc and toy_resume_verify.inc.

**One existing test expectation failed under injected stalls.** The test interrupts an audio track with a data read, opens a read-ahead window, then plays again. The game data read ending a play is enabled intentionally by TOY_CDDA_PICKUP. With the fixture's dense stalls, the compact build needed two extra rereads within ten modeled frames after the next PLAY.

| Host card scenario | Stream starts | Rereads | Bytes delivered | Original one-start expectation |
| --- | --- | --- | --- | --- |
| Full or compact, no stalls | 1 | 0 | 91,136 | Pass |
| Full layout, dense stalls | 1 | 0 | 91,136 | Pass |
| Compact layout, dense stalls | 3 | 2 | 81,920 | Fail |

The strict run preserves that failure. The diagnostic compact run separately requires a start for each reread plus the initial start, exactly two dense-case rereads, no missing or silent data, no refusals or declines, and at least 81,920 bytes. Under those conditions all later scenarios also completed. This isolates a difference in timing and retries in the synthetic card model. It does not identify a real-world dropout or prove that the console's ring stays full. The comparator uses the same host sources with the larger layout. Neither mode measures the user's physical SD card.

The stock integration fixture places the stream after 62 slots and lacks the late-offset getter needed with these switches. The script adjusts three slot counts in a temporary copy, checks the published late offset, supplies the getter and explicitly enables the compact layout macros for the host. Production code stays untouched. The compact host test uses 34 slots, matching the reader. The full comparison uses 62.

## False call edges in the shared-workspace test

The old Python checker treated data after an unconditional transfer's delay slot as executable. For the compact module, 8c101b54 and 8c101b5e read a data address at 8c101b88. A jump at 8c101b64 and its delay slot precede the literal pool. Decoding that data again incorrectly produced a call from toy_report_format to the persistent SD transaction. The general A revision had a similar false edge to chain. The supplied test-only patch excludes complete terminal pools referenced by preceding PC-relative loads, allowing NOP padding. It keeps the original load references and refuses to skip a suffix if a direct branch or function enters it or the preceding delay slot. This is a disassembly heuristic, not a proof about arbitrary indirect branches.

The six share.log workers in order are original A, 88627460d1de, 1ad3ccc4bb61 compact, original B, 65376f42d237 and 7f976da7f53d. The revised detector accepted all six and rejected each of 24 altered readings for each worker. The script also tests seven negative pool examples. It applies its patch only in a temporary directory.

## Reproduction

Use a clean full checkout of 1ad3ccc4bb613285f0730787195f286049e76a1c, its SH-4 tools, GCC with ASan and UBSan, Python 3, Unicorn 2.1.4, Capstone 5.0.9, GNU make and patch. Use the linked build directory from that checkout's compact recipe. Its ELF files and intermediate objects are required. Keep Python assertions enabled.

The private input folder holds 424 and 742 with suffixes .ip, .bin, -info.json and -MANATEE.DRV. Use IP.BIN, original 1ST_READ.BIN, startup-info.json and original MANATEE.DRV respectively. The GUI record folder holds 424.bin and 742.bin with the 1,024-byte record plus 32-byte digest. These inputs and all memory snapshots are excluded. The card and checker tests need no owner files.

~~~bash
bash replay.sh CHECKOUT COMPACT_BUILD PRIVATE_INPUTS GUI_RECORDS
bash card.sh CHECKOUT full
bash card.sh CHECKOUT compact
bash card.sh CHECKOUT strict
bash test-share.sh CHECKOUT WORKER_BUILD [MORE_WORKER_BUILDS...]
~~~

Run the strict command on its own. It should exit nonzero at the recorded one-start check. Files compact.log, compact-card.log, full-card.log, strict-card.log and share.log contain sanitized results.
