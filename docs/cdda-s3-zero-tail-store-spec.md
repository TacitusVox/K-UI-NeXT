<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Spec: fix S3, K-UI stores zero-tail records under a key the next launch asks for

Written 15 December 2026 (CST), from the round 3 console diagnosis
([diagnosis.md](evidence/cdda-f1-later-round-3/console-2026-12-14/diagnosis.md),
sections 2.1 and 3.2, row S3). **Not built. Not run on a console.** For a
build at high effort, after S2
([cdda-s2-prefix-sha-spec.md](cdda-s2-prefix-sha-spec.md)) has its console
result. The evidence is in
[`evidence/cdda-s3-zero-tail-store-spec/`](evidence/cdda-s3-zero-tail-store-spec/README.md).
It follows the S1 spec ([cdda-s1-zero-tail-cache-spec.md](cdda-s1-zero-tail-cache-spec.md))
in form.

Tags as in the S2 spec: [code] this repository's source at `04cab01c`
(K-UI `24e67e824a4c`'s sources); [record]; [console]; [count]; [estimate];
[inference]; [design].

## In short

- **The cost** [code; the diagnosis 2.1, round 1 spec 3.5]. K-UI never
  stores a zero-tail program's record (`games_native_cache.inc:913`,
  `&& !tail_row`). Reason: row records are asked for by the whole file's
  SHA-256, and a zero-tail row lists the prefix's. So every launch of the
  six zero-tail programs, first or repeat, runs the extent proof, the
  zero-tail check, the prefix hash and SDK discovery again: about 6 to 12
  s [estimate].
- **The change** [design]. One behaviour change, in K-UI only, under a new
  switch `KUI_NATIVE_ZERO_TAIL_STORE` (Makefile.dc variable
  `GUI_ZERO_TAIL_STORE ?= 1`):
  - **Store.** A zero-tail row record is stored under a key of its own,
    the *tail key*: SHA-256 of a new domain text, then the row key the
    record would have (3.2).
  - **Ask.** A launch whose file is the size of a zero-tail row's whole
    file asks for those tail keys first (3.3).
  - **Use.** A record read there is used only if it names a listed row's
    prefix, shorter than the file.
- **The key** (3.2): `SHA-256("K-UI zero-tail row record 1\0" ‖ row_key)`,
  where `row_key` is today's row key for the whole file (data-word proof,
  start-up pool row, its layout rule; whole-file SHA-256, reader build,
  identity words).
- **Older K-UI is safe** (3.5) [code, count]: every key any K-UI computes
  starts with the 37 bytes `"K-UI complete native reader proof v1\0"`. The
  tail key starts with another text, so no older K-UI ever asks for a tail
  key's file. Host run: the base K-UI and S2's K-UI, given S3's card, never
  ask for one and launch all 426 as they do on their own card.
- **No other record moves** (3.6) [code, count]: the store change is inside
  `tail_row`, and the lookup change is only for files the size of a row's
  whole file. Host run: the 420 other programs are equal in every field of
  two launches, including the key stored and every name asked.
- **Step 0, run on the host** (section 7):
  - switch off gives K-UI `24e67e824a4c`'s bytes;
  - the 426 answers are unchanged;
  - the stored record round-trips: each of the six repeats is a hit, with
    no build, the same record and the same lines;
  - older-K-UI safety holds.
- **Saving** [estimate]: on every repeat launch of a zero-tail program,
  4.6 to 10.0 s over S2's K-UI (6.1 to 11.6 s over `24e67e824a4c`). A first
  launch adds up to five card lookups that miss, and one record write.
- **Room** [count]: K-UI's code grows by 1,088 bytes (S3 alone) and the
  read-only data by 48. Built alone on `24e67e824a4c` it crosses
  `8C21E000` once, under round 3's rule. Built on S2 it adds 1,088 bytes of
  code in the crossed layout's slot.
- **Console** (section 9): the same three games, first and repeat launches,
  on S2's K-UI (CONTROL) and then on S3's; marks M0 and M1. Two controls:
  F1 Racing Championship on S3, and Dave Mirra PAL back on CONTROL with
  the stored zero-tail record on the card.
