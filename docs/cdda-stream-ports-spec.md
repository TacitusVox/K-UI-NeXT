<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Spec: the port-split list, two stream ports for seven soundtrack discs

Written 12 December 2026 (CST), from
[the study](cdda-stream-ports-study.md). **Not built. Not run on a
console.** For a build on Opus at high effort. The evidence is in
[`evidence/cdda-stream-ports-2026-12-12/`](evidence/cdda-stream-ports-2026-12-12/README.md).

**Built, read and delivered 12 December 2026** as reader `87b0cf7e4123`,
A and B in one reader by the owner's choice; not yet run on a console.
[Delivery record](cdda-stream-ports-round-1-delivery.md), with five places
where the build found this spec wrong.

Tags: [program] read in the game's or the driver's own code; [code] read
in K-UI or reader source; [record]; [console]; [count]; [estimate];
[inference]; [design] asked for here.

## In short

- Seven programs tell their sound driver to keep 64 one-shot ports and no
  stream port. The CD music reader needs two stream ports. [program, code]
- A new per-game list in the CD music reader's stage rewrites that one
  call before the game starts: 62 one-shot ports and 2 stream ports.
  [design]
- It is the memory-fit list's pattern, file for file. [code]
- The worker, the auxiliary image, both low readers and K-UI do not
  change. The delivery is the reader module alone. [design]
- Two behaviour changes, two source commits: four games that lose
  nothing, then Bangai-O, which gives up one voice pair of 29.
- Jet Coaster Dream (the first) needs no change. It is tried first, on
  the reader already on the card.

## 1. Baseline and scope

- **Baseline:** the accepted CD music reader `99d6c6eb6b93` (364,140
  bytes, SHA-256
  `81a6e354487ccfff277b1e975f68922da288633afa01b2b17b399fca444ee1fd`),
  kept in `evidence/cdda-room-round-2-build/`. Its recipe is
  `docs/evidence/cdda-room-round-2-build/build.sh BUILD LABEL
  TOY_CDDA_SHARE=1`. [record: `cdda-room-round-2-delivery.md`]
- **K-UI on the card:** `70cec325e38a`. Unchanged.
- **Read first:** `docs/accepted-progress.md`, as AGENTS.md asks.
- **Before commit 1:** verify remote Main's head, and merge it if it
  moved.
- **In scope:** the Games loading path of the CD music reader: its stage's
  per-game lists, the recipe's switch, their tests.
- **Not in scope:** the worker, K-UI, menus, start-up, branding, the
  updater, any other reader, any other disc.
- **By the owner's standing request of 5 December:** the checks named
  here and no more. No mutation testing. One independent read. Anything
  else is asked for first.

## 2. The two behaviour changes

| | Programs | What changes for the game | Commit |
|---|---|---|---|
| 1 | Boku no Tennis Jinsei (J), Coaster Works (E), Coaster Works (US), Jet Coaster Dream 2 (J) | Ports 62 and 63, which the game opens and never asks for, are not opened. Nothing else [program] | A |
| 2 | Bakuretsu Muteki Bangaioh (J), Bangai-O (E), Bangai-O (US) | The same, and the engine's rotation is 28 port pairs for 29 [program] | B |

Both apply only with CD music On, Background loading New and Virtual VMU
Off, where K-UI selects this reader. [code: `src/apps/games_retail.c`]

## 3. The rows

Offsets are in `1ST_READ.BIN`. The program loads at `0x8C010000`.
Halfwords are little-endian. Every value is from
[`site-words.txt`](evidence/cdda-stream-ports-2026-12-12/site-words.txt)
[program].

