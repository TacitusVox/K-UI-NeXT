# The start-up fixes in every reader (spec)

6 December 2026 (CST). Documentation only: nothing here is built. The build
waits for the owner's word, and the decisions at the end are the owner's.

## The request

The owner, 5 December 2026: "Write the spec for PAL fixes in every reader."
Then: "Err I mean the start-up fixes for every reader, since that was more
than just the PAL fix".

The CD music reader (`KUI/apps/games/retail-native-cdda.kui`, build
`b3fd7835b486`) carries three start-up fixes, each proved on the console.
No other reader has them. This spec says which readers can take each fix,
how to build those readers without changing anything else in them, and how
to test them.

Tags: [code] read in the source; [record] from a repository record;
[console] the owner's result; [inference]; [not read] not looked at yet.

## The three fixes, as in the CD music reader

| | Leftover clear | Hook put-back | TV 60 Hz catalog |
|---|---|---|---|
| What it does | Zeroes the memory K-UI leaves between the game's program and the reader's stage (`8CE00000`), right after the program is loaded and checked | Copies the low reader's area (`8C004000`-`8C007E8F`) at the end of the stage. At the game's first heap call, an entry in the stage puts back any changed words before the reader's own hook runs | For two PAL programs, matched by exact size and CRC, on a television cable and an NTSC console: edits the program so it runs at 60 Hz |
| What it fixed | Kanon (T20105M, V1.005) left at its start: a length word it never sets held K-UI's leftover data | Monaco Grand Prix Online (T-45006D50, V1.002, PAL) restarted at the heap hook: its start-up fills a 16 KiB flash-settings buffer at `8C0073E0`-`8C00B3DF`, over the low reader | Giga Wing (T7008D 50, V1.000, PAL) sat low; Monaco ran at 50 Hz |
| On the console | `da41b0f76480`: Kanon starts and runs | `a33a7ad36e7e`: Monaco plays | `b3fd7835b486`: both centred at 60 Hz; Toy Commander PAL unchanged |
| Switch today | `TOY_LEFTOVER_CLEAR=1` | `TOY_HOOK_PUTBACK=1` | `TOY_TV60=1` |
| Code | `leftover_clear()` in `src/loader/retail_stage.c`, the leaf `src/loader/stage_leftover_clear.S`, `include/kui/stage_leftover_clear.h` | `src/loader/vmu_native_heap_probe_stage.c`, `include/kui/stage_hook_putback.h`, `tools/hook_putback_symbols.py` | `include/kui/game_tv60.h`, `include/kui/game_tv60_catalog.inc`, `src/loader/native_game_vga_stage.inc`, one call in `retail_stage.c` |
| Needs | The stage at `8CE00000`, and nothing of the launch between the program's end and the stage when it runs | A heap hook (the reader runs again at the game's first heap call) and 17 KiB more stage memory | The VGA catalog's stage (`KUI_NATIVE_GAME_VGA_STAGE`) |
| Cost per launch | 10-11 VB, about 0.17-0.18 s [console] | a few ms [estimate] | none seen |
| Spec | [cdda-leftover-memory-clear.md](cdda-leftover-memory-clear.md) | [cdda-hook-putback.md](cdda-hook-putback.md) | [pal-60hz-tv-catalog.md](pal-60hz-tv-catalog.md) |

Today the source refuses the clear and the put-back outside the CD music
reader (`#error`), and `TOY_TV60` exists only in the CD music recipe [code].

## The readers

Every reader carries its own start-up stage, so each must be rebuilt to get
a fix ([global-launch-policy.md](global-launch-policy.md)).

Main already ships a VGA build of every native reader below (source
`5032d31d`, in `resources/distribution`) [record:
`evidence/automatic-vga/production-readers.json`]. Each is the owner's
earlier reader rebuilt at its recorded source with only the stage changed.
The parts that run during play (the low readers, the worker, their
relocation tables) are the same bytes: Main's tool stops otherwise [code:
`tools/build_vga_sd.py`]. The VGA catalog acts only on a VGA cable [code:
`native_vga_identify`]; the owner's cable is a television cable (the TV
catalog applied [console]).

