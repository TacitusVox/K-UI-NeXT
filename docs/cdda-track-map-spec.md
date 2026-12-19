<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Spec: the CD music track map over 80 tracks (Yamazaki, then Rogue Spear)

Written 19 December 2026 as one step. This is the roadmap's row 11
([cdda-finish-roadmap.md](cdda-finish-roadmap.md)). **Not built. Not
run on a console.** It is written for a build at high effort. The
evidence, with the prototype as `prototype.diff`, is in
[`evidence/cdda-track-map/`](evidence/cdda-track-map/README.md). It
follows the form of
[cdda-group-e-round-1-spec.md](cdda-group-e-round-1-spec.md).

Tags:
- [code]: the source at `0d51bfe1` (worktree at `32cff4f0`, whose source
  is the same);
- [record]: an earlier record;
- [count]: a host count from this step's runs;
- [estimate];
- [inference];
- [design]: a choice made here.

Host checks are not console results.

## In short

- **The two discs** [count: games.json of the 426]: only two have more
  than 80 tracks.
  - Yamazaki (J, HDR-0050, V1.005) has 99 tracks: 95 HD audio, 1 LD
    audio. Its driver is MANATEE.
  - Rogue Spear (PAL, T45002D-05, V1.001) has 98 tracks: 94 HD audio,
    1 LD audio. Its driver is AUDIO64.
  - The next largest disc has 66 tracks.
- **Where the limit lives** [code]:
  - The limit is the CD music reader's map: 160 slots (`MAP160`). Every
    track takes a slot, and every file piece takes a slot. So 99 tracks
    with their audio need at least 198 slots.
  - K-UI reads the reader's capacity record (160) and maps the disc with
    its audio. That fails, so K-UI maps without audio. It then refuses
    with "This CD music reader's map cannot hold this game's audio files.
    Set CD music Off and Background loading Off"
    (`src/apps/games_retail.c`, about line 1922).
  - The owner's card of 6 December shows this refusal for Yamazaki
    [record: `cdda-data-word-round-2/console-2026-12-06/diagnostics-yamazaki.txt`].
  - The wire form and K-UI's map already go to 256 slots
    (`KUI_RETAIL_EXTENDED_MAP`) [code]. The narrow parts are the
    reader's map block and the capacity record's accepted values (128
    and 160).
- **The change** [design]: it changes both a reader and K-UI.
  - **The reader:** a new switch, `TOY_MAP_WIDE=1`, which gives the
    map 255 slots, the format's limit.
    - It is built as a separate file,
      `KUI/apps/games/retail-native-cdda-wide.kui`, from the standard CD
      music reader's recipe plus the switch.
    - The map grows in place in Test 103's page. The shared state moves
      up behind it. The auxiliary front page shrinks by 0x480 bytes.
  - **K-UI:** a CD music disc with more than 80 tracks takes the wide
    file. Discs on the Expendable and CART routes keep their readers.
    Every other disc keeps its route.
- **Accepted readers keep their bytes** [count]. With the prototype
  applied and the switch off, all three CD music readers rebuild to their
  delivered SHA-256:
  - standard `78b9fec622e6`;
  - Expendable `1ad3ccc4bb61`;
  - CART `be05b52800ec`.

  The reader-inputs digest moves, from `bd7bc294…` to `91812df7…` with
  the prototype. The build must rebuild the distribution's readers to
  show that they keep their bytes too (section 5). This step has not
  done so.
- **Room on the wide reader** [count], compared with `78b9fec622e6`:

  | Part | Change | Room left |
  |---|---|---|
  | Worker | No change | 3,200 bytes free |
  | Auxiliary main part | No change | 320 bytes free |
  | Auxiliary front page | 4,096 → 2,944 bytes (−1,152) | 708 free (1,860 before) |
  | Stage live end | +1,568 bytes, to `8CED96A8` | Below `8CF00000` |

  - The published word stays `FFA407FF`.
  - The cost in time is the cache: see 3.4. It is not measured.
