<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: Speed Devils Online, study

Written 24 December 2026 (CST). Cause 13 of
[what is left](cdda-what-is-left.md). Paper work: nothing was built for
delivery, no source changed, and nothing ran on a console.

Tags: [program] read in the owner's program; [code] read in this
repository at `d6d839b8`; [host] a host run
([evidence](evidence/cdda-speed-devils-online-study/README.md)); [console]
the owner's runs; [record] an earlier document; [inference]; [estimate].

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
- **Reader:** no change. Only K-UI changes, in two small steps.
- **Can it be built now?** The US disc: yes. No launch has to come first.
  The European disc needs one file from you first.
- **Odds at the first launch** [estimate]: about 8 in 10 that the game
  starts. About 1 in 2 that a race runs with music and clean pictures.
- **The main risk is memory.** About 365,000 bytes stay free beside the
  helper. A very large picture would not fit and would show as noise. One
  launch shows whether that happens.
- **What you lose:** with CD music On, the two opening films do not play.
- **Next step:** your word to build it. It can travel in one K-UI with
  other fixes that change only K-UI.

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
| Starts itself again later | no | before every mission (its study is not checked yet) | no |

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

- It fetches most of a game's reads in long runs: 64 to 97 blocks in 100 in
  the four games of its last round [console]. That would help the films. By
  how much was not measured.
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
| 9 | Further hand-overs | None found |

Point 5 matters: Looney Tunes is expected to play one track off after a
direct start [record]. This game is not.

## 6. The room beside the helper

This is the open question. All of it is arithmetic from the program
[program].

| | Bytes |
|---|---:|
| The game's memory pool | 13,590,112 |
| Three blocks made at boot and kept | 9,857,120 |
| The picture work area, in menus and races | 3,077,152 |
| K-UI's helper | 290,880 |
| **Left** | **364,960** |

Without the helper, 655,840 bytes are left.

What the game takes from that:

- small sound blocks: 15,360 bytes and a few small pieces are visible in the
  code. This page allows 33,500, the figure for Speed Devils (from its study
  in progress, not checked yet);
- the sound tables of the loaded banks: up to 198,776 if the six biggest
  were loaded together. The usual total is not known;
- one picture at a time, while it is loaded. A 256 by 256 picture takes
  131,072 bytes.

The big sound files, up to 867,968 bytes, do not come out of this. They pass
through the three kept blocks.

So even in the worst case one 256 by 256 picture just fits, with about 1,600
bytes to spare. A race loads its pictures before its sound tables, so the
usual case is better [program].

A 512 by 512 picture stored plain takes 524,288 bytes. That fits without the
helper and not beside it. The disc's texture files are not on hand, so the
biggest picture is not known. Two things help:

- Speed Devils (US) loads every texture page through one buffer of exactly
  131,072 bytes [program]. Pages of that size are likely here too
  [inference].
- The launch answers it, so nothing waits for the files.

A picture that gets no memory should show as noise, and the game should go
on [inference]. The study of Speed Devils now being written puts that
game's garbled menu pictures down to the same shortage. No second reader has
checked it yet.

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
| Controllers restarted at each picture-mode change | Speed Devils | Yes, already at boot. The reader handles it. Speed Devils raced with that |
| The interrupt table made again at each mode change | Speed Devils (no music), Monaco | Yes. The reader now puts its two entries back. Heard with Monaco only |
| The game leaves if the drive looks open or busy | — | It checks on every picture. The reader never gives those answers |
| The clock the reader's music needs | several | The game uses timer 2 and leaves timer 1. The reader covers that |
| A picture without room | Speed Devils | Possible: section 6 |

## 8. Options

| | Option | For | Against |
|---|---|---|---|
| **A** | **K-UI starts `SDO.BIN` directly, with one new layout rule** | No reader change. Played on a console with Unreal Tournament (US) | The films are lost with CD music On. The room is not proved |
| B | Leave CD music Off | Nothing to build | No music. Not tried |
| C | K-UI refuses the disc with a message | Tiny | Only replaces a crash with a sentence |
| D | The reader follows the hand-over, or steps aside | Films stay | Ruled out in the [direct-start spec](cdda-f2-handover-spec.md) |
| E | A, plus a memory row in a reader: the game's 8 MB block shrinks by the helper's size | Gives pictures the room they have without K-UI. Looney Tunes's reader S and Speed Devils' fix 5b work this way | A reader change. Nobody knows how full a race fills that block. Not needed unless pictures fail |

**Recommended: A.** If the build stops after its first step, the crash
already becomes K-UI's own refusal, which is option C for free.

**E is the fallback if pictures fail.** It was not built or tried. It is one
word: `8C063EE0`, `00800000` to `007B8FC0`, 290,880 bytes less. Only the size
of that block reads it [program]. It could ride in a reader that carries
other games' memory rows.

## 9. Build spec

### 9.1 Base

- Source: the line that holds K-UI `24bbf42dda98`, today `d6d839b8`. If a
  newer K-UI was delivered from that line, start from that one.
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

Name D19, value `15u`. Two other studies hold D14 to D18 with values 10 to
14. Settle the numbers once, at the build.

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

### 9.4 Commit 3: the reader-inputs fingerprint (record)

`vmu_native_layout.c` and its header count as reader inputs. The fingerprint
moves from `75c9ed3b…7f5fab21`. First show that every accepted reader
rebuilds to its delivered bytes. Then record the new value. The delivery's
documents, evidence and `docs/gui-lines.json` go in a commit of their own.