| File (`KUI/apps/...`) | K-UI picks it for | Owner's build (expected) | Main's VGA build; the source it replays | Runs at the game's first heap call | K-UI admits a rebuilt file |
|---|---|---|---|---|---|
| `games/retail-native-cdda.kui` | CD music On, Background loading On - New (X), Virtual VMU Off | `b3fd7835b486`: all three fixes | none (built on this branch) | yes | yes, by its records |
| `games/retail-native-dual.kui` | Background loading On - New (X) or Legacy (Y), CD music Off | `f8807cb16561` (`09c1480c`) | `8afd7790`; `e79da8ce` | yes | yes, by its capability record [code] |
| `games/retail-native-dual-a1.kui` | the same, with the game's Virtual VMU card in A1 | `9e3295bcfaec` (`a352b5fc`) or Main's VGA | `ce1e2bbc`; `ec04bb0b` | yes | yes, by its capability record |
| `games/retail-boot.kui` | Background loading Off (Standard), Virtual VMU On: the 72 KiB VMU lite reader | `9e3295bcfaec` (`13791d32`) | `d9490ec6`; `ec04bb0b` | yes [code: its recipe takes the passive and persistent probes] | **only by exact bytes** [code: `src/core/native_vmu_standard.c`]: a rebuilt file needs a K-UI with a new binding |
| `games/retail-physical.kui` | Background loading Off (Standard), Virtual VMU Off | `f8807cb16561` (`2791f905`) or Main's VGA | `fa0ef218`; `e79da8ce` | no: a demand reader | yes |
| `games/retail-native-standalone.kui` | Background loading On - New (X), Virtual VMU Off, when the Background reader cannot take the game (K-UI's log says so) | `e5af01888606` (`a80bddb8`) or Main's VGA | `0b657f02`; `bcbd183b` | no | yes, by its capability record |
| `games/zso-boot.kui`, `games/lzo-boot.kui` | compressed images (Background loading shows Off) | package `4d893b3` or Main's VGA | `da582283`, `c7885369`; `e79da8ce` | no | yes |
| `disc/native-disc.kui`, `disc/native-disc-vmu.kui`, `disc/native-disc-vmu-a1.kui` | GD Play (X) with a physical disc | package `4d893b3` or Main's VGA | `f632c303`, `3e0c1ead`, `e2dbd2ed`; `eeed38bd`, `ec04bb0b` | the two VMU ones | [not read] |

Hashes are SHA-256 prefixes. Test 91's inventory names the builds for the
first five rows and allows either where it names two; the rest come from
[distribution-maintenance.md](distribution-maintenance.md).

**Not covered**, with the reason:

- The Windows CE readers and their CD music modules: no VGA stage
  (`native_game_vga_policy.h`), their own memory contract, and the source
  refuses the clear there.
- The Smash Pack modules: no VGA stage, the clear refused, and AGENTS.md
  keeps their accepted components exact.
- The exact-title adapters (`cdda-toy-raw.kui`, `cdda-toy-cooked.kui`,
  `retail-cdda-mdk2.kui`, `vmu-toy.kui`, `vmu-silver.kui`): no VGA stage,
  and they serve fixed games that show none of these failures.

## Which fix goes where

### The TV 60 Hz catalog: wherever the VGA catalog is

- Every SD reader in the table has the VGA stage in its VGA build [code:
  `native_game_vga_policy.h`].
- The catalog becomes the default with the VGA stage, with no switch: a new
  policy header sets `KUI_GAME_TV60` to `KUI_NATIVE_GAME_VGA_STAGE`, as
  `native_game_vga_policy.h` sets the VGA stage from the reader family.
  `TOY_TV60` stays accepted in the CD music recipe and must agree.
- The GD Play readers have their own stages (`disc_stage.c`,
  `disc_vmu_stage.c`), which Main's VGA work changed separately
  (`tools/build_vga_disc.py`). They are a later round.

### The leftover clear: every SD reader whose audit passes

The clear checks its own bounds and stops on a page if they fail: the
stage starts at `8CE00000`, its memory ends below `8CFE0000`, and its stack
is in the stage's stack [code]. What it cannot check is the second
condition: when it runs, right after the program's CRC, nothing of the
launch lies between the program's end and `8CE00000`, and nothing read
later lives there. The CD music reader's audit established that for its
own stage [record: cdda-leftover-memory-clear.md]. The other readers'
stages are older versions of the same files, so each family is audited in
the build:

- **The virtual VMU readers** (New dual, New A1, and later Standard VMU On).
  The CD music reader never has a virtual card: K-UI gives it CD music only
  with Virtual VMU Off [code: `src/apps/games_retail.c`]. So where the
  card's data, directory and profile are when the clear runs was never
  audited. **This is a save-safety question:** if any of it were in the
  range, the clear would erase it, and the worker could write a blank card
  back. The audit must show none of it is there. If it is not clear, the
  build stops and asks.
- **zso and lzo:** where the decompression index and buffers are [not read].
- **The standalone:** where its 128-slot map is [not read].
- **Standard VMU Off (`retail-physical`):** [not read].
- **Every family:** the reader's return to K-UI (the soft-reset catch)
  uses nothing in the range [to confirm per family].

A family whose audit finds launch data in the range is left out and
reported. The clear is on by default for the audited families through the
same policy header (`KUI_STAGE_LEFTOVER_CLEAR`), and off for Windows CE,
Smash and the physical disc, which the source already refuses.

Each launch takes about 0.17-0.18 s longer before the bootstrap screen
[console: the CD music reader].

### The hook put-back: not in the first round

- Only the New dual, New A1 and Standard VMU On readers run again at the
  game's first heap call [code]. The others (Standard VMU Off, the
  standalone, zso, lzo, plain GD Play) never run again after the game
  starts, so a put-back has no moment to run in them.
