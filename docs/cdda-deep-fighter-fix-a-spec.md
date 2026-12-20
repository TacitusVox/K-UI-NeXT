<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Spec: Deep Fighter fix A, the disc check leaves the disc's header

Written 19 December 2026, about 22:30 CST (20 December UTC), from
[the RET diagnosis](cdda-deep-fighter-ret-diagnosis.md), its option A.
The owner approved this step at Opus, high effort. Docs and host reads
only: **not built, not run on a console.** Evidence:
[evidence/cdda-deep-fighter-fix-a-spec-2026-12-19](evidence/cdda-deep-fighter-fix-a-spec-2026-12-19/README.md).
For a build at high effort.

Tags: [program] read in the owner's programs (addresses and short facts
only); [code] this repository's source or a module's bytes; [record] an
earlier K-UI document or the Windows CE review; [console] the owner's run;
[count] computed on the host (a scan, a count or a host model run);
[inference] reasoning, not a reading; [design] a choice made here.

## In short

- **The change** [design]. In the standalone New reader only, the low
  resident's answer to BIOS system function 2 also copies the 256 bytes at
  `8C008000` (the booted disc's IP header, which K-UI's stage loaded) to
  `8C008100`, as the BIOS leaves the current disc's header there. It copies
  only if `8C008000` still starts with `SEGA`; otherwise it writes nothing,
  as today. It still answers 0. One new switch,
  `KUI_RETAIL_NATIVE_DISC_HEADER`, off everywhere else.