- **Step 0** [count]:
  - 2 of 426 discs change answer: Yamazaki and Rogue Spear, from
    refused to fitting at the floor. All others keep their route.
  - A Yamazaki-shaped wire with 198, 215 or 255 slots: K-UI refuses to
    encode it at 160 and encodes it at 255. The standard stage refuses
    the wire. The wide stage decodes it, validates it and reads its last
    audio sector. 256 slots are refused.
- **Rogue Spear needs more than the map** (section 7). It needs the F-2
  direct-start row, which needs the owner's `RELEASE.BIN` and
  `GINSU.INI`. This round takes Yamazaki only.
- **Console:** one launch of Yamazaki. No control if the host checks
  hold (section 6).
- **No step needs max effort or the owner's go-ahead.** The one
  exception is the rejected option B (3.6).

## 0. The base, and what this rebases onto

The base is accepted [record:
[cdda-r3-merge-spec.md](cdda-r3-merge-spec.md) §8–9;
`docs/gui-lines.json`]:
- branch head `0d51bfe1`;
- K-UI `080868ab4032`;
- the standard CD music reader `78b9fec622e6` (380,096 bytes;
  SHA-256 `3d55f24f…cfcf84ec4`; payload CRC `cba66e0a`). Its recipe is
  `docs/evidence/cdda-stream-ports-round-1/build.sh` with the E1b line
  plus `TOY_EXIT_J=1 TOY_R3_ROWS=1`;
- the Expendable reader `1ad3ccc4bb61` (SHA-256 `4d968122…ec53c36`);
- the CART reader `be05b52800ec` (SHA-256 `7806f089…c397f5`).

K-UI picks a reader in this order: Expendable by the program's size and
CRC-32, then CART, otherwise the standard reader [code: lines 1300–1343].

Two other specs are being written at the same time: group E round 2,
and the group E exit study. If either lands a new standard reader or a
new K-UI first, rebase this round onto it. Rebasing is a medium-effort
amendment:
1. The wide reader becomes **that round's standard recipe plus
   `TOY_MAP_WIDE=1`**. Never pair the wide switch with an older recipe.
2. Measure the front page again. Any front-page code that round adds
   comes out of the 708 bytes left. If it no longer fits, stop and
   amend; do not shrink the map silently.
3. Merge the K-UI lines next to that round's lines in the CD music route
   block. Run `tools/check_gui_lines.py` again.
4. Rerun step 0's two scripts on the new tree.

**Maintenance cost** [design, for the owner]: every later
standard-reader round either rebuilds the wide file from its own recipe
plus the switch, or leaves the wide file frozen at its own build. A
frozen wide file misses later fixes to the standard reader.
Recommendation: rebuild it in each round that changes the standard
reader. This costs one more recipe build and one more byte record per
round.

## 1. The question and scope

**Question:** can a 255-slot map, in a separate reader picked only for
discs with more than 80 tracks, take Yamazaki to play with CD music?

**In scope:**
- the reader switch;
- the wide file;
- K-UI's route, admission and texts for that file;
- the records.

**Out of scope:**
- Rogue Spear's start (F-2);
- any other reader's code;
- a fragmented map on discs of 80 tracks or fewer (section 11).

## 2. The behaviour change

There is one behaviour: **a CD music disc with more than 80 tracks takes
a reader whose map has 255 slots.** It is delivered as two source
commits and one record commit, which are delivered only together
(section 4). The reader commit alone changes no delivered file. The
K-UI commit alone routes to a file that does not yet exist.

## 3. The rules

### 3.1 The format's limit [code]

- `struct kui_retail_manifest` has a 252-byte header and 12-byte slots.
  Tracks and pieces share the slots: track *i* is in slot *i*, and its
  pieces follow.
- A track's first piece is named by an 8-bit slot index, and the
  capacity record keeps the slot count in one byte. So the most is 255
  slots. 256 is refused at encode [count: `outputs/step0-wire.txt`].
- K-UI is built with `KUI_RETAIL_EXTENDED_MAP=1`, so its wire holds 256
  slots. Its encode, `kui_retail_manifest_encode_capacity`, accepts only
  the capacities ASYNC, CE, 128 and 160.