- Whether Monaco reaches the readers with a hook is not established. Under
  Background loading New (X) with Virtual VMU Off it went to the standalone
  ([cdda-kanon-monaco-diagnosis.md](cdda-kanon-monaco-diagnosis.md)). Under
  Virtual VMU On, K-UI may refuse it or take it: the round's logs will say.
- Whether Monaco's fill reaches their hooks depends on their low layouts
  [not read]. Their low reader ends lower than the CD music reader's
  (`8C007BA0` by default, against `8C007E80`) [code:
  `retail_loader_layout.h`], but where their hook and variables sit was not
  read.
- The put-back was written against this branch's heap stage. The recorded
  sources (`e79da8ce`, `ec04bb0b`) have older versions of it, and the VMU
  lite reader has one low reader where the symbols tool expects two. Porting
  it is real work with its own risk.

So the first round's build reads each hook reader's linked low layout from
its replay (no extra build) and reports what lies at or above `8C0072EC`,
the lowest address Monaco's start-up is estimated to reach (the put-back
saw changes from `8C007338`). A put-back for those readers is a later round,
specified from that read, if the first round shows the need.

### Monaco on the readers without a hook

Under Standard (Background loading Off) and the standalone, Monaco's
picture distorts and stays black [console]. Two readings: its 50 Hz picture, which the TV catalog fixes; or
its start-up fill over their low reader, for which no fix is designed
(there is no hook to put back at). The first round tells them apart. If
Monaco plays centred, it was the picture. If the 60 Hz line shows and the
picture still fails, the layout read says whether the fill reaches code
that runs during play, and a fix would be designed then.

## How the readers are built: Main's replay, plus the fixes

**Not from this branch's source.** The New reader built from this source
gives low readers and a block-cache auxiliary that differ from
`f8807cb16561`, and the record says not to build it from that source for
delivery ([accepted-progress.md](accepted-progress.md), recipe note of 16
November). The installed Standard VMU On reader's record says its source is
not in the repository, but Main's tool reproduces its bytes at `ec04bb0b`
[record: production-readers.json, `baseline_sha256` `13791d32`].

