<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: Looney Tunes Space Race (EU), layout and exit study

For [cdda-looney-tunes-study.md](../../cdda-looney-tunes-study.md).
Run 19 December 2026 (CST) on the host. **No console run. Nothing was
built for delivery. No source file was changed.**

No game bytes are in this folder: only sizes, CRC-32s, SHA-256s,
addresses, counts and gate answers. The owner's files were read in place
with `python3 -I`. Disassemblies stayed in the scratchpad and are not
committed. One run (`gates-cut.json`) needed a prefix of `SPACERACE.BIN`
as a file: it was written to the scratchpad, used once and deleted.

## Inputs

The owner's files (the two launcher-files ZIPs, 19 December):

| File | Bytes | CRC-32 | SHA-256 |
|---|---:|---|---|
| `1ST_READ.BIN` | 108,344 | `645925A3` | `b1948018c9df00e05816278f49a34480bb38e54c0da85354bf094bbe8090fbc7` |
| `FMV.BIN` | 497,980 | `02F1DBC5` | `9ce29059e1e1a1e94d6c7757e2319ee19fd8bc16d22182f32d6643a11efd9775` |
| `SPACERACE.BIN` | 2,217,196 | `BDDED551` | `9183b340df1c1426fc6f3fcd98e15ed5623cb228b4f846f95b8b34cdb8b95c10` |
| `GINXFER.BIN` | 8,436 | `688C64ED` | `fa12196993a7c757a78565963e257cd33443f80b3f226729fdc1cf7da51ed5b3` |
| `GINSU.INI` | 241 | `41833115` | `0b3c1a8ce13965876764b8c8630307e50780aea8a99d71f06784e95f8c2c6644` |
| `IP.BIN` | 32,768 | `E52F29A4` | `e26862388defffd37e75ea5a992c843720392f1570fb55062f043c9dc9b62f14` |

In this repository and its records:

| Input | Identity |
|---|---|
| K-UI source | this commit's parent `20151a38`; `src`, `include`, `config`, `resources` and the Makefile equal the accepted combined K-UI `3b9385f0698b` |
| K-UI make log (production switches) | the combined build `3b9385f0698b`, `make.log` SHA-256 `f4dae8f9b303b434a27d1e08877b539da308e3494410669e54829b4e101fe882` (not stored). `EXTRA_DEF` is its `games_retail.c` `-DKUI_NATIVE…` switches without `CDDA_MANIFEST` and `ZERO_TAIL_MARKS` |
| Standard reader | `../cdda-r3-merge/retail-native-cdda-78b9fec622e6.kui`, `3d55f24fea397bf61829ac41559373767ed1a0f2e7c14fe276e6440cfcf84ec4` |
| Harnesses reused | `../cdda-a1-direct-start/route_paths.sh` (`7f69e4a8…333d1e`); `../cdda-group-e-round-3/build_gates.sh` (`f1f62591…38dc`); `../cdda-group-e-study/ge_gates.c` (`41184f47…a9bb`) |

## Files

| File | What |
|---|---|
| `chain_facts.py` | Sizes and hashes; `GINSU.INI`'s entries; staging literals; `GINS` blocks; the staging arithmetic; the leases; `SPACERACE.BIN`'s section table, restart routine literals, zero tail, and the layout root's literals and namings |
| `refs.py` | Literal words equal to a value and the `MOV.L` instructions that load them |
| `instrument.py` | Copies a K-UI source with each `return false;` counting its line first (line numbers kept) |
| `lt_probe.c` | Runs K-UI's driver, layout (D12 and unaligned rules) and exit checks (bare, then rules `0x37FF`), optionally on a prefix, and prints each refusing line |
| `build_probe.sh` | Builds `lt_probe.c` with instrumented copies of `vmu_native_layout.c` and `vmu_native_exit.c` |
| `build_probe_e2.sh` | The same, with the scratch copy of `crt_bootstrap` also accepting a BSS begin inside the image when the rest is zero (option E2). An experiment, not a source change |
| `outputs/sdk-std.jsonl` | K-UI's SDK check on the three programs, first and repeat launch |
| `outputs/gates.jsonl` | Each gate on its own, the three programs |
| `outputs/gates-cut.json` | Each gate on `SPACERACE.BIN`'s first 0x1B0AC8 bytes |
| `outputs/probe.txt` | `lt_probe` on the three programs, whole files |
| `outputs/probe-full.txt`, `probe-cut.txt`, `probe-cut32.txt` | `SPACERACE.BIN` whole, cut at `0x1B0AC8`, cut at `0x1B0AE0` |
| `outputs/probe-e2-full.txt` | `SPACERACE.BIN` whole, with the E2 experiment |
| `outputs/chain-facts.txt` | `chain_facts.py`'s output |

