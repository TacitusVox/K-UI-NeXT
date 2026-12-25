# Independent read: Looney Tunes fix L1 (trial reader S)

Written 20 December 2026 (CST), at Opus high, as the spec requires
before packaging (`docs/cdda-looney-tunes-l1-spec.md`, section 4).
Branch `lts-build`, worktree `.claude/worktrees/lts`, base `01eb9d75`,
head `81323897`. I only read code and ran a few cheap host checks. I
committed nothing, changed no source, built nothing new and packaged
nothing. Nothing here was run on a console.

Verdict: **ready to package.**

Nothing blocks packaging. Section 6 has three notes for the packaging
step and the README.

## 0. What I reran myself

- The reader-inputs fingerprint at every commit, read from git objects
  (`ir-s/fp_at.py`, the same rule as `tools/stage_distribution.py`):
  `84dc63cc…` at `01eb9d75` and `379c1c31`; `cee213c4…` at `c04a6a31`,
  `f70b3b77`, `08d46058` and `81323897`. The input set is the same 971
  files at base and head. `--print-reader-inputs` in the worktree also
  gives `cee213c4…`. [host-checked]
- The owner's `SPACERACE.BIN`, `1ST_READ.BIN` and `IP.BIN`
  (`launcher-files/lt`), read in place with `python3 -I`. [host-checked]
- `tests/test_game_memory_fit.py --space-race`, both synthetic only and
  with Speed Devils' six files and Looney Tunes' two, read in place: ok.
  [host-checked]
- `tests/test_stage_memory_fit.py --build build/r-S --space-race`: PASS,
  4 entries and 7 edits. The same on `build/r-std` without the option:
  3 entries and 5 edits. [host-checked]
- `tools/check_native_test_vga.py build/r-S`: PASS. [host-checked]
- A dump of S's linked table from `build/r-S/stage.elf`. [host-checked]
- `tools/runtime_package.py verify` on `out/` S and K-UI. [host-checked]
- A byte search of the packaged K-UI for the trial row. [host-checked]
- `git ls-remote origin main`: still `fa292790`. [host-checked]
- Hashes of every `build/r-*` reader in the worktree. [host-checked]

## 1. Does the code do what the spec says, and nothing else?

Yes.

**The merge, `379c1c31`.** Its tree is `246f1bb4`, the same as base
`01eb9d75`. Main's only new commit was the merge of PR #40, whose parents
were already on the branch. Main is still `fa292790`. [host-checked]

**The row's identity.** In `include/kui/game_memory_fit_catalog.inc` the
row is under `#if defined(KUI_NATIVE_SPACE_RACE_FIT) &&
KUI_NATIVE_SPACE_RACE_FIT`, after Viva's block. It has a comment that
names the spec. Its values are `"T15108D"`, `"V1.001"`, `'E'`,
`2217196u` and `0xbdded551u`. It has no SHA, no adler and no spans.
The owner's files agree [host-checked]:

- `SPACERACE.BIN`: 2,217,196 bytes, CRC-32 `BDDED551`, SHA-256
  `9183b340…5c10`.
- `IP.BIN`: product `T15108D` (padded), version `V1.001`, area slot 2 =
  `E`, CRC-32 `E52F29A4`.
- `1ST_READ.BIN`: 108,344 bytes, CRC-32 `645925A3`, SHA-256
  `b1948018…fbc7`.

**The two edits.** The edits are `{0x068954, 0x8800, 0x17c0}` and
`{0x068956, 0xffff, 0xfffb}`. In the owner's file the word at 0x68954 is
`FFFF8800`. It is the only word in the file with that value. One
PC-relative `mov.l` reads it, `D11B` at `8C0788E6`. After the edit it
reads `FFFB17C0`, which is 290,880 less. The linked table in
`build/r-S/stage.elf` holds exactly these values. Its fourth profile
names the strings `T15108D` and `V1.001`, area `0x45`, bytes
`0x0021D4EC`, CRC `0xBDDED551`, count 2, and null SHA and spans. The
edit list at `8CE40E68` is `54890600 0088 C017 / 56890600 FFFF FBFF`.
[host-checked]

