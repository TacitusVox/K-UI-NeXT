# Round 2b console run, 14 December 2026 (CST)

The owner's run of round 2b: K-UI `fdec3387be2a` (Diagnostics log line 1:
"K-UI 3.0 RC1 SD runtime fdec3387be2a") with the CD music reader
`9d30e9155a1e` (every STREAM row and every page). CD music On, Background
New (X), Virtual VMU Off.

## Inputs

| File | SHA-256 |
|---|---|
| `STREAM.TXT` (committed) | `691fea9728f797ce5b980e0570b08ea801807ad62660f228e005e9d73ae24a9c` |
| `diagnostics.txt` (committed; K-UI's saved Diagnostics log) | `08d74f0ccdb34cdef13683d89f27fac4f8007cfe0602b23486275c1c5ef74984` |
| photo, Roadsters US page 2 (not committed) | `7595521215596f942bd349d580b7cc27b7be500d41eddd78c49bc6f27f3dad79` |
| photo, Roadsters US page 1 (not committed) | `74f978326e6e1c13df1b29ef953eeb0070146fcb148c5f76f6b96157301d64fc` |
| photo, Roadsters PAL page 1 (not committed) | `0cd131be33a41b462c04425dfd2644043f29015001cc057d34cfb210370d9497` |
| photo, Roadsters PAL page 2 (not committed) | `65988f4f32036e49ad164a75820b7586a598bbbac8a7da0e8c524129dee8f164` |

`decoded.txt` is `python3 -I tools/toy_cdda_report.py STREAM.TXT`. Slots:
0 Roadsters PAL (`702D56A6`), 1 Roadsters US (`F918AAE8`), 2 Suzuki Alstare
US (T17703N, `3F0D3574`, control), 3 Rippin' Riders (`21E782DA`, control).
Slots 0 and 1: "(no report saved)". Slots 2 and 3 carry report pages.

Which photo is which [record]: the EXPECT field is the lease payload, which
the spec gives per program (`docs/cdda-f1-later-round-2b-spec.md` lines
756-757): `8CBC8640` is 1019 (US), `8CBD0040` is 1018 (PAL).

## The two pages (transcribed)

Header on all four: `HYBRID / BUILD 9D30E9155A1E / NATIVE`.

Roadsters US (1019):

    FAULT CODE AT VALUE EXPECT RESULT
    00000100 8CFF7A40 8CFF7A40 8CBC8640 00000000
    HEAP RESTARTS 00000000
    GAME PR R14 R13 R12 R11
    8C006EAA 8C0052B0 A0830040 8CBDA1E0 00000000
    R10 R9 R8 SP FROM
    8C007E14 8CBD9EC0 00000000 8C007F7C 8CBDA5F0   (page 1; page 2: FFFFFFE0)
    page 1 rows: A9AF1AC2 2D5F2FA2 818F2D46 CD16F32A 74000000, 15 zero words,
      01D00225 0B0000E0 7818BE8C 862F4363 962F4073
      A62FB62F C62FBC96 D62FE62F 4C366D57 D87F6852
      3751385E 541F721F
    page 2: LINE NOT IN RAM 00000000

Roadsters PAL (1018):

    FAULT CODE AT VALUE EXPECT RESULT
    00000100 8CFF7A40 8CFF7A40 8CBD0040 00000000
    HEAP RESTARTS 00000000
    GAME PR R14 R13 R12 R11
    8C006D8A 8C0052B0 00000008 8CB7F980 8C19D4A0
    R10 R9 R8 SP FROM
    8C006E8A 8CBE18C0 00000002 8C007F7C 8CB7FD90   (page 1; page 2: FFFFFFE0)
    page 1 rows: all zero (32 words)
    page 2: LINE NOT IN RAM 00000000

## What the page says [code]

- Code `0x100` is the report's default when the reader set no error
  (`kui_vmu_native_passive_report`, `src/loader/vmu_native_passive.c:2076`).
  The page is the caught-exit page (`toy_exit_stack_rows`, line 1751ff): the
  game left through the exit the reader hooks, with its registers saved.
- AT/VALUE `8CFF7A40` is the r4 of the last free the release check saw
  (line 2255); EXPECT is the lease payload. That free passed.
- HEAP RESTARTS 0: round 2b's DIRECT32 heap restart never ran before the
  exit.
- The game's PR is in its own low code (`8C006EAA` US, `8C006D8A` PAL).
  Why it exits is not on the page. Not yet diagnosed.
- The owner has not said at which point the page came (boot, menus or a race).

## Cool Boarders Burrrn

Not launched. K-UI's log: product T36901M V1.002, 1,360,672 bytes:
"Native reader: SDK not recognized; the stage would stop" and "Only
standalone New can take this game, but it has no CD music. Set CD music
Off". That pressing is program 170, which the spec leaves UNSUPPORTED
("waits", spec line 312). Round 2b's Cool Boarders program is 169 (6107174
V1.000, `85E4B587`), which the owner's disc is not. K-UI behaved as
designed [record].

## Controls

Suzuki Alstare (US) and Rippin' Riders wrote their report pages [record].

## Second STREAM: Cool Boarders Burrrn 169 (the Taikenban)

The owner then ran the Taikenban (体験版, the trial disc), which is program
169, the one round 2b targets: "What tripped me up on Cool Boarders was the
version you were looking for was the Taikenban. Didn't expect you to want a
demo". Their second `STREAM.TXT` (committed as `STREAM-2.TXT`, SHA-256
`a07081141b7575bd61cf20dc7b22e8a003d5f1e6a1acc1c38483bade6d77c1c9`; decode
`decoded-2.txt`) has the same card ID, slots 0 to 3 as above, and a new
slot 4:

- 6107174, COOL BOARDERS BURRRN, `1ST_READ.BIN` CRC `85E4B587`, 1,232,256
  bytes; reader `9d30e9155a1e`; TRACKS 5, AUDIO 2 (one high-density audio
  track).
- A report was saved. The game sent 0 PLAY and 9 PAUSE; no sound driver was
  seen (version word 0); the output stayed off; 0 KiB of music.
- `CD HR N 0`: the DIRECT32 heap restart did not run in this session. The
  spec expected 1 ("the second slot's call, once at boot", an inference).
- 9 read-ahead windows, 0 errors; the timer rule took TMU1 for 11 streams.
- Not yet known from the owner: whether it reached the title and a run.

## The owner's answers (15 December)

- Cool Boarders Burrrn 169: "I was playing for a while. It sounded like
  music was in the background in both the main menu and the game itself."
  [console] It plays: menus and a run, with CD music On, on round 2b's
  reader. [inference] The music heard is the game's own sound, not CD
  music: the report counts 0 PLAY and 0 KiB taken, and the disc has two
  audio tracks, one of them high-density (TRACKS 5, AUDIO 2, HDAUDIO 1).
  Not checked against the disc's track list. It played with `CD HR N 0`, so
  this session did not need the heap restart.
- Roadsters (both): "blue screen was directly after the bootstrap". The
  exit is at start-up, before any menu.
