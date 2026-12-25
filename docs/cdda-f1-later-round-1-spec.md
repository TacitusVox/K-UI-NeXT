<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Spec: F-1's later kinds, round 1: the zero tail with the top stack

Written 13 December 2026, 22:40 CST, from F-1's spec
([cdda-f1-pool-table.md](cdda-f1-pool-table.md): 8, "The other 15"; 5.2,
the review a new row needs) and the roadmap's step "F-1 later kinds"
([cdda-finish-roadmap.md](cdda-finish-roadmap.md), "Every soundtrack disc,
by lever", and row 8 of its main table), on pd 1.07 round 4's accepted
result ([delivery](cdda-early-sdk-pd107-round-4-delivery.md)). The study
of the step's 14 programs and this round's spec are one step. **Not
built. Not run on a console.** For a build at high effort, once section
1's conditions hold. The evidence is in
[`evidence/cdda-f1-later-round-1-spec/`](evidence/cdda-f1-later-round-1-spec/README.md).
It follows the form of pd 1.07 rounds 3 and 4
([round 3](cdda-early-sdk-pd107-round-3-spec.md),
[round 4](cdda-early-sdk-pd107-round-4-spec.md)). Round 3 is the closer
one: both change the reader and K-UI together.

Tags: [program] read in the owner's programs, by hand (short quotes
only) or by the start-up model; [code] this repository's source at
`80513522` (the tree at `fb41effd` has the same source); [record];
[console]; [count] a host count; [estimate]; [inference]; [design] a
choice made here.

## In short

- **The step's 14 programs** fall into F-1's three kinds [count, record]:
  the zero tail with the top stack (4), the late route bind (5) and the
  restart rows (5). Section 3.1 gives, for each, the check that refuses
  it today and the change that admits it. Section 12 sketches the later
  rounds.
- **What this round opens.** Vigilante 8: Second Offense (PAL
  T13002D and US T13002N, 20 tracks each) and Star Wars Demolition (PAL
  T13010D-05 and US T23003N, 15 tracks each): 4 programs, 2 games. K-UI
  refuses all four today. Its log says "SDK not recognized". With CD
  music On the screen says "Only standalone New can take this game, but
  it has no CD music." [count, code].
- **Three things hold them back**, each a refusal on its own [code,
  count, program]:
  1. **No call proof.** K-UI finds the allocator (Vigilante 8:
     DIRECT32, heap family 3; Star Wars: syMalloc 2.01, family 5) but not
     its start-up call. F-1's reviewed rows give such a call; their form
     takes families 1, 3 and 7 only.
  2. **The zero tail.** Each file ends in a tail of 131,044 bytes: zeros,
     then the word `0xDEADDEAD`. That is the start-up stack's memory: the start-up
     code loads the marker's address as its first stack pointer, then
     moves its stack to the top of RAM. The game's own pool begins at the
     tail's first byte. K-UI takes the whole file as the program, so the
     pool lies over the program (`POOL_OVERLAP`); the reader replays the
     record over the whole file too.
  3. **The top stack.** At the heap call the stack is at `8CFFFF78` to
     `8CFFFF90`, and the pool ends at `8CFFC000`, above the stage's
     top-window limit `8CFF0000`. The installer would stop at page 5.
- **The change** [design]. One behaviour change, in two source commits
  delivered together:
  - **Shared:** a zero-tail check (3.3).
  - **K-UI:** four reviewed start-up rows. Each names its file's
    *prefix* (the file less its tail) by size and SHA-256, and the whole
    file's size (3.4). For a listed file, the launch check takes the
    prefix as the program (3.5). The row form takes family 5 for these
    rows.
  - **The reader:** the stage replays a record that names a zero tail's
    prefix, after checking the tail in RAM (3.6). For that launch only,
    its installer takes the top window with the game's own reserve: the
    pool may end above `8CFF0000` if it ends at least 0x100 bytes below
    the caller's stack (3.7). It publishes bit 26 (word `0xFC0003FF`).
  - K-UI admits the rows only for a reader with bit 26, and can withdraw
    them with no new reader.
- **The prototype** [count]. Over the 426, with the prototype K-UI and a
  reader word with bit 26: exactly the four go from UNSUPPORTED to READY
  (182 to 186); every other row is equal. With today's reader word,
  with the withdraw value 0, or with today's K-UI and the new word: no
  row changes. The prototype stage replays the four records over their
  prefixes and passes the release head, the SDK coherence check, the
  bottom placement and the stack rule with the reserve. It gives today's
  answer for each of the other 182 records.
- **The lease** [program, count]. Up to where the model reaches (1.5
  billion steps; no title screen), each of the four makes 3 requests,
  carved from the top of the pool. Each gets the same address with and
  without the lease; none fails. 8.5 to 8.8 MB stay free beside the
  lease at the peak. The game has left the tail's stack before its heap
  call (3.8).
- **Delivery.** A new K-UI and a new CD music reader, together, in one
  manual-copy ZIP.
- **Room** [estimate]. Stage about +0.4 to 0.8 KB; worker and low hook
  0; K-UI about +0.6 to 1.2 KB.
- **The biggest risks.**
  - Play past the model: later requests and loads, and whether a game
    starts its heap again. A second start stops at the reader's 0x100
    page; that is the restart rows' kind.
  - Three things run on a console for the first time: an executable
    shorter than its file at the end, a pool that ends above `8CFF0000`
    under the game's stack, and a family-5 row.
  - Each launch builds the record again (it is not stored). The time
    from K-UI to the bootstrap is not measured.
- **Console.** The four (the pressings at hand) and two controls: Sega
  Extreme Sports (E) and POD SpeedZone (US).
- **Estimate.** Step 0 (host), one build, one console round; 0 or 1 fix
  round. No part of this round needs the strongest model.
- **The other ten** (section 12). The restart rows (5) next. Then the
  late route bind (5), after a design study. F-1's spec (13) and the
  roadmap name the strongest model for that study, so it waits for the
  owner's go-ahead. It was not started.

## 1. Baseline and scope

- **pd 1.07 round 4 is the base** [record: `accepted-progress.md`, its
  top section]. K-UI `fb41effd8238` (boot.kui and runtime.kui identical,
  SHA-256
  `c7da5740ecbcf5ba8cc7576b96f0efa764d0a8dd1920a8d06a26352b792af717`,
  payload CRC32 `6E9593C4`) with the CD music reader `36dda6dc085a`
  (368,584 bytes, SHA-256
  `9aab6ad6e7f6b7bed3bfc14f0346e230ead640aeb206276d9d7860976b6115d1`,
  payload CRC32 `E09EB6B7`, word `0xF80003FF`, lease 0x47000).
- **The reader's recipe:** pd 1.07 round 3's,
  `evidence/cdda-early-sdk-pd107-round-3/build.sh new` (the stream-ports
  recipe with `TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1
  TOY_PD107=1 TOY_PD107_RAM_END=1`), in a clean worktree. This round adds
  `TOY_ZERO_TAIL=1`. The base reader is kept in that folder.
- **Kept as it is:** the CART lease reader `be05b52800ec`
  (`retail-native-cdda-cart.kui`), for CART Flag to Flag (U) and Super
  Speed Racing (J) by their title route.