- **Why it should work** [count]. In the diagnosis's host model with this
  exact answer (256 bytes, K-UI's edit of IP byte `0xFC` included), all
  four Deep Fighter programs pass their disc 1 check, and the start goes on
  to the same model stop as with Flycast's answer. Two mutations fail.
- **The base** [console, code]. The owner's installed standalone is Main's
  VGA build `5032d31d211d` (payload CRC-32 `C3E5A00E`, 72,784 bytes). Those
  bytes are in this repository, at
  `resources/distribution/apps/games/retail-native-standalone.kui`. The new
  file is that reader replayed from its recorded source with only this
  change. This corrects the diagnosis, which said the bytes were not here.
- **Room** [count]. The installed resident can grow by 48 bytes before its
  `.bss` meets the guarded stack. The new code is about 38 to 40 bytes.
- **Reach** [count]. 413 of 426 programs have a function 2 routine; 25 name
  it in their code. Only the SDK's header parse and its accessor name
  `8C008100`, in 48 programs. No program names `8C008100`–`81FF` for
  anything else.
- **No K-UI change.** A module-only round against the installed K-UI
  (`8132389774cc` in `docs/gui-lines.json`).
- **Console** (section 9): Deep Fighter disc 1 (226), one launch. One
  control: Speed Devils (US), which played on the installed standalone with
  CD music Off on 7 December. Chosen for the moved resident layout.
- **Estimate**: one build at high effort, one console round, 0 or 1 fix
  round. High odds that the RET page goes; unknown how far the game plays.

## 1. Baseline and scope

- **The reader that changes:** `KUI/apps/games/retail-native-standalone.kui`,
  the standalone New reader. The owner's card holds `5032d31d211d`
  [console: `evidence/cdda-combined-19dec/console-2026-12-19/launch-timing.txt`,
  `source_module_build: 5032d31d211d`, `metric.module_crc32: 0xC3E5A00E`,
  `metric.module_bytes: 72784`]. Until B1 Part B ends, the slot holds the
  map build `51494846b661` instead [record: `cdda-b1-map-round.md`].
- **What `5032d31d211d` is** [code]. `tools/build_vga_sd.py` made it: the
  standalone's recorded source `bcbd183b` (screen label `e5af01888606`),
  with only Main's VGA stage lines from `5032d31d` added. Its envelope build
  is `5032d31d211d`; its pages print `BUILD E5AF01888606`
  ([startup-fixes-every-reader.md](startup-fixes-every-reader.md), the
  readers table). The repository's copy has payload 72,784 bytes and
  payload CRC-32 `C3E5A00E` (`tools/runtime_package.py verify`), the
  console's values.
- **Accepted status** [record]. `accepted-progress.md` holds no separate
  acceptance of the standalone. It is Main's production file and the
  owner's working one. Speed Devils (US) played on it with CD music Off
  on 7 December [console: `cdda-speed-devils-ram-map.md`, "It does work
  with CD Music off"; the owner later said Background New (X)].
- **In scope:** the low resident's function 2 answer (`src/loader/retail_resident.S`),
  its switch and guards (`include/kui/retail_native_disc.h`), the
  standalone recipe's flag (`Makefile.native-standalone-general`), one
  replay tool, host tests.
- **Not in scope:** K-UI; every other reader; disc 2 and disc swaps; menus,
  start-up, branding, the updater; SCI2 (the reader stays on the old SCI
  driver, as AGENTS.md's SD-driver rule requires).
- **By the owner's standing requests:** step 0 and the checks in section 7,
  and no more. One independent read. One launch per game. At most two
  controls.

## 2. What the BIOS writes (question 1)

| Question | Answer | Source |
|---|---|---|
| Which bytes | The current disc's IP.BIN from its first byte: the 256-byte header ("SEGA SEGAKATANA", device "GD-ROM1/2", area, product at `+0x40`, title to `+0xFF`) | [record] Flycast reads from `base_fad`, the data session's first sector, where IP.BIN starts; [program] the game parses "N/M" at `+0x2B` and the product at `+0x40` |
| Where | From `8C008100` | [record] both sources |
| How much | At least 256 bytes. Windows CE reads 256. Flycast writes 7 sectors (14,336 bytes, to `8C00B8FF`). The ROM's extent is not known | [record: `windows-ce-polling-review-2026-10-02.md`]; [count: `outputs/flycast-case2.txt`, line 383] |
| When | On each call that answers 0 (a disc present). Flycast writes nothing and answers -1 with no disc or the lid open | [count: `flycast-case2.txt`, lines 374-386] |
| Cached or not | Flycast writes memory directly (`GetMemPtr`), with no cache. What the ROM does is not known. Deep Fighter purges the operand cache before the call (`jsr` to `8C188588` in its function 2 routine `8C183148`) and reads the header through the cache after it. A caller that purges first expects memory to change under the cache | [record], [program], [inference] |
| Return | 0: the same disc. Deep Fighter loops while the answer is negative (busy) and fails its check when it is positive (changed). Windows CE retries a negative answer and clears its copy on a positive one | [program: diagnosis 4], [record] |
| Byte `+0xFC` | The ROM reads the disc, so `8C0081FC` gets the disc's byte. K-UI's stage clears bit `0x20` of its RAM copy at `8C0080FC` before bootstrap 2 | [inference]; [code: `src/loader/retail_stage.c:1869-1874`] |

Uncertain, and flagged: the ROM's write extent, whether it writes on a
non-zero answer, and how it writes (DMA, CPU, cached or not). The Flycast
file is a high-level model, not a ROM trace [record]. The game needs only
`0x4A` bytes [program].

## 3. The design (question 2)

### 3.1 Where the 256 bytes come from

[design] From `8C008000` at the moment of the call. The alternatives do not
fit:
- **A saved copy** needs 256 bytes. The resident has 48 bytes of room in
  all (3.5). Everything above `8C008000` belongs to the game.
- **A fresh read from the image** would enter the reader's GD service from
  inside a BIOS call. That is a new mechanism, and far larger.

Why `8C008000` is the right source:
- The stage reads the image's 16 IP sectors there unchanged, checks their
  CRC, and leaves them in place ("The owner's IP metadata/TOC stay in place
  throughout") [code: `retail_stage.c:304`, `:1737-1740`]. The image is the
  booted disc, so its header is the current disc's header [inference].
- Deep Fighter itself treats `8C008000` as the boot header: it has a twin
  parse of it, and an accessor that returns both addresses [program:
  diagnosis 4].
- In the model, the copy from `8C008000` at the call passes the check on
  all four discs (3.6) [count].
- **The guard.** If `8C008000` no longer starts with `SEGA` (the word
  `0x41474553`), the game has reused the area. Then the answer writes
  nothing and returns 0: today's behaviour [design].

Differences from a console that remain [inference]:
- `8C0081FC` gets bit `0x20` cleared (K-UI's edit of byte `0xFC`). The
  game's parse ends at `+0x4A`.
- A game that wrote into `8C008004`–`80FF` before the call gets its own
  bytes copied. 392 programs name addresses in `8C008000`–`80FF`, almost
  all the IP's boot-info bytes (`8C0080F0`, `FC`, `FD`, `FE`) and the
  header's start [count: `corpus-fn2-window.txt`, values line]. Reads and
  writes are not told apart [count limit].

### 3.2 How much

[design] 256 bytes, `8C008100`–`8C0081FF`:
- Windows CE reads exactly these [record]; Deep Fighter needs `0x4A`
  [program].
- No K-UI part of the standalone lies there: the low resident and its
  stack end at `8C008000` [code: `retail_resident_async_low.ld`].
- Beyond `8C008200` lie the IP's bootstrap (271 programs name
  `8C008300`, the bootstrap entry, in their restart code [count]) and, in
  other readers, K-UI's legacy resident at `8C008300` [code:
  `retail_loader_layout.h`]. Flycast's 7 sectors would overwrite both. Not
  copied.

### 3.3 Cache

[design] Read the source and write the header through P1 (cached), and
write back each stored line with `ocbwb`. Memory and cache then hold the
same bytes whether the operand cache is write-through or copy-back. A
reader through P1 or P2 sees the header [inference: SH-4 `ocbwb` writes a
dirty line back and keeps it valid]. The game's own purge before the call
stays harmless. Cost: one instruction in the loop.

### 3.4 The code

[design] In `kui_retail_menu_hook` (`retail_resident.S:626`), inside the
`#elif KUI_RETAIL_NATIVE_DISC_CHECK` branch (`:643`), in its
no-session-controls arm, before `rts; mov #0,r0`:

```asm
#if KUI_RETAIL_NATIVE_DISC_HEADER
    /* docs/cdda-deep-fighter-fix-a-spec.md 3: after a zero answer the BIOS
     * leaves the current disc's 256-byte header at 8C008100. The image is
     * the booted disc: copy the header the stage loaded at 8C008000 while
     * it still starts "SEGA", else write nothing. P1 stores, each written
     * back (ocbwb) for an uncached reader. R0-R3 and T are the caller's. */
    mov.l .Ldisc_boot_header,r1
    mov.l @r1,r2
    mov.l .Ldisc_magic,r0
    cmp/eq r0,r2
    bf .Ldisc_header_done
    mov.l .Ldisc_current_header,r2
    mov #64,r3
.Ldisc_header_copy:
    mov.l @r1+,r0
    mov.l r0,@r2
    ocbwb @r2
    dt r3
    bf/s .Ldisc_header_copy
    add #4,r2
.Ldisc_header_done:
#endif
    rts
    mov #0,r0
```

with three words in the existing pool after `.Lmenu_original` (`:685`),
under the same `#if`: `.Ldisc_boot_header: .long 0x8c008000`,
`.Ldisc_current_header: .long 0x8c008100`, `.Ldisc_magic: .long 0x41474553`.

- **Registers** [inference]: R0 to R3 and T change. They are
  caller-saved in the SH C ABI, and the BIOS's own answer may change them.
  Deep Fighter reaches the vector by a tail jump from a C routine
  (`8C183148`: `jmp @r0` with `lds.l @r15+,pr` in the delay slot)
  [program]. R4 to R15, PR, MACH, MACL and the stack are untouched.
- **No stack, no resident state, no masking.** The copy touches only
  `8C008000`–`8C0081FF`. The resident's interrupt path runs on its own
  stack and does not touch that range [code: the low resident's sources;
  the build's independent read confirms].
- The function 1 stop, the forward for other functions, the CE path and
  the session-controls path are unchanged.

### 3.5 Room

[count: `outputs/room.txt`] The installed resident (the 7 December build
of the same recipe; the installed module embeds it byte for byte apart
apart from 11 bytes inside its build label):

| | Address |
|---|---|
| `kui_retail_menu_hook` | `8C006DA8` |
| Image end (`.text`, `.rodata`, `.data`) | `8C006FF0` |
| `.bss` (32-byte aligned) | `8C007000`–`8C007E80` |
| Guarded stack | `8C007EA0`–`8C008000` |

- The image can grow by 48 bytes: `.bss` then starts at `8C007020` and ends
  at `8C007EA0`, the stack's bottom. 49 bytes would not link (the linker
  script's assert).
- The code above is 13 instructions (26 bytes) and 12 bytes of pool, plus
  up to 2 bytes of alignment: 38 to 40 bytes [estimate]. `.bss` moves by
  32 bytes and ends exactly at the stack's bottom, as in the map build that
  ran on the console [record: `cdda-speed-devils-ram-map-delivery.md`].
- **Stop rule:** if the resident does not link, or the image grows by more
  than 48 bytes, stop and ask. Do not remove other code to make room.

This corrects a detail of the diagnosis: `.bss` ending at `8C007EA0` is
the map build's layout. The installed resident's ends at `8C007E80`.

### 3.6 The model with this answer

[count: `outputs/model-fix-a.txt`] The diagnosis's model, with K-UI's edit
of IP byte `0xFC` and fix A's answer (256 bytes from `8C008000` when it
starts `SEGA`, answer 0):
- **The check alone:** disc 1 returns 1 and disc 2 returns 0 on all four
  programs (226, 228, 230, 232), as the diagnosis's BIOS answer gives.
- **Mutations:** copying from `8C008004`, or the guard seeing no `SEGA`,
  gives 0 for disc 1 on all four: the check fails as today.
- **The start from the entry** (the diagnosis's three skips): start-up
  init, the check for disc 1, one parse, no second check, no function 1.
  Each run ends at the same step as the diagnosis's BIOS-answer run
  (`7642765` for 226 and 230, `7642805` for 228, `7642802` for 232), at a
  jump through a made-up value: a model limit.

### 3.7 The switch and the guards

[design] In `include/kui/retail_native_disc.h`:

```c
/* docs/cdda-deep-fighter-fix-a-spec.md: the function 2 answer also leaves
 * the booted disc's header at 8C008100. Standalone reader only for now. */
#ifndef KUI_RETAIL_NATIVE_DISC_HEADER
#define KUI_RETAIL_NATIVE_DISC_HEADER 0
#endif
#if KUI_RETAIL_NATIVE_DISC_HEADER != 0 && KUI_RETAIL_NATIVE_DISC_HEADER != 1
#error "KUI_RETAIL_NATIVE_DISC_HEADER must be 0 or 1"
#endif
#if KUI_RETAIL_NATIVE_DISC_HEADER && (!KUI_RETAIL_NATIVE_DISC_CHECK || \
    !KUI_RETAIL_LOW_RESIDENT || !defined(KUI_NATIVE_STANDALONE_READER) || \
    defined(KUI_RETAIL_CE) || KUI_NATIVE_SESSION_CONTROLS || \
    KUI_SMASH_NATIVE_MENU || KUI_SMASH_CE_CHILD || KUI_VC2_VMU_LATE)
#error "The disc header answer is for the standalone native reader only"
#endif
```

(The builder writes the undefined-macro tests in the form the file's
existing guards use; `-Wundef` is not on.)

- `Makefile.native-standalone-general`: `STANDALONE_DISC_HEADER ?= 0`. With
  1 it adds `-DKUI_RETAIL_NATIVE_DISC_HEADER=1` to `FLAGS` (so the config
  stamp rebuilds); any other value is an error. A comment names this spec.
- The header is included only by `retail_resident.S` [code: grep]. With
  the switch off, every line commit 1 adds to the `.S` sits inside
  `#if KUI_RETAIL_NATIVE_DISC_HEADER`, so every recipe preprocesses it as
  today (check H3).

## 4. Which readers (question 3)

| Reader or route | This round | Why |
|---|---|---|
| Standalone New (`retail-native-standalone.kui`) | **Gets the switch** | Deep Fighter runs there with Background New, CD music Off, Virtual VMU Off: the console page printed the standalone's build [console]. The older route record gives it the standalone under Legacy (Y) too [record: `games.json`, `route_gui_4d4dcff77494`] |
| Combined module (`retail-native-dual.kui`, `-a1`) | No; later if a game needs it | K-UI did not give Deep Fighter to it [console]. Its room is not measured |
| CD music readers (standard, kits, S, CART, Expendable) | No; later if a game needs it | Deep Fighter is refused for CD music (no heap initializer slot) [record: the diagnosis, as cited there]. The CD music programs that call function 2 pass today (Dave Mirra under A1) [record] |
| Standard (`retail-boot.kui`, `retail-physical.kui`) | No; later | Deep Fighter has no run there. `retail-boot.kui` is admitted only by exact bytes, so a change needs a K-UI binding [record: `startup-fixes-every-reader.md`] |
| Smash native menu, menu and return loaders | **Never** (`#error`) | They keep K-UI code at `8C008100`/`AC008100` [code: `smash_native_menu_resident.ld:34`, `smash_menu_return_loader.c:63`, `include/kui/smash_menu_loader.h:8`] |
| Virtua Cop 2 CE late route | **Never** (`#error`) | Raw code at `AC008100` [code: `retail_resident_vc2_late.ld:53`] |
| Windows CE readers | **Never** (`#error`) | They answer function 2 through their own entry (source 4) [code: `retail_resident.S:634-642`] |
| Session-controls reader | **Never** (`#error`) | It models a changed disc, whose header K-UI does not have [code] |

**Readers that must keep their bytes** (switch off), and how:
- The accepted and delivered CD music readers, by L1's list: standard
  `78b9fec622e6`, Expendable `1ad3ccc4bb61`, CART `be05b52800ec`, kits C
  `03257f9f6577`, D `1926a68fb9b8`, F `0ccfad3329b7`, G `b3ece7eaa825`, H
  `b945d92b2d6a`, I `3a739b73687d`, J `f9f17ea86b5e`, L `c40c5bbee67a`,
  V′ `639839a7adba`; delivered M `914a28b493c2` and S `08d46058a9ed`;
  superseded V `eefb4ae97ab7` [record:
  `evidence/cdda-looney-tunes-l1-build/reader-builds-c3.txt`]. Check H1.
- The installed CD music reader `2169b7ca8619`, the installed dual
  `f8807cb16561`, the Test 84 dual `4abc63b0cc58`, the physical root and the
  24 Windows CE recipes. Check H2.
- The standalone itself with the switch off: the replay gives the
  installed `0b657f02…` exactly. Checks S0.2 and H4.
- Every other recipe that assembles `retail_resident.S`: preprocessing
  equal. Check H3.
- **The reader-inputs fingerprint** moves (the `.S`, the header and the
  recipe are reader inputs; today `cee213c4742da0ea1908f6c3fd2b19f8425f2bdd4424e0632e1d8bd70b6a410f`
  at `2c55d024`). It is pinned in commit 1b only after H1 to H3 pass.

## 5. Reach in the corpus (question 4)

[count: `outputs/corpus-fn2-window.txt`, `outputs/corpus-fn2-named.txt`;
426 of 426 programs matched the corpus record]

| Count | Programs |
|---|---:|
| Have a function 2 routine (a load of `8C0000E0` with R4 = 2) | 413 |
| Name that routine in their code (round 3's scan: loads, branches, table words) | 25 |
| Name `8C008100` at all | 48 |
| Name `8C008100`–`81FF` other than in the SDK's header parse or its accessor | **0** |
| Name an address in `8C008200`–`8C00B8FF` | 276 (271 of them `8C008300`) |

- **The 25** that name their function 2 routine: Alone in the Dark ×3
  (040, 042, 046), Sakatsuku Tokudaigo 1 and 2 (1033, 1035), Seventh Cross
  (1108), Vanishing Point ×2 (1395, 1396), Dave Mirra ×2 (206, 207), Deep
  Fighter ×4, Dragonriders ×2 (283, 284), Grandia II ×2 (512, 515), The
  Grinch ×2 (522, 523), J-League Pro Soccer Club Maker (596), Sakatsuku
  File Download (597), NBA Showtime PAL (780), Piacarrot 2.5 (881) and
  Ready 2 Rumble (968). Only in these can the new answer run [inference;
  a computed call is not seen].
- **The 48** that name `8C008100` all do so in the SDK's header parse and
  its accessor. 44 use the diagnosis's parse shape; 4 (Shenmue 2 ×2, Ys
  Game Works, Piacarrot 2.5) use a twin-call form with the same two
  addresses [count; program: 881 at `8C0132F4`/`8C01330E` and
  `8C013418`]. **So no program keeps its own data at `8C008100`–`81FF`.**
- **Programs that call function 2 but never read the header** (the 25
  less the 13 that also name `8C008100`: Seventh Cross, Vanishing Point ×2,
  The Grinch ×2, NBA Showtime PAL, Ready 2 Rumble): the write lands on
  bytes they never name. On a console the BIOS writes there too [record].
  So the write cannot break them by what they name [count, inference].
- **Programs that read the header after the call** (both lists): Deep
  Fighter, Alone in the Dark, Dave Mirra, Dragonriders, Sakatsuku 1 and 2,
  J-League, Sakatsuku File Download, Grandia II and Piacarrot 2.5. Only
  Deep Fighter's and Alone in the Dark's parse use has a caller found
  [record: the diagnosis 11]. They now see what a console shows them
  [inference].
- **On the standalone route**, the older route record gives 22 of the 25
  the standalone (all but Grandia II ×2 and NBA Showtime PAL) [record:
  `route_gui_4d4dcff77494`, November]. Which of them the current K-UI
  sends there is not counted; K-UI does not change, so it does not move.
- **The 13 B1 programs**: only Deep Fighter names its function 2 routine.
  The other nine (1147, 1322, 1324, 239, 1358, 1359, 1314, 1393, 449) do
  not; for them only the resident's layout changes [count].

## 6. K-UI and the file's base (question 5)

- **No K-UI change** [code, design]. K-UI picks the standalone by route and
  admits it by its capability record, not by exact bytes [record:
  `startup-fixes-every-reader.md`, the readers table]. The record does not
  change. The map build, whose resident layout differs, was admitted and
  ran [console: B1 parts 1 and 2].
- **The installed K-UI** is `8132389774cc` [record: `docs/gui-lines.json`,
  `installed`]. Module-only delivery: `python3 tools/check_gui_lines.py
  --installed-has 5032d31d211d56389ed2c845f7a8663cf79aae63` (the K-UI
  change the standalone's admission needs, as the start-up fixes round
  used) [record].
- **The base: the installed file, `5032d31d211d`** [design]. So the new
  file is the owner's working standalone plus this one change. Not the
  current source's standalone recipe: at current source that recipe gives
  the start-up fixes round's stage (`6df3ccca1988`, with the leftover
  clear and the TV catalog) [record: `cdda-speed-devils-ram-map-delivery.md`,
  "rebuilds the installed resident (`240fdcbd…`) and stage (`e7ae3e48…`)"],
  which would add two more changes.
- **How it is built** [design]: a new tool (commit 2), on the pattern of
  `tools/build_vga_sd.py`'s standalone group:
  1. a temporary detached worktree at `bcbd183b`, `.deps` linked;
  2. `build_vga_sd.source_update(tree, 5032d31d…, False)`: Main's VGA
     stage lines;
  3. build `Makefile.native-standalone-general` with
     `BUILD_ID=e5af01888606`; the envelope with build `5032d31d211d` must
     equal `resources/distribution/apps/games/retail-native-standalone.kui`
     (`0b657f02…`) exactly, else stop;
  4. apply commit 1's diff of `include/kui/retail_native_disc.h`,
     `src/loader/retail_resident.S` and `Makefile.native-standalone-general`
     with `git apply` (no fuzz). These files' hook region, header and recipe
     are identical at `bcbd183b` and today [code: `git diff --stat
     bcbd183b HEAD`];
  5. build again with `STANDALONE_DISC_HEADER=1` and
     `BUILD_ID=<label>`; envelope with the same label;
  6. write the module, both stage and resident binaries, and a JSON
     record: base and new SHA-256, payload CRC, room, the symbols that
     moved.
- **The label** is commit 2's 12-character hash, as V′'s was its recipe
  commit [record: the Viva build]. The pages then show it, and
  `launch-timing.txt` names it.
- **VGA**: the base carries Main's VGA stage; Main's VGA catalog
  (`game_vga*.inc`) has not changed since `5032d31d` [code: `git diff
  --stat 5032d31d HEAD`]. So this reader keeps the installed VGA
  behaviour. The TV catalog and memory-fit additions since then are
  behind switches the standalone does not set.

## 7. Commits and host checks (question 6)

**Step 0** (host, before commit 1). Stop and ask if any differs.
- S0.1 Verify remote Main's head; merge it if it moved. Run
  `python3 tools/check_gui_lines.py --installed-has 5032d31d211d56389ed2c845f7a8663cf79aae63`.
- S0.2 The replay (steps 1 to 3 of section 6) gives `0b657f02…` exactly.
- S0.3 This spec's `rerun.sh` gives the same five outputs (`SHA256SUMS`).
- S0.4 `room.py` on the replay tree's resident gives `room.txt`'s layout.

**Commits.** One behaviour change in one source commit:
1. **Fix A:** the header's switch and guards (3.7), the hook (3.4), the
   recipe flag, and the host tests below. Default off.
2. 1b. **The reader-inputs pin** (`config/distribution.json`), after H1 to
   H3 pass. No source change.
3. **The replay tool** (section 6). Its commit is the label.

Then the evidence and the delivery record in docs-only commits.
`docs/gui-lines.json` does not change: no K-UI is delivered.

**Host tests in commit 1** [design]:
- A linked test of `kui_retail_menu_hook`, run with `tests/sh4_mini.py` on
  the switch-on resident (`resident-sci.elf`), from a new target in
  `Makefile.native-standalone-general`:
  - R4 = 2, `8C008000` holding a made-up header that starts `SEGA` and
    `8C008100` holding `TOC1`: R0 = 0, the return goes to PR,
    `8C008100`–`81FF` equal `8C008000`–`80FF`, no other RAM byte changes,
    R4 to R15 unchanged, and `ocbwb` covers each of the 8 written lines.
  - R4 = 2 with `8C008000` not starting `SEGA`: R0 = 0, no RAM change, no
    cache operation.
  - R4 = 1: it reaches the stop path, as today. R4 = 0, 3 and 4: it jumps
    through `kui_retail_original_menu`, as today.
- The guards: preprocessing the `.S` with the switch and each excluded
  macro (no disc check, no low resident, no standalone, CE, session
  controls, Smash native menu, Smash CE child, VC2 late) stops with the
  `#error`.
- Known failures at the base must fail the same way; no other test may
  fail.

**Checks for the build.** These and no more.

| # | Check | Command or method | Pass |
|---|---|---|---|
| H1 | CD music readers unchanged | `VPRIME=639839a7adba bash docs/evidence/cdda-looney-tunes-round-a-2026-12-19/build-checks/build_readers.sh WT LOGDIR`, plus S by `docs/evidence/cdda-looney-tunes-l1-build/build_s.sh`, at commits 1 and 2, from empty build folders | All 15 equal `reader-builds-c3.txt` |
| H2 | Installed non-CD readers unchanged | `SCRATCH=DIR bash docs/evidence/cdda-f1-round-1/readers.sh <base> <commit 1> fixa` | BEFORE and AFTER equal for each |
| H3 | Every recipe preprocesses the `.S` as before | As L1's `scripts/pp_compare_s.sh`: `retail_resident.S` with `-E` and each build's own flags (from H1's and H2's make logs, the standalone, DOA2 pilot, Smash native menu and VC2 CE recipes), base against commit 1, line markers aside. Sensitivity: the standalone's flags plus the switch must differ | All equal; the sensitivity line differs |
| H4 | The new file | The tool (commit 2). Switch off: `0b657f02…`. Switch on: only `resident-sci.bin`, `stage.bin` and the envelope differ; list the moved symbols | As stated |
| H5 | The linked hook | Commit 1's linked test on H4's resident | All cases pass |
| H6 | Room | `room.py` on H4's resident | Growth ≤ 48 bytes; `.bss` end ≤ `8C007EA0` (3.5's stop rule) |
| H7 | The model | `model_fix_a.py` rerun | Equals `outputs/model-fix-a.txt` |
| H8 | Mutations (two, named) | In scratch: the copy's source `+4`, and the guard's branch removed; run H5 | H5 fails for each |
| H9 | VGA | `make test-game-vga`; `tools/check_native_test_vga.py` on the new module | Handoff, catalog and packaged stage pass |
| H10 | K-UI admits it | `docs/evidence/cdda-b1-map-round/admission.py` with `--gui 8132389774cc`, the new file against `0b657f02…`, as L1's H15 | Both admitted on the standalone route with the same answers (`standalone=1 layout=1 map_slots=128 emulation_on=1`, the rest 0) |
| H11 | Reader inputs | `PYTHONPATH=tools python3 tools/stage_distribution.py --print-reader-inputs` at each commit; `tests/test_stage_distribution.py`, `tests/test_nightly.py` | Pinned at 1b; tests pass |

H10 is the production admission path on the actual packaged bytes, as
AGENTS.md asks before a release.

## 8. Independent read and packaging

- **One independent read** (Opus, high) of commits 1 and 2 and H1 to H11:
  the hook against 3.4, the guards, that the copy cannot run in an excluded
  reader, the cache choice, the replay's fidelity to the installed file.
- **Packaging** (Opus, medium). A manual-copy ZIP, by AGENTS.md's
  delivery rule: `KUI-Deep-Fighter-Fix-A-<DDMONYYYY>-<HHMM>-CST-<label>.zip`
  (America/Chicago time):
  - `KUI/apps/games/retail-native-standalone.kui`: the fix A build;
  - `RESTORE/KUI/apps/games/retail-native-standalone.kui`: the installed
    `5032d31d211d` (`0b657f02…`), to put back after the run;
  - `README.txt`, `INVENTORY.json`, `SHA256SUMS.txt`.
  - No K-UI, no KUP, no bank, no other module, no user or game data.
- **Retained:** K-UI `8132389774cc` (`boot.kui` = `runtime.kui`), every
  other reader and helper, banks, settings, cards, saves, games.
- **B1 Part B.** The map build `51494846b661` sits in the same slot until
  Part B ends. The README says: if Part B is not finished, set the map
  build aside, run this round, then put it back. After everything, restore
  `RESTORE/` (or the owner's own backup).
- The README names the K-UI build the Diagnostics page's first line must
  show: the installed one, `8132389774cc`.

## 9. Console round (question 7)

Settings: Background loading New (X), CD music Off, Virtual VMU Off, RAM
patches Off. Cold boot before each launch. One launch per game. No video.

| Run | Disc | Look for | Bring back |
|---|---|---|---|
| Test | Deep Fighter disc 1, 226 (E, T17704D 05, V1.002, CRC-32 `A0CB8AAD`) | No RET page. The game passes its start: intro, menus, then play as far as convenient (first mission) | `launch-timing.txt` (its `source_module_build` must be the new label and `metric.module_crc32` the new payload CRC); a photo of any page; how far it played |
| Control | Speed Devils (US), 1220 (T17702N, V1.004, CRC-32 `5CC79176`) | It boots and races, as on 7 December | `launch-timing.txt`; a photo of any page |

**Why this control** [design]. The new code runs only on a function 2
call. Speed Devils does not name its function 2 routine [count]. But every
standalone game runs the moved resident: the hook's new bytes shift the
code after it and `.bss` by 32 bytes, up to the stack's bottom (3.5).
Speed Devils played on the installed standalone with CD music Off
[console, 7 December]. So a pass shows the moved layout still serves a
game. It also uses the reader hard (a 3.5 MB program, streamed races).

**Why no second control** [design]. The function 2 answer is the same code
for every caller. Deep Fighter is the test of it. No other of the 25
programs that name the routine has a console run on the standalone to
compare with. The host counts show no program keeps data at
`8C008100`–`81FF` (section 5). Host checks show every other reader's bytes
unchanged (H1 to H3).

**Disc 1 only.** The four Deep Fighter programs share the code, and the
model passes all four (3.6). The other discs are not needed for this
question.

**Yield** [estimate]:
- No RET page at Deep Fighter's start: high (the model, the code path).
- Plays into a mission: unknown. After a passed check the game clears a
  512 KiB heap block, and its engine start, the reader's GD service and
  later disc checks have no console run. Perhaps one in two.
- 0 or 1 fix round.

**How a result is read.**
- No RET, plays: fix A works for Deep Fighter's start. The owner decides
  whether to keep the file as the standalone (then the docs record it as
  installed) and whether to carry fix A to other readers.
- RET again: confirm the label in `launch-timing.txt` first. If it is the
  new build, the RET page has another caller; the next step is a page that
  prints the function 1 caller (`KUI_NATIVE_OCRAM_BOOTSTRAP`), a new
  question for the owner.
- Another page or a freeze later: a new diagnosis from that page.
- Speed Devils fails: the layout change is suspect; put `RESTORE/` back
  and stop.

## 10. Model and effort (question 8)

| Step | Model | Effort | Ultracode |
|---|---|---|---|
| Build: step 0, commits 1, 1b and 2, H1 to H11 | Opus | high (it extends the accepted function 2 answer) | off |
| Independent read | Opus | high | off |
| Packaging and the delivery record | Opus | medium | off |
| Recording the console result | Opus | medium | off |
| Commits and evidence copies | Opus | low | off |

Not Fable. Not established: whether these efforts suffice; a missed
detail costs a fix round.

## 11. Corrections to the diagnosis

- **The installed standalone's bytes are in the repository.** The
  diagnosis said they were not. `resources/distribution/apps/games/retail-native-standalone.kui`
  has build `5032d31d211d`, payload 72,784 bytes and payload CRC-32
  `C3E5A00E`, the values in the owner's 19 December `launch-timing.txt`
  [code, console]. Its SHA-256 on the card was not observed; the envelope
  is built from the payload, so equal bytes are expected [inference].
- **Room.** The installed resident's `.bss` ends at `8C007E80`, 32 bytes
  below the stack. `8C007EA0` is the map build's end [count].
- **The 48 header namers** are all the SDK's header parse and accessor,
  including 4 in a twin-call form the diagnosis's shape did not match
  [count]. Not a change to its finding.

## 12. Not established

- What the console ROM writes on function 2: extent, cache handling, and
  whether it writes on a non-zero answer.
- Whether any program writes into `8C008000`–`80FF` before calling
  function 2 (names only were counted).
- What Deep Fighter does after its start check on the console.
- Disc 2 and disc swaps (the disc-swap code calls the check again).
- Which of the 25 function 2 programs the current K-UI sends to the
  standalone.
- The room in any other reader's resident.

## 13. Files

- [evidence README](evidence/cdda-deep-fighter-fix-a-spec-2026-12-19/README.md):
  inputs with hashes, scripts, outputs, limits and the rerun command.
