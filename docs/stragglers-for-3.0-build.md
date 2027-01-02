<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Stragglers for 3.0: the build

The owner chose both rounds of [the study](stragglers-for-3.0-study.md) on 1 January 2027. This is what was built. Results, files and the ZIPs:
[evidence](evidence/stragglers-for-3.0-build/README.md). **Checked on a PC, not run on a console yet.** Nothing here is On by default before its console run.

## Round 1

### Ready 2 Rumble Boxing (six discs)

| Commit | What |
| --- | --- |
| `a6cc11cc` | K-UI starts each program without its last 8,224 bytes, as 4 Wheel Thunder. They are zeros: two buffers of five routines that nothing calls. The game's own memory pool begins 32 bytes into them |
| `0275b03d`, `8a32bd83` | Reader `r2r`, build `8a32bd833a64`: the everyday reader with its three later fixes, and one halfword per disc that leaves the controller library's lock as in NFL Blitz 2000 |
| `31d5388d` | Two US pressings share number, version and area. K-UI now picks the row of the disc's own size, and the first of its names if no size fits. No other pair of rows shares its names |
| `28baa317`, `2a80f7d0` | The six rows, and the file in the problem report |

Which size stands where: K-UI picks the reader before it shortens the program, so its row has the **whole** size. The CRC-32 and the SHA-256 in that row,
and everything in the reader, are the **short** program's.

### Sydney 2000 (eight discs)

`b8610cc5`, in K-UI only, switch `GUI_EXIT_LEFTOVER`. The program holds a second start-up routine that nothing leads to. The check passes it by if there is exactly
one, whole, with no branch, pointer or address into it. It is asked last of all, after every other check has refused, so no other program's answer can change. Over 729
programs nine change: the eight discs, and Dragon's Blood (T12503D 50), which has no CD music. The discs take the everyday CD music reader. With CD music Off and Background
loading New, K-UI refuses them as before.

### Six discs behind a launcher

`ebfab740`, six numbers in `src/core/pack_route.c`: Rogue Spear (US), ESPN NBA 2Night (US), Striker Pro 2000 (US), UEFA Striker (Europe), Quake III Arena (Europe) and
Resident Evil 3 (French and Spanish). They take the [pack readers](pack-auto-route-spec.md), whatever the settings say. They have no CD music from K-UI, as before.
The first programs of Rogue Spear and NBA 2Night are not on hand.

## Round 2

NBA Hoopz (US and Europe) and Sega Worldwide Soccer 2000 (Europe V1.200, V1.300 and the Euro Edition) share one new reader, `hs`, build `4681e129be1d`. It is the
round B1 reader with these five programs' rows, and it runs no other program.

| Commit | What |
| --- | --- |
| `1df38fa5` | NBA Hoopz, switches `TOY_HOOPZ` and, in K-UI, `GUI_ARENA_STRAGGLERS`. The reader lives in the first 0x47000 bytes after the program, and the game's memory manager starts that much later. Layout rule D15 knows the controller call at 0x484A2 |
| `04f507a4` | The soccer games, switch `TOY_SOCCER`. The same place and the same change of the memory manager's start. Their controller buffers hang on a register, as UEFA Dream Soccer's: the new layout rule D21 finds them, by each program's own identity |
| `4681e129` | The recipe, whose commit is the reader's label |
| `98712b28` | K-UI's five rows. NBA Hoopz's two programs are larger than K-UI holds at once, so their launch records are stored, as Mortal Kombat Gold's |
| `e5a8ca2e` | The problem report's file list had outgrown its buffer; the K-UI build refused it. It now holds 59 files |

Each boot screen names the change: `MEMORY FIT:` and the disc's number. Whether either game can spare the memory during play is what the console run tells: a sound or a
picture that is missing late in a match would be the sign.

K-UI grows by 1,152 bytes in round 1 (to 4,150,188) and by 3,340 in round 2 (to 4,153,528).