### 3.2 The reader: `TOY_MAP_WIDE=1` (commit 1)

The prototype is `evidence/cdda-track-map/prototype.diff`. The build
writes its own commit from it, with these points:

1. **The constant.** In `include/kui/native_map_capacity.h`, add
   `KUI_NATIVE_MAP_WIDE_SLOTS` 255 and a separate check that accepts a
   record of exactly 255 (working name
   `kui_native_map_capacity_wide`).
   - **Leave `kui_native_map_capacity` unchanged.** The prototype widened
     it. The build must not, so that the standard, Expendable, CART and
     Background routes keep refusing a 255 record.
2. **The map's size.** In `include/kui/retail_image.h`, under
   `KUI_NATIVE_BACKGROUND_MAP_WIDE`:
   - the wire and manifest slots are 255;
   - `KUI_RETAIL_ASYNC_SLOTS` is 255;
   - MAP160's static assert compares against the wide count.
3. **The layout.** In `include/kui/native_readahead_layout.h` and
   `include/kui/vmu_native_background.h`, under the switch and only
   inside the PAGE branch:
   - the map stays at `0x11000`;
   - `MAP_BYTES` = 252 + 12 × 255 = 3,312, rounded to 0xD00;
   - the shared state's `REGION_OFFSET` becomes `0x11D00` (0x760 bytes,
     ending at `0x12460`);
   - the front page shrinks to 0xB80 bytes and starts at `0x12480`;
   - the auxiliary header stays at `0x13000`;
   - the data arena stays at `0x18000`;
   - the worker's span stays at `0x11000`.
4. **A wide cache assert** in place of Test 103's.
   - The prototype only skipped Test 103's assert. The build must not
     leave it at that.
   - Keep `(DATA − WORKER) % 16384 == 4096`.
   - Replace "the shared state ends by WORKER + 4096" with these
     asserts:
     - the shared state ends at or below the front page's start;
     - `MAP_BYTES` ≤ the rounded map;
     - the front page plus the header gap is exactly 0x1000 bytes from
       `0x12000`.
5. **The capacity record.** `src/loader/retail_entry.S` writes version 1
   with 255 slots under the switch.
6. **The linker script.** Add `src/loader/toy_cdda_map_wide_aux.ld`, a
   copy of `toy_cdda_page_aux.ld` with `__native_ra_front_bytes = 0xB80`.
7. **The switch in `Makefile.vmu-native-toy-suite`**, after the PAGE
   block:
   - require `TOY_CDDA_PAGE=1`; refuse `TOY_CART_LEASE=1`;
   - pass `-DKUI_NATIVE_BACKGROUND_MAP_WIDE=1` to FLAGS, NATIVE_FLAGS
     and the residents;
   - replace `KUI_RETAIL_MANIFEST_SLOTS` in `LEGACY_FLAGS` with 255;
   - set `VMU_RESIDENT_MAP_SLOTS := 255`;
   - set the auxiliary layout to the wide script, the link base to
     `0x8c420480` and the span to `0x7b80`;
   - **list the switch in `toy-suite-config`** (the prototype did not);
   - add a wide case to `tests/test_toy_cdda_page_layout.py`.
8. **No other source changes.** The card reader
   (`toy_cdda_aux_card.inc`) and the front-page loader
   (`vmu_native_readahead_stage.inc`) are already bounded by the
   manifest's slots and by `front` [code].

Every edit is inside `#if KUI_NATIVE_BACKGROUND_MAP_WIDE` or in a new
file. So the readers built without the switch keep their bytes by
construction [code]. This was shown for the three CD music readers
[count: `outputs/switch-off.txt`].

### 3.3 K-UI: the wide route (commit 2)

