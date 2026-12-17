# Games library and internet scan test

Build `2cea433af816` follows `f4f73ae2bdff` on the local
`gui-scan-followup` branch. This is a GUI-only, manual-copy test.
Use the two physical GUI aliases together and keep your existing readers.
The approved reader fingerprint is unchanged.

## What to check

1. Open Games. Two or more copies with the same display title can show
   **(NTSC-J)**, **(NTSC-U)** or **(PAL)**, even on different pages.
   Ambiguous regions can stay unmarked. Your original filenames,
   display choices, disc groups and launch settings stay intact.
2. From a subfolder choose **START → Refresh library**. This replaces
   both previous START scans with a rebuild from `/Games`, including
   index recovery. Expect to return to the same folder and selection
   if they still exist. The separate SD browser can refresh other folders.
3. Choose **START → Scan from internet**. Use **All of /Games**,
   **Missing only**, and enable Box art, Manuals and Previews. Choose
   **Start scan** to pick up new matches. Keep installed media in place.
4. Use **Retry failed downloads** when the last report lists a
   **Connection failure**. A report containing only **Unavailable**
   entries has no work for this action. Retry uses the selected
   connection even if the ordinary media toggles are off. It checks
   the saved path and product against the card before each download.
   If an entry changed, refresh the library and run a normal scan.
   Cancelling the retry keeps the previous report.

## Manual recovery

Working connections can be reused across pages. After a stall, K-UI
can ask Internet Archive for the other server holding the same book.
It checks the server pair, book, folder and page before using the
alternate. This lookup happens at most once per book on a stall.
One extra attempt on the alternate still leaves a retry via the
original public URL. There are at most three additional page requests
per book. A page in progress allows 15 seconds without new data on
earlier attempts and 45 on the final attempt. Connection setup and
server response times are separate. A badly delayed server can still
take longer.

The end of `/KUI/media/last-scan.txt` records up to 24 recent
manual attempts. Each `# HTTP` line gives the product, page, result,
host, connection reuse, retry count, elapsed milliseconds and bytes.
The in-menu report skips these lines when counting findings. The
existing verified checkpoint resumes at the first missing page if
possible. Use **B** and let the scan stop before switching off.

## Media added

| Release | On-console result |
| --- | --- |
| DreamOn Volume 4, Europe | Front cover for the matching demo disc |
| Kanon, Japan | Japanese manual, 12 pages |
| Nasubi no Heya, Japan | Japanese manual, 28 pages |
| Toy Racer, Europe | French manual, 16 pages |
| F1 World Grand Prix II, Europe | French manual, 15 pages |
| F1 Racing Championship, Europe | Portuguese manual, 8 pages |
| Generator Vol. 1, US | Ten-second silent preview of the demo menu |

The five manuals total 79 pages. See [manual and preview sources](internet-manuals-previews.md)
and [cover attribution](internet-covers.md) for editions and provenance.
The console processes the supported files itself. Generator uses a
bounded Ogg download and skips the recording's introduction. Its
4,228,655-byte test prefix produced 100 frames matching a full host
decode, with a peak of 1,784,971 bytes in the codec allocator.
No PC conversion, separate media service or video files are required.

Some games still have no verified manuals or usable footage. For
example, the scan can identify DreamOn without a matching manual
or preview. A retail edition is insufficient evidence for a demo.
The current decoder accepts Theora video and cannot use H.264 clips.

## Verification

- The host tests covered 104 HTTPS cases, including a 40-second pause
  on the last attempt. The alternate servers returned identical images
  for checked pages of MagForce Racing, Dave Mirra Freestyle BMX,
  Re-Volt and Vigilante 8 2nd Offense.
- FAT32 and exFAT tests exercised a mixed report with one failed manual
  and 44 other findings, cold resume of pages 11 through 17, stale
  paths, backup reports and cancellation. Saved library tests passed
  118 image cases. The menu renders use example games.
- A clean SH-4 build passed 1,556 distribution checks, scoped Games
  stack checks and eight simulated boot reads. Of 280 objects, 268
  matched after removing debug data, one differed by its build label
  and 11 changed for this GUI and media work. No reader, VMU or SCI2
  driver changes were needed.
- Host verification and a linked Dreamcast build cannot establish
  performance on a physical console. Hardware confirmation is pending.