| Label | Product | Version | Area | Bytes | CRC-32 | SHA-256 (for the test's own table) |
|---|---|---|---|---:|---|---|
| `boku_no_tennis_jp` | `T41202M` | `V1.005` | J | 1,492,928 | `95b30df7` | `a029c1281c55d11cd176c3a93e64037f0769bcb43d46bc946d3151b50127ba08` |
| `coaster_works_pal` | `T44903D 50` | `V1.002` | E | 1,135,424 | `08724eb5` | `edfdc360bda334beda6786785fa1f1368b94faf369fd992676cc300ed38761ec` |
| `coaster_works_us` | `T15128N` | `V1.002` | U | 1,028,672 | `dd2a8b75` | `3f88677f5add4044174ec05b83a348ada24fe4ceeec196bf84fb978584f42c09` |
| `jet_coaster_dream_2_jp` | `T41201M` | `V1.003` | J | 2,162,400 | `9cae595a` | `461e34e7ce83593ce85c9fb050b23f5ea5572b5aa6c35cf0ff3a499ea9b322ad` |
| `bangaioh_jp` | `T38702M` | `V1.003` | J | 559,616 | `971d106c` | `22463e951e824e90cadc9462cdf9e3c7b2ecbc557882ee8bee588116465fa140` |
| `bangai_o_pal` | `T7011D  50` | `V1.001` | E | 564,160 | `c987ea8c` | `299282200c2558beb95a03a6ebf0834cc9f9229881f8568d2affe2ff3402a715` |
| `bangai_o_us` | `T40217N` | `V1.001` | U | 564,160 | `9afc1e31` | `8e0dbca43f5e68c28f77572b4c0ba9abe8717e15e1952174bb7e68bb83701459` |

`T7011D  50` has two spaces; `T44903D 50` has one. Each is the ten-byte
product field of `IP.BIN`.

The call's three edits, in every row:

| Edit | Expected | Written | Meaning |
|---|---|---|---|
| first | `E540` `mov #64,r5` | `E53E` `mov #62,r5` | one-shot ports |
| first + 2 | `E600` `mov #0,r6` | `E602` `mov #2,r6` | stream ports |
| first + 6 | `6463` `mov r6,r4` | `E400` `mov #0,r4` | MIDI voices, in the call's delay slot |

The call itself (`jsr @r2`, `420B`) lies between, at first + 4, and is
not edited. The third edit is needed because the shipped code copies r6,
which was 0, into r4.

| Label | First edit | The call's first instruction in memory |
|---|---|---|
| `boku_no_tennis_jp` | `0x003EA2` | `8C013EA0` |
| `coaster_works_pal` | `0x010BC6` | `8C020BC4` |
| `coaster_works_us` | `0x01066A` | `8C020668` |
| `jet_coaster_dream_2_jp` | `0x016862` | `8C026860` |
| `bangaioh_jp` | `0x04055C` | `8C05055A` |
| `bangai_o_pal` | `0x0415F0` | `8C0515EE` |
| `bangai_o_us` | `0x041430` | `8C05142E` |

Bangai-O's three more, each one instruction:

| Label | `E31D` → `E31C` `mov #29,r3` → `#28`: new sounds a frame | `721D` → `721C` `add #29,r2` → `#28`: the first direct pair | `E01D` → `E01C` `mov #29,r0` → `#28`: the rotation's length |
|---|---|---|---|
| `bangaioh_jp` | `0x040652` | `0x0406D4` | `0x04081C` |
| `bangai_o_pal` | `0x0416E6` | `0x041768` | `0x0418B0` |
| `bangai_o_us` | `0x041526` | `0x0415A8` | `0x0416F0` |

All six go together in a Bangai-O row. With the call's three alone, the
game's third direct sound channel would be silent. [program:
`library-run.txt`]

## 4. The code

Follow the memory-fit list exactly: `include/kui/game_memory_fit.h`,
`include/kui/game_memory_fit_catalog.inc`, its block in
`src/loader/native_game_vga_stage.inc`, its two places in
`src/loader/retail_stage.c`, its switch in
`Makefile.vmu-native-toy-suite`. [code]

### 4.1 `include/kui/game_port_split.h` (new)

    /* SPDX-License-Identifier: GPL-3.0-only */
    #ifndef KUI_GAME_PORT_SPLIT_H
    #define KUI_GAME_PORT_SPLIT_H
    /* docs/cdda-stream-ports-spec.md: games that give every sound channel to
     * one-shot ports leave two stream ports for the CD music reader. A
     * per-game catalog beside the VGA, TV, memory-fit and low-keep catalogs,
     * applied in RAM before the game starts. It uses the VGA catalog's
     * profile and edit structures and its apply rule: every expected
     * halfword is checked before any write, all or nothing. */
    #include <stdbool.h>
    #include <stddef.h>
    #include <stdint.h>
    #include "kui/game_vga.h"

    #include "game_port_split_catalog.inc"

    #define KUI_GAME_PORT_SPLIT_COUNT \
        (sizeof(kui_game_port_split_profiles) / sizeof(kui_game_port_split_profiles[0]))

