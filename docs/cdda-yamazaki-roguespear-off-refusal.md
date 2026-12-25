# Yamazaki and Rogue Spear: K-UI's refusal with CD music Off

Host check, 19 December 2026. Docs only: nothing built or delivered.
Evidence: [evidence/cdda-yamazaki-roguespear-off-refusal](evidence/cdda-yamazaki-roguespear-off-refusal/).

The console run on 19 December 2026 used K-UI `0bc8f83d42a4` (commit
`0bc8f83d`) with Background loading New (X), CD music Off, RAM patches Off
and Virtual VMU Off. K-UI refused both games. The owner did not note the
text.

## The refusing check

Both games are refused by the same check: the Background track map.

- With CD music Off and New (X), K-UI takes the combined New module,
  `KUI/apps/games/retail-native-dual.kui` (`native_dual`,
  `games_retail.c:1177`, `:1360`) [code].
- That module's map record is blank, so K-UI gives it 64 slots
  (`native_map_capacity.h`). The f8807cb cohort's module (SHA-256
  `09c1480c…`) reads as 64. So does the standalone New module
  (`8b1c64c0…`). Kit D's trial reader reads as 224 [count:
  `capacity.txt`].
- The map step (`games_retail.c:1890`) calls `map_tracks`. It returns
  "full" at once when the disc has more tracks than slots (`:548`). For
  this route that is a refusal, not a fallback (`:1901`). The refusal text
  comes from `background_map_refusal` (`:501`) [code].
- Yamazaki has 99 tracks (3 data). Rogue Spear has 98 tracks (3 data).
  Both are more than 64 [count: the corpus track sheets, `check.txt`].
- This check runs before the SDK check (`native_cache_prepare_repeat`,
  `:2105`). Nothing about the programs themselves is looked at [code].
- The checks before it (options, VMU setting, image, SCI, module
  descriptors, native GDI, boot size, IP) are expected to pass. With CD
  music On, the same images passed the stricter CD music checks and
  launched [inference].

The message, as shown after "Retail boot: ":

| Game | Message | Tag |
|---|---|---|
| Yamazaki (J) HDR-0050 V1.005, D6A1CBD6 | `Background map exceeds 64 slots: 99 tracks + P data pieces need 99+P. Use a reader with more map slots.` P is 3 to 11 | [code] form, [count] tracks, [inference] P |
| Rogue Spear (EU) T45002D-05 V1.001, 6FD4BAEC | `Background map exceeds 64 slots: 98 tracks + P data pieces need 98+P. Use a reader with more map slots.` P is 3 to 19 | [code] form, [count] tracks, [inference] P |

- P counts the data tracks' pieces on the owner's card. It is at least 3
  (one per data track). The upper bound comes from the kit D run's own
  totals: 107 pieces for 99 track files, and 114 for 98. If every data
  track is in one piece, the texts read "need 102" and "need 101"
  [inference].
- If a data track is in more than one piece, a line "Retail boot: track N
  is in M pieces on the card" comes first [code].
- The same refusal was seen before: Test 84, Bangai-O and MDK2,
  "Background map exceeds 64 slots" [record].

Confidence: high that this is the check, and high for the message form.
The exact P is not known.

## The accepted K-UI 91be66b004e8

It refuses the same way [code].
- Between `91be66b0` and `0bc8f83d`, `games_retail.c`,
  `native_map_capacity.h`, `native_background_route.h`,
  `native_standard_route.h`, `retail_image.h` and `games_retail.h` are
  identical [count: `kui-diff.txt`].
- Batch 2's own changes are in the trial table, the SDK check and the
  readers. The trial table is read only in the CD music branch (`:1310`).
  The SDK check runs after the map [code].

## Note: other routes

- Suppose the card's New module had 160 slots. The data-only map would
  fit. The SDK check would then route these games to standalone New. That
  is "standalone" for both in the corpus's old route record. The
  standalone module has 64 slots too, so the remap (`:2222`) would refuse
  with "Standalone New map exceeds 64 slots…" [code, inference]. So no
  delivered New (X) module takes these discs.
- The kit D diagnosis's Y0 and R0 rows said "CD music Off (today): K-UI
  starts a reader with no lease". That is wrong for Background New (X).
  The diagnosis itself said it had not host-checked this route.

## What it would take to admit each with CD music Off

Shape and rough cost only.
1. **Background loading Off** (Standard, physical module, 160 slots). No
   build. `map_tracks` drops the audio files and keeps all track numbers:
   99 + P and 98 + P fit in 160. With CD music Off, no audio is played
   anyway. This is a settings change for the owner, and it also answers
   the kit D question (no lease). Whether the rest of the Standard route
   admits them was not run on the host [inference].
2. **New (X) with CD music Off**: a combined module, and a standalone
   module, with a 160- or 224-slot map for the CD music Off route. That
   means reader builds, a K-UI admission check and console runs. The cost
   is high, and it reaches every New (X) game, so it needs its own spec.
3. Either game, unchanged on New (X): not possible with the delivered
   modules.

## Not measured

- The exact data-piece count P on the owner's card, so the exact numbers
  in each message.
- Which `retail-native-dual.kui` is on the card. This assumes the f8807cb
  cohort module. Every module this record names as delivered for CD music
  Off is a 64-slot module. The batch 1 and 2 packages do not include one.
- Whether the Standard route (Background loading Off) admits these two
  past the map: the SDK check and VMU route for Standard. Not run.
- The host harnesses (`kspeed_route.c`, step 0) model only the SDK
  check, not the track map. They were not run for this question.
- What the five batch 2 CD music On games showed.
