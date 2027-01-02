<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Boot audit: every Windows CE disc at hand through the regular loader (24 December 2026, CST)

**Result: 84 of 84 discs pass the launch with both modules, as far as a PC can show.** They are every GDI image of
[the scope's 127](wince-universal-scope.md) (48 Japanese discs, 36 US) and carry 75 of its 94 kernels. No game program
sends a disc request that this loader refuses. The audit proves the way to Windows CE's first instruction, not that a
game runs: Greatest Arcade Hits 2 passed here too, and on the console it stopped at its first picture until its cause was
found there ([record](wince-vram-stream.md)); that fix is in both modules and has not run on a console yet.

Modules: the delivered `ce-boot.kui` `4273cae13c8c` and the SCI3 module `166d782cb06c`
([record](wince-loader-sci3.md)). Both gave the same results. CD music is Off in all of it.

## What runs for each disc

[`tests/test_wince_boot_audit.py`](../tests/test_wince_boot_audit.py) takes the disc's real IP.BIN, boot file and
track table, with one card fragment for each track file:

1. K-UI's own launch preparation reads the disc from a model card and fills the real module.
2. The stage's admission code, cut from `src/loader/retail_stage.c` at build time, reads the disc through that map to
   the console's addresses: load plan, entry, the kernel's interrupt table, 96-slot map.
3. The disc's own bootstrap 2 runs in an SH-4 interpreter up to the entry at `0x8c010000`, with blank and with used
   flash.
4. The relay's conditions are checked on what it left: the kernel is byte for byte the disc's, the reader and the
   stage are untouched, and the bootstrap has the form the relay expects.

7,178,436 checks for the delivered module and 7,091,748 for the SCI3 module. Without arguments the test runs a
generated disc, which passes, and ten faults, which it refuses.

- **Bootstrap 2.** 68 discs carry the standard one: it writes only `0x8c00fc00` to `0x8c010000`. 16 Japanese discs
  carry the one that keeps a play history. It also writes `0x8cfbfd40` to `0x8cfc003c`, `0x8cfd0000` to `0x8cfe0000`
  and `0x8cff0000` to `0x8cff6360`. The stage ends at `0x8ce2e2e4`, so nothing of ours is there.
- **Map.** K-UI maps every track's file, or only the data tracks' files when all do not fit in 96 slots. Only
  Nightmare Creatures II needs the second form.

## Requests this loader refuses

The loader refuses one command of the CD driver: 26, open tray. It then stops with `REQ REFUSED`.

- `wsegacd.dll` in all 75 kernels has the same 17 commands, 11 BIOS functions and 22 control codes. Three control
  codes lead to command 26.
- 3,670 programs on the 84 discs and every program inside the kernels were searched for those three codes. They are in
  the driver, in `CEMON.EXE` (a debugging monitor left on five discs) and in one function of Nightmare Creatures II's
  program, which no call, branch or table there points to. The same number in Greatest Arcade Hits 1's `MIDWAY_1.EXE`
  is an offset in a table.
- No program holds an address of the disc drive's registers. No game program holds the BIOS disc entry.
- **Reads into video memory.** The driver itself takes ends that are not on 32 bytes through main memory, so a length
  that the loader refuses needs an odd number of 2,352-byte sectors. A search of the programs cannot show the
  addresses a game uses. Known users are KISS Psycho Circus, Virtua Cop 2 and Greatest Arcade Hits 2; the loader takes
  the requests of all three. A read across the end of video memory is refused too, but no buffer there can cross it.

So no fix was needed.

## What this does not show

- Anything after Windows CE's first instruction: the game's picture, sound, saves and speed.
- The BIOS calls of bootstrap 2 as the console times them, and the real registers. The interpreter answers for them.
- The other 43 images (38 PAL, 5 Japanese; 19 more kernels), which are CHD files. They passed the same check on 1 January
  2027 ([record](wince-pal-jpn-discs.md)).
- A card with fragmented files. The slots column gives the room: 96 less the number shown.

## The discs

Titles as the disc headers spell them. "Console" is the regular loader with CD music Off, from the owner's reports
([session 1](wince-data-session-1.md), [slow window](wince-slow-window-test.md), [adaptive
window](wince-adaptive-window-test.md)); a dash means that it has not been tried this way.

| Disc | Region | Product | Kernel (SHA-256) | Slots of 96 | Bootstrap 2 | Both modules | Limit | Console |
|---|---|---|---|---|---|---|---|---|
| APRICOT | J | T37910M V1.006 | `e53a68ac6d84` | 6 | standard | pass | - | - |
| BIOHAZARD 2 VALUE PLUS (disc 1 of 3) | J | T1214M V1.005 | `27f83ff9c9cf` | 12 | standard | pass | no disc change during play | - |
| BIOHAZARD 2 VALUE PLUS (disc 2 of 3) | J | T1214M V1.005 | `27f83ff9c9cf` | 12 | standard | pass | no disc change during play | - |
| CHERRY BLOSSOM | J | T37912M V1.002 | `e53a68ac6d84` | 6 | standard | pass | - | - |
| DAISESSEN | J | T35403M V1.000 | `5fc403b72f8b` | 6 | recorder | pass | - | - |
| DENSHA DE GO 2 3K FOR DREAMCAST | J | T1102M V1.001 | `79f6df522e74` | 6 | standard | pass | - | - |
| EISEIMEIJIN3 GAME CREATOR YOSIMURA NOBUHIRO NO ZUNOU | J | T9503M V1.000 | `a77326593383` | 22 | standard | pass | - | - |
| EVANGELION TYPE C | J | T35102M V1.002 | `7e3b1ca3c85b` | 10 | standard | pass | - | - |
| EVANGELION TYPE E | J | T35101M V1.001 | `8a9eda461202` | 10 | standard | pass | - | - |
| FOR SYMPHONY | J | T37908M V0.800 | `e53a68ac6d84` | 6 | standard | pass | - | - |
| FRAGRANCE TAIL | J | T37905M V1.002 | `3b9b6ddab098` | 6 | standard | pass | - | - |
| GET COLONY | J | HDR-0071 V1.000 | `04f9b8cd872e` | 16 | recorder | pass | - | - |
| HAPPY LESSON | J | T19503M V1.002 | `9429c849f49a` | 6 | standard | pass | - | - |
| HELLO KITTY LOVELY FRUIT PARK | J | HDR-0055 V1.004 | `e10fc4a68442` | 14 | recorder | pass | - | - |
| HELLO KITTY MAGICAL BLOCK | J | HDR-0070 V1.001 | `8cbfba9fc5e4` | 10 | recorder | pass | - | - |
| HELLO KITTY WAKUWAKU COOKIES | J | HDR-0090 V1.002 | `76f0d197dc6b` | 20 | recorder | pass | - | - |
| HUNDRED SWORDS | J | HDR-0124 V1.005 | `b15c6fac7ad8` | 10 | recorder | pass | - | - |
| HUNDRED SWORDS KEY VERSION | J | HDR-0127 V1.000 | `7a97c174199d` | 10 | recorder | pass | - | - |
| KITAE WHITE ILLUMINATION | J | T14301M V2.002 | `e356b87f7fd4` | 6 | standard | pass | - | - |
| KITAHEI GOLD | J | T39801M V1.007 | `f567fb8938cc` | 30 | standard | pass | - | runs (19 Nov) |
| KITTY GP | J | 6107381 V1.000 | `6ded86339c6a` | 6 | recorder | pass | - | - |
| MARIONETTE COMPANY | J | T5202M V1.001 | `7c1da64242a7` | 6 | recorder | pass | - | - |
| MARIONETTE COMPANY 2 | J | T5203M V1.001 | `877c91cd3930` | 10 | standard | pass | - | - |
| MISS MOONLIGHT | J | T18702M V1.006 | `e4a4e5f9e588` | 10 | standard | pass | - | - |
| MORITA NO SAIKYO REVERSI | J | T39102M V1.003 | `9609184fa107` | 6 | recorder | pass | - | - |
| MORITA NO SAIKYO SHOUGI | J | T39101M V1.003 | `1d82f862fad0` | 6 | recorder | pass | - | - |
| NET DE PARA | J | T37903M V1.007 | `6f6a72907071` | 12 | standard | pass | - | - |
| NISHIKAZE | J | T44502M V1.003 | `a98f6514c38c` | 6 | standard | pass | - | - |
| PLUS PLUMB | J | T37901M V1.073 | `2e9fef1de8f5` | 6 | standard | pass | - | - |
| PRINCESS MAKER COLLECTION | J | T44801M V1.004 | `5699fcb655cc` | 10 | standard | pass | - | - |
| PUZZLE BOBBLE4 | J | T42301M V1.000 | `9d0ea356bd66` | 52 | standard | pass | - | - |
| RUNE JADE | J | T14304M V1.027 | `639f4c65d47d` | 6 | standard | pass | - | - |
| SEGA RALLY2 | J | HDR0010 V1.04 | `26fd1b380981` | 46 | recorder | pass | - | runs (19 Nov) |
| SEKAI FUSHIGI HAKKEN TROIA | J | T39701M V1.002 | `f86dfa18b1ab` | 6 | recorder | pass | - | - |
| SPACE GRIFFON VF-9 | J | T39601M V1.001 | `562da08daac5` | 10 | standard | pass | - | - |
| SPIRIT OF SPEED 1937 | J | T-8102M V1.000 | `c625a8811ab2` | 16 | standard | pass | - | - |
| SUPER PRODUCERS | J | T14303M V1.001 | `45ffe778a6d0` | 38 | recorder | pass | - | runs; its film lags at the end (19 to 21 Nov) |
| SUPER ROBOT WARS ALPHA | J | T20602M V1.016 | `633931183144` | 6 | recorder | pass | - | - |
| SUPER RUNABOUT | J | T22101M V1.003 | `c5424ab1c12c` | 46 | standard | pass | - | - |
| SUPER RUNABOUT | J | T22101M V2.001 | `c5424ab1c12c` | 46 | standard | pass | - | - |
| SUPER RUNABOUT SAN FRANCISCO EDITION | J | T22102M V1.000 | `b4bb0c6a5ca3` | 46 | standard | pass | - | - |
| SWEET SEASON | J | T37911M V1.000 | `e53a68ac6d84` | 6 | standard | pass | - | - |
| TOMB RAIDER IV | J | T1233M V1.000 | `943857d144c1` | 6 | standard | pass | - | - |
| UNDERCOVER A.D.2025 KEI | J | T39001M V1.005 | `de8965255018` | 8 | standard | pass | - | - |
| VIRTUACOP2 | J | HDR-0061 V1.011 | `6c09543a5680` | 78 | recorder | pass | - | stopped on 19 Nov; no problems since stream pieces (21 Nov) |
| WORLD NEVERLAND PLUS - OLERUD KINGDOM STORY - | J | T5301M V1.008 | `8adf95115b06` | 6 | standard | pass | - | - |
| YOSHIANOOKADE NEKORONDE | J | T18704M V1.001 | `dc2f24752b00` | 10 | standard | pass | - | - |
| YUKIGATARI | J | T37909M V1.004 | `984f72230b9a` | 18 | standard | pass | - | - |
| 4X4 EVOLUTION | U | T41903N V1.001 | `76e49e9f4cb7` | 22 | standard | pass | - | - |
| ARMADA | U | T40301N 00 V1.000 | `a7628c78090f` | 10 | standard | pass | - | runs, films and play (20, 21 Nov) |
| ATARI ANNIVERSARY EDITION | U | T15130N V1.001 | `3408e1ee7e3f` | 10 | standard | pass | - | - |
| BANG! GUNSHIP ELITE | U | T44102N V1.003 | `e6f4e1b3830e` | 18 | standard | pass | - | runs (19 Nov) |
| BUST A MOVE 4 | U | T-8117N V1.001 | `2a8d24738bb5` | 52 | standard | pass | - | runs (19 to 21 Nov) |
| CAESARS PALACE 2000 | U | T-12504N V1.011 | `25e68cedcd08` | 40 | standard | pass | - | - |
| CHAMPIONSHIP SURFER | U | T41403N V1.002 | `28ed98cbb3b9` | 28 | standard | pass | - | - |
| DUCATI WORLD | U | T-8113N V1.000 | `41b0fe340c3a` | 30 | standard | pass | - | - |
| GREATEST ARCADE HITS 1 | U | T-9713N V1.001 | `f5f75d8019a8` | 10 | standard | pass | - | - |
| GREATEST ARCADE HITS 2 | U | T-9714N V1.001 | `1e092410c41e` | 60 | standard | pass | - | **fails at its picture** (25 Dec, `4273cae13c8c`) |
| HIDDEN AND DANGEROUS | U | T-40502-N V1.100 | `5a02ed6b8ad7` | 10 | standard | pass | - | - |
| HOYLE CASINO | U | T11008N 00 V1.001 | `774e2e170096` | 10 | standard | pass | - | - |
| KISS PSYCHO CIRCUS THE NIGHTMARE CHILD | U | T41901N V1.000 | `0fe894cfd697` | 66 | standard | pass | - | stopped on 19 Nov; no problems since stream pieces (21 Nov) |
| NFL QUARTERBACK CLUB 2001 | U | T-8115N V1.001 | `70202952058f` | 10 | standard | pass | - | - |
| NIGHTMARE CREATURES II | U | T9504M V1.000 | `5908b5d30c5f` | 92 | standard | pass | data files in at most 7 card fragments | runs (19 Nov) |
| QBERT | U | T40403N V1.003 | `46d1ef5e8559` | 26 | standard | pass | - | - |
| QUARTERBACK CLUB 2000 | U | T-8101N V1.030 | `3bc1b35610c9` | 10 | standard | pass | - | runs (19 Nov) |
| RAILROAD TYCOON II DREAMCAST EDITION | U | T41902N V1.004 | `0974f36c0dfe` | 26 | standard | pass | - | runs (19 Nov) |
| RAINBOW SIX | U | T40401N V1.004 | `f9fc0db1cda9` | 70 | standard | pass | - | - |
| RESIDENT EVIL 2 (disc 1 of 2) | U | T1205N V1.001 | `65807058c3fb` | 12 | standard | pass | no disc change during play | runs; its film stutters (19 to 21 Nov; disc not noted) |
| RESIDENT EVIL 2 (disc 2 of 2) | U | T1205N V1.001 | `65807058c3fb` | 12 | standard | pass | no disc change during play | runs; its film stutters (19 to 21 Nov; disc not noted) |
| SEGA RALLY 2 | U | MK-51019 V1.003 | `018e747e54e5` | 42 | standard | pass | - | runs (19 Nov; 25 Dec on `4273cae13c8c`) |
| SIERRA SPORTS MAXIMUM POOL | U | T11010N V1.004 | `750394f5acd1` | 10 | standard | pass | - | runs; menus lag (19 to 21 Nov) |
| SNO-CROSS | U | T40207N V1.000 | `b68a732a30ce` | 34 | standard | pass | - | runs; its film hangs at times (19 to 21 Nov) |
| SOUTH PARK CHEFS | U | T-8105N V1.000 | `32fafb9749bc` | 10 | standard | pass | - | - |
| SPIRIT OF SPEED 1937 | U | T-8118N V1.001 | `c625a8811ab2` | 16 | standard | pass | - | - |
| STARLANCER | U | T40209N V1.002 | `3c7b808ed105` | 10 | standard | pass | - | - |
| SUPER RUNABOUT | U | T12509N V1.005 | `b4bb0c6a5ca3` | 46 | standard | pass | - | runs (19 to 21 Nov) |
| THE NEXT TETRIS ONLINE EDITION | U | T40214N V1.100 | `4a6246a5f39b` | 28 | standard | pass | - | - |
| TOMB RAIDER CHRONICLES | U | T36812N V1.000 | `e4a5f96869ad` | 16 | standard | pass | - | - |
| TOMB RAIDER THE LAST REVELATION | U | T-36806N V1.001 | `943857d144c1` | 6 | standard | pass | - | - |
| URBAN CHAOS | U | T36810N V1.000 | `10a7d074a115` | 10 | standard | pass | - | runs; the car lurches (19, 20 Nov) |
| WHO WANTS TO BEAT UP A MILLIONAIRE | U | T11011N V1.004 | `24b52a5953d2` | 10 | standard | pass | - | - |
| WILD METAL | U | T42101N 00 V1.003 | `4b01a13620c9` | 20 | standard | pass | - | runs (19, 20 Nov) |
| WORMS ARMAGEDDON | U | T40601N V1.001 | `39b80e305947` | 16 | standard | pass | - | runs (21 Nov) |
| WORMS WORLD PARTY | U | T22904N V1.001 | `189719d8d376` | 36 | standard | pass | - | - |

## Run it again

```
tests/test_wince_boot_audit.py                                 # the generated disc and the faults
tests/test_wince_boot_audit.py --discs LIST ce-boot.kui ...    # private discs, one JSON line each
```

`LIST` names one text file for each disc; the script's header gives the form. Discs, kernels and their bytes stay out
of this repository.
