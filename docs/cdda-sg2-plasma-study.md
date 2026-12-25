<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Star Gladiator 2 and Plasma Sword with CD music (study)

Written 19 December 2026, 14:50 CST. Docs only: nothing was built
and no console run was asked for. Its host outputs were rerun from
`rerun.sh` the same day and matched byte for byte. Read on the
session model at max effort, not on the strongest model (section 11).
No independent review yet. Evidence:
[evidence/cdda-sg2-plasma-study/](evidence/cdda-sg2-plasma-study/README.md).

It answers owner decision 2 of the
[early SDK leftovers spec](cdda-early-sdk-leftovers-spec.md) and row B4 of
the [per-game triage](cdda-per-game-triage.md). Can CD music On
(Background New, the CD music reader) work for Star Gladiator 2 (J, two
pressings) and Plasma Sword (E, U), 62 CD tracks each?

Tags:
- [code]: this repository's source at `8f5b3a23` (the branch head
  `20151a38` changed docs only);
- [program]: the four programs' machine code, read privately on the
  host, in place (no game bytes are in the repository);
- [count]: a host run's numbers;
- [record]: earlier docs;
- [console]: the owner's runs;
- [inference] and [estimate];
- [design]: this study's proposal, not built.

## Owner decisions

1. **Round 1 with reader M for three discs?** Star Gladiator 2 trial
   (J, 6107181), Star Gladiator 2 (J, T1204M) and Plasma Sword (U,
   T1207N). One trial reader (the standard reader plus three
   memory-fit rows and a capability bit) and one K-UI change (N1).
   - Build at high effort: it reuses accepted machinery (section 11).
   - Expected: about 0.45 that all three play. They share one shape,
     so it is likely all or none [estimate].
   - Recommended: yes, once the B1 RAM-map round has run. That round's
     ZIP expects K-UI `3b9385f0698b`, and this round brings a new K-UI.
     It can share a ZIP and its K-UI with other per-game rounds.
2. **Allow the RAM edits.** Each disc gets six halfword edits in RAM at
   handoff. The reader's stage applies them, as it did Speed Devils
   5b's. Four move the game's memory pool above its program. Two
   shrink its translucent polygon list by 4.8%. Disc files are not
   changed. Recommended: yes. The risk: some see-through effects may
   drop in busy scenes (section 6.3).
3. **Plasma Sword (E): not ready.** Choose one:
   *Owner, 24 December 2026:* "One shared file". Plasma Sword (Europe) goes
   into the same reader file as Star Gladiator 2, its trial and Plasma Sword
   (US). (a) was done on 19 December ([read](cdda-plasma-sword-e-read.md),
   [study](cdda-nine-mb-programs-study.md)).
   - (a) a host read first, at high effort (recommended);
   - (b) build it now, about 1 in 5;
   - (c) shelve it.
4. **No strongest-model step** is asked for (section 11).

