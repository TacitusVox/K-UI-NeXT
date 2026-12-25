# CD music: the R3 trial readers merged (evidence)

Spec: [docs/cdda-r3-merge-spec.md](../../cdda-r3-merge-spec.md). Delivered
18 December 2026, 18:17 CST, as
`KUI-CD-Music-R3-merge-18DEC2026-1817-CST-a95d29752500.zip`
(6,368,249 bytes, SHA-256
`99f8a2744c1ac6752fdb09f2d41d7505a4307dbdce4aa7fc0e8e4d47c5bce842`),
report file ID `D12816641FD6C2192A3EDCEF3D5D715F`. Host checks only; no
console run yet.

## Files

| File | What | Identity |
|---|---|---|
| `kui-boot-a95d29752500.kui`, `kui-runtime-a95d29752500.kui` | K-UI at `a95d2975`, identical | 4,021,924 bytes, SHA-256 `1265e22a…773f`, payload CRC32 `c634826a` |
| `retail-native-cdda-78b9fec622e6.kui` | the merged standard CD music reader | 380,096 bytes, SHA-256 `3d55f24f…4ec4`, payload CRC32 `cba66e0a`, word `0xFFA407FF` |
| `retail-native-cdda-exp-1ad3ccc4bb61.kui` | the Expendable reader, rebuilt at `78b9fec6` | 378,784 bytes, SHA-256 `4d968122…3c36`, byte for byte `../cdda-ab-r3-port/retail-native-cdda-exp3-1ad3ccc4bb61.kui` |
| `package.py`, `README.template.txt` | the manual-copy packager | `package-*` are the archive's README, inventory and sums |

## Host checks (spec section 6)

All host-checked; none is a console result.

1. `outputs/reader-builds.txt`: the E1b recipe at `78b9fec6` rebuilds
   `d485bb93f67b` byte for byte (`a721a646…51a2`).
2. Same file: the Expendable recipe rebuilds the compact trial reader
   byte for byte (`4d968122…3c36`).
3. Same file: the merged reader's published word is `0xFFA407FF`, as
   reader B's; its VGA handoff check passes.
   `outputs/port-split.txt`: the linked port-split list has 9 profiles and
   33 edits (standard 7/30, Expendable 8/31, as before).
4. `outputs/step0-merged.jsonl`, `.log`, `step0-compare.txt`: step 0 over
   the 426 (`../cdda-group-e-round-1b-port/step0b.sh`, R3's `FORM3_DEF`)
   at K-UI `a95d2975` with the merged reader: 200 READY, the same
   decisions and records as the R3 port's `std` and `B` runs (0
   changed). The three DIRECT32 programs (Expendable J and U,
   Millennium Soldier E) stay refused on the standard reader; they take
   the Expendable reader, which the harness does not model.
5. `config/distribution.json` reader-inputs digest moves to
   `bd7bc294…0bde2` (`a95d2975`). Checks 1 and 2 show the accepted
   readers still rebuild.
6. `outputs/check-gui-lines.txt` PASS at `a95d29752500`;
   `outputs/kui-build.txt` (with the SH-4 SCI2 GUI link check PASS);
   `outputs/verify-gui.txt` 1,556 checks on the standard stage with the
   merged reader at `apps/games/retail-native-cdda.kui`;
   `outputs/handoff.txt`, `outputs/cache.txt` (150,093 checks),
   `outputs/cdda-route.txt` (144 cases), `outputs/witness.txt` (after
   the relay re-pin `0ac24002`).
7. The R3 memory hooks: read from the code (each returns at once unless
   its program's size and SHA-256 match) and covered by check 4's
   unchanged decisions.

Not run: a review pass, `make test-shared-game-launch`, and R3's
original-backed models (ChatGPT's results).
