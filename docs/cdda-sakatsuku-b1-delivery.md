# Sakatsuku with CD music: design B1, built and delivered

Status: **delivered 6 December 2026, 13:12 CST. Not run on a console.**
Spec: [the option B study](cdda-sakatsuku-option-b.md#the-design-b1) and its
[build round](cdda-sakatsuku-option-b.md#a-build-round-if-wanted).
Evidence: `docs/evidence/cdda-sakatsuku-b1/` (its README lists each file).

The owner, 6 December 2026: "Start the build".

## What changed

Three code commits and a record commit, one behaviour each:

1. **`57a44eac`, reader: the switch, the marks, the linker check.**
   - `TOY_STAGE_LIVE_LIMIT` (default 0) in `Makefile.vmu-native-toy-suite`.
   - `KUI_STAGE_EARLY` (`include/kui/stage_live_limit.h`) marks the five
     buffers only the relay uses:
     - `raw_boot` and `scramble_index` (`retail_stage.c`);
     - `native_persist_work`, `smash_fat_read_cache` and
       `native_persist_read_cache` (`vmu_native_persist_stage.inc`).
   - `retail_stage.ld` places them after the rest of the BSS and names
     the end of the rest `__retail_stage_live_end`. The link fails if
     that end passes `__retail_stage_live_limit`.
   - With the switch off, nothing changes.
   - The linker check is written as `live_end <= (DEFINED(limit) ? limit
     : 0xffffffff)`. GNU ld evaluates both sides of `||`, so the study's
     `!DEFINED(x) || …` form fails every link without the switch.
2. **`41d5b94a`, reader: the bottom placement and the record**, both
   under the switch.
   - `allocation_safe`'s bottom path passes the limit as the stage's end;
     the arena path keeps the BSS end.
   - `retail_entry.S` writes `KUISTL01`, version 1, the limit, at payload
     `0x140`. It stops the build if the Windows CE map record is also
     asked for.
3. **`ac07d57f`, K-UI: the window ends at the module's recorded limit.**
   - `kui_vmu_native_stage_live_limit` reads the record. A valid record
     is version 1 with a physical limit above `0CE00000` and at most
     `0CF00000`; anything else is no record.
   - `kui_vmu_native_stage_window_end` gives that limit for an SDK pool;
     otherwise, and always for an arena, it gives `0CF00000`.
   - The three callers pass it to
     `kui_vmu_native_pool_meets_stage_window`.
   - `kui_vmu_native_pool_meets_stage` keeps A2's whole window for the A2
     sweep's evidence. It is a small departure from the study, which
     changed that function in place.
   - The log line names the end: `Native reader: SDK pool at %08X meets
     the reader's memory (8CE00000-%08X)`.
4. **`389f5acb`: the reader-inputs record** in `config/distribution.json`.
   It needed every reader recipe round 2 requalified to rebuild identical
   before and after B1. They do (`readers.txt`).

The CD music reader's recipe is `b3fd7835b486`'s with
`TOY_STAGE_LIVE_LIMIT=0x8ce80000` (`recipe.txt`).

Not changed:
- every other reader;
- the BSS clear at start, the early-clear hook's protected range, the SCI
  disjoint check and the leftover clear;
- menus, start-up, branding and the updater.

## Delivered

`KUI-CD-Music-Sakatsuku-B1-06DEC2026-1312-CST-389f5ac-41d5b94.zip`,
11,782,433 bytes, SHA-256
`9295ff0e0859684bd4d92336fbd00c37693c8300ebcffd5f73c8de0ca6a0b71f`.

| File | Build | Bytes | SHA-256 | Payload CRC32 |
|---|---|---|---|---|
| `KUI/boot.kui`, `KUI/runtime.kui` (identical) | `389f5acbe5d2` | 3,856,792 | `15ba72fc…ba948d` | `EC486583` |
| `KUI/apps/games/retail-native-cdda.kui` | `41d5b94ad737` | 357,248 | `e4bb11fe…b2634` | `D5400DFC` |
| `CONTROL/KUI/boot.kui`, `runtime.kui` (to go back) | `0d54cb6e4771` | 3,856,780 | `73ad8bf7…09de07` | `B9451E92` |
| `CONTROL/KUI/apps/games/retail-native-cdda.kui` | `b3fd7835b486` | 357,248 | `35b1e0a3…68a1` | `6F3C8087` |

- **Pairing.** The K-UI and the reader go together. Either half with the
  other's installed partner still refuses Sakatsuku before launch (the
  study's Pairings).
- **Copies kept here.** `kui-runtime-389f5acbe5d2.kui` and
  `retail-native-cdda-41d5b94ad737.kui`.
- **The `CONTROL/` K-UI** was rebuilt at `0d54cb6e` and is identical to
  A2's delivered bytes.
- **README, inventory and sums:** `package-README.txt`,
  `package-INVENTORY.json` and `package-SHA256SUMS.txt`.

## Checked on the computer

| Check | Result |
|---|---|
| Baseline | The recipe at `38961359` rebuilds `b3fd7835b486` byte-identical |
| Byte comparisons, switch off (`builds.txt`) | After each reader commit: the CD music recipe gives `35b1e0a3…` and the installed New reader's recipe gives `0ef7235d…`, as before |
| The requalified recipes (`readers.txt`) | Identical before and after B1: the New reader, Test 84's reader, the Standard physical reader, and all 24 Windows CE recipes |
| The new map (`map.txt`) | Live end `8CE6F6E8`, BSS end `8CED3734`, both as the study's model gave. The five buffers lie after the live end. The record reads `KUISTL01`, 1, `8CE80000` at `0x140`. `allocation_safe`'s bottom call passes `8CE80000` |
| The link check (`map.txt`) | A limit 4 bytes below the live end fails the link with its message. The limit at the live end links, and so does `8CE80000`, which gives the same `stage.bin` |
| The descent on the new stage (`late-set.txt`, `pre-set.txt`, `buffers.txt`, `limitcheck.txt`) | Steps 3 and 5 reach the same functions as on `b3fd7835b486`'s stage. Every BSS object they name ends below the limit. The one exception is `native_persist_read_cache`: it counts as named only because `allocation_safe` loads the number `8CE80000`, which lies inside it. That is the limit passed as a value, not a use of the buffer |
| The placement check (`placement.txt`) | The diagnosis's `placement.c` with the stage ending at `8CE80000`: the bottom lease is safe on both Sakatsuku programs |
| VGA | `make test-game-vga` passes, and the reader's own build passes its VGA handoff check |
| K-UI host tests (`host-tests.txt`) | `test-games-native-cache`: 151,118 checks, with the new record and window cases. Also pass: `-hint`, `test-native-exit-rules`, `test-shared-game-launch`, and `test-games-native-cdda-route` with the B1 reader (94 cases) |
| The corpus, K-UI's own functions over 426 programs (`sweep_b1.txt`) | K-UI reads `0CE80000` from the B1 reader's bytes and `0CF00000` (no record) from `b3fd7835b486`'s. On the B1 pair it changes the answer for exactly Sakatsuku 1 and 2, and admits them. With the installed reader it still refuses them. The B1 reader's own placement refuses none of the 106 programs K-UI's other pool checks pass. Every field of A2's sweep is unchanged |
| The K-UI build (`gui.txt`) | `check_gui_lines.py` passes: Main `31279870`, this line, and Windows CE `3f757bc2`. The reader-inputs check, the build and `--verify-gui` pass |
| Object comparison against the installed K-UI rebuilt at `0d54cb6e` (which gives the delivered `73ad8bf7…`) | 267 objects identical. `main-runtime.o` and `games_library.o` differ only in the build-ID text, as in every round. `games_retail.o` holds the change |
| The archive | `SHA256SUMS.txt` verifies, and `boot.kui` = `runtime.kui` |

## On the console (asked for in the README)

Virtual VMU Off, with a real VMU in port A.
- **Diagnostics:** the first line names `389f5acbe5d2`.
- **Sakatsuku 1 and 2:** CD music On, New (X). Expect no refusal, the
  bootstrap, then the game. Play some minutes, save once, and note
  whether the CD music plays.
- **No change expected:**
  - POD SpeedZone with CD music On;
  - one round-2 game that played with CD music;
  - Time Stalkers, if owned.
- **If owned:** one of Spec Ops: Omega Squad, Seimataisen, Jah Mong, The
  King of Fighters Dream Match or MDK2. Each holds an aligned value in
  the newly needed range (host check 2).

## Not established

- **Not run on a console.**
- **Whether Sakatsuku runs with its reduced pool.** The reader's lease
  takes 290,880 of its 1,572,864-byte pool.
- **The install's later checks, never run on these programs:**
  - the allocator's shape;
  - the lease's validation;
  - the budget;
  - the SCI route's live part;
  - read-ahead.
  Each could still stop the reader with its own page.
- **The seven programs with a fixed value in the newly needed range.**
  Whether any of them writes there before its heap call was not traced.
- **Outside the CD-audio corpus.** A game whose pool lies between
  `8CE6F6E8` and the limit is still refused, by K-UI and by the reader
  alike.

## Effort

| Step | Model and effort |
|---|---|
| This build | Opus at high; packaging and records at medium |
| Reading the console result | Medium. The strongest model at max only if Sakatsuku stops after the bootstrap with a check page nobody has seen before |
| Ultracode | Off |
