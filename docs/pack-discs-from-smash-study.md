<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Pack discs: what the Smash Pack modules can do for the others (study)

Status: **study and finding, 11 December 2026. Documentation only. Read from
the source and the records. Nothing built, no console run, no game program
read** (none is on hand in this session).

The owner, 11 December 2026: "Why not digest the smash pack modules and see
if they can be made universal for pack games?"

Written on Fable at max effort, ultracode off, in one session with no
subagents. No independent review was run.

Baseline: Main `2a1679b4`; the Smash stages `cc81e63ca4d2`; K-UI
`1ea24df141e9`. The CD music line's hand-over study
([cdda-f2-handover-spec.md](cdda-f2-handover-spec.md), on
`claude/hopeful-franklin-iw92h9`) is used for its counts and reasons.

Tags: [code] this repository's source; [count] a host count, here or in a
cited record; [console] an owner's console result, as its record gives it;
[record] earlier docs; [design] a choice this document proposes;
[inference].

A **pack disc** here is a disc whose first program starts another program:
a launcher in front of one game, or a menu in front of several.

## In short

- **Part of the Smash work is already universal** [code]. The Smash outer
  module does not hook the collection's menu. It hooks the disc's
  **transfer program**, `GINXFER.BIN`, as it is read, and recognises it by
  its bytes alone.
