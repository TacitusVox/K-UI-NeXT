# K-UI boot discs

## Bootloader V4 in new SD packages

The packager builds `boot-cd/kui-bootloader-v4.cdi` from the V3 reference
image below and [the pinned Card tools file](../distribution/tools.kui)
for `f846ecf18e03`. The SD ZIP includes that file at `KUI/tools.kui`.
See [V4 build and checksums](../../docs/sci2-boot-candidates.md) for
reproduction from source. Existing V3 discs can boot the same installation.

## Bootloader V3 reference image

`v3-0e4ab5a.cdi.gz` is the redundant bootstrap CDI from the console-tested
`K-UI-Bootloader-v3-17NOV2026-1240-CST-0e4ab5a.zip`. The SHA-256 of that
original ZIP is `d33b75e7193c3075b27d7af59e4ab4fb09fa28b599b3a81a9311349f61888797`.
The decompressed CDI is 156,085,481 bytes, SHA-256
`9cc3b808fef4a2bdc7f8c446d3a21ab34ce9ed127a12014ef25b89eddb5a1b0a`.
The build and hardware check are recorded in [the boot-disc notes](../../docs/boot-disc-v3.md).
