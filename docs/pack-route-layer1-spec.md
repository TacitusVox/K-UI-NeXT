<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Pack discs, layer 1: the reader and K-UI's rule (spec)

Status: **written spec, 11 December 2026. Documentation only. Nothing here
is built for delivery. One scratch build and its host checks were run to
see that the reader still builds; no console run.**

The owner, 11 December 2026: "1) no dice 2) works. Do spec for layer 1.
Attached photo is what it did for step 1 for generator."

Written on Fable at max effort, ultracode off, in one session with no
subagents. **No independent review was run.**

**Correction, later on 11 December 2026.** This file described the low
foreground reader as accepting DMA reads into video memory and the stream
reads. The module round 0 delivered has neither. Both belong to its
descendant, `Makefile.native-ocram-bootstrap`, which the Smash collection's
reader is built from. The lines concerned are corrected in place and
marked. Round 0's console results are not affected. Details:
[pack-sound-memory-dma-spec.md](pack-sound-memory-dma-spec.md), section 9.

It follows [the study](pack-discs-from-smash-study.md) and
[the Smash settings diagnosis](smash-vc2-settings-diagnosis.md).

Baseline:
- Source: Main `2a1679b4` (this branch adds documents only).
- K-UI `1ea24df141e9`, `installed` in `docs/gui-lines.json`.
- The plain reader on the owner's card: `KUI/apps/games/retail-physical.kui`,
  build `f8807cb16561` by its own stop page [console]. Its source is public
  commit `e79da8ce` [record: AGENTS.md].

Tags: [code] this repository's source; [count] a host count or run;
[console] an owner's console result; [record] earlier docs; [design] a choice
this document makes; [inference].

A **pack disc** is a disc whose first program starts another program.

## In short

- **The Smash route is intact** [console, 11 December]. With Virtual VMU On,
  Background loading Off and CD music Off, Virtua Cop 2 starts from the
  collection. The diagnosis stands.
- **Generator's page is not a hand-over failure** [console, code]. The
  second program was already running. It asked for a disc read that the
  plain reader does not accept: a DMA read to a destination outside the
  plain reader's rules.
- **So layer 1's reader is the low foreground reader, not the plain one**
  [design]. It takes nothing from the game either. It carried Quake III's
  launcher on the console on 2 November, and the Smash outer is built on
  its descendant. *Corrected: it does not accept more kinds of read than
  the plain reader. Reads into video memory and the stream reads are the
  descendant's. What is left of the reason for preferring it: it installs
  no SDK interrupt callbacks, and its console record. Whether the plain
  reader carries these discs as well is open (see the notes of 11 December
  at the end).*