Then three functions with the bodies of `kui_game_memory_fit_candidate`,
`kui_game_memory_fit_expected` and `kui_game_memory_fit_apply`, word for
word, under the names `kui_game_port_split_candidate`,
`kui_game_port_split_expected` and `kui_game_port_split_apply`, reading
`kui_game_port_split_profiles` and `KUI_GAME_PORT_SPLIT_COUNT`. Keep
their comments. [design]

### 4.2 `include/kui/game_port_split_catalog.inc` (new)

Commit A has the head comment, the first four edit lists and the first
four profiles. Commit B adds the Bangai-O comment, the three lists and
the three profiles.

    /* CD music beside games that ask their sound driver for 64 one-shot ports
     * and no stream port. See docs/cdda-stream-ports-spec.md and
     * docs/cdda-stream-ports-study.md for each entry's reading of the game's
     * own code. Offsets are in the executable; halfwords little-endian. No
     * game data is shipped.
     *
     * Each program sets the split once, in its sound initializer:
     *     mov.l split,r2 ; mov #64,r5 ; mov #0,r6 ; jsr @r2 ; mov r6,r4
     * (MIDI voices 0, one-shot ports 64, stream ports 0). The entry writes
     * mov #62,r5, mov #2,r6 and, in the delay slot, mov #0,r4. The game then
     * opens 64 one-shot ports and does not read the answers; the library
     * refuses the last two and their handles stay 0. These four games ask
     * for ports 0..14, 0..7, 0..7 and 0..55. */

    static const struct kui_game_vga_edit kui_port_split_boku_no_tennis_jp[] = {
        {0x003ea2, 0xe540, 0xe53e},
        {0x003ea4, 0xe600, 0xe602},
        {0x003ea8, 0x6463, 0xe400},
    };

    static const struct kui_game_vga_edit kui_port_split_coaster_works_pal[] = {
        {0x010bc6, 0xe540, 0xe53e},
        {0x010bc8, 0xe600, 0xe602},
        {0x010bcc, 0x6463, 0xe400},
    };

    static const struct kui_game_vga_edit kui_port_split_coaster_works_us[] = {
        {0x01066a, 0xe540, 0xe53e},
        {0x01066c, 0xe600, 0xe602},
        {0x010670, 0x6463, 0xe400},
    };

    static const struct kui_game_vga_edit kui_port_split_jet_coaster_dream_2_jp[] = {
        {0x016862, 0xe540, 0xe53e},
        {0x016864, 0xe600, 0xe602},
        {0x016868, 0x6463, 0xe400},
    };

    /* Bangai-O uses all 64 ports: 29 pairs in rotation (ports 0..57) and
     * three direct pairs (58..63). The entry also ends the rotation one pair
     * earlier: 28 new sounds a frame, direct pairs from pair 28, rotation
     * length 28. The game then uses ports 0..61. */

    static const struct kui_game_vga_edit kui_port_split_bangaioh_jp[] = {
        {0x04055c, 0xe540, 0xe53e},
        {0x04055e, 0xe600, 0xe602},
        {0x040562, 0x6463, 0xe400},
        {0x040652, 0xe31d, 0xe31c},
        {0x0406d4, 0x721d, 0x721c},
        {0x04081c, 0xe01d, 0xe01c},
    };

    static const struct kui_game_vga_edit kui_port_split_bangai_o_pal[] = {
        {0x0415f0, 0xe540, 0xe53e},
        {0x0415f2, 0xe600, 0xe602},
        {0x0415f6, 0x6463, 0xe400},
        {0x0416e6, 0xe31d, 0xe31c},
        {0x041768, 0x721d, 0x721c},
        {0x0418b0, 0xe01d, 0xe01c},
    };

    static const struct kui_game_vga_edit kui_port_split_bangai_o_us[] = {
        {0x041430, 0xe540, 0xe53e},
        {0x041432, 0xe600, 0xe602},
        {0x041436, 0x6463, 0xe400},
        {0x041526, 0xe31d, 0xe31c},
        {0x0415a8, 0x721d, 0x721c},
        {0x0416f0, 0xe01d, 0xe01c},
    };

    static const struct kui_game_vga_profile kui_game_port_split_profiles[] = {
        {"T41202M", "V1.005", 'J', 1492928u, 0x95b30df7u,
            kui_port_split_boku_no_tennis_jp,
            sizeof(kui_port_split_boku_no_tennis_jp) / sizeof(kui_port_split_boku_no_tennis_jp[0]),
            NULL, 0, NULL, 0},
        {"T44903D 50", "V1.002", 'E', 1135424u, 0x08724eb5u,
            kui_port_split_coaster_works_pal,
            sizeof(kui_port_split_coaster_works_pal) / sizeof(kui_port_split_coaster_works_pal[0]),
            NULL, 0, NULL, 0},
        {"T15128N", "V1.002", 'U', 1028672u, 0xdd2a8b75u,
            kui_port_split_coaster_works_us,
            sizeof(kui_port_split_coaster_works_us) / sizeof(kui_port_split_coaster_works_us[0]),
            NULL, 0, NULL, 0},
        {"T41201M", "V1.003", 'J', 2162400u, 0x9cae595au,
            kui_port_split_jet_coaster_dream_2_jp,
            sizeof(kui_port_split_jet_coaster_dream_2_jp) / sizeof(kui_port_split_jet_coaster_dream_2_jp[0]),
            NULL, 0, NULL, 0},
        {"T38702M", "V1.003", 'J', 559616u, 0x971d106cu,
            kui_port_split_bangaioh_jp,
            sizeof(kui_port_split_bangaioh_jp) / sizeof(kui_port_split_bangaioh_jp[0]),
            NULL, 0, NULL, 0},
        {"T7011D  50", "V1.001", 'E', 564160u, 0xc987ea8cu,
            kui_port_split_bangai_o_pal,
            sizeof(kui_port_split_bangai_o_pal) / sizeof(kui_port_split_bangai_o_pal[0]),
            NULL, 0, NULL, 0},
        {"T40217N", "V1.001", 'U', 564160u, 0x9afc1e31u,
            kui_port_split_bangai_o_us,
            sizeof(kui_port_split_bangai_o_us) / sizeof(kui_port_split_bangai_o_us[0]),
            NULL, 0, NULL, 0},
    };