## Commands, as run

`L` is the folder with the owner's files (`lt/` the first ZIP, `lt2/` the
`GINSU.INI` ZIP, `lt3/` the `FMV.BIN` ZIP), `T` the worktree, `ML` the make
log above, `R` the run folder, `P` a file of `id<TAB>path` lines:
`LT-LAUNCHER` `L/lt/1ST_READ.BIN`, `LT-FMV` `L/lt3/FMV.BIN`,
`LT-SPACERACE` `L/lt/SPACERACE.BIN`.

```
REPO_TREE=$T KUI_MASK=0x37ff bash $T/docs/evidence/cdda-a1-direct-start/route_paths.sh \
    $T $ML $T/docs/evidence/cdda-r3-merge/retail-native-cdda-78b9fec622e6.kui $R/sdk-std.jsonl $P
X=$(grep -E ' src/apps/games_retail.c( |$)' $ML | head -1 | tr ' ' '\n' | grep -E '^-DKUI_NATIVE' \
    | grep -v -e ZERO_TAIL_MARKS -e CDDA_MANIFEST | tr '\n' ' ')
EXTRA_DEF="$X" bash $T/docs/evidence/cdda-group-e-round-3/build_gates.sh $T $R/ge_gates
for f in $L/lt/1ST_READ.BIN $L/lt3/FMV.BIN $L/lt/SPACERACE.BIN; do $R/ge_gates $f 37ff 47000; done > $R/gates.jsonl
head -c $((0x1B0AC8)) $L/lt/SPACERACE.BIN > <scratch>/sr-cut.bin    # deleted after the next line
$R/ge_gates <scratch>/sr-cut.bin 37ff 47000 > $R/gates-cut.json
EXTRA_DEF="$X" bash build_probe.sh $T $R/lt_probe
for id in LT-LAUNCHER LT-FMV LT-SPACERACE; do echo "##### $id"; $R/lt_probe <path of id>; done > $R/probe.txt
$R/lt_probe $L/lt/SPACERACE.BIN > $R/probe-full.txt
$R/lt_probe $L/lt/SPACERACE.BIN 0x1B0AC8 > $R/probe-cut.txt
$R/lt_probe $L/lt/SPACERACE.BIN 0x1B0AE0 > $R/probe-cut32.txt
EXTRA_DEF="$X" bash build_probe_e2.sh $T $R/lt_probe_e2
$R/lt_probe_e2 $L/lt/SPACERACE.BIN > $R/probe-e2-full.txt
python3 -I chain_facts.py $P $L/lt2/GINXFER.BIN $L/lt2/GINSU.INI > $R/chain-facts.txt
python3 -I refs.py $L/lt/SPACERACE.BIN 8c010000 8c078bd8 8c1b49bc 8c0080f0 8c0080fc
```

`refs.py` was also used, as above, on the launcher and `FMV.BIN` for the
staging constants; its outputs named the places `chain_facts.py` prints.
The code reads behind the study's [code] tags used private disassemblies
(`objdump -b binary -m sh4 -EL`), not committed.

## Results, in short

- `SPACERACE.BIN`: UNSUPPORTED today. Layout refused at
  `uniform_from_bound` line 776 (no root; `uniform_root_registers` line
  527, D9's `uniform_entry_root` line 579). Exit refused at
  `exit_discover` line 890 (bare) and `crt_bootstrap` line 495 (rules).
- On the first 0x1B0AC8 bytes, or whole with the E2 experiment: exit rule
  h, family 19, entries `8C1B5C3C`, `8C1B5C6C`, `8C011D98`, cleanup
  `8C1B7254`. Only the layout still fails.
- Launcher and `FMV.BIN`: READY, family 9 exits, ordinary layouts.

## Not run

- Any console run; any K-UI or reader build for delivery.
- The 426-program corpus with the proposed rules (no rule was written).
- The pool-demand model (`EMU_LEASE`).
- The stage's own replay on a would-be record (no record exists yet).