- **Estimate**: one build at high effort, one console round, 0 or 1 fix
  round.

## 1. Baseline and scope

- **Built from:** the accepted S2 K-UI (S2 spec 12: two rounds, S2 first).
  Through round 2b's rebase (section 13), that K-UI sits on round 2b's.
  Step 0 for this spec was run on `24e67e824a4c` with S3 alone and with S2
  and S3 together, and it holds on both.
- **Kept as it is:** every reader; the record format (key, seal, 1,024-byte
  wire; 1,088 bytes); the GMCACHE folder and path form; every key K-UI
  computes today; the delivered native candidate `f8807cb16561`.
- **Conditions before commit 1:**
  1. The owner approves this spec (section 11).
  2. S2's console result is accepted.
  3. Section 13's amendment (rebase on S2's K-UI, and round 2b's if it is
     delivered).
  4. Verify remote Main and run `tools/check_gui_lines.py` (as in S2).
  5. The build's step 0 (section 7).
- **In scope:** the tail key (3.2), the lookup (3.3), the store (3.4), the
  switch (3.7), host tests (section 6).
- **Not in scope:** the record format; records of any other kind; the
  extent proof, the zero-tail check and discovery themselves; S1, S2 and
  S4; every reader; menus, start-up, branding, the updater.
- **By the owner's standing request of 5 December:** the build's step 0
  and the checks in section 7, and no more. One independent read.

## 2. The behaviour change

