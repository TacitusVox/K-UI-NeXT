<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Unreal Tournament study evidence

For [the study](../../cdda-unreal-study.md). No game bytes are kept here; the
programs are the owner's, read privately in scratch.

| File | What |
|---|---|
| `run.sh` | Builds K-UI's admission check (the A2 sweep, `../cdda-a2/sweep_a2.c`) as it is and with `heap-exp.diff`; runs both on the three programs; runs `ut_probe.py` |
| `heap-exp.diff` | The scratch experiment: with `UT_EXP=1`, skip a load halfword that is the 4-aligned word right below the slot, and keep the first of two proved calls. Not a proposal |
| `sweep.txt` | The check's output, 7 December 2026, stage ends `8CEC5AE8` (New) and `8CED3728` (CD music) as in `../cdda-a2/sweep_a2.txt` |
| `ut_probe.py` | Prints `UTDC.BIN`'s digest, the initializer's slots and the halfwords that read as loads of them, the call sites' literal copies, and four short strings |
| `probe.txt` | Its output |

Inputs (SHA-256):

| Program | SHA-256 |
|---|---|
| US `UTDC.BIN` (the owner's, 7 December) | `7da438734ab69aa823033da43dcada5c2f7a281f7e078d20189d7373a710adb3` |
| PAL `1ST_READ.BIN` (T15113D 50) | `101b81464233019e37b4e6c4c7dd5b9323c7aecfd42089a4544d06cc323e4da1` |
| US launcher `1ST_READ.BIN` (T15125N) | `3bc993b6b480feebbc83d1d6c928758cd6ee0db829f552dd0eb658c02aa86c90` |

Read by hand in a private disassembly (not committed): the hand-over block
read at `8C010FFA`, the pool expression, the engine shutdown and its two
callers, the exit dispatcher, the menu command `browser`, the sound strings.
