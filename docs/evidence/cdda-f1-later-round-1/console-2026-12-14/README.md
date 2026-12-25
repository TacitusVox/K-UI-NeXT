# F-1 later kinds round 1: console result, 14 December 2026

K-UI e3690f642191 with the CD music reader 005d600b1889 (every page and report names build 005d600b1889). Settings as the README: virtual VMU Off, Background loading New, CD music On.

- `STREAM.TXT`: the owner's report file as sent (SHA-256 `438e272c141f9749b0c11b3349978407dbb1cefd194e3c49d5bedce0be1aadf3`).
- `decoded.txt`: `python3 -I tools/toy_cdda_report.py STREAM.TXT`.

| Slot | Disc | BOOTCRC | Result |
|---|---|---|---|
| 0 | Vigilante 8: Second Offense (PAL, T13002D) | 8B124A00 | Stop page, no report saved (below) |
| 1 | Vigilante 8: Second Offense (US, T13002N) | 4553A3B1 | The same page, as the owner reports |
| 2 | Star Wars Demolition (PAL, T13010D-05) | ED2B99ED | Played with music: 72.2 s, 12 rings run dry (9.98 a minute) |
| 3 | Star Wars Demolition (US, T23003N) | 9252350F | Played with music: 93.5 s, 9 run dry (5.77 a minute) |
| 4 | C1 Sega Extreme Sports (E) | 67E1AA49 | The 0x100 page, no report saved (below) |
| 5 | C2 POD SpeedZone (US) | E41C2053 | Played: 43.9 s, 0 run dry |
| 6 | C1 Sega Extreme Sports (E), again | 67E1AA49 | Played: 108.9 s, 1 run dry (0.55 a minute) |

**Vigilante 8, both pressings** (owner's photo): `HYBRID / BUILD 005D600B1889 / NATIVE`; `FAULT CODE AT VALUE EXPECT RESULT` = `00000005 8C0305F8 AC0305FC FFFFFFFF FFFFFFFD`; `HEAP RESTARTS 00000000`; `FRAME PR SR COPY PR SR` all zero; `IMAGE/JOURNAL ONLY`. Diagnosed in [diagnosis.md](diagnosis.md): the worker's first driver proof found the lock pointer that the game's own start-up made uncached (P2), where K-UI's record names a cached-lock driver (family 2).

**Sega Extreme Sports, first launch** (owner's photos, pages 1 and 2): `00000100 A05F6C18 00000000 FFFFFFFF 00000000`; `HEAP RESTARTS 0`; `GAME PR R14 R13 R12 R11` = `8C16032A 00000000 8CB82D24 00000000 000001B8`; `R10 R9 R8 SP FROM` = `8CB82E10 8CB82E04 00000000 AC007FB8 00000410`; `R12 NOT IN RAM`. After the loading screen that follows the intro videos, before the main menu. These are the same values as the shelved stop of 11 December on reader 4cb9553b3834 (`docs/shelved.md`): its second occurrence, on a different reader. The second launch played.