**Main's VGA tools already solve this.** `tools/build_vga_sd.py` (the seven
SD readers) and `tools/build_vga_disc.py` (the three GD Play readers) check
out each reader's recorded source in a separate worktree, rebuild it and
require the shipped bytes, apply only the stage change, rebuild, and
require every part that runs during play to be the same bytes. For
`retail-boot` they also write K-UI's Standard binding [code].

The new tool, `tools/build_startup_fixes.py`, follows them step by step:

1. Replay each reader at its recorded source. Require the shipped bytes of
   the earlier release (`resources/distribution` at `3f757bc2`).
2. Apply Main's VGA change as `build_vga_sd.py` does. Require Main's VGA
   bytes (`resources/distribution` now). So every new reader's parent is a
   file Main already ships.
3. Apply the fixes as their own patches: the new files whole (the fixes'
   headers, the leaf, the policy header) and only the fixes' own lines in
   `retail_stage.c` and `native_game_vga_stage.inc`, anchored as the VGA
   tool anchors its own (`git apply -C0`). Never the whole difference from
   `5032d31d`: it carries this branch's CD music work. The leaf is added to
   each recipe's stage sources the way the VGA tool re-applies its stage
   rules.
4. Rebuild. Require the parts that run during play to be the same bytes as
   in steps 1 and 2, the fixes' symbols present, and the stage's end below
   `8CF00000` (stage address plus `KUI_RETAIL_STAGE_MAX_BYTES`).
5. Label each new reader with the fix commit's first 12 hex digits, as the
   VGA tool labels by its revision.

The standalone's recorded source `bcbd183b` is not in this clone. It is on
GitHub (20 November 2026, "Deliver the wider standalone layout and bind
allocator proofs to the installed reader"); the build fetches it by its full
ID. If that fails, the standalone is left out and reported.

The CD music reader stays `b3fd7835b486`. Its recipe, rebuilt at each new
commit with `BUILD_ID=b3fd7835b486`, must give the delivered bytes exactly:
proof that the policy header changed nothing there.

This replaces `f8807cb16561`, the console checkpoint's New reader. AGENTS.md
allows a separately requested fix that names its baseline and changed
behavior: the baseline is `f8807cb16561` through Main's VGA build of it (the
same bytes during play); the change is in the stage only (the VGA catalog,
which does nothing on a television cable, the clear, and the TV catalog).
The launch takes about 0.17 s longer before the bootstrap screen. No timing
round is asked.

## Commits (one behavior change each)

1. **The tool, no behavior change:** steps 1, 2 and 4 with an empty step 3.
   Its own check: every parent reproduces Main's VGA file byte for byte.
   The audits and the low layout read go in an evidence commit.
2. **The leftover clear by default:** `src/loader/stage_startup_fix_policy.h`
   sets `KUI_STAGE_LEFTOVER_CLEAR` for the audited families; the `#error`
   narrows to the excluded families; the tool's patch for it.
3. **The TV catalog by default:** `KUI_GAME_TV60` follows the VGA stage in
   the same header; the tool's patch for it.
4. **Only if the owner includes Standard VMU On:** K-UI's Standard binding
   gets a fifth slot, so the new build is admitted and the four admitted
   today stay admitted (`native_vmu_standard.c` and its test). AGENTS.md:
   "Preserve them in later GUI builds for this installation."

Records and evidence are separate commits.

## The build's checks (nothing more without asking)

- The tool: every parent reproduces (steps 1 and 2); the parts that run
  during play are unchanged; the fixes' symbols are present; the stage ends
  below `8CF00000`.
- The CD music reader's rebuild gives its delivered bytes.
- `make test-game-vga` and `tools/check_native_test_vga.py` on each new
  reader: the VGA catalog is whole and the TV table is present.
- The linked checks, made to take each reader:
  `tests/test_stage_leftover_clear.py` (bounds, and the call right after the
  CRC) and `tests/test_stage_tv60.py` (the table's bytes, the handoff's
  order). The host check `make test-game-tv60`.
