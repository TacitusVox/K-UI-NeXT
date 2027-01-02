# European Windows CE games on a US console (KUI_CE_TV60)

2 January 2027. Built and checked on a PC and in an emulator. **No console test. Parked until
3.0 is out.** `KUI_CE_TV60` is off in every ordinary reader.

## The fault

Every European Windows CE program at hand (37 startups) was run on an emulated US console with
a TV cable, and again on a European one. Six games stop on the US console:

| Game | Product | Why it stops |
|---|---|---|
| KISS Psycho Circus | T40506D 50 V1.100 | Asks DirectDraw for 50 Hz only |
| Super Runabout | T7014D 50 V1.002 | The same |
| The Next Tetris | T17717D 50 V1.003 | The same, in two places |
| Railroad Tycoon II | T40505D 50 V1.002 | The same |
| Championship Surfer | T41402D 50 V1.002, T41402D V1.000 | On a US console it opens `SURF_DCN.RKV`. The European disc only has `SURF_DCP.RKV` |
| Urban Chaos | T36810D 50 V1.001 | Marked `EUROPE_ONLY`: it returns to the console's menu unless the console's country is Europe |

The first four stay on the Sega and Windows CE logo, and so does Championship Surfer. Urban
Chaos restarts the console. KISS and Super Runabout did not start on the owner's console either
([runs](#the-other-european-windows-ce-games)).

## The change

Rows in `include/kui/armada_ce_program_change.h`, found by the program's code, one or two
halfwords each. The card is never written.

| Game | File address | Change |
|---|---|---|
| Super Runabout | 3E006, 3E008 | rate 25 and flags 0x4000 become 0 and 0, the console's own picture |
| KISS | 759E2, 759EA | the same |
| The Next Tetris | 5A738 and 5A73A, 5B894 and 5B896 | the same, twice |
| Railroad Tycoon II | 47642, 47646 | the same |
| Championship Surfer V1.002 / V1.000 | 4687E, 4689C / 462C6, 462E4 | always opens the disc's own data |
| Urban Chaos | C3526 | the `EUROPE_ONLY` check always passes |

Championship Surfer's other questions for the country stay, among them the one that gives 59.94
pictures a second on a US console. Urban Chaos already asks for 60 Hz on an NTSC console.

## Checks

- **Emulator, whole disc:** KISS only. Changed, it reaches its 50/60 question on a US TV, VGA
  and a European TV. After the answer A it went through title, menu and loading into the first
  level, with the same pictures at the same times as the US disc. Choose A on VGA: by reading,
  B asks for a mode VGA does not have.
- **Emulator, own programs only** (all other files zeros): the other five. Changed, each gets on
  a US console to where the unchanged one gets on a European console. Super Runabout, Railroad
  Tycoon II, Championship Surfer and Urban Chaos also did on VGA and on a European console.
  This shows that they start, not that they play.
  The Next Tetris is black in all runs. Its refusal message is in memory only when unchanged,
  and its second place was not reached.
- **Host:** the stage's search and the controller's change over the real file lists and programs
  give, for every disc, exactly the program tried in the emulator. Each row occurs once in
  2,400 program files. `make test-wince-program-change` passes.
- **Switch off:** the Resident Evil 2 reader built from this commit under its own build name is
  byte for byte the accepted one (`0bca1c08e17a`).

## Not known

- Speed, music, movies and picture height of all six at 60 Hz. The Next Tetris steps by a
  millisecond timer (read), so its movie value 50 was left alone.
- The time the search adds at launch.
- Whether a European saved game or memory card behaves the same.

## Which file starts the game

| Game | Reader | State |
|---|---|---|
| Super Runabout | `ce-cdda-c162b4f15c5e.kui` | test build made |
| The Next Tetris | `ce-cdda-395a1a009ac8.kui` | test build made |
| Railroad Tycoon II | `ce-cdda-0974f36c0dfe.kui`, shared with the US disc | test build made |
| Championship Surfer | `ce-cdda-28ed98cbb3b9.kui`, shared with the US disc | test build made |
| KISS | needs CD music Off (`ce-boot.kui`): with CD music On the US disc lacks memory | not possible yet |
| Urban Chaos | no CD music reader for its kernel, so `ce-boot.kui` | not possible yet |

`ce-boot.kui` cannot change programs yet. Adding that is a step of its own, because every
Windows CE game with CD music Off uses the file.

The test builds are from commit 76c28b4c, made with
[these scripts](evidence/wince-pal-60hz/README.md). They need CD music On. Before any console
test, rebuild them on the 3.0 commit.

## The other European Windows CE games

- **No change needed, and seen running on the owner's US console:** Sega Rally 2 (V1.001, "works"),
  Nightmare Creatures II ("starts and plays"), Sno-Cross, Taxi 2, Giant Killers, and Spirit of Speed
  1937 (one clean run).
- **No change needed, seen in the emulator or read:** Resident Evil 2, the Tomb Raider discs,
  StarLancer, South Park, Quarterback Club 2000, Ducati World, both Worms games, Caesars Palace,
  Hidden & Dangerous.
- **No difference between the two consoles, but the run does not prove it:** Bust-A-Move 4,
  Jimmy White, Midway, Rainbow Six, Wild Metal. Without their data they show the same black screen
  or logo on both.

The console runs are recorded for [Sega Rally 2 and Super
Runabout](evidence/wince-everyday-set/console-2027-01-01/README.md), [Nightmare Creatures II and
KISS](evidence/wince-slow-window-2/README.md), [Sno-Cross, Taxi 2 and Giant
Killers](wince-pickup-2026-12-31.md) and [Spirit of
Speed](evidence/wince-cd-music-report-save/console-2026-12-28-slots-96-99.txt) (product T-8117D-50).

## Regular games

All regular European startups were read and run since then: see the
[study](pal-60hz-automatic-study.md) and the [full list](pal-60hz-library.md). Rogue Spear's
60 Hz reader is [built and parked](evidence/cdda-rogue-spear-build/README.md).

## Files that would help

Whole discs of The Next Tetris, Super Runabout, Railroad Tycoon II, Championship Surfer and Urban
Chaos (Europe), to play them in the emulator past the start.
