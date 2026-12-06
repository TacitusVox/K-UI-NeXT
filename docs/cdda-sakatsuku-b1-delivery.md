# Sakatsuku with CD music: design B1, built and delivered

Status: **withdrawn 6 December 2026.** It was delivered at 13:12 CST. On the
console the same day, Sakatsuku hung after the reader's start-up with CD music
On ([below](#on-the-console-6-december-sakatsuku-hangs)). The source is
reverted to A2, and the owner goes back with this archive's `CONTROL/` files
([Withdrawn](#withdrawn)).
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

## On the console, 6 December: Sakatsuku hangs

The owner sent a video of one launch, with these words: "I don't know what
you did but it broke the two games you were trying to fix. Figure out why.
This was a regression. It needs to be fixed. The games do not boot". The full
reading, with each page's text, is in
`docs/evidence/cdda-sakatsuku-b1/console-2026-12-06/reading.txt`.

- **The software.** Every reader page names the B1 reader `41d5b94ad737`. No
  log names the K-UI. With this archive copied, only its K-UI `389f5acbe5d2`
  sends Sakatsuku to the CD music reader.
- **The reader's install finished.** Every page line through COLD 45
  appears, ending with the lease line "72 KIB VMU / 284 KIB BACKGROUND".
  There is no stop page.
- **Then the game hung.** The screen was black for about 2.7 s. Then a white
  screen with vertical stripes stayed to the end of the video, 8.3 s more.
- **Compared with before.** A2 refused this launch before it started, with a
  reason. Round 2's reader stopped at its placement check. B1 turned that
  clear refusal into a hang, so the games did not boot with CD music On: a
  regression. B1 did not touch the CD music Off route, but this K-UI was not
  run with it.

**Most likely cause, not proven: the game's own memory.**
- The lease takes 290,880 bytes of the 1,572,864-byte pool, headers included,
  which leaves the game 1,281,984. The game's allocator hands out from the
  top, so its first calls succeed. A shortfall shows only once the game needs
  more than is left.
- K-UI's note on its pool rule records pools of 4 MiB or more, or 512 KiB or
  less and sized for the game alone. Sakatsuku's 1.5 MiB pool is between the
  two.
- K-UI refuses a lease that takes more than a quarter of the pool. Its note
  gives the case: Tokyo Xtreme Racer "stays black once a 284 KiB lease is
  gone". Here the lease takes 18.5%, so the rule let it through.
- When an allocation fails, the game's malloc wrapper prints "can't malloc
  size:%ld" and returns 0. The print goes nowhere, because the game's
  start-up code clears its debug flag. So nothing on screen would show the
  shortfall.

**Ruled out.**
- The install's checks: all passed.
- The Time Stalkers early clear: it acts on an exact program match only.
- The serial port. The card uses SCI; the game sets up SCIF, which the card
  does not use.
- K-UI's CD music Off route: B1 did not change it.

**Not ruled out.**
- Another part of the combined reader, first run on these programs: the
  worker, the SDK hooks, read-ahead or the CD music itself.
- B1's own change: one of the five buffers in use after the lease. The
  study's descent rules that out by reading the code, not by a run.

## Withdrawn

- **The source** is back at A2. Four commits each revert one B1 commit:
  - `1609c522` reverts `ac07d57f` (K-UI);
  - `393c405b` reverts `41d5b94a` (the reader's bottom placement and record);
  - `c8d09574` reverts `57a44eac` (the reader's switch, marks and linker
    check);
  - `d01c3a2f` reverts `389f5acb` (the reader-inputs record, round 2's
    `b7beda1f…` again).
- **Checked.** Outside `docs/`, the tree is identical to A2's `0d54cb6e`.
  `make test-games-native-cache` passes (150,093 checks).
- **Nothing to build or deliver.** The K-UI to go back to is A2's delivered
  bytes, kept in this archive's `CONTROL/` folder with the CD music reader
  `b3fd7835b486`.
- **Going back**, as the README says:
  - Copy `CONTROL/KUI/boot.kui`, `CONTROL/KUI/runtime.kui` and
    `CONTROL/KUI/apps/games/retail-native-cdda.kui` over the card's files of
    the same names, all three together.
  - Boot cold from the CD.
  - Diagnostics' first line then names `0d54cb6e4771`.
  - With CD music On, Sakatsuku is refused before launch, with a reason
    ([A2](cdda-a2-delivery.md#on-the-console-asked-for-in-the-readme)). With
    CD music Off it plays, as the owner reports.
- **`docs/gui-lines.json`.** `0d54cb6e4771` is the installed K-UI again.
  `389f5acbe5d2` is listed as "previous", marked withdrawn.

## Next, only if the owner asks

- **The report file.** If the card is unchanged, `KUI/SURVEY/STREAM.TXT` may
  hold this launch in slot 012. Reading it needs no build.
- **A one-run diagnostic** ([its spec](cdda-sakatsuku-pool-watch.md)). This is the B1 pair again, with one addition: the
  game's pool is watched, and how much was free is recorded when an
  allocation fails. It answers whether the pool is the cause, and by how
  much. Cost: a written spec, one reader and K-UI build, and one console run.
- **Or stop here.** Sakatsuku stays on CD music Off.

## Not established

- **Whether the pool is the cause.** Nothing on screen shows an allocation.
- **Which game the video shows:** Sakatsuku 2. The report file
  (`console-2026-12-06/STREAM.TXT`) has slot 011 for Sakatsuku 1 and slot
  012 for Sakatsuku 2, both on reader `41d5b94ad737`, and slot 012 matches
  the video. Its later parts are empty: nothing was saved after hand-back.
- **The B1 K-UI with CD music Off:** the owner, 6 December 2026: "I tried
  them with CD music off and they booted fine".
- **The rest of the README's asks:** the no-change games, and the five "if
  owned" ones. They were not reported, and the revert makes them moot.
- **A2 on a console.** A2 has not been seen yet. Its Diagnostics line and its
  refusal are the check after going back.

## Effort

| Step | Model and effort |
|---|---|
| The build (done) | Opus at high; packaging and records at medium |
| This reading and the revert (done) | Opus at max: a console-result diagnosis |
| Reading the report file, if sent | Medium |
| The diagnostic's spec, if wanted | Opus at max: a design decision, where a wrong one costs console rounds |
| Its build | Opus at high |
| Ultracode | Off |
