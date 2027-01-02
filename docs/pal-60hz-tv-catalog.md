# PAL games at 60 Hz on a TV cable: the TV catalog (spec)

6 December 2026 (CST). Spec; built at the owner's word the same day
("Build it I guess, we shall see"): see "As built" at the end. It follows the study [pal-50hz-on-tv.md](pal-50hz-on-tv.md).
Tags: [program] the game's machine code, read statically; [code] this
repository; [console] the owner's reports; [inference].

**2 January 2027:** rows for the whole European library are written and wait for 3.0
([study](pal-60hz-automatic-study.md), [full list](pal-60hz-library.md)).

## The owner's decisions

- 6 December: "write the spec. I want to finally get off this part of the
  project so I can start expanding compatibility."
- Same day, the owner relayed ChatGPT's suggestion and called it "a good
  point": "Giga Wing would use its built-in choice. Monaco would use the
  documented correction for the matching European On-Line release when a
  regular TV cable is connected. VGA would continue using the game's own
  60 Hz path." It also outlined three layers: start every PAL game in
  60 Hz; select a game's own 60 Hz option where K-UI recognizes it; apply
  a known fix where a game overrides the launch mode. Then "use the
  existing patch catalog approach for exceptions", applied once at boot
  with no per-frame work.

So this spec is a per-game catalog, applied automatically, beside the
existing VGA catalog ([automatic-vga.md](automatic-vga.md)). It replaces
the earlier idea of a menu setting. There is no menu entry, no K-UI (GUI)
change and no change to the launch manifest. AGENTS.md already authorizes
game compatibility work in the readers' start-up stage, so this needs no
new scope. An Off switch in the menu would need the owner's word.

## What it does

When all three of these hold:
- the cable is a TV cable: code 2 (RGB) or 3 (composite, S-video, RF).
  It is read from the same pins the VGA check reads, and only when those
  pins are set as inputs (`src/loader/game_vga_cable.h`);
- the console is an NTSC console, with factory region Japan or US (below);
- the loaded game matches an entry exactly: IP.BIN product, version and
  area, executable size, CRC-32, and the expected bytes at every edit.

The start-up stage then writes that entry's edits into the game's program
in RAM before the game starts, at the VGA catalog's place. Every expected
value is checked before anything is written; otherwise nothing is written.
Nothing stays running and no file changes.

In every other case nothing changes:
- With a VGA cable, the games already use their own 60 Hz path.
- On a European console, or one whose region cannot be read, the game keeps
  its own 50 Hz.
- An unknown cable or a game without an entry is left alone.

**The console's region.** KOS reads it as the first five characters of the
flash's factory partition: "00000" Japan, "00110" US, "00211" Europe
(`.deps/kos/kernel/arch/dreamcast/hardware/flashrom.c:237-253`).
- KOS finds that partition through the BIOS. The stage has no KOS, so it
  reads the partition's fixed address, A021A000 [inference: the standard
  flash layout].
- Only "00000" and "00110" count as NTSC. A wrong address can therefore
  only leave a game unchanged.
- The line below shows the five characters read, so the console test
  checks the address.

The owner's console is NTSC ([hardware-evidence.md](hardware-evidence.md),
line 921: "NTSC console … VA1, RF video").

## Entry 1: Giga Wing (the game's own 60 Hz choice)

Giga Wing, PAL. IP product `T7008D  50`, version V1.000, area E.
`1ST_READ.BIN` is 1,551,232 bytes, CRC-32 `f9217d1d`, SHA-256
`c100cf78ffbad77407fd1a29f0d002f0c9827f2d5fc7828dcc203c651b04c240`.

| File offset | Address | Expected | New | Instruction |
|---|---|---|---|---|
| `0x01D400` | 8C02D400 | `E43A` | `E438` | `mov #58,r4` → `mov #56,r4` |
| `0x01D402` | 8C02D402 | `E33A` | `E338` | `mov #58,r3` → `mov #56,r3` |

Why [program]:
- On a TV cable, start-up (8C02D394) calls the game's display start-up
  (8C02DF0C) with mode `0x3A` and stores `0x3A` in the current-mode word
  8C29DA80. The edits make both `0x38`, the game's own 60 Hz mode. The
  owner picked that mode by guessing and saw a centred picture [console].
- At 8C02B5A4 the game asks its 50/60 Hz question (8C02D598) only when that
  word is `0x3A`. With `0x38` it skips the question and sets its 60 Hz flag
  8C0E2860 to 1, the path a VGA cable takes.
