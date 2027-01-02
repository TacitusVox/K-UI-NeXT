<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Which Windows CE programs ask for CD audio (25 Dec 2026)

**Static reading of the program files at hand, 25 Dec 2026.** A CD audio track on the
disc does not mean that the game plays it. The game plays it through the CD driver,
`wsegacd.dll`, with a request in `DeviceIoControl`. So each call of `DeviceIoControl`
in each program and library of a disc was listed with the request code it loads.

| Code | Request |
|---|---|
| `0x25020`, `0x24014`, `0x24018` | play |
| `0x24008`, `0x2400c`, `0x24010`, `0x24028` | stop, pause, resume, volume |
| `0x25038` | status |
| `0x25040` | stores one flag in the driver; no command to the drive |

## No play request

These discs have an audio track besides the warning track, but none of their program
files sends a play request. A CD music module has nothing to play there.

| Game | Audio tracks (seconds) | Requests found |
|---|---|---|
| Princess Maker Collection (JPN), all three programs | 1 (11.6) | `0x25040` only |
| Evangelion Type C and Type E (JPN) | 1 (10.8) | `0x25040` only |
| Yoshia no Oka de Nekoronde (JPN) | 1 (27.7) | `0x25040` only |
| Miss Moonlight (JPN) | 1 (33.1) | `0x25040` only |
| Marionette Company 2 (JPN) | 1 (421) | `0x25040` only |
| Urban Chaos (US) | 1 (222) | `0x25040` only |
| Tomb Raider Chronicles (US) | 4 | `0x25040` only |
| StarLancer, Who Wants to Beat Up a Millionaire, Maximum Pool (US) | 1 (8.0) | `0x25040` only |
| Atari Anniversary Edition, Hoyle Casino, Greatest Arcade Hits 1 (US) | 1 (8.0) | no `DeviceIoControl` at all |
| South Park: Chef's Luv Shack (US) | 1 (26.8) | no `DeviceIoControl` at all; its music is `.wav` files |

An 8.0-second track is only part of the disc layout.

**Limits.** Seven or more libraries of some US discs are not in the bundles, all of them
Windows CE's own. Another route to the driver than `DeviceIoControl` was not found, but
only the console shows it for certain. Nightmare Creatures II, Hidden & Dangerous and
Wild Metal (US) were not decided here, as their programs were not in the bundles.

**Added 1 Jan 2027:** their programs and those of 43 PAL and Japanese discs have been read
([record](../wince-pal-jpn-discs.md)). Nightmare Creatures II and Wild Metal send play
requests; Hidden & Dangerous sends none.

## Play requests found

Japan: Biohazard 2, Eisei Meijin III, Get!! Colonies, Hello Kitty Lovely Fruit Park,
Magical Block and Waku Waku Cookies, Hundred Swords (both), Kitahei Gold, Net de Para,
Puzzle Bobble 4, Sega Rally 2, Space Griffon VF-9, Spirit of Speed 1937, Super
Producers, Super Runabout (three discs), Undercover, Virtua Cop 2, Yukigatari.

US: 4x4 Evolution, Armada, Bang! Gunship Elite, Bust-A-Move 4, Caesars Palace 2000,
Championship Surfer, Ducati World, Greatest Arcade Hits 2, KISS Psycho Circus, NFL
Quarterback Club 2000 and 2001, Q*bert, Railroad Tycoon II, Rainbow Six, Resident Evil
2, Sega Rally 2, Sno-Cross, Spirit of Speed 1937, Super Runabout, The Next Tetris, Worms
Armageddon, Worms World Party.
