# Sakatsuku with CD music: option B, the study

Status: **study, 6 December 2026. Design B1 was built and delivered the same
day, then withdrawn: on the console Sakatsuku hung after the reader's start-up
([the B1 delivery](cdda-sakatsuku-b1-delivery.md#on-the-console-6-december-sakatsuku-hangs)).**
Evidence: `docs/evidence/cdda-sakatsuku-option-b/` (its README lists each
file). Background: [the diagnosis](cdda-sakatsuku-diagnosis.md) and
[A2](cdda-a2-delivery.md).

The owner, 6 December 2026: "Start with option B. These two games do work
with CD music off, by the way". On the effort: "I have plenty of usage for
anything other than Fable. I will do Max usage with Opus hoping it can
figure it out."

## The question

Sakatsuku Tokudaigo 1 and 2 set up their memory pool at `8CE80000`, inside
the memory of the CD music reader's stage (`8CE00000`..`8CED3728`). The
reader refuses to take its lease there and stops after the bootstrap. The
delivered K-UI `0d54cb6e4771` (A2) refuses them before launch instead (by
design; A2 has not run on a console yet). Can the reader serve
such a pool, so the two discs play with CD music On?

## The short answer

**Yes, on paper.**

- **What the stage still needs at the lease is small.** Most of its memory
  is used only while the relay reads the game from the card. When it takes
  its lease, it still needs:
  - 37 variables (25,274 bytes);
  - its 64 KiB installer stack;
  - its code and data.
- **The fix is a link-order change.** All of that can lie below
  `8CE80000` if five buffers that only the relay uses (409,652 bytes) are
  linked after everything else. The stage's live part would then end at
  `8CE6F6E8`, 67,864 bytes below Sakatsuku's pool.
- **Reader and K-UI share one number.** Both need the limit `8CE80000`,
  which the reader would publish in a 16-byte record in its module.

What is not known: whether the reader's later install checks accept these
programs, and whether the game runs with 290,880 bytes less pool. Also
whether it plays its track, and whether the new layout leaves other games
as they are. Only a build round and then the console answer those
([Not established](#not-established)).

## When the stage's memory is used

| Step | What runs | Stage memory needed |
|---|---|---|
| 1. Relay | The stage reads the game from the card, finds the heap, prepares the hook and the worker | All of it |
| 2. Game start-up | The game's own code up to its heap call; the stage is idle | Whatever steps 3 and 5 read must survive |
| 3. Put-back entry | The game calls its heap initializer through the slot. The put-back entry (and Time Stalkers' early-clear hook) runs on the installer stack | Its variables and the stack |
| 4. The original initializer | The game's own initializer writes the pool's header (Sakatsuku: 8 bytes at `8CE80000`) | None |
| 5. The installer | Takes the lease from the pool's bottom through the game's allocator, relocates the worker into it, arms it | Its variables, the stack, the code |
| 6. The game runs | The worker in the lease | None: the stage is dead |

The placement check (`allocation_safe`) runs in the relay's scan, which
drew Sakatsuku's stop page before the hook was armed, and again at
install. Today it compares the lease with the whole stage, up to the BSS
end `8CED3728`. Sakatsuku's lease, `8CE80000`..`8CEC7040`, lies inside.

## What steps 3 and 5 use (measured)

Recursive descent over the stage's own code, from the installer's three
roots (step 5) and step 3's three (`late-set.txt`, `pre-set.txt`):

- **Step 5:** 125 functions and 15,292 instructions, naming 35 BSS
  objects (9,182 bytes).
- **Step 3:** 15 functions and 1,132 instructions, naming 13 objects
  (18,553 bytes, most of it the put-back copy, 16,016).
- **Together:** 37 objects, 25,274 bytes. All of them lie below
  `8CE69880` except 17 objects of relay state (8,326 bytes), which the move
  takes down to `8CE69868`..`8CE6F6E8`.
- **The installer stack:** 64 KiB at `8CE59780`. The arming code stores
  its top for the hook (`vmu_native_heap_probe_stage.c:494` and `866`).
  The deepest call chains use 3,904 bytes (step 5) and 292 (step 3)
  (`stack-*.txt`).
- **Code, read-only data and data:** `8CE00000`..`8CE55340`, unchanged.

The descent counts every function whose address reached code loads.
Every indirect call was then accounted for (`resolve-late.txt`,
`indirect-review.txt`):

- **Step 5's 121 indirect calls:**
  - 69 load their target as a literal.
  - 14 hold such a literal through a copy or a stack slot.
  - The other 38 were read against the source. Each goes to the game's
    allocator, the low resident, the worker in the lease, or a stage
    function already reached (`native_read`, `_get32`, the installer
    root).
- **Step 3's 5:** likewise.

**The five buffers only the relay uses** (`buffers.txt`):

| Buffer | Bytes | Defined at | Used for, in the relay |
|---|---|---|---|
| `native_persist_read_cache` | 165,472 | `vmu_native_persist_stage.inc:34` | Card read cache ("Temporary cold-stage scratch") |
| `scramble_index` | 131,072 | `retail_stage.c:343` | The boot file's descramble |
| `native_persist_work` | 58,964 | `vmu_native_persist_stage.inc:21` | Card work area |
| `raw_boot` | 37,632 | `retail_stage.c:337` | Raw boot-file sectors |
| `smash_fat_read_cache` | 16,512 | `vmu_native_persist_stage.inc:32` | Card FAT read cache |
| **Total** | **409,652** | | |

- **Nine functions name them, and the descent reaches none of them.**
- **They can only be reached from the relay.** Their addresses are taken
  only inside that card-storage group and by the relay's main function,
  `_kui_retail_stage_main`, which steps 3 and 5 never reach.
- **These five are the stage memory the lease would cover** that is not
  used afterwards.

## The two programs

Both programs are 2,949,120 bytes (`gdiff.txt`).

- **The discs differ in 47,165 bytes.** All but 14 of them are at
  `8C159000` or above.
- **The code reached before the heap call is byte-identical** on both
  discs: 1,955 instructions, and the literal words they load.

The start-up path (`gchain-*.txt`, read by hand: evidence README):

- **crt0's section set-up writes nothing at or above `8C299400`.** It
  clears `8C16F800`..`8C299400` and `8C193C30`..`8C1FC180`; its two copies
  are empty.
- **The path to the heap call.** Then come `8C01B5A2` and the main loop
  `8C159C94`, then `8C15FFCC`. `8C15FFCC` calls `8C01B328`, `8C025A38`
  and `8C159DA0`. `8C159DA0` calls `8C01F3E4`, then the initializer
  `8C01E944` with the pool `8CE80000`.
- **Disc 2 differs only in where three calls sit.** The three calls in
  `8C15FFCC` are 2 bytes earlier on disc 2; their targets are the same.

What the game touches in `8CD00000`..`8D000000` (`gdescent-*`, `gscan-*`):

- **Before the heap call: only the pool's address.** No reached code
  loads any other address in that range. The descent ran from the four
  calls made before the heap call.
- **In the whole program: nine such values.**
  - Fixed buffers at `8CD5C000`, `8CE02000`, `8CE2C000`, `8CE4C000`(+4)
    and `8CE5C000`.
  - The pool, `8CE80000`.
  - Two SDK constants, `0CFF0000` and `0CFFFFFF`.

  Apart from the pool, only code not reached before the heap call loads
  them, so they are used once the stage is dead.
- **The allocator's own state is outside `8CE00000`..`8CF00000`.** Its
  sentinel is at `8C196B98` and its dispatch table at `8C10E038`.

## The design: B1

### The reader

1. **A recipe switch.**
   - `TOY_STAGE_LIVE_LIMIT`, default 0 (off). The CD music reader's
     recipe sets it to `0x8ce80000`.
   - For the stage and the entry it becomes `KUI_RETAIL_STAGE_LIVE_LIMIT`.
   - For the stage's link it becomes
     `--defsym=__retail_stage_live_limit=0x8ce80000`.
   - It also becomes a line in the recipe record.
2. **The five buffers are marked under the switch.** Each gets a
   section attribute, `.sbss.stage_early.<name>`.
   - Without the switch, the mark expands to nothing: same objects, same
     bytes.
   - GCC gives a `.sbss.` section no bits, as for BSS. The script's
     `*(.bss .bss.* COMMON)` does not match it, so it can be placed
     after the rest.
3. **The linker script, `retail_stage.ld`.** Inside `.bss`, after the
   unchanged `*(.bss .bss.* COMMON)` and its alignment, it adds:
   - `__retail_stage_live_end = .;`
   - `*(.sbss.stage_early.*)` and the alignment
   - then `__retail_stage_bss_end` as now.

   After the section comes
   `ASSERT(!DEFINED(__retail_stage_live_limit) || __retail_stage_live_end <= __retail_stage_live_limit, ...)`.
   A later stage that grows past the limit fails to link. Without the
   switch no marked section exists, and the live end is the BSS end.
4. **The placement check, bottom path only.** Under the switch,
   `allocation_safe` (`vmu_native_heap_probe_stage.c:291`) passes the
   limit as the stage's end instead of `__retail_stage_bss_end`.
   - The arena and tail paths keep the BSS end.
   - Every placement call goes through this one function: the relay's
     scan (`native_cold_discovery.inc:25`, `33`) and the install
     (`vmu_native_passive_stage.inc:326`,
     `vmu_native_heap_probe_stage.c:617`, `734`, `1051`, `1057`).
5. **Unchanged:**
   - The BSS is zeroed at start up to its end.
   - The early-clear hook protects `8CE00000` up to the BSS end
     (`vmu_native_preclear_stage.inc:103`..`113`).
   - The SCI disjoint check and the leftover clear.
6. **The record.** 16 bytes at payload `0x140`: `"KUISTL01"`, version 1,
   the limit `8CE80000`.
   - The slot is `.ce_map_capability` (`retail_entry.ld:13`..`15`). Only
     the generic Windows CE module fills it (`"KUICEM01"`), and K-UI reads
     it only for that module (`games_retail.c:1592`..`1597`).
   - The exit-rule record reuses the Armada slot `0x150` the same way.
   - `retail_entry.S` stops the build (`#error`) if the CE map record and
     the switch are both set.

With the switch, by the model from today's map (`relayout.txt`,
`newaddr.txt`):

- the live part ends at `8CE6F6E8`;
- 67,864 bytes stay free below the limit;
- the BSS end moves 12 bytes, from `8CED3728` to `8CED3734`, by
  alignment.

### K-UI

1. **A header reads the record** from the module's bytes, as
   `kui_native_exit_rules_published` reads the exit rules. A valid record
   is version 1, with a limit above `0CE00000` and at most `0CF00000`
   (physical). Anything else counts as no record.
2. **`kui_vmu_native_pool_meets_stage`**
   (`include/kui/vmu_native_stage_window.h`) takes the window's end:
   - the record's limit, for an SDK pool (not an arena) on a module with
     the record;
   - `0CF00000` otherwise, as now.
3. **Its three callers pass it:** `games_native_cache.inc:476` and `:526`,
   and `games_native_cache_hint.inc:31`. Each has the module's bytes at
   hand.
4. **The log line names the window:** `Native reader: SDK pool at %08X
   meets the reader's memory (8CE00000-%08X)`.

So K-UI admits an SDK pool that begins between the limit and `8CF00000`,
and only on a module that carries the record. On the 426 programs that
should be exactly Sakatsuku 1 and 2: A2's sweep refuses only those two on
the CD music reader. The build round re-runs K-UI's own function to
confirm.

### Pairings

| K-UI | CD music reader | Sakatsuku, CD music On |
|---|---|---|
| `0d54cb6e4771` (A2, installed) | `b3fd7835b486` (installed) | Refused before launch |
| A2 | B1 | Refused before launch: A2 does not read the record |
| B1 | `b3fd7835b486` | Refused before launch: no record, so the window reaches `8CF00000` |
| B1 | B1 | Admitted. The reader's check passes with the same limit |

Neither half alone brings the stop page back. The refusals are by design:
A2 has not run on a console yet.

## Effect on other games

- **Placement.** It changes only where a pool, or an allocator's state,
  lies between `8CE80000` and the BSS end. On the corpus that is the two
  Sakatsuku discs (the diagnosis's sweep).
- **Which stage memory must survive the game's start-up.** The CD music
  reader runs every CD music game, so B1 changes, for each of them, which
  stage addresses must survive steps 2 to 5:
  - **Newly needed:** 17 relay-state objects (8,326 bytes) move down into
    `8CE69868`..`8CE6F6E8`. Today that range holds only relay-only data
    (`newaddr.txt`).
  - **No longer needed:** their old addresses, `8CE95F60`..`8CED3728`.
  - **What that means for a game.** A game that writes into the new range
    before its heap call works today and would break with B1. A game that
    writes into the old range breaks today and would work.
  - **Not looked for.** No other program was checked for either. Round 2's
    games ran with today's layout.
- **Time Stalkers' early clear** protects, and later clears, 12 bytes
  more.
- **Every other reader** is unchanged: the switch is off. The build round
  checks their bytes.

## Other designs considered

| Design | Why not |
|---|---|
| Move three buffers (read cache, scramble index, work area) | Works (live end `8CE7CA88`), but leaves 13,688 bytes of room. The other two cost the same to move |
| Shrink the buffers | Changes how the relay reads the card for every game, and needs its own timing tests |
| Mark the 37 live objects and the stack, and link them first | Many more marks across many files. A new variable would then fall in the dead part by default. With B1, anything unmarked stays live and the assertion holds it under the limit |
| Option A: K-UI runs the reader's placement check with the stage's end from a record | Gives a clean refusal, not play; A2 already gives that |
| Copy the live state below the limit at the end of the relay | The installer stack, the put-back block and the low resident's bindings point into it, and would need fixing up. The link-time move needs none |
| A pattern guard: fill the five buffers with a pattern when the relay ends | Makes a wrong use fail loudly instead of silently. For a test build only: it adds a 400 KB fill to every launch, and its time is unmeasured. Not proposed for delivery |

## A build round, if wanted

**Commits.** Neither half changes anything alone (Pairings), so one
console round tests all three.

1. **Reader:** the switch, the five marks, the linker script and its
   assertion. The switch stays off, so no module changes.
2. **Reader:** the CD music reader's recipe turns the switch on, with the
   bottom check at the limit and the record.
3. **K-UI:** read the record and pass the window's end.

**Checks:**

- **The new map.**
  - The five sections lie after `__retail_stage_live_end`.
  - The live end is at most `8CE80000`.
  - A limit set just below the live end fails the link.
- **Byte comparisons.**
  - The CD music reader's recipe with the switch off rebuilds
    byte-identical to `35b1e0a3…` (`b3fd7835b486`).
  - The installed New reader rebuilds byte-identical.
- **The descent on the new stage.** `late2.py`, `buffers.py` and
  `newaddr.py`: the five still unnamed by steps 3 and 5, and nothing they
  name above the limit.
- **The placement check.** The diagnosis's `placement.c` with the new
  stage passes on both programs.
- **The record**, read from the built module's bytes by K-UI's own reader.
- **VGA:** `make test-game-vga`.
- **K-UI's host tests:**
  - `test-games-native-cache`, with cases for no record, a wrong version,
    a limit out of range, an arena pool, and Sakatsuku's pool with and
    without the record;
  - `-hint`;
  - `test-shared-game-launch`;
  - `test-native-exit-rules`;
  - `test-games-native-cdda-route`, synthetic and with the new reader.
- **The corpus.** K-UI's own function over the 426 programs: it admits
  Sakatsuku 1 and 2 on the new pair and changes nothing else.
- **The K-UI build.** `tools/check_gui_lines.py`, the object comparison
  against the installed K-UI, and the record in `docs/gui-lines.json`.
- **The package.** A manual-copy ZIP: the K-UI (`boot.kui` and
  `runtime.kui`, identical) and the CD music reader. The installed copies
  of both go in `CONTROL/`.

**Before a build: the two host checks** (run 6 December at the owner's
word, "Run the two host checks"; results [below](#host-checks-6-december)).

**On the console:** with the B1 K-UI and reader, Virtual VMU Off, and a
real VMU in port A:

- **Sakatsuku 1 and 2:** CD music On, Background loading New (X). Expect
  no refusal, the bootstrap, then the game. Play some minutes, save once,
  and note whether CD music plays.
- **No change expected:** POD SpeedZone with CD music On, one round-2 game
  that played with CD music, and Time Stalkers if owned (the early-clear
  path).
- **If owned, for the new layout:** one of the seven games the CD music
  reader takes that hold an aligned address in the newly needed range
  (host check 2): Spec Ops: Omega Squad, Seimataisen, Jah Mong, The King
  of Fighters Dream Match, MDK2.

## Host checks (6 December)

The owner: "Run the two host checks". Evidence: `sci-family.txt`,
`litscan.txt` (`run.sh` repeats both).

**1. The SCI family finder** (`tools/native_sci_family_probe.c`, built as
`tools/native_library_sweep.py` builds it). The stage's install runs the
SCI route check: a known program first, then the structural family
(`kui_native_sdk_sci_route_discover`, which is in the stage).

| Program | Family | Vector | Original handler |
|---|---|---|---|
| Sakatsuku Tokudaigo | found | `8C0C9EC8` | `8C0C9D98` |
| Sakatsuku Tokudaigo 2 | found | `8C0C9EC8` | `8C0C9D98` |
| POD SpeedZone (control) | found | `8C1737A8` | `8C158060` |
| Donald Duck (control) | found | `8C0F16F4` | `8C0DBECC` |
| Yume no Tsubasa (control) | found | `8C0AFE94` | `8C0AF8EC` |

- **Both discs have the SCI family**, at the same addresses, like the
  three controls that played with CD music in round 2.
- **Not covered:** the finder reads the program file only. At install the
  route also checks the live state, the game's vector base and status
  register, and the two slots it reads from memory. That part runs only
  on the console.

**2. Fixed addresses in the newly needed range** (`litscan.py`). Every
aligned 32-bit word of each of the 426 programs whose RAM address falls
in the range, any alias. The range that is live today is the control.

| Range | Programs with such a word | Taken by the CD music reader | 4-byte-aligned values only | Of them taken |
|---|---|---|---|---|
| Newly needed, `8CE69868`..`8CE6F6E8` | 82 | 11 | 51 | 7 |
| Freed (live today), `8CE95F60`..`8CED3728` | 205 | 49 | 152 | 41 |

- **Such words are common, and are not evidence of a write.** The range
  that is live today holds aligned values in 41 programs the reader
  takes, among them POD SpeedZone and POD 2, which played on the console
  with today's layout. Many values are odd, or recur in unrelated games,
  so they are code or data bit patterns rather than addresses.
- **The newly needed range is less crowded than today's** in every
  column.
- **The seven taken programs with an aligned value there:** Spec Ops:
  Omega Squad (US), Seimataisen, Jah Mong, The King of Fighters Dream
  Match (two discs), MDK2 (two discs). Whether any of them writes there
  before its heap call was not traced; the console list above names them
  as optional no-change checks.
- **Not covered:** computed addresses, and the live bytes are only 8,326
  of the range's 24,192, so a value may land in a gap.

## Not established

- **Nothing was built, and nothing ran on a console.**
- **The game's pool.** K-UI checks only that the lease fits. Whether
  Sakatsuku runs with 1,281,984 of its 1,572,864 bytes is unknown. With
  CD music Off the reader takes no lease.
- **The install's later checks never ran on these programs:** the
  allocator's shape, the lease's validation, the budget, the SCI route's
  live part, read-ahead. Each could still stop the reader with its own
  page. The SCI route's family is found in both programs (host check 1).
- **The game side:**
  - the 56 open sites in the descent before the heap call (29 through a
    register, 27 into data) were not followed;
  - the game's interrupt handlers were not read.
- **Other programs and the newly needed range:** host check 2 found
  only fixed words, common in the range live today too. Whether any
  program writes into `8CE69868`..`8CE6F6E8` before its heap call was not
  traced.
- **The new layout is modelled from today's map.** Only a build's map
  confirms it.
- **Whether Sakatsuku plays its audio track at all** (one track of about
  70 seconds).
- **The pattern guard's cost.**

## Effort

| Step | Model and effort |
|---|---|
| This study | Opus at max (the owner's choice) |
| The two host checks | Medium (done) |
| The build round | High for the code (Opus is enough; Fable is not needed), then medium for packaging and records |
| Reading the console result | Medium; the strongest model at max if a stop page needs diagnosis |
| Ultracode | Off |