- While the game runs, the routine at 8C02D296 picks `0x38` on a TV cable
  because the flag is set. About 70 places read the flag, including the
  200 or 240 frame wait at 8C02DE76.

Expected: no 50/60 question, a centred picture from the first screen, and
normal speed.

## Entry 2: Monaco Grand Prix Online (a game that forces 50 Hz)

Monaco Grand Prix Racing Simulation 2 On-line, PAL. IP product
`T-45006D50`, version V1.002, area E. `1ST_READ.BIN` is 2,092,772 bytes,
CRC-32 `1679bbc1`, SHA-256
`daa1baecf40a2358b79934a050615ec5601ef0c708c68f196d3749cb020e63ad`.

How it forces 50 Hz [program]:
- Step 5 (8C0CED40) stores the region letter `'2'` at 8C308818, whatever
  the console's region.
- Step 5 also stores English (1) as the language at 8C30881C. That word
  is the language, not a TV setting; the study had this wrong.
- Three places then use the region letter for the picture:
  1. Step 5's timing (8C0CED7E): `'2'` gives mode 2 with step `0x51F`
     (50 Hz); anything else gives mode 1 with step `0x444` (60 Hz).
  2. Display start-up (8C10CE4C): `'1'` or `'0'` gives display mode `0x38`
     (the same code as Giga Wing's 60 Hz mode) and frame rate 60
     (8C3B1728). Anything else gives `0x7A` and 50.
  3. Intro (8C1061C0): `'1'` or `'0'` plays `intro_n.sfv`. Otherwise
     `intro_n.sfv` plays only in mode 0 (VGA), and `intro_p.sfv` in every
     other mode.

| File offset | Address | Expected | New | Instruction |
|---|---|---|---|---|
| `0x0BED7E` | 8C0CED7E | `8832` | `88FF` | `cmp/eq #50,r0` → `cmp/eq #-1,r0` (never true): mode 1, step `0x444` |
| `0x0FCE5A` | 8C10CE5A | `8B51` | `0009` | `bf 8C10CF00` → `nop`: display `0x38`, frame rate 60 |
| `0x0F61E6` | 8C1061E6 | `8B02` | `0009` | `bf 8C1061EE` → `nop`: always `intro_n.sfv` |

The region letter and the language stay as the game sets them. Its other
reads of the region letter (8C0A43E6, 8C0CEDE0, 8C0CEE32, 8C0CEF0E,
8C0D3238, 8C103992) pick text, title or online files, not the picture.
The VGA path plays `intro_n.sfv`, so the PAL disc carries it [inference].

**The published fix.** ChatGPT reported a published composite/S-video fix
by Derek Pascarella on Dreamcast-Talk. Per that report, forcing NTSC at
start-up "still left the picture too tall and cut off the bottom". The
author "also had to change the game's 320×240 display setting from PAL to
NTSC", and another player confirmed it over S-video.
- Not verified: dreamcast-talk.com does not resolve from this container,
  and two web searches did not find the patch.
- The third edit (the NTSC intro movie) is my candidate for that second
  change [inference]. The console test answers it.
- If the owner can attach the published patch, the build compares its
  edits with these three before building and reports any difference.

## Not in this spec

- **Layer 1, "start every PAL game in 60 Hz".**
  - Where a PAL game follows the console's own region or TV standard, the
    owner's NTSC console already gives it 60 Hz, so there is nothing to
    add. How many PAL games do that is not established.
  - Monaco overrides the region and Giga Wing reads only the cable, which
    is why each needs an entry.
  - K-UI cannot make a game keep a display mode set before it starts. In
    both games the SDK display library sets the cable output, timing and
    picture size itself at the game's own start-up (Monaco 8C193FB2, Giga
    Wing 8C11D1A2) [program].
  - On a European console, layer 1 would mean telling games the console is
    NTSC. Not requested, not designed.
  - The House of the Dead 2 BIOS example and the coverage estimates are
    ChatGPT's and were not checked.
- **The general route** (any PAL game with a VGA path, no entry): outline
  and open points in [pal-50hz-on-tv.md](pal-50hz-on-tv.md). Not to be
  built without the owner's word.
- **More entries**, for example Skies of Arcadia PAL, which ChatGPT says
  also needs timing corrections. Each is its own short study and console
  check, one at a time.

## The build (when the owner says so)

**Source**, in one source commit:
- A new table, `include/kui/game_tv60_catalog.inc`, using the VGA
  catalog's profile and edit structures and its rules: exact match, an
  expected-value check for every edit before any write, all or nothing
  (`include/kui/game_vga.h`).
