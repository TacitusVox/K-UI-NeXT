# K-UI quick guides for the 17 December 2026 media scan

These four English guides add five pages of original instructions. The Japanese
labels are short vocabulary cues. Menu wording can vary. A readable manual
already on the card takes priority. These guides do not replace any downloaded
booklet or require a PC conversion.

In Games, highlight a title and choose **START → Scan from internet → Open
manual or quick guide**. You can do this offline. For Yamazaki, turn to page
two with the D-pad for crown and chase tips. When a scan uses one of these
guides, the report identifies it as **Quick guide**.

| Disc | Product | Guide under `/KUI/assets/guides/` | Pages |
| --- | --- | --- | ---: |
| Lake Masters Pro – Dreamcast Plus! | T42401M | `2ff264e1.kdm` | 1 |
| The Flintstones in Viva Rock Vegas | T-45003D50, PAL V1.002 | `757125ab.kdm` | 1 |
| Marionette Handler 2 | T2204M | `8d87b6e8.kdm` | 1 |
| Gakkyuu-ou Yamazaki | HDR-0050 | `d753fffa.kdm` | 2 |

The Flintstones guide applies to the September White Label. The earlier
prototype lacks the checkpoint arrow described in the guide. The release
lookup requires the matching title, region, product and version.

## Gameplay references

- **Lake Masters Pro** — [Pico Pico Encyclopedia](https://www.gavas.jp/products/detail.php?product_id=784)
  describes the 18 lakes, Travel Mode and lure editor. The [Dreamcast review
  chapters](https://www.youtube.com/watch?v=QJ_4f2lHmAk&t=268s) identify Free
  Fishing. [SEGA-Dreamcast.com](https://sega-dreamcast.com/dcfun.htm) lists
  the compatible fishing controller.
- **The Flintstones** — [Sega Dreamcast Info's developer interview and disc
  comparison](https://www.sega-dreamcast-info.com/en/flinstone-viva-las-vegas-dreamcast)
  cover the two revisions, course arrows, time trials, pickups and race goals.
- **Marionette Handler 2** — [RetroBase](https://retrobase.fr/en/platforms/dreamcast/marionette-handler-2)
  explains the parts and simulation. [A player's programming notes](https://redo-chan.blogspot.com/2011/10/unreliable-mh2-prog-pt2.html)
  describe search and firing while turning. [Mitchy World](https://www.mitchy-world.jp/game/dc/urawaza/ma.htm)
  records the Y and Start slow-motion controls for the sequel.
- **Gakkyuu-ou Yamazaki** — [Pico Pico Encyclopedia](https://www.gavas.jp/products/detail.php?product_id=662)
  describes board movement, territory and crown coins. [SSSG's walkthrough](https://sesesega.hatenablog.jp/entry/gakkyuuouyamazaki)
  covers followers, individual crowns and the chase minigame.

## Checks

The guide inventory now contains 24 books and 27 pages. The four additions
total 400,008 bytes. The original 20 files retain their checksums.

- `python3 tests/test_media_equivalents.py` checks the release names and keys,
  including rejection of an unversioned Flintstones identity.
- `python3 tests/test_offline_media_guides.py` exercises selection, JPEG
  decoding and full-library scans on synthetic FAT32 and exFAT cards. It
  compares the entire images before and after read-only replay.
- `python3 tests/test_stage_distribution.py` checks the guide inventory, hash
  pins and GUI release table alongside the paired preview decoder.

These checks do not exercise game launching or establish console compatibility.
