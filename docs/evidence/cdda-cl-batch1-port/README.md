# CD music: C–L batch 1 port (evidence)

Record: [docs/cdda-cl-batch1-port.md](../../cdda-cl-batch1-port.md).
Delivered 18 December 2026, 21:11 CST, as
`KUI-CD-Music-CL-batch1-18DEC2026-2111-CST-91be66b004e8.zip`
(7,060,781 bytes, SHA-256
`0e7b3feca67428e341ae4a201512db6903c1c68fd6fd5e5eea9dd2eaa71b1d90`),
report file ID `CBC3810984281AA5ABEFC080D52B89EC`. Host checks only; no
console run yet.

## Files

| File | What |
|---|---|
| `kui-boot-91be66b004e8.kui`, `kui-runtime-91be66b004e8.kui` | K-UI at `91be66b0`, identical: 4,033,104 bytes, SHA-256 `c02d6024…0723d`, payload CRC32 `54c30849` |
| `retail-native-cdda-<kit>-<build>.kui` | the five kit readers D, F, G, H, I, each byte for byte its `KITS.tsv` `reader_sha256` |
| `soundness.py` | reads each target's original program in place (`python3 -I`) and checks each kit's facts |
| `step0c.sh` | step 0 over the 426 with the real K-UI exit mask (`step0b.sh` hard-codes `0x3ff`) |
| `package.py`, `README.template.txt` | the manual-copy packager; `package-*` are the archive's README, inventory and sums |
| `outputs/` | the host check outputs listed in the record |

No private game data is stored here: the scripts print addresses, values
and hashes only.
