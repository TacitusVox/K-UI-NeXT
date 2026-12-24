# C–L kits, batch 1: port and soundness (D, F, G, H, I)

19 December 2026. ChatGPT's C–L kits (16 December, base `e47ba8ed`, the
E1b receipt) are ported onto the accepted K-UI `080868ab4032` as trial
readers. None of them has run on a console. This record says what was
ported, how each kit was checked, and what stays open.

Tags: [code] read in source, [count] counted by a script here,
[record] from a kit's or our own record, [inference] reasoned, not shown.

## What was ported

| Kit | Pressings | Reader (kit commit) | Payload CRC32 | Word | Port commit |
|---|---|---|---|---|---|
| D | Yamazaki J, Rogue Spear EU | `1926a68fb9b8` | `6729E20C` | `FFA003FF` | `005e413c` |
| F | Vanishing Point US, EU | `0ccfad3329b7` | `E87B4DDF` | `FFA203FF` | `efb0b6d8` |
| G | Cool Boarders Burrrn! J | `b3ece7eaa825` | `AC340624` | `FFA093FF` | `c7535963` |
| H | Vigilante 8 Second Battle J | `b945d92b2d6a` | `6485DBA2` | `FFA023FF` | `438ff47b` |
| I | Disney Magical Racing US, EU; Centipede US | `3a739b73687d` | `85293AD3` | `FFA103FF` | `7b0ed011` |

- K-UI takes each kit's GUI-side change. Its readers stay ChatGPT's
  files, rebuilt here from each kit commit by the kit's own recipe. Each
  matches `KITS.tsv`'s `reader_sha256` byte for byte. [count]
- `src/apps/games_cdda_trials.inc` (`c574e564`) routes the nine listed
  pressings by product, version and region. Before launch it requires the
  program's size, CRC-32 and SHA-256, and the reader file's build,
  payload size and CRC. Any mismatch refuses; there is no fallback to
  another reader. Every other program keeps its R3-merge route
  (Expendable, then CART, then the standard reader). [code]
- The reader-inputs record moves to `802c12ab…5deff8` (`91be66b0`). The
  standard, Expendable and CART readers rebuild byte for byte
  (`78b9fec622e6`, `1ad3ccc4bb61`, `be05b52800ec`). [count]
- K-UI `91be66b004e8`, built at `91be66b0`: 4,033,104 bytes, SHA-256
  `c02d6024…0723d`, payload CRC32 `54C30849`. boot.kui = runtime.kui.
  K-UI exit bits `0x37ff`; family 23 stays refused. [count]

### Value changes made in the port

- Kit F's layout rule D10 used selector 7. R3's merged R14 already uses 7
  (`include/kui/vmu_native_layout.h`). D10 is 8 throughout discovery,
  cache and replay, as ChatGPT advised. [code]
- The rest keep their kit values: capability bits F 17, I 16, G 15 with
  family bit 12, H family bit 13; cache kinds unchanged. [code]

### Test changes (`036302cd`, no built bytes change)

- The round 2b guard in `tests/test_games_native_witness.py` pinned
  `KUI_NATIVE_HEAP_RESTART_DIRECT` to round 2b's sites. Kit G's
  `TOY_BURRRN` recipe also sets it on its stage and worker. The owner
  chose to widen the guard (19 December). It now allows only those two
  lines, and checks the Burrrn block never sets it on the entry. So that
  reader does not publish bit 22. [code]
- The Maple discovery pin moved because H and I edit
  `src/core/vmu_native_discovery.c`. The pin asks: can a stage now start
  a program whose 32 Maple words do not match? No. Both edits run in
  `finish()`, which runs only after `sdk_at` matched at one site. H treats
  one literal as data in V8 Second Battle J alone (size and SHA-256). I
  moves three SHA-pinned programs from the early family to its P2 form.
  Each can only reclassify or refuse a found driver. [code]
- Neither kit's own tree passes this test; ChatGPT's kits did not
  update these pins. [count]

## Host checks

All host-checked; none is a console result. Outputs are in
`docs/evidence/cdda-cl-batch1-port/outputs/`.

1. `reader-builds.txt`: each trial reader's build, CRC, word and
   SHA-256; the three maintained readers byte for byte. The VGA handoff
   check passes for each of the five.
2. `step0-compare.txt`: step 0 over the 426 (`step0c.sh`, the real exit
   mask; the older `step0b.sh` hard-codes `0x3ff`).
   - Before (`ac73fe23`, K-UI bits `0x7ff`): 202 READY. Rush 2049 EU beta
     and UEFA EU were already ready after R3; the old mask hid them.
   - After (K-UI routing, bits `0x37ff`): 209 READY. Only the seven
     targets moved on the standard route. 417 of 417 non-targets are
     identical in every field.
   - All nine targets on their kit's reader match `MATRIX-426.tsv`.
     Yamazaki and Rogue Spear are ready only on kit D.
3. `soundness.txt`: 42 checks against the original programs, 0 failures
   (below).
4. `test-shared-game-launch.txt`: `make test-shared-game-launch` PASS
   after `036302cd`.
5. `verify-gui.txt`: 1,556 checks on the standard stage.
   `test-game-vga.txt` PASS. `check-gui-lines.txt` PASS at
   `91be66b004e8`. The SH-4 SCI2 GUI link check passed in the K-UI build.

## Soundness

Each verdict reads the kit's claim against the original program. The
programs were read in place with `python3 -I`; `soundness.py` prints
only addresses, values and hashes. All five are **sound with caveats**.

