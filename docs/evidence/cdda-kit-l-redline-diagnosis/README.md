# Kit L's stop page on Redline Racer (evidence)

Record: [docs/cdda-kit-l-redline-diagnosis.md](../../cdda-kit-l-redline-diagnosis.md).
Host only, 19 December 2026. No game bytes are stored here. The programs
were read in place with `python3 -I`; only ids, sizes, hashes, counts,
addresses and results are kept.

## Inputs

| Input | Identity |
|---|---|
| Kit L reader source | commit `273f0f6037af9f132841f605ff196e7e72860607` |
| Delivered kit L reader | `../cdda-cl-batch2-port/retail-native-cdda-l-273f0f6037af.kui`, 377,996 bytes, SHA-256 `6eb27c49f8ed149301fb6b8489e151d08757486756dd7c8d63b1277816bbe153`, payload CRC D8E7B67E |
| Redline Racer (J) T15002M `1ST_READ.BIN` | 901,280 bytes, CRC-32 48F9DCCB, SHA-256 `ad84bc99530a38689fb6013ecc7b8325e7027c3e68587b5a65066c473880ef85` |
| The five other late rows | sizes, CRC-32 and SHA-256 in `outputs/programs.txt` (F1 Racing Championship PAL, Suzuki Alstare PAL and US, Dave Mirra PAL and US) |
| Corpus loader | `../cdda-b2-study-2026-12-05/corpus.py` (`B2_CORPUS`, the owner's 20 November bundle) |
| SH toolchain | the repository's `sh-elf` build, used only to compile one stage object and extract its code |

## Files

| File | What |
|---|---|
| `check.sh` | Reruns everything below. `B2_CORPUS=... SH_BIN=... check.sh TREE READER OUT`, TREE a clean checkout of `273f0f6037af` |
| `programs.py` | Per program: hashes, initializer-shape head counts; for Redline the call site, the slot and the late mark over the file image |
| `reader_finder.py` | Counts the finder's fingerprint tables in the reader file and matches the stage's own finder object against it, relocation slots masked |
| `outputs/compile-switches.txt` | The recipe's dry-run compile lines: the stage TU and the route discovery have the loop and unrolled switches; the finder object has neither |
| `outputs/reader-finder.txt` | Two finder copies in the reader; only one has the loop and unrolled tables. The stage's finder object matches the reader at 0x25754 except its 47 relocation words |
| `outputs/finder-results.tsv` | `tools/native_sci_family_probe.c` on the six late rows, with the finder object's switches and with the stage TU's: Redline -1 versus 1; the other five 1 and the same roles both ways |
| `outputs/programs.txt` | Redline: no reviewed initializer, one loop initializer at 8C0E0DFA; slot 8C098000 = 8C0D2E14; late mark 02A0CA36 |

Not done here: a full reader rebuild, any run of the stage, any console run.