**The before-values are checked before any write.**

- At identify, `native_memory_fit_identify` (`native_game_vga_stage.inc`)
  matches the profile by the IP fields, `exec_bytes` and `boot_crc`. It
  then runs `kui_game_memory_fit_expected` on the loaded copy and checks
  both halfwords. If they hold, it shows `MEMORY FIT: T15108D` and
  keeps the profile. If not, it shows `MEMORY FIT: NOT APPLIED -
  T15108D` and keeps nothing.
- At the handoff, `kui_game_memory_fit_apply` calls
  `kui_game_vga_apply_profile`. That checks the CRC, then reads every
  expected halfword, and writes only if all of them hold (`game_vga.h`
  lines 242–252). So the write is all or nothing.

[read-only]

**Where and when.**

- `boot_crc` is the CRC of the program as the stage loaded it from the
  disc. It is computed right after the load (`retail_stage.c` line
  1801). Identify runs next (line 1811), before the entry trampoline is
  written and before bootstrap 2.
- The apply runs in `kui_native_vga_handoff`. `retail_stage.S` calls it
  after the relay's checks, and before the cache invalidate and the
  return to the game's entry. At that point the CCR is `0x908`, so the
  operand cache is off. The write goes straight to RAM, and the CCR
  write after it invalidates both caches.
- The edited word is data, read by `mov.l`. No instruction-cache
  question arises.
- The game's first pool request reads the literal at `8C0788E6`. On
  S's linked edit the model reaches it at step 939,818 and returns
  `8C28D9C0` with size `0xD72640` (`model-s.txt`). That is identical to
  the spec's "lease and L1" run.

