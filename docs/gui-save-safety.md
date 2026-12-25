# K-UI menu and VMU Manager test build 294ba8445a11

16 December 2026 · Dreamcast · Owner tested save recovery and folder navigation

This GUI retains the current Games readers and the SCI2 implementation. Use a spare SD card and disposable VMUs for additional checks. Important saves still need a separate backup on a different device.

## Owner test on 16 December 2026

The owner deleted a Toy Commander save and launched the game to confirm that it was gone. After a cold boot, the owner restored the backup and the save appeared again in the game. The owner also reported that Games browsing felt more responsive. No timing, throughput or interrupted-write measurement was reported.

## Repeating the check on spare media

Use two expendable cards with distinct contents. Back up a test save, check the reported slot, then restore to the other card. Read it back and compare the contents. A second restore should refuse to overwrite the existing name. Try backing out of a preview and returning to the other slot. The page must refresh before it accepts a save action.

For virtual cards, use a throwaway card with two saves. Delete one save and keep the folder ID from the result. Confirm that the other save remains. Open **SD backups**, select the matching **VS-####** image and extract the deleted save. Press B to return to the selected backup. Review it before choosing a separate restore to a healthy spare physical VMU. Extraction alone does not write a physical card.

## How recovery works

- **Physical VMUs.** The manager uses a fresh view of the slot and page. Refreshing or starting another preview expires a confirmation. Source data bytes, device location, allocation, relevant neighboring metadata and published SD files are checked again as the operation proceeds. Copy All reopens its saved bundles after writing the completion record. An import also verifies its provenance record. Existing destination save names remain protected.
- **Virtual VMUs.** Before deleting a save or a nonempty card, the manager checks the original and reads the effective image, including committed journal data. It runs the same parser used to extract saves. An unsupported entry, including the game-specific 0x10 flag, can block deletion of the entire card. An empty card has no saves to archive.
- **Recovery files.** Each supported deletion needs space for a fresh 128 KiB card image, its checksum record and filesystem overhead. Keep the whole folder under `/KUI/backups/vmu/VS-####/`. Keep `card.vmd` and `card.vmd.crc` together. Extracted save bundles get a new folder. A VS image contains save data. Removing a whole virtual card also removes game assignments. Those assignments must be recreated separately.
- **Changes during a write.** A newer save in the journal can have the same filename and directory entry. The manager checks the effective image digest again after staging a replacement. It also reopens the recovery image and checksum after later SD writes, before discarding the original and before reporting success. If an operation leaves an uncertain result, the recovery ID is a lead for inspection. Verify the files before using them.
- **If anything goes wrong.** Stop all writes. Keep the SD folders, any staged or retired files and the original VMU. Make a separate copy of that SD card. Inspect the result before considering another action. Recover to a spare healthy VMU from a verified backup. Never force a disconnect or a power loss on real hardware to test this.

### Remaining risks

An SD backup on the same card cannot protect against loss of the card. An interrupted physical VMU write can leave unreferenced blocks or damaged metadata. K-UI does not attempt automatic repair. The SDK write transport is unchanged. A torn write, a transport failure, an indistinguishable device swap or damage after verification can still lose data. The added readbacks cost time. See [the VMU review](vmu-manager-review.md) for the observed read instability, write ordering and SDK limitations.

## Original review checklist

The first seven repairs are described in [the priority notes](gui-priority-fixes.md). The table records what the complete 294ba8445a11 build does for every reviewed item.

| ID | Behaviour in the test build |
| --- | --- |
| 01 | Returning from SD backups refreshes the correct physical slot and refuses stale rows. |
| 02 | Deletion on a page boundary selects a valid surviving save. |
| 03 | Partial file deletion shows how many entries changed and where it stopped. |
| 04 | Read-only folder warnings include the selected folder itself. |
| 05 | Image details and operation messages occupy separate lines. |
| 06 | Recovery pickers share their operation descriptions. A new repair copy requires review and confirmation. |
| 07 | Stopping Verify preserves the completed dump and offers Verify again. |
| 08 | PC output avoids selecting a local Resume or Verify job. CD capture is identified separately. |
| 09 | Speed results distinguish missing measurements, per-chunk values and pooled samples. |
| 10 | Failed settings saves retain the edit and show retry guidance. Video rollback still applies. |
| 11 | Entering Settings preserves the current song and session playback. |
| 12 | Pause cancels an older queued song selection. |
| 13 | Changing the standalone audio CD track retains unrelated edits. |
| 14 | Selected labels and values use the theme's selected text colour. |
| 15 | Manual Wi-Fi entry remains visible after an empty scan. |
| 16 | A failed FTP transfer remains visible after disconnection or a new connection. |
| 17 | The SD browser clears stale addresses and returns to its caller. |
| 18 | Hardware inspection and comparison show read-only details. Returning keeps the tool selected. |
| 19 | Local Updates restores the reviewed package by path or selects a surviving neighbour. |
| 20 | Restart review identifies the current SD GUI and checks its actual bytes again. |
| 21 | Clearing display edits releases available records while preserving verified identities and moved-path anchors. |
| 22 | Disc sets and individual members retain independent artwork across cache hits and delayed results. |
| 23 | Artwork results separate missing art, failures and catalogue status. A failed replacement can keep the cached cover. |
| 24 | Favourites and letter jumps retain a valid selection, including a missing letter or removed row. |
| 25 | Disc counts fit in the Games rows and the VMU wizard keeps Back visible. |