| Launch | Today (S2's K-UI) | With S3 |
|---|---|---|
| A zero-tail program, first launch on a card | Asks 12 names that miss; extent proof, zero-tail check, cut, discovery; stores nothing | Asks 5 tail names first (3 without layout rules D3, D4), then the same 12; the same build; stores one record under its tail key |
| A zero-tail program, repeat launch | The same as its first launch | Asks one tail name, hits; replays the record (prefix digest from the marks); logs "reviewed zero tail" and "reused proof"; skips extent, zero-tail check, cut and discovery |
| A file the size of a zero-tail row's whole file that is not that file | Today's lookups | Up to five more names asked, which miss (the key binds the whole file's SHA-256); then today's lookups |
| Every other file | Today's lookups and store | Unchanged |

[code; count: `outputs/compare-s3.txt`]

## 3. The design

### 3.1 Why a key of its own

[code: `games_native_cache.inc:455-583`, `:906-955`;
`games_native_repeat.inc:45-140`; round 1 spec 3.5]
- Each stored record has the key K-UI asks for. A row record is asked for
  only when the whole file's SHA-256 is a listed row's image
  (`row_image`). A zero-tail row lists the prefix's SHA-256, which K-UI
  knows only after the extent proof and the cut. That is too late for the
  lookup, which runs first so that a hit skips them.
- Storing the record under today's row key would be wrong: no K-UI asks
  for it, and if a later row table listed the whole file, that row's
  values would not match the record. Storing it under today's ordinary
  keys (repeat_key, proof_key) would be unsafe. An older K-UI asks for
  those keys and would replay a prefix record with no zero-tail row, its
  reader admission or its proof.
- So the record goes under a key that only a K-UI with S3 computes. That
  K-UI asks for it by what it knows before the proof: the file's size and
  SHA-256, the reader and the identity words.

### 3.2 The key

[design] In `src/apps/games_native_repeat.inc`, under the switch:

```c
static void native_repeat_tail_key(uint8_t key[32],const uint8_t row_key[32]) {
    static const char domain[]="K-UI zero-tail row record 1";
    struct kui_sha256 hash;kui_sha256_init(&hash);
    kui_sha256_update(&hash,domain,sizeof(domain));
    kui_sha256_update(&hash,row_key,32u);
    kui_sha256_digest(&hash,key);
}
```

- `row_key` = `native_repeat_key(row_key, image_hash, map, package, dual,
  /*proof*/true, /*start_row*/true, layout_rule, /*heap_v201*/false)`.
  This is exactly the key a row record gets today
  (`games_native_cache.inc:921`), so the tail key binds all of it:
  - the data-word proof text;
  - the layout rule's text;
  - "start-up pool row 1" (the table's version);
  - "CART lease route 1" on that route;
  - the whole file's SHA-256;
  - the reader's 32-byte build;
  - the identity words: detector epoch, file size, load address, transport,
    reader, dual lease, payload bytes, memory bytes, payload CRC32.
- The domain text, 28 bytes with its NUL, is new. It names a zero-tail row
  record, with version 1. A later change to what such a record means
  raises that number.
- `#error` unless `NATIVE_REPEAT_HEAP_V201` and `KUI_NATIVE_ZERO_TAIL`
  (the row key's form, and the rows).
- The file is `0:/KUI/GMCACHE/<tail key hex>.nvr`, in the same format.
  Its seal covers the tail key and the wire.

### 3.3 The lookup

[design] In `native_cache_prepare_repeat`, after the row-key reads and
before the ordinary reads (prototype: `s3-proto.patch`):

```c
const bool tail_image=zero_tail && !row_image && kui_vmu_native_heap_start_row_whole(map->boot_bytes);
static const uint32_t tail_rules[]={0u,D2,D1,D3,D4};
for(unsigned r=0;tail_image && !hit && r<(layout_unaligned?5u:3u);r++) {
    native_repeat_key(row_key,image_hash,map,package,dual,true,true,tail_rules[r],false);
    native_repeat_tail_key(tail_key,row_key);
    if(native_repeat_read(repeat,tail_key,boot,map,package,dual,&image_marks,image_hash,work) &&
       work->resolution.driver.image_bytes<map->boot_bytes &&
       kui_vmu_native_heap_start_row_image(work->resolution.driver.image_sha256,
           work->resolution.driver.image_bytes)) {
        proof=hit=tail_row=true;layout_rule=tail_rules[r];
    }
}
if(!row_image && !hit)
    hit=native_repeat_read(repeat,repeat_key,...);   /* today's reads follow */
```

- **Asked only where a zero-tail row can apply:** `zero_tail` (the rows
  allowed, the withdraw value, a reader with bit 26), and the file's size
  is one of the six rows' whole sizes. The new function
  `kui_vmu_native_heap_start_row_whole(size_t n)` in
  `vmu_native_heap.c` returns whether any row's `whole` is `n`.
- **The rules in today's order:** none first, then D2, D1, and D3 and D4
  where the reader may use them (`layout_unaligned`). This is the order of
  the row-key reads.
- **What `native_repeat_read` already checks** [code,
  `games_native_repeat.inc:173-189`]: the file's key; the seal; the wire's
  configuration and digest; the record's executable within the file; the
  load address; the arena and lease rules. It replays the record against
  the prefix digest, taken from the whole-file pass's marks (at most 64
  KiB more hashing). `kui_vmu_native_resolution_cache_replay_hashed` checks
  that the digest equals the record's and checks the SDK roles.
- **What S3 adds before it uses the record:**
  - the record's executable is shorter than the file;
  - its SHA-256 and size are a listed row's image (the row table K-UI is
    running now).
  A record whose row was removed or changed is not used. A change to a
  listed row's values raises "start-up pool row 1" and so changes the key.
- **On a hit:** K-UI logs the first launch's line "Native reader: reviewed
  zero tail; executable %u of %u bytes", then today's "reused proof".
  `tail_row` is set, as after the cut. The admission continues at `admit`,
  as for any hit.
- **The zero-tail check is not run again on a hit** [inference]. The tail
  key binds the whole file's SHA-256, so the tail is the same bytes the
  check passed when the record was stored. The extent proof likewise: the
  record holds the proved prefix of that same file.

### 3.4 The store

[design] At `admit`:
- `&& !tail_row` becomes `&& !(tail_row && !start_row)`. A zero-tail
  launch is stored only as a row record, which is the only kind the
  lookup asks for.
- After today's key choice (`start_row` gives `row_key` with the record's
  layout rule), under the switch:
  `if(tail_row){native_repeat_tail_key(tail_key,row_key);memcpy(repeat->key,tail_key,32u);}`
- Everything else is today's: the record is written after the launch's
  sources are closed (`native_repeat_publish`); it is read back and
  checked; a failure is a cold repeat launch, never a launch failure.

### 3.5 Why an older K-UI cannot replay it

[code; count: `outputs/keys.txt`, `outputs/compare-s3.txt` part 3]
1. **No older K-UI asks for the file.** GMCACHE was added in `234f6788`
   (20 November 2026). All ten versions of `games_native_repeat.inc`
   since then, and the file at all 34 branch heads that hold it (of 150),
   begin every key's hash with the 37 bytes
   `"K-UI complete native reader proof v1\0"`. The tail key's hash begins
   with `"K-UI zero-tail row record 1\0"`; the two differ at byte 5. An
   older K-UI asks only for names that are such a key's hex. It would need
   a SHA-256 collision to name the tail file.
2. **A K-UI that does ask also checks.** A K-UI with S3 reads a tail file
   only under a key it computed from this file, this reader and the rows
   it holds. It then uses the record only for a listed row's prefix
   (3.3).
3. **Host run, both older K-UI:**
   - The base K-UI was run on the card that S3's K-UI had left (193
     programs with records). Every one of the 426 first launches was equal
     to that K-UI's own repeat launch. None of the six tail files was
     asked for. The six zero-tail programs were rebuilt with 12 names
     asked, as before.
   - S2's K-UI on S2+S3's card: the same.
