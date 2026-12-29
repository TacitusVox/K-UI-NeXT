# K-UI 3.0 RC2

<p align="center"><img src="https://raw.githubusercontent.com/TacitusVox/K-UI-NeXT/55b2e2031bf8a3c5422157d81138bad9e6410c7c/docs/releases/3.0.0-rc.2/images/kui-3.0-rc2-banner.png" width="800" alt="K-UI 3.0 Muramasa, Release Candidate 2: CD music now plays from your SD card. A samurai looks over a moonlit city."></p>

RC2 brings CD music to games loaded from the SD card. RC1 could play it in a handful of titles. In RC2 it is on from the first launch for **168 regular discs and 9 Windows CE discs**. The menus are also quicker, and the library scan no longer stops at the first problem.

[Installation guide](https://github.com/TacitusVox/K-UI-NeXT/blob/main/docs/release-v3.0.0.md) · [Discs with CD music](https://github.com/TacitusVox/K-UI-NeXT/blob/main/docs/releases/3.0.0-rc.2/cd-music-discs.md) · [RC1 notes](https://github.com/TacitusVox/K-UI-NeXT/blob/main/docs/releases/3.0.0-rc.1/notes.md)

## Before you update: virtual VMU saves

**The virtual VMU now works only in the 21 US games it was tested with.** Every other regular game uses your real VMU, whatever the "Use virtual VMU" setting says. If you saved another game to a virtual card in RC1, RC2 deletes nothing, but the game will not see that card. **Keep RC1 for that game until you have finished with the save.**

The 21 are Code: Veronica, Crazy Taxi 2, Dead or Alive 2, Elemental Gimmick Gear, Evolution, Evolution 2, Grandia II, The House of the Dead 2, Jet Grind Radio, Phantasy Star Online, Power Stone 2, Rayman 2, Record of Lodoss War, Sega Smash Pack, Silver, Skies of Arcadia, Sonic Adventure, Sonic Adventure 2, Sword of the Berserk, Time Stalkers and Toy Commander. Armada, a Windows CE game, keeps its own virtual VMU.

## CD music

<p align="center"><img src="https://raw.githubusercontent.com/TacitusVox/K-UI-NeXT/55b2e2031bf8a3c5422157d81138bad9e6410c7c/docs/releases/3.0.0-rc.2/images/kui-3.0-rc2-cd-music.png" width="800" alt="Game options with Background loading and CD music On. 168 regular discs and 9 Windows CE discs play CD music by default."></p>

- **Regular games need** a GDI image on an SD card in the SCI slot. Other image formats start without CD music.
- **It is On by default** for the listed discs. A game whose options you already saved keeps them; choose **Options → Advanced → Restore defaults** to turn the music on.
- **Not every disc on the list was run.** Seventeen regular discs are other regions or versions of a game that was heard, and five never ask for a CD track.
- **New since RC1** among many others: Mortal Kombat Gold, Guilty Gear X, Virtual-On, Roadsters, Speed Devils, V-Rally 2, Tokyo Xtreme Racer, Incoming and South Park Rally.

## Menus

| Home: X continues your last game | Card space: what takes the most room |
| --- | --- |
| <img src="https://raw.githubusercontent.com/TacitusVox/K-UI-NeXT/55b2e2031bf8a3c5422157d81138bad9e6410c7c/docs/releases/3.0.0-rc.2/images/screen-home.png" width="400" alt="Home screen with Games selected and X Continue in the controls"> | <img src="https://raw.githubusercontent.com/TacitusVox/K-UI-NeXT/55b2e2031bf8a3c5422157d81138bad9e6410c7c/docs/releases/3.0.0-rc.2/images/screen-card-space.png" width="400" alt="Card space page listing the largest folders and files in Games"> |

The menu pictures were drawn on a PC by K-UI's own drawing code, with sample games and sizes.

- **One scan for art and information.** It goes on past a game or download that fails, can leave out games already finished, and works without a connection.
- **Faster Games library.** Page turns, held directions, the first scan and pressing A on a game all wait less on the card.
- **X on Home continues your last game.** X on a game's launch page opens its manual.
- **Card space** lists what takes the most room and can delete the items you mark. A game can be deleted from Library options.
- **File Manager** shows free space and copy progress, and asks a second time before it deletes, moves or renames saves.
- **Menu music** has six more songs, starts at a random one and can play through a folder.

## Known limits

- Speed Devils Online has noticeable input lag. The cause is not known.
- Hydro Thunder flashes while it loads, and Speed Devils loads slowly.
- Ducati World plays CD music in its first race only.
- In Deep Fighter, music was heard only in the audio menu so far.
- TrickStyle and Rogue Spear (Europe) show a 50 Hz picture that some televisions do not display well.
- 74 other discs have one to three long CD tracks and were not studied for CD music.

## Installing RC2

**With a current K-UI updater**, copy the full KUP into `KUI/updates/test/`. Open **Settings → Updates**, install it and choose **Restart K-UI**.

**For cold boot**, merge the SD ZIP's `KUI/` folder into the card root and replace the supplied files, then start from your K-UI disc. Your current disc can start RC2; there is no need to burn another. The KUP updates the bank used by **Restart K-UI**. The ZIP also updates the files your disc reads at power-on.

Open **Diagnostics** and check for **K-UI 3.0 RC2** and the build in the ZIP's `build.json`. Games, saves and preferences stay on the card.
