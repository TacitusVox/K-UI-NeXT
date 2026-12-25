<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: Star Gladiator 2 and Plasma Sword with CD music, 19 December 2026

For [cdda-sg2-plasma-study.md](../../cdda-sg2-plasma-study.md). Host only.
Nothing here was built or run on a console. No program bytes, disc data or
saves are kept here: the programs were read in place, and every script
prints addresses, sizes, counts and a few values only.

## Inputs

| Input | Identity |
|---|---|
| Source tree | This branch at `8f5b3a230c1ec1fb9907f5fd8b309046fe0f942d`, read in place (no build). No source file changed since `72958d67`, where most of the reading was done, nor up to the branch head `20151a38` (docs only) |
| Installed K-UI | `3b9385f0698b` ([gui-lines.json](../../gui-lines.json)); its round's console result is recorded in [cdda-combined-19dec.md](../../cdda-combined-19dec.md) |
| Standard CD music reader | `78b9fec622e6` ([accepted-progress.md](../../accepted-progress.md)) |
| `cdda-cl-batch2-failure/real_route_prod.sh` | `639bdfa3abe0f4d9…` (named by the spec; not run here) |
| `cdda-cl-batch2-failure/trial_route.py` | `4618f2db830e3e27…` (named by the spec; not run here) |
| `cdda-combined-19dec/build_readers.sh` | `f20981f7491b2f0b…` (named by the spec; not run here) |
| The owner's corpus bundle | `library.json` SHA-256 `bddfc05aacb709a2926023450556c4e66c386fdbac675d409802260f130e78eb` (1,484 entries); read in place (`B2_CORPUS`) |

The four programs (`1ST_READ.BIN`) and their discs:

| Row | Disc | Bytes | CRC-32 | SHA-256 |
|---|---|---|---|---|
| 1230 | Star Gladiator 2 trial (J, IP product `6107181`, `V1.000`; the name is the VGA catalog's) | 9,513,816 | `780DCABA` | `21d80772199f159d2ffe5d7589091fb91ead3cd5b392e6b47dad1e088c18bb5f` |
| 1231 | Star Gladiator 2 (J, `T1204M`, `V1.002`) | 9,514,072 | `3235BBF6` | `7b33bdd5a66a919d8b92594dca8a28a3d5b5c48484342c587c0d4d5a634d6037` |
| 890 | Plasma Sword (E, `T7005D  50`, `V1.001`) | 9,518,936 | `F28415D1` | `ece7c3532e3e8bf753bb870e1b17ec97c30c5c647832cb94cc4411f4ddfbde11` |
| 891 | Plasma Sword (U, `T1207N`, `V1.001`) | 9,514,104 | `0B9BD71C` | `925624720fa1825f9b107cbe860e168ae391f78046df8c3516a1e4a9dc9d493d` |

| Row | `IP.BIN` SHA-256 | Area field |
|---|---|---|
| 1230 | `22c1e557e8ac7f7b5177bc75410ad7d3640748c28eca668cdabd351fd69148ad` | `J` |
| 1231 | `ababe395e09cd1ba0da057ad8296f58f532b69be4475917a99fbd0bf15f0bb06` | `J` |
| 890 | `9034f96a46d79c6aed746f00cd15e68a36e081f9b8b123b678af9b0794adf8ce` | `E` (third slot) |
| 891 | `1b6f2c0a690a681bd11086cc947f7b1cfdf5a0d3c0d68c1ec8201a57ae98461e` | `U` (second slot) |

- Every disc: 66 tracks, 63 audio, 62 of them in the high-density area
  (from each `disc.gdi`).
- All four carry the same `MANATEE.DRV`: 33,568 bytes, SHA-256
  `64c38a8d253c82ee23a183f792e2b8783604ae676cc75d4b9a7bb15b70d5f423`.
  Earlier records name it MANATEE 1.01.40
  ([Test 90's driver logs](../cdda-background-test-90/output-drivers.log)).
- The product names the corpus folders spell `T7005D-50`; the IP field is
  `T7005D  50` (two spaces), which is what K-UI's metadata keeps.

For comparison only (`libraries.txt`): Wetrix+ (US, `T8111N`, row 1444),
the pd 1.09 program that played with CD music on 12 December
([accepted-progress.md](../../accepted-progress.md)). Its `1ST_READ.BIN`:
1,475,872 bytes, CRC-32 `BAF2C701`, SHA-256
`231ee77a342d91a5d983d41d3de2ffde768bf4c14b288344cd9c71f4c66e7173`.

## Scripts

All run under `python3 -I -B`. `rerun.sh` reruns every output below; its
header has the usage.

| Script | SHA-256 (first 16) | What it prints |
|---|---|---|
| `sh4.py` | `1c845ce347cd3471` | A small SH-4 disassembler library for the others |
| `layout.py` | `9676fb20afee4b27` | The layout crt0 sets: the entry's jump to the code, crt0's region words, and how much of each span between them the file holds as non-zero bytes |
| `rows4.py` | `6fb891681c16a781` | Identity; the SDK start-up's pool computation, end-word literal and its loads; the start-up's callers; the padding after its last branch; the pool raise and its four edits; the vertex-buffer call, its size literals and the layout arithmetic before and after the cut |
| `heapusers.py` | `5bc421983d7c88de` | Every code site that calls the SDK allocator's allocate entry, with the constant size where there is one |
| `above.py` | `5537d53233875e32` | Words that name RAM at or above the program's end: which of them code loads, which sit in the data area, and whether each lies above where the vertex buffer starts after the cut |
| `calls.py` | `16ffb09d9454d474` | The calls a function makes, in order, up to its return |
| `facts.py` | `fc7117b9fcecfd9e` | The initializer's DIRECT32 roles; both end-word loads feed only the pool computation; the stacked begin is never read again; Plasma Sword E's two starts |
| `sound.py` | `c4f95b3b55a9d40f` | The sound library's text, any 0/64/0 split call of the later library, and the driver file's size and SHA-256 |
| `finish.py` | `c579ae587fbfe650` | Plasma Sword (E): the Maple finish its shut-down reaches, set against the finish the reader's controller-shutdown proof binds; the flag that gates it and the start-up call that sets it |
| `vga_overlap.py` | `ae4655789769bda4` | The design's memory-fit edits (from `rows.txt`) against the VGA catalog's spans for the same programs (from the catalog source) |
| `libs.py` | `391e83a9e24e6101` | The version text of the SDK libraries a program was linked with (pd, syInt, syMalloc, sd, KAMUI, Ninja), with its address |
| `refs.py` | `0b7e95dfd04f7dc8` | Who names an address (used while reading; not in `rerun.sh`) |
| `rerun.sh` | `94b73d52cb3056d9` | Reruns the outputs |

## Outputs

| File | SHA-256 (first 16) | Content |
|---|---|---|
| `outputs/layout.txt` | `0fc21934d153244e` | `layout.py` on all four |
| `outputs/rows.txt` | `3abda1792992ec0a` | `rows4.py` on all four |
| `outputs/heap-users.txt` | `5a20da83e5441b12` | `heapusers.py` on all four |
| `outputs/above-end.txt` | `d7c4368f7fb850e2` | `above.py` on all four |
| `outputs/facts.txt` | `e4cac3c49eb71285` | `facts.py` on all four, with Plasma Sword E's start checks |
| `outputs/sound.txt` | `344463badfda0dac` | `sound.py` on all four |
| `outputs/start-calls.txt` | `2e028509f4234725` | `calls.py`: Star Gladiator 2 (trial)'s set-up and start-up; Plasma Sword E's main, 50/60 Hz screen, shut-down, main set-up and start-up |
| `outputs/controller-finish.txt` | `99cec8ad9c6fd85a` | `finish.py` on Plasma Sword (E) |
| `outputs/libraries.txt` | `c6df06a3688b3d79` | `libs.py` on all four and on Wetrix+ (US) |
| `outputs/vga-overlap.txt` | `d2774b88aafc845f` | `vga_overlap.py`: no memory-fit halfword meets a VGA span |
| `outputs/file-load-calls.txt` | `bdbce0d4c1028da1` | `calls.py`: Star Gladiator 2 trial's function around its first computed-size heap request |

A rerun of `rerun.sh` gives the same eleven files byte for byte.

Reading `rows.txt`: in Plasma Sword (E), the 50/60 Hz screen and its
selection screen (`8C8B3F60` to `8C8B4500`) call the vertex-buffer set-up
five more times. The script labels registers by position, so those lines
show `0xfff85ee0` as the opaque size. That value is negative, and the
set-up replaces a negative opaque size with 100 (`8C8C9CB0` to
`8C8C9CCA`). So the four calls with constant sizes each request
4 × (100 + 10,000) + 0x160 = 40,752 bytes. The call at `8c8b43f0` passes
R9 as the translucent size; the line shows the last constant the script
saw. None of this changes the layout figures, which use the main set-up's
call.

## Limits

- Host only. No console run, no build, no reader stage run.
- K-UI's launch check was not run here. The host results it would give
  (POOL_OVERLAP for all four when held whole) are the early SDK leftovers
  run's ([its evidence](../cdda-early-sdk-leftovers/README.md),
  `base-426.jsonl`). The console's large-program refusal is a record
  ([background-launch-checks.md](../../background-launch-checks.md)).
- Everything about the programs is a static reading. No program was run
  in a model or an emulator. In particular, the game's real use of its
  pool beside the vertex buffer, and its use of the translucent list per
  frame, were not measured.
- Plasma Sword (E)'s and Star Gladiator 2's other functions (soft reset,
  saves, menus) were not read beyond what the study names. In particular,
  whether Plasma Sword (E)'s pad server runs between its Maple finish and
  the end of its shut-down was not read.
- The programs' stack depth was not read (Viva's failure was its stack:
  [cdda-viva-stack-diagnosis.md](../../cdda-viva-stack-diagnosis.md)).