4. **The way back on the console** is C2 (section 9).

### 3.6 Why no other record's storage or lookup changes

[code; count: `outputs/compare-s3.txt` parts 1 and 2, `outputs/route426.txt`]
- **Store:** the new condition differs from today's only when `tail_row`
  is set, and the new key line runs only when `tail_row` is set. `tail_row`
  is set only by the cut or by a tail hit.
- **Lookup:** the new reads run only when `tail_image` holds. Today's
  reads run as before when there was no tail hit (`!row_image && !hit`
  equals today's `!row_image` when `hit` is false, and nothing above sets
  it outside the row-key branch).
- **Host run (two launches of each of the 426 on one card):** the 420
  programs that are not zero-tail rows are equal in every field of both
  launches: the result, the record, the hit, the builds, the SHA-256
  bytes, the digest and count of names asked, and the key stored. The
  same holds against S2's K-UI.
- **Route E with A1's fixture:** 0 of 426 rows differ. Its fixture answers
  "not listed" for an original's row image, so it cannot store a row
  record; the two-launch fixture uses the real table (`make_fixture.py`).

### 3.7 The switch

- `Makefile.dc`: `GUI_ZERO_TAIL_STORE ?= 1`; with 1,
  `-DKUI_NATIVE_ZERO_TAIL_STORE=1` on `vmu_native_heap.o` and
  `games_retail.o`; 0 adds nothing; any other value is an error. Built by
  `tools/build_distribution_gui.sh` with no new argument.
- `include/kui/vmu_native_heap.h` declares
  `kui_vmu_native_heap_start_row_whole` under the switch.
  `vmu_native_heap.c` has an `#error` if the switch is set without
  `KUI_NATIVE_ZERO_TAIL`.
- `tests/test_games_native_witness.py`: the switch appears only on that
  line, for those two K-UI objects, in no reader recipe.

## 4. Reach

[code, count]
- **K-UI routes:** the same as S2's. Only `native_cache_prepare_repeat`
  with `zero_tail`: the launcher's native check
  (`games_retail.c:2065`), Virtual VMU Off, a reader with bit 26.
  - Only the CD music reader `75805fbde542` publishes bit 26 (word
    `0xFF8003FF`). The CART lease reader `be05b52800ec` does not
    (`0xE00001FF`).
  - The owner cache (`allow_persistent_cache`) neither asks nor stores.
  - Standard, the duals, physical disc, Windows CE, Smash, the updater and
    the menus are not reached.
