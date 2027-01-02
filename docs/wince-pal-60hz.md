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
Chaos restarts the console. The last three were not known before this run: the
[study](pal-60hz-automatic-study.md) had Championship Surfer and Urban Chaos as fine.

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

- **No change needed, seen in the emulator or read:** Resident Evil 2, the Tomb Raider discs,
  Giant Killers, StarLancer, Sno-Cross, Sega Rally 2, South Park, Quarterback Club 2000, Ducati
  World, both Worms games, Caesars Palace, Hidden & Dangerous, Nightmare Creatures II.
- **No difference between the two consoles, but the run does not prove it:** Bust-A-Move 4,
  Jimmy White, Midway, Rainbow Six, Spirit of Speed, Taxi 2, Wild Metal. Without their data they
  show the same black screen or logo on both.

## Regular games

- **Rogue Spear (Europe)**, T45002D-05 V1.001: 50 Hz is chosen at 8C212380 and 8C2123BE. The plan
  is two entries in the 60 Hz list (`include/kui/game_tv60_catalog.inc`) and the same two in the
  routine that carries changes over the restart before a mission
  (`evidence/cdda-rogue-spear-study`). Its `RELEASE.BIN` (3,215,524 bytes, CRC CDA7D79C) is
  no longer at hand, so nothing was built or checked.
- **TrickStyle (Europe)**, T-8101D-50: shows 50 Hz. Its program is not at hand.
- Of 243 regular European startups in the library list, about 12 programs were read.

## Files that would widen the list

1. `Programs-01.zip` from `tools/kui-collect-european.py`: Rogue Spear and TrickStyle come first.
   The following parts hold the other unread European startups.
2. Whole discs of The Next Tetris, Super Runabout, Railroad Tycoon II, Championship Surfer and
   Urban Chaos (Europe), to play them in the emulator past the start.
