# Sharing game media on the SD card

Build `6ff6c3cfcae9` follows the [first re-rip test](game-media-reuse.md).
That version could avoid a network request by copying the manual and
preview on the card. Matching game folders can now use the same files.

## Check a duplicate folder

1. With power off, back up and replace the two GUI files together. Cold
   boot from CD and check the build ID. Leave all media in place.
2. If folders changed, select **Games → START → Refresh library**.
3. Select **Scan from internet → All of /Games → Missing only**. Enable
   artwork, manuals and previews. No additional rip is needed.
4. **Reusing** connects a game to available media. **Comparing** reads
   local files. **Requesting** is a network request. **Reclaimed** shows
   the net file allocation recovered from successful removals, in KiB.
   The result accounts for new reference files and the card's cluster
   size. Separate changes to the directory or scan report can affect free space.
5. Open the manual and watch the preview from both folders. Repeat the
   scan. A working reference should be an existing hit on the second run.

## Eligibility and safety

Sharing across paths requires a recognized single-disc release. The scanner
uses matching title, product, version and region from disc metadata and a
prior download record or a matching asset installed in the same run. A
numbered folder is fine. A similar title or GDI filename alone is insufficient.
US and European releases keep separate associations even when their files
are byte-identical. Provider-specific regional fallbacks and multi-disc
selection are unchanged. A missing record can still require a download.

A bounded list of repeated file sizes lets most unrelated assets skip the
comparison. A regular scan checks eligible copies at the game paths it visits.
It does not sweep absent paths or delete unrecognized files. It compares
the whole file before removing a redundant copy. The source is kept.
A reference is written, synced, closed, published and read back before
removal. A protected file, an interrupted comparison or a file still
needed by another reference stays in place. A later scan can finish an
interrupted cleanup. No game image or save is part of the cleanup.

The small `KMS1` files under `KUI/media` have extensions `.kml` (manual),
`.kfl` (PDF), `.kpl` (preview) and `.kul` (preview upgrade). Each holds
88 bytes and occupies a filesystem allocation unit. It binds the owner's
media key to one physical target, with size, modification timestamp and a
record CRC. No arbitrary paths or chained references are accepted.
Locally supplied files take priority. A shared upgrade can play alongside
an older silent preview without deleting it. Artwork retains its existing
reference format.

Keep the media directory together when backing up the card and preserve
file timestamps. Older builds cannot follow the new references. To revert
to the exact old layout, back up `KUI/media` before the first scan and
restore it with the previous GUI pair if necessary.

## Checks on the host

The synthetic Frogger 2 case used two simultaneous folders, a 16-page
manual and a 100-frame preview. The reported savings matched the observed
free-space gain on both images.

| Filesystem | Bytes recovered |
| --- | ---: |
| FAT32 | 4,174,848 |
| exFAT | 4,169,728 |

Tests covered an unchanged second scan, cancellation, a refused unlink
and retry, missing targets, damaged and misdirected references, cold
hover playback, a one-byte custom change, a shared upgrade and regional
separation. The original files retained their SHA-256 digests.

The SH-4 link checks, SCI2 scan, FTP, browser, capture, Advanced CRC,
native storage, VMU and import tests passed. The distribution passed
1,556 admission checks. Both GUI aliases matched. Host boot tests passed
eight full loads and two double-corruption refusals. The new sharing
behavior still needs a Dreamcast run.

- Manual copy ZIP `KUI-SCI2-Shared-Media-17DEC2026-2050CST-6ff6c3cfcae9.zip`
- SHA-256 `8aa7c12225d3295307f56e31f715037333dbc069fe2819b294a37cab2f707c73`
- GUI source `6ff6c3cfcae919a4cc264e7c8ae2d9e32b1fe0a6`
- Payload CRC32 `a1ae75f8`