- **Programs:** the six zero-tail rows. Any other file of exactly one of
  their six whole sizes asks up to five more names; none of the other 420
  in the corpus does.
- **The card:** one more file per zero-tail program, per reader build and
  per identity (1,088 bytes). Records of an earlier reader build stay on
  the card unread, as every record does today.
- **Readers:** none changes. The header and `vmu_native_heap.c` are reader
  inputs, so the reader-inputs record is updated (commit 2) and the readers
  are rebuilt equal (check 7).

## 5. The saving

[estimate: `outputs/bounds.txt`, from the diagnosis's rates: discovery
1.189 ms per KiB (2.509 for one file), SHA-256 0.462 ms per KiB, zero-tail
check about 0.7 s, extent proof about 71 ms per 2.3 MB; a hit's replay
57 to 155 ms]

| Program | Saved on a repeat launch, over S2's K-UI | Over `24e67e824a4c` |
|---|---|---|
| Star Wars Demolition PAL / US | 4.9 to 9.8 s | 6.6 to 11.4 s |
| Vigilante 8 PAL / US | 4.6 to 9.1 s | 6.1 to 10.6 s |
| Dave Mirra PAL | 5.0 to 9.8 s | 6.6 to 11.5 s |
| Dave Mirra US | 5.0 to 10.0 s | 6.7 to 11.6 s |

- On the screen: K-UI to the bootstrap (M1 − M0) on a repeat launch. The
  bootstrap to the game (M4 − M1) does not change.
- A first launch costs up to five card lookups that miss, and one record
  write and read-back. Not measured: a few tens of ms [estimate].
- With S3, a repeat launch hashes the whole file plus at most 64 KiB, with
  or without S2 [count]. S2 then still saves its 1.5 to 1.7 s on each first
  launch.
- One f8807cb-cohort replay took 2,057 ms. If a replay costs that much on
  these programs, the saving is smaller by about 2 s.

## 6. Commits

1. **S3:** 3.2, 3.3, 3.4, 3.7, with host tests (below).
2. **The reader-inputs record** (`config/distribution.json`), after check
   7. No source change.

Then the evidence and delivery records in docs-only commits, and
`docs/gui-lines.json`'s `installed`.

**Host tests** [design], in `tests/test_games_native_cache.c` under the
switch:
1. **Round trip:** a zero-tail fixture's first launch stores one record
   under the tail key and no other key. Its repeat launch hits with no
   build, logs "reviewed zero tail", and admits the same record.
2. **Older K-UI:** the same card with the switch off (a second object of
   the same fixture) asks no tail name and rebuilds.
3. **Refusals:** a tail-key record whose executable is the whole file, or
   whose prefix is not a listed row, or whose seal or key is wrong, is not
   used; the launch rebuilds and stores again.
4. **Same size, other file:** a file of a row's whole size with another
   SHA-256 asks the tail names, misses, and continues as today.
5. **Other programs:** an ordinary stored-record hit asks exactly today's
   names.

Also: `tests/run_native_exit_rules.sh`'s states with the switch, and the
witness statement (3.7). Known failures at the base, if any, fail the
same way; no other test fails.

## 7. Checks for the build

These and no more.

**Step 0** (host, before commit 1; done for this spec,
`outputs/switch-off.txt`): rebuild the base K-UI (S2's, through section
13) from the merged head with the S2 spec's `kui_build.sh`; its bytes must
match. **Stop rule:** if they differ, stop and ask.

1. **Switch off** (the deciding check): `GUI_ZERO_TAIL_STORE=0` gives the
   base K-UI's bytes exactly. (Spec step 0: on `24e67e824a4c`, S3 off gives
   `ffe0156e…`, S3 on `de055e9a…`; S2 and S3 both off give `ffe0156e…`,
   both on `b6ebcf34…`.)
2. **The switch's reach:** the flag on exactly `vmu_native_heap.c` and
   `games_retail.c` in the compile receipt.
