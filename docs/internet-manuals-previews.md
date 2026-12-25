# Dreamcast manual and gameplay sources

The media index associates K-UI's matched Dreamcast release names with files in published collections. A region and an exact normalized title select a manual. Disc numbers and revisions can share a book. A matching regional gameplay clip can serve multiple discs. For a whole-game preview K-UI prefers an unnumbered clip, then disc one. The two *Kidou Senshi Gundam* discs contain different games and each has a separate clip. The index contains references and page counts. The console downloads the selected media from the provider.

| Provider | Files |
| --- | --- |
| [Internet Archive Dreamcast manuals](https://archive.org/details/segadreamcastmanuals) | BookReader JPEGs from public items with a known page count. The download requests one page at a time at 512-pixel target width. Archive's actual dimensions vary with its scale choices. |
| [Digital Press Dreamcast manuals](https://www.digitpress.com/library/manuals/dreamcast/index.html) | An original PDF can be saved where a matching scan is unavailable. The Games viewer opens KDM page books. |
| [Internet Archive Dreamcast Video Snaps](https://archive.org/details/SegaDreamcastVideoSnaps) | The Ogg Theora video stream supplies up to ten seconds of gameplay. The console converts it once and keeps a KPV clip for local playback. When the source includes a compatible Vorbis soundtrack, the clip includes 16 kHz mono audio. |

Maintainers can run `python3 tools/index_internet_extras.py` from the repository root to refresh the index against the checked-in cover catalogue. The tool reads the Archive collection listing, the snap item's file metadata, and the Digital Press manual links. Candidate names in the cover catalogue undergo a collision check before the generator writes the sorted lookup table. The published snapshot indexes 395 different page sets, 54 original PDF links and 327 gameplay clips across 492 regional release names.

The US *Re-Volt* manual is available as 12 BookReader spreads and as the provider’s [original PDF](https://archive.org/download/Re-Volt_1999_U/Re-Volt_1999_U.pdf). The Japanese and multilingual European retail editions can use that US book when their own manual and PDF are both unavailable. The same rule applies to 16 additional releases, including European *Snow Surfers* (US *Rippin’ Riders*) and Japanese *Toy Ranger* (US *Toy Commander*). The generator checks the exact release, US source and scan identifier in `US_MANUALS`. The menu identifies imported US manuals. A matching gameplay clip alone never qualifies a title for a shared manual.

The US editions of [*Rippin’ Riders*](https://archive.org/details/Rippin_Riders_Snowboarding_1999_U) and [*Jedi Power Battles*](https://archive.org/details/Star_Wars_Ede_I_Jedi_Power_Battles_2000_U_color) have 12 and 9 readable spreads respectively. The *Jedi Power Battles* listing omits its image count and abbreviates “Episode” to “Ede” in the item ID. Its audit row uses zero for the absent listing count and nine for the verified leaves. The scan manifest and PDF use the full spelling.

### Additional language editions

Five releases use scans whose titles or market tags differ from the catalogue. These matches require a specific Archive item, published title and audited page count. The scanner keeps other demos, regional versions and sequels separate.

| Dreamcast release | Manual language | Pages | Archive item |
| --- | --- | ---: | --- |
| Toy Racer (Europe) | French | 16 | [Toy Racer](https://archive.org/details/Toy_Racer_2000_E-Fr) |
| F1 World Grand Prix II for Dreamcast (Europe) | French, with bilingual startup instructions | 15 | [F1 World Grand Prix II](https://archive.org/details/F1_World_Grand_Prix_II_2000_E-Fr) |
| F1 Racing Championship (Europe) | Portuguese | 8 | [F1 Racing Championship](https://archive.org/details/f1racing_dcmanpt) |
| Nasubi no Heya (Japan) | Japanese | 28 | [Nasubi no Heya](https://archive.org/details/denpa-shonenteki-nasubi-manual-disc) |
| Kanon (Japan) | Japanese | 12 | [Kanon](https://archive.org/details/ilovepdf-merged-2_202106) |

A host check decoded all 79 JPEGs and validated the five assembled books with the production KDM reader. The two French listings each count one extra image. Kanon and Nasubi no Heya have no listed count. The generator looks up their specific manifest filenames. Nasubi is filed under community manuals, so the query includes that one additional item.

The multilingual European, French and German releases of *UEFA Dream Soccer*
share the [French PAL manual](https://archive.org/details/UEFA_Dream_Soccer_2000_E-Fr).
All 16 JPEGs decoded on the host. The listing includes one extra image.
The Spanish edition has a separate release name and keeps its own lookup.
This match leaves the artwork, preview and *UEFA Striker* entries unchanged.

### Monaco Grand Prix On-Line

The European *Racing Simulation 2 – Monaco Grand Prix On-Line* disc (T-45006D50)
uses the [Dreamcast Live manual](https://dreamcastlive.net/files/manuals/monaco_online_manual.pdf).
K-UI streams this 3,169,673-byte PDF once and copies its 14 upright JPEG
spreads directly into a 3,158,099-byte KDM book. The complete download must
match SHA-256 `b4ff90ccacada32fb0f17beec5d5f941e3fb60a730046138b8903d258758368b`
before the book can be installed. A revised PDF will need a new review.
Other PDF links keep their existing behavior.

The viewer supports spreads up to 1,344 × 720 alongside the existing
1,024 × 1,024 page limit. It keeps one wide baseline JPEG at a time in
RGB565. Press A for native size, use the D-pad to pan, and use X or Y to
turn pages while zoomed.

To check the source, save the linked PDF outside the repository. Run
`make build/test-monaco-manual`, then `build/test-monaco-manual /path/to/monaco_online_manual.pdf`.
The test verifies the KDM digest, decodes every spread and checks interrupted
transfers and storage failures.

### Checking page counts

The audit verified 8,709 accessible leaves across all 395 books. The Archive search listing counted one extra image for 321 of those books. The index uses the audited leaf counts. For example, US *Quake III Arena* has 18 pages. Asking for page 19 returns a successful JPEG download containing a second copy of the cover. The same behavior occurred for the US editions of *Silver*, *Time Stalkers* and *Elemental Gimmick Gear*.

Run `python3 tools/index_internet_extras.py --audit-pages /tmp/kui-scans` to check the currently indexed books. The audit requests only metadata and caches each verified `*_scandata.xml` file. Retry with the same directory after a network failure, or start with an empty directory for a fresh audit. The tool requires the correct item ID and a contiguous sequence of accessible leaves beginning at zero. It refreshes `resources/game-media/manual-pages.tsv` only once every book passes. Run `python3 tools/index_internet_extras.py` again to apply the counts to the console index. A changed listing count requires a fresh audit before its previous correction can apply.

Of 1,134 covered releases, 327 have a primary preview and 339 more have an alternate source, including the Generator demo recording. These 666 matches describe published filenames. Availability and playback depend on the provider and the console. For example, *MSR – Metropolis Street Racer* uses the US clip titled *Metropolis Street Racer*. Japanese and European *Jet Set Radio* can use *Jet Grind Radio* from the US. These links leave each release’s box and manual unchanged. The generator skips ambiguous revisions and keeps special editions separate.

Regional title aliases link the US *Sega Rally 2* to its 14-page *Sega Rally 2 Championship* book. The US *Shenmue Passport* uses its own 10-spread booklet. The US *Railroad Tycoon II* uses the 16-spread Gold Edition manual and its regional gameplay clip. The US *Elemental Gimmick Gear* clip is listed under *EGG* by the provider. Some listings count a non-page image. The index uses verified page counts for those scans, including the 18 pages of US *NHL 2K* and the 33 pages of European *Ready 2 Rumble Boxing*. The 70-page Japanese *Dead or Alive 2* limited-edition book is associated with its specific disc product number, T-3601M.

## Additional H.264 previews

The optional [on-console converter](gui-avc-catalogue.md) now has
167 indexed sources for 185 release entries. The current catalogue covers 853 of 1,135 releases across all preview sources. These include Japanese and
US [video snaps](https://archive.org/details/sega-dreamcast-video-snaps),
[US clips](https://archive.org/details/sega-dreamcastsnaps),
[Dreamcast recordings](https://archive.org/details/sega-dreamcast-snap-videos)
[ScreenScraper via Culture JV](https://culturejv.com/credits) and a [Boku Doraemon commercial](https://archive.org/details/twitter-1420510855242735617).
These sources have their own packet tables and digests, outside
the Ogg catalogue counts above. Use `tools/index_avc_packets.py` for
maintainer verification. No provider footage is bundled.

## Playback in Games

The US *Generator Vol. 1* disc uses a [recording of its selection menu](https://archive.org/details/mc_demoderby_dreamcast_generator_s4twV5tH_11142014_800). K-UI reads the Ogg stream through the first 105 seconds, skipping the lead-in before decoding from a keyframe. It saves ten seconds of silent menu footage to exclude commentary. A host test consumed 4,228,655 bytes. This one source has a hard limit of 4,608,000 bytes and requires all 100 output frames. Other previews retain the 20-second maximum start offset.

*Sega Rally 2* also has a gameplay preview in the Internet Archive's Video Game Previews collection. The footage opens with the Sega Dreamcast logo and shows racing in the first ten seconds. Its region is unspecified. The K-UI converter produced 100 frames and 16 kHz mono sound from the first 830,874 bytes, identical to converting the full file. [Preview source](https://archive.org/details/011564)

The US *Super Runabout: San Francisco Edition* trailer opens with a publisher logo. The scan reads the first 1,634,236 compressed bytes and saves the ten-second window beginning at 18 seconds, including its matching soundtrack. This file is identified in the catalogue by its Internet Archive source, so the same window applies to an eligible alternate region. [Preview source](https://archive.org/details/016860)

A cached clip plays once in the selected artwork tile after three seconds on the same game in any layout. Browsing, entering a game or leaving the screen cancels the pending or playing preview. The first frame is read from the card only after the delay. The player streams into two 38,400-byte frame buffers and releases them when finished. Highlight the title again for a replay or use the scan screen for immediate playback.

## Resource checks

All 12 public pages of the US *Re-Volt* manual passed the host KDM reader check in a 777,579-byte book. All 13 public pages of the US Crazy Taxi manual produced an 863,116-byte KDM. All 18 pages of the US Skies of Arcadia scan produced 1,250,728 bytes. The largest compressed page in these two books was 80,837 bytes. The download writes each compressed page straight to the card. The viewer decodes one page at a time.

With the US Crazy Taxi clip the production converter on a 64-bit host read 594 Theora packets representing frames, generated 100 RGB565 frames and measured 1,435,807 bytes of codec allocations. It also holds one 38,400-byte output frame. The decoder's allocator enforces a 3 MiB ceiling. The original 5,562,116-byte file and its 1,754,567-byte Ogg prefix produced identical 3,840,016-byte local clips. These figures describe that particular source. Network throughput and conversion time await console measurement.

`make test-internet-preview test-internet-extra` exercises file selection, page boundaries, preview duration, frame sampling, mixed audio/video input, cancellation, truncation and the resolution limit. The decoder is compiled from pinned Xiph **libogg 1.3.6** and **libtheora 1.2.0** portable C sources. The release archives and SHA-256 checks are in `tools/fetch_media_xiph.py`. Binary packages include both upstream copyright notices.
