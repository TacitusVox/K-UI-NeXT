<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Pack discs, layer 2: full readers inside the games (study)

11 December 2026. A study by reading: no build, no console test, no host
run of K-UI code. It answers the open problem of
[the pack-disc study](pack-discs-from-smash-study.md#layer-2-the-open-problem):
where the code that swaps readers can live while a launcher hands over to
a game.

The owner's goal [the owner, 11 December]: pack games should run with
Background loading and CD music, not only start.

Inputs, private and not committed (hashes only):
[the script](evidence/pack-layer2-study/gin_facts.py) and
[its output](evidence/pack-layer2-study/gin-facts.txt).

| File | Bytes | SHA-256 |
|---|---:|---|
| `GINXFER.BIN`, the same on Quake III, Smash Pack and Generator | 8,436 | `fa12196993a7c757a78565963e257cd33443f80b3f226729fdc1cf7da51ed5b3` |
| Quake III Arena `1ST_READ.BIN` | 98,692 | `5c7506857fdea9062ae322dd20bb4691ca5bcee1e066e90029666eb5c994f088` |
| Sega Smash Pack `1ST_READ.BIN` | 212,324 | `3a311b189a4870ccbefc4fcd306e2d38e5ae810ae5edd225af6b9aa6d5df5f10` |
| Generator Vol. 1 (USA) `1ST_READ.BIN` | 162,784 | `b959e430953592e9fc22bcb06f76f9f152b0638f7d5343fb53f2c9b1501c0d2d` |

Tags: [read] read in the owner's files for this study; [code] this
repository's source; [count] the script's output; [record] earlier docs;
[design] a choice this document proposes; [inference].

## In short

- **The open problem has an answer** [design, from read]. The swap code
  does not need the boot area. The transfer program's own last sector has
  1,804 unused bytes, and K-UI already decides what every disc sector
  contains. A small piece of code can ride there.
- **It can run before the transfer copies anything** [read]. At that moment
  the old program and its reader are still whole. So the code can fetch
  everything else through ordinary disc reads, from whichever reader is
  running. It needs no card code of its own.
- **That also gives the way back** [design]. The same hook works under a
  full reader, when a game hands back to the menu or on to its next part.
  Today that hand-over is what kills a full reader (Unreal Tournament,
  Quake III).
- **No change to any reader that stays in memory** [design, to verify].
  The hook is a change to the disc map K-UI builds, not to reader code.
- **What must be built:** K-UI's preparation for a pack disc; about 2 KB of
  new hand-over code; and one small addition to the start-up stage of the
  readers used inside the games. Those readers become new builds.
- **Three things are not established** and decide whether it works on the
  console: disc reads made at the hand-over moment, leaving a full reader
  cleanly, and a free place on the disc image for the prepared readers
  ([section 6](#6-not-established)).
- **So the first step is a small proof on the console**, not the whole
  build ([section 7](#7-proposed-steps)).

## 1. What the transfer program does

`GINXFER.BIN` is a 8,192-byte header and 244 bytes of code [count]. A
launcher uses it like this [read: Quake III's and Generator's launchers;
Smash's holds the same constants]:

1. It masks interrupts.
2. It works out two places from the top `8CFE0000`: the transfer block at
   `8CFD0000`, and below it the place for the next program
   (block − program size, rounded down to 64 KiB).
3. It reads both files there in whole sectors. The transfer file is read
   as 5 sectors, `8CFD0000..8CFD2800`.
4. It fills the header: where the next program lies, how many sectors, and
   the arguments and paths for it.
5. It shuts its own systems down and jumps to the code at `8CFD2000`.
   (Corrected in [the step A spec](pack-hook-proof-spec.md#15-corrections-to-earlier-records):
   in Quake III's routine the one shutdown call is the disc file system's
   finish function.)

The code [read]:

1. finds its own address (it runs wherever it was loaded);
2. copies the next program to `8C010000`;
3. looks through the copied program for a **context block** (the same
   magic, id and size as its own header) and copies the 8,192-byte header
   into it. This is how arguments reach the next program;
4. sets the stack and vector base to `8C00F400` and starts the program at
   `AC010000`.

All three launchers carry a context block of their own [count], so a game
handing back to the menu passes arguments the same way.

Two corrections to earlier records:
- The next program is staged below the transfer block, not below
  `8CFE0000`. Unreal Tournament's game is staged at `8CD50000..8CFCD000`
  [inference from read], not `8CD60000..8CFDD000` as
  [the UT diagnosis](cdda-unreal-diagnosis.md) has it. Its conclusion does
  not change. The Quake III audit's figures already follow the right rule.
- Generator carries the same `GINXFER.BIN` as Smash Pack and Quake III
  [count]. The pack-disc study had compared three other discs.

## 2. Where the swap code can live

| Place | Who writes it | Safe? |
|---|---|---|
| The boot area `8C008100..8C00C000` (Smash today) | K-UI's stage, at launch | Only for a reviewed first program. Others use that area [record] |
| **The tail of the transfer block, `8CFD20F4..8CFD2800`** | The reader, as part of the launcher's own 5-sector read | **Yes, by the launcher's own arithmetic** [read]: the next program is staged below `8CFD0000`, and the launcher writes only the header after the read |

The tail is 1,804 bytes [count]. On the disc those bytes are padding after
the end of the file. Nothing reads them: the launcher checks the header,
and the code uses only its own 244 bytes [read].

**How the bytes get there** [design]. K-UI's disc map says, for each part
of a track file, where it lies on the card
(`struct kui_retail_extent`: file block, card block, count [code]). K-UI
can point the blocks of that one disc sector at a prepared copy on the
card: the original 244 bytes with its first instruction replaced by a
jump, and the new code after it. That costs two more map entries. The
reader serves the sector as it serves any other. No reader code changes.

Not possible for compressed images (ZSO), whose map is of another kind
[code]. Such a disc would stay on layer 1.

## 3. The hand-over, step by step [design]

The new code is in two parts: a **stub** in the tail, and a **body** it
fetches.

1. The launcher jumps to the transfer code. Its first instruction now
   jumps to the stub. Nothing has been copied yet: the old program, its
   reader and the filled header are all intact.
2. The stub reads the body with ordinary disc calls, through whichever
   reader is running. The body lies in **spare sectors**: disc sectors no
   file uses, which K-UI's map points at a prepared file on the card.
3. The body looks at the header to see which program is being started,
   and finds its row in a table K-UI prepared.
4. **No row, and the running reader is the plain host:** the body returns
   to the transfer code, which runs as on the original disc. This is
   layer 1's behaviour.
5. **A row:** the body reads that program's **capsule** from the spare
   sectors into the staging area the launcher itself just used, and
   checks its CRC. A capsule is what Smash already uses: a reader module
   prepared for one program, frozen before launch [code, record].
6. It keeps the 8,192-byte header and the 16 bytes the launcher wrote at
   `8C0080F0` (folder, first CD audio track) in the capsule's seed.
7. It puts the firmware's original entries back, moves the capsule to
   `8C010000` and enters it, as the Smash hand-off does [code].
8. The capsule starts as any K-UI launch of that program: it loads the
   program from the card, proves it, and installs its reader. Then it
   copies the kept header into the program's context block, as the
   transfer would have.

The transfer's own copy never runs in step 5 onward. The program is read
twice, once by the launcher and once by the capsule. For a 2.6 MB program
that is some seconds more [inference from
[the Smash timing record](smash-launch-timing.md): about 0.5 MB a second].
Using the launcher's copy instead is possible later; Smash does it for
its Genesis engine.

**The way back.** The game's reader uses the same disc map, so the same
stub is served when the game reads the transfer program to return to the
menu, or to go on (Quake III: launcher, intro, game). The stub runs
before the copy, so the full reader is still alive to fetch the next
capsule. Then the reader is simply left behind.

**A program with no row, under a full reader:** the transfer cannot be
allowed to run, because its copy would overwrite the reader. The body
stops with a page that names the program.

## 4. What each part costs

| Part | New? | Size of the work |
|---|---|---|
| The host reader (foreground, with the sound-memory rule) | No change | The module the owner tested on 11 December |
| Readers' resident code (what stays in memory beside a game) | No change | |
| The stub and body | New | About 2 KB of SH-4 code with host tests. Smaller than Smash's hand-off, which carries its own card reader |
| The readers' start-up stage | One addition | Apply a context seed after the program is proved. Does nothing when the seed is blank. Smash's native child has this step with fixed numbers [code: `smash_native_gin_stage.inc`] |
| The readers used inside pack games | New builds | The Background New reader and the CD music reader, built as separate "pack" modules. The installed readers stay as they are |
| K-UI | New preparation in the Games loading path | Know a pack disc; list the programs it can start; prepare a capsule for each with the reader the owner's settings choose; find spare sectors; write the prepared file; add the map entries |
| Menus and settings | No change | Background loading, CD music and Virtual VMU keep their meaning, and now reach the games of a pack disc |

**Which programs get a row** [design, open]. One for each program file
the disc can hand over to, not for each game. A menu that starts one
emulator with different game files needs one row; the header carries the
game's name. How K-UI lists the programs of a disc it has not seen is not
settled: candidates are the files named in `GINSU.INI` and the files that
hold a context block.

**Round 1 of layer 1 changes shape.** Its rule "use the plain host
whatever the settings say" would become "host the launcher on the plain
reader, and give each game the reader the settings choose". Its way of
knowing a pack disc carries over. It should not be built as written.

## 5. What this does not cover

- **Windows CE programs** on a pack disc. No native reader serves one.
- **Discs without the transfer program** (Dorimaga, the Japanese menu
  discs). Each has its own way of handing over. They stay on layer 1.
- **Smash Pack** keeps its own modules. Its hook checks the transfer
  code's 244 bytes and would not accept a changed first instruction.
- **CD music in Smash's Virtua Cop 2 and Swirl**: both are Windows CE.
- **The failures with both settings On** on Dorimaga and Toy Commander.

## 6. Not established

In the order that matters:

1. **Disc reads at the hand-over moment.** The launcher has masked
   interrupts and shut its systems down (only its disc file system, by
   the later reading: see step 5 of section 1). The stub then calls the
   disc entry directly. K-UI's readers serve a read inside the call [record:
   the foreground reader; code], so this should work [inference]. It has
   never been done on the console.
2. **Leaving a full reader behind.** After the last read, the Background
   New reader may hold a card read open, the virtual VMU may hold a save
   not yet written, and CD music may be playing. The Smash native child
   has an exit step for this; the general readers do not. Each needs to be
   read before it can be used inside a pack game.
3. **Spare sectors.** K-UI must find a run of disc sectors that no file
   uses, long enough for the body and the capsules (roughly 40 to 150
   sectors each). GD images usually have large unused runs [inference];
   it was not counted on the owner's images. A game that reads raw
   sectors outside its files could collide; none is known.
4. **The firmware's original entries.** The body must put them back
   before a capsule starts. Smash's stage saves them at launch [code]. A
   general capsule needs them from K-UI or from the host's stage.
5. **The reader's place against the staging area.** A full reader's
   memory must not lie where the launcher stages the next program or
   where the body puts the capsule. K-UI can check this for each row
   before launch [design]; the rule is not written.
6. **Whether the map change needs no reader change** for every image
   kind K-UI supports (2,048- and 2,352-byte sectors, GDI and CDI). Read
   for the map's structure only.
7. **The second programs themselves.** None was on hand. Whether Quake
   III's intro and game, or Generator's programs, hold a context block or
   are admitted by the Background New and CD music readers is not known.
   [The hand-over study](pack-discs-from-smash-study.md) notes that some
   such programs would not be admitted on their own either.
8. The 36 other discs with `GINXFER.BIN`: whether theirs is this file.
   The stub does not depend on the launcher, only on this file's bytes.

## 7. Proposed steps

One behaviour change at a time, each with its console answer.

| Step | What it does | Answers | Model | Effort | Ultracode |
|---|---|---|---|---|---|
| **A. Proof of the hook** | K-UI test build that adds the map entries for one disc; a stub that reads some spare sectors through the host reader, checks them, and lets the original transfer run. The games must start exactly as on 11 December | Points 1, 3 and 6: the tail survives, the map change works, disc reads work at that moment | Spec: Fable. Build: Opus | Max, then High | Off |
| **B. One game on a full reader** | The body, the stage's context seed, and one "pack" build of the Background New reader. One disc, one game (Quake III's chain is the natural one: three hand-overs) | Points 2, 4, 5 and 7 for one reader | Fable for the spec and the reading of the reader; Opus to build | Max, then High | Off |
| **C. CD music inside a pack game** | The same with the CD music reader | The owner's goal | Opus, from B's spec | High | Off |
| **D. K-UI does it for any disc with the transfer program** | The general preparation and the rule that replaces round 1 | Universality | Fable for the spec; Opus to build | Max, then High | Off |

Step A's spec: [pack-hook-proof-spec.md](pack-hook-proof-spec.md)
(11 December 2026). It passed on the
console on 1 January 2027 for Quake III and Generator, which settles points 1,
3 and 6 for those two images.

Step B's spec: [pack-quake3-background-spec.md](pack-quake3-background-spec.md)
(1 January 2027), for Quake III; passed on the console the same day. It uses the stand-alone New reader, which
lies below the games and stays through every hand-over, so it needs neither
the body nor the capsules of section 3, and no new reader build.

Step C's plan: [pack-quake3-cdda-spec.md](pack-quake3-cdda-spec.md)
(1 January 2027), for Quake III; passed on the console the same day. It does
not take the way of the table above: the CD music reader cannot lie below
the games, so the plan starts the game program directly.

Step D's spec: [pack-auto-route-spec.md](pack-auto-route-spec.md) (1 January 2027). It is smaller than the table's: K-UI
chooses the pack reader by itself for listed discs. The hook for any disc is left for later.

Step A needs no second programs. Steps B and C need the game programs of
the test disc on hand for the host checks (for Quake III: `INTRO.BIN` and
`Q3_USA.BIN`, whose hashes are already recorded).

Each step that builds a K-UI starts from a merge with the CD music line
and runs `python3 tools/check_gui_lines.py` first.
