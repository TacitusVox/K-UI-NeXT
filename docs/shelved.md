# Shelved work (the owner's checkpoint)

The owner, 6 December 2026: "Let's shelve these three as a checkpoint and
come back to it later. Not important right now, but bring it up when I'm
twiddling my thumbs and am like 'What can we still fix?'"

Bring this list up when the owner asks what is left to fix. Do not start
any of it unasked.

| Item | Where it stands | First step when picked up |
|---|---|---|
| Monaco T-45006D50 V1.002 (PAL) on Standard (Background loading Off, Virtual VMU Off, `retail-physical`) | Broken before and after start-up fixes round 1; works on New (X) with Virtual VMU Off. The owner: "Don't care" for now. Suspect (not established): Monaco's start-up reaching the low reader's card state `8C00777C..8C0077F4` and hook stack ([audit.md](evidence/startup-fixes-round-1/audit.md)). | A video of its Standard launch; a diagnosis (strongest model, max effort). |
| zso and lzo readers with the start-up fixes (`6df3ccca1988`, delivered) | Not run: the owner has no compressed images yet. "This comes after we fix everything." | One launch of each image type. Console only, no build. |
| GD Play (physical disc) readers: the leftover clear and the TV 60 Hz catalog | Not built; needs its own audit. Only PAL disc on hand is Shenmue II, which already works. | Spec, then build when PAL discs are available. |
| CD music for Sakatsuku 1 and 2 (HDR-0126, HDR-0183) | Shelved by the owner on 7 December 2026 ("I think we should just move on"). Its one CD track, 70 s, plays only in the opening before "press start" (the owner heard it); all other music plays with CD music Off. The reader's lease starves the game's pool; a reader of their own is designed, not built ([design](cdda-small-lease.md)). Today K-UI refuses CD music On for both, and CD music Off plays. | The RAM map at its usual settings (the design's round 0b). |
| CD music for Speed Devils (US, PAL, JP) | Shelved by the owner on 8 December 2026. Fix 5b (`5aeb3aa09710`, installed) lets races load, but no music plays: the game's second mode change wipes the reader's two SCI entries and nothing puts them back. The Select Car and Select Track pictures are garbled with 5b; cause not established. Playable with CD music Off, without its CD music. Keep 5b installed: for every other game it matches S ([result](cdda-speed-devils-5b-result.md)). | The owner's answer to check 1 (were the pictures noise before any race?); then F1, the SCI entries put back, as its own round. F1 may be needed by H2 first. |
| Freestyle Scooter (PAL, T40214D 50), every route | Shelved by the owner on 9 December 2026. It does not start from K-UI on any route, with CD music On or Off: not a CD music fault. Its start-up writes zeros over `8C004100`-`8C007FFF`, where every reader lives ([study](freestyle-scooter-reboot.md)). The low-keep readers (`116aa23527c4`, delivered) skip that clear; then route 3 (New, CD music On) stops on the CD music reader's page (a disc call it refused or failed; the page does not say which), route 2 (New, CD music Off) shows a black screen, and route 1 (Standard) restarts. The game shows none of its own screens. Whether the keep applied on routes 1 and 2 is not known: the `LOW AREA KEPT` line was not noticed ([result](freestyle-low-keep-result.md)). For every other game the low-keep readers match the readers they replaced [code]; keeping them or putting back the ZIP's `CONTROL/` is the owner's choice. Rush 2049 (3) and Shenmue (13) also write over that area and cannot be fixed this way ([sweep](low-area-sweep.md)). | A filmed Freestyle launch on each route, to catch the `LOW AREA KEPT` line; then a CD music reader stop page that names the disc call (the result's option 1). |
| Virtual VMU (New dual and A1, Standard VMU On) | Shelved by the owner on 6 December 2026: "half-baked and only implemented for a handful of games"; a later study after every CDDA game works. | A study (strongest model, max effort). |

Details: [startup-fixes-every-reader.md](startup-fixes-every-reader.md),
[console result](evidence/startup-fixes-round-1/console-2026-12-06.md).
