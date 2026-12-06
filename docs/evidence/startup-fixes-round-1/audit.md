# Start-up fixes round 1: audits and the low layout read

[docs/startup-fixes-every-reader.md](../../startup-fixes-every-reader.md).
Read from the linked stages and residents that `tools/build_startup_fixes.py
--revision 6df3ccca1988` (the same payloads as the reviewed `bb45b4d6` build) built (`qualification.json` here). Host reading only:
no console, no game.

## The clear's range holds nothing of the launch

The clear runs right after the program's CRC and zeroes from the program's
end to `8CE00000`. For each reader:

1. **Every fixed address the stage names in `8C010000..8CE00000`** (each
   pc-relative literal, P1 or P2). Physical, zso, lzo: only the program's
   start (`8C010000`, `8C01001F`) and the resume's `AC010000`. Standalone:
   those and its SDK family checks inside the program (`8C010004` to
   `8C010308`). Dual and dual A1: the same set as the CD music reader
   `b3fd7835b486` (whose audit passed and which plays on the console), less
   that reader's own title checks and its page link address, plus
   `8C421000`, the read-ahead helper's link address, which the stage only
   compares with its relocation table. The others are title-specific
   checks of a running game's memory (pre-clear and heap plans), used at the
   game's first heap call, after the clear.
2. **What the stage calls before the clear.** Physical and standalone:
   K-UI's map copied into the stage (`memcpy` first), storage set-up, the
   program's reads, the CRC, the RAM patch seed (physical) and the
   standalone's launch check. zso and lzo: their image and source checks;
   the image (its 512-byte block) is a stage static and the index is read
   on demand. Dual and dual A1: the same, plus `select_resident` (low
   reader at `8C004000..8C007BA0`) and **`native_persist_storage_init`, the
   virtual card's set-up**.
3. **The virtual card (save safety).** Every address
   `native_persist_storage_init` names is in the stage: the profile
   (`_native_persist_profile`, `8CE96630`), the work area, the handoff, the
   FAT read cache (`_smash_fat_read_cache`, `8CE83A60`), the manifest. The
   card's data stays in its file on the SD card; the worker that writes it
   is installed from the stage at the game's first heap call, after the
   clear. So the clear cannot erase the card's state, and nothing can write
   a blank card back from the cleared range.
4. **The standalone's 128-slot map** is the low reader's `_manifest`
   (`8C007784..8C007E80`), below the program.
5. **The return to K-UI** (the soft-reset catch) is in the low reader;
   the stage's resume names only `AC010000`. K-UI is read again from the
   card.

No family finds launch data in the range: the clear is on in all six.
Not established on the console until the round's launches.

## The low layout read (what lies at or above 8C0072EC)

`8C0072EC` is the lowest address Monaco's start-up is estimated to reach
(the put-back saw changes from `8C007338`;
[cdda-hook-putback.md](../../cdda-hook-putback.md)).

| Reader | Code at or above 8C0072EC | Data at or above 8C0072EC |
|---|---|---|
| Dual and dual A1, SCI low reader | GD hooks `8C007310..8C007322`, menu hook `8C0073E0`, SDK SCI entry `8C00741C`, heap hook `8C007520`, return hook `8C007630`, SD lease `8C00764C..8C007940` | hook state and the heap's original words to `8C007B80`, hook stack `8C007BA0..8C007D00` |
| Dual and dual A1, legacy low reader | release and rehook `8C007330..8C0073C8`, heap hook `8C0074B4`, return hook `8C0075C4`, SD lease `8C0075E0..8C007928` | the same to `8C007BA0`, hook stack to `8C007D00` |
| Physical (SCI) | none | card state `8C00777C..8C0077F4`, hook stack `8C007800..8C007D00` |
| Standalone | none | the map `_manifest` `8C007784..8C007E80`, hook stack `8C007EA0..8C008000` |
| zso, lzo | none | card state from `8C007470`, hook stack `8C007800..8C007D00` |

So in the hook readers Monaco's start-up fill would reach the heap hook and
the SD lease, as in the CD music reader before the put-back: if Monaco
restarts on New with a virtual card, that is the expected reading, and the
put-back round follows. In the readers without a hook it reaches only data
(card state, and in the standalone its map): if Monaco plays centred there,
its black screen was the 50 Hz picture; if the 60 Hz line shows and it still
fails, this data is the next suspect.