- **It builds from today's source** [count]: 73,392 bytes, and its three
  host checks pass. One older host test has a stale line
  ([4.6](#46-checks-these-and-no-more)).
- **Two rounds:**
  - **Round 0** needs no K-UI change. The foreground reader is copied in
    place of the plain reader for one session, and the owner tries the
    three discs. K-UI has had this route since November.
  - **Round 1** is the K-UI rule: K-UI picks the foreground reader for a
    pack disc by itself, and says so. It also ends the Smash silence.
- **No menu changes** [design]. The settings the owner already has are
  enough.

## 1. What the console said

### 1.1 Smash Pack

Virtual VMU On, Background loading Off, CD music Off: Virtua Cop 2 starts
[console: the owner, "2) works"]. K-UI `1ea24df141e9`, by the owner's own
check of the Diagnostics line.

### 1.2 Dreamcast Generator, with Background loading Off, CD music Off, Virtual VMU Off

The owner's photo, transcribed:

```
K-UI V2.0.0 LAUNCH
BUILD F8807CB16561
NATIVE GD IMAGE

REQUEST REJECTION DETAILS / NATIVE CALLER STACK
DREAMCAST GENERATOR
GD REQUEST REJECTED
FN CMD REJECT SP PARAM
00000000 00000011 00000007 8C00EAB8 00000000
PR S20 S36 S60
8C0BBBCE 00000000 00000000 00000000
STOPPED: PHOTO SCREEN
POWER CYCLE
```

Read with the reader's source at `e79da8ce`
(`src/loader/retail_resident.c`, `src/core/retail_gd.c`,
`include/kui/retail_gd.h`) [code]:

| Field | Value | Meaning |
|---|---|---|
| Page | "REQUEST REJECTION DETAILS / NATIVE CALLER STACK" | The plain Standard reader's own stop page |
| FN | `0` | A new disc request |
| CMD | `0x11` | Command 17: a DMA read |
| REJECT | `7` | `KUI_RETAIL_GD_REJECT_DESTINATION`: the address the data should go to was refused |
| PR | `8C0BBBCE` | The caller. It is 703,438 bytes above the load address. Generator's first program is 162,784 or 163,008 bytes (the library has two) [count: hand-over study, `tables.txt` A] |
| SP | `8C00EAB8` | The start-up stack, which a first program and a transferred one both use |
| PARAM, S20, S36, S60 | `0` | This page fills them only for a different rejection |

- **The hand-over had already worked** [inference from PR and the first
  program's size]. The caller lies beyond the launcher, so a second program
  is running and reading the disc through the plain reader.
- **What the plain reader accepts as a DMA destination** [code]: main memory
  `8C008000..8D000000` only (by any of its three addresses), aligned to
  32 bytes and wholly inside that range.
- **Which rule refused it is not established.** The page does not print the
  address. The likely one is video memory: games read textures and movies
  straight into it, and the plain reader has no rule for that
  [inference].
- **Corrected, 11 December.** This bullet said the low foreground reader
  has a video-memory rule and the stream reads. It does not: they are in
  its descendant, `Makefile.native-ocram-bootstrap` [code]. What was true,
  and what round 0 used: when the foreground reader refuses a request, its
  page prints the command, the disc position, the count and the
  destination. The destination turned out to be sound memory, not video
  memory.

### 1.3 Dorimaga and DreamOn 4

"No dice" with the same settings; no page or description was given. Round 0
asks for what each shows.

## 2. The reader for layer 1

| | Plain Standard (`retail-physical.kui`) | Low foreground (`retail-native-foreground.kui`) |
|---|---|---|
| Takes game memory | No | No. It also "installs no SDK interrupt callbacks" |
| Where it lives | `8C004000..8C007D00` | Below `8C007D00` |
| DMA read into video memory | Refused | Refused. *Corrected 11 December: "Accepted" described the descendant build* |
| Stream reads | Refused | Refused. *Corrected likewise* |
| Disc map | 160 slots | 64 slots. Audio tracks keep their numbers but lose their files when the map is too large |
| RAM patches | Yes | No: "requires RAM patches Off" |
| Virtual VMU, CD music, background loading | No | No |
| Carried a hand-over on the console | Generator's launcher [inference, 11 December] | Quake III [console, 2 November]; the Smash menu [console] |
| On the owner's card | Yes | No. Round 0 brings it |

Sources: [native-foreground-control.md](native-foreground-control.md),
`include/kui/native_standalone_foreground.h`, `src/loader/retail_resident_low.ld`
[code, record].

**The scratch build of 11 December** [count], at `78ee76df` (Main `2a1679b4`
plus documents):

- `make -f Makefile.native-standalone-foreground` gives
  `retail-native-foreground.kui`, 73,392 bytes. Its one capability record
  says Standard, 64 slots, no lease, no flags.
- `foreground-host-tests`: pass. `foreground-launch-route-tests`: pass, with
  the production launch code choosing the module at the plain reader's path.
  `tools/check_native_standalone_foreground.py`: pass.
- `foreground-map-tests` stops on one stale line
  ([4.6](#46-checks-these-and-no-more)).

That build is not a delivery: it was made in a scratch copy and removed.

## 3. Round 0: the foreground reader in the plain reader's place

**What it answers:** does the foreground reader carry these discs' second
programs? If it does not, round 1's rule would be built on the wrong
reader.

**Why it needs no K-UI change** [code, record]. When the file at
`KUI/apps/games/retail-physical.kui` is a foreground module, K-UI uses it for
Background loading Off with Virtual VMU Off, maps the disc for 64 slots, and
logs "Foreground control selected". The route has been in K-UI since
November and is in `1ea24df141e9` (`src/apps/games_retail.c`,
`include/kui/native_standard_route.h`).

### 3.1 Build

From a clean checkout of the commit to deliver, which must contain Main.

1. `python3 tools/check_gui_lines.py --installed-has 8f35898a` (the
   foreground route is in the installed K-UI).
2. `make -f Makefile.native-standalone-foreground`, in a fresh `BUILD`
   folder, with the default build identity (the commit's first 12 digits).
3. `make -f Makefile.native-standalone-foreground foreground-host-tests
   foreground-launch-route-tests`, and
   `python3 tools/check_native_standalone_foreground.py --build <BUILD>
   --report <BUILD>/artifact-proof.json --require-clean`.
4. `make test-game-vga`, and the check AGENTS.md asks of a native reader:
   the linked VGA catalog and hand-off in this module
   ([automatic-vga.md](automatic-vga.md)).
5. Record the module's size, build, payload CRC32 and SHA-256.

No source changes. If a step fails, stop and report; do not change the
reader to make it pass.

### 3.2 Package

A manual-copy ZIP, named with the America/Chicago time and the module's
build:

- `KUI/apps/games/retail-physical.kui`: the foreground module under the
  plain reader's name.
- `README`: the steps of 3.3, in plain words.
- An inventory: the one changed file with its hashes; "every other file is
  left as it is".

No K-UI, no other module, no KUP, no user data. The owner's own
`retail-physical.kui` is not in the repository, so the README's first step
is to copy it aside.

### 3.3 The console round

1. Copy `KUI/apps/games/retail-physical.kui` from the card to the PC. Then
   copy the ZIP's `KUI` folder onto the card.
2. Cold boot. Virtual VMU **Off** (VMU tools).
3. For each disc: Background loading **Off**, CD music **Off**, RAM patches
   Off. Start it. The launch log should say "Foreground control selected".

| Disc | Do | Note |
|---|---|---|
| Quake III Arena | Start; reach the game | The known case. It shows the rebuilt reader works |
| Dreamcast Generator | Start a game from its menu | The page of 1.2 should not come back |
| DreamOn 4 | Start a game from its menu | |
| Dorimaga GD Vol 1 | Start a game from its menu | |
| One ordinary game the owner knows | Start; play a minute | The same settings; shows nothing ordinary broke |

4. For any stop: a photo of the page. Say also whether the disc's menu came
   up, and which game was chosen.
5. Afterwards copy the saved `retail-physical.kui` back.

Leaving a game for the disc's menu may stop on a page instead of returning:
the foreground reader "does not automatically reboot after that return
screen" [record]. That is not a failure of this round; note it.

### 3.4 Reading the result

| Result | Next |
|---|---|
| Games start on all three | Round 1 as written |
| A page "GD REQUEST REJECTED" or "GD UNSUPPORTED" with COMMAND, LBA, SECTORS, DEST | A diagnosis of that one request (Fable, max). Round 1 waits for it |
| The console restarts or hangs with no page | A diagnosis with that disc's second program on hand, which the owner would supply |
| Quake III fails | The rebuilt reader differs from November's. Stop; compare with build `b46a8f805a5a` |
| The ordinary game fails | The same. Round 1 must not use this reader until it is explained |

## 4. Round 1: K-UI chooses the pack route

K-UI only. No reader source changes. One new file on the card.

### 4.1 The module's own path

`KUI/apps/games/retail-native-foreground.kui`: round 0's module under its
own name, so the plain reader stays where it is.

- A new K-UI constant for the path, in a K-UI-only header (new file
  `include/kui/native_pack_route.h`).
- Manual copy only. No entry in `config/distribution.json` and none in the
  updater's catalog, until the owner says otherwise. This is how the CD
  music reader was introduced [record: AGENTS.md].
- `src/apps/problem_report.c`: add the path to the module-header list, as
  was done for the CD music reader.

### 4.2 The pack test

Run in `prepare_source`, after the disc's metadata is read. Only for a
native program (not Windows CE) on a GDI that is not compressed, scrambled
or a CD image, on SCI storage, with no Smash child requested.

- **T1, the transfer program is on the disc:** the root holds a file named
  `GINXFER.BIN` of at most 65,536 bytes
  (`kui_game_metadata_find`, as the Smash code looks up its files).
- **T2, the launcher shape:** T1, and the root holds `GINSU.INI` (at most
  65,536 bytes), and the boot file is `1ST_READ.BIN` of at most
  **262,144 bytes**. `GINSU.INI` is looked for only when the boot file is
  that small.

Why 262,144 [design, count]: among the 426 discs with CD audio, 15 have
`GINSU.INI` and a small boot file. Fourteen of those boot files are 98,692
to 212,324 bytes. The smallest full game that keeps the transfer program is
773,008 bytes (hand-over study, `tables.txt` A). The fifteenth, Speed Devils
Online at 506,932, is left out on purpose: it is a shelved title. The tables
do not show that each of the fourteen also has `GINXFER.BIN` in its root;
one that does not simply gets no rule.

Cost for an ordinary game [design]: one root lookup. The implementer counts
the extra sector reads in the host test and states the number.

### 4.3 The three rules

Order: a Smash launch first (4.4). Then a direct-start row of the CD music
line, where its own conditions hold. Then these.

| Rule | When | What K-UI does |
|---|---|---|
| **P1, automatic** | T2, and RAM patches Off | Uses the foreground reader **whatever Background loading, CD music and Virtual VMU say** |
| **P2, by the settings** | T1 (not T2), Background loading Off, CD music Off, Virtual VMU Off, RAM patches Off | Uses the foreground reader in place of the plain one |
| **P3, a hint** | T1, and neither P1 nor P2 applies | Launches as today and adds the hint to the launch log |

For P1 and P2 the launch is prepared as the existing foreground route
prepares it: Standard, physical VMUs, the 64-slot map with its audio-file
fallback, the usual checksum and SDK checks. Nothing new is proved.

**Falling back.** If the foreground module is not on the card, or the disc's
map does not fit 64 slots even without audio files, K-UI launches as it does
today and says why in the log. It does not refuse: a card without the new
file behaves as before.

**P1 and the owner's settings** [design]. P1 does not change any saved
setting. It ignores them for this launch and says so. With Virtual VMU On,
the launch still goes ahead without the virtual card. This is the point of
layer 1: the owner does not have to turn a global setting off for one disc.

**How to build P1** [design; the implementer may choose another way that
gives the same behaviour]. `prepare_launch` is already a wrapper that calls
`prepare_source` and may call it again. When `prepare_source` finds T2 and
the request is not already in the pack form, it returns a "retry as pack"
result, and the wrapper calls it again with the Standard reader and a `pack`
argument. With that argument `prepare_source` treats Virtual VMU as Off,
takes the foreground path of 4.1 where it takes the plain reader's today,
and logs P1's lines. Only pack discs pay the second pass. Every other path
through `prepare_source` stays as it is.

### 4.4 Smash Pack says so

When all of these hold:
- the disc is the Smash Pack candidate (`kui_smash_native_child_candidate`);
- no Smash child was requested;
- the image is a plain GDI on SCI storage;
- the Smash menu loader is present (bundled in K-UI or on the card);
- and the settings keep the Smash modules out: Background loading not Off,
  or CD music On, or Virtual VMU Off, or RAM patches On, or a forced boot
  encoding;

K-UI refuses the launch with the reason of 4.5.

- The check sits in `prepare_source`, before `smash_collection_select`.
  The three Smash functions and their host test stay as they are.
- Without the loader there is no Smash route, and the disc goes on to P1.
- With the right settings nothing changes: the accepted route runs.

### 4.5 The words

K-UI's refusals keep their form: a first sentence that fills one log line
after "Retail boot: ", then the setting (`games_native_cache.inc`). Each
line below must fit 76 columns; the implementer checks the lengths.

| Case | Text |
|---|---|
| Smash, wrong settings | "Sega Smash Pack runs on its own modules." then " Set Virtual VMU On, Background loading Off and CD music Off" |
| P1 | "Pack disc: its first program starts another one." then "Pack disc: foreground reader; a real VMU for saves, no CD music" |
| P2 | "Pack disc: this disc can start other programs." then "Pack disc: foreground reader in place of the plain one" |
| P3 | "This disc can start other programs. If its games do not start:" then "set Background loading Off, CD music Off and Virtual VMU Off" |
| Module missing | "Pack disc: retail-native-foreground.kui is not on this card." then "Pack disc: starting as before; its games may not start" |
| Map too large | "Pack disc: this disc's file map is too large for the foreground" then "reader. Starting as before; its games may not start" |

The launch report's reader name for P1 and P2: "Pack, foreground reader".
The existing line "Foreground control selected: …" stays.

### 4.6 Checks (these and no more)

1. **A tests-only commit first:** `tests/test_native_foreground_mapping.c`
   line 93 says capability flag 3 with 48 slots is invalid. The header has
   accepted flag 3 (`KUI_NATIVE_FOREGROUND_CAP_VC2_PERSIST`) since the
   source came into this repository. Correct the line to what the header
   says; change no header.
2. **A host test of the pack test:** fixtures for T1 and T2 at both sides of
   every limit (no `GINXFER.BIN`; with it; with `GINSU.INI`; boot file of
   262,144 and 262,145 bytes; a boot file not named `1ST_READ.BIN`;
   Windows CE; a CD image).
3. **The production launch code on fixture images**, in the way
   `tools/run_native_foreground_launch_route.py` and
   `tests/test_games_native_cdda_route.py` drive it:
   - P1 chooses the foreground module's path under each of: New (X),
     Legacy (Y), CD music On, Virtual VMU On;
   - P2 chooses it only with all three Off;
   - P3 changes nothing but the log;
   - a disc without `GINXFER.BIN` gives the same module path and the same
     encoded map, byte for byte, as before the change, for every reader
     setting;
   - module missing, and map too large, fall back as 4.3 says;
   - RAM patches On keeps today's route.
4. **Smash:** the four wrong-setting cases refuse with the text; the right
   settings select the route as today; `make -f Makefile.smash-menu-ui-tests`
   with the four packaged stages passes unchanged.
5. **The module the K-UI will meet:** production admission against the
   actual `retail-native-foreground.kui` bytes of the delivery.
6. `python3 tools/check_gui_lines.py`, then the K-UI recipe of
   [gui-lines.md](gui-lines.md). `python3 tools/stage_distribution.py
   --print-reader-inputs` must give the recorded value. If it does not, a
   reader input was touched: move the change out of that file.
7. `make test`.

No mutation testing, no sweep over the owner's library, no second review,
unless the owner asks.

### 4.7 Commits

One behaviour each, in this order:

1. Tests: the stale foreground-map line.
2. K-UI: the pack test, P2 and P3.
3. K-UI: P1.
4. K-UI: the Smash message.
5. Documents and evidence, and `installed` in `docs/gui-lines.json` with the
   delivery.

The K-UI must be built from a merge that holds every line of
`docs/gui-lines.json`. The CD music line's direct start
(`claude/hopeful-franklin-iw92h9`, `85556a4d`) touches the same function;
merge it first and place the pack rules after it.

### 4.8 Delivery

One manual-copy ZIP: `KUI/runtime.kui` and `KUI/boot.kui` (identical), and
`KUI/apps/games/retail-native-foreground.kui`. `CONTROL/` holds the K-UI it
replaces. The README names the build the Diagnostics line should show. No
other module, no KUP, no user data.

### 4.9 The console round

Cold boot. For each, the launch record and what happened.

| Disc | Settings | Expect |
|---|---|---|
| Dreamcast Generator | The owner's usual ones | P1's lines; a game starts from the menu |
| Quake III Arena | The owner's usual ones | P1's lines; the game starts |
| DreamOn 4 | The usual ones first | P3's hint. Then all three Off: P2's lines; a game starts |
| PAL Unreal Tournament | CD music On, as it is played today | Unchanged: music plays. P3's hint in the log |
| Smash Pack | Virtual VMU Off | The Smash message, no launch |
| Smash Pack | Virtual VMU On, Background loading Off, CD music Off | The accepted route; Virtua Cop 2 starts |
| One ordinary game for each reader the owner uses | Usual | Unchanged |

### 4.10 What does not change

- Every reader's source and every installed module.
- The Smash stages, their selection code and their settings.
- The plain reader and what Background loading Off means for a disc without
  the transfer program.
- Saved settings, the menus and their options.
- The updater, its catalog and `config/distribution.json`.

## 5. Choices the owner can overturn

| Choice | Why | The other way |
|---|---|---|
| P1 overrides the settings for a launcher disc | The disc cannot run otherwise, and Virtual VMU is one setting for all games | Refuse with the reason, as Smash does |
| No new menu option | AGENTS.md rules menu changes out; "all three Off" already exists and K-UI's messages already name it | A "pack" value for Background loading, set per disc |
| Discs without the transfer program get no rule yet (Dorimaga, the Japanese menu discs) | How they hand over is not known. Round 0 shows whether the foreground reader carries Dorimaga | After round 0: the foreground reader for "all three Off" on any disc, or a short list |
| Smash refuses with wrong settings | Half a collection is worse than a message | Use the Smash modules whatever the settings are; that changes an accepted setting's meaning |
| The new module is manual copy only | It is not accepted yet | Add it to the full package after acceptance |

## 6. Not established

- Which destination Generator's second program asked for (1.2). Answered by
  round 0: sound memory, `00900000` (see the round 0 result).
- What Dorimaga and DreamOn 4 showed in the owner's step 1.
- Whether the foreground reader carries any of the three; round 0.
- Whether the rebuilt foreground reader behaves as November's
  `b46a8f805a5a` did on Quake III; round 0.
- Whether a second program on these discs is Windows CE. No native reader
  serves one.
- The transfer program's identity on the discs other than Smash Pack,
  Quake III and Unreal Tournament (US). T1 looks for the name only, which is
  enough for layer 1.
- Which of the launcher-shaped discs have `GINXFER.BIN` in the root, apart
  from those three.
- The foreground reader's speed against the plain reader's. It was not
  measured.

## 7. Model and effort for each step

| Step | Model | Effort | Ultracode |
|---|---|---|---|
| Round 0: build, checks, package, record | Opus | Medium | Off |
| Reading round 0, if a page or a restart comes | Fable | Max | Off |
| Round 1: the K-UI change from this spec | Opus | High | Off |
| Round 1: package and records | Opus | Medium | Off |
| Reading round 1, if a disc fails | Fable | Max | Off |

## Round 0 delivery (11 December 2026)

`KUI-Pack-Round0-Foreground-11DEC2026-0941-CST-f78c66b3511e.zip`, SHA-256
`97983579e7761df2389f87682696e05ff122f7ad648e44abaa1389f1fa6dca57`.
Built on Opus at medium effort from clean source `f78c66b3511e` (Main
`2a1679b4` plus documents).

- One file: `KUI/apps/games/retail-physical.kui`, the low foreground reader.
  73,392 bytes, build `f78c66b3511e`, payload CRC32 `46804567`, SHA-256
  `bb4a25403115897f0eaeb2e38e2fc6f17a2de99740c711a7a7c144a62c1cb5e3`.
- Checks [count]: `check_gui_lines.py --installed-has 8f35898a` passes for
  `1ea24df141e9`; `foreground-host-tests` and
  `foreground-launch-route-tests` pass; the artifact check passes with
  `--require-clean`; `make test-game-vga` passes; the VGA stage is linked in
  `stage.elf`.
- The owner's step 1 note: Dorimaga or DreamOn 4 came up in a Japanese
  internet menu; neither was tried further.
- Console result: below.

## Round 0 result and Generator's stop (11 December 2026)

Read on the strongest model at max effort, as 3.4 names. Nothing was built.

### The owner's result [console]

"So Dreamon and Dorimaga both worked - they may have worked before. As I
only tested one of them and got into some weird online-only section, I do
not know. Generator failed with a blue screen."

| Disc | Foreground reader `f78c66b3511e`, all three settings Off |
|---|---|
| DreamOn 4 | Worked |
| Dorimaga GD Vol 1 | Worked |
| Dreamcast Generator | A blue page, "GD STOP" (below) |
| Quake III Arena, an ordinary game | Not reported |

Not reported: where Generator stopped (before its menu, or after a game was
chosen, and which game).

### Generator's page

```
GD STOP
FN CMD          00000000 00000011
LBA COUNT DEST  0003879C 0000000A 00900000
```

| Field | Value | Meaning |
|---|---|---|
| FN | 0 | A request to the disc service |
| CMD | `0x11` | A DMA read, the same command as on the plain reader's page (1.2) |
| LBA | `0003879C` | Disc sector 231,324 |
| COUNT | `0xA` | 10 sectors, 20,480 bytes |
| DEST | `00900000` | The sound chip's wave memory, which is `00800000..009FFFFF`. The read is aimed 1 MiB into it |

"GD STOP" is the page this reader family shows for a refused request
[code: `report_fault`, `src/loader/retail_resident.c`]. It is the refusal of
1.2 again, now with its destination printed.

### Why both readers refuse it [code]

*Corrected, 11 December.* In both readers the destination of a read is
checked by `guest()` in `src/core/retail_gd.c`, which takes main RAM only.
Any other address ends as "destination refused". The video-memory windows
(`kui_retail_vram_dma_span`, through `dma_guest`) exist only in the
descendant build, and that rule's own record says "audio RAM ... remain
refused" ([vc2-vram-dma.md](vc2-vram-dma.md)): a line drawn when it was
written, with no game then asking for it.

So no reader K-UI has can serve this request. It is not a hand-over fault
and not a fault of the foreground reader's build.

### Not established

- **Which program asks.** The disc has 236 program-like files and three
  sound driver families, AM2's AICADRV (two builds), AUDIO64 and MANATEE
  [record: `docs/evidence/cd-audio-corpus-2026-11-20/games.json`]. No record
  says which of them loads from the disc straight into sound memory.
- **What a real console does with the request.** No record here says
  whether the drive's DMA reaches sound memory. KallistiOS's notes and
  Flycast's source were read and do not settle it. *Corrected, 11 December:
  the line "the disc shipped, so the request most likely completes and the
  data lands where it was aimed" was too strong. The console has a range
  check on that DMA which may stop it. The three candidates are in
  [pack-sound-memory-dma-spec.md](pack-sound-memory-dma-spec.md), 1.3.*
- Whether the plain reader carries DreamOn 4 and Dorimaga. Only one was
  tried on it, and that run ended in an online-only menu.

### What a fix would be (now specified, not built)

The spec is [pack-sound-memory-dma-spec.md](pack-sound-memory-dma-spec.md).
The outline written before it:

A new rule in the foreground reader, behind a build switch of its own so
every other module keeps its bytes: take a DMA read whose whole span lies
in `00800000..009FFFFF`, 32-byte aligned, and write it there by the
project's own rules for the sound chip's bus (`src/loader/toy_cdda_output.c`:
interrupts masked for each short burst, the bus's FIFO empty before it,
never beside a running G2 DMA).

- Room [count, build at `643e521d`]: the reader's low area ends at
  `8C007B00` and its stack begins at `8C007BA0`, so 160 bytes are free.
  *Measured since: the rule needs 340 (336 of code, 4 of data) and does
  not fit. The spec gives the new build the placement the Smash
  collection's reader already uses.*
- Checks: host tests of the bounds and of the delivered bytes, other
  modules' bytes unchanged, then one console launch of Generator.
- The bus timing on a console cannot be host-tested, and Flycast does not
  model that FIFO.
- Known need: this one disc.

### What round 0 settles for layer 1

A reader that takes no game memory carries DreamOn 4's and Dorimaga's
hand-overs [console]. Round 1 (section 4) stands as written. Generator
would be selected by P1 and stop on this same page until the rule above
exists.

Dorimaga has no transfer program, so round 1 gives it no automatic rule
(section 5). A check that costs no build would say whether it needs one:
with the owner's own `retail-physical.kui` back on the card and all three
settings Off, start a game from Dorimaga's menu and from DreamOn 4's.

| Step | Model | Effort | Ultracode |
|---|---|---|---|
| The check on the plain reader | The owner, two launches | | |
| Round 1, as section 7 has it | Opus | High | Off |
| A spec for the sound-memory rule, with its space audit | Fable | Max | Off |
| Building that rule from the spec | Opus | High | Off |

The spec was written on 11 December:
[pack-sound-memory-dma-spec.md](pack-sound-memory-dma-spec.md).

## The owner's further results (11 December 2026)

"So with both background and cd music off, Dreamon and Dorimaga worked.
Dorimaga crashed after trying a game with both on. Draemon the snowboarding
game worked but Toy Commander did not with both on. Quake 3 and an ordinary
game worked fine on round 0 reader."

| Disc | Settings | Result [console] |
|---|---|---|
| Quake III Arena | Round 0's reader | Worked |
| An ordinary game | Round 0's reader | Worked |
| DreamOn | Background loading Off, CD music Off | Worked |
| Dorimaga | Background loading Off, CD music Off | Worked |
| Dorimaga | Both On | "Crashed after trying a game" |
| DreamOn | Both On | The snowboarding game worked; Toy Commander did not |

What this settles:

- **Round 0's rebuilt reader is sound** for the known hand-over and for an
  ordinary game. The two rows of [3.4](#34-reading-the-result) that would
  have stopped round 1 did not happen.

Not stated, and it matters:

- **Which reader carried the two "both Off" rows**: round 0's module still
  on the card, or the owner's own `retail-physical.kui` copied back. If it
  was the owner's own, the plain reader carries these two discs as well,
  and round 1's rule could choose the plain route for them with no second
  module.

Not diagnosed, and not started:

- **The failures with both On.** With Background loading New and CD music
  On, K-UI uses a reader that keeps running beside the game and holds
  memory from the first program. The study's layer 1 exists because such a
  reader does not survive every hand-over to a second program
  ([pack-discs-from-smash-study.md](pack-discs-from-smash-study.md)).
  These results are consistent with it [inference]; no page or log was
  read. Round 1's rule is meant to keep pack discs off that reader. If a
  game on these discs hangs only with such a reader after round 1,
  [lease-starves-pool.md](lease-starves-pool.md) comes first.
