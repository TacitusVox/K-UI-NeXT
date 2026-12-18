# Boot and recovery on one card

Both [V3](boot-disc-v3.md) and [V4](sci2-boot-candidates.md) load the same
physical K-UI files. Keep a working V3 disc. V4 adds SCI2 during disc
startup on SCI microSD and selects one of three backdrops on each boot.
Either disc can start a GUI that uses SCI2.

Use a single FAT32 or exFAT volume for K-UI. The boot disc can load images
from a supported clean ext4 volume, but the applications still require
FAT32 or exFAT. A retained `recovery.kui` starts a known working runtime.
It cannot repair the filesystem.

## Future card layout

| Volume | Files and purpose |
| --- | --- |
| 128 MiB FAT32 boot partition | `/KUI/runtime.kui` for normal startup; `/KUI/recovery.kui` for the retained working image; optional `/KUI/tools.kui` and `/KUI/boot.kui` |
| Remaining space, ext4 data partition | Games, music, settings, rips and other app data once the runtime supports ext4 |

Both partitions are on the same card/device. Partition names and filesystem
labels are optional conveniences; the loader never relies on them. The future
runtime must bind ordinary app operations to the validated ext4 data partition
and must never redirect failed data writes onto the boot partition. Updating
boot images must be an explicit operation, separate from ordinary app writes.

## Startup controls and file selection

Any button opens the boot menu during the three-second countdown.
V4 labels the SCI adapter **SCI2 microSD**.

| Menu/control | Behavior |
| --- | --- |
| No input for three seconds | CD startup tries `/KUI/boot.kui`, then the runtime and recovery files. Card-loaded startup skips `boot.kui` |
| Start K-UI | Bypass `boot.kui`; try `/KUI/runtime.kui`, then `/KUI/recovery.kui` on that device if the first image is missing, unreadable or rejected |
| Recovery, or X on Home | Try only `/KUI/recovery.kui`; do not substitute the normal image |
| Card tools | Load only `/KUI/tools.kui` from the physical card |
| Diagnostics | Open built-in optical/storage checks and log actions |
| Help | Show loading, recovery and card guidance |
| Up/Down, A | Select a menu item, then open it |
| Left/Right on Home | Choose Auto, SCIF, SCI or IDE/CF for this CD session; the choice is not saved |
| B | Return to the previous page, or stop the current operation; it does not permanently disable later boot attempts |
| Y | Open the log viewer |

In Auto, device search remains SCIF, SCI, then IDE/CF. An explicit source tries
only that source. Every filename attempt on one device (including the optional
CD autoboot override) happens before advancing to another device. Cancellation
or allocation failure stops loading. Every accepted image passes the same
header, length and payload checksum checks and receives the selected transport.

When a FAT boot candidate exists, it is authoritative. The CD mounts only its
validated extent for loading, through a read-only view, and does not inspect or
mount the ext4 data filesystem. Missing/corrupt files on FAT never cause an
automatic switch to files on the Linux data partition. Whole-device exFAT/FAT32
and direct clean ext4 boot remain supported; direct ext4 is used only when no
FAT boot candidate exists.

Checksums detect damaged packages, not bugs in executable code. A package can
pass every check and then hang. Power off and select Recovery, or press X on
Home, to bypass that normal image. Failed or cancelled attempts return to Home
with the CD menu still available. If storage halts, photograph the error,
leave the card inserted and power off. Otherwise choose Start K-UI to retry.

Insert an SD card only while the menu is idle and storage has been released,
then retry. Do not change cards while loading or running diagnostics. The
adapter/socket must support card insertion; changing adapters, wiring, boards
or IDE/CF hardware still requires power off. A retry freshly initializes the
selected source; it does not continuously poll for inserted cards.

