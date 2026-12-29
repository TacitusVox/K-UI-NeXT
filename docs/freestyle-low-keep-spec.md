<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Freestyle Scooter (PAL): keep the readers' low area (fix spec)

Status: **built and delivered, 9 December 2026, 11:49 CST. Console, same day:
route 3 shows the CD music reader's stop page; route 2 a black screen;
route 1 restarts. Shelved by the owner the same day** ([shelved.md](shelved.md)).
[Result](freestyle-low-keep-result.md).
Spec written 11:10 CST. [As built](#as-built) below.
Cause: [freestyle-scooter-reboot.md](freestyle-scooter-reboot.md).
Asked by the owner: "Fix the spec please".

## In short

- Freestyle Scooter PAL clears `8C004100`–`8C007FFF` during its own set-up.
  Every reader lives there. The next disc call jumps into zeros, and the
  console restarts with no page [program].
- The fix: the reader's stage edits one halfword of this one program before
  the game starts. The call that does the clear becomes a `nop`.
- It is a new per-game list beside the TV 60 Hz and memory-fit lists. It
  matches the exact program, checks the bytes, then edits them, all or
  nothing [code: the same rule as those lists].
- It goes into the seven readers that carry the start-up fixes today. No
  K-UI change.

## The baseline

| Part | Build | File (SHA-256 prefix) | Record |
|---|---|---|---|
| K-UI (installed) | `2ef39f4e2f3c` | | [gui-lines.json](gui-lines.json) |
| CD music reader | `36d3b303a1cd` | `d7defb965bc6` | [cdda-e1-round.md](cdda-e1-round.md) |
| `retail-native-dual` | envelope `6df3ccca1988` | `a8089509cf18` | [startup-fixes-every-reader.md](startup-fixes-every-reader.md), As built |
| `retail-native-dual-a1` | envelope `6df3ccca1988` | `aafe03ab6496` | same |
| `retail-physical` | envelope `6df3ccca1988` | `0a08c6e50871` | same |
| `retail-native-standalone` | envelope `6df3ccca1988` | `848e0346084c` | same |
| `zso-boot` | envelope `6df3ccca1988` | `e2eb2d850267` | same |
| `lzo-boot` | envelope `6df3ccca1988` | `32c6356c8938` | same |

- **The standalone may differ on the console.** The Speed Devils map build
  `51494846b661` replaced it on 7 December for one test
  ([cdda-speed-devils-ram-map-delivery.md](cdda-speed-devils-ram-map-delivery.md)).
  It is not recorded whether the owner put `848e0346084c` back. The new
  standalone is built on round 1's file either way, and replaces whichever
  is there. The ZIP's README says so.

## The behavior change

One: when the stage sees this exact program, it turns the clear's call into
a `nop` before the game runs. Every other program runs as before.

## The program and the edit [program]

- **Identity:** IP product `T40214D 50`, version `V1.000`, area `E`;
  `1ST_READ.BIN` 849,824 bytes, CRC32 `E3BBD1F1`, SHA-256
  `b93aa97ddd23016fa8b9b9d59e14792e10f38ffa36747e86b381abac4aabec9c`.
- **The routine** at `8C0A4760` (file offset `0x94760`), reached through the
  "NUCLEAR" record at `8C0DE134`:

| Address | Bytes | Instruction |
|---|---|---|
| `8C0A4762` | `06 D1` | `mov.l` → r1 = `8C0B1994` (byte fill) |
| `8C0A4766` | `06 D4` | `mov.l` → r4 = `8C004100` |
| `8C0A4768` | `00 E5` | `mov #0,r5` |
| `8C0A476A` | `05 96` | `mov.w` → r6 = `3F00` |
| **`8C0A476C`** | **`0B 41`** | **`jsr @r1`** |
| `8C0A476E` | `F3 6E` | `mov r15,r14` (delay slot) |
| `8C0A4770`–`8C0A4776` | | restore r15, pr, r14; `rts` |

- **The edit:** file offset `0x9476C`, halfword `0x410B` → `0x0009`
  (`jsr @r1` → `nop`).
  - The next instruction, `mov r15,r14`, then runs as an ordinary
    instruction. The routine restores its registers and returns as before.
  - The caller ignores r0 from this step [program, second pass].
  - The fill is never called. Nothing in `8C004000`–`8C007FFF` is written.
- **Why not the count** (`0x94778`, `0x3F00` → `0x0000`): it would work too.
  Its word is read only by the `mov.w` at `8C0A476A` [program]. But the
  call edit does not depend on how the game's fill treats a count of zero,
  and it changes code, not a constant. The call edit is the choice.
- **What the game loses:** nothing it uses. The game reads and writes that
  memory nowhere else [program, second pass]. The first 256 bytes
  (`8C004000`–`8C0040FF`) were never cleared and stay as they are.
  *Corrected 25 December 2026:* the game does write there again. It writes a
  zero to a random place in that memory at every screen refresh
  ([study](cdda-freestyle-study.md)).

## The catalog [code to write]

It copies the memory-fit catalog
([cdda-speed-devils-5b-spec.md](cdda-speed-devils-5b-spec.md);
`include/kui/game_memory_fit.h`).

- **Files:**
  - `include/kui/game_low_keep.h`: candidate, expected and apply, the same
    as `kui_game_memory_fit_candidate`, `_expected` and `_apply`.
  - `include/kui/game_low_keep_catalog.inc`: one entry, with a comment that
    names the routine, the "NUCLEAR" record and this spec.

```c
static const struct kui_game_vga_edit kui_low_keep_freestyle_pal[] = {
    {0x09476c, 0x410b, 0x0009},
};
static const struct kui_game_vga_profile kui_game_low_keep_profiles[] = {
    {"T40214D 50", "V1.000", 'E', 849824u, 0xe3bbd1f1u,
        kui_low_keep_freestyle_pal, 1, NULL, 0, NULL, 0},
};
```

- **The switch:** `KUI_GAME_LOW_KEEP`.
  - In `src/loader/stage_startup_fix_policy.h` it defaults to
    `KUI_STAGE_STARTUP_FIX_AUDITED`, like `KUI_GAME_TV60`.
  - `native_game_vga_stage.inc` defaults it to 0 when nothing set it, as
    for the other two lists.
  - `retail_stage.c` gets an `#error` when it is on without the VGA stage,
    as for the other two.
- **Identify** (`native_low_keep_identify(ip, boot)` in
  `native_game_vga_stage.inc`): called in the stage main right after the
  memory-fit identify (in the six readers, which have no memory-fit list,
  right after the TV identify). It uses `boot_crc`, the CRC of the loaded
  program before any edit. On a match it checks the expected halfword in
  the loaded copy and shows one line:
  - `LOW AREA KEPT: T40214D 50` (25 characters), or
  - `LOW AREA KEPT: NOT APPLIED - T40214D 50` (39 characters, within the
    50 the screen draws).
- **Apply:** in `kui_native_vga_handoff()`, after the VGA, TV and memory-fit
  edits. It is the VGA list's all-or-nothing apply: identity by CRC, every
  expected halfword, then the write. A refusal writes nothing.
- **No overlap:** Freestyle is in none of the VGA, TV or memory-fit lists
  [code: searched for `T40214D`].

## The readers

| Reader | Route for Freestyle | How it is built |
|---|---|---|
| `retail-physical` | Standard, Virtual VMU Off | `tools/build_startup_fixes.py` |
| `retail-native-standalone` | New (X), Virtual VMU Off, CD music Off | same |
| `retail-native-dual`, `retail-native-dual-a1` | New with Virtual VMU On | same |
| `zso-boot`, `lzo-boot` | compressed images | same |
| CD music reader | New, CD music On | the E1 recipe plus `TOY_LOW_KEEP=1` |

- **The tool** takes the fixes' files whole from the revision and adds
  their lines after fixed anchors. It must learn the new pair:
  - `FILES` gains the two new headers. A revision without them still
    builds round 1 (they are all or none).
  - The stage main's line goes after the TV line; the `#error` after the
    TV `#error`; the "already names a start-up fix" check covers
    `KUI_GAME_LOW_KEEP`.
  - `stage_facts` reports the low-keep table and identify symbols.
  - Its existing rules stay: Main's bytes first, residents, worker and
    relocation tables unchanged, the stage below `8CF00000`.
- **The CD music recipe** (`Makefile.vmu-native-toy-suite`): `TOY_LOW_KEEP
  ?= 0`, which passes `-DKUI_GAME_LOW_KEEP=0` or `=1` like `TOY_TV60`, and
  a `TOY_LOW_KEEP=1` line in the printed config. The round's build adds
  `TOY_LOW_KEEP=1` to E1's `build.sh` line
  ([evidence/cdda-e1-round/build.sh](evidence/cdda-e1-round/build.sh)).
- **Not covered:** `retail-boot` (Standard with Virtual VMU On) has no
  start-up fixes and no list. GD Play is not covered. Freestyle still
  restarts on those two.

## Commits (one behavior change each)

1. **The tool** learns the low-keep files and lines. No reader byte.
2. **The list** with its default and the CD music switch, and its host test
   (`tests/test_game_low_keep.py` and `.c`, `make test-game-low-keep`).
   This is the behavior change.
3. Evidence, then the delivery record: separate docs commits.

## The checks (the spec's list; nothing more without asking)

1. **Baseline.** At the commit before 2, the tool gives round 1's six files
   byte for byte, and E1's `build.sh` gives `36d3b303a1cd` byte for byte.
2. **Host test, synthetic:** the match needs every identity field; any
   wrong field, size or CRC gives no match; a wrong expected halfword
   gives NOT APPLIED and writes nothing; the line widths.
3. **Host test, the original program** (passed as an argument, never
   committed): it matches; the edit changes exactly the halfword at
   `0x9476C`, from `0x410B` to `0x0009`; nothing else differs.
4. **The game's own routine on the SH model** (the `SH` class of
   `tests/test_vmu_native_heap_execution.py`, as the heap checks use it):
   run `8C0A4760` from the original and from the edited program.
   - Original: 16,128 bytes written at `8C004100`–`8C007FFF`.
   - Edited: no write in `8C004000`–`8C007FFF`; its only writes are its
     two stack pushes; it returns to the caller's address with r14, r15
     and pr as they were.
