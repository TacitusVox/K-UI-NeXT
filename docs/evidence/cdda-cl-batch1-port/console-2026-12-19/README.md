# C–L batch 1: console run, 19 December 2026

The owner's run of `KUI-CD-Music-CL-batch1-18DEC2026-2111-CST-91be66b004e8.zip`.
K-UI `91be66b004e8` (the owner's Diagnostics check; `launch-timing.txt`
names it for its six launches). Settings: Background loading New (X),
CD music On, RAM patches Off, Virtual VMU Off. One launch per game.

## Files

- `STREAM.TXT`: the returned report file, ID
  `CBC3810984281AA5ABEFC080D52B89EC`, 11 of 100 slots.
  `stream-read.txt` is `tools/toy_survey.py read` of it. An earlier copy
  with slots 0–9 only was byte-identical in those slots.
- `launch-timing.txt`: the last six launches (Vanishing Point US,
  Burrrn!, Vigilante 8 Second Battle, Centipede, Disney EU and US). Each
  names its kit reader's path, build and payload CRC as K-UI expects.
- The owner's photos are not stored here. Centipede's page is
  transcribed below.

## Results

| Slot | Game | Reader | Result (the owner) |
|---|---|---|---|
| 000 | Yamazaki (J) | D `1926a68fb9b8` | Music plays and the game runs, but the whole picture is a repeated tile pattern. Report saved. |
| 001 | Rogue Spear (EU) | D `1926a68fb9b8` | After the bootstrap, a few seconds of black, then a reboot. No page, no report. |
| 002 | Hydro Thunder (EU), not on the list | standard `78b9fec622e6` | Passed the bootstrap and started the intro credits, then crashed. No report. |
| 003 | Vanishing Point (EU) | F `0ccfad3329b7` | Played with music; input lag. |
| 004 | Vanishing Point (US) | F `0ccfad3329b7` | Played with music; input lag. |
| 005 | Cool Boarders Burrrn! (J) | G `b3ece7eaa825` | Played fine with music. |
| 006 | Vigilante 8 Second Battle (J) | H `b945d92b2d6a` | Played with music; very bad input lag. |
| 007 | Centipede (US) | I `3a739b73687d` | Stopped on the reader's 0x100 page (below). No report. |
| 008 | Disney Magical Racing (EU) | I `3a739b73687d` | Played; music held; movies stutter and play is choppy. |
| 009 | Disney Magical Racing (US) | I `3a739b73687d` | As EU. The owner recalls Disney is slow with CD music Off too. |
| 010 | Re-Volt (US), control | standard `78b9fec622e6` | Played fine, with its usual minor input lag. |

### Centipede's page (page 1 of 2; page 2 not photographed)

    HYBRID / BUILD 3A739B73687D / NATIVE
    FAULT CODE 00000100  AT 8C844280  VALUE 8C844280  EXPECT 8C31D980  RESULT 00000000
    HEAP RESTARTS 00000000
    GAME PR 8C006D8A  R14 8C0052B0  R13 00000008  R12 8C2D95D8  R11 8C25AF40
    R10 8C006E8A  R9 8C32F200  R8 00000002  SP 8C007F7C  FROM 8C2D99E8

Code 0x100 is the reader's low stop. EXPECT is the reader's lease, 0x20
above Centipede's pool `8C31D960`, as the host check found.
