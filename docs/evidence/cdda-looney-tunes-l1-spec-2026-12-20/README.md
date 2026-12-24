<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: the spec for Looney Tunes fix L1, read on the host

For [cdda-looney-tunes-l1-spec.md](../../cdda-looney-tunes-l1-spec.md),
20 December 2026 (CST). Host reads and a host model only. Nothing was
built for delivery, and nothing here ran on a console.

No game data is stored here. The scripts read the owner's files in place
and print addresses, values, counts, hashes and short disassembly from
the diagnosis's decoder
([`../cdda-all-tests-diagnosis-2026-12-19/sh4lite.py`](../cdda-all-tests-diagnosis-2026-12-19/sh4lite.py)).
The model edits only its own copy of the program in memory. It never
writes or copies the owner's file.

## Inputs

| Input | Identity | Read by |
|---|---|---|
| Looney Tunes Space Race (EU) `SPACERACE.BIN` | 2,217,196 bytes, CRC-32 `BDDED551`, SHA-256 `9183b340df1c1426fc6f3fcd98e15ed5623cb228b4f846f95b8b34cdb8b95c10` | `l1_reads.py`, `model_l1.sh`, `extent.c` |
| Its launcher `1ST_READ.BIN` | 108,344 bytes, CRC-32 `645925A3`, SHA-256 `b1948018c9df00e05816278f49a34480bb38e54c0da85354bf094bbe8090fbc7` | `l1_reads.py` |
| Its `IP.BIN` | 32,768 bytes, CRC-32 `E52F29A4` | `l1_reads.py`, `model_l1.sh` |
| The corpus bundle (20 November) and `../cd-audio-corpus-2026-11-20/games.json` | 426 boot files, each checked against `games.json` | `keys.py` |
| The evidence model | kit D's `emu.c`, SHA-256 `8d18426024ec7d60…bb63` (the same four patchers over `../cdda-f1-study-2026-12-11/emu.c`) | `model_l1.sh` |

## Files

| File | SHA-256 (first 16) | What it does |
|---|---|---|
| `l1_reads.py` | `13d561b4c43eed2b` | The keys; the before-bytes; every load of the literal; who names the request's inputs and the SDK allocator; what the game's own heap does with its size; the BSS clear; the distance from the edit to each address K-UI's record names; the arithmetic in allocator units |
| `make_emu_l1.py` | `f5a070265b4ac799` | Adds `EMU_POKE` (halfwords written into the model's own copy after the load) to kit D's model |
| `model_l1.sh` | `96bdc95e64cef6dd` | Builds the model and runs the start-up five ways: no reader; the lease; the lease and L1; the lease and L1′; the lease and L1's low halfword only (a mutation) |
| `model_summary.py` | `04101ff9e151bda4` | One run's lease calls, breaks, pool calls and end, as lines |
| `extent.c` | `717e24f6ce5b4129` | The stage's executable extent for the program (`kui_vmu_native_program_extent`) |
| `keys.py` | `c9741f2fb169e96e` | Which corpus programs the change's keys select |
| `rerun.sh` | `f58f99ab349d8f9b` | Reruns all of them into a new folder and compares with `outputs/` |

| Output | SHA-256 (first 16) | Content |
|---|---|---|
| `outputs/l1-reads.txt` | `132bba740f9ca23e` | `l1_reads.py` |
| `outputs/model.txt` | `c45ecf50960eb325` | The five model runs |
| `outputs/extent.txt` | `de9e56767c835ceb` | The extent: 2,217,196 bytes, the whole file |
| `outputs/keys.txt` | `bca7b88f0ce02144` | The corpus counts |
| `outputs/catalogs.txt` | `423fcaa148db7636` | The VGA, TV60, low-keep, port-split and memory-fit catalogs name the program 0 times (at the spec's base; commit 1 of the build adds the memory-fit row) |

## Results [count, model]

- **The edit.** File offsets 0x68954 and 0x68956 hold `8800` and `FFFF`.
  The literal at `8C078954` is `FFFF8800`. It is loaded once
  (`8C0788E6`); no other word equals it. L1 makes it `FFFB17C0`: the
  request falls by 290,880 bytes.
- **Who else reads the inputs.** The request routine is named once (the
  start-up). The SDK allocate stub `8C09F1D0` is named once (the
  request). The heap size word is named once (its set-up). The second
  allocate stub `8C09F1DA` is named once, at `8C0A079C`.
- **The game's own heap.** Its set-up stores base and size and writes an
  end marker at base + size − 8. The self-test reads no size. The
  largest-free query has one user outside the heap module, which asks for
  0x25800 or 0x12C00 bytes only if that much is free.
- **Units.** The lease (0x47000) takes 9,089 units (290,848 bytes with its
  header), not 9,090. Today the request is 8,130 units (260,160 bytes)
  short. With L1 the free block beside the lease is 960 units (30,720
  bytes); with no reader it is 959 units (30,688 bytes).
- **The model.**
  - No reader: the request returns `8C246980`. The display set-up and
    main's Maple set-up are reached.
  - The lease, the program as it is: the lease sits at `8C23F1A0`, the
    request returns 0, and the run stays in the game's heap code
    (`8C0CD184` after 100,000,000 steps). The display set-up is never
    reached.
  - The lease and L1: the request returns `8C28D9C0` with 0xD72640
    bytes, ending at `8D000000`. The display set-up and main's Maple
    set-up are reached. No other pool call is made in the run.
  - The lease and L1′: the request returns `8C296980`; the same
    progress.
  - The lease and L1's low halfword only: the request returns 0. Both
    halfwords are needed.
- **The extent.** The stage keeps all 2,217,196 bytes, so the row's size
  key holds at the handoff.
- **The record.** The nearest address K-UI's record names is D13's call
  at `8C078BE0`, 648 bytes past the literal's end. The Maple submit
  window was not decoded here.
- **Keys.** The memory-fit row's size, CRC-32 and SHA-256 match 0 of the
  426 corpus boot files (`SPACERACE.BIN` is the disc's second program).
  The trial row's disc key (`T15108D`, `V1.001`, `E`) matches 1:
  corpus 677, whose boot file is the 108,344-byte launcher.

## Rerun

From the repository root:

    LT=<folder with IP.BIN, 1ST_READ.BIN, SPACERACE.BIN> B2_CORPUS=<corpus bundle> \
      bash docs/evidence/cdda-looney-tunes-l1-spec-2026-12-20/rerun.sh <new folder>

It prints "same" for each of the five outputs. About 40 seconds.

## Limits

- The model has no interrupts, no drive and no sound chip. Hardware
  reads are marked. It shows the start-up's pool calls, not play.
- In the model, area 0 is not the console's boot ROM. Where today's
  program spins is the model's answer only.
- The Maple submit window's address was not decoded.
- Nothing measured the game's own heap peak in play.