- K-UI's production admission run on the actual packaged files, as the
  installed K-UI `f178e0bc09d5` checks them (capability descriptors, map
  slots, the standalone's structural check).
- `python3 tools/check_gui_lines.py --installed-has 5032d31d211d56389ed2c845f7a8663cf79aae63`:
  the owner's K-UI admits Main's VGA readers.
- One independent read of the patches and the audits.
- Only with Standard VMU On: the K-UI build in
  [gui-lines.md](gui-lines.md) (the lines check, the merge, the build script
  with the new binding, `boot.kui` identical to `runtime.kui`), its K-UI
  tests, and admission of the new `retail-boot` and the earlier ones.

## Delivery (round 1)

A manual-copy ZIP, `KUI-Startup-Fixes-<DDMONYYYY>-<HHMM>-CST-<build>.zip`:

- `KUI/apps/games/`: the new `retail-native-dual.kui`,
  `retail-native-dual-a1.kui`, `retail-physical.kui`,
  `retail-native-standalone.kui`, `zso-boot.kui` and `lzo-boot.kui`, those
  whose audit passed.
- `CONTROL/KUI/apps/games/`: Main's VGA builds of the same files, the same
  readers without the two fixes. Copying them back undoes the round and
  isolates the fixes.
- Not in it: K-UI (stays `f178e0bc09d5` unless Standard VMU On is
  included), the CD music reader (stays `b3fd7835b486`), `retail-boot.kui`,
  and no KUPs, banks, saves or settings.
- The README: first check the Diagnostics page's first line
  (`Running K-UI 3.0 RC1 SD runtime build f178e0bc09d5`); cold boot from the CD, not Restart
  K-UI (which can pick a saved bank); the games by product number and
  version; what to send back first.
- An inventory with each file's full hash, build, payload CRC, its parent
  (Main's VGA build) and its recorded source.

## The console test (round 1)

CD music Off for every launch. Cold boot. The games: Kanon T20105M V1.005,
Monaco T-45006D50 V1.002 (PAL), Giga Wing T7008D 50 V1.000 (PAL), Toy
Commander MK-5102050 V1.021 (PAL).

| Route | Settings | Reader | Launches |
|---|---|---|---|
| Standard, no virtual card | Background loading Off, Virtual VMU Off | `retail-physical` | Kanon, Monaco, Giga Wing, Toy Commander |
| New, virtual card | Background loading On - New (X), Virtual VMU On | `retail-native-dual` | Kanon, Monaco, Giga Wing, Toy Commander: open its load menu (the save is listed), then soft-reset back to K-UI |
| New, card in A1 | the same, the game's Virtual VMU card set to A1 | `retail-native-dual-a1` | Toy Commander: save listed, soft reset |
| New, no virtual card | Background loading On - New (X), Virtual VMU Off | the dual, or the standalone when K-UI's log says so | Kanon, Monaco |
| Compressed | any `.zso` or `.lzo` image on the card | `zso-boot`, `lzo-boot` | one launch of each, if any |

About 15 launches. On each, the reader's screen shows `LEFTOVER CLEARED`
with three numbers; on Monaco and Giga Wing, `PAL 60 HZ ON TV:` and the
product number.

**Send back first:** a photo of the Diagnostics page's first line; a photo or
short video of the reader's screen for Kanon and Monaco on each route (it
shows the build and the two lines); `launch-timing.txt` from the card; a
word per launch.

| Result | Reading | Next |
|---|---|---|
| Kanon plays on every route | the clear works there | none |
| Kanon still leaves on a route | the clear did not run there, or another cause | check that route's screen line, then study |
| Monaco plays centred without a hook | its black screen was the 50 Hz picture | none for those readers |
| Monaco shows the 60 Hz line, then fails, without a hook | memory, not the picture | the layout read; a fix designed then |
| Monaco restarts on New with a virtual card | the fill over the hook, as the CD music reader before the put-back | the put-back round for the hook readers |
| A control changes, or a save is missing | a regression | copy the CONTROL files back and run the same game |

## Cost

- **The build step:** the tool, two fix commits, the audits and the layout
  read, the checks, one independent read, packaging. The audit of the
  virtual card's memory is where a wrong answer could cost a save.
- **The console:** about 15 launches and a few photos.
- **Each launch:** about 0.17-0.18 s more (the clear).

## Later rounds (not specified here)

1. Standard VMU On (`retail-boot`) with a K-UI that admits it, if it is not
   in round 1.
2. The put-back for the hook readers, from the layout read, if round 1 shows
   the need.
3. The GD Play readers: their own stages take the TV catalog's call and their
   own audit for the clear. Their tests need physical discs.
4. Monaco without a hook, if round 1 shows memory, not the picture.

Until those are done, this is not a global rollout: AGENTS.md and
[global-launch-policy.md](global-launch-policy.md) count a fix as installed
everywhere only when every routed reader carries it.

## The owner's decisions

1. **Round 1's readers:** the six SD readers above with K-UI unchanged
   (recommended), or seven with Standard VMU On and a new K-UI.
2. **Console rounds:** one round for both fixes (recommended: the same code
   ran together on the CD music reader, the fixes act on different games,
   and the CONTROL files isolate them), or one round per fix, the strict
   reading of AGENTS.md's one change per console comparison, at twice the
   console work.
3. **The put-back:** later, from the layout read (recommended), or now.
4. **GD Play:** later (recommended).

## Not established

- Which build of `retail-native-dual-a1`, `retail-physical`, the standalone,
  zso and lzo is on the owner's card: Test 91's inventory allows the earlier
  build or Main's VGA build. The new files replace either; CONTROL holds
  Main's VGA builds.
- The audits: the virtual card's memory, the zso and lzo buffers, the
  standalone's map, the return to K-UI. They are done in the build.
- Whether Monaco reaches the readers with a hook, and whether its fill
  reaches their hooks.
- Whether Monaco's black screen without a hook is the picture or memory.
- K-UI's leftovers above `8CE00000` (the stage's area): not cleared, as in
  the CD music reader. A game that needs anything but zero below the stage
  is not known.