- Identification goes beside the VGA catalog's (`native_vga_identify`,
  `src/loader/retail_stage.c:1777`). It runs the cable and region checks
  above and keeps the matched entry.
- Application goes in `kui_native_vga_handoff`
  (`src/loader/native_game_vga_stage.inc`, called from
  `src/loader/retail_stage.S:381`). That is after the exact executable
  restoration and before the cache publication. A VGA cable and a TV
  cable exclude each other, so the two catalogs never both apply.
- Build switch: `TOY_TV60 ?= 0` in `Makefile.vmu-native-toy-suite`, as
  `TOY_HOOK_PUTBACK` is done, entered in the configuration record. This
  build sets it for the CD music reader only.

**Lines**, shown at identification with the reader's other lines, only for
a game with an entry:
- applied: `PAL 60 HZ ON TV: <product>`;
- TV cable but the console is not NTSC: `PAL 60 HZ ON TV: NOT APPLIED -
  CONSOLE REGION <the five characters read>`.

**Base.** The CD music reader `a33a7ad36e7e` (the hook put-back reader the
owner keeps on the card), the same recipe plus `TOY_TV60=1`:
- The other readers keep their delivered bytes.
- After the console result, adding the catalog to every reader family is
  its own step, under
  [global-launch-policy.md](global-launch-policy.md).

**Checks**, these and no more:
1. Host test against the two original executables (the owner's uploads,
   never committed; hashes as above):
   - each file matches only its own entry;
   - after the edits, exactly the listed halfwords differ;
   - one wrong expected value leaves the file unchanged;
   - a VGA cable, an unknown cable, a European or unknown region, or a
     non-matching IP field also leaves it unchanged.
   - Mutations that drop the cable check, drop the region check or alter
     one expected value must fail the test.
2. `make test-game-vga`.
3. Linked check of the new reader:
   - the table is in the stage;
   - the TV edits are applied in the VGA handoff before the cache
     publication;
   - `tests/test_stage_hook_putback.py --build` still passes;
   - the stage's memory end stays below its limit.
4. The parent recipe rebuilt gives `a33a7ad36e7e`'s exact bytes.
5. One independent review of the diff.
6. Manual-copy ZIP with an America/Chicago CST stamp, containing:
   - `KUI/apps/games/retail-native-cdda.kui`;
   - `CONTROL/` with `a33a7ad36e7e`'s exact bytes;
   - `INVENTORY.json` and `SHA256SUMS.txt`.
   The README asks for the Diagnostics first line, a cold boot, and lists
   the discs by product number and version.

## The console test

It answers one question: do the two entries give a centred 60 Hz picture
at the right speed on the owner's console and TV cable, with nothing else
changed?

Cold boot, the same K-UI, CD music On, Background loading "On - New (X)".
1. **Giga Wing**, T7008D 50, V1.000. Film from the launch: the line, no
   50/60 question, the first screen, and the first stage. Note the speed
   and the music.
2. **Monaco**, T-45006D50, V1.002. Film from the launch: the line, the logo
   and intro movies, the menus, and the first race. Note whether the
   picture is centred and whole everywhere, and whether the speed is
   normal. If the picture is too tall or the bottom is cut off anywhere,
   name where (logo, intro, menu or race). That is the remaining PAL
   setting.
3. **Control:** Toy Commander PAL, MK-5102050, V1.021. No line, and it
   plays as before.

Send back first: the two videos, `KUI/SURVEY/STREAM.TXT`, and a photo of
the Diagnostics page's first line.

## Not established

- Any of this on a console.
- The contents of the published Monaco fix.
- The flash address of the console's region on the console (the line
  shows it).
- Coverage beyond these two games.

## As built (5 December 2026, 22:09 CST)

The owner's word: "It looks like Derek patched the whole game. The google
drive link is a 729mb zip. Build it I guess, we shall see." The published
patch is a whole disc image, so its bytes were not compared.

**Derek's description against Entry 2.** The owner later pasted the
author's own words: he forced the Kamui library to run `_kmInitNTSC` and
changed `_kmSetDisplayMode`'s `nDisplayMode` from `KM_DSPMODE_PALNI320x240`
to `KM_DSPMODE_NTSCNI320x240`, comparing with the NTSC-U release. In this
executable both come from one value [program]:
- The display start-up (8C10CE3A) calls the game's outer display start-up
  8C110020 with mode `0x38` on its `'1'`/`'0'` path and `0x7A` otherwise.
- 8C110020 passes that mode to the library's mode set (8C193FB2), its low
  two bits to 8C195B4C (NTSC 0, PAL 2) and the whole mode to 8C195BDC.