Unchanged by this round: Background New with CD music Off stays refused
for all four ("Background loading cannot recognize this game's system
library").

## In short

- **Out of reach today** [console, code, program]. Three things stop
  these discs.
  1. K-UI cannot hold the 9.07 MiB program. It reads it in pieces and
     looks only for pd 1.50's Maple code. With CD music On it answers
     "The CD music reader can't recognize this game's system library.
     Set CD music Off and Background loading Off".
  2. The game's SDK pool starts 32 bytes into the program's code and
     covers the rest of it. The reader's lease at the pool's bottom
     would cover 290,880 bytes of live code.
  3. Even with the pool moved above the program, the game would be 5,408
     to 10,528 bytes short for its vertex buffer.
- **A design exists for three of the four discs** (design M) [design].
  - **The raise:** point the start-up's end-word literal at a new word
    in unused padding (four halfwords). The pool then starts 8 bytes
    past the program.
  - **The cut:** the translucent list goes from 0x177000 to 0x165000
    bytes (two halfwords). That frees 294,912 bytes. Beside its vertex
    buffer the game keeps 4,032 bytes more than it has today.
  - Both are memory-fit edits in the standard reader's stage, the kind
    Speed Devils 5b used. A trial reader M carries the rows.
  - **K-UI's N1:** for a pinned program it cannot hold, K-UI hashes the
    program during its piece read. It then admits a reviewed record
    pinned in its source, through every ordinary gate.
- **New:** N1 (partial precedent: the mapping hint), a record composed
  from two discoveries, and the raise as an edit. **Reused:** the rest
  (section 6.4).
- **Yield** about 0.45 in round 1, about 2 in 3 after one fix
  [estimate]. **Effort:** one build session at high effort; packaging
  at medium.
- **Plasma Sword (E)** starts its SDK twice, with a Maple finish
  between. The reader's controller-shutdown proof refuses pd 1.09.
  Not ready (section 8).

## 1. The programs

### 1.1 Identity and layout

[program: `rows.txt`, `layout.txt`]

| Row | Disc | Bytes | CRC-32 | Ends at | Code from |
|---|---|---|---|---|---|
| 1230 | Star Gladiator 2 trial (J, `6107181` V1.000) | 9,513,816 | `780DCABA` | `8C922B58` | `8C804EA0` |
| 1231 | Star Gladiator 2 (J, `T1204M` V1.002) | 9,514,072 | `3235BBF6` | `8C922C58` | `8C804EA0` |
| 890 | Plasma Sword (E, `T7005D  50` V1.001) | 9,518,936 | `F28415D1` | `8C923F58` | `8C805560` |
| 891 | Plasma Sword (U, `T1207N` V1.001) | 9,514,104 | `0B9BD71C` | `8C922C78` | `8C804E80` |

- The SHA-256 values are in the evidence README.
- Each disc has 66 tracks: 63 audio, 62 in the high-density area
  [count]. Test 84's old 64-slot map refused Plasma Sword for them
  [record]. Readers now publish 160 slots [code:
  `native_map_capacity.h`]. Whether the owner's card copies fit was
  not checked here.
- 1230's layout, from crt0's region words:
  - `8C010000`–`8C0AF200`: 651,776 bytes, mostly non-zero. Not read
    further.
  - `8C0AF200`–`8C804EA0`: 7,691,424 bytes the file holds as zeros (324
    non-zero bytes). crt0 clears up to `8C804EA0`.
  - `8C804EA0`–`8C922B58`: the code, 1,170,616 bytes.
- So the file carries the game's zeroed memory. That is why it is
  9.07 MiB [inference].
- The other three have the same shape at their own addresses.

### 1.2 The start-up and the pool

[program: `rows.txt`, `facts.txt`; 1230's addresses]

- The main set-up `8C806760` calls the SDK start-up `8C862D00` once
  (`8C80678A`).
- The start-up reads the end word `8C0A0594` twice, through the literal
  `8C862DCC`. The word holds `8C804EA0`.
  - top = (word & `E0000000`) | `0D000000` = `8D000000`;
  - begin = (word | `80000000`) & ~31;
  - R4 = begin + 32 and R5 = top − begin − 32;
  - then it calls the DIRECT32 initializer `8C8C5BC4` through the slot
    `8C862DD8` (`8C862D48`).
- Today the pool is `8C804EC0` + `0x7FB140`, to `8D000000`.
  1,170,584 program bytes lie at or above its start: all of the code
  but its first 32 bytes.
- crt0 reads the same end word through its own literal, as the end of
  its zero fill. The start-up stores begin at @(12,r15) and never reads
  it again.
- Eleven halfwords of `0x0900` padding follow the start-up's last branch
  (`8C862DAA`–`8C862DC0`). No load and no branch reaches them.
- The allocator hands out blocks from the top down.
- The game's heap grows down toward its own code. If the vertex buffer
  is its first block, 285,472 bytes lie between the buffer and the
  program's end. A game that took more would write over its own code.
  So today the game uses at most that much beside the buffer, unless
  the top of its code is dead once it runs [inference].

### 1.3 Who uses the pool

[program: `heap-users.txt`, `file-load-calls.txt`, `above-end.txt`]

- Six code sites call the allocator: 0x2000 twice, 0x30, the vertex
  buffer, and two computed sizes.
- Plasma Sword (E) has a seventh: 0x300800 at `8C8B4152`, in its first
  start's selection screen.
- **The vertex buffer** (1230):
  - the set-up `8C8C8952`, called at `8C8067A6`;
  - opaque list 0x2EE00 (literal `8C8068E0`), translucent list 0x177000
    (literal `8C8068DC`), the other three lists 0;
  - request 4 × sum + 0x160 = 6,912,352 bytes; block 6,912,384.
- **The first computed size** (`8C8CFC8A`) sits in a function that
  opens a file, takes its size, allocates size × 2048 + 8, reads the
  file and closes it. The names come from the order of the calls
  [inference]. So the game loads whole files into the pool. Their
  largest size was not read.
  *Corrected 25 December 2026:* the program itself never loads files into
  the pool. Only the logo's program can
  ([study](cdda-nine-mb-programs-study.md)).
- **The second computed size** (`8C8CFD9A`) takes its size from data.
  Not read.
- **Words that name RAM above the program's end:** 11 distinct values.
  - Code loads one, `ACC00000`.
  - Three sit in the data area.
  - Seven sit inside code that no load names; they are instruction
    pairs, not addresses [inference].
  - Every one lies at or above `8C9B0680`. So each is inside the vertex
    buffer both today and after the cut.

### 1.4 Sound and libraries

[program: `sound.txt`, `libraries.txt`]

- All four carry the same `MANATEE.DRV`: 33,568 bytes, SHA-256
  `64c38a8d…f423`.
  - Test 90's driver model lists one MANATEE 1.01.40 image, this one:
    family 2, channels 61 and 62, ring 0x15000 [record].
  - Tetsuman's MANATEE 1.01.40 played on channels 61 and 62 in Tests 88
    to 91 [console]. That it is the same file is an inference.
- Sound library sd 1.00.15, with no 0/64/0 split call.
- The SDK builds, the same in all four: pd 1.09, syInt 1.05, syMalloc
  1.05, sd 1.00.15, KAMUI 1.05, Ninja 01000078.
- **Wetrix+ (US, row 1444)** has the same pd, syInt, syMalloc and sd
  builds, with KAMUI 1.10 and Ninja 01100098 [program].
  - It played 99.8 s of music, none dry, on reader `2e92c839c1aa` with
    K-UI `daa1ec0316e1` (12 December) [console, record].
  - It is DIRECT32, like these four [record].
  - That run first proved the stage's pd 1.09 path (`TOY_EARLY_SDK`).
    The standard reader `78b9fec622e6` is built with the same switch
    [code: `build_readers.sh`].

### 1.5 Plasma Sword (E) starts twice

[program: `start-calls.txt`, `facts.txt`, `controller-finish.txt`]

- Its 50/60 Hz screen `8C8B3F60` always calls the start-up (`8C8B3FCA`).
  It then calls the vertex-buffer set-up for a small buffer (40,752
  bytes).
- The main function calls, with no branch between: the 50/60 Hz screen,
  the shut-down `8C863728`, then `8C8A0D20`. That reaches the second
  start-up call (`8C806E4C`) and the full vertex buffer (`8C806E68`).
- The heap finish `8C8C6F3A` is empty. The second start sets the heap
  up again.
- The shut-down reaches the SDK's Maple finish (`8C8BF5EE`). Details
  in section 8.
- The other three discs call the start-up once.

## 2. Why there is no room today

- **K-UI cannot check the program** [code, record].
  - K-UI tries to hold the whole program. On the console it had
    7,700,480 bytes unclaimed at start-up and 4,530,176 later (27
    November) [record].
  - The program does not fit, even after K-UI frees its menu music
    [code].
  - `native_cache_scan_large` then reads it in pieces for its CRC. It
    looks for pd 1.50's Maple code, which pd 1.09 does not have. The
    answer is UNSUPPORTED [code].
  - With the Background reader, Plasma Sword (U) got exactly that
    answer on 27 November (K-UI `53a33ec708ab`). The read in pieces
    took 12.3 s of 19.4 s [console, record].
- **The pool covers the code** [program].
  - With the program held whole, as on the host, the record is refused
    with POOL_OVERLAP for all four [record: the leftovers run].
  - The lease (0x47000 + 64 bytes) at today's pool bottom would cover
    `8C804EC0`–`8C84BF00`. The main set-up `8C806760` is inside, and it
    runs on after the start-up returns.
- **The game's room is small.** 285,472 bytes beside the vertex buffer
  today. The lease alone is 290,880 bytes.

## 3. Where a lease could live

| Home | Room for the game beside its buffer | Evidence | Verdict |
|---|---|---|---|
| Today's pool bottom (`8C804EC0`) | – | [program] the lease would cover live code | No |
| The raised pool's bottom (`8C922B60`), no cut | −5,408 (1230) to −10,528 (890): the buffer does not fit | [program] arithmetic | No |
| **Raise and cut** | 289,504 (1230); +4,032 against today on all four | [program] arithmetic; the game's real peak [not measured] | **Design M** |
| Raise with the CART reader's 0x37000 lease, no cut | 60,128 against 285,472 today | [program]; one user loads whole files | No |
| A tail lease (the pool's top) | the same as the raise | [code] K-UI wants the whole pool outside the program, so it needs the raise anyway | No gain |
| A reviewed RAM arena (kind 3, B1's home) in the zeroed area | unknown until mapped | [record] needs a console RAM map; the map build cannot run on these programs without a K-UI change; the CD music reader never ran on an arena | Later, only if M fails on room |
| Dead code at today's pool bottom | – | [program] the main set-up runs on after the start-up | Ruled out |

The raise and cut for each disc [program: `rows.txt`]:

| Row | New word | Literal redirected | Pool after the raise | Room: today | Raise only | Raise and cut |
|---|---|---|---|---|---|---|
| 1230 | `8C862DAC` = `8C922B40` | `8C862DCC` → `8C862DAC` | `8C922B60` + 0x6DD4A0 | 285,472 | −5,408 | 289,504 |
| 1231 | `8C862D8C` = `8C922C40` | `8C862DAC` → `8C862D8C` | `8C922C60` + 0x6DD3A0 | 285,216 | −5,664 | 289,248 |
| 891 | `8C862D6C` = `8C922C60` | `8C862D8C` → `8C862D6C` | `8C922C80` + 0x6DD380 | 285,184 | −5,696 | 289,216 |
| 890 | `8C86368C` = `8C923F40` | `8C8636AC` → `8C86368C` | `8C923F60` + 0x6DC0A0 | 280,352 | −10,528 | 284,384 |

1230's memory, today and with design M:

| Span | Today | Design M |
|---|---|---|
| Program | `8C010000`–`8C922B58` | the same |
| Pool | `8C804EC0`–`8D000000` | `8C922B60`–`8D000000` |
| Lease with its headers | refused | `8C922B60`–`8C969BA0` |
| Room beside the buffer | 285,472 | 289,504 |
| Vertex buffer (if first) | `8C968680`–`8D000000` | `8C9B0680`–`8D000000` |

- The cut is the smallest 4 KiB step that keeps at least today's room
  [count].
- The order of the game's allocations was not read. The comparison
  holds whatever the order, because the total is the same [inference].

## 4. What K-UI needs

- **Today's route** (CD music On, Background New, Virtual VMU Off)
  [code]:
  1. No trial row names these pressings, so they take the standard
     reader.
  2. K-UI cannot hold the program and reads it in pieces.
  3. UNSUPPORTED gives the CD music refusal.
- **N1 adds one path** [design].
  - It runs only when the reader publishes extension bit 2 and a
    reviewed row pins the program's size.
  - The same piece read then also computes SHA-256.
  - If the CRC-32 and SHA-256 equal the row's, K-UI takes the row's
    record instead of discovering one. The record goes through every
    gate the ordinary path uses, in the same order. Then K-UI seeds the
    reader with it.
  - Otherwise the answer is today's.
- **Precedent** [code]: the mapping hint (`native_cache_hint_admitted`)
  admits a stored record without discovery. It leaves the image hash
  to the stage, which hashes its own loaded copy. N1 differs in two
  ways: the record is pinned in K-UI's source, not read from the card;
  and K-UI hashes the program itself.
- **Why a trial reader** [design, inference]:
  - The edits live in the reader's stage. Put in the standard reader,
    they would change its bytes for every game. They are identified by
    CRC, so other games would not take them. But the standard reader's
    accepted bytes would no longer be the ones the console runs proved.
  - Bit 2 ties N1 to a stage that applies the raise. A record with the
    raised pool on a reader without the raise would fail at the game's
    first heap call.
  - The trial route pins each pressing by size, CRC-32 and SHA-256, and
    the reader file by build, size and CRC-32 [code].
- **A trial reader alone is not enough.** K-UI decides before any reader
  runs [code]. So K-UI changes either way.

## 5. The designs, ranked

| # | Design | Discs | New | Rounds | Yield [estimate] |
|---|---|---|---|---|---|
| 1 | **M**: raise and cut in trial reader M; K-UI N1 | 1230, 1231, 891 | N1; the composed record; the raise as an edit | 1, or 2 with a fix | about 0.45 in round 1 |
| 2 | P: M plus 890's row, a second-start row and the controller across the Maple finish | 890 | a DIRECT32 start row for a second start; the pd 1.09 Maple finish | after M | about 1 in 5 today |
| 3 | M with the CART reader's 0x37000 lease and no cut | three | the CART route for them | – | low: 60,128 bytes of room |
| 4 | A RAM arena in the zeroed area (B1's home) | four | a K-UI change for the map build; arenas on the CD music reader | 3 or more | not known |
| 5 | K-UI starts M unchecked and the stage discovers after an early edit | three | stage code that edits before its discovery; the stage's discovery time on 9.5 MB | 2 or more | lower than M |
| 6 | Shelve | – | – | 0 | – |

- The tail lease and the dead-code route give nothing (section 3).
- Honest yield: kits D and L failed on causes their host checks did not
  model. The C-L kits' first runs gave 10 of 14 discs [record]. M has
  more new parts than a C-L kit, so it is put lower.

## 6. Design M

### 6.1 The edits

[program: `rows.txt`; offsets are in the program file, halfwords
little-endian; (offset, expected, new)]

- **1230** (`6107181` V1.000 J, 9,513,816, `780DCABA`):
  `{0x7f68dc,0x7000,0x5000}`, `{0x7f68de,0x0017,0x0016}`,
  `{0x852dac,0x0900,0x2b40}`, `{0x852dae,0x0900,0x8c92}`,
  `{0x852dcc,0x0594,0x2dac}`, `{0x852dce,0x8c0a,0x8c86}`.
- **1231** (`T1204M` V1.002 J, 9,514,072, `3235BBF6`):
  `{0x7f68dc,0x7000,0x5000}`, `{0x7f68de,0x0017,0x0016}`,
  `{0x852d8c,0x0900,0x2c40}`, `{0x852d8e,0x0900,0x8c92}`,
  `{0x852dac,0x05d4,0x2d8c}`, `{0x852dae,0x8c0a,0x8c86}`.
- **891** (`T1207N` V1.001 U, 9,514,104, `0B9BD71C`):
  `{0x7f68bc,0x7000,0x5000}`, `{0x7f68be,0x0017,0x0016}`,
  `{0x852d6c,0x0900,0x2c60}`, `{0x852d6e,0x0900,0x8c92}`,
  `{0x852d8c,0x06b4,0x2d6c}`, `{0x852d8e,0x8c0a,0x8c86}`.
- 890, kept for P (`T7005D  50` V1.001 E, 9,518,936, `F28415D1`):
  `{0x7f6fa0,0x7000,0x5000}`, `{0x7f6fa2,0x0017,0x0016}`,
  `{0x85368c,0x0900,0x3f40}`, `{0x85368e,0x0900,0x8c92}`,
  `{0x8536ac,0x06b4,0x368c}`, `{0x8536ae,0x8c0a,0x8c86}`.
- The first two edits are the cut (the translucent size literal). The
  next two write the new word into padding. The last two point the
  start-up's literal at it.
- No edit meets a VGA span of the same program's profile
  [count: `vga-overlap.txt`].

### 6.2 Why the raise holds

[program: `facts.txt`, `rows.txt`]

- Only the start-up's literal moves. crt0 keeps its own literal, so its
  zero fill is unchanged.
- The end word itself is unchanged. Code reads it in three places:
  crt0 and the start-up's two loads.
- The start-up computes begin = `8C922B40`, R4 = `8C922B60` and
  R5 = 0x6DD4A0, ending at `8D000000`.
- The stacked begin is never read again, so nothing else sees the
  change.
- The padding is not reached by any load or branch.

### 6.3 Why the room holds, and what it costs

- The game keeps 4,032 bytes more beside its buffer than today
  [program].
- It does not need more than today's room, unless the top of its code
  is dead once it runs [inference, 1.2].
- The cut takes 73,728 bytes from the translucent list (4.8%). Its real
  use per frame was not measured. A busy frame might lose some
  see-through polygons, or break [inference]. KAMUI's behaviour when the
  list fills was not read.
- Precedent: Speed Devils 5b's edits were size cuts too. Races loaded.
  Its garbled menu textures have no established cause [record].

### 6.4 Reused and new

**Reused:**
- the memory-fit catalog in the standard reader's stage (`TOY_MEMORY_FIT`;
  on a console once, Speed Devils 5b, where the edit ran [inference]);
- the trial route and its gate (the C-L kits and reader V);
- the extension word `KUIXRL02` (kit J);
- every admission gate the ordinary path and the hint use;
- the pd 1.09, syInt, syMalloc and sd builds that played on Wetrix+
  (US);
- the DIRECT32 heap and pd 1.09's driver family 4, as accepted;
- the MANATEE 1.01.40 driver (Tetsuman).

**New:**
- N1: K-UI admits a program it cannot hold, through a record pinned in
  its source;
- the record is composed from two discoveries (section 7.3);
- the raise: a new word in padding and a literal pointed at it.

### 6.5 Yield, effort and launch time

- **Yield** [estimate]: about 0.45 (0.3 to 0.6) that all three play in
  round 1; about 2 in 3 after one fix. The risks, roughly in order:
  - something the host checks do not model (as with kits D and L);
  - the cut, if the game's real peak is higher than its designers'
    margin;
  - the stage's replay of the composed record, or its first heap call;
  - the music driver on these discs;
  - N1 on the console (host-checked at the console's memory limits).
- **Effort:** one build session at high effort (commits 1, 3 and 4, the
  tool, the tests and the checks). Packaging and records at medium.
- **Launch time** [estimate]: K-UI's preparation about 24 s: the 19.4 s
  of 27 November, plus about 4.3 s to hash 9.3 MB (3.8 to 9.5 s at the
  measured rate). The stage's load and hash of 9.5 MB: not measured.
- **Repeat launches** store nothing. Every launch reads and hashes the
  program again [design].

## 7. The spec

Base: the branch head, merged with current Main first. Run
`python3 tools/check_gui_lines.py` from the clean checkout before any
K-UI build. The B1 RAM-map round should have run first (owner
decision 1).

One behaviour change per source commit. Docs and evidence in their own
commits. Every claim tagged host-checked or console-run.

### 7.1 Commit 1: the reader rows and bit (switch off)

`TOY_SG2` defaults to 0. With it off, every reader builds to its
delivered bytes.

- `include/kui/game_memory_fit_catalog.inc`: three edit arrays
  (`kui_memory_fit_sg2_trial_jp`, `kui_memory_fit_sg2_jp`,
  `kui_memory_fit_plasma_us`) with the edits of 6.1, and three
  profiles, all under `#if defined(KUI_NATIVE_SG2) && KUI_NATIVE_SG2`:
  - `{"6107181","V1.000",'J',9513816u,0x780dcabau,…,NULL,0,NULL,0}`;
  - `{"T1204M","V1.002",'J',9514072u,0x3235bbf6u,…}`;
  - `{"T1207N","V1.001",'U',9514104u,0x0b9bd71cu,…}`.
  - The comment names this study and each edit's reading.
- `include/kui/native_extension_capability.h`:
  `#define KUI_NATIVE_LARGE_ROWS_BIT 0x00000004`. Bit 1 stays kit K's.
- `src/loader/retail_entry.S`: publish the word under
  `KUI_NATIVE_AIRFORCE || KUI_NATIVE_SG2`. Its bits are the Airforce
  bit if `KUI_NATIVE_AIRFORCE`, else `KUI_NATIVE_LARGE_ROWS_BIT`. Kit J's
  bytes stay the same.
- `Makefile.vmu-native-toy-suite`:
  - `TOY_SG2 ?= 0` with the other defaults;
  - a block that requires `TOY_MEMORY_FIT=1` and `TOY_EARLY_SDK=1` and
    `TOY_AIRFORCE=0`, then adds `-DKUI_NATIVE_SG2=1` to `$(STAGE_OBJ)`
    and to `$(BUILD)/entry_asm.o` only (`private FLAGS`), with the
    header and the config file as their dependencies; any other value
    is an error;
  - the config writer prints `TOY_SG2=1`.
- Tests:
  - `tests/test_game_memory_fit.c` built once more with
    `-DKUI_NATIVE_SG2=1`: each profile's edits apply on a fixture whose
    halfwords match, and none applies on a mismatch;
  - `tests/test_stage_memory_fit.py` gains `--sg2`: the three rows and
    the line texts are in M's linked stage, and the handoff applies VGA,
    TV, then memory fit;
  - a word check: M's module has `KUIXRL02`, version 1, bits 4, at
    payload offset 0x0F0; the standard reader and every kit but J have
    no word; J's is unchanged.

### 7.2 Commit 2 (evidence): M's recipe

- `docs/evidence/cdda-sg2-round-1/build_m.sh`: the standard reader's
  recipe (`E1B` + `TOY_EXIT_J=1 TOY_R3_ROWS=1`) plus `TOY_SG2=1`,
  labelled with the commit that adds the script, as `build_v.sh` was.

### 7.3 Commit 3: K-UI N1 (switch off)

`GUI_LARGE_ROWS ?= 0` in `Makefile.dc`. With it off, K-UI builds to its
current bytes.

- `Makefile.dc`: with `GUI_LARGE_ROWS=1`,
  `build/dc/src/apps/games_retail.o: CPPFLAGS += -DKUI_NATIVE_LARGE_ROWS=1`
  and its Makefile dependency; any value but 0 or 1 is an error.
- `src/apps/games_native_large_rows.inc` (generated, below):
  `struct native_large_row {uint32_t bytes,crc; uint8_t sha256[32],digest[32],wire[1024];}`,
  three rows. The records hold addresses, families, sizes and the
  image's hash [code: `struct kui_vmu_native_resolution`].
- `src/apps/games_native_cache.inc`, under the switch:
  - include `kui/native_extension_capability.h` and
    `kui/vmu_native_stage_window.h`, and the generated rows;
  - `native_large_row_find(package,dual,bytes)`: NULL unless
    `kui_native_extensions_published(...) & KUI_NATIVE_LARGE_ROWS_BIT`;
    then the row with this size (sizes are distinct, and the test
    checks it);
  - `native_cache_scan_large` gains `package`, `slot` and `dual_lease`
    from its one caller. With a row, it runs `kui_sha256_update` on each
    piece beside the CRC. At the end:
    - CRC and SHA equal the row's: set `source_proof->complete`,
      `crc32` and `sha256`, and return `native_cache_large_admit(...)`;
    - otherwise log "Native reader: this %u-byte program is not the
      reviewed one" and give today's witness answer.
  - `native_cache_large_admit(row,map,package,slot,dual_lease,log)`:
    1. `kui_vmu_native_resolution_cache_record_digest` of the row's wire
       equals the row's digest;
    2. `kui_vmu_native_resolution_cache_inspect_config` decodes it;
    3. its image bytes, load address and image SHA equal the program's;
    4. `kui_native_reader_admits_sdk_proof` → else READER_TOO_OLD;
    5. `kui_vmu_native_pool_overlaps_program` → POOL_OVERLAP;
    6. `native_cache_pool_small` → POOL_SMALL;
    7. `kui_vmu_native_pool_meets_stage` → POOL_STAGE;
    8. no arena and an initializer slot, else UNSUPPORTED;
    9. `kui_vmu_native_cache_seed_fill` → READY.
    - Steps 4 to 7 log the ordinary path's lines. A failure at steps 1
      to 3 logs "Native reader: the reviewed record does not decode"
      and returns UNSUPPORTED. READY logs "Native VMU mapping: reviewed
      record for a program read in pieces; the stage checks the image".
  - Forward declarations as needed; every other program's path is
    unchanged.
- A host-only hook, `#ifdef KUI_NATIVE_CACHE_CAPTURE`, just before the
  pool rules in `native_cache_prepare_repeat`. It hands the tool the
  wire and record the production path built. Precedent:
  `KUI_NATIVE_CACHE_BOOT_ALLOC`. K-UI's build never defines it.
- `tools/native_large_rows.c` and `.sh` (built like
  `real_route_prod.sh`, with `games_retail.o`'s switches and M's
  module). For each program:
  1. Run the production path on the unedited program, held whole, and
     capture its record (A).
  2. Apply M's catalog row to a copy in memory. Run it again (B). B
     must pass the pool rules and the reader's admission.
  3. A and B must differ only in `driver.image_sha256`,
     `call.entry_begin` and `call.entry_bytes`. B's two call values
     must equal the start-up arithmetic from the row's new word W:
     W + 32 and `8D000000` − W − 32. If anything else differs, stop and
     report: the design's premise fails.
  4. Compose: A with B's two call values. Encode it and take its
     digest.
  5. `kui_vmu_native_resolution_cache_replay` of the composed record on
     the unedited program, with that digest, must return true and give
     the composed values. This is the call the stage makes on the copy
     it loads.
  6. Write the row: size, CRC, SHA, digest, wire.
- `tests/test_games_native_large_rows.c` and `.py`:
  - without the programs: each row decodes at the current epoch
    (`KUI_VMU_NATIVE_RESOLUTION_DETECTOR_EPOCH`, 8); its digest matches;
    its size, CRC and SHA equal the trial row's; its call values equal
    the arithmetic from the catalog's new word; it passes the pool rules
    with the standard lease; sizes are distinct;
  - fixtures: a module without bit 2, or a size with no row, never
    enters N1; a CRC or SHA mismatch logs the line and gives the
    witness answer;
  - with the programs (corpus path set): SHA and CRC match; the replay
    of step 5; steps 2 and 3 again.
  - An epoch change fails the test until the tool regenerates the rows.

### 7.4 Commit 4: N1 on, and the three trial rows

The one behaviour change: three pressings take reader M, admitted
through N1.

- `Makefile.dc`: `GUI_LARGE_ROWS ?= 1`.
- `src/apps/games_cdda_trials.inc`:
  - `trial_m = {"0:/KUI/apps/games/retail-native-cdda-m.kui", <build>, <bytes>, <crc>}`
    from M's built module;
  - three rows after Viva's:

```c
        /* Star Gladiator 2 trial, Japan (docs/cdda-sg2-plasma-study.md) */
        {"6107181","V1.000","J",9513816u,0x780dcabau,
            {0x21,0xd8,0x07,0x72,0x19,0x9f,0x15,0x9d,0x2f,0xfe,0x5d,0x75,0x89,0x09,0x1f,0xb9,
             0x1e,0xad,0x3c,0xd5,0xb3,0x92,0xe6,0xb4,0x7d,0xad,0x1e,0x08,0x8c,0x18,0xbb,0x5f},&trial_m},
        /* Star Gladiator 2, Japan */
        {"T1204M","V1.002","J",9514072u,0x3235bbf6u,
            {0x7b,0x33,0xbd,0xd5,0xa6,0x6a,0x91,0x9d,0x8b,0x92,0x59,0x4d,0xca,0x8a,0x28,0xa3,
             0xd5,0xb5,0xc4,0x84,0x84,0x34,0x2c,0x58,0x7c,0x0d,0x4d,0x5a,0x63,0x4d,0x60,0x37},&trial_m},
        /* Plasma Sword, US */
        {"T1207N","V1.001","U",9514104u,0x0b9bd71cu,
            {0x92,0x56,0x24,0x72,0x0f,0xa1,0x82,0x5f,0x9b,0x10,0x7c,0xbe,0x86,0x0e,0x16,0x8a,
             0xe3,0x91,0xf7,0x80,0x46,0xdf,0x8c,0x35,0x16,0xa1,0xe4,0xa9,0xdc,0x9d,0x49,0x3d},&trial_m},
```

- The trial gate then needs nothing new. N1 sets `source_proof`
  complete with the CRC and SHA, and returns READY [code: games_retail.c,
  the C-L trial gate].

Then the docs commit and the evidence commit, separately.

### 7.5 Host checks

- **Every accepted reader:** `build_readers.sh` (combined round) after
  commit 1. The standard `78b9fec622e6`, Expendable, CART, C, D, F, G,
  H, I, J, L and V rebuild byte for byte. Only then update
  `reader_inputs_sha256` in `config/distribution.json`.
- **M against the standard:** only the stage and entry objects differ,
  and the package bytes that hold them. `make -n` shows the switch on
  those two objects only.
- **VGA:** `make test-game-vga`; `tools/check_native_test_vga.py` on M;
  M's linked catalog holds the four programs' VGA profiles; the memory
  fit and VGA halfwords are disjoint (as `vga-overlap.txt`).
- **Memory fit:** `tests/test_game_memory_fit` and
  `tests/test_stage_memory_fit.py --build --sg2`. No TV or low-keep
  entry meets the six halfwords.
- **The tool and its test** on the four originals (890 only as "no row").
- **The production route** (`real_route_prod.sh`) over the 426 programs,
  at the console's limits 7,704,576 and 4,730,880:
  - the standard module with the new K-UI gives the same answers as
    with K-UI `3b9385f0698b` (the combined round's run);
  - M's module: only the three move, UNSUPPORTED → READY; 890 is
    unchanged; the three logs show N1's lines and a hash over the whole
    program.
- **The trial routing** (`trial_route.py`), runs A, B and C over the 18
  rows. Its SDK answer is the harness's, so it checks routing and pins
  only.
- **K-UI bytes:** with `GUI_LARGE_ROWS=0`, K-UI is byte-identical to the
  base. With it on, only `games_retail.o` and the label objects differ.
- `tools/stage_distribution.py --verify-gui`;
  `tests/test_games_native_witness.py`.
- **Delivery:** `check_gui_lines` from a clean checkout; record the K-UI
  as `installed` in `docs/gui-lines.json`.

### 7.6 Console run

- **K-UI:** the round's new build. The owner confirms the Diagnostics
  page's first line as usual.
- **Settings:** CD music On, Background loading New (X), Virtual VMU
  Off, RAM patches Off. Cold boot from CD before each launch. Either
  cable; with VGA the VGA patch applies too.
- **Runs**, one launch each:
  1. Star Gladiator 2 trial (J, 6107181 V1.000), CRC-32 `780DCABA`;
  2. Star Gladiator 2 (J, T1204M V1.002), CRC-32 `3235BBF6`;
  3. Plasma Sword (U, T1207N V1.001), CRC-32 `0B9BD71C`.
- **Look for:**
  - K-UI starts the game, after a preparation of about 24 s;
  - the bootstrap shows `MEMORY FIT: <product>` (the video catches it);
  - music in the menus, and in one match with special moves and
    see-through effects;
  - no soft reset.
- Save a report at the menu after the match (port A, both triggers and
  A+B+X+Y for about 3 s, "REPORT SAVED TO SD", then Start).
- **Bring back:** `launch-timing.txt`, `KUI/SURVEY/STREAM.TXT`, a photo
  of any page, and the refusal text if K-UI refuses.
- **No control.** N1 acts only for a reader that publishes bit 2 and a
  pinned size, and the rows act only on the three CRCs. Host checks show
  every other program's route, record and reader bytes unchanged.

Reading the result:

| Seen | Meaning | Next |
|---|---|---|
| "C-L trial SDK check incomplete" | N1 did not reach READY | the N1 log line above it |
| "C-L trial game checksum mismatch" | another pressing | the disc's CRC |
| "C-L trial reader mismatch" or "missing" | the M file | the card's files |
| `MEMORY FIT: NOT APPLIED`, then a 0x100 page | the stage refused the edits | the catalog against the program |
| A 0x100 page at the start | the first heap call does not match the record | the composed record (7.3 step 3) |
| Another start page | replay or placement | the page's phase and detail |
| A stop page with REJECT 3 and SP below `8C008000` | the game's stack reached the reader's resident | [Viva's diagnosis](cdda-viva-stack-diagnosis.md) |
| A hang, or garbled screens | the pool or the cut | [lease-starves-pool.md](lease-starves-pool.md) first |
| See-through effects missing | the cut | a smaller cut needs a smaller lease |
| Silent music while the game runs | the playback path | `STREAM.TXT` |

### 7.7 What stays unmeasured

- The game's real pool use beside its buffer, and its largest file
  load.
- The translucent list's use per frame.
- The stage's load and hash of 9.5 MB.
- The programs' stack depth (Viva's failure was its stack).
- Soft reset, saves to a real VMU, repeat launches, Virtual VMU On.
- Background New with CD music Off (still refused).
- Plasma Sword (E) (section 8).

## 8. Plasma Sword (E)

[program: `start-calls.txt`, `facts.txt`, `controller-finish.txt`;
code: the H2 spec]

- **Its raise and cut are ready** (6.1). Both start-up calls run the
  same function, so both get the raised pool.
- **It starts the SDK twice.** The first start's lease would be taken at
  the first heap call. The second start sets the heap up again. The
  reader needs a start row for that second start. H2-A has such rows,
  but none in DIRECT32 form; kit G's form is the nearest. New.
- **Its shut-down reaches the SDK's Maple finish** `8C8BF5EE`
  (`8C863728` → `8C8B4F5C` → `8C8B78D8`).
  - A byte at `8C7AE181` gates the call (`8C8B4F72`). The start-up's
    callee `8C8B4B80` sets it to 1 (`8C8B4BBE`). So the finish runs on
    every shut-down.
  - Against the body the reader's controller-shutdown proof binds: 58
    of 82 halfwords match. At +116 the program branches over a 62-byte
    literal pool; the remaining 23 halfwords match 62 bytes later. The
    long literals match. The word literals are 0x10EC where the proof
    wants 0x10F4.
  - The proof refuses any family but 1. pd 1.09 is family 4 [code].
  - For a refused family, the H2 spec says a completion after the
    shut-down stops with 0x47 [record]. Whether the pad server runs
    between the finish and the end of the shut-down was not read.
- **Music after a start again** has never been shown on a console
  [record].
- **Options:**
  - (a) a host read first, at high effort: the pad server across the
    shut-down, and how a DIRECT32 second-start row would bind
    (recommended);
  - (b) build P now: about 1 in 5 [estimate];
    *Update, 25 December 2026:* there is no reader file P. See the owner's
    decision of 24 December at the top of this page
    ([study](cdda-nine-mb-programs-study.md)).
  - (c) shelve it.
- If a pd 1.09 controller-shutdown proof is needed, that is a mechanism
  with no precedent: a spec at max effort.

## 9. Corrections to the leftovers spec (2.2)

| It says | This study finds |
|---|---|
| "About 1.1 MB of non-zero program bytes lie past the pool's start" | Right in size, and sharper: the pool starts 32 bytes into the code and covers the rest of it, 1,170,584 bytes for 1230 [program] |
| "K-UI has about 7.87 MB free for a program" | 7,700,480 bytes unclaimed at start-up and 4,530,176 later, on 27 November [record]. Under 9.07 MiB either way |
| "can't recognize this game's system library" [inference; not run] | Run on the console on 27 November with the Background reader, Plasma Sword (U), K-UI `53a33ec708ab` [console, record]. With CD music On the same function gives the CD music text [code] |
| No precedent for "a K-UI check of a program it cannot hold whole" | Partial precedent: the mapping hint admits a stored record without discovery [code] |
| "a reader lease that is not at the pool's bottom, or a proof that the program's bytes there are dead" | Neither is needed: the raise moves the pool's bottom above the program, and the cut restores the room. The dead-bytes route is ruled out: the main set-up runs on after the start-up [program] |
| Plasma Sword (E) as "T7005D-50" | The IP field is `T7005D  50` (two spaces); K-UI's metadata keeps that [program] |
| (not covered) | Plasma Sword (E) starts its SDK twice, with a Maple finish between (section 8) [program] |

For the triage's B4 row: for three discs, the reader side is reuse.
What is new is one K-UI path with partial precedent and one edit form.

## 10. Not established

- Whether the top of the code is dead once the game runs (not needed by
  M).
- What `8C010000`–`8C0AF200` holds beyond the library texts.
- The two computed-size heap requests' largest sizes.
- KAMUI 1.05's behaviour when a vertex list fills.
- Whether the composed record replays in the stage exactly as on the
  host. The host replay is the same library code [code]; the stage's
  own checks around it were not run.
- That `MANATEE.DRV` here is Tetsuman's 1.01.40 file [inference].
- The programs' stack depth.
  *Corrected 25 December 2026:* it is measured now: 9,460 of 29,696 bytes
  ([study](cdda-nine-mb-programs-study.md)).
- Plasma Sword (E)'s pad server between its Maple finish and the end of
  its shut-down.
- Nothing here ran on a console or in an emulator.

## 11. Model and effort

- **This study:** Opus at max effort, as leftovers decision 2 asked.
  The strongest model (Fable) was not used. Ultracode off. No
  independent review yet.
- **The build of round 1** (commits 1, 3 and 4, the tool, the tests,
  the checks): Opus, high. It is a build from a written spec that reuses
  accepted machinery.
- **Independent read of the build:** Opus, high.
- **Packaging and records:** medium.
- **A console stop:** medium where the page names the check; max only
  where the page does not show the cause.
- **Plasma Sword (E)'s host read** (option a): Opus, high.
- **A pd 1.09 controller-shutdown proof,** if that read shows one is
  needed: a spec at Opus max, as a mechanism with no precedent.
- Fable only with the owner's go-ahead, after Opus at max has tried and
  the answer is still unsettled. Nothing here needs it now.

## 12. Amendments from the round 1 build

Written 19 December 2026, CST, by the build of section 7 (branch
`m-build`, commits `e451460d` to `6e6ba115`). Each is the smallest
choice consistent with precedent where the spec was silent or did not
fit the code. None changes the design. Evidence:
[evidence/cdda-sg2-round-1/](evidence/cdda-sg2-round-1/README.md).

1. **Step 8's refusal has a line** (7.3). The spec gives UNSUPPORTED
   without one. Every other refusal on this path logs one, so N1 logs
   "Native reader: the reviewed record has no SDK initializer to follow".
   No row reaches it: each has heap family 3 and an initializer slot
   [host-checked].
2. **A seed write that fails gives SKIPPED** (step 9), as on the
   ordinary path. The spec names only READY.
3. **Step 4 logs as the ordinary path does around its reader check:**
   "exit rule family %u is not accepted" on a refusal. On success it
   logs "exit rule family %u" (rule families only) and "controller pd
   1.09". The three rows log the last of these [host-checked].
4. **`native_large_row_find` takes `dual` as true.**
   `native_cache_scan_large` has one caller, and that caller reaches it
   only for a combined module (`too_large && dual && source_proof`).
5. **The tool checks more than steps 1 to 6 name:**
   - each captured wire is its record's encoding;
   - A's image is the whole unedited program, and B's the whole edited
     copy (image bytes equal the file's size);
   - the row moves the pool;
   - the composed record does not replay on the edited copy.

   It takes `games_retail.o`'s switches without launch timing and
   without `KUI_NATIVE_LARGE_ROWS`, since the program is held whole
   there and the rows are its output. It adds `KUI_NATIVE_SG2=1` for
   M's memory-fit rows and K-UI's exit rule bits `0x37ff`, as the
   combined round's run used. It reuses
   `docs/evidence/cdda-s3-zero-tail-store-spec/make_fixture.py`, as
   `real_route_prod.sh` does.
6. **The N1 test's sources.** In commit 3 the rows' size, CRC and
   SHA-256 are checked against the study's values (1.1, 7.4) and M's
   memory-fit rows, because the trial rows do not exist yet. Commit 4
   adds the check that the pressings taking `trial_m` are exactly the
   rows' programs, and that `trial_m` names the given module. The
   fixture build is Makefile's `GMCACHE_LIST_FIXTURE_FLAGS` with the K2
   listing, `KUI_NATIVE_LARGE_ROWS=1` and `KUI_NATIVE_SG2=1`. The
   SHA-only mismatch case forces the row's CRC-32 onto a synthetic
   program.
7. **`tests/test_games_native_witness.py` changes in commit 3.** It pins
   the text of the one `native_cache_scan_large` call, and N1 adds its
   arguments there. The pin now reads the new call. The comment says
   why the witness answer still holds for every other program.
8. **Two more reader-input pins** (7.5 names only the one after commit
   1). `Makefile.dc` is a reader input as a whole, so `GUI_LARGE_ROWS`
   moves the fingerprint in commit 3 and again in commit 4. `11c2144f`
   pins it after commit 3, and `6e6ba115` after commit 4. At each, the
   twelve accepted readers and M rebuild byte for byte first
   [host-checked].
9. **The production route at the console's limits.**
   `real_route_prod.sh` has no allocation limit, so every program is
   held whole there. The evidence's `real_route_limit.sh` routes K-UI's
   whole-program allocation through a stand-in that refuses anything
   above `BOOT_LIMIT`, and it prints each launch's source proof and its
   "Native" lines. The comparison "as with K-UI `3b9385f0698b`" runs
   this same variant on the combined round's tree and make log. That
   round's own run had no limit. The unlimited run is compared with
   that round's run directly.
10. **The trial routing harness.** In run B, the 4 MiB mock pool sits at
    `8C800000`, inside a program longer than 7.3 MB, so its own
    assertion stops. The evidence's copy of `b2diag_route.c` moves that
    pool to the next 64 KiB past such a program. It is otherwise
    unchanged, and the 15 earlier rows give the same answers in every
    field. The trial override patch was re-cut for the current table.
11. **The K-UI byte check.** The four builds share one worktree path and
    one build ID, because debug sections hold the path. They are:
    - base (`914a28b4`, before N1);
    - commit 3 with its pin (`11c2144f`);
    - the head with `GUI_LARGE_ROWS=0`;
    - the head itself.

    Commit 3's `runtime.kui` equals the base byte for byte. With the
    switch off, the head differs from the base only in `games_retail.o`,
    where commit 4's trial rows are compiled in regardless of the
    switch. Turning the switch on changes `games_retail.o` again.
    `media_download.o` differs in its debug sections only. No label
    object differs, since the ID is the same.
12. **Not done here, by the build's instructions:** packaging, pushing,
    and recording the K-UI as `installed` in `docs/gui-lines.json`
    (7.5's last bullet). They wait for the packaging step.
