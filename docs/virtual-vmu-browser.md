# Virtual VMUs on 17 December 2026

GUI `67db511b7a9d` changes how the Virtual VMUs list is drawn. The owner
confirmed the earlier Games, backup list and Files checks on `d213e874433e`.
On 17 December the owner confirmed that the Virtual VMU menus were much
quicker on the Dreamcast with `67db511b7a9d`. No stopwatch time was
reported. The read counts below come from the host fixture.

## What to try

Back up both physical GUI files with power off. Copy `KUI/boot.kui` and
`KUI/runtime.kui` together. Cold boot from the existing V3 or V4 disc
and check Diagnostics for `67db511b7a9d`. Leave the other files in place.
To undo the change, restore the pair with power off.

Open Virtual VMUs, go forward a page and return. Y should read the page
again. Compare card names, titles, descriptions and free blocks. There
is no need to edit, delete or restore any saves.

## What the browser reads

- Active cards previously required two full 128 KiB image reads per row.
  The preview now checks the directory, FAT, root and referenced save
  description headers on two independent passes. It also compares identity,
  journal and profile metadata. It accounts for committed journal updates
  before selecting headers and again before displaying descriptions.
- Unused image areas and save data outside those headers are skipped during
  preview. An unreadable sector there may first surface when opening Saves.
  Opening Saves, renaming and deleting still use fresh full image checks.
  The preview never supplies card data for these actions. Disc Cards
  continues to use the original listing path.
- Stored snapshots keep their integrity checks. The preview reads in batches,
  inspects the verified image in memory and independently compares the file.
  On the one-sector cluster fixture, the verification step went from 598
  device reads to 290. This is a separate measurement from the active rows.
- Short-lived sector caches serve the metadata walks. No cached sector
  crosses an image verification pass. A separate worker cache retains at
  most six display pages, 44,640 bytes on the host. It retains no images
  or open storage sessions. Entry, Y, leaving the list, other operations,
  cancellation, errors and storage halts invalidate cached rows. Allocation
  failure falls back to reading a page normally.

## Host measurements

The mounted FatFs fixture uses eight active cards, two save descriptions,
a fragmented chain and 128 cover metadata files. Both paths started after
a remount. All displayed fields and card identities matched with no writes.
The counts include file lookup and title discovery. Sectors are 512 bytes.

| Format and cluster | Old read calls | New read calls | Old sectors | New sectors |
| --- | ---: | ---: | ---: | ---: |
| exFAT 128 KiB | 3,268 | 474 | 7,384 | 758 |
| exFAT 4 KiB | 3,937 | 495 | 7,579 | 761 |
| FAT32 512 B | 8,296 | 787 | 8,296 | 787 |

Image data alone fell from 2 MiB to 122 KiB on this page. The count depends
on the saves present. A separate worker test returned all six retained pages
without calling the listing function. These counts do not predict seconds.

The host also passed 804 VMU scenarios, 316 snapshot write and sync fault
boundaries, 1,003 deletion write boundaries, the SCI2 native suite and
88 shell checks. The SH-4 link and 1,556 GUI admission checks passed.
The manual copies passed eight host cold loads and two double-corruption
refusals on FAT32 and exFAT. Temporary candidate distribution validation
covered all 137 managed files. The manual ZIP changes only the GUI pair.
The workflow steps ran locally. The console report covers browsing speed.
It provides no measurement of launch timing or CD music on this GUI.

## Delivery

- `KUI-Virtual-VMUs-17DEC2026-2302CST-67db511b7a9d.zip`
- ZIP SHA-256 `cedc8fe4624adb8420f39a7a19080ad6ae7c1eb52d6138c51bae093a30497104`
- Source in the build archive `67db511b7a9dc958bc221df8ed028db9f549302e`
- Identical tree on main [`375214250dae`](https://github.com/TacitusVox/K-UI-NeXT/commit/375214250daecb44bca72697c736345795c6bde4)
- GUI payload CRC32 `C351A138`
- Unchanged reader inputs `e3d7cf57769b1e0c4da15976ea06eaa81cded40a1d1c01feb1ea584da958f273`