3. **Host cases:** section 6's.
4. **The 426 answers, unchanged:** A1's `check4.sh` configuration with
   `EXTRA_DEF=-DKUI_NATIVE_ZERO_TAIL_STORE=1` (and S2's flag) and the reader
   `75805fbde542`: equal to A1's `check4-route-E-a1.jsonl` (or round 2b's
   after the amendment). (Spec step 0: 0 rows differ, `outputs/route426.txt`.)
5. **Round trip and other programs:** `s23_run.sh` with `DUMP` on the 426
   with the base tree and the commit's tree, then `compare_s3.py`:
   - the 420 others equal in every field of both launches;
   - each of the six stores one record under a distinct tail key, and its
     repeat launch hits with no build, the same record and the same lines.
   (Spec step 0: as stated, `outputs/compare-s3.txt` parts 1 and 2.)
6. **Older K-UI:** `s23_run.sh` with the base tree and `PRELOAD` set to
   check 5's card. Every first launch must equal the base's own repeat
   launch, and no tail name may be asked. (Spec step 0: part 3.)
7. **Readers keep their bytes:** A1's `check5.sh` and the two readers
   rebuilt equal, as in the S2 spec, check 7.
8. **Room**, within section 8's stop rule.
9. **The K-UI delivery checks**, as in S2's check 8 (round 3's `gui.sh`).
   Also `--verify-gui` and the route-packaged test with the actual CD music
   and CART lease readers.
10. **gui-lines:** `python3 tools/check_gui_lines.py` before the build
    and before packaging.

One independent read of commit 1. Its focus is 3.5 and 3.6.

## 8. Room

[count: `outputs/room.txt`]

| | Base `24e67e824a4c` | S3 alone | S2 and S3 |
|---|---|---|---|
| `.text` end | `8C21DFC0` | `8C21E400` (+1,088) | `8C21E4E0` (+1,312) |
| `.init` | `8C21E000` | `8C220000` | `8C220000` |
| LOAD segments | 2 | 3 | 3 |
| `runtime.kui` | 3,897,980 | 3,906,220 (+8,240 = 8,192 + 48 read-only) | 3,906,220 |
| Payload left | 296,388 | 288,148 | 288,148 |
| Memory left | 122,940 | 114,684 | 114,684 |
| Code room below `8C220000` | — | 7,168 | 6,944 |

- **The crossing:** on a K-UI that has not crossed, S3 crosses once under
  round 3's section 0 rule. On S2's K-UI (crossed) it adds 1,088 bytes of
  code and 48 bytes of read-only data in the slot, with no new step.
- **Stop rule:** stop and ask if K-UI's code grows by more than 1,536
  bytes for S3, if `.text` reaches `8C220000`, if a second 8 KiB step
  appears, or if `runtime.kui`'s growth is not the read-only and data
  growth alone (on a crossed base).

## 9. The console round

**Delivery** (manual-copy ZIP):
`KUI-CD-Music-s3store-<DDMMMYYYY>-<HHMM>-CST-<K-UI build>.zip`, holding
- `KUI/runtime.kui` and `KUI/boot.kui`: the S3 K-UI, identical;
- `CONTROL/KUI/runtime.kui` and `boot.kui`: S2's accepted K-UI, identical;
- `KUI/SURVEY/STREAM.TXT` blank (a new ID);
- `README.txt`, `INVENTORY.json`, `SHA256SUMS.txt`.

No reader, KUPs, banks, selection records, settings, cards, saves or
games.

**Settings** as in S2: Background loading New, CD music On, Virtual VMU
Off; the same images, card and settings; a cold CD boot before each launch.
Before each part the owner confirms the Diagnostics first line names that
part's K-UI build. The report gesture after each launch plays.

