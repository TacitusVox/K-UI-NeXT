# Why all 24 Windows CE readers differed

**Host result, 17 December 2026.** Changing only the K-UI version used for
the launch message in an isolated build reproduced all 24 shipped files
byte for byte. Each complete file matched its SHA-256 in
`config/distribution.json`. No reader, version header, release pin or
build recipe needs to change in the installation.

## What happened

[The RC1 commit](https://github.com/TacitusVox/K-UI-NeXT/commit/8cf4bc7cc0704630b81b43b1ff236c5963f1795b)
imported the previously built Windows CE modules and advanced
`include/kui/version.h` from `2.0.0` to `3.0.0-rc.1` on 22 November.
All six source revisions represented in the installed set used the older
header, Git blob `bd1de2124ebd14225b52cc8b9aa58084a36919ec`.
The RC1 header is `5bfd0d5184f16d7a01ba609a5d169b490cff0439`.
The reader's build ID selects its individual module label.
[The launch screen](../../../src/loader/retail_display.c) also compiles
`KUI_VERSION` into the text shown before a game starts. Keeping the
individual build ID leaves that second input dependent on the checkout.

The stage and four resident copies (SCIF, SCI, IDE and asynchronous SCI)
each include this text. With the terminator and alignment, the old string
uses 20 bytes and the RC1 string uses 24. Four copies add 16 bytes in
total. The fifth consumes four existing padding bytes before 32-byte
aligned data. The changed layout moves address constants and changes
lengths and checksums throughout each file.

## Controlled builds

The source tree at [1f4ceca75392](https://github.com/TacitusVox/K-UI-NeXT/commit/1f4ceca75392a26690b1596d0637ed858fe7171f)
used SH-4 GCC 15.2.0. Both builds used clean objects, the existing 24
recipes, shipped module IDs, and the same compiler options. The temporary
historical build changed only the `KUI_VERSION` definition. The ordinary
checkout kept all 962 reader inputs at the recorded fingerprint.

| Launch banner | Complete matches against shipped | Size difference per module |
| --- | ---: | ---: |
| K-UI V3.0.0-rc.1 LAUNCH | 0 of 24 | +16 bytes |
| K-UI V2.0.0 LAUNCH | 24 of 24 | 0 bytes |

For example, the generic reader returned from 85,316 bytes to 85,300,
with CRC32 `6829D405`. Every RC1-label build also matched the corresponding
[build before and after the FTP change](reader-replay.csv). This isolates
the source of that discrepancy. This is a build comparison. It measures
neither Dreamcast launch time nor CD music playback.

- [Full-file comparison](version-replay.csv) includes each original and
  rebuilt SHA-256. The comparison checks the raw bytes without modification.
- [Layout analysis](layout.csv) separately accounts for the strings,
  padding and changed address words. The data after the resident code,
  including CD music bindings and the Armada VMU data, match after the
  16-byte shift.

## Reproduce the comparison

Use this revision of K-UI with the pinned compiler and dependencies.
Run from the root. The two new directories must be outside the checkout.
The scripts write only temporary build products and reports. Leave these
test outputs off the SD card.

```sh
source .deps/kos/environ.sh
d=docs/evidence/sci2-reader-comparison-2026-12-17
out=$(mktemp -d)
python3 -B "$d/version_replay.py" "$out/current" current
python3 -B "$d/version_replay.py" "$out/release" label
cmp "$d/version-replay.csv" "$out/release/result.csv"
python3 -B "$d/audit_ce_layout.py" "$out/current/source" "$out/current" > "$out/layout.csv"
cmp "$d/layout.csv" "$out/layout.csv"
```

Leave normal release verification strict. This historical replay applies
only to the pinned Windows CE set. Native and Smash modules have separate
recipes and acceptance records.