### 4.3 `src/loader/native_game_vga_stage.inc`

After the low-keep block and before `void kui_native_vga_handoff(void)`:

    #ifndef KUI_GAME_PORT_SPLIT
    #define KUI_GAME_PORT_SPLIT 0
    #endif
    #if KUI_GAME_PORT_SPLIT
    #include "kui/game_port_split.h"
    /* docs/cdda-stream-ports-spec.md: a matched game asks its sound driver
     * for 62 one-shot ports and 2 stream ports, not 64 and 0: the CD music
     * takes the two. Its edits are checked here, on the loaded copy, for the
     * line, and applied at the same handoff. */
    static const struct kui_game_vga_profile *native_port_split_profile;

    static void native_port_split_identify(const uint8_t *ip, const uint8_t *boot) {
        const struct kui_game_vga_profile *profile = kui_game_port_split_candidate(ip, exec_bytes, boot_crc);
        native_port_split_profile = NULL;
        if (!profile) return;
        static const char applied[] = "CD MUSIC PORTS: ";
        /* retail_display_line draws at most 50 characters: this one is 40. */
        static const char refused[] = "CD MUSIC PORTS: NOT APPLIED - ";
        char line[sizeof refused + 10];
        _Static_assert(sizeof refused - 1 + 10 <= 50, "line wider than the screen");
        bool ok = kui_game_port_split_expected(profile, boot, exec_bytes);
        const char *head = ok ? applied : refused;
        unsigned n = 0;
        while (head[n]) { line[n] = head[n]; ++n; }
        for (unsigned i = 0; i < 10; ++i) line[n++] = (char)ip[0x40 + i];
        while (n && line[n - 1] == ' ') --n;
        line[n] = 0;
        if (ok) native_port_split_profile = profile;
        retail_display_line(line);
    }
    #endif

In `kui_native_vga_handoff`, after the low-keep apply:

    #if KUI_GAME_PORT_SPLIT
        if (native_port_split_profile)
            kui_game_port_split_apply(native_port_split_profile, (uint8_t *)(uintptr_t)KUI_RETAIL_EXEC_ADDRESS,
                exec_bytes, boot_crc);
    #endif

