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
