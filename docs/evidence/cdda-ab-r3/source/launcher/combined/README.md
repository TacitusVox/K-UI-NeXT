# A and B Revision 3 launcher checks

The combined menu build is `07f863a119b8`. The ZIP digest is `d6ec2da8bc4bd6583e2f98df9f7b2c14c718bd297d662ccf84dbfbac9f2ec2fd`. This test checks the complete ZIP and reads all five SD files from it. It compares the three packaged readers byte for byte with the independently supplied A3, prior B2 and prior compact modules. Both packaged menu files are identical. The test executes the host build of the corresponding menu's launch code.

## What the tests cover

One virtual card of each type holds twelve GDIs together. These are generated four-track discs with the original IP and startup program in each. FAT32 and exFAT run independently. Each launch starts a fresh host process with the same card image. The first six launches alternate A and B, starting without a standard CD music module. The next six reverse the order. A second series adds the old A or B regular reader, verifies other games stay on their ordinary path and checks what happens when files are incomplete. All tests use New (X) with CD music on, no RAM patches and Virtual VMU off except for tests explicitly enabling that setting.

| Trial path suffix | Reader build | Program IDs and revisions |
|---|---|---|
| -a3.kui | 1523735084fd | 715 Marionette Handler 2 JP 1.004, 698 MagForce Racing US 1.001 |
| -b3.kui | 65376f42d237 | 1370 UEFA Dream Soccer Europe 1.003, 1026 Rush 2049 EU beta 1.000 |
| -exp3.kui | 1ad3ccc4bb61 | 424 Expendable US 1.000, 742 Millennium Soldier Europe 1.000 |

The regular controls were MagForce Europe (697), Re-Volt US (964), Expendable Japan (1098), Viva Rock Vegas Europe (457), Rush 2049 retail Europe (1066) and F1 Racing Championship Europe (425). The first four used A2 as the regular reader. The last two used B2. Running these configurations checks dispatch only.

| Per filesystem | Prepared | Refused without changed card bytes |
|---|---:|---:|
| No regular reader, fresh and reverse order | 12 | 0 |
| Legacy regular readers present | 12 | 0 |
| Wrong program size or changed final byte at the same path and restored source | 6 | 12 |
| Regular controls | 6 | 0 |
| Virtual VMU on, large allocation denied, cancellation during program read | 0 | 18 |
| Ten bad or missing module cases per target and restored modules | 6 | 60 |
| Truncated cache, damaged record with intact owner, repeated launch | 15 | 0 |
| Additional run with R2 caches, including six R2 preparations | 18 | 0 |
| Additional run using 2048-byte data sectors | 12 | 0 |

In the full run each target has a retained prior mapping where available. The size check refuses the changed length before opening any CD music module. A change to the final byte produces the checksum error even with a good cache at the same game path. A missed allocation produces the SDK error. Cancellation keeps the normal cancellation text. Each failure leaves the full virtual card digest and last successful launch sequence unchanged, opens no files for writing and produces no staged payload.

The module tests place one of three older modules, a short file, a changed payload with recomputed package CRC, a changed build ID, a damaged payload, each of the two other trial readers or no file in the selected slot. The ordinary path is still populated. No test falls back to the ordinary reader. Subsequent restores launch with the intended module. Overlaying a later 4D R2 menu then replaces both GUI aliases while leaving all three trial paths intact. The recovery step removes only those new paths on this fixture. On an actual card restore any previous versions from backup.

For each successful launch the harness checks the selected module path, build and CRC, staged bytes outside the map, mode and SDK seed areas, map reader flags, executable and IP CRCs, mode, populated seed and its integrity fields. The 1,056-byte record hashes in `seeds.json` are the archived R2 launch expectations. Every R3 target reads each logical program sector once, including both compact titles that needed two reads under R2. With the R2 cache retained, the menu reuses Rush and the two compact records. It rebuilds both A3 records. UEFA performs a full SDK discovery on every launch. The real SDK routines are called for all originals. The harness watches write opens and checks the bytes of sentinel VMU, survey, user and system files and installed software after transfers.

## Limits

These tests end at launch preparation. They establish no Dreamcast gameplay, audio, display, controller, physical SD timing or power-cycle result. They do not run the SH-4 GUI or loader. The session-card launcher is invoked with one selected disc and an empty card selection. `alloc` in the results counts peak live allocation requests during the host call. The hardware allocator, fragmentation and other running services may differ. The instrumented fixture enables AddressSanitizer and UndefinedBehaviorSanitizer with leak detection disabled. It checks the tracked allocations are released after freeing the payload. The real startup progress, settings UI, update bank selection, saves, game reports and recent-file logic outside this launcher are outside the fixture.

## Reproduction

Use Bash, Python 3.11 or later, a host C compiler and initialized K-UI dependencies in the three GUI checkouts. Supply absolute paths. AB is at 07f863a119b8, A2 at 2fd30f6c7e29 and B2 at 654c339fd1c2. Use separate program folders with `ID.bin` and `ID.ip` pairs. A uses 715, 698, 424, 742, 697, 964, 1098 and 457. B uses 1370, 1026, 1066 and 425. Supply separate folders with the earlier 4B A and B ZIPs, both R2 ZIPs and the two SCI2 overlays. Each archive name and digest is listed in the log. The ninth argument is the A3 module. The tenth is the final ZIP. Test images and any temporary program or record files stay in a temporary directory and are deleted on exit.

```sh
bash replay.sh "$AB" "$A2" "$B2" "$A_PROGRAMS" "$B_PROGRAMS" "$OLD_KITS" "$R2_KITS" "$SCI2_MENUS" "$A3_MODULE" "$FINAL_ZIP"
```