- **This file is copied whole into other readers' trees** by
  `tools/build_startup_fixes.py`. [code] So with `KUI_GAME_PORT_SPLIT` 0
  the block must compile to nothing, and the `#include` must stay inside
  the `#if`: those trees do not get the two new headers. The check is
  6.2's "The other readers".
- **No default in `src/loader/stage_startup_fix_policy.h`** and no change
  to `tools/build_startup_fixes.py`. The list is the CD music reader's
  only, as the memory-fit list is.

### 4.4 `src/loader/retail_stage.c`

Beside the low-keep `#error`:

    #if defined(KUI_GAME_PORT_SPLIT) && KUI_GAME_PORT_SPLIT && !KUI_NATIVE_GAME_VGA_STAGE
    #error "KUI_GAME_PORT_SPLIT needs the VGA catalog's stage (docs/cdda-stream-ports-spec.md)"
    #endif

After the `native_low_keep_identify(ip, boot);` block:

    #if KUI_NATIVE_GAME_VGA_STAGE && KUI_GAME_PORT_SPLIT
        native_port_split_identify(ip, boot);
    #endif

`tools/build_startup_fixes.py` looks for the TV and low-keep lines of this
file, each exactly once. Do not change those lines. [code]

### 4.5 `Makefile.vmu-native-toy-suite`

With the other switches, after `TOY_LOW_KEEP ?= 0`:

    # docs/cdda-stream-ports-spec.md: games that leave the CD music no stream
    # port ask their sound driver for two (stage only).
    TOY_PORT_SPLIT ?= 0

