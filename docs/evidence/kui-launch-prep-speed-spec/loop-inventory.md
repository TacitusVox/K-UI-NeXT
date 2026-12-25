<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Whole-image loops and their index classes

[code] at `d95b3d6e`, `src/core/`. Line numbers are each loop's `for` line. The class is the union whose
membership the loop's first test implies (spec 3.2). The build checks every row against the source, converts
only rows whose first test implies the class, and lists any loop it leaves as a walk. Passes on V8 are gcov
counts of one first launch on the CD music route [count]; "1" where not listed.

| File | Lines | First test | Class | Passes on V8 |
|---|---|---|---|---|
| `vmu_native_discovery.c` | 347 (`startup_p2`) | `0x2f86`, `0x6122`, `0x251b`; `0x2fe6`, `0x6242` at `at-34`, `0x20e9` at `at-72` | p2 (with offsets) | 5 |
| | 184 (`startup_head_no_entries`) | branch/`mova` target, or pointer word, in a window | trans, WORD | 5 |
| | 134 (`startup_frame_pool`) | reference in a window | trans, movl, WORD | |
| | 434 (form-2 slot consumers) | WORD or `mov.l` | WORD, movl | 2 |
| | 516 (SDK sites, `discover_prefixed`) | `0x9028` | 9028 | |
| | 521 (wrappers, `wrapper_at`) | `(op&0xff00)==0xd300` | d3xx | |
| `vmu_native_layout.c` | 178, 275, 567, 811, 830 | `0x2fe6` | 2fe6 | 567: 3 |
| | 261, 541, 549, 1044; leaf 297 | `0x4f22` | 4f22 | 541: 3 |
| | 283, 322/327 | `0x420b` | 420b | |
| | 306 | `0x430b` | 430b | |
| | 573, 595, 602, 610, 840, 1055, 1067 | `(op&0xf0ff)==0x400b` | jsr | 573: 3 |
| | 588 | `0x432b` | 432b | |
| | 149, 1001 | `(op&0xff00)==0xd300` | d3xx | |
| | 205 (`called_once`, words) | `phys(u32)==phys(function)` | WORD | |
| | 206 (`called_once`, loads) | `(code&0xf000)==0xd000` | movl | |
| | 1028 (pd 1.07, step 4) | `0x2fe6` | 2fe6, 4-aligned | |
| `vmu_native_exit.c` | 114, 153, 529 | `mov.l` | movl | |
| | 383, 420, 504 | branch/`mova` target | trans | |
| | 182 (step 4) | `0x4f22` | 4f22, 4-aligned | |
| | 626 | `0xd3xx`, `0xd1xx`, `0xd206`, `0x4f22` | d3xx, d1xx, d206, 4f22 | |
| | 679, 739 | `0x2fe6` | 2fe6 | |
| | 560, 815, 880 (`crt_prologue`) | to be read by the build | convert only if a class | |
| | 223 (four-word compare, step 4) | `u32==common+entries[0]` | WORD, if that value is in RAM; else a walk | |
| `vmu_native_heap.c` | 196, 1281 | `0x2fe6` or `0x741f` | 2fe6, 741f | 196: 2 |
| | 220, 301, 1109, 1301 (step 4) | `span(value)` and `phys(value)==phys(x)` | WORD | |
| | 290, 1142 | `0x2fe6` | 2fe6 | |
| | 481, 567, 575, 677, 739, 790, 1466 | WORD at `!(i&3)`, plus loads and transports | WORD, movl, movw, trans | |
| | 628 | `mov.l`, register 0 to 3 | movl | 2 |
| `vmu_native_patch.c` | 291, 375 | transports plus words | trans, WORD | |
| `vmu_native_firmware_exit.inc` | 32, 136 | transports | trans | |
| | 202 | `0xd3xx` prefix | d3xx | |
| | 207 | `mov.l` | movl | |
| `vmu_native_program.c` | 139 (zero-tail, step 4) | `direct(value)` in the tail window | WORD | |
| | 147 (zero-tail) | transport, `mov.l`, `mov.w` into the tail | trans, movl, movw | |
| | 185 (extent, step 4) | `direct(value)` near the cut | WORD | |
| `vmu_native_discovery_pd109.c`, `_pd107.c` | 130, 201; 132, 205 | references | per the build's reading | |

The zero-tail check's byte loop over the tail itself (`vmu_native_program.c:128-169`) reads tail bytes, not
code, and stays as it is.
