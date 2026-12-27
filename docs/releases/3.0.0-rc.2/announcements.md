<!-- SPDX-License-Identifier: GPL-3.0-only -->
# K-UI 3.0 RC2: forum post draft

For use once RC2 is public; its links do not work before that.

## Dreamcast-Talk: title

K-UI 3.0 RC2: CD audio now plays when loading from SD

## Dreamcast-Talk: body

```bbcode
Hi all. K-UI 3.0 RC2 is out, and it does the thing I've wanted most since I started: [b]games loaded from SD can now play their CD music.[/b]

For anyone new, K-UI is my Dreamcast menu, game loader and disc ripper, built on KallistiOS. You keep your GD-ROM drive, put a microSD on the SCI port, and start it from a boot CD.

[b]CD music[/b]
[list]
[*]On by default for 168 regular discs (118 titles, counting regions and versions separately) and 9 Windows CE discs.
[*]Includes Mortal Kombat Gold, Guilty Gear X, Virtual-On, Roadsters, Speed Devils, Tokyo Xtreme Racer, V-Rally 2, South Park Rally and 4x4 Evolution.
[*]Regular games need a GDI image on a microSD in the SCI slot.
[*]I ran nearly all of these on my own console. 17 of the 168 are other versions of games I tested, so tell me if one misbehaves.
[/list]
[b]Also new since RC1[/b]
[list]
[*]Much less waiting in the game library.
[*]One scan gets art and game info, and it carries on past a game that fails.
[*]Press X on Home to continue your last game.
[*]A card space page that shows what is filling your card.
[/list]
[b]Read this if you used virtual VMUs in RC1[/b]
The virtual VMU isn't finished, so RC2 only allows it in the 21 US games I've tested. Every other game uses your real VMU. Nothing is deleted, but a game off that list won't see its virtual card, so stay on RC1 until you're done with that save.

[b]Known issues[/b]
[list]
[*]Speed Devils Online has input lag.
[*]Hydro Thunder flashes while loading.
[*]Ducati World only has music in its first race.
[*]Some discs with only one to three CD tracks haven't been looked at yet.
[/list]
This is a release candidate, so back up your KUI folder first. You don't need to burn a new boot disc.

[url=https://github.com/TacitusVox/K-UI-NeXT/releases/tag/v3.0.0-rc.2]Download and release notes[/url]
[url=https://github.com/TacitusVox/K-UI-NeXT/blob/main/docs/releases/3.0.0-rc.2/cd-music-discs.md]Full list of discs with CD music[/url]

If something doesn't work, please post the game, its region, your image format, and the build number from the first line of Diagnostics. I'd especially like to hear about versions I don't own.
```
