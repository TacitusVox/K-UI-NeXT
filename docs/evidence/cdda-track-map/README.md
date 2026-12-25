# Evidence: the CD music track map over 80 tracks (spec step)

For [../../cdda-track-map-spec.md](../../cdda-track-map-spec.md). Host
counts only. Nothing here was run on a console. No game file is kept
here; only hashes and counts.

Tree: commit `32cff4f0` (source equal to `0d51bfe1`; the one commit
after it is a record). The prototype was applied in a scratch worktree
and removed after.

| File | What it is |
|---|---|
| `prototype.diff` | The 255-slot prototype (8 files). A sketch for the build, not the build. |
| `prototype-240.diff` | The same at 240 slots, for the owner's choice. |
| `room.sh` | Builds the accepted standard recipe (switch off) and the wide prototype in a tree, and prints room, the word, the capacity record and the functions that differ. |
| `step0_counts.py` | Over the 426 in `cd-audio-corpus-2026-11-20/games.json`: which discs route to the wide reader, and the floor of slots each needs (one track slot and one piece per track). `python3 -I step0_counts.py REPO [SLOTS]`. |
| `step0_wire.c`, `step0_wire.sh` | A synthetic Yamazaki-shaped map (99 tracks): K-UI's encode at 160 and at the wide size, then the standard and the wide stage's decode, validate and last-sector check. `step0_wire.sh TREE OUT_DIR`. |
| `outputs/room.txt`, `outputs/room-240.txt` | `room.sh` at 255 and 240. |
| `outputs/step0-counts*.txt/.tsv` | `step0_counts.py` at 255 and 240. |
| `outputs/step0-wire*.txt` | `step0_wire.sh` at 255 and 240. |
| `outputs/switch-off.txt` | The three accepted CD music readers rebuilt with the prototype applied and the switch off: all equal their delivered bytes. |
| `outputs/relocate.txt` | Test 103's relocation test on the wide and the accepted auxiliary and worker; and the linked check's pre-existing stop. |
| `outputs/reader-inputs.txt` | The reader-inputs digest before and with the prototype. |
