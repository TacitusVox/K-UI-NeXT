# F-1 later kinds round 3: K-UI's room below 8C21E000

A study, documentation only. No source change is committed.
Evidence: `docs/evidence/cdda-f1-later-round-3-room/`.

## Question

Round 3 (`docs/cdda-f1-later-round-3-spec.md`, 3.12) adds about 1 KB to
K-UI. The accepted K-UI `8eec1e9b3db7` has 160 bytes left in its first
segment below `8C21E000`. Every earlier round's stop rule said K-UI must
not grow past that gap. Is the gap a real limit, or only alignment slack?

## Answer

**It is alignment slack, not a limit. K-UI's first segment can grow past
`8C21E000`.** [count] [code]

Crossing it has one fixed cost: the second and third segments move up by
exactly `0x2000`. `runtime.kui` and K-UI's memory each grow by 8,192
bytes, and the heap starts 8,192 bytes higher. Nothing in K-UI, its
loaders or its tools depends on `8C21E000`. [count] [code]

No reduction is needed. Section 5 gives the stop rule to use instead.
[design]

## 1. What puts the second segment at 8C21E000

- K-UI links with KOS's script `.deps/kos/utils/ldscripts/shlelf.xc`.
  `kos-cc` adds it with `-T` (`KOS_LD_SCRIPT` in
  `.deps/kos/environ_dreamcast.sh`). [code] [record:
  `outputs/linker-verbose.txt`]
- The script puts `.text` first at `0x8c010000`. Next come ten output
  sections, `.sub0` to `.sub9`, each `ALIGN(ICACHE_SIZE)`, with
  `ICACHE_SIZE = 0x2000`. Then `.init`, `.fini`, `.rodata` and
  `.eh_frame`. [code]
- K-UI puts nothing in `.sub0` to `.sub9`. No source names them. [code]
  The map shows them empty, all at `8C21E000`. Their `ALIGN` still moves
  the location counter up to the next 8 KiB boundary. [count:
  `outputs/base-layout.txt`]
- So `.init` starts at the first 8 KiB boundary after `.text`. That is
  `8C21E000` today, because `.text` ends at `8C21DF60`. [count]
- The segments themselves only need 128-byte alignment. Each LOAD shows
  `Align 0x80`, and the data segment starts at `ALIGN(128) + (. & 127)`.
  [count] [code]
- The segments: [count: `outputs/base-layout.txt`]
  - LOAD 0: `.text` only.
  - LOAD 1: `.init .fini .rodata .eh_frame`.
  - LOAD 2: `.ctors .dtors .data .got .bss` (and `.tbss` in TLS).
- **When `.text` crosses `8C21E000`,** `.init` moves to `8C220000`.
  Everything after it moves by the same `0x2000`. Because `0x2000` is a
  multiple of every section's alignment (at most 32), no padding changes
  anywhere else. [code] [count: section 3]
- `runtime.kui` is a flat image from `0x8c010000` to the end of the last
  file-backed segment (`flatten_elf` in `tools/runtime_package.py`). So
  the 8 KiB hole is stored as zeros in the file. [code] [count]

## 2. What could depend on these addresses or sizes

### Real limits that apply [code]

- `tools/runtime_package.py`: payload at most 4 MiB (`MAX_BYTES`),
  memory at most 8 MiB (`MAX_MEMORY`), so memory must end at or below
  `8C810000`.
- The same two limits on the console: `KUI_RUNTIME_MAX_BYTES` and
  `KUI_RUNTIME_MAX_MEMORY` (`include/kui/runtime.h`). They are checked in
  `kui_runtime_header` (`src/core/runtime_image.c`), the bootstrap's
  `arch_exec` guard (`src/dreamcast/bootstrap.c`), the updater handoff
  (`src/core/update_handoff.c`, `update_runtime_handoff_refusal` in
  `src/dreamcast/main.c`) and the module bundle
  (`src/core/runtime_module_bundle.c`).
- `tools/update_package.py`: `MAX_MEMBER = 4 MiB + 64` for an explicitly
  requested KUP.
- The boot disc's stage 1 loads its bootstrap only up to 8 MiB
  (`KUI_BOOT_COPIES_MAX_CHUNKS`). That is a separate program, not
  `runtime.kui`.

Room under these limits, `8eec1e9b3db7` and the padded build: [count]

| | `8eec1e9b3db7` | padded (+2,560 code) |
|---|---|---|
| Payload (`runtime.kui` − 64) | 3,897,352 | 3,905,544 |
| Room under 4 MiB | 296,952 | 288,760 |
| Memory (`0x8c010000` to `end`) | 8,265,124 | 8,273,316 |
| Room under 8 MiB | 123,484 | 115,292 |

The memory limit is the closer one: about 112 KiB stay after the
crossing. [count]

### No dependency found [code]

- **`8C21E000` itself.** No file in `src/`, `include/`, `tools/`,
  `tests/` or the makefiles names `21e000`, `21df60` or the segment's
  size. Only earlier rounds' room records do. [count: grep]
- **Fixed addresses.** The grep for `0x8c2…`, `0x8c3…`, `0x8c7…`,
  `0x8c8…` (and their `0xac`/`0x0c` aliases, and `0x8c9…` to `0x8d0…`)
  finds game addresses, reader and stage addresses, and range checks on
  game images. None is a K-UI address. Readers and the stage
  (`0x8ce00000` and up, the low resident below `0x8c008000`) run after
  `arch_exec` has replaced K-UI. The cold-image scratch
  (`0x8c400000`–`0x8cc00000`, `include/kui/cold_image.h`) is used only
  once its owner is retired. [code]
