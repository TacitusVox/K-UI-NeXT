# SCI2 Card tools and Bootloader V4

On 17 December 2026 the owner confirmed that Card tools 5A and 5B worked on the Dreamcast, then burned the V4 CD-R (build `f846ecf18e03`) and confirmed it worked. The earlier V3-style 5C image is a separate build. V3 discs remain usable with the same SD installation. V4 requires no card migration or change to the game readers.

## Which files to use

New full SD ZIPs pair `boot-cd/kui-bootloader-v4.cdi` with
`KUI/tools.kui` from build `f846ecf18e03`. Earlier archives keep their
original contents.

- **Keep V3** to boot the updated GUI from the same card. To try the V4
  utility alone, back up and replace only `KUI/tools.kui` with power off.
  Press **B** during the V3 countdown, choose **Card tools**, then press
  **B** at the next countdown. V3 loads the file using its own driver.
  The **SCI2 / Card tools** screen identifies the new utility.
- **Burn V4** as a disc image to use SCI2 for the initial SCI microSD read.
  No SD changes are required for the disc itself. Keep V3 for rollback.
- **Update K-UI** using the [SD or bank instructions](boot-recovery.md#updating-without-replacing-the-recovery-copy).
  Installing a KUP leaves the CD and the physical Card tools file unchanged.

## V4 boot disc

Each start selects one of three embedded backdrops using the cached clock and elapsed time. The countdown and boot menu share that choice. Repeats are possible. Selection writes nothing to the card or VMU. If Afterglow or Night Shift cannot be decoded, the loader tries Last Train. The K-UI runtime retains its separate splash.

| Last Train | Afterglow | Night Shift |
| --- | --- | --- |
| ![Last Train](../resources/branding/boot-v4/LastTrain.png) | ![Afterglow](../resources/branding/boot-v4/Afterglow.png) | ![Night Shift](../resources/branding/boot-v4/NightShift.png) |

The disc retains the V3 first-stage code, three independently checked copies and two 64 MiB spacers. Each copy contains the complete 1,043,096-byte V4 program, including all three images. A normal start reads one copy and decompresses one image. The [V3 reference image](../resources/boot-disc/README.md) supplies the disc layout.

To build V4 from a clean checkout with KOS and FatFs installed, run these commands once per output directory.

```sh
source .deps/kos/environ.sh
make -j4 -f config/sci2-bootstrap.mk boot-v4-cdi
```

The outputs are `build/boot5/V4-<build-id>.cdi` and `build/boot5/v4/tools.kui`.

The [V4 source](https://github.com/TacitusVox/K-UI-NeXT/commit/5f5ffd934995b4656622c4646ca031b40712c63a) has Git tree `4ed8584c00a2713065f7e79d35de8db112abb871`, identical to the hardware build. For exact reproduction use that source revision with the original toolchain and append `BUILD_ID=f846ecf18e03` to the make command. New builds normally use their own commit ID.

| V4 output | Bytes | SHA-256 |
| --- | ---: | --- |
| V4 CDI | 158,152,841 | `dc4d5bacb121c173db6cdf41045831bc98fb57572cbd86190ab1a91538c1277a` |
| V4 Card tools | 1,043,160 | `2d028f7a49805d8790c531024e14aa4fe47b885b850ab1ac1fc95607a16bc67e` |

Host tests exercised all three images, repeated countdown initialization, dimming, fallback, load checks on FAT32 and exFAT, and recovery from damage distributed across the three copies. The 5A and 5B packages reproduced byte for byte with their original build ID. Artwork distribution and damage recovery were tested on the host. No timing comparison with V3 was recorded.

### Load time on the console, 24 December 2026

The owner ran **Diagnostics > Measure load time** once on the burned V4 disc (`f846ecf18e03`) and sent photos of its log. The card held K-UI `90dc5a7618f5`: 4,038,988 bytes on exFAT with 128 KiB clusters. The source was Auto.

| Phase | Time, console-run |
| --- | ---: |
| SCIF check, no card there | 25 ms |
| SCI2 card start | 304 ms |
| Read and check `runtime.kui` | 3,266 ms (1,207.4 KiB/s) |
| Reading, inside that | 2,852 ms (1,385 KiB/s, 263 calls, 7,903 blocks, longest call 24 ms) |
| Drawing, inside that | 154 ms (4 redraws) |

There was no DMA retry and no stream restart (616 bursts, 139 PIO, 139 tails, 614 arms, 7,741 stream blocks, 162 bounded).

An automatic start therefore takes about 6.6 s from the first countdown frame to the hand-over: the 3.0 s countdown (from the code), then about 3.6 s for the card. **A** during the countdown starts the load at once and skips the rest of the countdown (from the code). At this rate 100 KB of K-UI costs about 0.08 s. The page does not measure the time from power on to the boot screen, the hand-over, or K-UI's own start.

## Original SCI2 test series

[Build 42063e7e220c](https://github.com/TacitusVox/K-UI-NeXT/commit/42063e7e220c9201bc562f7f9cffa44957c1f833) covered 5A through 5D. The following procedures and inventory describe that earlier series.

### Original console procedure

Use the existing graphical CD for 5A and 5B. Save any previous `KUI/tools.kui` first. With the console off, copy only that file from one test package at a time. Keep `boot.kui`, `runtime.kui`, `recovery.kui`, the update banks and every other SD file intact. No VMU, game launch, updater operation or save deletion is required.

1. **5A, read-only Card tools.** Cold boot and press B during the countdown. Choose Card tools, then press B during its countdown. Expect **SCI2 / Read only** and build `42063e7e220c`. Select SCI2 microSD with Left/Right. Diagnostics offers Check optical drive and Measure load time. Measure twice, cancel another measurement with B, and confirm the next one succeeds. Record the reported load time and KiB/s. Try Start K-UI and, if already installed, Recovery on another cold boot. The read-only policy ends when another program takes over.
2. **5B, confirmed writes.** Use a spare single-volume FAT32 or exFAT card. Repeat the Card tools steps and expect **SCI2 / Card tools**. Auto must refuse write actions. Choose SCI2 microSD, open Storage write test, and cancel at confirmation. Run again and check for STORAGE PASS without a subsequent fault. Save log to card and look for the verified report path. Run benchmark to completion, then stop another run. Only the completed run should start an automatic log save. Return to Measure load time and Start K-UI. Diagnostic data can remain in `KUI/probes/pNNNN/`, including `storage.bin`, `storage.json` and `diagnostics.txt`.
3. **5C, disc.** Test after the two Card tools builds pass. Keep the working V3 CD. Extract the CDI and burn the image to a fresh CD-R. Cold boot without a card and check for **SCI2 / CD recovery** and the build number. Power off before inserting a card. Test normal countdown, manual Start K-UI, Measure load time, Card tools and available recovery. The V3 badge is retained.
4. **5D, build checks.** No console action. The distro scripts check SH-4 callers and the linked GUI on nightly and candidate builds. Both boot builds check their own symbols, caller sets, SD marker, payload and writer policy before packaging.

With the old CD the first read of Card tools still runs on the old CD's driver. A measurement started inside the new utility exercises SCI2. The new disc starts its own SCI2 card path. SCIF and IDE/CF remain separate hardware choices. The serial network adapters use the SCI pins for SPI. Game launch preparation, game readers and in-game VMU backing retain their existing implementations.

If storage halts, photograph the final screen and log before powering off. Keep the card in place until the console is off. To roll back, use the original V3 disc and restore the previous `KUI/tools.kui`, or remove the candidate if there was no previous copy.

### Storage boundaries

- Both programs provide only raw read callbacks for image discovery. The existing whole-card, MBR, GPT, FAT, exFAT and ext4 checks still own image selection. A changed card or uncertain release invalidates a staged image before handoff.
- The read-only executable uses a separate read-only FatFs configuration. Its link excludes the FatFs and disk writers, SCI2 TX, SCIF/ATA writes, save-report, storage-probe and benchmark operations.
- Writable SCI2 diagnostics check card identity, filesystem geometry and two independent reads of 64 volume sectors before promotion. They recheck the live CID on every write, retain the CID and partition extent across sessions, and verify final release. Report success requires a fresh protected open and a byte-for-byte readback.
- The benchmark uses the explicitly confirmed adapter. Transport and CRC sweeps are disabled in this standalone build. Capture completes the GD read before storage I/O. A stopped or failed run cannot trigger an automatic report. Boot rendering and SCI2 transfers share a semaphore.
- The disc builder reconstructs the pinned V3 image byte for byte as a control. It retains the first session, badge, first-stage executable and two 64 MiB spacers. The three copies contain the exact 5B executable without its 64-byte SD header. The copy table, ISO and Joliet records, sector checks and track lengths are regenerated.

### Rebuild and verify

Use a clean checkout of the source revision above with the normal KOS and FatFs prerequisites. Choose a clean output directory for the disc. The builder refuses an existing CDI.

```sh
source .deps/kos/environ.sh
make -f config/sci2-bootstrap.mk boot-check
make -j4 -f config/sci2-bootstrap.mk boot-ro boot-cdi
bash tools/build_distribution_gui.sh --nightly
bash tools/build_distribution_gui.sh --candidate
```

The outputs are `build/boot5/ro/tools.kui`, `build/boot5/rw/tools.kui` and `build/boot5/SCI2-42063e7e220c.cdi`. Building them does not replace any release asset.

### Evidence and limits

- Host tests passed 274 isolated SCI2 boot cases on FAT32 and exFAT, 33 standalone benchmark scenarios, both adapter and menu variants, and report readback tests. Native GUI sessions, VMU storage and import, FTP, rip, standalone Verify, and Advanced CRC regression suites passed.
- The additional final payload matrix ran 86 scenarios twice. There were 112 exact payload matches after the SCI marker patch and 60 expected refusals. Every card hash stayed unchanged. The split-card checks prohibited access to the damaged ext4 data partition. A further 45 recovery and 15 ext4 scenarios passed. The local fixtures used FatFs and vendored lwext4 with synthetic metadata checksums because e2fsprogs was unavailable.
- The legacy mkdcdisc-dependent test was skipped. The independent V3 rebuild and CDI readback passed, including Mode 2 sector EDC/ECC, the original C stage-one loader, recovery from distributed damage, and refusal of unrecoverable damage. The owner subsequently confirmed the two Card tools builds and the separate V4 disc on Dreamcast.
- Both GUI modes passed the route checks. Seven temporary forbidden callers were rejected. The candidate GUI passed 1,556 standard manifest checks. Its 4,003,124 payload bytes matched the delivered `6ff6c3cfcae9` GUI after accounting for three contiguous and two split build ID constants.
- Freestanding reader input SHA-256 is unchanged at `e3d7cf57769b1e0c4da15976ea06eaa81cded40a1d1c01feb1ea584da958f273`.

### Delivery inventory

Each ZIP contains the one listed installable file, a README and its checksum list. 5D ships in source.

#### KUI-SCI2-5A-ReadOnly-17DEC2026-2139CST-42063e7e220c.zip

The ZIP SHA-256 is `0d5cd26878a93da21d4e018fed6702f64917ed78fe1d375eb8a449b70dfef7f0`.

The extracted `KUI/tools.kui` is 281,500 bytes with SHA-256 `7789daad2c7d759faf362afd93361db28c141b4cd5e40eb0281f9ab4b328d857`.

#### KUI-SCI2-5B-WriteTest-17DEC2026-2139CST-42063e7e220c.zip

The ZIP SHA-256 is `2c2b5a818a16d628fef7c53af3a528e813234e9b8009ec6c1aefcb041aca409e`.

The extracted `KUI/tools.kui` is 424,184 bytes with SHA-256 `19f2893fb2c226ede7a051faae2f5c5ce5ff8eceb4603ad15061bb305e98bdcc`.

#### KUI-SCI2-5C-BootDisc-17DEC2026-2139CST-42063e7e220c.zip

The ZIP SHA-256 is `86b10b0793ca21660cbc6778deac4e9758ab9d4aa002bcf17aa7df2d3e347e3e`.

The extracted `KUI-SCI2-5C-17DEC2026-2139CST-42063e7e220c.cdi` is 156,036,425 bytes with SHA-256 `bf85c537d938322a391900268b1e94aca3b31b8de4c6d444361c1bb6c9a1a0f0`.