- **Read first:** `docs/accepted-progress.md`, as AGENTS.md asks; and
  [lease-starves-pool.md](lease-starves-pool.md) before reading any hang.
- **Conditions before commit 1:**
  1. Verify remote Main's head and merge it if it moved; run
     `python3 tools/check_gui_lines.py` from the clean checkout and merge
     any line it names.
  2. Rebuild the base reader and K-UI and confirm their bytes (check 1).
  3. Step 0, F-1's review on the model's memory (section 5). If a check
     refuses for a program, stop and ask before commit 1.
- **In scope:** the Games loading path for the CD music route: the
  shared program check, K-UI's start-up rows and launch check, the
  reader's stage (record replay, installer stack rule) and entry record;
  their tests.
- **Not in scope:** the late route bind (F1 Racing Championship, Suzuki
  Alstare ×2, Dave Mirra ×2) and the restart rows (Roadsters ×2,
  Rippin' Riders, Snow Surfers, Spec Ops II): section 12. The zero tail
  of any other program: 38 of the 42 programs that end in the marker
  stay as they are (3.2). Storing these records for repeat launches.
  Menus, start-up, branding, the updater; every other reader and route.
- **By the owner's standing request of 5 December:** step 0 and the
  checks in section 5, and no more. No mutation testing beyond the named
  cases. One independent read.

## 2. The behaviour change

| Program | Disc | Audio tracks | Today | File | Prefix (executable) | Tail | Call: R4 + R5 | Stack at the call | Heap, driver, exits |
|---|---|---|---|---|---|---|---|---|---|
| 1399 | Vigilante 8: Second Offense (PAL, T13002D V1.000) | 16 | UNSUPPORTED | 3,531,172 | 3,400,128 | 131,044 | `8C34E1C0` + `CADE40` | `8CFFFF8C` | DIRECT32 (3/2), driver 2, exits 7 |
| 1400 | Vigilante 8: Second Offense (US, T13002N V1.000) | 16 | UNSUPPORTED | 3,530,372 | 3,399,328 | 131,044 | `8C34DEA0` + `CAE160` | `8CFFFF90` | DIRECT32 (3/2), driver 2, exits 7 |
| 1232 | Star Wars Demolition (PAL, T13010D-05 V1.000) | 11 | UNSUPPORTED | 3,812,260 | 3,681,216 | 131,044 | `8C392BC0` + `C69440` | `8CFFFF78` | syMalloc 2.01 (5/3), driver 1, exits 4 |
| 1233 | Star Wars Demolition (US, T23003N V1.001) | 11 | UNSUPPORTED | 3,813,220 | 3,682,176 | 131,044 | `8C392F80` + `C69080` | `8CFFFF78` | syMalloc 2.01 (5/3), driver 1, exits 4 |

[count: `outputs/programs.txt`, `outputs/rows.json`,
`outputs/compare-proto-bit26.txt`; program: `outputs/leasecmp.jsonl`].
Audio tracks are the disc's high-density audio tracks (20 and 15 tracks
in all). Every pool ends at `8CFFC000`. The CRC-32 of each
`1ST_READ.BIN`, as `KUI/SURVEY/STREAM.TXT` names a program: 1399
`8B124A00`, 1400 `4553A3B1`, 1232 `ED2B99ED`, 1233 `9252350F`.

No other program of the 426 changes [count, design]:
- The rows list four files by size and by the prefix's SHA-256. No other
  file is cut (3.5).
- The other 38 programs that end in the marker keep today's answer
  (26 `POOL_OVERLAP`, 12 UNSUPPORTED).
- The late-route-bind and restart-row programs keep today's answer.
- Check 4 proves it over the 426.

## 3. The rules

### 3.1 Which check refuses each program, and what admits it

[count: `outputs/probe-today.txt`, `outputs/programs.txt`; record: F-1's
spec, 8; program: `outputs/leasecmp-table.txt`]

Today K-UI `fb41effd8238` logs "Native reader: SDK not recognized; the
stage would stop" for 13 of the 14 (UNSUPPORTED). Each of the 13 has an
SDK serial family, so with CD music On the screen says "Only standalone
New can take this game, but it has no CD music. Set CD music Off" (with
"and Background loading Off" where the standalone New module is not
installed) [code: `native_cache_cdda_refusal()`; count]. F1 Racing
Championship is admitted and stops in the stage. Under that line, the
first step that fails:

| Program | The step that fails today | What it would meet next | The change that admits it | Lease in the model's reach |
|---|---|---|---|---|
| 1399, 1400 Vigilante 8: Second Offense (PAL, US) | The call proof: DIRECT32 found (initializer `8C033ADC`, slot `8C05BBF4`), no call | The pool inside the file (`POOL_OVERLAP`); then the stage's stack rule (page 5) | **This round:** K-UI and the reader | 3 requests, same addresses, none failed; 8.83 MB free |
| 1232, 1233 Star Wars Demolition (PAL, US) | The plain heap scan finds none; syMalloc 2.01's finds family 5 (initializer `8C0C1030` / `8C0C13D0`), no call | The same two | **This round:** K-UI (rows with family 5) and the reader | 3 requests, same, none failed; 8.54 MB free |
| 1284, 1285 Suzuki Alstare Extreme Racing (PAL, US) | The call proof: DIRECT32 (`8C0F4DBC` / `8C0F4FA4`), no call | The stage's route bind at the call (phase 0xA, detail 7): the game sets up its interrupt table after the call | Round 3: K-UI rows, and the reader's late route bind (a design study first) | 167 requests, 159 releases, same, none failed; 11.15 MB free |
| 206, 207 Dave Mirra Freestyle BMX (PAL, US) | The call proof: DIRECT32 (`8C045F40`), no call | The pool inside the file (a zero tail of 131,044 bytes, stack at `8C00F330`, the IP window); then the route bind, as Suzuki | Round 3: this round's zero tail, K-UI rows and the late route bind | 67 requests, 39 releases, same, none failed; 9.99 / 9.95 MB free |
| 425 F1 Racing Championship (PAL) | Nothing in K-UI: READY (layout rule D4, stored) | The stage's route bind (phase 0xA, detail 7) on the console, 9 December [console] | Round 3: the reader's late route bind | 9 requests, same, none failed; 9.10 MB free |
| 1018, 1019 Roadsters (PAL, US) | The call proof: DIRECT32 (`8C0B168C` / `8C0AB30C`), no call; a row's line 7 refuses: a second routine loads the slot too | The second routine starts the heap again: the reader's 0x100 stop | Round 2: a restart row (one slot, two loads) in K-UI and a restart handler in the reader | No request in reach (the call comes at step 57.4 million); 4.10 / 4.13 MB free, the least of the 14 |
| 1017 Rippin' Riders (US), 1173 Snow Surfers (PAL) | The heap scan is ambiguous (−2): two slots and two calls with the same pool; no record | A second start | Round 2: a two-slot restart row and a handler | An allocate/release loop of 0x800 bytes; same in all 32,766 compared; 10.47 MB free |
| 1216 Spec Ops II: Omega Squad (PAL) | The heap scan is ambiguous (−2), as above | Its second start, **at start-up** in the model (step 55.9 million, the same pool): the reader's 0x100 stop | Round 2: a two-slot restart row and a handler | 1 request (1 MB), same; 9.87 MB free |