1. **The encode.** In `src/core/retail_image.c`, the code compiled only
   under `KUI_RETAIL_MANIFEST_CAPACITY` (K-UI's objects only),
   `kui_retail_manifest_encode_capacity` also accepts
   `KUI_NATIVE_MAP_WIDE_SLOTS`.
2. **The path.** In `include/kui/native_background_route.h`, add
   `KUI_GAMES_RETAIL_NATIVE_CDDA_WIDE_PACKAGE`
   `"0:/KUI/apps/games/retail-native-cdda-wide.kui"`.
3. **The route.** In `src/apps/games_retail.c`, after the Expendable
   and CART checks:
   - if neither applies and `image->count > 80`, set `cdda_wide` (name
     80 as `KUI_NATIVE_MAP_WIDE_TRACKS`) and take the wide path;
   - log "CD music: this disc has N tracks; it takes the wide-map CD
     music reader".
4. **The admission.** The standard reader's admission (lines
   1457–1463) with one difference: the slots come from
   `kui_native_map_capacity_wide`, which must be exactly 255.
   - A standard file at the wide path is refused.
   - A wide file at the standard path is refused too, because
     `kui_native_map_capacity` reads 0 for it.
   - Lease and card emulation checks are unchanged.
5. **The texts.**
   - The wide route's missing-file text names
     `KUI/apps/games/retail-native-cdda-wide.kui`, and so does its
     refused-file text, with the same form as the other three.
   - The audio refusal on the wide route names the 255 slots: "This CD
     music reader's map (255 slots) cannot hold this game's audio
     files. Copy the game's files again, or set CD music Off and
     Background loading Off".
   - Log the needed slot count only if the existing mapping pass
     already has it. Do not add a pass.
6. **Unchanged:**
   - discs with 80 tracks or fewer;
   - the Expendable and CART routes;
   - CD music Off;
   - the Background, Standard and Windows CE routes.

   The repeat record's key holds the package build, so the wide file
   needs no new key text [code: `games_native_repeat.inc`].
7. **Host cases** in `tests/test_games_native_cdda_route.py` and its
   `.c`:
   - 99 tracks take the wide path;
   - 80 tracks take the standard path;
   - an Expendable or CART program with 99 tracks keeps its reader;
   - a 255 record is refused at the standard path;
   - a 160 record is refused at the wide path;
   - encode at 255 succeeds and at 256 fails.

### 3.4 The cache (cost in time only) [inference]

Test 103 placed the map and the shared state on cache lines no other
hot data uses [record: [cdda-background-test-103.md](cdda-background-test-103.md),
"Cache lines"]. In the wide layout, measured from the arena within
16 KiB:
- the map covers 0x3000–0x3CF0, and the shared state covers 0x3D00–0x4460;
- the shared state's tail wraps onto 0x0000–0x0460. Those lines are the
  first block buffer and the start of the tables;
- map slots 160 and above fall on the auxiliary stack's and the stream
  state's lines. Yamazaki's last slot, about 214, is near 0x3B04;
- the front page's code moves to 0x0480–0x0D3C.

This shares cache lines. It does not share memory. It can cost time on
the wide reader only, and only for discs over 80 tracks.
- **Not measured.** The console run shows it as dry rings or underruns.
  If it does, the fix is a later layout study, not this round.

### 3.5 What stays the same

- Every accepted reader's bytes, which section 5 must show.
- The worker, its span and its stack.
- The data arena and the lease.
- The published word.
- K-UI's stage window (the stage's live end stays below `8CF00000`).
- Every disc with 80 tracks or fewer.

### 3.6 Options weighed [design]

| Option | What | Cost | Verdict |
|---|---|---|---|
| **A, narrow** (this spec) | A separate wide file for discs over 80 tracks | One more reader recipe; front page −1,152; cache sharing on that reader only | Recommended |
| B | The worker's end moves down by 0x480. The shared state and the front page stay put | Worker room 3,200 → 2,048; a worker span below a page has no precedent; the passive span constants, three static asserts and `performance.ld` change | Not recommended. Its sub-page worker span has no precedent, so it would need a **max** spec and the owner's go-ahead |
| C, broad | The wide map in the standard reader itself | Moves the standard reader's bytes for every CD music game; needs a control (Re-Volt US); the cache cost reaches every game | Offered only as a cost |

