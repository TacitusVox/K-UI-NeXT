# Rule E1's spec: evidence (9 December 2026)

Host work only, for [cdda-e1-allocator-spec.md](../../cdda-e1-allocator-spec.md).
Nothing here ran on a console. No game program, disc data or disassembly is
in this folder: only opcodes, offsets, addresses, counts, hashes and short
strings, as for the reviewed tables already in
`src/core/vmu_native_heap_bottom_code.inc`.

Inputs: the owner's 426 startup programs, as recorded in
`docs/evidence/cd-audio-corpus-2026-11-20/games.json` (uploaded again on 5
December, equal in every hash). The tools read them from a folder given on
the command line. Run them with `python3 -I`.

| File | What it is |
|---|---|
| `v2-canonical.txt` | syMalloc 2.01's module (initializer +0x000 to +0x270) in canonical form: opcodes, with each per-program halfword written `----`. SHA-256 `caae467132da83118aaa23ca82bdb48e7e822462ece66a586da84634a2de3cef`. The build turns its `allocate` and `release` lines into the stage's code tables |
| `v2tables.py` | Derives the canonical form from one program (765, Ms. Pac-Man Maze Madness), checks it on all 59 E1 programs, and searches all 426 for it and for the reviewed tables. Usage: `python3 -I v2tables.py REPO GAMES_DIR docs/evidence/cdda-ef-sizing-2026-12-09/subsets.json OUTDIR` |
| `sh4equiv.py`, `sh4equiv.json` | A minimal SH-4 interpreter that runs each build's own code: Bangaioh (063, the reviewed build) and Ms. Pac-Man (765, 2.01). 200 pools and 12,000 random allocate and release calls, 0 differences. The release hook's replay: today's stub (mask in R7) restores the mask in 15 of 300 calls on 2.01; with the mask also in R5, 300 of 300 on both builds. The initializer's PR at release, and the heap-start handler's replay at +12. Usage: `python3 -I sh4equiv.py GAMES_DIR REPO OUT.json` |
| `liveness.py` | Registers each build's release reads before writing them, from release+0x14 on every path. Usage: `python3 -I liveness.py GAMES_DIR REPO` |
| `discs-e1.json` | The 59 programs: id, title, region, tracks and audio sectors, group after the sizing study's trial, pool and pool_bytes, lease share, exits and exit family, controller driver family (ctl), restart shapes (s1, s1words, s23, starts, guards). Sound drivers and their versions for the same programs are in `docs/evidence/cd-audio-corpus-2026-11-20/games.json` (driver_family, driver_instances). The other programs on each disc were read on the computer [program] and are not stored |
| `base-rates.md` | Console outcomes of the 27 discs that K-UI rules admitted since Test 91 and that the owner ran with CD music On, with their cites. Documents only |

Kept in the session's scratch only, not committed: the disassembly; the
K-UI probe that ran the builder over the 426 with and without the new scan
(compiled against the sizing study's trial copy, `make_v2_trial.py`); the
stops study's address harness rerun with the new initializer; the shim that
ran K-UI's lease checks on the 59. The build's checks measure these again
with the production code (the spec's section 5).