[read-only; model, from the builder's evidence]

**Fail closed.**

- If any key field differs (product, version, area, size or CRC), no
  profile is chosen. There is no line and no write.
- If a before-halfword differs on the loaded copy, the NOT APPLIED line
  shows and nothing is written.
- If one differs at the handoff, nothing is written and nothing shows.
  The spec already records that the apply has no line of its own.
- The builder's mutation runs catch each changed field: replacement,
  offset, expected value, CRC, area, version and count. Two of them
  also catch a change made in both the catalog and the test's own table,
  against the original (`mutations-host.txt`).

[host-checked by the builder; I reran the tests unmutated]

**Nothing else changes.**

- Commit 1 adds only the switch, the row and three tests. It adds one
  Makefile line (`--space-race` in `test-native-viva-stack`).
- Commit 1b changes only the pin.
- Commit 2 adds only `build_s.sh`.
- Commit 3 changes only `games_cdda_trials.inc`: `trial_s`, the row and
  the file's top comment.

No stage code changes. No new line text is added.

## 2. Is the switch confined to reader S?

Yes.

**The switch.**

- `TOY_SPACE_RACE_FIT ?= 0`. A value other than 0 or 1 stops the make.
- At 1 it needs `TOY_MEMORY_FIT=1`, or the make stops.
- It adds `-DKUI_NATIVE_SPACE_RACE_FIT=1` to `$(STAGE_OBJ)` only, with
  the catalog and `toy-suite-config` as dependencies.
- It writes `TOY_SPACE_RACE_FIT=1` into the config only when it is 1.
  So the config of every other reader is unchanged.

[read-only]

**Who sets it.** `git grep` finds the switch set only in
`docs/evidence/cdda-looney-tunes-l1-build/build_s.sh`. No `TOY_*`
variable is in the environment.

- Only `Makefile.vmu-native-toy-suite` defines `KUI_GAME_MEMORY_FIT`.
- Only `retail_stage.c`, through `native_game_vga_stage.inc`, includes
  the catalog. `retail_stage.c` is built into the stage object
  `vmu_native_heap_probe_stage.c`.
- So readers outside the CD music suite cannot see the row.

[host-checked]

**The fingerprint move.** It is explained by two reader inputs only:
`Makefile.vmu-native-toy-suite` and
`include/kui/game_memory_fit_catalog.inc`. The other seven changed
files are not reader inputs (`Makefile`, `config/distribution.json`,
`build_s.sh`, `src/apps/games_cdda_trials.inc` and three tests).
Commits 2 and 3 leave the fingerprint at `cee213c4…`. So no commit 3b
was needed. [host-checked]

**The 14 readers are byte-identical.** These are std, Expendable, CART,
C, D, F, G, H, I, J, L, V, M and V′.

- `reader-builds-c1.txt` and `reader-builds-c3.txt` equal, line for
  line, the delivered list in
  `docs/evidence/cdda-viva-stack-spec-2026-12-19/build-checks/outputs/reader-builds-c3.txt`.
- I hashed the `build/r-*` files left in the worktree. They give the
  same values, and `r-S` gives S's `f49392c2…`.

[host-checked]

**S against the standard reader (H3).** Built with the standard's
label, only `stage.bin` differs among the packaged parts. The worker,
the RA aux, both residents and the SD profile are identical. The
toy-suite configs differ by the one line `TOY_SPACE_RACE_FIT=1`.

`h3-s-vs-std.txt` also lists some unpackaged `.o` files that differ
between the two build folders, such as the residents' `minic.o`. Their
packaged `.bin` files are equal, which is what the spec's check asks.
So this does not matter. The build folders are gone, so I could not
say why they differ. [builder's evidence]

**H2.** The round A script's default file list names none of this
round's files. The builder ran it on the stage's translation unit with
the standard reader's flags, and the text was the same. With the flag
defined on both sides it differs, which shows the check can see the
change. That is enough, because the catalog has one includer. H1 covers
the bytes in any case. [builder's evidence, read]

## 3. K-UI

**The row** (`src/apps/games_cdda_trials.inc`):

    {"T15108D","V1.001","E",108344u,0xbdded551u,{91 83 b3 40 … b8 b9 5c 10},&trial_s}

- The size is the launcher's.
- The CRC-32 and SHA-256 are `SPACERACE.BIN`'s. The 32 bytes equal
  `9183b340…5c10`.
- `trial_s` is `"0:/KUI/apps/games/retail-native-cdda-s.kui"`,
  `"08d46058a9ed"`, `380100u`, `0x8ea2f36eu`.
- `runtime_package.py verify` on `out/retail-native-cdda-s-08d46058a9ed.kui`
  gives build `08d46058a9ed`, payload 380,100 and CRC `8ea2f36e`. So the
  pin is right.
- The packaged K-UI holds the path string once, the build string once,
  the pin pair once and the row's (108,344, `BDDED551`) pair once. It
  holds the SHA bytes twice: the direct-start row and this row.

[host-checked]

**The order matches the spec's reasoning.** `cdda_trial_find` runs at
line 1310, while `metadata.boot_bytes` is still the launcher's. There
it checks only the size. The direct start comes at line 1775 and
switches the boot file to `SPACERACE.BIN`. The trial's whole-program
check at line 2121 compares the record's CRC-32 and SHA-256 of the
game program. [read-only]

**Fail closed.** H11 ran production `games_retail.c` with the row's
pins overridden by an authored pair:

| Case | Result |
|---|---|
| Reviewed pair | S staged, "starting GAME.BIN" |
| Launcher changed, same size | "C-L trial game checksum mismatch" |
| Launcher of another size | "C-L trial game size mismatch" (line 1311), read only |
| Game changed | The direct start's refusal |
| RAM patches On | Refused earlier, at line 1158 (see 4.3) |
| S missing or wrong file | "C-L trial reader missing" or "reader mismatch" (H10 run C); no other reader is used |

[builder's evidence; read-only by me]

**Nothing changes for any other game.**

- The trial lookup runs only with CD music On and Virtual VMU Off.
- It keys on product, version and region. H13 finds one disc with this
  key (677).
- H10: the other 18 trial rows equal the V′ build's.
- H12: every production route row is identical for the 426, both
  limits, and kits C to L.
- `SPACERACE.BIN`'s record under S is `9ab18b18…34a7` and is READY,
  with "exit rule family 19" and "layout rule D13". It is not stored.
  That is the same as under the standard reader. Only `asked_digest`
  differs, because the reader module differs.
- H14: against `cc6766dd` built with the same ID, only
  `games_retail.o` differs.
- H15 gives the same B1 answers.
- H16 passes, including verify-gui with 1,556 checks.

[builder's evidence, read]

**One deliberate change in behaviour.** A `T15108D V1.001 E` pressing
other than the reviewed one, with CD music On, used to start on the
standard reader. It is now refused. Every trial row does this ("no
other reader is used"), and the owner's disc is the reviewed one. It
does not block.

## 4. The builder's spec imprecisions

1. **The apply writes 4 bytes but changes 3.** Confirmed. `8800→17C0`
   changes both bytes. `FFFF→FFFB` leaves the high byte `FF`. On the
   original, 3 bytes differ. The spec's "changes exactly 4 bytes" (3.4)
   is loose. The test asserts 3. It does not matter for the console.
2. **The high halfword alone also fits, with 1,984 bytes to spare.**
   Confirmed. That cut is 0x40000 (262,144) bytes, and the smallest cut
   that fits is 260,160. The model's mutation returns `8C286980` and
   reaches both set-ups. The spec never said otherwise. Its mutation was
   the low halfword alone, which returns 0. The apply is all or nothing,
   so a half-applied state cannot happen. It does not matter for the
   console.
3. **RAM patches are refused by an earlier rule.** Confirmed.
   `games_retail.c` line 1158 refuses "RAM patches require a native game
   with CD music Off" before any trial or direct-start code. The direct
   start's own `patched` check (line 1783) is never reached with CD
   music On. Spec 3.3 names the wrong rule, but the outcome is the same:
   the launch is refused. It does not matter for the console. The owner
   sets RAM patches Off anyway.
4. **The H2 file list.** Confirmed. See section 2. The substitute list
   is the right one. It does not matter.
5. **The Maple submit window is at `8C1B2C60`.** Confirmed in
   `h7-S.txt` and `h7-std.txt`: `driver.submit 8c1b2c60 +12`, 1,286,920
   bytes past the edit. Spec 2.4 and section 8 can now record it as
   decoded. No window meets the edit, in either reader. It does not
   matter for the console.

## 5. Could the console test be misleading or unsafe?

I found nothing that would be.

- **S chosen for another disc.** It cannot be. The row needs this
  product, version and region and the launcher's size. Then the game
  program's CRC-32 and SHA-256 must match, or the launch is refused.
- **VGA.** H9 passes. S's VGA symbols equal the standard reader's (160
  compared, none differ). I reran `check_native_test_vga.py` on S: PASS.
  The branch merges current Main.
- **The reader pin.** It equals S's real header (section 3). The file
  in `out/` is byte-identical to `build/r-S` and was rebuilt
  identically at commit 3.
- **The K-UI file pair.** `boot.kui` and `runtime.kui` are identical
  (`e8b9a06e…`, 4,038,952 bytes, build `8132389774cc`, CRC
  `798849ca`). `check_gui_lines` PASS at commit 3 (builder).
- **The size key at the handoff.** The record names 2,217,196 (wire
  bytes 24–27). No zero tail or direct tail applies, so `exec_bytes`
  matches the row (H6).
- **The heap.** It is 2% smaller, and its peak use in play is still
  unknown. The spec already lists this in section 8 and in its reading
  table.

## 6. Notes for packaging (none blocking)

1. Add `KUI/apps/games/retail-native-cdda-s.kui`, the exact bytes
   `f49392c2…` from `out/`. Without the file, K-UI refuses Looney Tunes
   with CD music On ("C-L trial reader missing"). It does not fall back
   to the standard reader.
2. `build_s.sh` takes its label from the tree's HEAD when none is
   given. Run at any commit after `08d46058`, it labels S wrongly. A
   rebuild must pass `08d46058a9ed`. Say this in the build's amendments.
3. The README and test list:
   - The bootstrap should show `MEMORY FIT: T15108D`.
   - RAM patches must be Off. Otherwise the launch is refused with "RAM
     patches require a native game with CD music Off", not with the
     direct start's message.
   - Name S's build `08d46058a9ed` and its CRC `8EA2F36E`. These show
     on the reader line of `launch-timing.txt`.

Model and effort for the next step (packaging, the README and the test
list): Opus, medium, ultracode off.