**Slots: 255 or 240** [count, for the owner]:

| Slots | Front page free | Stage live end | Spare for Yamazaki at the floor | With the owner's 17 data pieces |
|---|---|---|---|---|
| 255 | 708 | `8CED96A8` | 57 | 40 |
| 240 | 900 | `8CED9588` | 42 | 25 |

Recommendation: 255, the format's limit. How fragmented the owner's
audio files are on the card is not known.

## 4. Commits

One behaviour change, delivered only together:
1. **The reader switch** (3.2). Its host case is the wide case in
   `test_toy_cdda_page_layout.py`. With the switch off, every recipe's
   bytes are unchanged.
2. **K-UI's wide route** (3.3), with its host cases.
3. **The reader-inputs record.** `config/distribution.json`'s
   `reader_inputs_sha256` gets the new digest. This is done only after
   check 3 below shows every distribution reader at its recorded bytes.
   No module hash changes.

Then evidence and documents, in a separate commit: the evidence folder
and the delivery record.

## 5. The build's host checks

These and no more.
1. **The base.** The three CD music readers rebuild from the merged head
   to their delivered SHA-256 values, with the switch off. This step has
   done so once with the prototype [count: `outputs/switch-off.txt`].
2. **The wide reader**, from the standard recipe plus `TOY_MAP_WIDE=1`
   and its own build label:
   - the build's VGA check passes;
   - `make test-game-vga` passes;
   - the capacity record reads 255;
   - the word reads `FFA407FF`;
   - the room is as in "In short", within ±16 bytes, or explained.
3. **Every accepted reader keeps its bytes** (the reader-inputs digest
   moves):
   - `python3 tools/rebuild_distribution_wince.py`: all 24 Windows CE
     readers byte for byte;
   - the native distribution readers by their recorded recipes
     ([distribution-maintenance.md](distribution-maintenance.md));
   - then `--print-reader-inputs` into commit 3.

   Any byte change is a stop.
4. **Test 103's page tests on the wide build:**
   - `test_toy_cdda_page_layout.py`, with its wide case;
   - the relocation test at four lease addresses: the auxiliary lines
     must show the front page at `…480` and 2,235 bytes used.
   - The relocation test's worker part and `toy-wire-linked-check`
     already stop at the base, at the same lines
     [count: `outputs/relocate.txt`]. Record them as pre-existing on
     both builds. Do not fix them in this round.
5. **Step 0 again on the build's tree:**
   - `step0_counts.py`: 2 of 426 discs change;
   - `step0_wire.sh`: the table in section 8.
   - If the game bundle (`B2_CORPUS`) is on the machine, also run the
     program-level launch check over the 426
     (`cdda-group-e-round-1b-port/step0b.sh` with the wide file as
     `MODULE_OVERRIDE`). Every answer must equal
     `cdda-r3-merge/outputs/step0-merged.jsonl`. If the bundle is
     absent, say so.
6. **K-UI:**
   - `python3 tools/check_gui_lines.py` first; merge any line it names;
   - then the K-UI build;
   - `runtime_package verify`;
   - `--verify-gui` against the staged software, with the wide file
     staged;
   - `make test-shared-game-launch`, which includes the CD music route
     test with section 3.3's cases;
   - `make test-games-native-cdda-route` with `CDDA_READER_MODULE` set
     to the standard file, and once more with the wide file on its
     path;
   - the handoff unchanged.
7. **K-UI's room.** Record its code and read-only growth. If it crosses
   an 8 KiB step, apply round 3's crossing rule. The stop rule is K-UI
   code +1 KiB or read-only +512 bytes.

One independent read of commits 1 and 2.

## 6. The console test

**Delivery:** a manual-copy ZIP, named in America/Chicago time with the
builds, for example
`KUI-CD-Music-Track-Map-<DDMMMYYYY>-<HHMM>-CST-<K-UI build>-<wide build>.zip`.