- Other games that write into the low area during start-up. Found since
  (9 December): Freestyle Scooter (PAL) writes zeros over
  `8C004100`–`8C007FFF` after its heap set-up
  ([freestyle-scooter-reboot.md](freestyle-scooter-reboot.md)).
- [accepted-progress.md](accepted-progress.md) has no entry yet for the CD
  music reader's three fixes (`da41b0f76480`, `a33a7ad36e7e`,
  `b3fd7835b486`). Not added in this commit; the round's record commit adds
  them if the owner agrees.

## The owner's decisions, 6 December 2026

"Alright, go with your suggestions on this next build." So round 1 is the
six SD readers with K-UI unchanged, one console round for both fixes, the
put-back later and GD Play later.

On the virtual VMU, the owner: "I think virtual VMU will definitely have to
be revisited later as we've learned a lot in this process. That might be a
job for Fable after we've fixed compatibility for all CDDA games." Recorded
as a later study; it changes nothing in round 1, where the virtual card's
memory is only audited so that the clear cannot touch it.

## As built (round 1, 6 December 2026)

Source: commits `33063ea4` (the tool), `27adf9e2` (the clear by default),
`bb45b4d6` (the TV catalog by default), `94e5c0d6` and `2986ac49` (checks,
no reader byte), and after the independent read `6df3ccca` (the policy
kept to the audited families) and its tool fix. Built with `python3
tools/build_startup_fixes.py OUT --revision 6df3ccca1988`; every run gave
the same payloads, and the reviewed `bb45b4d6` build's payloads are the
same bytes. Evidence:
[evidence/startup-fixes-round-1](evidence/startup-fixes-round-1).

| Reader | Recorded source | Screen build | Main's VGA file (CONTROL) | New file | CRC32 | Bytes | Stage end |
|---|---|---|---|---|---|---|---|
| `retail-native-dual` | `e79da8ce` | `f8807cb16561` | `8afd7790c74c` | `a8089509cf18` | `5E63D0B4` | 314852 | `8CEC49E8` |
| `retail-native-dual-a1` | `ec04bb0b` | `9e3295bcfaec` | `ce1e2bbc899f` | `aafe03ab6496` | `5CFA2FAE` | 314884 | `8CEC4A08` |
| `retail-physical` | `e79da8ce` | `f8807cb16561` | `fa0ef2183584` | `0a08c6e50871` | `2582796C` | 102252 | `8CE440E8` |
| `retail-native-standalone` | `bcbd183b` | `e5af01888606` | `0b657f029ae7` | `848e0346084c` | `D2C26361` | 73988 | `8CE3D288` |
| `zso-boot` | `e79da8ce` | `f8807cb16561` | `da5822834b84` | `e2eb2d850267` | `953B2817` | 63484 | `8CE3A0E8` |
| `lzo-boot` | `e79da8ce` | `f8807cb16561` | `c78853690920` | `32c6356c8938` | `44177BB7` | 64256 | `8CE3A3E8` |

