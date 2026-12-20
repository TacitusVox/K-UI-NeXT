# SCI3 stage 1: the stand-alone New reader on the console (20 December 2026)

The first console run of SCI3 ([spec 17.2](sci3-spec.md), amended). The record of the build is
[`evidence/sci3-build/README.md`](evidence/sci3-build/README.md).

## What ran [console]

- **Module.** `KUI/apps/games/retail-native-standalone.kui` from
  `KUI-SCI3-Stage1-DOA2-20DEC2026-0825CST-2b6b9115bd54.zip`, folder `2-SCI3`: build `2b6b9115bd54`,
  payload 73,492 bytes, CRC32 `f5a42ddf`. The return screen shows `BUILD 2B6B9115BD54` and the three SD
  rows, which only the SCI3 module has.
- **K-UI.** Build `8132389774cc`, by the diagnostics file the owner saved that morning. This record
  first named `67db511b7a9d`; see the amendment at the end.
- **Game.** Dead or Alive 2 (T3601N, US), Background loading New (X), CD music Off, from a card the owner
  reformatted and refilled that day.

Two earlier attempts that day did not reach either test module, and are not results: the first launched
on the Standard reader (Background loading was not New); the second was refused by K-UI before any
reader ran, because DOA2's copy was in 131 pieces and needed 134 map slots (the combined module has 64,
the stand-alone 128). Reformatting the card fixed the second.

## The return screen (owner's photo) [console]

| Row | Values | Decimal |
|---|---|---|
| SD DMA PIO CMD KEEP | `0001632D 00000044 000003A1 000000A6` | 90,925 DMA blocks, 68 PIO, 929 CMD18 starts, 166 kept |
| SD OVR CRC TOK FOR | `000002FC 00000000 00000000 00000000` | 764 overruns, no CRC, token or channel errors |
| SD FIX AHEAD DEFER | `00000000 00000000 00000000` | 0, as SCI3 never counts them |

The screen also shows `RET`, `FN CMD 00000004 00000011` and `LBA COUNT DEST 00064A74 000000DA
0CBF8000`: the owner's A+B+X+Y+Start return, not a stop page.

## Against the pass rule (spec 17.2, amended)

| Part | Result |
|---|---|
| Plays as today's driver, by the owner's judgement | Yes: "SCI3 is exactly how regular SCI was". The start of the first match is "a bit laggy but then clears up"; whether today's driver does the same on this card was not checked. |
| No load clearly slower | Owner's judgement: none. Not timed: the owner did not rerun the control, and the video was not timed here. |
| No stop page | None. |
| FIX, AHEAD, DEFER 0 | 0, 0, 0. |
| CRC, TOK, FOR 0 | 0, 0, 0. |
| OVR at most 5% of DMA blocks | 764 of 90,925: 0.84%. The older Background reader lost a byte in 2.5% of DOA2's blocks (games-background-reader.md L243-247). |

**Stage 1 passes.** 929 CMD18 starts against 764 overruns fits one restart per lost byte, as section 7 designs
[inference]; no block arrived wrong.

## Unmeasured

- Load times against the control: the control was not rerun with the reformatted card.
- Counters of today's driver on the same card: they do not fit in today's reader (spec 17.2, amended).

## Next

The owner's decision: whether the delivered stand-alone recipe turns SCI3 on (with every accepted reader
rebuilt to its delivered bytes when the digest moves), and whether to go on to stage 2 (the Standard
readers).

## Amended 20 December 2026: which K-UI ran

This record named the K-UI as "the installed `67db511b7a9d`, checked by the owner on the Diagnostics
page". That was the build `docs/gui-lines.json` had as installed, which the package's README told the
owner to look for and which `check_gui_lines.py --installed-has` went by. No report of that line came
back.

The diagnostics file the owner saved the same morning, at the second of the two earlier attempts above,
begins `K-UI 3.0 RC1 SD runtime 8132389774cc`
([`evidence/sci4-spec/return-page-2026-12-20.md`](evidence/sci4-spec/return-page-2026-12-20.md)). That
K-UI was delivered on 19 December from the regular-games line (`claude/hopeful-franklin-iw92h9`), whose
own `docs/gui-lines.json` names it. Main does not contain that line yet, so Main's record and this
branch's were one delivery behind the console.

- No K-UI delivery is on record between that file and the run (that line's `docs/gui-lines.json` still
  names `8132389774cc` at its head), so the run is read against `8132389774cc` [inference].
- `8132389774cc` contains Main, and with it the stand-alone reader's admission that the package's check
  asked for (`7423a8b` is its ancestor) [git, 20 December].
- What the record says about the driver stands: the return screen names the module that ran, and the
  counters are the module's own.
