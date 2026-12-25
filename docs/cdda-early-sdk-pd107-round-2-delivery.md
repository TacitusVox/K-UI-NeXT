<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: early SDK pd 1.07 round 2, the PenPen discs (delivery)

Built and packaged 13 December 2026 (CST; packaged 12:08 CST,
America/Chicago). **Run on the console 13 December: all five played**
([result](#console-result-13-december-2026)). The one independent
read of the two source commits found no defect (below).

- Spec: [cdda-early-sdk-pd107-spec.md](cdda-early-sdk-pd107-spec.md).
- Step 0, the PenPen memory check: [evidence](evidence/cdda-early-sdk-pd107-penpen-memory-2026-12-13/README.md).
  No starvation: in 868, 869 and 870 the eight pool requests up to the
  title screen get the same address with and without the 0x47000 lease;
  about 91.6% of each pool stays free (11,777,120, 11,780,864 and
  11,759,648 bytes).
- Build checks: [evidence/cdda-early-sdk-pd107-round-2](evidence/cdda-early-sdk-pd107-round-2/README.md).
- The round it follows: [cdda-early-sdk-cart-lease-delivery.md](cdda-early-sdk-cart-lease-delivery.md).
- The owner accepted the CART lease round and asked for this round,
  with the PenPen memory check first.

## What changed

One behaviour change, in two source commits that act only together.

- `372697be` the reader: under `TOY_PD107` (bit 28): syInt 1.02/1.03's
  unrolled table initializer and its install routine, and syInt 1.02's
  EXPEVT print, in the stage's table rule; family 5 in the helpers (the
  pd 1.07 window through family 4's tail); syMalloc 1.01 (family 7,
  layout 4: pool at R4+32, release at 2 mod 4); syBt 1.01's exit pair
  (family 21). With the switch off every recipe rebuilds byte-identical.
- `75155542` K-UI: family 5's discovery and layout, the syMalloc 1.01
  scan and its start-up call proof, exit rule 21 (bit 9), the launch
  check's bit 28 admission with its own repeat keys and the line
  "Native reader: controller pd 1.07". A family-7 pool that ends past
  main RAM is refused with its own log line and today's sentence.
- `3ec361b0` the reader-inputs record.

New files [count]:
- CD music reader: build `372697beaff9`, 368,328 bytes, SHA-256
  `df4e520a60e1f4ac12cb75713266a30a8663103894070774033c2fe1d65dbba5`,
  payload CRC32 `0FCE9C54`. The CART round's recipe with `TOY_PD107=1`
  (`build.sh new`), in a clean worktree at `3ec361b0`. It carries the
  CART fix `8f3c7caca525` (the card has `2e92c839c1aa` today).
- K-UI: build `3ec361b0fabb`, 3,896,192 bytes, SHA-256
  `79bbe3793fe7c8f6c89deebf3278442710e726ff34028e0e6fdb120af1a14d24`,
  payload CRC32 `16658C6C`; docs/gui-lines.md's recipe in a clean
  worktree at `3ec361b0`. The CART title route is kept: CART and Super
  Speed Racing still take `retail-native-cdda-cart.kui`.

Room [count]: stage +1,956 bytes (end `8CED5AE8` → `8CED6288`); worker
+256 bytes, 3,684 bytes free to its stack. Under the stop rule (4 KiB,
1 KiB).

## Checks

The spec's checks 1 to 11, check 6 against K-UI `d72ce8cbc8c1` with the
admission on `be05b52800ec`'s bytes, `runtime_package verify`,
`--verify-gui` and the ZIP's extract-and-verify. All pass; details and
outputs in the build record. In short:
- 2: the ten gain their initializer (plain handler), nothing else moves.
- 3, 4, 5: family 5 exactly the ten, layout in nine; family 7 exactly
  11, pools as landing107.json; family 21 exactly the ten, 8 plain and
  2 by the island proof; every other result unchanged.
- 6: exactly 868, 869 and 870 gain a record; 1107, 1315, 583, 940 and
  941 refused at the pool's span; Godzilla and Monaco refused as before;
  every other program's row equal. CART's title route and record: the
  production admission on `be05b52800ec`'s actual bytes (140 cases).
- 8: every other reader keeps its bytes, the CART lease reader
  included.

## Where the spec was read

- **TMU2's registration.** The spec says "the dispatchers and TMU2 as
  today", but in all ten pd 1.07 programs TMU2's registration, at
  today's place (0x52 after its dispatcher), has its loads reordered
  (handler at +2 R3, 0x248 at +4 R0, callback +8 R2, argument +10 R3);
  today's witness refuses it and the layout then fails in all ten.
  Its 16 bytes, PC-relative displacements masked, are one value in all
  ten. It was accepted as a second TMU2 witness beside the TMU1 one the
  spec adds, inside family 5's layout only. Check 3 then gives the
  spec's nine.
- **Godzilla and Monaco's refusal** (3.10): "at the start-up call
  proof". The launch check has no line of its own for that proof; both
  get today's "SDK not recognized" line, as from the base K-UI.
- **The pool past RAM**: refused as UNSUPPORTED (today's sentence), with
  "Native reader: SDK pool %08X+%u ends past main RAM", after the
  family's lines and before the overlap check, for family 7 only.
- The window check also checks S+12 and S+14; discovery searches on its
  six words. The 1.02 EXPEVT print is accepted whatever the
  initializer's shape. The module table covers the whole module, its
  pads unchecked. Family 7 takes the empty budget plan. The release
  joint is armed after the first release. The pd 1.09 bit is also
  published (word `0xF00003FF`). TMU1 accepts either registration
  form. The 1.01 scan runs whenever the flag is set. K-UI's exit rule
  bits are `0x3FF`. Rule 21's BIOS vector literal is the shared pool
  word. `pool_first` and the stage-window rule use family 7's begin.
- Tests: the launch-check and hint tests' generic family loop stops at
  20 (family 21 needs bit 28; its own cases test it). The 1.01 scan
  test runs from `tests/run_native_exit_rules.sh` (the witness rule
  keeps the discovery switch out of the loaders' Makefiles).
- Check 2b: Incoming has no stack top in nest107.json; its event − 4
  word got 0 (`early_family()` does not read it).
- Check 6's harness is the launch-check test's fixture with the
  production builder called first for an original (as route59.c).

## The independent read

Run 13 December 2026 by a separate agent at high effort, after the build.
The build's agent had no way to start one. It read `372697be` (the
reader) and `75155542` (K-UI) with the spec, over base `8f3c7cac` and
K-UI `520be5bf`. It edited, built and committed nothing.

**No defect found.** Its notes, none a defect:

1. **Log text for Godzilla and Monaco.** A pd 1.07 program whose call
   proof fails is logged "SDK not recognized", the same as the base's
   unknown SDK. Spec 3.10 asks the log to name the failing check. The
   launch result and the on-screen sentence are right (UNSUPPORTED,
   today's text). Only a later reading of the log cannot tell the two
   apart. Diagnostics only.
2. **An extra scan on a first, uncached launch.** In
   `vmu_native_resolution_cache.c` `discover()`, when the heap search
   finds nothing and pd 1.07 is on, the v101 scan also runs. An
   arena-plan or no-heap program's first launch on the CD music reader
   with Virtual VMU Off does one extra pass. That slightly breaches the
   spec's "no launch with a record today does more work". Results,
   records and readers are unchanged; repeat launches do not pay it.
   Its cost is not measured.
3. **Raw R4 in two places.** `native_cold_discovery.inc` and
   `native_game_window` in the stage still use R4, not
   `NATIVE_CALL_POOL_BEGIN`. For family 7 they are conservative or
   unreachable. A later change that routes family 7 through either needs
   the shared macro.
4. **Test coverage.** Some exit-family loops stop at 20 or leave out 21.
   Family 21's window under mutation in those loops, and the unchecked
   layout pads at 0x146 and 0x262 in `heap_v101_code_valid`, are not
   separately exercised. Neither pad is read by syMalloc 1.01.

It judged every interpretation the build made (the list above) safe. It
checked by hand, among others: the ten role loads of the unrolled table;
family 5's block offsets and the hook replay at S+12/S+14; syMalloc
1.01's initializer and first-fit tail split against the bottom
transaction; the release joint armed with the initializer patch, after
the first real initializer returns; rule 21's two entries, both to the
low return hook. With the switch off, every new macro expands to the
old expression.

It ran `sh tests/run_native_exit_rules.sh` (exit 0, "the host tests
passed in each build state"; log in
`evidence/cdda-early-sdk-pd107-round-2/independent-read-exit-rules-tail.txt`).

Not checked by it: no original executables were in its reach, so the
original-backed checks 1 to 11 rest on this build's evidence. It traced
1.01's bottom transaction by hand and did not run it. It did not rebuild
the recipes for the switch-off byte identity. No console run.

None of the four notes was fixed. Notes 1 and 2 are owner decisions;
3 and 4 are for a later round that touches those places.

## Delivered

- `KUI-CD-Music-pd107-13DEC2026-1208-CST-3ec361b0fabb-372697beaff9.zip`,
  11,887,479 bytes, SHA-256
  `74fa47e504b633f066f39dc608c2b6b4419f539de9f8eda71751a0aa60ea5797`.

| Path | Status | Build | Bytes | SHA-256 | CRC32 |
|---|---|---|---:|---|---|
| `KUI/boot.kui` | changed | `3ec361b0fabb` | 3,896,192 | `79bbe379…a1a14d24` | `16658C6C` |
| `KUI/runtime.kui` | changed, identical | `3ec361b0fabb` | 3,896,192 | `79bbe379…a1a14d24` | `16658C6C` |
| `KUI/apps/games/retail-native-cdda.kui` | changed | `372697beaff9` | 368,328 | `df4e520a…d65dbba5` | `0FCE9C54` |
| `KUI/SURVEY/STREAM.TXT` | changed, blank, 100 slots, ID `22398ABEED04DDFEAE551B6D36A785DF` | | 154,112 | `927e5b0a…4d1b2fb1` | |
| `CONTROL/KUI/boot.kui`, `CONTROL/KUI/runtime.kui` | control, the card's today | `d72ce8cbc8c1` | 3,877,004 | `689a70ba…2d15a802` | `82D75FCF` |
| `CONTROL/KUI/apps/games/retail-native-cdda.kui` | control, the card's today | `2e92c839c1aa` | 366,120 | `2fa4d805…9a702865` | `0AFE03D3` |

- Retained, not in the archive: `KUI/apps/games/retail-native-cdda-cart.kui`
  (the CART lease reader `be05b52800ec`), every other reader, adapter and
  helper under `KUI/apps`, the Windows CE and Smash Pack modules, banks
  and selection records, settings, virtual VMU cards, saves and games.
- No KUP, no updater catalog entry, no bank, no activation record, no
  user data.
- `gui-lines.json` `installed` is now `3ec361b0fabb`. The README's first
  step: confirm the Diagnostics page's first line names `3ec361b0fabb`.
- Verified: extracted to a fresh folder, `sha256sum -c SHA256SUMS.txt`
  all OK, no extra file; every file's size and SHA-256 equal to
  `INVENTORY.json`; `boot.kui` = `runtime.kui` in both halves;
  `runtime_package verify` on the four modules
  (`evidence/cdda-early-sdk-pd107-round-2/package-verify.txt`).
- Packager: `evidence/cdda-early-sdk-pd107-round-2/package.py`; copies
  of README, INVENTORY and SHA256SUMS there as `package-*`.

## The run

Background loading New (X), CD music On, Virtual VMU Off; a cold CD boot
before each disc; K-UI `3ec361b0fabb` (the owner checks the Diagnostics
first line as usual). Five launches. Bring back `KUI/SURVEY/STREAM.TXT`.

| Run | Disc | Why | Look for |
|---|---|---|---|
| P1 | PenPen Rev A: probably 868, T17001M V2.000 (1998-11-08) | Changed: newly admitted | "controller pd 1.07"; no page 10, 7; the game starts, the pad works; music in play; where the console goes at the end |
| P2 | PenPen Taikenban: 869, 6107102 V1.000 (1998-11-13), "PENPEN TRIAL VERSION" | The same | The same |
| P3 | PenPen Tentou Taikenban: probably 870, T17001M V0.033 (1998-10-26), syInt 1.02 | The same, on syInt 1.02 | The same |
| C1 | Wetrix+ (U) | Family 4, which family 5 shares, and plain-mode early SDK on the stage that now carries the CART fix; that stage has never run a plain-mode game on the console | As in round 1: plays with music |
| C2 | POD SpeedZone (US) | An ordinary CD music game on the new general reader | As before: plays with music |

- The disc-to-program mapping is inferred from IP.BIN; STREAM.TXT's
  BOOTCRC settles which program ran. None of the three is optional.
- KOF, Toy Commander (PAL), CART and Super Speed Racing are not run.
  CART's title route and record are covered by host check 6, with its
  admission on `be05b52800ec`'s bytes, not by a console run.

| Result | Reading |
| --- | --- |
| K-UI's refusal before the bootstrap | No new record: check the Diagnostics line and that the reader is in place, then K-UI's log |
| "NO MATCHING NATIVE CACHE - SCANNING", then page 2, 10 | The record did not replay |
| Page 10 with 6 or 7 | The table or install-routine rule (3.1): check the reader in place, then the route on the page's values |
| Page 9 with 3 | The window check (3.7) |
| Page 9 with 2, 4 or 5 | The install, the slot, the heap windows or the release replay (3.4, 3.7) |
| A page at the first controller read | An offset, the start value or the lock pointer |
| The game runs, the pad is dead or wrong | The hook's replay (check 7's model) |
| A hang with no page | [lease-starves-pool.md](lease-starves-pool.md) first; then the nesting stack |
| The Dreamcast menu where K-UI is expected | The exit pair's hook (3.5) |
| A control differs | Stop. Run it on `CONTROL/` |

## Not established

- Any console behaviour. The spec's section 10 stands.
- The cost of the extra first-launch scan (independent read, note 2).
- The stage-end tests and the route re-bind linked test at the new stage
  end `8CED6288`: not run; the spec's checks do not name them.

## Console result, 13 December 2026

The owner's run, five slots in `KUI/SURVEY/STREAM.TXT`
([file and decode](evidence/cdda-early-sdk-pd107-round-2/console-2026-12-13/),
SHA-256 `e19aea40…c1ce3917`), all from reader `372697beaff9`. K-UI
`d72ce8cbc8c1` refuses the three PenPen programs before the game; only
`3ec361b0fabb` admits them, so the K-UI that ran is `3ec361b0fabb`
[console, code]. The owner: "All games seemed to work okay. Didn't really
notice anything wrong".

| Slot | Program | CRC-32 | Music | Rings run dry | Card blocks rebuilt | Read-ahead windows |
|---|---|---|---:|---:|---:|---:|
| 0 | PenPen TriIcelon (J), T17001M V2.000 (868) | `3684CC07` | 45.7 s | 0 | 7.1% | 9, none given up |
| 1 | PenPen Trial Version (J), 6107102 (869) | `40DA2A27` | 44.1 s | 0 | 6.6% | 10, none given up |
| 2 | PenPen TriIcelon (J), T17001M V0.033 (870) | `DA92B511` | 28.3 s | 0 | 6.8% | 9, none given up |
| C1 (3) | Wetrix+ (U) | `BAF2C701` | 79.5 s | 0 | 6.6% | 98, none given up |
| C2 (4) | POD SpeedZone (US) | `E41C2053` | 41.8 s | 0 | 6.4% | 58, none given up |

- [console] All three PenPen programs started, took the controller and
  played their CD music: MANATEE 1.01.36 (868, 869) and 1.01.32 (870) on
  channels 62 and 63, the ring at `0x015000`, the game's PLAY 5 or 6
  times and PAUSE twice in each, no ring begun again, 0 plays refused
  or lost. The reader's timer took TMU1 in every stream.
- [console] The two controls played as before: Wetrix+ (MANATEE 1.01.3B)
  and POD SpeedZone (1.01.37, no spare timer of the game's, as in
  earlier runs), none dry.
- [console] The card: 26, 11, 5, 23 and 26 lost-byte stream ends; 0
  windows given up; 0 segments refused.
- Which disc the owner put in for each run was not reported; the
  programs are named by their CRC-32. Where the console went at the end
  of each run was not reported apart from "nothing wrong".
- Not established: play beyond these sessions; saves; Virtual VMU On
  (refused on this route); the cost of the extra first-launch scan
  (independent read, note 2); the seven pd 1.07 programs still refused.

## Accepted, 13 December 2026

The owner: "Yes accept it, and write round 3's spec on Opus Extra". K-UI
`3ec361b0fabb` with the CD music reader `372697beaff9` is accepted
([accepted-progress.md](accepted-progress.md)). Next: round 3's spec, the
RAM-end tolerance.