Hashes are SHA-256 prefixes; the full ones are in the evidence. Each file's
envelope build is `6df3ccca1988`. The reader's screen still shows the
build of its game-time code (the column above): those parts are Main's
bytes, and their build string cannot change without changing them. The
new files are told apart on the console by `LEFTOVER CLEARED` and by
their CRC in `launch-timing.txt`.

How the leaf reaches the old recipes: `src/loader/stage_leftover_clear_leaf.inc`,
the same sixteen instructions as `stage_leftover_clear.S` as a top-level
`asm` in the stage's C file, so no recipe changes. The CD music recipe
keeps its object (`KUI_STAGE_LEFTOVER_CLEAR_LEAF_OBJECT=1`) and names both
switches either way; rebuilt at `27adf9e2` and `bb45b4d6` with
`BUILD_ID=b3fd7835b486` it gives the delivered bytes (also at `6df3ccca`).

Checks run (the spec's list, nothing more):

- The tool: each recorded source gives its shipped file; Main's VGA change
  gives Main's file; with the fixes the residents, worker and relocation
  files are unchanged; the stage is at `8CE00000`, ends below `8CF00000`
  and carries the leaf and the TV table.
- `tests/test_startup_fixes_readers.py`: the linked leaf executed, the TV
  table and the handoff's order, the VGA relay and the packaged stage, and
  the order CRC, clear, VGA identify, TV identify in each stage main.
- `tests/test_startup_fixes_admission.py`: the installed K-UI
  `f178e0bc09d5`'s own admission functions admit each new file on its
  route and give every answer they give Main's file.
- `make test-game-vga`, `make test-game-tv60`,
  `tools/check_gui_lines.py --installed-has 5032d31d211d...`: pass.
- The audits and the low layout read:
  [audit.md](evidence/startup-fixes-round-1/audit.md). No family finds
  launch data in the cleared range; the virtual card's state is in the
  stage. In the hook readers Monaco's start-up would reach the heap hook
  and the SD lease (a restart on New with a virtual card is the expected
  reading); in the others only data.

The independent read (one, as the spec names) found no blocking defect
and refuted none of the audit. It found two low issues, both fixed in
`6df3ccca`: the header tested raw `__sh__`, which
`tests/test_asm_audit.py` keeps to `kui/target.h`; and this branch's source
gave both fixes to the VMU lite reader (Standard VMU On) and the TV catalog
to physical-disc stages. The header now uses `KUI_SH_COMPILER` and leaves
Windows CE, Smash, the physical disc and the VMU lite reader off for both
(checked with the preprocessor for each family; off on the host). Other
SH tests of this branch that build `retail_stage.c` with the VGA stage on
(for example `test_retail_low_resident.py`) now see the fixes in their
stages; they were not run.

Not done or not established: no console run; `retail-boot` (Standard VMU
On) and GD Play unchanged; no put-back in the hook readers; the original
game executables were not run on the host for this round (the TV catalog's
original-backed run is the CD music round's).

## Console result (6 December 2026)

[evidence/startup-fixes-round-1/console-2026-12-06.md](evidence/startup-fixes-round-1/console-2026-12-06.md).
Standard (Off/Off): every game boots except Monaco, broken as before. New
(X) with Virtual VMU Off: Kanon and Monaco work. Virtual VMU On (dual and
A1): not working; the owner shelved the virtual VMU routes for a later
study. zso and lzo: not run yet (no images). Open: Monaco on Standard.