- **The launch handoff.** K-UI stages each reader in a heap buffer and
  `arch_exec` copies it down to `0x8c010000`. The guards check the
  buffer against `0x8c010000`, `0x8d000000` and the main stack. They do
  not use K-UI's own end. [code]
- **The update RAM handoff slot.** It is found by scanning the image
  (`kui_update_handoff_empty`), and its offset is recomputed per image.
  [code]
- **The heap start.** KOS's heap starts at `end`. K-UI reads `end` only
  for its memory report (`src/dreamcast/memory.c`). "Image+BSS" there
  will read 8,192 bytes higher. [code]
- **GUI admission.** `stage_distribution.py --verify-gui` scans the
  packaged bytes for the Smash bundle and the Standard binding. It does
  not use addresses. It passed on both builds with identical output.
  [code] [count]
- **Route and VGA tests** (`make test-games-native-cdda-route`,
  `make test-game-vga`) compile host programs from source. They do not
  read the K-UI image. [code]
- **`boot.kui` = `runtime.kui`.** Still a plain copy; both verify. [count]

### The heap

- The heap loses 8,192 bytes: from 8,381,020 to 8,372,828 bytes between
  `end` and the main stack's reserve. [count, from `end`]
- The highest "sampled peak used/reserved" in the console records is
  12,500,576 of 16,777,216 bytes
  (`docs/evidence/cdda-bd-round/console-2026-12-09/diagnostics.txt`).
  About 4 MiB stayed free at that peak. [record]
- So 8 KiB less heap should not matter. [inference] It was not measured
  on the console.

## 3. Measured

One scratch worktree at `8eec1e9b3db72860569da57e139966382c42561e`,
built by gui.sh's recipe (`bash tools/build_distribution_gui.sh
--candidate`, then `runtime_package.py build … --build-id 8eec1e9b3db7`).
[count: `outputs/base-layout.txt`]

- The rebuilt `runtime.kui` is byte-identical to the delivered one
  (SHA-256 `52ca41c5…`). [count]
- Then `pad.patch` added 2,560 bytes of never-called code to `.text`
  (a top-level `asm` block in `src/dreamcast/main.c`, kept from
  `--gc-sections` by the section's retain flag). It was reverted after
  the measurement. [count: `outputs/pad-layout.txt`]

| | `8eec1e9b3db7` | padded | Change |
|---|---|---|---|
| LOAD 0 | `8C010000`, 0x20df60 | `8C010000`, 0x20e960 | +0xa00 (2,560) |
| LOAD 0 end | `8C21DF60` | `8C21E960` | crosses `8C21E000` |
| LOAD 1 | `8C21E000`, 0x1a7dd0 | `8C220000`, 0x1a7dd0 | +0x2000, same size |
| LOAD 2 | `8C3C5E50`, file 0x19b8, mem 0x42bf54 | `8C3C7E50`, same sizes | +0x2000 |
| `end` (memory end) | `8C7F1DA4` | `8C7F3DA4` | +0x2000 |
| `runtime.kui` | 3,897,416 | 3,905,608 | +8,192 |
| Slack to the next 8 KiB boundary | 160 | 5,792 | |

Every section of LOAD 1 and LOAD 2 moved by exactly `0x2000` with an
unchanged size. [count: `outputs/layout-diff.txt`]

Host checks, on both builds (`checks.sh`): [count:
`outputs/base-checks.txt`, `outputs/pad-checks.txt`]

| Check | Base | Padded |
|---|---|---|
| `runtime_package.py verify` on `runtime.kui` and `boot.kui` | ok | ok (new size and CRC) |
| `boot.kui` = `runtime.kui` | yes | yes |
| `stage_distribution.py --output` | ok | ok, same log |
| `stage_distribution.py --verify-gui runtime.kui --stage` | ok | ok, same log |
| `make test-games-native-cdda-route` (synthetic) | PASS | PASS, same log |
| the same with `ccc4bb8af0f3` and `be05b52800ec` (packaged) | PASS | PASS, same log |
| `make test-game-vga` | ok | ok |

### Not measured

- The padded K-UI on the console: boot, menus, a game launch, Restart
  K-UI. Not asked for; the padded image is not a delivery. [record]
- A RAM restart handoff from an older GUI into a crossed image. Its
  checks are the same 4 MiB and 8 MiB limits shown above. [code]
  [inference]
- The other gui.sh steps that do not read K-UI's layout
  (`check_gui_lines.py`, reader inputs, switch reach, title strings,
  the reader rebuild). [record]
- Heap use with 8 KiB less heap. [inference only, above]

## 4. Reductions

Not needed: the gap is not a real limit (sections 1 to 3). [design]
None was listed, by the step's own condition.

## 5. Stop rule for round 3's 3.12

Proposed wording for 3.12's K-UI line, replacing "or past its gap below
`8C21E000`": [design]

> K-UI: stop and ask before going on if K-UI's code grows by more than
> 2 KiB, or if `runtime.kui`'s payload passes 4 MiB or its memory passes
> 8 MiB (`tools/runtime_package.py`'s limits). The first segment may
> cross `8C21E000`. If it does, the second segment must start at
> `8C220000` (one 8 KiB step), the three LOAD segments must keep their
> sections and order, and `runtime.kui` must grow by 8,192 bytes plus
> the read-only and data growth; anything else is a stop. Record the
> new segment addresses and the room left under both limits (about
> 112 KiB of memory after one crossing).

The 8,192 bytes are the crossing's fixed cost in `runtime.kui`. Code
growth inside the new slot adds nothing more to the file until `.text`
reaches `8C220000` (5,792 bytes of slack after the 2,560-byte pad).
[count] [inference]
