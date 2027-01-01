<!-- SPDX-License-Identifier: GPL-3.0-only -->
# The Windows CE discs that were only CHDs: PAL and Japan (1 January 2027, CST)

**Result: all 43 discs are at hand and all 43 pass the PC launch check, so the regular loader needed no fix.** 27 of
them ask for CD music. An existing module fits 15, eleven need one of eight new kernel records, and for Wild Metal no
player exists. The eight records are in the repository; **no module was built and nothing here has run on a console.**
Three US discs that the earlier CD music reading had left open came in the same set and are decided too.

This completes [the boot audit](wince-boot-audit.md) for [the scope's 127 images](wince-universal-scope.md): 127 of 127.

Evidence: [per disc](evidence/wince-pal-jpn-discs-2027-01-01.json),
[new kernels](evidence/wince-cdda-pal-jpn-kernels-2027-01-01.json). The program files are private and not here.

## Coverage

Every one of the 43 images has its programs in the owner's upload, and each kernel's SHA-256 is the one the November
survey recorded. None is missing and none failed. Four more CHDs are regional copies of Tomb Raider: The Last Revelation
(Europe, Italy, Spain, Germany) with the same files as the French disc; they count once, as in the scope.

## Launch check

[`tests/test_wince_boot_audit.py`](../tests/test_wince_boot_audit.py), as for the first 84 discs, with three loaders:

| `ce-boot.kui` | Checks | Discs |
|---|---|---|
| `91b0540103f0`, the accepted everyday one | 3,929,325 | 46 of 46 |
| `3745ff510b53`, SCI3 | 3,884,981 | 46 of 46 |
| `27923cdf4ae7`, Quartz | 4,814,917 | 46 of 46 |

- **Bootstrap 2:** 43 discs have the standard one. Both WebTV discs and the Morita Reversi trial have the recorder that
  writes near the top of memory; none of the three asks for CD music, and the loader's stage is clear of it.
- **Refused command 26 (open tray):** no program sends it. The only copy outside the driver is a function of Nightmare
  Creatures II's program that nothing calls, in the PAL program as in the US one.
- **Map:** Nightmare Creatures II (PAL) uses 93 of 96 slots, so its data files may lie in at most 6 card fragments.

## The discs

"Slots" are of the regular loader's 96. "Audio" is the number of CD audio tracks after the warning track and the longest
one. "Asks" means that a program of the disc sends the driver a play request
([method](evidence/wince-cd-audio-requests-2026-12-25.md), now
[`tools/wince_cd_audio_requests.py`](../tools/wince_cd_audio_requests.py)).

| Disc | Region | Product | Kernel | Slots | Bootstrap 2 | Audio | CD music | Module |
|---|---|---|---|---|---|---|---|---|
| BUST-A-MOVE4 | E | T-8109D-50 V1.001 | `2a8d24738bb5` | 52 | standard | 22 (277 s) | **asks** | `ce-cdda-bam4.kui` |
| CAESARS PALACE 2000 | E | 12502D-50 V1.000 | `ae7b13b52064` | 40 | standard | 16 (131 s) | **asks** | `ce-cdda-ae7b13b52064.kui` |
| CHAMPIONSHIP SURFER | E | T41402D V1.000 | `28ed98cbb3b9` | 28 | standard | 10 (186 s) | **asks** | `ce-cdda-28ed98cbb3b9.kui` |
| CHAMPIONSHIP SURFER | E | T41402D 50 V1.002 | `28ed98cbb3b9` | 28 | standard | 10 (186 s) | **asks** | `ce-cdda-28ed98cbb3b9.kui` |
| DUCATI WORLD | E | T-8121D-50 V1.001 | `41b0fe340c3a` | 30 | standard | 11 (425 s) | **asks** | `ce-cdda-41b0fe340c3a.kui` |
| GIANT KILLERS | E | T45401D 50 V1.000 | `09e8ade5d180` | 10 | standard | 1 (78 s) | **asks** | new: `GIANT_KILLERS` |
| GIANT KILLERS | E | T45401D 50 V1.400 | `09e8ade5d180` | 10 | standard | 1 (78 s) | **asks** | new: `GIANT_KILLERS` |
| HIDDEN AND DANGEROUS | E | T40503D 50 V1.001 | `3b2dd28facb6` | 10 | standard | 1 (78 s) | no request | not needed |
| JIMMY WHITE'S 2 CUEBALL | E | T7001D  50 V1.100 | `ace74c2e478f` | 6 | standard | - | no request | not needed |
| KISS PSYCHO CIRCUS THE NIGHTMARE CHILD | E | T40506D 50 V1.100 | `f75dcac5de8c` | 66 | standard | 29 (280 s) | **asks** | `ce-cdda-f75dcac5de8c.kui` |
| MIDWAY'S GREATEST ARCADE HITS VOLUME 1 | E | T-9710D-50 V1.000 | `f5f75d8019a8` | 10 | standard | 1 (6 s) | no request | not needed |
| NIGHTMARE CREATURES II | E | T-9502D-50 V1.004 | `1955aeed9d30` | 93 | standard | 86 (32 s) | **asks** | `ce-cdda-1955aeed9d30.kui` |
| QUARTERBACK CLUB 2000 | E | T8102D  50 V1.001 | `546805e04544` | 10 | standard | 1 (75 s) | **asks** | new: `QUARTERBACK_CLUB_2000_PAL` |
| RAILROAD TYCOON II DREAMCAST EDITION | E | T40505D 50 V1.002 | `0974f36c0dfe` | 26 | standard | 9 (254 s) | **asks** | `ce-cdda-0974f36c0dfe.kui` |
| RESIDENT EVIL 2 (disc 1 of 2) | E | T7004D  50 V1.000 | `65807058c3fb` | 12 | standard | 2 (64 s) | **asks** | `ce-cdda-65807058c3fb.kui` |
| RESIDENT EVIL 2 (disc 2 of 2) | E | T7004D  50 V1.000 | `65807058c3fb` | 12 | standard | 2 (64 s) | **asks** | `ce-cdda-65807058c3fb.kui` |
| SEGA RALLY 2 | E | MK-5101950 V1.000 | `bbea2717ffdb` | 42 | standard | 17 (264 s) | **asks** | new: `SEGA_RALLY_2_PAL` |
| SEGA RALLY 2 | E | MK-5101950 V1.001 | `085f114ce0c7` | 42 | standard | 17 (264 s) | **asks** | new: `SEGA_RALLY_2_PAL_B` |
| SNO-CROSS | E | T17722D 50 V1.000 | `93db3411b4c0` | 34 | standard | 13 (317 s) | **asks** | `ce-cdda-93db3411b4c0.kui` |
| SOUTH PARK CHEFS LUV SHACK | E | T-8105D-50 V1.000 | `32fafb9749bc` | 10 | standard | 1 (25 s) | no request | not needed |
| SPIRIT OF SPEED 1937 | E | T-8117D-50 V1.002 | `c625a8811ab2` | 16 | standard | 4 (260 s) | **asks** | `ce-cdda-c625a8811ab2.kui` |
| STARLANCER | E | T17723D 05 V1.003 | `3c7b808ed105` | 10 | standard | 1 (78 s) | no request | not needed |
| SUPER RUNABOUT | E | T7014D  50 V1.002 | `c162b4f15c5e` | 46 | standard | 19 (431 s) | **asks** | new: `SUPER_RUNABOUT_PAL` |
| TAXI2 | E | TAXI2 V1.000 | `1b480b32bcb3` | 24 | standard | 8 (251 s) | **asks** | `ce-cdda-1b480b32bcb3.kui` |
| THE NEXT TETRIS | E | T17717D 50 V1.003 | `395a1a009ac8` | 28 | standard | 10 (334 s) | **asks** | new: `NEXT_TETRIS_PAL` |
| TOM CLANCYS RAINBOW SIX | E | T-45001D05 V1.002 | `1ba37ed87b44` | 70 | standard | 31 (149 s) | **asks** | new: `RAINBOW_SIX_PAL` |
| TOM CLANCYS RAINBOW SIX | E | T-45001D09 V1.002 | `1ba37ed87b44` | 70 | standard | 31 (149 s) | **asks** | new: `RAINBOW_SIX_PAL` |
| TOM CLANCYS RAINBOW SIX | E | T-45001D18 V1.001 | `1ba37ed87b44` | 70 | standard | 31 (149 s) | **asks** | new: `RAINBOW_SIX_PAL` |
| TOMB RAIDER CHRONICLES | E | T36815D05 V1.002 | `e4a5f96869ad` | 6 | standard | - | no request | not needed |
| TOMB RAIDER CHRONICLES | E | T36815D06 V1.000 | `e4a5f96869ad` | 6 | standard | - | no request | not needed |
| TOMB RAIDER CHRONICLES | E | T36815D09 V1.001 | `e4a5f96869ad` | 6 | standard | - | no request | not needed |
| TOMB RAIDER CHRONICLES | E | T36815D13 V1.000 | `e4a5f96869ad` | 6 | standard | - | no request | not needed |
| TOMB RAIDER CHRONICLES | E | T36815D18 V1.001 | `e4a5f96869ad` | 6 | standard | - | no request | not needed |
| TOMB RAIDER THE LAST REVELATION | E | T36804D05 V1.000 | `943857d144c1` | 6 | standard | - | no request | not needed |
| URBAN CHAOS | E | T36810D 50 V1.001 | `8dfa5867f03b` | 10 | standard | 1 (220 s) | no request | not needed |
| WILD METAL | E | T40501D-50 V1.003 | `4b01a13620c9` | 20 | standard | 6 (174 s) | **asks** | none fits |
| WORMS ARMAGEDDON | E | T40601D 50 V1.001 | `39b80e305947` | 16 | standard | 4 (1544 s) | **asks** | `ce-cdda-worms.kui` |
| WORMS WORLD PARTY | E | T7016D  50 V1.002 | `189719d8d376` | 36 | standard | 14 (334 s) | **asks** | `ce-cdda-wwp.kui` |
| HAPPY LESSON -FIRST LESSON- | J | T19504M V1.001 | `45fcc348ae71` | 6 | standard | - | no request | not needed |
| MORITA NO SAIKYO REVERSI TAIKENBAN | J | 6107132 V1.000 | `9609184fa107` | 6 | recorder | - | no request | not needed |
| SUPERRUNABOUT | J | 6107803 V1.002 | `0925fdaf26c9` | 46 | standard | 19 (431 s) | **asks** | new: `SUPER_RUNABOUT_TRIAL` |
| WEBTV CONNECTION KIT FOR DREAMCAST | J | 6107117 V1.004 | `938bbb0a448f` | 6 | recorder | - | no request | not needed |
| WEBTV CONNECTION KIT FOR DREAMCAST 128BIT SSL | J | 610-7390 V1.011 | `13b883e83255` | 6 | recorder | - | no request | not needed |
| HIDDEN AND DANGEROUS | U | T-40502-N V1.100 | `5a02ed6b8ad7` | 10 | standard | 1 (6 s) | no request | not needed |
| NIGHTMARE CREATURES II | U | T9504M V1.000 | `5908b5d30c5f` | 92 | standard | 85 (32 s) | **asks** | `ce-cdda-5908b5d30c5f.kui` |
| WILD METAL | U | T42101N 00 V1.003 | `4b01a13620c9` | 20 | standard | 6 (174 s) | **asks** | none fits |

Notes:

- A module is chosen by the kernel's SHA-256 and takes the track table from the disc, so a PAL disc with a US kernel uses
  the US module. Launch preparation with the real kernel passed for every module named above except Nightmare Creatures
  II's two, whose files were not at hand.
- **Not in the accepted set, but built before as tests:** Resident Evil 2, Spirit of Speed 1937, KISS (Europe), Nightmare
  Creatures II, Taxi 2 and Sno-Cross (Europe).
- Hidden & Dangerous, StarLancer and Tomb Raider Chronicles have modules from before their requests were read. There is no
  music for them to play. Urban Chaos has a 220-second track that its program never asks for.
- **Wild Metal** (PAL and US) asks for CD music but plays its sound through `SNDCORE.DLL`'s ports, without DirectSound or
  MANATEE. No output here fits ([finding](wince-cdda-armada-group-test.md#wild-metal-does-not-play-through-directsound)).

## What each new module needs

All eight have their record in the group's header, so a rebuild of the whole set picks them up by name. Common switches,
as for the last set: `KUI_CE_SCI3=1 KUI_CE_CDDA_RUNS=1 KUI_CE_CDDA_VRAM_DMA=1 KUI_CE_CDDA_VRAM_READ=1`, and
`KUI_CE_REPORT_SAVE=1` if that set saves reports.

| Output | Disc | Build | Extra | Tracks |
|---|---|---|---|---|
| `ce-cdda-09e8ade5d180.kui` | Giant Killers, V1.000 and V1.400 | `Makefile.wwp-stream KUI_WINCE_CDDA_WWP_KERNEL=GIANT_KILLERS` | sound build `GUNSHIP_ELITE` | 1 |
| `ce-cdda-395a1a009ac8.kui` | The Next Tetris | `Makefile.wwp-stream KUI_WINCE_CDDA_WWP_KERNEL=NEXT_TETRIS_PAL` | sound build `GUNSHIP_ELITE` | 10 |
| `ce-cdda-1ba37ed87b44.kui` | Rainbow Six, all three | `Makefile.wwp-stream KUI_WINCE_CDDA_WWP_KERNEL=RAINBOW_SIX_PAL` | RAM end `0x8c500000`; World Party's own sound build, not the US disc's | 31 |
| `ce-cdda-c162b4f15c5e.kui` | Super Runabout | `Makefile.bam4-stream KUI_WINCE_CDDA_BAM4_KERNEL=SUPER_RUNABOUT_PAL` | MANATEE output, by default for this name | 19 |
| `ce-cdda-0925fdaf26c9.kui` | Super Runabout, Japanese trial | `Makefile.bam4-stream KUI_WINCE_CDDA_BAM4_KERNEL=SUPER_RUNABOUT_TRIAL` | the same | 19 |
| `ce-cdda-bbea2717ffdb.kui` | Sega Rally 2 V1.000 | `Makefile.worms-stream KUI_WINCE_CDDA_WORMS_KERNEL=SEGA_RALLY_2_PAL` | **`KUI_CE_CDDA_SOUND_RESTART=1`** | 17 |
| `ce-cdda-085f114ce0c7.kui` | Sega Rally 2 V1.001 | `Makefile.worms-stream KUI_WINCE_CDDA_WORMS_KERNEL=SEGA_RALLY_2_PAL_B` | **`KUI_CE_CDDA_SOUND_RESTART=1`** | 17 |
| `ce-cdda-546805e04544.kui` | NFL Quarterback Club 2000 | `Makefile.worms-stream KUI_WINCE_CDDA_WORMS_KERNEL=QUARTERBACK_CLUB_2000_PAL` | sound build `QUARTERBACK_CLUB_2000`, chosen by the record | 1 |

What was found for each:

- **All eight:** every word of `nk.exe` is the group's or moved by the data block's shift; `coredll.dll` and `wsegacd.dll`
  are the group's apart from relocation. All fit 64 map slots; Rainbow Six by mapping the data tracks only (38), as the US
  disc does.
- **Rainbow Six** has as little memory as the US disc ([memory](wince-cdda-four-us-games-test.md#memory)). The US module
  has not run on a console, so this stays the one most at risk.
- **Super Runabout:** the same `MANATEE.DRV` as the US disc (`fecdab296c8b`), so the same free sound memory. The Japanese
  trial's kernel is Bust-A-Move 4's `nk.exe` unmoved and still holds `dsound.dll` and `sndcore.dll`. Its program does not
  import them and plays through MANATEE, so the tool now allows them for that one name (`UNUSED_SOUND_NAMES`).
- **Sega Rally 2:** the two versions differ in the kernel's body only. Their sound libraries are the US disc's files, so
  they need the same [sound restart](wince-sound-restart.md).
- **Quarterback Club 2000:** every derived value but the body CRC and SHA-256 is the US kernel's.

## Checks on the records

- `tools/wince_cdda_{wwp,bam4,worms}_kernels.py --check-header` agrees with the real kernels for Rainbow Six, both Super
  Runabouts and both Sega Rally 2s. For the other three the recorded values were compared with the derived ones directly,
  because the tools want a reference kernel that was not at hand:
  - Giant Killers and The Next Tetris: Bang! Gunship Elite's. Miss Moonlight's, which carries the same sound build, was
    used.
  - Quarterback Club 2000: the US disc's. `tools/wince_sound_build_compare.py` gives the US kernel's
    [recorded table](evidence/wince-cdda-worms-sound-build-2026-12-24.md) exactly: 26 functions, one different.
- `make test-wince-cdda-wwp-group test-wince-cdda-bam4-group test-wince-cdda-worms-group`: 40, 14 and 12 kernels pass.

Before the rebuild: with the two missing kernels, run `--check-header` once for those three. `reader_inputs_sha256` in
`config/distribution.json` was already out of date on the branch this starts from, and these records change the inputs
again; whoever rebuilds refreshes it.

## Console test: which games to convert to GDI

Three conversions, after the joint rebuild. With a disc already at hand they cover each kind of new module once:

| Game | Covers |
|---|---|
| Sega Rally 2 (Europe), V1.001 | the older Windows CE system and the sound restart, on both PAL versions |
| Super Runabout (Europe) | music through MANATEE |
| Rainbow Six (Europe), any one of the three | the least memory; a mix of memory and sound library that no US disc has |
| Giant Killers, whose GDI has already run with CD music Off | the `GUNSHIP_ELITE` sound library, so The Next Tetris too |

Not needed: Quarterback Club 2000, whose US disc tests the same values, and the games whose existing module is the US
disc's. With CD music Off nothing here needs a new kind of test.

## What this does not show

Picture, sound, saves, speed and 50 Hz behaviour on a console. Reading programs finds `DeviceIoControl` requests only; a
game that reached the drive another way would not be seen, and no sign of one was found.
