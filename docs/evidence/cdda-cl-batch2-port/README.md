# CD music: C–L batch 2 port (evidence)

Record: [docs/cdda-cl-batch2-port.md](../../cdda-cl-batch2-port.md).
Delivered 18 December 2026, 22:40 CST, as
`KUI-CD-Music-CL-batch2-18DEC2026-2240-CST-0bc8f83d42a4.zip`
(6,615,998 bytes, SHA-256
`184c9ab74bebc9d9c1f722f8e7a813fa98859ab097dc526a32fecccb95708f1b`),
report file ID `B93C476D0717915D11DF8B709C0F3603`. Host checks only; no
console run yet.

## Files

| File | What |
|---|---|
| `kui-boot-0bc8f83d42a4.kui`, `kui-runtime-0bc8f83d42a4.kui` | K-UI at `0bc8f83d`, identical: 4,034,708 bytes, SHA-256 `ccd5deab…8320`, payload CRC32 `3fb25aae` |
| `retail-native-cdda-<kit>-<build>.kui` | the three kit readers C, J, L, each byte for byte its `KITS.tsv` `reader_sha256` |
| `package.py`, `README.template.txt` | the manual-copy packager; `package-*` are the archive's README, inventory and sums |
| `outputs/check-gui-lines.txt` | `check_gui_lines.py` at `0bc8f83d42a4`: PASS |
| `outputs/rebase-*.txt` | the rebase's host checks at `b83e285f`: reader rebuilds, step 0, the 4B cross-check, verify-gui, test-shared-game-launch, test-game-vga |

The rebase checks hold for `0bc8f83d42a4`: the merge brought docs only
(no file outside `docs/` differs from `b83e285f`, which `package.py`
asserts), and the built K-UI differs from the rebase's `b83e285f15e4`
only in the build-ID text and the header checksum (28 bytes) [count].

No private game data is stored here.
