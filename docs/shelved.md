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
| Virtual VMU (New dual and A1, Standard VMU On) | Shelved by the owner on 6 December 2026: "half-baked and only implemented for a handful of games"; a later study after every CDDA game works. | A study (strongest model, max effort). |

Details: [startup-fixes-every-reader.md](startup-fixes-every-reader.md),
[console result](evidence/startup-fixes-round-1/console-2026-12-06.md).
