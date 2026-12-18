# K-UI boot discs

[Bootloader V4](../../docs/sci2-boot-candidates.md) adds SCI2 and three randomized pixel backdrops. Build it with `make -f config/sci2-bootstrap.mk boot-v4-cdi` after sourcing the KOS environment. Existing V3 discs remain supported.

## Bootloader V3 reference image

`v3-0e4ab5a.cdi.gz` is the redundant bootstrap CDI from the console-tested
`K-UI-Bootloader-v3-17NOV2026-1240-CST-0e4ab5a.zip`. The SHA-256 of that
original ZIP is `d33b75e7193c3075b27d7af59e4ab4fb09fa28b599b3a81a9311349f61888797`.
The decompressed CDI is 156,085,481 bytes, SHA-256
`9cc3b808fef4a2bdc7f8c446d3a21ab34ce9ed127a12014ef25b89eddb5a1b0a`.
The build and hardware check are recorded in [the boot-disc notes](../../docs/boot-disc-v3.md).