It holds:
- `KUI/boot.kui` and `KUI/runtime.kui`: the new K-UI, identical;
- `KUI/apps/games/retail-native-cdda-wide.kui`: new;
- `KUI/apps/games/retail-native-cdda.kui`: `78b9fec622e6`, retained,
  exact bytes;
- the Expendable and CART files, retained, exact bytes;
- `CONTROL/KUI/` with `080868ab4032`, to go back;
- `README.txt`, `INVENTORY.json`, `SHA256SUMS.txt`.

Record the K-UI as `installed` in `docs/gui-lines.json`.

**Settings:** CD music On, Background loading New (X), Virtual VMU Off,
RAM patches Off. Do a cold CD boot from the copied root (not Restart
K-UI). The owner confirms the Diagnostics page's first line names the
new K-UI.

| Run | Disc | Program | Before | Look for |
|---|---|---|---|---|
| 1 | Yamazaki (J, HDR-0050, V1.005) | `1ST_READ.BIN`, 911,140 bytes, SHA-256 `54361edb…7943c`. The build takes its CRC-32 from the corpus or a report; it is not recorded | K-UI refused it ("map cannot hold this game's audio files") | No refusal; the log names the wide file, its build and payload CRC, and the map's slot count; the game starts with music; then play a while, with the rings and underruns from the report |

- **One launch.** No repeat.
- **No control** if checks 3, 5 and 6 hold. They show every other
  program's route, record and reader bytes unchanged. AGENTS.md accepts
  host checks for a change that reaches only named programs.
- **One control only if a host check cannot be run** (for example, the
  program-level step 0 without the bundle). Use Re-Volt US, the last
  accepted standard-reader run, because K-UI's CD music route code
  changes.
- **Bring back:** `KUI/SURVEY/STREAM.TXT`, the launch timing, the
  Diagnostics card.
- **Note:** Yamazaki's program has never run on the CD music reader on
  the console. A stop may have nothing to do with the map. Read the page
  first.

| Result | Meaning |
|---|---|
| Plays with music | Accept the wide reader for Yamazaki |
| Still refused, same text | The wrong K-UI ran, or the file was not copied. Check the Diagnostics line and the log's path |
| Refused, naming 255 slots | The card's audio pieces exceed 255. Copy the files again and retry |
| Music with dry rings or underruns | The cache cost (3.4). Record it. A layout study comes next, not a fix in place |
| A page at the start or in play | Read the page's fields. If the page names the failing check, the diagnosis is high effort; if it does not, max |
| Hangs in play with no page | Read [lease-starves-pool.md](lease-starves-pool.md) first |

## 7. Rogue Spear's remaining needs

After this round, Rogue Spear still needs these steps. The wide reader
is needed but is not enough.
1. **The F-2 direct-start row**
   ([cdda-f2-handover-spec.md](cdda-f2-handover-spec.md) §6).
   - Its `1ST_READ.BIN` is a 169,120-byte launcher that hands over to
     `RELEASE.BIN` (3,215,524 bytes) [record].
   - Neither the launcher's target nor `GINSU.INI` is on hand. The owner
     must send `RELEASE.BIN` and `GINSU.INI` with the bundle helper.
2. **The F-2 review items** on those files, numbers 1 to 9: identity,
   GINSU.INI, the game file in the root, K-UI's launch check, what the
   launcher passes, PAL screens, heap restarts in play, the sound
   driver, further hand-overs.
3. **K-UI's launch check on `RELEASE.BIN`** for the CD music reader. Its
   heap may need a reader row [inference].
4. **AUDIO64** is a listed driver family. Whether this program's
   driver matches is not checked.
5. Then it routes to the wide reader. Its floor is 196 slots, leaving 59
   spare at 255 [count].

The model table in the F-2 spec gives each step its effort. Rogue
Spear's review is high effort once the files arrive.

## 8. Step 0 (done here)

[count; tree `32cff4f0` with the prototype; files in
`evidence/cdda-track-map/outputs/`]

