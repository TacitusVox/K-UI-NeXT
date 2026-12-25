# Centipede under kit I: evidence

For [docs/cdda-kit-i-centipede-diagnosis.md](../../cdda-kit-i-centipede-diagnosis.md).
Host reading only, 19 December 2026. Nothing was built and no console
run was asked for.

## Files

| File | What it does |
|---|---|
| `page_frames.py` | Reads kit I's linked low resident with `sh-elf-objdump`. Checks the stack arithmetic that gives the page's SP, and decodes the page's stale rows. Reads no game data. |
| `check_program.py` | Reads the original Centipede and Disney programs in place (`python3 -I`). Checks the bank load, the audio heap, the file read, the read builder and Disney's main-RAM path. Prints addresses, values, sizes and hashes only. |
| `refs.py` | A helper used during the study. It lists PC-relative `mov.l` loads of a literal, and `bsr`s to an address, in a `1ST_READ.BIN`. |
| `outputs/page_frames.txt` | `page_frames.py`'s output. All checks pass. |
| `outputs/check_program.txt` | `check_program.py`'s output. All checks pass. |

## How they were run

    PATH=<repo>/.deps/sh-elf/bin:$PATH python3 -I page_frames.py <kit I tree>/build/morning-I/resident-sci.elf
    python3 -I check_program.py <private corpus>

The kit I tree is a worktree at `3a739b73`. Its `build/morning-I` is the
kit's recipe, and it rebuilds the delivered reader byte for byte (reader
SHA-256 `02421a43…0d72ffde`, payload CRC32 `85293AD3`). The ELF's SHA-256
is in the first line of `page_frames.txt`.

## Inputs

| Input | Bytes | CRC-32 | SHA-256 |
|---|---:|---|---|
| Centipede US `1ST_READ.BIN` (T40602N V1.004) | 3,332,420 | `711A898A` | `02c3a4d11ab7814e42bdb0d9de086b4a330bc0f1e73f3ab41b52b01ebbafad2e` |
| Centipede US `AUDIO64.DRV` | 20,824 | `797914BE` | `91979d045fb7e164ee4a993e143b54d8a70522c41a315fa468717a255d5a53f5` |
| Disney US `1ST_READ.BIN` (T36804N V1.001) | 2,510,340 | `F3C7105E` | `ed5bc9d0a2a1914a77cb90a989642ce383808f8639362fc29d63a2a24073e6db` |
| Disney EU `1ST_READ.BIN` (T36809D 50 V1.000) | 2,510,468 | `35B5983A` | `90fa5cecff6830a23ffa87612696b82a382fb62c5ebb66dc9f59cd2ed1ac8d2c` |
| Disney US and EU `AUDIO64.DRV` | 20,824 | `E6E90572` | `af8f90440edceacf33a90d094c9b570d8d40c2774a5f6067953277859a6ba413` |
| Kit I `resident-sci.elf` | | | in `outputs/page_frames.txt` |
| The console page | | | `../cdda-cl-batch1-port/console-2026-12-19/README.md` (page 1 only) |

- `CBANK.KAT`'s size and place (1,721,956 bytes at LBA 383,495) come
  from the corpus's `startup-info.json` listing. The disc data itself
  was not read.
- These are original-backed reads of the supplied programs. They are
  not Dreamcast runs. No game bytes are stored here.
- Only Disney US's loader was traced. Disney EU is the same code at
  other addresses [inference]. Its driver is the same file [count].