| Run | K-UI | Disc | `1ST_READ.BIN` CRC-32 | Launch |
|---|---|---|---|---|
| A1, A2 | CONTROL (S2) | Dave Mirra Freestyle BMX (PAL, T8120D-50) | `94735121` | first, repeat |
| A3, A4 | CONTROL | Star Wars Demolition (PAL, T13010D-05) | `ED2B99ED` | first, repeat |
| A5, A6 | CONTROL | Vigilante 8: Second Offense (PAL, T13002D) | `8B124A00` | first, repeat |
| B1, B2 | S3 | Dave Mirra Freestyle BMX (PAL) | `94735121` | first, repeat |
| B3, B4 | S3 | Star Wars Demolition (PAL) | `ED2B99ED` | first, repeat |
| B5, B6 | S3 | Vigilante 8: Second Offense (PAL) | `8B124A00` | first, repeat |
| C1 | S3 | F1 Racing Championship (PAL, 17706D-50) | `69A8D955` | once |
| C2 | CONTROL (copied back) | Dave Mirra Freestyle BMX (PAL) | `94735121` | once, with B1's record on the card |

- **Order:** Part A, then Part B with C1, then copy CONTROL back for C2.
- **Video marks:** M0 (start in K-UI), M1 ("LOADING OWNER IP AND
  EXECUTABLE"). Record M1 − M0 per run, and whether the game plays.
- **B1 must be the first launch of that program on S3's K-UI with this
  reader**, so that it stores the record. If a B run is repeated, the
  README says that its "first" is then a repeat.
- **Why C1:** an ordinary stored-record hit goes through the edited lookup
  (`!row_image && !hit`) on the moved K-UI. Host checks 4 to 6 cover every
  other program's route, record and keys.
- **Why C2:** the way back. A K-UI without S3 must ignore the tail record
  and rebuild as in A1 (3.5, on the console). Expected: M1 − M0 as A1, and
  the game plays.
- **Optional (decision 4):** copy `KUI/launch-timing.txt` after B2. Its
  `metric.sdk_cache_hit` is 1 on a hit, and `phase.mde_extent` is absent
  or near zero.

**The decision it answers:** is a repeat launch of the three zero-tail
games about 5 to 10 s shorter in K-UI, still playing with CD music; and do
F1 Racing Championship and the way back launch as before.

**Expected** [estimate]: B1, B3 and B5 as A1, A3 and A5 within the
spread. B2, B4 and B6 shorter than A2, A4 and A6 by 4.6 to 10 s. C1 as
before. C2 as A1.

| Result | Meaning | Next |
|---|---|---|
| B2, B4, B6 shorter by 4 s or more; all play; C1, C2 as before | S3 works | Accept S3 |
| B repeats as long as A repeats | No hit: record not written (card), not asked, or refused by 3.3's checks | One `launch-timing.txt` after B2 (decision 4) and a look for the tail file in `KUI/GMCACHE`. Diagnosis at medium effort |
| A B repeat launch refused, or a page after the bootstrap on B repeats only | A replayed record admitted wrongly | Stop; check 5's harness and 3.3. High effort |
| C2 does not play, or is refused | The way back fails | Stop. That contradicts 3.5's code and host run. High effort |
| C1 differs from its earlier runs | The edited lookup or moved K-UI reached it | Stop; run it on CONTROL |

## 10. What it does not settle

- All times are estimates. Neither the replay time for these programs nor
  the cost of a card write and the missed lookups has been timed.
- The card's free space and write errors (a failure means a cold repeat,
  by design, not checked on the console).
- Not measured, by the owner's request of 5 December: a launch-timing copy
  per run; any K-UI other than the base and S2's on S3's card. The host run
  covers both of those. The other K-UI lines are covered by 3.5's code
  reading, not by a run.

## 11. Owner decisions

1. **Approve S3** as specified: the tail key, the lookup and the store, in
   K-UI only, switch `GUI_ZERO_TAIL_STORE`, built at high effort.
2. **Two rounds, S2 first** (S2 spec 12). Recommended: a stored S3 record
   would replay on the first S2 launch and hide S2's measurement.
3. **Three games or two:** recommended three, as in S2.
4. **The optional `launch-timing.txt` copy after B2:** recommended only if
   B2 shows no saving.
5. **When:** after S2's console result, rebased by section 13's amendment.

## 12. S2 and S3