- "Same" means every game request the two runs share gets the same
  address with and without the lease. The free bytes are what is left
  beside the lease and its header at the game's largest live total, an
  upper bound (block headers aside) [count: `outputs/leasecmp.jsonl`].
- **None of the 14 is starved by the lease as far as the model
  reaches.** The model stops long before play for all 14: at its step
  limit (V8, Star Wars, F1 RC, Roadsters, Rippin' Riders, Snow Surfers,
  Spec Ops II), where the program counter leaves the program (Suzuki,
  about 78 million steps), or at an instruction it does not know (Dave
  Mirra, about 148 million).
- **No program of the 14 was found that cannot be admitted soundly**, as
  far as this study looked [inference]: the zero tail and the top stack
  here; the restart rows by the road H1 and H2-A took (restart rows
  proved on the console). The late route bind has no design yet, so its
  five wait for that study before their soundness can be judged
  (section 12).

### 3.2 The zero tail [program, count]

- **What it is.** In Vigilante 8: Second Offense (PAL) the start-up
  code at `8C05AC60` is `mov.l @(disp,PC),R15` from the word at
  `8C05AC84`, whose value is the marker's address `8C36E1A0` [program,
  short quote]. It clears its BSS (`8C118804` to `8C2CE3B8`) and calls
  `8C0965E0`. That routine pushes its return address on this first
  stack, calls one routine, then sets the stack to `8CFFFFFC`
  (`mov r1,r15`), calls three more, and ends by popping its return
  address from the new stack, not from the first. Star Wars Demolition
  has the same form: the word at `8C04D624`, loaded at `8C04D600`; the
  switch at `8C04EAAC` (PAL), with the same ending. At the heap call
  the stack is at the top of RAM in all four, in every seed that
  reached the call.
- **The pool.** The game's allocator gets R4 = the tail's first byte (a
  32-byte boundary) and R5 up to `8CFFC000`: it keeps the top 16 KiB
  for its stack. So the game itself hands the tail out as heap memory.
  The lease, with its header and the placeholder's, takes the pool's
  first 0x47040 bytes: the whole tail and about 160 KB past the file's
  end.
- **Why the tail is not program.** All four, as `ztform.c` shows
  [count: `outputs/zero-tail-form.txt`]:
  - every byte from the prefix to the marker is zero;
  - exactly one word of the prefix names the marker's address, and the
    program loads it only into R15 (one load each);
  - no branch or PC-relative load reaches the tail;
  - no other P1 or P2 word names a tail address. Three P0 words in
    Vigilante 8 and one in Star Wars hold values in the tail's range.
    None is loaded by a PC-relative load, and each has the same value in
    both pressings although the two tails lie 0x320 (Vigilante 8) and
    0x3C0 (Star Wars) bytes apart [count]. So they are not pointers into
    the tail [inference]. The check leaves P0 words alone.