## Further changes to try

- **Games navigation.** Routine entry and Back retain the outgoing page, covers and highlight in all four layouts until a matching result arrives. After 160 ms a destination hint can appear. Back cancels pending navigation. An incomplete result cannot replace a good page. Either of the two recent folders remembers its row by name. Cold reads, rebuilds and failures can still take time.
- **Games artwork.** Review up to five local failures. Retry only an entry whose game and volume still match. Run a full scan for other entries. Check the original tab, title and disc selection on return.
- **Home and Settings.** Home keeps Games selected by default and uses the latest available title, disc job and network observations. Settings groups the existing rows and shows pending edits. Start in Games is optional and uses the normal browser entry after startup. It never launches a title automatically.
- **Disc tools.** Verify last local dump is available for an eligible job in the current session. It checks the volume, exact folder and saved checkpoint. A matching clone may be indistinguishable. Normal Verify remains available.
- **Reports.** Export shows the selected manifest and screenshot result. The SD browser opens only on request. Sharing is manual. Export also records idle redraw checks, skipped draws and time spent hashing Home, Files and Flow. No console timing is assumed.
- **Controls.** L+R+Y is the menu screenshot chord. An isolated L, R or Y tap can wait one controller poll. In-game report controls are unchanged.
- **Music.** The six Ogg tracks occupy 717,978 bytes. The tested Yamaha ADPCM WAVs occupied 1,832,488 bytes. Even raw four-bit data with no decoder workspace would add at least 718,808 bytes to the full resident playlist. ADPCM may reduce CPU work but the host comparison did not measure Dreamcast playback. Ogg stays enabled as the shipped format.

## Test record

The GitHub tree at `e1ef001700a0` matches the clean local build source `294ba8445a11e5e59308075ec4f912b2925f07b9`. Its package payload is 3,988,332 bytes, CRC32 `1D88C54E`. The linked memory requirement is 8,348,676 bytes, leaving 39,932 bytes below the package limit. This is a link budget, distinct from runtime free RAM.

- 399 VMU application cases per filesystem on FAT32 and exFAT. One round trip deleted a snapshot after archiving it, extracted the save, restored it onto an empty simulated VMU and compared its bytes. Other cases injected unreadable metadata, late SD damage, slot changes, competing previews and partial writes.
- Virtual deletion exercised 535 FAT32 and 348 plus 120 exFAT write boundaries. A missing checksum during staging prevented retirement. Loss of the archive after assignment publication left the original in place and reported uncertainty.
- Import planning, matching, ambiguous matches, history, wizard publication and read recovery were checked separately. The host used real filesystem images and simulated devices. No owner's saves were used.
- 2,048 letter jumps used one query build and no intermediate pages. Simulated screenshot input went from 16 unintended actions in 21 timings to zero. Host fixtures do not measure Dreamcast frame time.
- The Games stack model passed. The production reader input digest matches main. Neither loader sources nor the staged reader set changed. Compiled SCI2 card, reader, session, gate, trial, SH-4 and bus objects match main after stripping debug data. The shared capture controller changed for Verify feedback and recent-job review. FTP gained error reporting. Compare rip, verification and network rates on console before acceptance.
- The Standard manifest passed 1,556 checks. Host launch checks covered native Background, CD music and Windows CE preparation. Cold boot and fallback ran on eight FAT32 and exFAT cases using the packaged aliases. These are host checks. They do not establish Dreamcast game compatibility or real-device save durability.

## Installation and rollback

The test ZIP replaces only the two physical GUI aliases. Back up both first. Copy `/KUI/boot.kui` and `/KUI/runtime.kui` into the existing directory on the test card. Leave every other file in place. Cold boot via CD and confirm **294ba8445a11** in Diagnostics. Restart K-UI may still use a previously selected bank. To revert the GUI, restore both saved files and cold boot. A GUI rollback does not undo save or setting changes.