See the S2 spec, section 12: separate behaviour changes, separate commits
and console rounds, S2 first. S3's CONTROL is S2's K-UI.

## 13. Rebase (a short amendment, medium effort)

Before the build, an amendment to section 1 records:
1. **The base:** S2's accepted K-UI build, file SHA-256 and source commit
   (on round 2b's K-UI if that was delivered first), and the CD music
   reader then installed.
2. **Step 0 again:** the base rebuilt equal; the S3 edits re-anchored (the
   prototype's hunks are small and self-contained); switch off gives the
   base bytes; checks 4 to 6 against the base's rows and card (round 2b's
   check 4 rows, READY 198, if 2b is in). If 2b adds zero-tail rows, they
   are counted and get tail keys like the six.
3. **Room:** measured from the base, with no second step (section 8).
4. **The console round:** CONTROL is the base K-UI.

Nothing else changes. If round 2b or S1 changes the repeat-record keys,
the store or the cut, the amendment becomes a new spec at high effort.

## 14. Effort per later step

Under AGENTS.md's 14 December rule. The strongest model is used only with
the owner's go-ahead, after max effort has tried.

| Step | Effort | Ultracode |
|---|---|---|
| Section 13's amendment | medium | off |
| The build (step 0, commits 1 and 2, checks 1 to 10) | high | off |
| The one independent read (focus 3.5, 3.6) | high, a separate agent | off |
| Packaging, records | medium | off |
| Reading an expected console result | medium | off |
| No hit on B repeats | medium | off |
| A refusal or page that names its check | high | off |
| A stop whose cause the page does not show | max; the strongest model only with the owner's go-ahead | off |

## 15. Working names

- **S3:** zero-tail records stored and asked for under a key of their own.
- **Tail key:** `SHA-256("K-UI zero-tail row record 1\0" ‖ row_key)`.
- **Switch:** `KUI_NATIVE_ZERO_TAIL_STORE`; Makefile.dc variable
  `GUI_ZERO_TAIL_STORE`.
- **M0, M1:** section 9.

## 16. S3 on the combined build, 15 December 2026

This amendment replaces sections 1, 5, 8 and 9 where they describe the older
base, timings, placement and console run. The accepted GUI is
`58dc682931a292db47c6f3e3d3abf79ffb7dd985`, SHA-256
`4a09f6aa45fd9b7595c01e58e368f6781bf65bf36ed731cf5b7dbe5475172b1e`.
Main `72ae7bfa1f48` has only documentation changes since that build. Keep
CD music reader `713ffc33dbcf` and CART reader `be05b52800ec`. Round 2b's
reader bit stays off. S2, the scan index and the K2 directory filter stay on.

Use the distribution candidate recipe. For the off comparison use the
original build ID, verified source setting and GUI inputs. Both the rebuilt
base and the disabled build match all 3,914,804 bytes of the accepted GUI
with the same KOS banner and newlib archive order. The approved read-only
boundary is now 8C222000. There are 7,456 bytes of code space below it.
Keep the 1,536-byte code growth limit and require no new 8 KiB step.
The stronger read check binds a stored prefix digest and length to the
same row as the whole length. The key and on-card format follow section 3.

The [timings](evidence/kui-launch-prep-speed/console-2026-12-15/launch-timing.txt)
put extent plus SDK discovery at 2,263 ms on Vigilante 8, 1,753 ms on
Star Wars Demolition and 2,111 ms on Dave Mirra (PAL). These are parts of
previous first launches. Do not use the old four-second threshold. A cache
hit still reads and hashes the executable and verifies the stored proof.

The owner chose two launches each on S3 for those three PAL games, on the
same card with CD music On, Background loading New (X), Virtual VMU Off.
Collect one appended timing file. Check build, reader, payload CRC, program
length, cache miss then hit, disappearance of extent and discovery on a hit,
actual action-to-ready delta and music at the title. A prior S3 record
can give two hits. Do not clear the cache or alter the card to force a miss.
No control runs or videos are requested. Keep the original GUI for rollback.