- The library's own later calls (8C194132, 8C1943C8) reuse its stored mode.
  8C110020 has one caller.
So the second edit gives both of Derek's changes with the game's own NTSC
value. His description does not mention the timing step or the intro
movie; whether his patch changes them is not known.

**Commits.**
- `933f238b9839`: the catalog, identify and apply, `TOY_TV60`, host test.
- `0347e99f`: the linked check, `tests/test_stage_tv60.py`.
- `b3fd7835b486`: the review's one finding fixed. The refused line was 51
  characters, one past the 50 that `retail_display_line` draws, so the
  fifth region character was lost. It now reads
  `PAL 60 HZ ON TV: NOT APPLIED - REGION <5>` (43 characters); a byte that
  is not a letter or digit shows as `.`. Both widths are asserted at
  compile time. The stage font draws `:` and `-`, so the lines show as
  written.

**Reader.** `b3fd7835b486`, 357,248 bytes, SHA-256
`35b1e0a319dd69f6ac52a34968b2dc6909d24caffefd1ff85b089f2114e268a1`, payload
357,184, CRC `6F3C8087`. Recipe: `a33a7ad36e7e`'s plus `TOY_TV60=1`
(`docs/evidence/pal-60hz-tv/package-INVENTORY.json`). Stage memory ends at
8CED3728 (`a33a7ad36e7e`: 8CED3448).

**Checks**, as listed above:
1. `tests/test_game_tv60.py`: synthetic, and against both originals
   (SHA-256 and CRC-32 as above). All four mutants fail: cable check
   dropped, region check dropped, and one expected value altered in each
   entry. Run on the header at `933f238b9839`; `b3fd7835b486` changes only
   the stage's line.
2. `make test-game-vga`: PASS. `tools/check_native_test_vga.py`: PASS.
3. `tests/test_stage_tv60.py --build`: PASS. `tests/test_stage_hook_putback.py
   --build`: PASS.
4. The parent recipe rebuilt at `b3fd7835b486` gives `a33a7ad36e7e`'s
   SHA-256 `68f1b706...`.
5. One independent review: one finding (the line width, fixed) and a nit
   ('?' draws blank, fixed with the same commit); no other defect.
6. `KUI-CD-Music-PAL60-TV-05DEC2026-2209-CST-b3fd783.zip`, 423,885 bytes,
   SHA-256 `b70ebab4da29fd6100e4b9761f420cca003f2ea155ff9f898c3c1dc3b63ca679`.
   `tools/check_gui_lines.py --installed-has f7ebaa8e --installed-has
   37157824`: PASS (installed K-UI `f178e0bc09d5`).

Not run: any console test.

## Console result, 5 December 2026 (first try)

The owner: "That didn't fix anything. Neither Monaco nor Giga wing." One
video (Monaco, 45 s) [console]:
- The reader's header reads `BUILD A33A7AD36E7E`: the hook put-back
  reader, not `b3fd7835b486`. Its put-back line shows `000002D5 8C007338
  8C007E8C 00000020`. No `PAL 60 HZ ON TV` line.
- So this run had no TV catalog, and it does not test the edits. The ZIP's
  `CONTROL/` file has the same name and is `a33a7ad36e7e` [inference: the
  likely file copied].
- Then the game's logos and title screen, as before.

Not established: either entry's effect on a console.

## Console result, 5 December 2026 (second try)

The owner, after copying the right file: "Looks to have worked. No
regressions - Toy Commander works too." The video (Monaco, 37 s) [console]:
- The reader's header reads `BUILD B3FD7835B486`; the put-back line shows
  `000002D5 8C007338 8C007E8C 00000020`, as before.
- The CRI, GameLoft, NexGen, Swing! and Ubi Soft logos, then the intro
  movie of the cars: each fills the screen, centred, with no black band
  at the top and nothing cut off at the bottom.
- Giga Wing and Toy Commander PAL: the owner's report only (no video).

Not established from the video: the speed, the menus and a race; the
`PAL 60 HZ ON TV` line is not legible in it.

## A third row: South Park Rally (Europe), 27 December 2026

`T-8112D-50` V1.001 refuses a US or Japanese console on a TV cable by a page of its own [console, the owner's photo]. The row
changes the answer of its cable check (`8C0AEBE0`, `E002` to `E001`), and only in the reader built with `TOY_RALLY_EUROPE=1`, its CD music
reader `d94198d6b3f1` ([record](evidence/cdda-deep-fighter-build/README.md#south-park-rally-europe)). Console, 27 December: the game starts on the owner's US console and plays.