| Run | Result | File |
|---|---|---|
| The 426 by track count, 255 slots | 2 routed wide (Rogue Spear 98, Yamazaki 99); 2 answers change; the largest disc left on the standard reader has 66 tracks (floor 132 of 160) | `step0-counts.txt/.tsv` |
| The same, 240 slots | The same routes; spare 44 and 42 | `step0-counts-240.*` |
| Wire, 99 tracks + 0 / 17 / 57 pieces (198 / 215 / 255 slots) | K-UI encode: refused at 160, accepted at 255; the standard stage refuses; the wide stage decodes, validates and reads the last audio sector | `step0-wire.txt` |
| Wire, 256 slots | Refused at encode | `step0-wire.txt` |
| Switch off, three CD music readers | Equal to delivered | `switch-off.txt` |
| Room, 255 and 240 | As in "In short" and 3.6 | `room.txt`, `room-240.txt` |
| Relocation, four leases | Auxiliary part passes with the front page at `…480`; worker part stops at a line that also stops at the base | `relocate.txt` |
| Reader-inputs digest | Moves (`bd7bc294…` → `91812df7…`) | `reader-inputs.txt` |

The program-level launch check over the 426 was not run: the game bundle
is not on this machine. That check reads only the published word and the
lease, and neither changes, so no answer is expected to change
[inference].

## 9. Not established

- Any console behaviour.
- How fragmented the owner's Yamazaki audio files are on the card. The
  data pieces are known (T01 1, T03 2, T99 17 [record]); the audio
  pieces are not.
- The cache cost in time (3.4).
- Whether Yamazaki's program runs on the CD music reader at all. Its
  launch check is READY at R3 [record: `step0-merged.jsonl`], but it has
  never run on the console.
- The program-level step 0 with the wide file (no bundle here).
- The Windows CE and native distribution rebuilds (check 3). They are
  not run in this step.
- K-UI's room for commit 2. Not built here; the estimate is under
  1 KiB of code.
- The relocation test's worker part and the linked check. Both stop at
  the base. The cause recorded is the test's fixed 0xC00 worker stack
  and a stale caller list [inference]. Neither was studied.
- Everything about Rogue Spear past its track count.

## 10. Model and effort

These follow the owner's 14 December calibration.

| Step | Effort | Ultracode |
|---|---|---|
| This spec (it reuses MAP160's capacity record and Test 103's page layout) | high | off |
| The build from this spec (commits 1 to 3, the checks, the ZIP) | high | off |
| The independent read | high | off |
| A rebase onto group E round 2 or the exit study (section 0) | medium | off |
| Step 0 reruns, packaging, recording the result | medium | off |
| A console stop whose page names the failing check | high | off |
| A stop whose cause the page does not show | max | off |
| Rogue Spear's F-2 review, once the files arrive | high | off |

No step needs the strongest model. Only option B, if the owner chooses
it, would need a max spec and the owner's go-ahead.

## 11. Decisions for the owner

1. 255 or 240 slots. The recommendation is 255.
2. A separate wide file (A, recommended), or the wide map in the
   standard reader (C, moves every game's reader bytes).
3. Whether to rebuild the wide file in each later standard-reader
   round, or keep it frozen.
4. Whether to run check 3's full distribution rebuild (24 Windows CE
   readers and the native readers). It is needed to update the
   reader-inputs digest.
5. Whether to send Rogue Spear's `RELEASE.BIN` and `GINSU.INI`.
6. Later, not in this round: whether a disc of 80 tracks or fewer whose
   map is full only because of fragmentation should also take the wide
   file. No such disc is known.

## 12. Working names

| Name | Meaning |
|---|---|
| `TOY_MAP_WIDE` | The reader recipe's switch |
| `KUI_NATIVE_BACKGROUND_MAP_WIDE` | Its compiler define |
| `KUI_NATIVE_MAP_WIDE_SLOTS` | 255 |
| `KUI_NATIVE_MAP_WIDE_TRACKS` | 80: more than this takes the wide file |
| `kui_native_map_capacity_wide` | The wide route's capacity check |
| `retail-native-cdda-wide.kui` | The wide file |
