# Optional MPEG scanner experiment

word.S occupies 66 bytes beginning at guest PC 0xa6dba, exactly up to the unmodified classifier at 0xa6dfc. The original retry branch at 0xa6e10 returns to the start after zeroing the scanner state. The stock disassembly contains no other external direct branch into that interval and the executable contains no absolute pointer to a halfword in that range.

At entry r4 is zero. The fast path checks that the address is 4-byte aligned and strictly below end minus 4, keeping one final byte available for the scalar tail. The caller supplies valid non-wrapping movie RAM pointers. The CMP/STR test treats an aligned group with no zero bytes as ordinary data. Groups containing a zero byte return to the scalar path, starting at that group's original address. This repeats some immutable reads and never issues a load across the end of the buffer. A pending prefix stays on the scalar path. The fourth byte still reaches the original classifier in r5.

Use the same environment as the Surfer 4 source kit’s yuv/check.py, plus FFmpeg and a host C compiler. Run with the path of the Surfer 3 46-byte bytewise scanner assembly.

```bash
python3 -B wordcheck.py "$K/profile/scan.S"
```

The independent C harness exercises original and proposed instructions on synthetic sequences with four initial address alignments and three classifier masks. It compares return offsets, classification counts and final cursor position to a bytewise reference. The first three rows instead compare the Surfer 3 scanner with the proposal against video extracted from the first MiB of each private SFD. They count one out of every thirteen complete 4,096-byte chunks, all four alignments, rejecting all candidates to exercise full scans. These estimates exclude classifier costs, CPU scheduling and cache effects. Savings vary with content. Mattel has little improvement in this sample.
