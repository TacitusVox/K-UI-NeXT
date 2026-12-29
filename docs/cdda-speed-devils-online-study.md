<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: Speed Devils Online, study

Written 24 December 2026 (CST). Cause 13 of
[what is left](cdda-what-is-left.md). Paper work: nothing was built for
delivery, no source changed, and nothing ran on a console.

**27 December 2026: the European disc is built** ([record](evidence/cdda-speed-devils-online-europe-build/README.md)). Its files
showed one picture that has no room, so option E went in, in a reader file
of its own. It is console-run and accepted the same day
([result](evidence/cdda-speed-devils-online-europe-build/README.md#the-console-round-27-december-2026)).
The US disc has the same change in a file of its own, accepted too
([result](evidence/cdda-speed-devils-online-us-build/README.md#the-console-round-27-december-2026)).

Tags: [program] read in the owner's program; [code] read in this
repository at `d6d839b8`; [host] a host run
([evidence](evidence/cdda-speed-devils-online-study/README.md)); [console]
the owner's runs; [record] an earlier document; [inference]; [estimate].

**Second reader, 25 December 2026 (UTC).** The cause, the direct start, the
new rule and the recommendation stand. The room for pictures did not: it is
smaller than the page said, and a picture without room stops the game
instead of showing as noise.

- **Checked:** every script came out the same again. Read again in the
  program, with other tools: the hand-over, the start-up, the picture mode
  and its changes, the order in which a race loads, the sound start, the
  drive check and the ways out. The game's start-up and its own memory
  library were run on the PC beside the helper's block. Commits 1 and 2 were
  written from section 9 and put on the source as it is now (`691b5806`):
  both programs are READY with the records of section 9.7, and three of the
  test targets pass (`test-native-direct-start`, `test-shared-game-launch`,
  `test-gui-launch-preparation`).
- **Corrected:** the room, 224,320 bytes and not 364,960 (6). What happens
  to a picture without room (6, 7, 9.8). How the report is saved, and what
  leaving the game shows (9.8). The interrupt repair: four discs have used
  it, not one (7, 9.8). The share of long runs (4). The build's base and
  fingerprint, which have moved (9.1, 9.4).
- **Added:** what the builder's tests need (9.3), and the files that can
  tell before the launch whether the pictures fit (6, 9.5).

**Settled, 25 December 2026 (UTC).** A third read took the points where the
author and the second reader differed, in the program and in the reader's
source. On both points that carry the recommendation the second reader is
right.

- **The room is 224,320 bytes.** Every place in the program that asks the
  pool for memory was read. The blocks made at boot are never given back,
  and no menu takes another large one.
- **A picture without room stops the game.** This game reads a picture
  straight into the memory it asked for, and does not look whether it got
  any.
- **The order.** The build can start now. The launch waits for one run of
  the file helper (9.5), because those files show whether everything fits.
- **Corrected:** which six sound tables a race loads (6). What option E cuts
  and what it risks (8). The size of a plain picture (9.5). The old room in
  the evidence's `facts.txt`.

## In short

- **What is wrong.** The disc starts with a small launcher. The launcher
  plays two films. Then it copies the real game, `SDO.BIN`, over the memory
  where K-UI's CD music helper sits. The game's first disc read then lands
  in overwritten memory. That fits the crash at the start screen.
- **Why it was slow.** What you saw was the launcher's films, read through
  the reader of 9 December [inference].
- **What fixes it.** K-UI starts `SDO.BIN` itself and leaves the launcher
  out. It did that for Unreal Tournament (US), which then played with music
  twice. K-UI must also learn how this game starts its controllers. Today it
  would refuse the game for that.
- **What it costs.** Two small steps in K-UI. The reader does not change.
  With CD music On, the two opening films do not play.
- **Can it be built now?** The US disc: yes. No launch and no file has to
  come first. The European disc needs two files from you.
- **The main risk is memory.** Beside the helper the game has room for a
  picture of about 180,000 bytes. Without the helper it has about 470,000. A
  picture that needs more stops the game on the helper's own page. Probably
  they all fit, but that is not shown.
- **Your PC can show it before the launch.** One run of the file helper on
  the European disc brings the pictures, the sound lists and the two files
  that disc needs (section 9.5). The launch waits for that run. If something
  does not fit, the fix is known and small, but it changes the reader.
- **Odds at the first launch** [estimate], once the files show that
  everything fits: about 4 in 5 that the game starts, and about 3 in 5 that a
  race runs with music and clean pictures. Without that check they are about
  3 in 4, and a little under 1 in 2.
- **Next step:** your word to build it, and that one run of the file helper.
  The build can travel in one K-UI with other fixes that change only K-UI.

## 1. The discs

Your library holds two versions. Earlier lists count one.

| | US | Europe |
|---|---|---|
| Product | `T17718N` V1.002 | `T17713D 50` V1.003 |
| Start program `1ST_READ.BIN` | 506,932 bytes, CRC-32 `EF2949E8` | the same file |
| Game program `SDO.BIN` | 1,523,980 bytes, CRC-32 `2520A748`, on hand | 1,524,332 bytes, **not on hand** |
| `IP.BIN`, CRC-32 | `A42E7BA7` | `E37FD8CD` |
| Music tracks | 9 (4 to 12) | 9 (4 to 12) |

Both launchers are the same, byte for byte [host]. So one cause covers both
discs. The US files came from you on 24 December.

## 2. The run of 9 December

- It was the **US** disc, on K-UI's reader `116aa23527c4`, with CD music On,
  Background loading New and Virtual VMU Off [record:
  [run](cdda-class-launch-result.md)].
- Your words: it "booted, was kind of sluggish, and then crashed getting to
  the start screen". No report was saved.
- The disc was never tried with CD music Off.

## 3. What the launcher does

[program], and [host] for the matches:

1. It plays `LOGO.SFD`, which cannot be skipped. Then it plays `INTRO.SFD`
   until Start, the film's end, or 112 seconds.
2. It reads its script, `GINSU.INI`. The script names `SDO.BIN` in the disc's
   root and the first music track, 4.
3. It loads a small copy program, `GINXFER.BIN`, near the top of memory, and
   the whole of `SDO.BIN` just below it.
4. It leaves two notes for the game: "started by a launcher" and "first
   track 4".
5. `GINXFER.BIN` copies the game to `8C010000..8C184800` and starts it.

The two relatives do the same:

| | Speed Devils Online | Rogue Spear (E) | Looney Tunes (E) |
|---|---|---|---|
| Routine that starts the next program | its own copy | 376 of 405 halfwords equal | 376 of 405 |
| The notes it leaves | the same code | equal | equal |
| `GINXFER.BIN` | `688C64ED` | not compared | the same file |
| Films | in the launcher | none | in a separate program |
| Starts itself again later | no | before every mission ([its study](cdda-rogue-spear-study.md)) | no |

So nothing in the hand-over is new. Two things differ. The films are inside
this launcher, and it carries the game's short name in its code.

## 4. Why it fails

| | Address |
|---|---|
| The reader's helper, at the bottom of the launcher's memory pool | `8C136280..8C17D2C0` |
| The game's copy | `8C010000..8C184800` |

The helper lies wholly inside the copy [host]. The reader's low part at
`8C004000` survives. The game's first disc call goes through it into the
overwritten helper [inference].

Two other discs with this kind of launcher ended the same way [console]:

- Unreal Tournament (US): a restart, until K-UI started its game directly.
- Rogue Spear (E): a few seconds of black, then a restart, no page.

Looney Tunes (E) was never tried through its launcher. It got a direct start
at once.

**Slow and crashed are two different things.** The films need about 510 KiB
a second [estimate], and decoding them keeps the processor busy. The reader
of 9 December fetched a game's reads one small block at a time [record]. The
two together fit "sluggish" [inference]. They have nothing to do with the
crash.

**What today's reader changed:**

- It fetches most of a game's reads in long runs: 64 blocks in 100 in UEFA
  Dream Soccer, and 92 to 97 in three games whose own readers hold the same
  code [console: [last round](cdda-run-fix.md)]. That would help the films.
  By how much was not measured.
- It puts itself back when a game restarts its controllers or its interrupt
  table. The game program needs both (section 7).
- It still cannot follow a program that copies another one over it. Today's
  K-UI still admits the launcher [host]. So **a new launch with CD music On
  would crash again**.

**Is a launch with CD music Off needed first?** No. It would most likely
play without music [inference]. It would not change the fix.

## 5. The game program

`SDO.BIN` is a plain Sega-library program. It is Speed Devils' engine built
with another compiler. It does not start another program and plays no films
[program].

**Today K-UI refuses it**: "SDK not recognized" [host]. One check fails, the
way it starts its controllers. Every other check passes: size, serial port,
controller driver, memory allocator (syMalloc 2.01) and exits (family 19,
as in Kao the Kangaroo, which was heard with music).

K-UI knows this place in the start-up as layout rule D2. Here three
constants load in another order. A trial rule for that order gives [host]:

- K-UI's whole launch check: READY, on the accepted reader `1897440c59f4`.
- The reader's own start checks pass on that record. Four other programs,
  used as controls, give the answers they should.
- Of 448 programs, only this one has the form.

**The nine review points for a direct start**
([list](cdda-f2-handover-spec.md#6-more-rows)):

| # | Point | Answer |
|---|---|---|
| 1 | The launcher's identity | Known for both discs |
| 2 | The script | Names `SDO.BIN`, in the root |
| 3 | The game file | Plain, for `8C010000`, within K-UI's limits |
| 4 | K-UI's launch check | Passes with the new rule |
| 5 | What the launcher passes | First track 4 adds 0 to each track. Without the note it also adds 0. The game asks for the right tracks |
| 6 | 50 or 60 Hz | The game asks for it itself |
| 7 | Memory restarts in play | None: the pool is made once |
| 8 | Sound driver | `MANATEE.DRV`, the same file as POD SpeedZone (US), which plays with music |
| 9 | Further hand-overs | None found. The disc's other programs are the launcher and its two small helpers |

Point 5 matters: Looney Tunes is expected to play one track off after a
direct start [record]. This game is not.

## 6. The room beside the helper

This is the open question. The sizes come from the program [program]. The
game's own start-up, run on the PC beside the helper's block, asked for the
same blocks at boot, and its own memory library leaves the same room [host:
[blocks](evidence/cdda-speed-devils-online-study/outputs/startup-blocks.txt),
[room](evidence/cdda-speed-devils-online-study/outputs/allocator-run.txt)].

| | Bytes |
|---|---:|
| The game's memory pool | 13,590,112 |
| The program's own blocks, made at boot and kept | 140,640 |
| Three large blocks, made at boot and kept | 9,857,120 |
| The picture work area, in menus and races | 3,077,152 |
| K-UI's helper | 290,880 |
| **Left** | **224,320** |

Without the helper, 515,200 bytes are left.

What the game takes from that:

- **Small sound blocks.** 15,360 bytes and a few small pieces are visible in
  the code. This page allows 33,500, which is what
  [Speed Devils](cdda-speed-devils-fix-study.md) keeps from its boot on. The
  most seen there while a race loads is 50,048 [record].
- **One picture at a time**, while it is loaded [program].
- **The sound tables of the loaded banks.** The menus load one, of 3,768
  bytes. A race loads six: two for the track, one for all tracks, one for all
  cars, one for your car and one for the other cars [program: `8C07C88C`].
  Only four tables on the disc are large, 46,256 to 48,068 bytes each. The
  next one has 6,072 [host]. With three of the large ones a race has room.
  With all four it is close: about 700 bytes to spare at best, about 15,800
  short at worst. Two small files that are not on hand say which tables they
  are.

Pictures and tables do not need room at the same time: a race loads its
pictures first, and the end of a race gives every table back [program]. The
big sound files, up to 867,968 bytes, do not come out of this. They pass
through the three large blocks.

So 174,000 to 191,000 bytes are free for a picture [host:
[census](evidence/cdda-speed-devils-online-study/outputs/pool-census.txt)]:

| A picture | Needs | Beside the helper | Without the helper |
|---|---:|---|---|
| Packed, up to 512 wide | 67,584 at most | Fits | Fits |
| Plain, 256 by 256 | 131,104 | Fits, 43,000 or more to spare | Fits |
| Plain, 512 by 256 | 262,176 | **Does not fit**, 71,000 or more short | Fits |
| Plain, 512 by 512 | 524,320 | Does not fit | Does not fit, so the game cannot use one here |

**Whether the disc holds a plain 512 by 256 picture is not known.** The
picture files are not on hand. What there is:

- For a fit: 132 of the 138 files that are neither a car nor a track hold
  packed pictures only, by their sizes [host]. Speed Devils (US) loads each
  picture through one buffer of 131,072 bytes, so it has none that big
  [program]. This disc has 13 of its 16 tracks from there, by name, and
  their day pictures take half the bytes here [host].
- Against: 128 of 330 car files and 55 of 80 track files are large enough
  to hold such a picture [host]. This game's loader asks for each picture's
  own size, whatever that is [program].

So a fit is more likely than not [inference]. The files of section 9.5
answer it.

**A picture without room stops the game.** The game does not check whether
it got memory [program]. It asks the disc to read to an address near 0. The
reader refuses that read and stops on its own page, `FAULT CODE 00000100`
[code, host:
[refused read](evidence/cdda-speed-devils-online-study/outputs/refused-read.txt)].
A sound table without room ends the same way. Hydro Thunder (PAL) showed
that page on 11 December, after a read to a place the reader does not serve
[console: [round](cdda-f1-f2-round-1-delivery.md)].

Speed Devils is built differently. It reads each picture into a buffer of
its own and copies it from there [program]. So the noise in its menus is no
sign of what a lack of room does here.

## 7. Second causes looked for

About half of new discs fail their first launch on a cause nobody looked
for. These were looked for:

| Cause | Seen in | Here |
|---|---|---|
| One request for almost the whole pool | Looney Tunes | No. The biggest is 8,388,608 bytes, and it fits |
| The pool starts inside program data | Stunt GP | No. The program ends below it |
| The program clears the reader's low memory | Freestyle Scooter | No. Its only uses of that area are two unused debug calls that many games carry |
| A stack too deep | Viva Football | One 17,128-byte step. POD SpeedZone, which plays, has a bigger one. Depth not traced |
| Memory made again in play | Unreal Tournament | No |
| Controllers restarted at each picture-mode change | Speed Devils | Once on a US console, at boot, before any music. More often only on a PAL console without VGA. The reader handles it. Speed Devils raced with that |
| The interrupt table made again at each mode change | Speed Devils (no music), Monaco | Yes, with the same change. The reader now puts its two entries back. Music plays after that on three Monaco discs and on F1 Racing Championship (E) |
| The game leaves if the drive looks open or busy | — | It checks on every picture. The reader never gives those answers |
| The clock the reader's music needs | several | The game uses timer 2 and leaves timer 1. The reader covers that |
| A picture or a sound table without room | Hydro Thunder (PAL) shows the page it ends on | **Possible.** The game would stop: section 6 |

## 8. Options

| | Option | For | Against |
|---|---|---|---|
| **A** | **K-UI starts `SDO.BIN` directly, with one new layout rule** | No reader change. Played on a console with Unreal Tournament (US) | The films are lost with CD music On. The room is not proved |
| B | Leave CD music Off | Nothing to build | No music. Not tried |
| C | K-UI refuses the disc with a message | Tiny | Only replaces a crash with a sentence |
| D | The reader follows the hand-over, or steps aside | Films stay | Ruled out in the [direct-start spec](cdda-f2-handover-spec.md) |
| E | A, plus a memory row in a reader: the game's 8 MB block becomes a little smaller | Gives pictures and sound tables the room they lack. Looney Tunes's reader S and Speed Devils' fix 5b work this way | A reader change. How full a race fills that block is not known. Needed only if a picture or a sound table gets no room |

**Recommended: A.** If the build stops after its first step, the crash
already becomes K-UI's own refusal, which is option C for free.

**E is the fallback if something gets no room.** It was not built or tried.

- **The edit.** The word at `8C063EE0` holds the size of the 8 MB block, and
  only the code that makes that block reads it [program]. One halfword, at
  file offset `0x53EE2`, goes from `0080` to `007E`. The block is then
  131,072 bytes smaller.
- **What that gives.** Room for a plain 512 by 256 picture, with 43,000 bytes
  to spare at worst, and for any six sound tables [host:
  [census](evidence/cdda-speed-devils-online-study/outputs/pool-census.txt)].
  If only sound tables lack room, 32,768 bytes are enough: the word becomes
  `007F8000`.
- **What it risks.** How full a race fills that block is not known. The
  files' sizes cannot tell: on the biggest track five of a race's files come
  to 6,948,238 bytes, and each car adds 331,000 to 462,000 [host,
  inference]. When the block is full, the game shows a line of its own about
  memory and waits for A or B [program]. So cut no more than the files of
  section 9.5 call for, and leave E out if everything fits. With E in, race
  a smaller track first: the three `CANADA` ones are the biggest.
- **What is known of such a cut.** Fix 5b took 262,144 bytes from the race
  block of Speed Devils, which has the same engine. Its races loaded and
  played [console: [result](cdda-speed-devils-5b-result.md)]. There a map of
  the memory had shown that part unused. Here nothing has.
- **Where it goes.** As a row in the common reader it needs no K-UI change,
  but that reader serves the other games too. In a reader of its own, as
  Looney Tunes has, it needs one more entry in K-UI [code].

## 9. Build spec

### 9.1 Base

- Source: the line `claude/hopeful-franklin-iw92h9` as it stands at the
  build. This page was written on `d6d839b8`. On 25 December the line was at
  `691b5806`.
- K-UI: the last one delivered from that line is `805766aa1783` (Yamazaki).
  Neither it nor `24bbf42dda98` before it has a console result yet.
- Reader: `1897440c59f4`, payload CRC-32 `A06FCA2A`. Not rebuilt for
  delivery.

### 9.2 Commit 1: the direct-start row (K-UI)

In `src/core/native_direct_start.c`, as for Looney Tunes: a comment, the
defines, the two `_Static_assert`s, and one row.

```c
#define SDO_US_TARGET "SDO.BIN"
#define SDO_US_TARGET_BYTES 1523980u
#define SDO_LAUNCHER_BYTES 506932u

    {"T17718N","V1.002","U",UINT32_C(0xa42e7ba7),SDO_LAUNCHER_BYTES,
     {0x6c,0x71,0x11,0x6a,0x39,0xce,0x47,0x5d,0x30,0x82,0xf0,0x51,0x91,0xfb,0x7a,0xaf,
      0x45,0x4e,0x1a,0xc9,0xaf,0xff,0x6b,0x18,0xa2,0xd3,0x1e,0x48,0xce,0x4c,0xfb,0xfb},
     SDO_US_TARGET,SDO_US_TARGET_BYTES,
     {0xaf,0x48,0xce,0x1f,0xf6,0xd7,0xc9,0x82,0xc5,0xd6,0x28,0xbf,0x7e,0x9a,0x81,0xa4,
      0xac,0x25,0xe8,0xe4,0xa8,0x70,0x01,0xf5,0x81,0x02,0xfe,0x8a,0xa7,0xc8,0x08,0xd5}},
```

Tests, in `tests/test_native_direct_start.c`: three rows instead of two, the
new row's values, and `row_checks` with Unreal Tournament as the other row.

Alone, this commit makes K-UI refuse the disc instead of crashing.

### 9.3 Commit 2: layout rule D19 (K-UI)

Name D19, value `15u`. The source uses values 1 to 9 today. Other studies
of this round ask for D14 to D18, with values 10 to 14. Settle the numbers
once, at the build. The number is not in the record: the trial patch with 10
and commit 2 with 15 give the same one [host].

- **Switch:** `GUI_SWAP_ROOT ?= 1` in `Makefile.dc`, a copy of the
  `GUI_HOOK_ENTRY_ROOT` block. It adds `-DKUI_NATIVE_SWAP_ROOT=1` to
  `$(GUI_ENTRY_ROOT_OBJECTS)` and one field to `entry-root.config`. An
  `#error` if `KUI_NATIVE_LAYOUT_RULES` is off. Never in a reader's recipe.
- **The form**, a new function after `uniform_store_root` in
  `src/core/vmu_native_layout.c`:

```c
static bool uniform_swapped_root(const uint8_t *p,size_t n,uint32_t base,size_t call,
    uint32_t upper,uint32_t *rx_slot,uint32_t *rx,uint32_t *tx_slot,uint32_t *tx) {
    if(call<10u || call>n || n-call<4u || (u16(p+call)&0xf0ffu)!=0x400bu) return false;
    unsigned t=(u16(p+call)>>8)&15u;
    if(t>3u || u16(p+call+2u)!=0xe400u ||
       (u16(p+call-10u)&0xf0ffu)!=0x400bu || (u16(p+call-8u)&0xf00fu)!=0x2002u ||
       !literal(p,n,base,call-6u,6u,tx) || !literal(p,n,base,call-4u,5u,rx) ||
       !target(p,n,base,call-2u,t,upper)) return false;
    *tx_slot=((base+(uint32_t)call-2u)&~3u)+4u*(u16(p+call-6u)&255u);
    *rx_slot=((base+(uint32_t)call)&~3u)+4u*(u16(p+call-4u)&255u);
    return true;
}
```

- **The scan:** in `uniform_from_bound`, right after D2's pass, only when the
  pass asked for is D19. A second match refuses.
- **The pass:** the last one in `layout_from_bound`, after D10's, with
  `KUI_VMU_NATIVE_LAYOUT_RULES_D12` and nothing found so far. Buffers stay
  4-byte aligned.
- **The log name** "D19" in `src/apps/games_native_cache.inc`.
- **No list of programs.** Only this program has the form.
- The working version is
  [trial-rule.diff](evidence/cdda-speed-devils-online-study/trial-rule.diff).

Expected [host]: call `8C0BBD80`, receive buffer `8C276430`, send buffer
`8C26A410`, record `1cbe6c1a…0140808`. The record is never stored, so the
second launch is checked as fully as the first.

**For the builder** [code, host: tried by the second reader on `691b5806`]:

- `trial-rule.diff` goes onto `691b5806` as it is; the places have moved by
  6 to 15 lines.
- The switch reaches four objects: `games_retail.o`, `vmu_native_heap.o`,
  `vmu_native_layout.o` and `vmu_native_resolution_cache.o`.
- The refusal tests belong in `tests/test_vmu_native_layout_rules.c`. They
  only run if `tests/run_native_exit_rules.sh` gets a state for this switch.
  Copy how it treats `hook`: the list of states, its switches, the `tail=1`
  line and the late rule's line.
- A second match is refused inside the scan, not in the form. To test that,
  use a whole program image, or make the scan a function of its own, as
  `uniform_hook_roots` is.
- `tests/test_games_native_witness.py` counts the lines of `Makefile` that
  use `GMCACHE_LIST_FIXTURE_FLAGS` (6). A new test target that uses them
  needs that number raised.

### 9.4 Commit 3: the reader-inputs fingerprint (record)

`vmu_native_layout.c` and its header count as reader inputs, so the
fingerprint in `config/distribution.json` moves. At `691b5806` it is
`0639adaf…e83ddc7`. First show that every accepted reader rebuilds to its
delivered bytes. Then record the new value. The delivery's documents,
evidence and `docs/gui-lines.json` go in a commit of their own.

### 9.5 The European disc's files, and what else that run can bring

The file helper that made the US bundle, `tools/kui-launcher-files-bundle.py`,
makes this one too, on the PC. `tools/kui-cdda-startup-bundle.py` has to lie
beside it.

```
python3 kui-launcher-files-bundle.py "disc.gdi" SDO.BIN GINSU.INI \
  TRACKSSOUND.BIN CARSSOUND.BIN HARCADE.CHB TEXBASE.CHB DAY.CHB ANIM.CHB \
  YEL1.CHB YEL3.CHB YEL4.CHB YEL6.CHB VERT7.CHB VERT8.CHB YEL9.CHB \
  YEL11.CHB YEL16.CHB YEL21.CHB
```

- `SDO.BIN` and `GINSU.INI` are for the European row.
- The two `SOUND` files say which sound tables a race loads, for each track
  and each car.
- The picture files show whether the disc uses a plain picture that does not
  fit. They are two general ones, two for each of the 16 tracks, and one
  colour for each of the ten cars whose files are large enough. The other
  colours of a car have the same size. A track's dusk and night files are
  within 4 % of its day file [host].
- The sound and picture files have the same sizes on both discs [host]. So
  what they show should hold for the US disc too [inference].
- In all that is 48 files, 31,616,178 bytes. With the start-up files that
  the helper adds, it stays 1,398,000 bytes under its limit of 32 MiB. If
  the ZIP is too large to send, `ANIM.CHB` can wait: 4,330,526 bytes less.
- How to read a picture file [program: `8C019438`, `8C0192E4`]: 2 bytes of
  version, a 4-byte number of pictures, then the pictures. Each has a
  12-byte name, 2 bytes of flags (with `0x80`, 12 more bytes), a 4-byte
  format, a 2-byte width and a 2-byte height. With flag `0x10` it is packed:
  a 4-byte size, then that many bytes. Without it, it is plain: width ×
  height × 2 bytes for the formats 1, 2 and 3, and × 4 for format 0. The two
  sound lists are read at `8C07D098` and `8C07D204`.

**The order.** The build does not wait for this run. The launch does.

1. You give the word to build, and run the helper once.
2. The files are read: the largest plain picture, and the six tables of each
   track and car. Section 6 has the room for both.
3. If everything fits, the launch uses the new K-UI and the reader of section
   9.1. If something does not fit, option E goes in first (section 8).

The same command on the US disc would answer the memory question too. It
would not bring the European `SDO.BIN`.

**The row, later.** One more small commit when `SDO.BIN` is here: product
`T17713D 50`, V1.003, "E", IP CRC-32 `E37FD8CD`, target 1,524,332 bytes. The
new rule most likely fits it too [inference]. Its launcher is the US one, so
its table test needs another disc as the "other" row.

### 9.6 What stays unchanged

Every reader, byte for byte. This disc with CD music Off. Every other disc's
answer.

### 9.7 Host checks

1. `python3 tools/check_gui_lines.py` passes.
2. Every accepted reader rebuilds to its delivered SHA-256.
3. With `GUI_SWAP_ROOT=0` the four objects of section 9.3 are the old ones.
4. The 426-program route run: every row as before.
5. `route_paths.sh` on this disc: launcher READY `ee39da9a…`, `SDO.BIN`
   READY `1cbe6c1a…` with "exit rule family 19", "layout rule D19" and
   "allocator syMalloc 2.01".
6. `make test-native-direct-start`, `make test-shared-game-launch`, `make
   test-native-exit-rules`, `make test-games-native-cache`,
   `tests/test_games_native_witness.py`. New refusals for the rule: another
   load order, no store before it, the wrong register, two matches, another
   target, a mode other than 0. Also `make test-gui-launch-preparation`, for
   the lists of the launch cache.
7. K-UI's production admission on the packaged reader bytes, and
   `tools/stage_distribution.py --verify-gui`.
8. One independent read of commits 1 and 2.

### 9.8 Console run: one launch

The files of section 9.5 are read before this launch. If they call for
option E, it is in.

Cold boot. First confirm the K-UI build on the first line of the Diagnostics
page.

| | |
|---|---|
| Game | Speed Devils Online, US, `T17718N`, `SDO.BIN` CRC-32 `2520A748` |
| Settings | Background loading On - New (X), CD music On, RAM patches Off, Virtual VMU Off |
| Do | Go through the menus into a race. Play a few minutes. Then, while music plays, hold both triggers with A, B, X and Y for about three seconds, on the controller in port A. Both pages must say REPORT SAVED TO SD. Do not add Start |
| Look for | No opening films. Music in the menus and the race. Pictures as they should be |
| Bring back | `launch-timing.txt`, `STREAM.TXT`, one line on how far it got, and a photo of any stop page. No video |
| Controls | None. The change reaches only this disc, and the host checks cover the rest |

`STREAM.TXT` should name the program `SDO.BIN`, 1,523,980 bytes. Only the
button hold writes it. A, B, X, Y and Start together are the game's own
reset: it goes back inside the game, and from one screen it leaves [program].

| What you see | What it means | Next |
|---|---|---|
| Plays with music, clean pictures | It works | Accept. Then the European disc's row (9.5) |
| The helper's page while a menu or a track loads: `FAULT CODE 00000100`, with an SP that starts with `8C007F` | The reader refused a disc read. A failed card read ends on this page, and so does a picture or a sound table that got no room after all | Diagnosis. If it was room: option E, or a larger cut |
| The same code with an SP that starts with `AC007F` | The game left. Normal after you left it. By itself: its drive check or a disc error | By itself: diagnosis |
| A line of the game's own about memory, which waits for A or B | One of the game's own large blocks is full. With option E in, the cut was too large | Diagnosis. With option E: cut less |
| K-UI refuses, with a line about CD music | The row, the rule or the disc's file does not match | On the Diagnostics page press Y and send `diagnostics.txt` |
| The films play, then a crash | An older K-UI is running | Check the Diagnostics line |
| A restart or black screen, no films | The direct start fails | Diagnosis |
| Starts, the pad does nothing | The new rule bound the wrong buffers | Diagnosis |
| Plays, no music | The interrupt entries were not put back, or the track calls differ | Read `STREAM.TXT` |
| Freezes with no page, or some pictures are noise | Not expected from a lack of memory, which gives the page above | Diagnosis, with [the lease note](lease-starves-pool.md) |

**Why these odds** [estimate]:

- Direct start has run on two discs [record]. Unreal Tournament (US) played
  twice. Looney Tunes (E) started, then froze on one very large memory
  request. This game makes no such request.
- The causes that stopped other games were looked for here (section 7).
- The reader's repair of the interrupt table has worked for four discs
  [console].
- What stays open is the room for pictures and sound tables, and a miss
  stops the game. The files of section 9.5 close that before the launch.
- So, once they show that everything fits: about 0.8 that it starts, and
  about 0.6 that a race runs with music and clean pictures.
- If option E had to go in: about 0.8 and 0.5, for the risk in section 8.
- Launched without the files: about 0.75 and 0.45.
- If the US disc plays, about 0.9 for the European one.

### 9.9 What it can share

- One K-UI build with any other fix that changes only K-UI. The studies of
  [4 Wheel Thunder](cdda-4-wheel-thunder-study.md) and
  [Marionette Handler](cdda-hidden-start-study.md) also add layout rules. The
  proof that all readers rebuild is then done once.
- Looney Tunes (E) uses the same three pieces: direct start, allocator 2.01
  and a new layout rule. Its launch with reader S is still open. If it plays,
  the odds here go up. This build does not wait for it.
- [Rogue Spear](cdda-rogue-spear-study.md) shares at most the K-UI build. It
  starts itself again before each mission, and that needs reader work.

## 10. When to stop and ask

- A reader does not rebuild to its bytes.
- Any of the 426 rows changes, or the record differs from 9.3.
- The disc's `SDO.BIN` is not the reviewed one.
- The files of section 9.5 show a picture or a set of sound tables that does
  not fit. Then option E goes in before the launch. It changes a reader, so
  it needs your word.
- A stop page or a crash on the console: diagnose before building more.

## 11. Not established

- Whether the crash of 9 December was a restart or a freeze.
- How the disc behaves with CD music Off.
- The European `SDO.BIN`.
- Whether the disc holds a plain picture larger than 256 by 256, and which
  files a race's six sound tables are. The files of section 9.5 answer both.
- How full a race fills the 8 MB block. It matters only for option E.
- The page that a picture without room ends on. It was read in the program
  and in the reader's code, and the refused read was run on the PC. No
  console has shown it for this game.
- How often a race reads the disc while music plays.
- How deep the stack goes in play.
- The online modes.
- The full 426-program run with the new rule. It is check 4 of the build.
- The numbers in section 6 come from the program and from runs on the PC.
  None was measured on a console.

## 12. Corrections to earlier pages

- The run of 9 December was the **US** disc. The
  [E1 spec](cdda-e1-allocator-spec.md), the [E1 round](cdda-e1-round.md) and
  the [roadmap](cdda-finish-roadmap.md) name the European one.
- There are **two** discs, not one.
- Those pages, the triage and [library-compat-us.md](library-compat-us.md)
  judged the launcher as if it were the game. The game itself is refused
  today, its memory pool is 13,590,112 bytes, and its sound driver is
  `MANATEE.DRV`, not `AUDIO64.DRV`.
- [shelved.md](shelved.md) and [the run's record](cdda-class-launch-result.md)
  ask for a launch with CD music Off and a RAM map first. Neither is needed.
- The helper starving the game's memory is not what this crash shows. It
  stays possible later, for pictures and sound tables.

## 13. Model and effort

| Step | Model and effort |
|---|---|
| Commits 1 to 3 and the host checks | Opus, high: accepted pieces reused |
| Independent read | Opus, high |
| Package, records | Opus, medium |
| Reading the files of section 9.5 | Opus, medium |
| Option E, only if those files call for it | Opus, high: a memory row like those of other games |
| The European row | Opus, medium |
| A stop on the console | Opus, high; medium if the page names the check |

Ultracode off. Nothing here needs max effort or Fable.