### 9.5 Later: the European row

One more small commit when its `SDO.BIN` is here. The same helper makes the
bundle: `tools/kui-launcher-files-bundle.py "disc.gdi" SDO.BIN GINSU.INI`.
The row: product `T17713D 50`, V1.003, "E", IP CRC-32 `E37FD8CD`, target
1,524,332 bytes. The new rule most likely fits it too [inference]. Its
launcher is the US one, so its table test needs another disc as the "other"
row.

### 9.6 What stays unchanged

Every reader, byte for byte. This disc with CD music Off. Every other disc's
answer.

### 9.7 Host checks

1. `python3 tools/check_gui_lines.py` passes.
2. Every accepted reader rebuilds to its delivered SHA-256.
3. With `GUI_SWAP_ROOT=0` the layout, cache and exit objects are the old
   ones.
4. The 426-program route run: every row as before.
5. `route_paths.sh` on this disc: launcher READY `ee39da9a…`, `SDO.BIN`
   READY `1cbe6c1a…` with "exit rule family 19", "layout rule D19" and
   "allocator syMalloc 2.01".
6. `make test-native-direct-start`, `make test-shared-game-launch`, `make
   test-native-exit-rules`, `make test-games-native-cache`,
   `tests/test_games_native_witness.py`. New refusals for the rule: another
   load order, no store before it, the wrong register, two matches, another
   target, a mode other than 0.
7. K-UI's production admission on the packaged reader bytes, and
   `tools/stage_distribution.py --verify-gui`.
8. One independent read of commits 1 and 2.

### 9.8 Console run: one launch

First confirm the K-UI build on the first line of the Diagnostics page.

| | |
|---|---|
| Game | Speed Devils Online, US, `T17718N`, `SDO.BIN` CRC-32 `2520A748` |
| Settings | CD music On, Background loading New, Virtual VMU Off, RAM patches Off |
| Do | Go through the menus into a race. Play a few minutes. Leave with A+B+X+Y+Start |
| Look for | No opening films. Music in the menus or the race. Any picture that is noise |
| Bring back | `launch-timing.txt`, the launch report, `KUI/SURVEY/STREAM.TXT`, and a photo of any stop page |
| Controls | None. The change reaches only this disc, and the host checks cover the rest |

`STREAM.TXT` should name the program `SDO.BIN`, 1,523,980 bytes.

| What you see | What it means | Next |
|---|---|---|
| Plays with music, clean pictures | It works | Accept. Send the European file if you want that disc |
| Plays with music, some pictures are noise | A picture had no room | Option E's memory row, a reader change |
| K-UI refuses, with a line about CD music | The row or the disc's file does not match | Read the launch report |
| The films play, then a crash | An older K-UI is running | Check the Diagnostics line |
| A restart or black screen, no films | The direct start fails | Diagnosis |
| Starts, the pad does nothing | The new rule bound the wrong buffers | Diagnosis |
| Falls back to the console's own menu by itself | The game's drive check or a disc error | Diagnosis |
| Plays, no music | The interrupt entries were not put back, or the track calls differ | Read `STREAM.TXT` |
| Stops later in a race | The pool ran out | [lease-starves-pool.md](lease-starves-pool.md) |
| Leaving the game does not return to K-UI | The exits | Diagnosis |

**Why these odds** [estimate]:

- Direct start has run on two discs [record]. Unreal Tournament (US) played
  twice. Looney Tunes (E) started, then froze on one very large memory
  request. This game makes no such request.
- The causes that stopped other games were looked for here (section 7).
- What stays open is the room for pictures, and the reader's repair of the
  interrupt table, which only Monaco has used.
- So: about 0.8 that it starts, and about 0.5 that a race runs with music and
  clean pictures. If the US disc plays, about 0.9 for the European one.

### 9.9 What it can share

- One K-UI build with any other fix that changes only K-UI. The studies of
  4 Wheel Thunder and Marionette Handler, both in progress, also add layout
  rules. The proof that all readers rebuild is then done once.
- Looney Tunes (E) uses the same three pieces: direct start, allocator 2.01
  and a new layout rule. Its launch with reader S is still open. If it plays,
  the odds here go up. This build does not wait for it.
- Rogue Spear shares at most the K-UI build. If its study holds, it starts
  itself again before each mission, and that needs reader work.

## 10. When to stop and ask

- A reader does not rebuild to its bytes.
- Any of the 426 rows changes, or the record differs from 9.3.
- The disc's `SDO.BIN` is not the reviewed one.
- A stop page or a crash on the console: diagnose before building more.

## 11. Not established

- Whether the crash of 9 December was a restart or a freeze.
- How the disc behaves with CD music Off.
- The European `SDO.BIN`.
- The biggest picture in the texture files, and which sound tables are
  loaded together.
- How often a race reads the disc while music plays.
- How deep the stack goes in play.
- The online modes.
- Every number in section 6 is arithmetic. None was measured on a console.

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
  stays possible later, for pictures.

## 13. Model and effort

| Step | Model and effort |
|---|---|
| Commits 1 to 3 and the host checks | Opus, high: accepted pieces reused |
| Independent read | Opus, high |
| Package, records | Opus, medium |
| The European row | Opus, medium |
| A stop on the console | Opus, high; medium if the page names the check |

Ultracode off. Nothing here needs max effort or Fable.