### D: the long track map (Yamazaki, Rogue Spear)

- Yamazaki has 99 tracks (198 slots); Rogue Spear has 98 (196). Both are
  over MAP160's 160 slots and within D's 224 (26 and 28 spare). Every
  other disc has at most 80 tracks. [count]
- Caveats: the worker grows by a sub-page span (0x10d00). Rogue Spear's
  `1ST_READ.BIN` is a 169,120-byte launcher; its `RELEASE.BIN` is not in
  the corpus, so only its launch could be checked. D's evidence is a
  model and synthetic fixtures. [record] [count]
- It supersedes our track map spec `docs/cdda-track-map-spec.md`
  (`TOY_MAP_WIDE`, 255 slots), whose build stays parked on
  `wip/track-map-build`. [record]

### F: Vanishing Point (rule D10)

- Both programs, at `8C08B728`, clear `8C900000` for `0x6F0000` bytes
  (to `8CFF0000`) with a 12-instruction byte-store loop, then call the
  initializer. No other code reads those literals. D10's call is at
  `8C08B792`. [count]
- Caveat: a 7 MB deferred clear runs over the reader's stage. F defers
  it past the stage; the timing has not run on a console. [inference]

### G: Cool Boarders Burrrn! (family 24)

- The program is 1,360,672 bytes, as every Burrrn row names. At
  `8C07BC08` it reads the second slot `8C07BC64`, which holds the same
  initializer `8C0C1008` as the start-up slot; the call at `8C07BC12`
  returns to `8C07BC16`. [count]
- Caveat: G builds on round 2b's DIRECT32 handler. That handler let Cool
  Boarders 169 play on the console on 14 December, but round 2b itself
  is not accepted. G keeps bit 22 unpublished. [record]

### H: Vigilante 8 Second Battle (family 25)

- A 131,044-byte zero tail with the DEADDEAD mark (prefix 3,425,280
  bytes; the accepted zero-tail form). The prefix digest is
  `V8J_DIGEST`. The six words family 25 requires are present. The
  apparent BSR at `8C05B564` is the low half of the literal `8C05B11C`
  after RTS/NOP. [count]
- Caveat: family 25 is new. Its only evidence is this program. [record]

### I: the F3 tails (Disney Magical Racing, Centipede)

- Each of the three has a 131,044-byte zero tail, and its prefix
  SHA-256 matches I's row. The lock cell, literals, in-place store,
  allocator slot and both JSRs match `f3_roles`. [count]
- Centipede sets its stack at `8C0D616C` to `8C29D210`. The heap call's
  function then uses 0x74 bytes, to `8C29D19C`. That lies inside the
  image prefix, below the pool at `8C31D960`. [count]
- Caveat: Centipede's stack was derived from the code, not traced on a
  console. [inference]

## Console result, 19 December 2026

The owner's run on K-UI `91be66b004e8`, one launch per game
([evidence](evidence/cdda-cl-batch1-port/console-2026-12-19/README.md)).
[console, owner]

- G, Cool Boarders Burrrn! (J): plays with music.
- F, Vanishing Point US and EU: play with music, with input lag.
- H, Vigilante 8 Second Battle (J): plays with music, with very bad
  input lag.
- I, Disney Magical Racing US and EU: play, music holds; movies stutter
  and play is choppy. The owner recalls Disney is slow with CD music Off
  too.
- I, Centipede (US): stops on the reader's 0x100 page. Under diagnosis
  (`docs/cdda-kit-i-centipede-diagnosis.md`).
- D, Yamazaki (J): music plays, but the picture is a repeated tile
  pattern. D, Rogue Spear (EU): black, then a reboot after the
  bootstrap. Under diagnosis together (`docs/cdda-kit-d-diagnosis.md`).
- Control, Re-Volt (US) on the standard reader: plays, with its usual
  minor input lag. The new K-UI keeps the ordinary route.
- Not on the list: Hydro Thunder (EU) on the standard reader passed the
  bootstrap and crashed in the intro credits. Kit E targets this disc and
  is not ported.

The input lag is shelved for a later study ([shelved.md](shelved.md)).
Accepted 19 December 2026 (the owner: "Accept those four"): kit G for
Burrrn (J), kit F for Vanishing Point (US and EU), kit H for Vigilante 8
Second Battle (J) and kit I for Disney (US and EU), with K-UI
`91be66b004e8`. Not accepted: kit I for Centipede (shelved) and kit D
(Yamazaki and Rogue Spear; see `docs/cdda-kit-d-diagnosis.md`).

## What stays open

- Centipede: diagnosed (a disc read into sound memory refused, as for
  Roadsters); left out by the owner on 19 December and shelved
  ([shelved.md](shelved.md)).
- Yamazaki and Rogue Spear: diagnosed (`docs/cdda-kit-d-diagnosis.md`):
  the 0x47000 lease starves Yamazaki's pool, and Rogue Spear's launcher
  copies its game over the lease. No fix chosen.
- Batch 2 (C, J, L) was rebased onto this port and delivered with K-UI
  `0bc8f83d42a4` ([cdda-cl-batch2-port.md](cdda-cl-batch2-port.md)).
  E and K are not ported: see `docs/cdda-cl-batch2-review.md`.
- The 4B cross-check (`inspect-4b.sh`) has not yet been run against
  these ports.
- Not done in this round: a second review pass. The owner did not ask
  for one.
