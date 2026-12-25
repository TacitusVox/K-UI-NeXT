# Kit D diagnosis: evidence

For [docs/cdda-kit-d-diagnosis.md](../../cdda-kit-d-diagnosis.md),
19 December 2026. Host reads and a host model only. None of this is a
console result except the decoded report file.

No game bytes are stored here. The scripts read the owner's programs in
place with `python3 -I` and print only digests, addresses, values, sizes
and track numbers. The disassemblies used to read the instructions named
in the record are private and are not stored. Anyone with the program can
make one:

    sh4-linux-gnu-objdump -D -b binary -m sh4 -EL --adjust-vma=0x8c010000 1ST_READ.BIN

## Files

| File | What it is |
|---|---|
| `yamazaki_pool.py`, `yamazaki-pool.txt` | Yamazaki's pool, its four start-up requests, the allocator's call sites, the 4 MiB block's users, and a `TAIL32` count with no lease, a `0x37000` lease and a `0x47000` lease; the lease's inside for kit D and the standard reader; the literals a memory-fit edit would touch, and where each is loaded |
| `rogue_spear_handover.py`, `rogue-spear-handover.txt` | Rogue Spear's launcher: its pool, the lease and kit D's parts in it, the files it loads, and where `RELEASE.BIN` is staged and copied |
| `slots.py`, `slots.txt` | Where each track's pieces sit in the reader's map, from the launch records' track and piece counts; the listed files by track |
| `model.sh`, `model_summary.py`, `model-yamazaki.txt`, `model-rogue-spear.txt` | The host model: the repository's evidence emulator, patched as kit D's own host checks patch it, run from each program's start with and without the lease |
| `console_report.py`, `console-report.txt` | The owner's report file decoded: kit D's slots 000 and 001 whole, and one line of counts for every slot |
| `kit-d-build-config.txt` | Kit D's build configuration, from a scratch rebuild that matched the delivered reader byte for byte |

## How they were run

From the repository root. `C` is the unpacked 20 November bundle (with
`games/`); `W` is a private scratch directory. Neither is committed.

    Y=$C/games/473-HDR-0050-YAMAZAKI; R=$C/games/1326-T45002D-05-ROGUE-SPEAR
    H=docs/evidence/cdda-kit-d-diagnosis
    python3 -I $H/yamazaki_pool.py $Y/1ST_READ.BIN > $H/yamazaki-pool.txt
    python3 -I $H/rogue_spear_handover.py $R/1ST_READ.BIN $R/startup-info.json $R/disc.gdi > $H/rogue-spear-handover.txt
    { echo "== Yamazaki (launch record: TRACKS 99, EXTENTS 107; the report's last play: track 52)"
      python3 -I $H/slots.py $Y/disc.gdi 107 --files $Y/startup-info.json 1 3 52 61 99
      echo
      echo "== Rogue Spear (launch record: TRACKS 98, EXTENTS 114)"
      python3 -I $H/slots.py $R/disc.gdi 114 --files $R/startup-info.json 1 3 98; } > $H/slots.txt
    bash $H/model.sh $C $W
    python3 -I $H/console_report.py docs/evidence/cdda-cl-batch1-port/console-2026-12-19/STREAM.TXT > $H/console-report.txt

`model.sh` builds the emulator from the evidence patch chain and checks
its SHA-256 (`8d18426024ec7d60a2fe383b222a93d3bc4d86a1c5153febd2c7c433e6f3bb63`)
before it runs. Each Yamazaki run takes about 98 million steps.

`kit-d-build-config.txt` holds the `readonly-config` and
`toy-suite-config` files of a scratch rebuild of `1926a68fb9b8`. The
rebuild was made only to read them. It is not a new reader.

## Inputs

The owner's files, read in place (20 November bundle):

| File | Bytes | SHA-256 |
|---|---:|---|
| `473-HDR-0050-YAMAZAKI/1ST_READ.BIN` (CRC32 `D6A1CBD6`) | 911,140 | `54361edb729359e9d9440fc14dccd87514f5556b666d13b99a45f2e756b7943c` |
| `473-HDR-0050-YAMAZAKI/IP.BIN` | 32,768 | `6b92d0b2b385e7718e6a1d5556de4607164fe45871955b4623c386db9346400a` |
| `473-HDR-0050-YAMAZAKI/disc.gdi` | 2,955 | `105d1cb56c5062b167440dd73d83dd9e9afd60c1ae2e50a18d59f4c8c545422d` |
| `473-HDR-0050-YAMAZAKI/startup-info.json` | 37,141 | `3278b5aa57fadb792de58b7bb85908dce0267c02cae1f34691eb069444f223c3` |
| `1326-T45002D-05-ROGUE-SPEAR/1ST_READ.BIN` (CRC32 `6FD4BAEC`) | 169,120 | `0854775733e5b0e5824c382291d8e34c1abf95c6cda482fc2594d1897ee322cc` |
| `1326-T45002D-05-ROGUE-SPEAR/IP.BIN` | 32,768 | `0a5edc0fe68a86d6a5c07869f509cca8ecce7b75c38c881d66525acf920c0ac1` |
| `1326-T45002D-05-ROGUE-SPEAR/disc.gdi` | 2,925 | `9d886d194d670a87553fd48eedc3f1eede335b322f39d4c0766bdc7b528f2e59` |
| `1326-T45002D-05-ROGUE-SPEAR/startup-info.json` | 56,634 | `6731811b7725a590a0d2c7ab98e7f7dc89c15a416239b1993c8c483a0493dc0f` |

Rogue Spear's `RELEASE.BIN` and `GINSU.INI` are not on hand. So nothing
past the launcher was read.

In this repository:

| File | Identity |
|---|---|
| `docs/evidence/cdda-cl-batch1-port/console-2026-12-19/STREAM.TXT` | 154,112 bytes, SHA-256 `3e775893c8e0f9517cbcd9c4d1ba117af3baceb840417d5e127e9298425f797f`, ID `CBC3810984281AA5ABEFC080D52B89EC`, 11 slots. An earlier 10-slot copy (`6ba489b5…905b`) gave the same kit D slots |
| Kit D's reader, `retail-native-cdda-d.kui` | 377,960 bytes, SHA-256 `41932b1edba70d3e3d6fafa00d444b2ba046f054bc49e0064b5333642ad5b12e`, build `1926a68fb9b8`, payload CRC `6729E20C` |
| Kit D's source | commit `1926a68fb9b8` |
| The standard reader's source | commit `78b9fec622e6` |

## What kind of evidence each is

- Original-backed host reads: `yamazaki-pool.txt`,
  `rogue-spear-handover.txt`, `slots.txt`.
- Host model of the original programs: `model-yamazaki.txt`,
  `model-rogue-spear.txt`. The model has no display interrupt; one jump
  steps over Yamazaki's wait for the display counter.
- Console: `console-report.txt`, the owner's report file.
- No Dreamcast run was made for this study.