5. **Linked checks** in each of the seven readers: the list and the
   identify are linked; the handoff applies VGA, TV, memory fit (CD music
   reader only), then low keep; the stage main's order is CRC, clear, VGA,
   TV, memory fit, low keep; the packaged stage is the linked stage.
6. **Play-time parts unchanged:** residents, worker and relocation tables
   are the same bytes as the baseline, for all seven. The stage ends below
   `8CF00000` and within its recipe's own limit.
7. **Admission:** the installed K-UI `2ef39f4e2f3c`'s own admission
   functions admit each new file on its route, with the baseline file's
   answers (`tests/test_startup_fixes_admission.py` and E1's check).
8. `make test-game-vga`, `make test-game-tv60`, `make test-game-low-keep`.
9. `python3 tools/check_gui_lines.py --installed-has 2ef39f4e2f3c…`.
10. **One independent read** of commits 1 and 2 and the checks' output.

## Delivery

A module-only manual-copy ZIP. No K-UI, no KUP.

- `KUI/apps/games/`: the seven new files, at their usual paths.
- `CONTROL/KUI/apps/games/`: the seven baseline files, to put back.
- `README.txt`: confirm the Diagnostics first line shows `2ef39f4e2f3c`
  first; the standalone note above; how to put CONTROL back.
- `INVENTORY.json`, `SHA256SUMS.txt`: every file's build, bytes, SHA-256
  and CRC32.
- Name: `KUI-Freestyle-Low-Keep-<date>-<time>-CST-<build>.zip`.

## The console test

Freestyle Scooter PAL, first launch, on three routes:

| # | Route | Expected |
|---|---|---|
| 1 | Standard, Virtual VMU Off, CD music Off | `LOW AREA KEPT: T40214D 50`, then the game: title, menu, one run |
| 2 | New (X), Virtual VMU Off, CD music Off | the same |
| 3 | New (X), Virtual VMU Off, CD music On | the same, with the game's music |

- **A control on each route:** one game that already plays on that route,
  first launch only. It shows no `LOW AREA KEPT` line and plays as before.
- **What to note:** the line, whether the game reaches play, whether it
  restarts later, the picture (50 or 60 Hz), and route 3's music.
- **Not tested on the console:** the dual readers and zso/lzo. Their
  evidence is checks 5 to 7.

## Cost

- **Build round:** two small code commits, the checks above, one
  independent read, package and record. Recommendation: the session model
  (Opus), high effort; packaging and records at medium. Ultracode off.
- **Console:** three Freestyle launches and three controls.

## Not known

- **Whether anything else stops this game under K-UI** once the clear is
  skipped. Only a console run answers that.
- **The picture.** On the owner's US console the game picks 60 Hz from the
  region [program]. Whether this PAL program runs well that way is not
  known.
- **Other games that clear the low area:** swept on 9 December
  ([low-area-sweep.md](low-area-sweep.md)). Rush 2049 (three programs)
  clears it too, and the 13 Shenmue programs run their own code there.
  Neither can be fixed with one skipped instruction, so this list stays a
  one-game list.

## As built

Asked by the owner: "Do the build please". Checks as run:
[evidence/freestyle-low-keep-2026-12-09/checks.txt](evidence/freestyle-low-keep-2026-12-09/checks.txt).

**Commits**
- `2a9f66da`: the tool learns the two files and lines. No reader byte.
- `116aa23527c4`: the list, its default, the CD music switch and the host
  test. This is the build of every new file.
- `54d5b49c`: tests only. `tests/test_stage_low_keep.py` (check 5). The
  TV and memory-fit linked checks count one more edit when the list is
  linked. The round-1 reader check finds the program's CRC call by its
  result going into `boot_crc`: in lzo-boot the call's register is loaded
  on another path, so the old lookup named the wrong function [code].
- Evidence: `0106a46b` (checks 1–9) and `8a71bf6f` (check 10, package files).

**The files** (build `116aa23527c4`)

| Reader | SHA-256 | Bytes | Payload CRC | Replaces |
|---|---|---|---|---|
| `retail-physical` | `bfc271627d22…` | 102,716 | `EDCD8F83` | `0a08c6e50871` |
| `retail-native-standalone` | `108f52509a63…` | 74,476 | `BECA2782` | `848e0346084c` |
| `retail-native-dual` | `2c69b5987646…` | 315,348 | `09526B2C` | `a8089509cf18` |
| `retail-native-dual-a1` | `d5a0aca13c93…` | 315,380 | `204979BB` | `aafe03ab6496` |
| `zso-boot` | `da17b06684fc…` | 63,964 | `F4D40562` | `e2eb2d850267` |
| `lzo-boot` | `918719f6f4f2…` | 64,736 | `77E1ADE5` | `32c6356c8938` |
| `retail-native-cdda` | `43bc1b89ed69…` | 363,232 | `CFA8F7E1` | `d7defb965bc6` |

Full hashes: the package's INVENTORY.json
([package-INVENTORY.json](evidence/freestyle-low-keep-2026-12-09/package-INVENTORY.json)).

**The checks**
1. At commit 1 the tool gives round 1's six payloads (CRC and size). The
   whole files differ only in bytes `0x28`–`0x3F`, the envelope's build
   label and header check: the tool labels a file with its revision. The
   E1 recipe gives `d7defb965bc6` byte for byte [program].
2. and 3. The host test passes, synthetic and on the owner's program:
   exactly the halfword at `0x9476C` changes, `0x410B` → `0x0009` [program].
4. On the heap checks' SH model, the original `8C0A4760` zeroes 16,128
   bytes at `8C004100`–`8C007FFF`; the edited one writes only its two
   stack pushes and returns with r8–r14, r15 and pr kept. The model needed
   a few more opcodes (byte stores, `dt` and the like) and a tenfold
   instruction bound for this run [program].
5. All seven: the list and identify are linked, the stage main's order is
   CRC, clear, VGA, TV, (memory fit), low keep; the handoff applies in the
   same order; the module carries the linked stage once [code].
6. The six readers' residents, worker and relocation files are round 1's
   bytes. The CD music reader's are the control's bytes with the build
   label `36d3b303a1cd` → `116aa23527c4` put in, and the worker relocation
   header's hash of that worker; its relocation entries are equal. In
   every module only the stage grew (about 470 bytes), plus the envelope
   and the boot block's two stage-length words. Stage ends: `8CE3A2C8`
   to `8CED4E88`, all below `8CF00000` [code].
7. K-UI `2ef39f4e2f3c`'s own admission functions give each of the six
   the same answers as round 1's files; the CD music route check passes
   with the new reader [code].
8. `make test-game-vga`, `test-game-tv60`, `test-game-low-keep` pass.
9. `check_gui_lines --installed-has 2ef39f4e2f3c…` passes. No K-UI change
   is needed.
10. One independent read: no defects. Its risks and nits are in
    checks.txt.

**Not measured:** the CD music recipe with `TOY_LOW_KEEP` unset was not
rebuilt at commit 2. The source supports unchanged bytes (everything
added is preprocessed out at 0) [inference]. Nothing has run on the
console.

**Delivered:** `KUI-Freestyle-Low-Keep-09DEC2026-1149-CST-116aa23527c4.zip`,
1,507,100 bytes, SHA-256
`0125af81ce6251eaccb29daaddccaf5298c7ea1d518b68a900f95a31c293c59e`.
Module-only: seven readers, the seven files they replace in `CONTROL/`,
README, INVENTORY.json, SHA256SUMS.txt. No K-UI, no KUP. Controls on the
console: Kanon on routes 1 and 2, Ms. Pac-Man Maze Madness (US) on route 3.
