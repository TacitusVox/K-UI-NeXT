# F-1 later kinds round 2: console result, 14 December 2026

K-UI 31305dc93085 with the CD music reader 76ed0379abc9 (every slot names build 76ed0379abc9). Settings as the README: virtual VMU Off, Background loading New, CD music On.

- `STREAM.TXT`: the owner's report file as sent (SHA-256 `6b5097364320c969d4334718f6d369a543dbb6ea808449c05598ba103961e5b5`).
- `decoded.txt`: `python3 -I tools/toy_cdda_report.py STREAM.TXT`.

| Slot | Disc | Music | Dry | Output at the save | CD mixers at the save |
|---|---|---|---|---|---|
| 0 | Rippin' Riders (US, MK-51010) | 80.5 s | 0 | playing (MANATEE 1) | 0F1F / 0F0F |
| 1 | Snow Surfers (PAL, MK-5101050) | 18.2 s | 0 | off; the drive paused at track 18; 1 key dropped in the play, 1 ring begun again | 0F1F / 0F0F |
| 2 | Spec Ops II (PAL, T45004D 50) | 214.8 s | 0 | playing (AUDIO64); 4 PLAY, 13 PAUSE, 8 RELEASE | **060F / 061F** |
| 3 | C1 Spec Ops (US, T41704N) | 61.6 s | 0 | playing (AUDIO64) | 0C0F / 0C1F |
| 4 | C2 POD SpeedZone (US) | 66.2 s | 0 | playing (MANATEE 1) | 0A00 / 0000 |

All five saved a report, so each got past its second heap start (Rippin' Riders and Snow Surfers at boot, Spec Ops II at its intro and missions) to the report save.

Spec Ops II's quiet music [console, inference]: the reader played 214.8 s with no ring dry and the output playing at the save. The CD mixers' level field, which the game writes, stood at 6 of 15 (each step 3 dB, so about 27 dB below full), against 12 of 15 for Spec Ops (US). The music is quiet because of the game's own music level, not the reader.
