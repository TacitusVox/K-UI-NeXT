# Games library

Games lists folders and image files together, alphabetically by their full
folder or file name. ASCII case is ignored for ordering, with a deterministic
tie break. The same order applies to every page, cached visits and large
folders. Adding files to a card no longer puts them at the end of the list
because of their FAT directory insertion order. Equivalent descriptors and
original/2048-byte pairs retain their existing grouping rules.

The last folder and highlighted row are remembered by name. Opening Games
again restores that location, including the correct page if added games have
shifted the row. Going to a parent highlights the folder just left. Refresh
also keeps the highlighted name when it still exists. A removed selection
falls back to the first row; a removed remembered folder falls back to
`/Games`. This never starts a game automatically.

**X** on Home continues with that row in one press. It lists the remembered
folder with all games shown and opens the row as **A** does: a game goes to
its launch page, a game with two versions asks for one, a disc set lists its
discs and a folder opens. **A** on the launch page still starts the game. The
key appears in Home's footer once a row is remembered, and the Games row on
Home names it. If the row is gone, the list says "The last game was not
found. Choose another game." and nothing opens. A list without rows, such as
one that was stopped, does not replace the remembered row.

**START → Delete this game** removes the highlighted game's own folder from
the card, after showing how much it holds. **A** deletes, **B** cancels; the
result stays on screen until **A** or **B** returns to the list. Its saves, box
art and settings stay on the card. The folder must hold this one game and no
other folder but K-UI's `extracted` and `extracted-2048`, and K-UI checks that
again right before deleting. Anything else is refused with the reason. For a
disc set, open it and choose a disc; for an image lying loose in the listed
folder, use the [File Manager](files.md); for a game whose second copy lies in
another folder, use Card space.

**START → Card space** measures the folder Games shows and lists what takes
the most room, largest first, 64 items at most. **A** marks items, **X** shows
the marked ones and asks, and **A** then deletes them in one job. **B** leads
back to Library options, and after a delete the Games list is read again.
Saves, box art and settings of a deleted game stay on the card here too. See
[Card space](files.md#card-space) for the keys and for what is never deleted.

The storage worker saves the selection after a short idle interval and before
a game handoff. Two small CRC/sequence records at
`KUI/apps/games/selection-a.bin` and `selection-b.bin` retain the prior complete
selection when a save is interrupted. No selection files are created merely
by loading preferences. Browsing remains usable when selection saving fails.
Per-image launch options and the saved view use their existing separate files.

For a `.zso` image, Options offers **ZSO codec**. When inspection fails, Y
opens the same chooser directly. Choose Standard LZ4 or Historical LZO1X,
then A saves that exact image's choice and reinspects it. The choice is loaded
before detail metadata reads and bulk embedded-art extraction. Both formats share the `ZISO` header, so no codec is
guessed and a failed decode never triggers a second decoder. Missing older
preferences default to LZ4; v1/v2 launch records migrate when next saved.
A failed preference read/save leaves the explicit choice usable for this
inspection without overwriting an unread collection. Bulk scans refuse an
item whose preferences cannot be read. Because old cover records do not store
a codec, an explicit bulk scan rechecks ZSO artwork; selected-art caches retain
their normal warm behaviour. Native compressed-launch
limits and console acceptance still apply; see [ZSO scope](games-zso.md).

Options > Advanced > **Check executable** performs the same bounded image,
exact boot-byte, launch-package and map preparation as Play, then frees the
staged package and stays in the menu. Stop remains available. It uses the
current choices, including the selected codec, and logs the precise rejection
reason in Diagnostics. Only the preparation report may be written; game and
package files stay unchanged. A passed check does not verify every sector,
execute the game or prove console compatibility. The report's state remains
“prepared before handoff; game start unconfirmed.”

**Temporary baseline** in Advanced captures the current choices and uses the
inspected image's defaults: detected reader, automatic boot encoding, music
Off and RAM patches Off. It preserves the explicit ZSO codec. Changes made
while the baseline is active, including Restore defaults, are not saved.
Select Temporary baseline again to restore the previous choices and resume
automatic saving. Reinspection or leaving the image also ends the temporary
mode; persistent presets are never replaced merely by enabling it.


**START → Refresh library** rebuilds the saved list from `/Games`,
including recovery from damaged index metadata. From a subfolder it
returns to that folder and restores the selection when possible.
Browsing elsewhere on the card refreshes that folder separately.

Matching game names can show **(PAL)**, **(NTSC-U)** or **(NTSC-J)**
when K-UI can determine the market. These labels appear in the menu
only. Files, saved display names and launch settings stay unchanged.

The scan renews the storage session and publishes one complete
replacement catalogue. Proven empty or manifest-only old rip folders are
omitted from the saved launcher; raw browsing still exposes them. Stopped,
failed or changed-volume scans keep the preceding complete list.

Catalogue v3 reads disc ordinal/total and set identity from each image's bounded
IP header during the scan. Existing v2 catalogues load compatibly and gain
those fields on the next explicit scan. Matching product/version/region/media/format
sets group by distinct actual ordinals, even with a different Passport title.
Duplicate ordinals and mismatching sets retain their individual entries;
folder copy suffixes never supply disc numbers. Saves and launch settings are
not rewritten by scanning.

The storage worker has a fixed 64 KiB stack. Catalogue pages, disc-identity
scratch, and selection-lookup pages have explicit heap ownership; allocation
failure keeps the preceding complete catalogue. Warmup and page prefetch share
one worker-only staging page. The menu's named image opener keeps its CUE and
single-image transaction staging on the heap; GDI uses the existing validated
core opener. Image output is published only after validation succeeds.

Host sanitizer tests alone do not enforce the Dreamcast stack limit. With the
KOS build environment sourced, `make -f Makefile.dc check-games-scan-stack`
checks exact production SH instructions, linked frame prologues, scan and cold
lookup paths, and an explicit allowance for remaining runtime leaves. Its
negative control recompiles the historical `bbe142d4` source that overflowed
the worker, so this check needs the repository's original Git history. Its scope
is Games catalogue paths; GUI-wide and interrupt analysis require separate
audits.
