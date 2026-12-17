# VMU backup browsing and Re-Volt manuals

GUI test build `90c57584be05` follows [7367bbae3adc](gui-restore-media.md).
The console photos and scan report describe the earlier build. The new
build has passed host checks and SH-4 compilation. Hardware testing is pending.

## Finding a save

Open **VMU tools → Backups & restore**. Individual files are sorted by
display name across all pages, then by newest SD time. Unknown times
come last for the same title. The exact path breaks ties. Each copy
keeps its own numbered folder and original filename.

| Example SD entry | Display name |
| --- | --- |
| `004_ZOMBIE_U_001.vms` | Zombie Revenge |
| `005_S_ARCADIA001.vms` | Skies of Arcadia |
| `007_ICONDATA_VMS.vms` | VMU icon |
| `saves.vmd` | VMU save collection |

The sequence number is a position in a backup folder. Known save names
and their SD-safe spellings can supply a display label. Unknown saves
retain a description or filename. The icon file stores a graphic for the
VMU. See the [Visual Memory specification](https://dreamcast.wiki/wiki/images/a/ab/VMU.pdf#page=30).
VMU images are grouped at the end. **A** opens a collection for browsing.

K-UI reads metadata when opening the list. Page turns reuse the sorted
entries. Refresh with **X** to read the card again. The index holds no
save payloads and grants no permission to restore. Opening a file checks
its source again. Verify the target, folder and time, then press **B**
to leave without writing. A display hint cannot bypass unsupported flags,
integrity checks or the existing confirmation step.

## Repeating the media scan

The earlier report listed three manual issues. Both European `T8107D  50`
and Japanese `T-8101M` lacked a source. US `T-8109N` timed out during a
transfer and the report was incomplete. No artwork or preview failure
appears in that report. A stopped scan cannot establish coverage beyond
the last game reached.

In **Games → START → Scan from internet**, choose **Selected game**,
**Manuals On** and **Missing only**. Check each retail edition. All three
now have a source for a 12-page US English book. The two regional
fallbacks are identified on download. The demo stays separate. The
viewer reads KDM pages. An original PDF saved as a fallback is for a
computer. Existing files stay in place, including older installed books.

After a temporary server or connection failure K-UI can retry one page
per book. A stalled partial page is removed from the temporary file before
retrying. Earlier pages remain in place. A failed seek, truncation or card
write stops the operation. Cancellation and provider rate limits take
priority. With a listed PDF, exhausted page requests may use that original.
Unresolved connection failures enter the existing library scan policy,
which stops after three consecutive failures. **Selected game** can report
one failed connection immediately. The report now identifies the page
when a page request fails. Keep a copy of `/KUI/media/last-scan.txt`
before starting another scan.

## Evidence and limits

- A 63-entry FAT32 and exFAT test included twelve Toy Commander copies,
  tied and missing times and three images. Paging needed zero additional
  card reads. A separate run forced all 130 row and table allocation
  failures across the two filesystems. Existing save checks remained active.
- The resolver found 384 covers, 297 previews and 152 manuals across 426
  disc records. These are catalogue matches. Public endpoints can change.
  The three regional Re-Volt covers and shared preview decoded on the host.
  All twelve US page images passed the KDM reader in a 777,579-byte book.
  The original 2,166,730-byte PDF was reachable.
- A check of 388 BookReader manifests verified 8,609 accessible leaves and
  corrected 284 additional books. Some out-of-range page requests returned
  the cover again with an HTTP success code. See the
  [source audit](internet-manuals-previews.md).
- A loopback HTTPS test simulated an idle timeout after receiving bytes.
  Both card fixtures exercised an interrupted second JPEG, successful
  truncation and retry, then reopened the finished manual. Tests also
  covered cancellation, a failed truncation, rate limiting and PDF fallback.

| One fully populated game, Missing only | Read requests before → after | Sectors before → after | Network opens |
| --- | --- | --- | --- |
| FAT32, 512-byte clusters | 336 → 288 | 336 → 288 | 0 |
| exFAT, 4096-byte clusters | 227 → 123 | 301 → 257 | 0 |

Both **Selected game** and **All of /Games** gave these counts on the
same one-game fixture. Directory lookups reuse cached sectors. The
compact cover verifier still checks pixel integrity and can read larger
blocks with a small-buffer fallback. Owner artwork and explicit update
checks retain priority. Read counts do not predict elapsed console time.

The SH-4 runtime passed packaging and distribution checks. Eight
simulated boot paths read the expected payload with the SCI marker on
FAT32 and exFAT. SCI2 and capture objects matched the prior build.
Game library and retail launch objects differed only by the build label
after excluding debug information. The test ZIP replaces only the GUI
aliases. Keep both original files together for rollback.
