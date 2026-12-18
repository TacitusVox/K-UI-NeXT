# Rush 2049 startup replay

This host study follows the supplied SH-4 programs from entry to a game-requested exit or the first unavailable asset. The changes apply only to the European beta `9D-0800-50` V1.000 (1026). Retail `T-9709D-50` V1.002 (1066) stays unmodified in all runs. The startup archives and game data stay outside this directory.

## Findings

| Beta, simulated console | Original | After the applicable video changes and relocation |
| --- | --- | --- |
| US composite | Calls exit at `8c0da338` before heap initialization, return PC `8c039692` | Selects TV mode `0x38`, reads the driver and requests `TEXTF.LZS` |
| US VGA | Calls the same exit after GD initialization, return PC `8c0a3adc` | Retains VGA mode `0x31` and reaches the same asset request |
| European composite | Reaches the asset request but uses the reader's memory | Retains PAL mode `0x7a` and uses the new scratch buffer |
| Japanese composite, RGB and VGA | The stock RGB case takes the early exit | All three reach the asset request using the matching country value |

On an NTSC TV, the beta reports mode zero. Selecting the game's 60 Hz timing constants and TV output fixes the first exit. That change alone still leaves a second exit. The game checks the country and broadcast bytes supplied by SYSINFO and then checks a separate game flag. With an unexpected country or broadcast value, it enters a transfer path that looks for `GINXFER.BIN`, absent from the beta inventory, and then requests the exit. The revised comparisons retain the original branches, including the game flag check.

| File offset | Expected | New | Applies to |
| --- | --- | --- | --- |
| `0x0294a6` | `8832` | `8831` US or `8830` Japan | NTSC TV and VGA, SYSINFO country byte +10 |
| `0x0294ac` | `8831` | `8830` | NTSC TV and VGA, SYSINFO broadcast byte +12 |
| `0x0295f6` | `8801` | `8800` | NTSC TV, choose the 60 Hz interval |
| `0x02961c` | `ed31` | `ed38` | NTSC TV, choose mode 56 |

With the video changes alone, the beta clears the 16 KiB at `8c004000` before the heap and subsequently issues four reads and 36 stores in that range. The first later store at `8c04128c` writes `8c006001` after two successful ten-sector reads of `AUDIO64.DRV`. Redirecting 307 checked literal cells to scratch at `8c210000` and moving the BSS end to `8c214000` moves that first store to `8c212001`. The game's heap now starts at `8c214020`. The replay records the same four reads and 36 stores in scratch, zero in the low reader area and no damage to the worker marker through the request for `TEXTF.LZS` at LBA 546875.

## Reproduce

Use Python 3.10 or later and a C11 compiler on a little-endian host. Supply the Reader B source tree and the two original startup archives. Individual game startup ZIPs are accepted as well.

```sh
python3 -B replay.py B PAL-startup-21.zip PAL-startup-22.zip > repeat.tsv
diff -u results.tsv repeat.tsv
```

The harness checks the SHA-256 of both boot programs, both IPs and the audio driver. It compiles against the supplied tree's `src/core/retail_gd.c` and works inside a temporary directory. The source used for this run has GD SHA-256 `8825a5a209af81ed5bd067241dd50d26406598ebbe9a7094e345274fc67d8577`.

- Cable codes are 3 for composite, 2 for RGB and 0 for VGA. Region determines the simulated SYSINFO country and broadcast replies. Mode is the early hardware classification. Video is the chosen SDK output in decimal, with -1 meaning the program exited before selecting one.
- `stock` uses the original program. `timing` applies the last two edits only. `video` applies all applicable video edits. `full` adds relocation. The European full run applies only relocation.
- `armed` records the modeled bottom lease. `ini` and `versions` count GD commands 24 and 40. The audio column counts completed driver transfers. The missing LBA marks the first unavailable content. Counts of low reads and writes start after the lease, with pre-lease stores listed separately.

## Limits

The replay independently applies the expected edits to a temporary copy. It runs the game's allocator and marks a 0x47000-byte worker reservation. It does not run the linked loader, reader or worker. The host supplies cable bits, BIOS replies, an approximate flash partition and synthetic ISO indexes derived from the file inventory. The GD dispatcher receives the supplied audio driver. The model approximates peripheral reads, FPU arithmetic, a vertical tick and a callback flag, and shortens long clear and delay loops. Instruction counts serve as replay checks only. The test ends before loading the first missing asset. Real display, audio, save behavior and later gameplay still require a console test.