- **42 of the 426 programs end in the marker** [count:
  `outputs/zero-tail-census.txt`]. Each has exactly one word naming it,
  loaded only into R15. Today 26 are `POOL_OVERLAP` and 16 UNSUPPORTED.
  This round admits 4. Dave Mirra ×2 take the same check in round 3.
  Vigilante 8: Second Battle (J) also passes it, but is not in the 14
  (it also lacks an exit rule: F-1's spec, 8). The other soundtrack
  discs among the 42 are out of scope [record]: Centipede (U) and Walt
  Disney World Quest ×2 are F-3's (a start-up stack at the pool's
  bottom); South Park Rally ×2 is group E's (no SDK start-up); Re-Volt
  ×3 also lacks a layout rule (F-1's spec, 8).
- **Why rows and not a general rule** [design]. The file's zero run is
  much longer than the tail. In Vigilante 8 (PAL) it begins 1,083,392
  bytes into the file, at the BSS, 2,316,736 bytes before the tail
  [count, program]. Where the game's own stack and pool begin is a fact
  of its start-up code. A reviewed row holds that fact; the shape of the
  file alone does not.

### 3.3 The zero-tail check (commit 1, shared)

`kui_vmu_native_program_zero_tail(image, n, load, prefix)` in
`src/core/vmu_native_program.c`, declared in
`include/kui/vmu_native_program.h`, under `KUI_NATIVE_ZERO_TAIL`
[design; the prototype's text is in `proto.patch`]. True only when all
hold:
1. The arguments: the image and size as `kui_vmu_native_program_extent()`
   takes them (`0x300` to `0xC00000` bytes, a direct load at or above
   `0C010000`, the image inside RAM); `n` a multiple of 4; `prefix` at
   least `0x300`, at most `n − 36`; `load + prefix` a multiple of 32.
2. The file's last word is `0xDEADDEAD`, and every byte from `prefix` to
   it is zero.
3. Exactly one 4-aligned word of the prefix names the marker's address
   (any of P0, P1, P2): the stack word.
4. No other P1 or P2 word of the prefix names an address in
   [`load + prefix`, `load + n`).
5. Every PC-relative long load of the stack word is `mov.l
   @(disp,PC),R15`, and there is at least one. A `mova` of it, or a load
   into another register, refuses.
6. No `bra`, `bsr`, `bt`, `bf`, `bt/s`, `bf/s`, `mov.l @(disp,PC)`,
   `mova` or `mov.w @(disp,PC)` at any halfword of the prefix reaches
   the tail.

It gives no extent by itself: K-UI takes a prefix only from a reviewed
row (3.4), and the reader only from K-UI's record (3.6). Without the
switch it is not compiled.

### 3.4 The rows (commit 2, K-UI)

In `src/core/vmu_native_heap.c` (K-UI only, under
`KUI_VMU_NATIVE_HEAP_REVIEWED`), F-1's table [code: `start_rows`, line
1245]:
- **A new field** `whole`, under `KUI_NATIVE_ZERO_TAIL`: the whole
  file's size. 0 in every other row, whose extent is its file. (The
  prototype has the field without the switch; the build puts it under
  the switch so that check 2's comparison holds.)
- **Four rows** (`outputs/rows-c.txt` gives their C text):

| Row | Prefix bytes | Prefix SHA-256 | Load | Call | Begin | Pool bytes | Whole |
|---|---|---|---|---|---|---|---|
| 1399 | 3,400,128 | `68806c19084e33a9228359454dbc2302bc3e08145b98c4324d29935239498a73` | `8C05BAC8` | `8C05BACA` | `8C34E1C0` | `00CADE40` | 3,531,172 |
| 1400 | 3,399,328 | `66721a604d9f7582cb65917170da5ebefcd99b4a2f670345199e2fd8808df608` | `8C05BAC8` | `8C05BACA` | `8C34DEA0` | `00CAE160` | 3,530,372 |
| 1232 | 3,681,216 | `500fe66232dbf6a35cd54d7814b4f467eb8e6ae5777ac2dc6b321f12e80de431` | `8C0C088A` | `8C0C088C` | `8C392BC0` | `00C69440` | 3,812,260 |
| 1233 | 3,682,176 | `fe890c818483c42788796030c48cdfc12dba6b694690331f54e33a91218a8ced` | `8C0C0C2A` | `8C0C0C2C` | `8C392F80` | `00C69080` | 3,813,220 |

- **The row check's line 2** (`start_row_call()`, line 1289) also takes
  family 5 (syMalloc 2.01), for a row with `whole` only, under
  `KUI_NATIVE_ZERO_TAIL` and `KUI_NATIVE_HEAP_V201`. Lines 1 and 3 to 8
  are unchanged. On the two Star Wars rows they hold as on the others:
  the load at `8C0C088A` / `8C0C0C2A` is `mov.l` of the slot
  (`8C0C096C` / `8C0C0D0C`) into R0 to R3, the `jsr` follows 2 bytes
  later, the slot has no other consumer, the pool is 32-byte aligned in
  RAM [count: check 4 of the prototype].
- **The extent:** `kui_vmu_native_heap_start_row_extent(image, n, load,
  &out)`, under the switch. For a row with `whole == n`: `load + bytes`
  equals the row's begin, the zero-tail check (3.3) holds with `prefix =
  bytes`, and the prefix's SHA-256 is the row's. Then `out = bytes`.
- **F-1's table-wide rules** become: a listed program has no ordinary
  proof; its proved extent is its whole file, or, for a row with
  `whole`, its prefix (K-UI's cut, 3.5). The reader's hook still
  compares the game's real R4, R5 and PR with the record before any
  lease [code].
- **The key.** `games_native_repeat.inc` names the table's version in a
  stored row record's key. These records are not stored (3.5), so no
  key changes. Raise the version only if the build's check shows a
  stored key moving.

### 3.5 K-UI: the launch check (commit 2)

In `src/apps/games_native_cache.inc`:
1. **The flag**, beside `rows_allowed` (line 367):
   `zero_tail = rows_allowed && kui_native_zero_tail_allowed(module,
   bytes, dual)`: the withdraw value 1, the combined reader, bit 26
   published, and where the rows may run (the data-word proof: the CD
   music reader, Virtual VMU Off).
2. **The cut**, after today's extent proof (line 583) and before the
   record is built: when `zero_tail`, and the proof gave the whole file
   (`program_bytes == map->boot_bytes`), and
   `kui_vmu_native_heap_start_row_extent()` answers, then
   `program_bytes` = the prefix, with the log line "Native reader:
   reviewed zero tail; executable %u of %u bytes". A file the proof cut
   for any other reason is never looked up.
3. **The record** is then built, proved and admitted over the prefix as
   for any program. The row matches the record's image (the prefix's
   size and SHA-256) at line 728, so the log says "Native reader:
   reviewed start-up pool". (The host harness replaces that lookup with
   its test fixture's, which answers no here, so it logs "data-word
   proof"; the record's bytes do not depend on it [code:
   `tests/test_games_native_cache.c`, line 475].) The overlap check
   (line 785) passes: the pool begins at the prefix's end. The quarter
   rule and the stage-window rule read the pool as today and pass (3.8).
4. **Not stored** (line 840): `&& !tail_row` beside round 4's
   conditions. The repeat lookup (line 452) asks the rows by the whole
   file's SHA-256, which no zero-tail row lists, so a stored record
   would never be read. Each launch builds it again, as a first launch
   does.
5. **`Makefile.dc`:** `KUI_NATIVE_ZERO_TAIL=1` on
   `vmu_native_program.o`, `vmu_native_heap.o` and `games_retail.o`;
   `KUI_NATIVE_ZERO_TAIL_ALLOWED=1` on `games_retail.o` only, each with
   its comment.
6. **The witness test** gains two statements: the withdraw value only on
   `games_retail.o`; `KUI_NATIVE_ZERO_TAIL` only on those three K-UI
   objects and in the reader's recipe flag.

### 3.6 The reader: the stage's replay, and the bit (commit 1)

[code: `src/loader/vmu_native_heap_probe_stage.c`, the relay, line 1116;
`src/loader/vmu_native_passive_stage.inc`, `native_resolution_replay()`,
line 313]
- **The selection.** `native_zero_tail_select()`, in
  `vmu_native_passive_stage.inc` under `KUI_NATIVE_ZERO_TAIL`, runs in
  the relay just before the replay, and only when the extent proof gave
  the whole file (line 1200: no reclaimed suffix). It reads the image
  size the record names (the seed's wire, bytes 24 to 27). When that is
  less than the file and the zero-tail check (3.3) holds on the image in
  RAM at `8C010000` with that prefix, it shows "VERIFIED ZERO TAIL" and
  sets the executable size to the prefix for this launch.
- **The replay** then runs as today over [0, prefix): the record's
  SHA-256 of the prefix, then everything it checks today. If it refuses,
  the executable size goes back to the whole file and the stage goes on
  as today ("NO MATCHING NATIVE CACHE - SCANNING", then page 2 for these
  programs, which the stage cannot discover itself).
- **What the reader then holds fixed about the image** is the prefix:
  the replay's hash, the allocator code's hash, the release head's
  literal, the SDK coherence check. The tail is the game's [code: every
  use of the executable size after the relay, listed in the evidence
  README]. The VGA identification, the leftover clear and the survey's
  record ran earlier, on the whole file, and do not change. The VGA
  handoff after the relay sees the prefix's size, but acts only on a
  profile the identification found, and no profile names the four.
- **An older K-UI's record** for any program names the whole file (or a
  reclaimed suffix's prefix, which the selection never takes), so the
  selection returns at once [code].
- **The entry.** `src/loader/retail_entry.S` (the published word, line
  235): under the switch, the word adds `KUI_NATIVE_ZERO_TAIL_BIT`
  (`0x04000000`, in `include/kui/native_exit_rule_capability.h`):
  `0xFC0003FF`. Bit 26 is
  unused today; exit families use bits 0 to 9 [code]. "Bits K-UI does
  not know are the caller's to ignore": today's K-UI with the new word
  gives the same answer for every program [count:
  `outputs/compare-base-kui-bit26.txt`].
- **The switch.** `KUI_NATIVE_ZERO_TAIL` requires `KUI_NATIVE_PD107` and
  `KUI_NATIVE_PD107_RAM_END` (an `#error` in `retail_entry.S`) and
  `KUI_NATIVE_GAME_STACK` (an `#error` in the stage). In
  `Makefile.vmu-native-toy-suite`: `TOY_ZERO_TAIL ?= 0`; with 1, it
  requires `TOY_PD107_RAM_END=1` and `TOY_GAME_STACK=1`, sets
  `-DKUI_NATIVE_ZERO_TAIL=1` in `FLAGS` and `NATIVE_FLAGS`, and makes
  `entry_asm.o` depend on the configuration file, as round 3's flag did.

### 3.7 The reader: the top window with the game's reserve (commit 1)

[code: `include/kui/native_top_stack.h`;
`vmu_native_heap_probe_stage.c`, `kui_vmu_observe_stage_install()`,
line 895]
- **Today's rule.** The installers take the caller's stack in the IP
  window, in this launch's game window, or in the top window
  (`0CFF0100`–`0D000000`) when the pool ends at or below the relay
  stack's top, `8CFF0000`. So the pool, the lease, the stage and the low
  reader lie below the game's stack. The four's pools end at
  `8CFFC000`: page 5.
- **The reserve** [design]. `kui_native_top_stack_reserve_ok(sp, begin,
  bytes)`, under `KUI_NATIVE_ZERO_TAIL`: the stack in the top window, and
  the pool ending at least `KUI_NATIVE_TOP_STACK_RESERVE_MARGIN` (0x100)
  below it. The low hook's SR word (4 bytes) and its 52-byte save frame
  go below the game's stack pointer, inside the margin and above the
  pool [code: `vmu_maple_observe_boot.S`]. A static assertion keeps the
  margin at least 56 bytes, as the windows keep 256 bytes for the frame
  today (`include/kui/vmu_native_startup_stack.h`), and keeps `8CFF0000`
  at or below the window's low end less the margin. So every case
  today's top window takes, the reserve takes too.
- **Where it applies.** Only in the bottom heap installer's game-stack
  branch, and only for a launch where the selection (3.6) took a zero
  tail: the condition becomes "in the game window, or today's check, or
  (a zero-tail launch and the reserve)". Every other launch and
  installer is as today. The four: stack `8CFFFF78` to `8CFFFF90`, pool
  end `8CFFC000`, at least 0x3F78 bytes below [count:
  `outputs/stage-named-proto.txt`].
- **What does not change** [code]:
  - The SCI low hook (`vmu_maple_observe_boot.S`) checks the call's
    values and the stack's windows, not the pool's end; the top window
    takes the four's stacks today.
  - The put-back (`kui_native_putback_window()`): the top window, when
    it holds the stack.
  - The arena installer (line 762) and the restart worker (its line 73):
    neither is reached by the four (no arena; no restart row).
  - The relay's stack below `8CFF0000` is retired before the game runs;
    the installer runs on its own stack in the stage's BSS, and nothing
    of the reader lies above the stage's BSS end at the heap hook
    ([cdda-unreal-stack.md](cdda-unreal-stack.md), 4). So the pool's
    last 0xC000 bytes, from `8CFF0000` to `8CFFC000`, hold nothing of
    the reader.

### 3.8 The lease, the stage's window and the start order

[program, count: `outputs/leasecmp.jsonl`, `outputs/stage-named-proto.txt`;
record: the F-1 study's `tables.txt` section 16, `model-base.jsonl` and
`model-seeds.jsonl`]
- **The call** (F-1's review, step 1). The base run's call is the row's
  in all four, with no mark. Under the F-1 study's six seeds, every seed
  that reached the call gave the row's R4, R5, PR and stack: Vigilante 8
  PAL 6 of 6, US 4 of 6, Star Wars PAL 4 of 6, US 5 of 6. The other five
  stopped in the model before the call (an instruction the model does
  not know; a jump to a marked address). F-1's six rows reached it in 6
  of 6 each. 5.2 asks that the call equal the row "in the base run and
  under seeds"; this spec reads that as every seed that reaches the call
  [design]. The independent read should say whether it agrees.
- **The lease** is 0x47000 bytes. With its header and the placeholder's
  it takes the pool's first 0x47040 bytes, as K-UI's stage-window rule
  counts it: `8C34E1C0` to `8C395200` in 1399, and at most up to
  `8C3D9FC0` (1233) [code: `vmu_native_stage_window.h`; program: the
  model's lease calls]. That lies far below the stage's window
  (`8CE00000` to `8CF00000`), so the rule passes. The quarter rule
  passes with room: the smallest pool is 13,013,120 bytes.
- **The tail's first stack.** The game leaves it at the switch (3.2):
  the routine that moves the stack to `8CFFFFFC` ends by popping its
  return address from the new stack, so nothing in that routine reads
  the first stack again. The heap call's stack is at the top of RAM in
  every run [program]. Nothing else that might keep a pointer into the
  first stack was looked for (section 10).
- **The game's requests** (3 each, up to the step limit) are carved from
  the pool's top (`8CFF7FE0` first in Vigilante 8, `8CFEA2E0` in Star
  Wars), at the same addresses with and without the lease; none fails.
  The largest live total is 4,178,016 bytes (Vigilante 8) and 4,185,440
  (Star Wars); with the lease, 8,536,832 to 8,827,104 bytes stay free.
- **The reader's memory.** In the model, none of the four writes the
  stage's window and the relay's stack (`0CE00000` to `0CFF0000`) or the
  reader's low memory (`0C004000` to `0C008000`) before its heap call,
  and none writes the reader's low memory after the call, up to the step
  limit [record: `model-base.jsonl`]. Their writes below the program are
  in the IP area (`0C00C000` to `0C00E000`), as for 334 of the 354
  programs the F-1 study's model took to the call.
- **The start order** (F-1's step 3): each sets up its interrupt table
  before the call (step 2,636,957 before 2,649,123 in Vigilante 8;
  4,379,221 before 4,391,477 in Star Wars PAL), and the stage's route
  admission passes at the call (route 1).
- **Not run here:** F-1's steps 4 and 5 (the lease transaction's 11
  checks through the game's own allocator, and the five live
  comparisons) and the budget plan, for the four. Step 0 runs them.

### 3.9 What stays the same

[code, count]
- Every other reader and module keeps its bytes (switch off), the CART
  lease reader among them.
- In this reader, every launch that does not take a zero tail takes
  today's path: the selection returns early, and the installer's new
  term is false. The prototype stage gives today's answer for all 182
  other records of the 426 [count: `outputs/stage426.txt`].
- K-UI: F-1's six rows and round 4's row keep their values and
  answers. Every record of the 426 other than the four is
  byte-identical [count: check 4].
- Virtual VMU On: the rows do not run, as today.
- K-UI's finder, menus, start-up, branding and the updater do not
  change.

### 3.10 What a refusal does

- Every refusal before launch keeps today's sentence. A listed file whose
  cut fails (another pressing, a changed byte) gets today's "SDK not
  recognized".
- A stage refusal is a page, as today: page 2 when the record does not
  replay (after "VERIFIED ZERO TAIL" or without it), page 3 when the
  allocator's code differs, page 4 with the pool's begin for the
  placement, page 5 with the stack pointer for the stack rule, page 6
  with 62 for the lease transaction.
- A worker refusal of a game's release stops with FAULT 0x30, as today.
- A second start of the allocator stops at the 0x100 page, as today.

### 3.11 Room

- **The stage:** the zero-tail check, the selection, the reserve term:
  about +0.4 to 0.8 KB of about 171 KB below `8CF00000` (stage end
  `8CED6388`) [estimate; record: round 3's delivery].
- **The worker and the low hook:** none of their code changes: 0.
- **K-UI:** four rows of 56 bytes, the field in the other rows, the
  check, the extent, the flag, the cut and one log line: about +0.6 to
  1.2 KB [estimate]. K-UI's first segment has 4,448 bytes free below
  `8C21E000` [record: round 4's `room.txt`].
- **Stop rule:** if the stage grows by more than 1 KiB, the worker or
  the low hook at all, or K-UI by more than 4 KiB or past its first
  segment's gap below `8C21E000`: stop and ask before going on.
- Room was not measured here: no reader was built (section 10).

## 4. Commits

One behaviour change, in two source commits delivered only together,
then a record, as pd 1.07 round 3:
1. **The reader's side:** 3.3, 3.6, 3.7, the bit and the recipe flag;
   with host tests. Nothing admits a new record yet: the base K-UI still
   refuses the four, and no K-UI writes a zero-tail record.
2. **K-UI's side:** 3.4 and 3.5, with host tests.
3. **The reader-inputs record** (`config/distribution.json`), after the
   comparisons. No source change.

Then step 0's and the build's evidence, and the delivery record, in
docs-only commits, and `docs/gui-lines.json`'s `installed` when it is
delivered.

**Host tests, by commit** [design]:
- **Commit 1.**
  - `tests/test_vmu_native_program.c`, with the switch: an authored image
    with a zero tail passes. Each of 3.3's conditions broken alone
    refuses: a nonzero tail byte; no marker; a P1, then a P2, word naming
    the tail; a second word naming the marker; the stack word read by
    `mova`; loaded into R14; a `bra`, a `bf`, a `mov.l` and a `mov.w`
    into the tail; a prefix not 32-byte aligned. A P0 word naming the
    tail: passes. With the originals at hand, the four pass at their
    prefixes (as `outputs/zero-tail-form.txt`).
  - `tests/test_native_top_stack.py`: the reserve at its bounds (the
    margin exactly, 4 bytes short), the stack outside the top window, a
    pool over the stack; every case today's top window passes, the
    reserve passes; and the listed mutations of the header fail a case.
  - A stage replay case (`proto/stage_replay.c`, as round 4's check 6,
    or this evidence's `stage_check.c`): a zero-tail record replays over
    its prefix with the switch, and is refused without it; one changed
    byte in the tail refuses the selection, and the replay then refuses
    the record.
  - `tests/run_native_exit_rules.sh`: its states pass, and a ninth with
    the new switch.
- **Commit 2.**
  - `tests/test_vmu_native_heap_start_row.c`: an authored family-5 row
    with `whole` passes lines 1 to 8; the same row without `whole` is
    refused at line 2; the existing rows as before. The extent function:
    the row's file passes; a file one byte longer, a changed prefix byte,
    a changed tail byte, and a row whose begin is not the prefix's end
    each refuse.
  - `tests/test_games_native_cache.c`: a zero-tail record is admitted
    with bit 26 and the withdraw value 1, with the new log line, not
    stored; refused with today's line without bit 26, with the withdraw
    value 0, and with Virtual VMU On.
  - `tests/test_games_native_witness.py`: its pins unchanged, plus 3.5's
    two statements.
- **Known failures at the base** (not this round's): the witness test
  near its line 200, `test_native_stage_discovery_scope.py`,
  `toy-wire-linked-check` at `test_toy_cdda_page_relocate.c:135`,
  `route-rebind` at default sizes, and `make test-toy-test-switches`.
  They must fail the same way at each commit and no other test may fail.

## 5. Checks for the build

These and no more. No mutation testing beyond the named cases. The
originals are read in place.

**Step 0, F-1's review on the model's memory** (host only, before
commit 1). F-1's spec (5.2) adds a row only when five checks hold on the
computer. This study has step 1 and step 3 (3.8, the latter from the F-1
study's run) and, of step 2, the replay, the release head, the lease's
place, the stack rule, the coherence check and K-UI's admission on a
host-only copy of the reader with bit 26. Run the rest for the four:
step 2's budget plan, step 3 again with this reader's switches, step 4
and step 5:
- **The tools.** The F-1 study's `proto/stage_replay.c` (the budget
  plan; with `STAGE_REPLAY_LIVE`, the five live comparisons),
  `route_at_call.c` (the stage's table route at the call) and
  `lease_at_return.c` (the lease transaction's 11 checks through the
  game's own allocator), built with the CD music reader's stage switches
  (round 3's recipe) plus the prototype's `KUI_NATIVE_ZERO_TAIL`, and
  taught the selection (3.6) as `stage_check.c` is.
- **The memory.** This study's model (`run_models.sh`'s), dumped at the
  initializer's entry, at its return and after each of the stage's three
  calls, as the F-1 study made its dumps (`EMU_DUMP`, `EMU_CALL`).
- **The records.** The prototype's (`f01b1d33…` for 1399, `c815e026…`
  for 1400, `77d6f4a2…` for 1232, `0d92cbb9…` for 1233; full digests in
  `outputs/compare-proto-bit26.txt`).
- **Stop rule.** If a check refuses for a program: stop and ask; that
  program waits (both pressings of a game wait together if the cause is
  shared). If a tool cannot take the zero tail or family 5 within about
  an hour's work: stop and ask.
- Report each check per program, with its values.

1. **The base.** K-UI `fb41effd8238` rebuilt by
   [docs/gui-lines.md](gui-lines.md)'s recipe at `fb41effd` (or the
   merged head, if its sources equal `fb41effd`'s) has its recorded
   bytes (`c7da5740…2b792af717`). Reader `36dda6dc085a` rebuilt by round
   3's `build.sh new` has its recorded bytes (`9aab6ad6…6b6115d1`).
2. **Switch off** (the deciding check). At each new commit, the reader
   built by round 3's recipe without `TOY_ZERO_TAIL` (label
   `36dda6dc085a`) gives `9aab6ad6…6b6115d1` exactly. Beside it,
   `vmu_native_program.c` and `vmu_native_heap.c`, preprocessed without
   the switch, equal the base's (whitespace aside).
3. **Host cases:** section 4's, by commit.
4. **The launch check over the 426** (original-backed, production code;
   round 3's `route426.sh` and `route426.c` with this study's
   `make_route426zt.py` and `compare426.py`). Base K-UI against each
   commit:
   - after commit 1, with the new reader's word (`0xFC0003FF`) and the
     base K-UI: every row equal, the module word aside;
   - after commit 2, with the new reader: exactly 1399, 1400, 1232 and
     1233 go from UNSUPPORTED to READY with section 2's families and
     pools, `replayed_prefix` equal to the prefix, not stored, each with
     "reviewed zero tail" first in its log (then "data-word proof": the
     harness's fixture, 3.5); READY goes from 182 to 186;
   - each record equals the prototype's digest (above);
   - every other row equal, apart from the module word;
   - with the accepted reader's word, and with the withdraw value 0:
     every row equal;
   - K-UI's production admission of the CART title route on
     `be05b52800ec`'s actual bytes passes as in round 3 (140 cases).
5. **Other modules** keep their bytes (round 3's `check8.sh`): the
   installed and test dual readers, the physical root, the 24 Windows CE
   recipes and the CART lease reader.
6. **The stage over the records** (this study's `stage_check.sh` and
   `stage426.sh`, built from the new reader's sources with its switches):
   the four replay over their prefixes and pass the release head, the
   coherence check, the placement and the stack rule with the reserve;
   the other 182 records give the base stage's answers.
7. **VGA and the catalog.** `make test-game-vga`;
   `tools/check_native_test_vga.py` on the new reader: the handoff, the
   catalog and the packaged boot stage (AGENTS.md).
8. **The witness test's pins**, as round 3's check 7 read them.
9. **Room** within 3.11's stop rule.

One independent read of the two source commits.

## 6. Delivery

A manual-copy ZIP, named in America/Chicago time with both builds:
`KUI-CD-Music-f1tail1-<DDMMMYYYY>-<HHMM>-CST-<K-UI build>-<reader build>.zip`.
It holds:
- `KUI/boot.kui` and `KUI/runtime.kui`: the new K-UI, identical;
- `KUI/apps/games/retail-native-cdda.kui`: the new reader;
- `KUI/SURVEY/STREAM.TXT`: blank (100 slots, a new ID);
- `CONTROL/KUI/boot.kui`, `CONTROL/KUI/runtime.kui` and
  `CONTROL/KUI/apps/games/retail-native-cdda.kui`: the accepted builds,
  to go back (K-UI `fb41effd8238`, reader `36dda6dc085a`);
- `README.txt`, `INVENTORY.json`, `SHA256SUMS.txt`.

Not in it: KUPs, banks, selection records, settings, cards, saves,
games, other modules (the CART lease reader stays on the card). The
README's first step: confirm that the Diagnostics page's first line
names the new K-UI build (no photo). Both halves must be copied. Before
packaging: `runtime_package verify` on the modules, `--verify-gui` of the
K-UI against the staged software, and `check_gui_lines.py`, as round 3.
Record the K-UI as `installed` in `docs/gui-lines.json`.

## 7. The console round

Background loading New (X), CD music On, Virtual VMU Off; a cold CD boot
from the copied root before each disc (not Restart K-UI). Bring back
`KUI/SURVEY/STREAM.TXT`.

| Run | Disc | Before | Look for |
|---|---|---|---|
| 1 | Vigilante 8: Second Offense, the pressing at hand (PAL or US) | K-UI refused it | "VERIFIED ZERO TAIL" on the launch screen; the game starts and the pad works; music in play for a few minutes, into a match if it can |
| 2 | The other Vigilante 8: Second Offense pressing, if at hand | Refused | The same |
| 3 | Star Wars Demolition, the pressing at hand | Refused | The same, into a battle. The first family-5 row |
| 4 | The other Star Wars Demolition pressing, if at hand | Refused | The same |
| C1 | Sega Extreme Sports (E) | Plays | As before |
| C2 | POD SpeedZone (US) | Plays | As before |

- **The discs.** Whether the owner has them is not known. Run the ones at
  hand; a disc not at hand is not run, and the record says so.
- **Why C1:** the installer's stack condition is the changed statement.
  Its new term is reached only on a zero-tail launch, but the statement
  is new code and runs on every launch. Sega Extreme Sports takes today's
  top-window arm of it (stack `8CFFFFE8`, pool end `8CFC0000`), on
  syMalloc 2.01 with driver 1, as Star Wars Demolition does [count:
  `outputs/stage-named-proto.txt`]. So it must play as before, and if
  Star Wars stops while C1 plays, the stop is in the zero-tail arm or in
  that game. Its one stop on 11 December (the 0x100 page from its own
  fatal-error routine, GAME PR `8C16032A`) is shelved
  ([shelved.md](shelved.md)). If it comes back, record the page's values
  and what was done just before, as shelved.md asks; a second launch of
  C1 then tells a repeat from the shelved stop. Unreal Tournament (E)
  takes the same arm on heap family 1, without that history, and could
  stand in for it (the owner's choice).
- **Why C2:** the reader is a new build, and the relay's new step runs
  on every launch. POD SpeedZone is an ordinary CD music game (heap
  family 1, pool to `8D000000`, its stack in the IP window at the heap
  call): it must play as before.
- Not run: Unreal Tournament, the F-1 rows' games, the pd 1.07 games,
  CART and Super Speed Racing. Check 4 shows their routes and records
  unchanged; check 6 shows the new stage's answers unchanged for every
  other record; CART and Super Speed Racing keep their reader's bytes
  (check 5).
- STREAM.TXT's CRC-32 settles which program ran (section 2).
- End each run as in earlier rounds, and note where the console goes.

**The decision it answers:** does a game whose file ends in its
start-up stack's zeros hold in play with the CD music reader beside it,
with the executable proved as the prefix, the lease over the tail, and
the game's stack above a pool that ends at `8CFFC000`? If yes, round 2
(the restart rows) is next, and Dave Mirra's zero tail is ready for the
late route bind.

**Expected** [inference]: the four start and the pad works. Whether the
music is heard depends on each game's sound driver (Vigilante 8:
AUDIO64 and MANATEE; Star Wars: AUDIO64 [record: the corpus]), which
this study did not read. The controls as before.

| Result | Meaning | Next |
|---|---|---|
| K-UI's refusal text before the bootstrap | No record admitted | Check the Diagnostics line and that the new reader is in place; then K-UI's log. "SDK not recognized" means the row or the cut did not hold: compare the disc's `1ST_READ.BIN` with section 2's CRC-32 |
| A stop page with only the build line, before the game | The hook's guard: the game's real R4, R5 or PR differ from the record | The page's values against 3.4's row. A diagnosis for the strongest model (ask first) |
| "NO MATCHING NATIVE CACHE - SCANNING" without "VERIFIED ZERO TAIL", then page 2 | The stage's zero-tail check refused the image in RAM | Check the reader in place (STREAM.TXT names it); then 3.3 and 3.6 |
| "VERIFIED ZERO TAIL", then page 2 | The replay over the prefix refused the record | 3.6; the record's digest against check 4's |
| Page 3 with the initializer | The allocator's code differs from the record's | Another pressing; check the CRC-32 |
| Page 4 with the pool's begin | The pool's placement or identity | Round 3's 3.5; step 0's placement |
| Page 5 with the stack pointer | The stack rule (the reserve refused), the return address or the pre-allocation: page 5 has these three causes | 3.7 with the page's stack pointer |
| Page 6 with 62 | The lease transaction | Step 0's lease checks |
| Page 10 with 6 or 7 | The table route at the call (the start order) | Step 0 and 3.8's start order |
| FAULT 0x30 during play | The release check refused a game's release | As round 3 |
| The 0x100 page in play | The game left, or started its heap again (a restart, which this round does not handle) | Note the page's values; the same disc with CD music Off |
| A hang with no page | A lease that starves the game; or the game reusing its first stack | [lease-starves-pool.md](lease-starves-pool.md) first; then the same disc with Background loading Off: if it fails there too, it is the game's own |
| The Dreamcast menu where K-UI is expected | The exit pair's hook (exit family 7 in Vigilante 8, 4 in Star Wars) | Diagnose the exit family |
| A control differs (other than C1's shelved stop) | The changed shared lines reached it | Stop. Run it on `CONTROL/` |

## 8. The estimate

- **This round:** step 0 (host, about 1 to 2 hours' work), one build and
  one console round; 0 or 1 fix round [estimate]. The change is small in
  each side, and the four pass every other gate on the host.
- **Playable with CD music On after the round:** 4 programs (2 games) if
  it holds; about 3 of 4 start and play, music heard in 1 or 2 of the 2
  games [estimate; base rate: pd 1.07 round 3, 5 of 5 played, music in
  4].
- **After it** [design]: section 12.

## 9. Model and effort

"The build model" is the one the owner uses for builds; "the strongest
model" is the one the owner keeps for hard work (AGENTS.md).

| Step | Model and effort | Ultracode |
|---|---|---|
| Step 0, F-1's review on the model's memory | The build model, high | off |
| The build from this spec (commits 1 to 3, checks 1 to 9) | The build model, high | off |
| The one independent read | The build model, high, as a separate agent | off |
| Packaging and records | medium | off |
| Reading a console result that is as expected | medium | off |
| Diagnosing a result that is not | The strongest model at max effort. That uses the owner's limited usage of it: ask the owner first | off |
| Round 2's spec (the restart rows) | The build model, max | off |
| Round 3's design study (the late route bind) | The strongest model, max, as F-1's spec (13) and the roadmap say. It uses the owner's usage of it: ask the owner first | off |
| Round 3's spec and build, after the study | The build model, max for the spec, high for the build | off |

## 10. Not established

- Nothing here was built or run on a console. No reader was built, so
  the room figures are estimates.
- Step 0: F-1's steps 4 and 5 and the budget plan, for the four.
- Requests after where the model stops (3 requests each, no title
  screen): menus, play and their loads. Whether a match's loads fit
  beside the lease.
- **Whether the four start their heap again in play.** The model saw one
  entry to the initializer. A second start stops at the reader's 0x100
  page.
- Whether anything in the four reads its first stack, in the tail,
  after the switch. The routine that switches never pops from it (3.2);
  no other code was read for it.
- The five seeds that stopped in the model before the call (3.8), and
  whether 5.2's "under seeds" may be read as "every seed that reaches
  the call" (F-1's six rows had all six).
- How an executable shorter than its file, a pool above `8CFF0000` under
  the game's stack, and a family-5 row behave on a console. Each passes
  on the host.
- Whether the CD music reader plays these games' tracks through their
  sound drivers.
- What the console does at each game's exit.
- **Repeat launches.** These records are not stored, so each launch
  builds its record again. That time (K-UI to the bootstrap) is not
  measured.
- Whether the owner has the four discs.
- For the ten of later rounds: everything in section 12 beyond the
  host facts of 3.1.

## 11. Working names

- The zero tail: the bytes from the prefix to the file's end, ending in
  `0xDEADDEAD`; the prefix: the file less its zero tail, ending where the
  game's pool begins.
- Capability bit 26: `KUI_NATIVE_ZERO_TAIL_BIT 0x04000000`; word
  `0xFC0003FF`.
- Switches: `KUI_NATIVE_ZERO_TAIL` (the reader's stage and entry, and
  three K-UI objects), `KUI_NATIVE_ZERO_TAIL_ALLOWED` (K-UI's withdraw
  value); recipe flag `TOY_ZERO_TAIL`.
- Helpers: `kui_vmu_native_program_zero_tail()`,
  `kui_vmu_native_heap_start_row_extent()`,
  `kui_native_zero_tail_allowed()`, `kui_native_top_stack_reserve_ok()`
  with `KUI_NATIVE_TOP_STACK_RESERVE_MARGIN` (0x100); the stage's
  `native_zero_tail_select()`.
- The lines: K-UI's "Native reader: reviewed zero tail; executable %u of
  %u bytes"; the stage's "VERIFIED ZERO TAIL".

## 12. The later rounds (a sketch)

The order [design], by what each round needs before it can be built:

| Round | Kind | Programs | Soundtrack discs | Needs first | Changes |
|---|---|---|---|---|---|
| 1 (this spec) | The zero tail with the top stack | Vigilante 8: Second Offense ×2, Star Wars Demolition ×2 | 4 | Nothing | K-UI and the reader |
| 2 | The restart rows | Roadsters ×2, Rippin' Riders, Snow Surfers, Spec Ops II | 5 | A spec (the build model, max) | K-UI rows and the reader's worker |
| 3 | The late route bind | F1 Racing Championship, Suzuki Alstare ×2, Dave Mirra ×2 | 5 | A design study (the strongest model, with the owner's go-ahead), then a spec | The reader's stage; K-UI rows; round 1's zero tail for Dave Mirra |

- **Why this order.** F-1's spec (8) put the late route bind second, for
  its reach. Its design is not done, and the study for it needs the
  owner's go-ahead for the strongest model. The restart rows need only a
  spec. Round 1 needs neither, and Dave Mirra needs round 1 anyway. If
  the owner approves the study now, it can run while round 1 or 2 waits
  for the console, and round 3 can come second.
- **Round 2, the restart rows.**
  - Two forms: Roadsters' one slot loaded by two routines (F-1's row
    line 7 refuses it), and the two-slot programs (K-UI's heap scan is
    ambiguous). A row form for each, under the same review (5.2). The
    nearest form K-UI has is Unreal Tournament's reviewed second heap
    start (`kui_vmu_native_heap_reviewed_reinit()`: exactly two listed
    slots, both calls proved with the same pool) [code]; whether it fits
    these was not looked at.
  - The reader stops a game at a second entry to the initializer unless
    it has a handler for that start (Unreal Tournament; H1; H2-A). These
    second routines differ from the reader's 26-instruction routine in 9
    of 26 instructions (Rippin' Riders, Snow Surfers) and 25 of 26 (Spec
    Ops II, Roadsters), compared position by position [record: F-1's
    spec, 8]. A handler is worker code; the worker has 3,588 bytes free
    since room round 2 [record: round 3's delivery].
  - Spec Ops II's second start comes at start-up in the model (step
    55.9 million, the same pool) [program].
  - Roadsters has the least room: 4.10 MB free beside the lease, with no
    request in the model's reach [program, count].
  - When the others start again is not known; assume in play, as Unreal
    Tournament did.
  - Cool Boarders Burrrn (J, 1 to 3 tracks) has the two-slot form too;
    it is outside the 14.
- **Round 3, the late route bind** (Design B, as F-1's spec, 8, names it).
  - The stage binds its SCI route at the heap call. These five set up
    their interrupt table after that call (F1 Racing Championship: the
    table first written at step 5,490,486, after the call at 5,488,079;
    Suzuki and Dave Mirra: route −1 at the call) [record: F-1's spec, 6;
    the F-1 study, section 16].
  - The study must say when and how the reader binds later, safely,
    while the game runs: that is a design question whose wrong answer
    costs console rounds, which is why the records name the strongest
    model for it. **Not started.**
  - Suzuki ×2 also need rows (their call and lease steps pass [record]);
    Dave Mirra ×2 need rows and round 1's zero tail (the check holds at
    their prefixes, 3,712,448 and 3,755,200 bytes; their stack is in the
    IP window, so no reserve) [count: `outputs/zero-tail-form.txt`].
- **The whole step** [estimate]: 3 rounds (4 if the restart rows' two
  forms go separately), 3 or 4 builds and console runs, and 0 to 2 fix
  rounds. The roadmap counts 9 to 12 of the 14 playable.
