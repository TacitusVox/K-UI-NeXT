# CD music on SCI3: the build and stage C1's delivery

The build of [cdda-sci3-port-spec.md](cdda-sci3-port-spec.md), with the owner's answers D1 to D9 (all as
recommended). Host checks and counts only. Nothing here has run on a console.

## What was built [host]

- Branch `sci3cd-build`, from `77b38aaf`, with current Main `7df0af48` merged first (`b40b84d9`).
- `66d5cf58`: `sci3.c` gains the CD music form of `KUI_SCI3_SLICE`, copied from mode 66. Two `#error`s.
- `1328fc25`: the host pair (`make test-sci3-cdda`) and its faults (`make test-sci3-cdda-faults`).
- `0c3dccf3`: `Makefile.vmu-native-toy-suite-sci3-test`. With `KUI_SCI3=1` only the New low resident's
  `sci_stream.o` changes (from `sci3.c`) and its link drops `sci_sd_bus.o`. The Legacy resident stays on
  the old driver (D2).
- `81d7e9c0`: reader-inputs pin `78e66fbf…4cfe40`.
- `66582b57`: the CD music test runners resolve relative paths (a test fix after the pin; see the evidence
  README).

## The file for C1 [host]

| | |
|---|---|
| File | `retail-native-cdda.kui` |
| Build | `0c3dccf39d6a` |
| Bytes | 373,808 |
| SHA-256 | `37159ab1a6d6b845d28e4d87016e270d25cf835afa20a4f772e906409fb3b50d` |
| Payload | 373,744 bytes, CRC-32 `C38D0BB1` |
| Control | the delivered `78b9fec622e6`, `3d55f24f…`, payload CRC-32 `CBA66E0A` |

## What the build showed [host]

- The host pair: every scenario the same as the delivered mode 66 engine, 256 random seeds included.
  23 of 23 faults caught. `make test-sci3` and `make test-sci3-faults` still pass.
- With the switch off every accepted reader keeps its bytes (7.1): 15 CD music readers, fix A, diag A, the
  six SD readers, SCI4 physical, `2169b7ca8619`, dual, Test 84, physical root, 24 Windows CE recipes, the
  Toy and MDK2 adapters, and `sci3.c`'s other uses.
- Build (a) equals the delivered standard reader. Against (b) only the New resident, the stage and the entry
  differ, and every differing stage word is accounted for. (c) differs from (b) only by its label.
- New low resident: 14,304 bytes of code (15,868 today; sketch 14,220; limit 14,420), 1,568 bytes free
  (0 today).
- Stack: deepest path 196 bytes (212 today), 260 of 304 with the walk's margin.
- D9: the take costs 16,738 instructions a block on SCI3, for either kind of block. Today: 14,366 for a DMA
  block, 9,692 for a programmed one. A count, not a time.
- VGA: `make test-game-vga` passes; the catalog is the delivered one's, its pointers moved with the text.
- K-UI `8132389774cc` admits both files on the standard route with the same answers. No K-UI is needed.

## One correction during the build [host]

The first host run found one difference: after another program sets `port.fault`, the old engine's token
wait counts its bytes with nothing clocked, and SCI3's first form stopped at once. The next call then
returned `RESET` on SCI3 and `PENDING` today. Commit 1 was corrected to copy mode 66 there (spec 5.2 item 3).
After it, every scenario compares the same.

The independent read (F1) judged this within the spec, since 5.2 has each item copy the old engine. It
departs on purpose from SCI3 spec §10 item 10, which 6.3 had listed as an allowed difference on the wrong
premise that no caller could see it. A mutant that restores the first form differs in scenario 14, so the
host comparison guards the correction. It can also be read as a stop-rule-4 case; the owner may judge it so.

## Independent read [host]

`docs/evidence/cdda-sci3-port-build/independent-read/independent-read-build.md`: go for packaging C1. Findings
F1 to F9 are notes. It rebuilt build (c) byte for byte from `0c3dccf3`, the delivered reader as build (a), and
the standard, CART and fix A readers with the switch off. Taken from it:

- F2: after a fault latched in play (the spec's R9), a failed report save is not read as a lent-port
  failure. The README asks the owner to say if the music or the game stopped before the report.
- F6: D9 counts the take alone. The old engine also turned each byte while reading a programmed block, so a
  whole programmed block is likely not slower on SCI3. For a DMA block the extra is about 2,400
  instructions against about 330 us of wire time.
- F7: two README slips in the build evidence, corrected in `8323ee88`.
- F8: the random runs latch no fault, so faults are covered only by the named scenarios.

## The delivery [host]

`KUI-CD-Music-SCI3-C1-21DEC2026-2043-CST-0c3dccf39d6a.zip`, 458,976 bytes, SHA-256
`0cc806b2d8f5c8378d84c942ab4ed5f27048bbb86f8a0006def1eb0ae427a631`. Module-only; no K-UI. Package and its
checks: `docs/evidence/cdda-sci3-c1/`.

- `1-SCI3/KUI/apps/games/retail-native-cdda.kui`: reader `0c3dccf39d6a` (373,808 bytes).
- `1-SCI3/KUI/SURVEY/STREAM.TXT`: a blank report file, 100 slots, ID `878C543D9887ECDD02FFBB1C4C098F0C`.
- `2-CONTROL/KUI/apps/games/retail-native-cdda.kui`: the delivered `78b9fec622e6` (380,096 bytes).
- Retained: K-UI `8132389774cc` (installed), every other reader, banks, settings, cards, saves and games.

Runs (spec 8.1): Background loading New (X), CD music On, RAM patches Off, Virtual VMU Off; one launch each.
S1 MagForce Racing (US, T40208N, `FF1143D5`), S2 Jet Coaster Dream (J, T40902M, `8075A988`), S3 the US Toy
Commander (executable `CDC493B3`, intro movie unskipped, one mission) on SCI3; then C1 MagForce Racing and
C2 the US Toy Commander on the control (D4). Pass rules 1-7 of 8.1, rule 7 being `REPORT SAVED TO SD` on
every launch. If the Toy Commander's movie stutters on SCI3 where C2's does not, D1-b is the next round.

Console: not run yet.

## Not measured

Everything on the console. SCI3's time per block. The other 14 CD music readers on SCI3. The Legacy resident
on SCI3. The adapters' room.

Evidence: `docs/evidence/cdda-sci3-port-build/` (build, proofs, independent read) and
`docs/evidence/cdda-sci3-c1/` (package).