After the low-keep block:

    ifeq ($(TOY_PORT_SPLIT),1)
    # docs/cdda-stream-ports-spec.md: the port-split catalog beside the VGA, TV,
    # memory-fit and low-keep catalogs, identified and applied in the stage only.
    ifneq ($(TOY_CDDA_OUTPUT),1)
    $(error TOY_PORT_SPLIT is the CD music output's: it needs TOY_CDDA_OUTPUT=1)
    endif
    $(STAGE_OBJ): private FLAGS += -DKUI_GAME_PORT_SPLIT=1
    $(STAGE_OBJ): include/kui/game_port_split.h include/kui/game_port_split_catalog.inc
    else ifneq ($(TOY_PORT_SPLIT),0)
    $(error TOY_PORT_SPLIT must be 0 or 1)
    endif

In the `toy-suite-config` line, after the `TOY_CDDA_SHARE` item:

    $(if $(filter 1,$(TOY_PORT_SPLIT)),'TOY_PORT_SPLIT=1')

**The recipe:** `docs/evidence/cdda-room-round-2-build/build.sh BUILD
LABEL TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1`.

### 4.6 What a refusal does

- No row matches: nothing is shown and nothing is written. Every other
  disc, and any other pressing of these seven, runs as today.
- A row matches by identity but a word differs: the line `CD MUSIC PORTS:
  NOT APPLIED - <product>` shows, nothing is written, the game runs as
  today, silent. The identity holds the whole file's CRC-32, so this
  should never show.
- A word changed between the load and the handoff: the shared apply
  writes nothing. The reader's own patches lie 21,580 bytes or more from
  any edit. [code and program: `sites.txt`]
- No stop page and no new report code. [design]

## 5. Commits

1. **A: the list with the first four rows.** The two new headers, the
   stage block, the two `retail_stage.c` places, the Makefile switch,
   `tests/test_game_port_split.py` and `.c`, and `make
   test-game-port-split`. Behaviour change 1.
2. **B: the three Bangai-O rows,** in the catalog and in the host test's
   table. Behaviour change 2.
3. **C: tests only.** `tests/test_stage_port_split.py`, and the three
   linked tests that count the handoff's apply calls (6.3).
4. **D: the reader-inputs record:** `reader_inputs_sha256` in
   `config/distribution.json` (`python3 tools/stage_distribution.py
   --print-reader-inputs`), in its own commit as before.
5. **E: build evidence** in `docs/evidence/cdda-stream-ports-round-1/`,
   then the delivery record. Documentation only.

**One reader or two.** The rule is one behaviour change, then its console
comparison, before the next. This spec proposes one reader holding A and
B, and one console round, for these reasons:
- a row acts on its own program only, by exact identity, so a result on
  one game cannot come from another game's row;
- the stage's code is the same in A and B; B adds table data only;
- each growth of the stage needs the placement check and the controls
  again.

That is a departure from the rule's letter. **The owner decides it before
the build.** The other order: deliver A's reader, run its round, then
build and deliver B's. It costs one more build, placement check, package
and controls run.

## 6. Checks

**Already shown, and not asked for again.** The reader's own host test
holds the split this list makes, on the reader's real code: split bytes
0, 62, 2 with base `00801F00` sound on channels 62 and 63. It passed in
its nine ways at the baseline's source on 12 December.
[code: `tests/test_toy_cdda_output.c`;
[`reader-host-test.txt`](evidence/cdda-stream-ports-2026-12-12/reader-host-test.txt)]
The worker's source does not change, and 6.2 shows its image did not.

### 6.1 The host test (commit A; table grown in B)

`tests/test_game_port_split.py` and `tests/test_game_port_split.c`, made
after `tests/test_game_memory_fit.py` and `.c`. `make
test-game-port-split`, and `test: test-game-port-split`, beside
`test-game-low-keep` in `Makefile`.

Usage: `test_game_port_split.py` with no paths, or with fourteen: a
`1ST_READ.BIN` and an `IP.BIN` for each row, in the table's order. The
originals are the owner's files and are never committed. Without them
only the synthetic cases run.

- **The table.** The test holds section 3's table, written apart from the
  catalog, with each program's SHA-256. The catalog must equal it: the
  count, each identity, each edit.
- **The meaning.** In each row the first three edits are at o, o + 2 and
  o + 6 with the words of section 3. A Bangai-O row has three more with
  its words. Offsets are even, rising and below the size. Each written
  word differs from the expected one. No two rows share an identity.
- **Synthetic, each row.**
  - A match needs every identity field: a wrong product, version, area
    slot, size or CRC finds no row.
  - `expected` is true on an image that holds the expected words.
  - `apply` changes exactly the listed halfwords.
  - With any one expected word wrong, `apply` is false and writes
    nothing.
  - With another CRC, `apply` is false.
- **Original-backed, each file given.**
  - Its SHA-256 is the table's. Its CRC-32, computed in the test as
    `tests/test_game_memory_fit.c` computes it, is the row's.
  - With its own `IP.BIN` it matches its own row and no other.
  - `expected` is true. `apply` on a copy changes exactly the listed
    halfwords and nothing else in the file.
  - The call reads `D2xx E53E E602 420B E400` after it, from two bytes
    before the first edit.
- **Bangai-O (US) with the VGA list.** That program is also in
  `include/kui/game_vga_catalog.inc`. Apply its VGA profile and its
  port-split row to one copy, in both orders: both succeed and the result
  is the same. [code: the two lists' offsets do not meet]

All seven programs are in the bundle. Run the original-backed cases on
all seven and keep the output.

### 6.2 Bytes

- **Switch off.** The baseline's recipe at label `99d6c6eb6b93` must give
  `81a6e354…444ee1fd`, before and after each of commits A and B.
- **The other readers.** Each must give the same bytes before and after:

      SCRATCH=… bash docs/evidence/cdda-f1-round-1/readers.sh BEFORE AFTER ports

- **The new file against `99d6c6eb6b93`, part by part:** run
  `parts_in_module.py` as in
  [the MagForce spec, 4.4](cdda-magforce-stack-spec.md#44-bytes).
  - Expected: both low readers, the worker's image and the auxiliary's
    image differ in the label only.
  - The stage differs, by design.
  - Anything else is a finding.

### 6.3 The linked test (commit C)

`tests/test_stage_port_split.py --build BUILD`, made after
`tests/test_stage_low_keep.py`. Linked checks on the built stage. They
are not console runs.

- `TOY_PORT_SPLIT=1` is in the build's `toy-suite-config`.
- The linked table has 7 profiles and 30 edits, each with section 3's
  values, and no proof fields.
- Both line texts are in the stage.
- Stage main's order: the CRC, the clear, then the VGA, TV, memory-fit,
  low-keep and port-split identifies.
- The handoff tests the five profiles in that order and has 5 apply
  calls. The port-split apply gets the loaded program's address, the
  size and the boot CRC.
- Only stage main and the handoff use `_native_port_split_profile`.
- The packaged module carries the linked stage once.
- The stage's memory ends below `8CF00000`. Print the end.

The three linked tests that count the handoff's apply calls must count
one more where `_native_port_split_profile` is linked:
`tests/test_stage_tv60.py`, `tests/test_stage_memory_fit.py` and
`tests/test_stage_low_keep.py`. The low-keep round did the same in a
tests-only commit (`54d5b49c`). [record]

### 6.4 K-UI, VGA, placement and the standing tests

**The same checks as
[the MagForce spec, 4.5](cdda-magforce-stack-spec.md#45-k-ui-vga-placement-and-the-standing-tests),**
with these differences:
- the control label is `99d6c6eb6b93`;
- the old stage end is `8ced5228`; record the new one;
- `test_toy_route_rebind_linked.py` gets the sizes 30,656 and 2,688 and
  the new stage end.

Named here so none is missed:
- `python3 tools/check_gui_lines.py --installed-has 7b22fd20`.
- `make test-games-native-cdda-route CDDA_READER_MODULE=NEW.kui` with
  K-UI's source at `70cec325e38a`, and `tools/runtime_package.py verify`.
- `python3 tools/check_native_test_vga.py BUILD`, `make test-game-vga`,
  `make test-game-tv60`, `make test-game-low-keep`.
- **Placement of the 426 programs** at the old and the new end must be
  identical. A difference is a finding: stop and report it.
- The standing tests: `tests/test_stage_memory_fit.py`,
  `tests/test_stage_low_keep.py`, `tests/test_stage_tv60.py`,
  `tests/test_stage_distribution.py`, `tests/test_stage_hook_putback.py`,
  `docs/evidence/cdda-unreal-round-2/stack_depth.py`,
  `toy-wire-linked-check`, `tests/test_toy_cdda_share_linked.py`.
- **The known false failures** are the ones listed there and in
  [the room round 2 record](cdda-room-round-2-delivery.md):
  `test_toy_cdda_page_relocate.c:135`; `test_stage_tv60.py` and
  `test_stage_low_keep.py` at some positions of the stage's code; `make
  test-toy-test-switches`, which names the same six files before and
  after. Anything else is a finding.
- **No allocator run.** Nothing in a game's memory layout changes. The
  stage's end is covered by placement.

### 6.5 The independent read

One read, by a fresh agent on Opus at high effort, of commits A and B
against sections 3 and 4:
- each row's identity and edits against `site-words.txt`, and against
  the programs themselves;
- the new header against the memory-fit header, word for word;
- that with the switch off nothing of the block is compiled;
- that no other reader's recipe can turn the switch on.

No second pass without asking.

## 7. Room

- **Worker:** 0 bytes changed. 4,612 bytes stay free below its stack.
  The linked worker must be the baseline's apart from the label (6.2).
- **Stage:** about 0.75 KiB after commit A and about 1.1 KiB after B.
  [estimate: the low-keep list, one row and one edit, added about 470
  bytes; a profile is 44 bytes and an edit 8] Record the real growth.
- **Stage end:** the stage's memory ends at `8CED5228` today. The linked
  tests hold it below `8CF00000`, 175,576 bytes above.
- **If the stage grows by more than 2 KiB,** stop and report before
  packaging: the estimate was wrong and the cause should be known.

## 8. Delivery

- A manual-copy ZIP, module only:
  `KUI-CD-Music-Stream-Ports-<DDMONYYYY>-<HHMM>-CST-<build>.zip`, with
  America/Chicago time.
  - `KUI/apps/games/retail-native-cdda.kui`: the new reader.
  - `KUI/SURVEY/STREAM.TXT`: blank.
  - `CONTROL/KUI/apps/games/retail-native-cdda.kui`: `99d6c6eb6b93`.
  - `README.txt`, `INVENTORY.json`, `SHA256SUMS.txt`.
- No KUP, no K-UI file, no updater catalog entry, no bank, no user data.
- The README asks the owner to confirm the Diagnostics page's first line
  before each run: "Running K-UI 3.0 RC1 SD runtime build 70cec325e38a".
  No photo is asked for.
- Record the reader's build, bytes, SHA-256, payload CRC32 and stage end.

## 9. The console round

Settings for every run: Background loading New (X), CD music On, Virtual
VMU Off. A cold boot each time. Save the report (both triggers, and
A+B+X+Y) and send back `KUI/SURVEY/STREAM.TXT`.

### 9.1 Before the build: Jet Coaster Dream

One launch of Jet Coaster Dream (J, T40902M) on the reader that is on the
card now. No build is needed. Its result also tells whether the round has
seven games or eight.

| Result | Meaning |
|---|---|
| Music | The study's reading holds. The disc moves to "heard" |
| No PLAY in the report | The game asked for no CD track where it was played |
| Silent, with a reason in the report | The reading of the driver's pool is wrong for this game. A diagnosis, not this build |
| A hang with no page | Read `docs/lease-starves-pool.md` first |

### 9.2 The new reader

| Run | Disc | Before | Look for |
|---|---|---|---|
| 1 | Coaster Works (US) | Silent, Test 102 | The line `CD MUSIC PORTS: T15128N` at launch. Music on a ride. The ride's sounds as before |
| 2 | Jet Coaster Dream 2 (J) | Silent, Test 89 | The line with `T41201M`. Music. The game's sounds as before |
| 3 | Boku no Tennis Jinsei (J) | Silent, B2 round 1 | The line with `T41202M`. Music. Ball and crowd sounds in a match |
| 4 | Bangai-O (US) | Silent, Tests 84 and 88 | The line with `T40217N`. Music in a level. The game's sounds in a busy fight |
| 5 to 7 | Coaster Works (E), Bangai-O (E), Bakuretsu Muteki Bangaioh (J) | Not run | The same. First runs, at the owner's choice |
| C1 | ChuChu Rocket | Plays | No `CD MUSIC PORTS` line. Music as before. It has the same driver file and no row |
| C2 | POD SpeedZone | Plays | No line. Music as before |
| C3 | Toy Commander (PAL) | Plays | No line. Music as before |

Runs 1 to 4 are the comparison: each was silent on the same settings.
The three controls are the standing set for a round whose comparisons
show the shared paths unchanged, with ChuChu Rocket as the ordinary game.
[record: `accepted-progress.md`]

### 9.3 What each result would mean

| Result | Meaning | Next |
|---|---|---|
| The line, music, the game's sounds as before | The row works | The disc moves to "heard" |
| No line on one of the seven | Another pressing: its size or CRC differs. It runs as today, silent | Record it. A row needs that program |
| `NOT APPLIED` in the line | Should never show | Stop. Diagnose |
| The line, and silent with reason 4, detail 1 | The game set the split again, loaded its boot program again, or the handoff vetoed the edits | Read the report. Diagnose |
| The line, and silent with another reason, or music that drops and returns | The split worked. The game's sound traffic keys the pair off, or takes it | The report's rows. A study of that game |
| One side of the music replaced by a sound of the game's | A command reached port 62. The driver's own check lets that port through; the game's library should not send it [program: the study] | Stop. Withdraw that row. Diagnose |
| Music that stops at a load until the next track | The pickup rule: a data read ends the play. Accepted behaviour | Record it. Not this design |
| Music that breaks up | The ring ran dry: a card or ring question | Record the counts |
| A sound of the game's missing, in one of the four | A port bound was read wrong: the game asked for port 62 or 63 | Name the sound and the scene. Compare with CD music Off. Withdraw that row |
| Bangai-O: sounds cut short or missing in a busy fight | The voice trade can be heard | The owner chooses: CD music Off for Bangai-O, or accept it. Commit B can be withdrawn alone |
| A stop or hang at the start of runs 1 to 4 | New: each started before | Stop. Run it on `CONTROL` |
| A hang later, with no page | A reader's lease can starve the game | `docs/lease-starves-pool.md` first |
| A control differs | The stage's growth reached something | Stop. Run it on `CONTROL` |

On a VGA cable Bangai-O (US) also gets its VGA edits. The two sets do not
meet. [code, program]

## 10. Model and effort

| Step | Model and effort | Ultracode |
|---|---|---|
| The build from this spec | Opus, high | off |
| The one independent read | Opus, high | off |
| Packaging and records | medium | off |
| Reading a console result that is as expected | medium | off |
| Diagnosing a result that is not | The strongest model at max effort. That step would run on Fable and use the owner's Fable usage: ask first | off |

## Not established

- Nothing here was built or run. The stage's growth is an estimate.
- Everything under "Not established" in
  [the study](cdda-stream-ports-study.md#not-established) stands. The
  round answers most of it.
- Whether the three linked tests' position-dependent failures show at the
  new stage size.
- The names `game_port_split`, `TOY_PORT_SPLIT` and the line's text are
  working names. The builder may change them, in every place at once.