Diagnostics offers an optical probe, storage write/read test, save log,
benchmarks and **Measure load time**. The measurement reads/checks normal boot
selection (including recovery fallback) without executing an image or writing;
Y still opens the log. Write/read, save log and benchmarks require A on an
explicit confirmation page because they can write. On V4, choose a
specific adapter on Home before running any of these three actions.
They use the confirmed device even if `bench.cfg` names another one.
In the log viewer, Up/Down scrolls, Left/Right pans long lines, Start
shows the newest lines, and B returns. The [earlier SCIF timings](bootloader-refresh.md#check-the-final-artwork-without-reburning)
apply only to the original card preview.

## Partition policy

The scanner uses 512-byte sectors and limits total capacity to `UINT32_MAX`
sectors. All candidates still require actual filesystem validation.

- Raw whole-device filesystems remain accepted.
- MBR permits at most one FAT candidate (`0x0B`, `0x0C` or `0x07`) and one Linux
  candidate (`0x83`), with non-overlapping, in-bounds extents. Extended, hybrid
  and unknown MBR partition types are rejected.
- GPT recognizes an EFI System or Microsoft Basic Data partition as a FAT
  candidate, and the Linux filesystem GUID as a Linux candidate. At most one
  of each is allowed; ESP plus Basic Data is ambiguous even if their labels
  differ. Unrelated GPT types are ignored for boot selection but their extents
  and GUIDs are still validated.
- GPT requires matching valid primary/backup headers and arrays, their CRCs,
  non-overlapping extents and unique partition GUIDs. Accepted headers are
  revision 1.0 and 92 bytes; entries are 128 bytes, with at most 128 entries.
  A damaged copy is rejected rather than repaired or silently substituted.

## Optional card update for the boot menu

Current SD distributions install identical GUI files at `/KUI/boot.kui`
and `/KUI/runtime.kui`. Keep the pair together. The CD checks the first
file for unattended startup. A missing, damaged or incompatible image can
fall through to the runtime and recovery files on the same device. Press
**B** during the CD countdown and choose **Start K-UI** to bypass the
first file. Use **Card tools** to try a newer boot menu. Keep its file at
`/KUI/tools.kui` to avoid replacing the GUI.

## Updating without replacing the recovery copy

Back up the card. To set up recovery, save a compatible runtime already
tested on your console as `/KUI/recovery.kui`. Keep that file when merging
updates. Check the GUI build ID in **Diagnostics** after each startup.

| Startup | Installation |
| --- | --- |
| Cold boot from CD | Power off and merge the SD ZIP's `KUI` folder into the card root. Replace both GUI files and their matching app files. Safely eject the card before booting. |
| Restart K-UI | Install the matching full KUP in **Settings → Updates** and choose **Restart K-UI** to use its bank. |

A manual SD copy leaves saved banks in place, so Restart can still select
an older build. A bank install leaves the physical cold-boot files and
Card tools unchanged. Use both steps for the same build on both paths.

Renaming or replacing FAT files is not guaranteed atomic across power loss.
Keeping a second file reduces dependence on a bad runtime; it does not make
the FAT filesystem, partition table or card immune to corruption. If either
filesystem or the partition table becomes unreadable, repair or restore the
card on the computer and keep using the CD. Damage to card data alone does not
require reburning the CD.

A saved runtime by itself is not a complete application rollback: external
Games payloads and other app files may need the matching version. A future
dedicated repair image must start independently of those files and the ext4
data volume; all code needed to diagnose and recover that volume must be in
the recovery image or accessible on the boot partition.

## Read-only loading and later recovery software

The [Linux ext4 documentation](https://www.kernel.org/doc/html/latest/admin-guide/ext4.html#options)
explains that a read-only mount can still replay a journal; suppressing replay
also leaves an unclean filesystem inconsistent. K-UI therefore does not treat
"read-only" as permission to load arbitrary dirty ext4 data. Its direct ext4
bootstrap rejects recovery-needed volumes and disables journal operations in
[its configuration](../config/lwext4/generated/ext4_config.h), independently of
the [pinned library's journal implementation](../third_party/lwext4/src/ext4_journal.c).
The separate FAT boot path does not need ext4 recovery to start an image.

The [V4 utility](sci2-boot-candidates.md#which-files-to-use) runs from the
Card tools entry on either disc. The original disc performs the first
read. **Measure load time** inside the utility uses the utility's driver.
Changing the utility leaves the burned CD unchanged.

No ext4 repair or network utility is bundled. Future tools and dedicated recovery payloads must implement
the operations they advertise and satisfy the same executable and transport
handoff requirements as normal images.

The 1.5 version-1 `KUIRUN1` envelope stays unchanged: a 64-byte header and a
validated payload of at most 4 MiB. Future recovery or application improvements
can be supplied as compatible card images. A future small second-stage image
could also retain this envelope while loading a larger program; that is a
possible extension, not a second stage included here. Fixes to the CD itself or
changes outside its supported transport/package contract may still require a
replacement CD.