- **That transfer program is on 39 of the 426 discs with CD audio**
  [count: the hand-over study's `tables.txt` A]. Smash Pack's, Quake III's
  and Unreal Tournament's (US) are the same file, byte for byte [count].
  The other 36 were not compared.
- **A transfer the outer does not recognise already passes through
  untouched** [code]. The outer's reader holds nothing in the game's
  memory, so the game's own hand-over works under it.
- **What is not universal is everything that makes Smash's own games
  complete**: their exact identities, the Genesis game selection, the
  shared save card, the Windows CE helpers and the return to the menu.
- **So the answer is two layers** [design]:
  1. **Host.** Run a pack disc on a reader that holds nothing in game
     memory. This works for every kind of hand-over. K-UI already has such
     readers, and two have carried a launcher on the console. What is
     missing is K-UI choosing one for a pack disc.
  2. **Features for the second program** (virtual VMU, CD music). That is
     the Smash method made general: at the transfer, load a fresh prepared
     reader for the program being started. It is possible for discs with
     the transfer program. It needs new reader builds and has one open
     design problem ([below](#layer-2-the-open-problem)).
- **Layer 1 is the universal step and is small. Layer 2 is a project.**
- **Before any build, one free console check**: the pack discs that failed
  on 4 December, with Background loading Off
  ([below](#first-steps)).

## 1. What the four Smash modules are

| Module | What it does | Built from |
|---|---|---|
| **Outer**, `retail-smash-menu.kui` | Runs the collection's original menu on the low foreground reader. Watches for the transfer program. Holds a table of three prepared children | `Makefile.smash-menu-loader` |
| **Native child**, `retail-smash-native-menu.kui` | A reader with the virtual-card worker for the Genesis engine (`MDE_US.BIN`), and the return to the menu | `Makefile.smash-native-menu` |
| **VC2 child**, `retail-smash-vc2.kui` | Starts the collection's Virtua Cop 2, a Windows CE program, with its save helper and its return | `Makefile.smash-vc2-child` |
| **Swirl child**, `retail-smash-swirl.kui` | The same for Sega Swirl | `Makefile.smash-swirl-child` |

How a game is started from the collection menu [code:
`src/loader/smash_menu_loader.c`, `smash_menu_loader_stage.inc`,
`smash_menu_loader_entry.S`, `retail_async.c`]:

1. **Before launch, K-UI prepares each child as a file on the card**, a
   "capsule": the child's reader module with its disc map, proofs and card
   already filled in. A capsule is a launch that has been frozen. K-UI
   records where each capsule lies on the card
   ([smash-menu-capsule.md](smash-menu-capsule.md)).
2. **The outer starts the original menu** on the low foreground reader.
   That reader lives below `8C008000` and takes nothing from the game's
   memory.
3. **After every disc read, the reader calls one check**
   (`kui_smash_menu_loader_redirect`). When the read has just put the
   transfer program's code at `8CFD2000` (244 bytes, CRC `A0FC2827`), the
   check changes one word in it: where the transfer jumps when it has
   finished.
4. **The menu's own launcher does the whole transfer as it always does.**
   Its last jump now lands in K-UI's hand-off code instead of the new
   program.
5. **The hand-off code looks at what was transferred.**
   - Not one of the three children: it puts every register back and jumps
     to the new program, as the original would have.
   - A child: it checks the machine is idle, reads that child's capsule
     from the card, checks its CRC, writes in what the menu chose, and
     enters the capsule as a fresh launch.
6. **For the Genesis engine the capsule adopts the program the transfer
   already loaded** (`smash_native_gin_stage.inc`). It checks those bytes
   against K-UI's proof, puts back what the menu had written into them,
   attaches the reader and the card, and resumes exactly where the transfer
   would have jumped.
7. **On leaving a game**, the child's exit hook loads the outer's capsule
   again, and the menu starts afresh with its context put back.

## 2. Which parts are general, and which are Smash's

| Part | General? | Why |
|---|---|---|
| The hook on the transfer program | **Yes, for every disc with that exact file** | It tests only the transfer program's bytes and address [code] |
| Passing an unknown transfer through | **Yes** | The path is in the code today. Whether it ever ran on the console is not established: every Smash game is one of the three children |
| The low foreground reader as host | **Yes** | It holds nothing in game memory. It carried Quake III through its launcher [console, 2 November: `native-foreground-control.md`] and carries the Smash menu [console] |
| The capsule: a frozen launch on the card, loaded by raw card reads | **Yes, as a method** | The publisher and loader are general code under Smash names. Any reader module can be a capsule's content in principle |
| Adopting the program the transfer loaded | **As a method** | The code holds the Genesis engine's size, CRC and offsets as constants |
| Which child a transfer means | No | Three fixed cases, told apart by load address, sector count and folder |
| The children's proofs and identities | No | Exact CRC and SHA-256 of the menu, the engine and the two CE programs |
| What the menu chose (the Genesis game) | No | A table of the collection's ten command rows |
| The shared save card, the CE save helpers, the return | No | Built for these programs |
| **Where the hand-off code lives** | **No, and this is the hard one** | It sits in the boot area, `8C008100..8C00C000`. That was reviewed for the Smash menu only. Other programs use that area: Monaco Grand Prix and Dead or Alive 2 do [record: hand-over study, R2] |

## 3. How many discs this touches

From the hand-over study's file lists of the 426 discs with CD audio
[count: `tables.txt` A]. The rest of the library was not counted.

- **39 carry `GINXFER.BIN`.** Among them:
  - 15 have the launcher shape (a small first program and `GINSU.INI`):
    Quake III ×2, Looney Tunes Space Race, Le Mans ×2, Rogue Spear, Unreal
    Tournament (US), Striker Pro 2000, ESPN NBA2Night, Dreamcast Generator
    ×2, an Official Dreamcast Magazine disc, Demolition Racer, Speed Devils
    Online, and Smash Pack itself;
  - 23 have a large first program: the eight DreamOn discs in the list,
    the Fur Fighters/DOA 2 demo disc, and full games that keep the transfer
    program (NBA 2K, NFL 2K, Buzz 2000 ×4, PAL Unreal Tournament and
    others);
  - 1 more is in neither of the study's two lists.
- **The Japanese menu discs do not carry it**: Dreamcast Magazine GD
  Vol 3, 5 and 8, Dreamcast Express Extra, Sengoku Turb, Visual Park.
  Sengoku's menu loads each part's own loader and jumps to it [record].
  Each such way of handing over would need its own hook for layer 2. Layer 1
  does not care which way is used.

## 4. Layer 1: host a pack disc on a reader that takes no game memory

**Why the pack discs fail today** [record]. K-UI gives the first program a
reader with a worker (New (X), the CD music reader, or Standard with the
virtual card). The worker and the reader's disc map sit in the first
program's memory. The hand-over writes the second program over them.

**What already works** [console]:
- Quake III, with the low foreground control (2 November).
- Unreal Tournament (US) with CD music Off (6 December). K-UI's check
  happened to refuse the full New reader for its launcher, so K-UI used the
  standalone New reader, which has no lease.
- The Smash menu, on the Smash outer.

**What was never tried**: Dorimaga, DreamOn 4 and Generator failed on
4 December "with CD music Off, where an installed New reader takes the
game" [record: `cdda-background-test-102.md`]. A launch with Background
loading Off is listed there as not reported.

**The readers K-UI has that take no game memory** [code, record]:

| Reader | On the card today? | Carried a hand-over on the console? |
|---|---|---|
| Standalone New, `retail-native-standalone.kui` | Yes | Yes: Unreal Tournament (US) |
| Low foreground control (`Makefile.native-standalone-foreground`) | No. The Smash outer is built on it | Yes: Quake III, the Smash menu |
| Plain Standard, `retail-physical.kui` (Background Off, Virtual VMU Off) | Yes | Not established. It also sits wholly in the low area, `8C004000..8C007D00` [code: `retail_resident_low.ld`] |

**What layer 1 gives:** the disc's games start. Saves go to a real VMU.
There is no virtual VMU, no CD music and no background loading for them.

**What layer 1 needs** [design]: K-UI choosing such a reader for a pack
disc, and saying so. The design question is how K-UI knows:
- **The launcher shape** (a small first program and `GINSU.INI`) can be
  read from the disc before launch. It is 15 of the 39.
- **A menu with a large first program** (the DreamOn discs) looks the same
  in the file list as a full game that only keeps the transfer program. A
  blunt rule "the disc has `GINXFER.BIN`" would take CD music and the
  virtual VMU away from those full games. PAL Unreal Tournament plays with
  CD music today [console].
- So for those, either a reviewed list, or K-UI names the setting in the
  options, or K-UI learns from a failed start. That choice is the owner's
  and belongs to a short spec.

The same step should end the silence found in
[the Smash settings diagnosis](smash-vc2-settings-diagnosis.md): K-UI
starting a disc on a reader that cannot run its games.

## 5. Layer 2: a fresh reader for the second program

This is the Smash method with the Smash-only parts replaced:

| Smash today | General form [design] |
|---|---|
| Three fixed children | A table K-UI fills at launch: one row for each program the disc can start |
| The child is told apart by fixed numbers | By the row whose file the launcher has just read |
| Exact identities compiled in | Each row carries the hashes K-UI took when it prepared the capsule |
| The Genesis selection table | The transfer's own context, carried across as bytes |
| The engine's constants in the adoption code | The same numbers from the row |

What it would give: virtual VMU, CD music and background loading inside
the games of a pack disc, each with the reader K-UI would give that game
alone. A Windows CE part could get the Windows CE reader, as Smash's two
do.

What it costs:
- **A new general outer module**, from the Smash outer.
- **K-UI prepares every program the disc can start**, before the menu
  runs. Each means reading and proving one program from the card. The
  Generator disc has 236 program-like files, so "every" needs a rule.
- **The readers used as children must accept a hand-over** (adopt, or
  take the context). That is new start-up code in each, so each is a new
  build with its own console acceptance. The parts that stay in memory
  while the game runs need not change.
- **A return to the menu** is extra again: each child reader would need
  what Smash's native child has.

### Layer 2: the open problem

The hand-off code and its card reader must survive the transfer, in memory
that neither program uses. Smash keeps them in the boot area, reviewed for
its one menu. For an unknown first program that is not proved, and K-UI
cannot prove it by reading the program [record: hand-over study, R2].

One idea to examine with the transfer program on hand [design, not
verified]: keep only a few hundred bytes of hand-off code, in the unused
tail of the transfer program's own last sector, and let it fetch the rest
through the host reader, which is still intact under layer 1. It needs the
transfer program's 244 bytes read and the launcher's staging rule checked.
Neither file is on hand here.

Until that is solved, layer 2 is safe only for reviewed discs, as Smash is.

*Studied on 11 December 2026 with the transfer program on hand:
[pack-layer2-study.md](pack-layer2-study.md). The tail idea holds by
reading, and the code can run before the transfer copies anything.*

### Where a direct start fits

The CD music line built a **direct start** today for Unreal Tournament (US):
K-UI starts the game's program in place of the launcher
(`85556a4d`, not yet on the console). It gives the game the full reader
with no new reader code. It needs one reviewed row for each disc, and it
cannot serve a menu, where the player chooses while the disc runs.
Layer 2 would do without the rows. Layer 1 is what every disc without a
row gets.

## 6. Smash Pack itself

- **Virtua Cop 2 dropping to the Dreamcast menu** is the settings matter in
  [the diagnosis](smash-vc2-settings-diagnosis.md). Layer 1's "say so"
  covers it.
- **CD music inside Smash's Virtua Cop 2 and Swirl** is not this work.
  Their children have no CD music player, and the Windows CE CD music
  readers have no Smash save or return. With capsules the child could in
  principle be a CE CD music reader; whether the collection's Virtua Cop 2
  runs on the kernel the standalone disc's reader was built for is not
  established.

## First steps

| # | Step | Who, and cost | Answers |
|---|---|---|---|
| 1 | **Console, no build.** Dorimaga, DreamOn 4 and Generator with Background loading **Off**, CD music **Off**, Virtual VMU **Off**: start a game from each menu | The owner. Three launches | Whether the plain reader already carries their hand-overs. If not, the low foreground control is the one to package |
| 2 | **Console, no build.** The Smash check of the diagnosis | The owner. One launch | That the Smash route is intact |
| 3 | **Host, with the owner's disc archives.** Hash `GINXFER.BIN` on all 39 discs; list which second programs are Windows CE | Opus, medium. Needs the archives of 20 November uploaded to the session | Whether one hook serves all 39; which discs layer 1 alone cannot serve |
| 4 | **Spec: layer 1 in K-UI.** How K-UI knows a pack disc, which reader it takes, what it tells the owner. Includes the Smash settings message | Fable, max, after 1 to 3. Then Opus, high, to build. K-UI only; one console round | The universal step |
| 5 | **Study: layer 2's open problem**, with the transfer program on hand | Fable, max. Only if the owner wants features inside pack games | Whether the general outer can be built safely |

## Not established

- Whether the other 36 transfer programs are the same file.
- Whether the plain Standard reader survives a transfer on the console.
- Whether the outer's pass-through path has ever run on the console.
- Which second programs on the menu discs are Windows CE. A native reader
  cannot serve those under layer 1.
- How the Japanese menu discs hand over, apart from Sengoku.
- How many pack discs are outside the 426 with CD audio.
- The size of the general outer and of its table: the hand-off code was
  not measured here.
