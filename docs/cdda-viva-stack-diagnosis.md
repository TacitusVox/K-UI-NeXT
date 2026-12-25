<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Viva Rock Vegas: the game's stack runs into the reader (diagnosis)

19 December 2026 (CST). Diagnosis only. Nothing was built and no source file
changed. Evidence: [evidence/cdda-viva-stack-2026-12-19/](evidence/cdda-viva-stack-2026-12-19/README.md).

Tags: [page] the owner's photo of the stop page; [code] this repository's
source; [program] the game's machine code, read privately; [inference].

## The run [page]

- Viva Rock Vegas (PAL, T-45003D50, the 2001-09-19 prototype image), with
  Background Off and CD music Off. The owner selected a new game after the
  VMU selection screen.
- The stop page names the reader build `F8807CB16561`: the native GD
  reader (Background Off).
- Rows: `FN 0`, `CMD 0x11`, `REJECT 3`, `SP 8C0071C0`, `PARAM 8C0071C4`,
  `PR 8C03D6A6`; S20, S36 and S60 read 0.

## What the page says [code]

- FN 0 is a GD request. Command 0x11 (17) is DMAREAD.
- REJECT 3 is `KUI_RETAIL_GD_REJECT_PARAMETERS` (`include/kui/retail_gd.h`).
  The request's four parameter words could not be read
  (`src/core/retail_gd.c`, `guest()`).
- `guest()` admits a parameter address only from `KUI_RETAIL_IP_ADDRESS`
  (`8C008000`) to the end of RAM. The reader sets that range at start
  (`src/loader/retail_resident.c`, `kui_retail_gd_init_prepared`).
- The parameters sit at `8C0071C4`, on the game's stack. The game's stack
  pointer is `8C0071C0`. Both are below `8C008000`. S20 to S60 read 0
  because the page reads the stack only when it lies above `8C008000`.

## Why the stack is there [program]

- Viva's start code leaves the stack pointer as handed over (`8C00F400`)
  and fills `8C00C000`–`8C00F3FF` with the word `SEGA`. That is a 13 KiB
  stack marker.
- At the stop the stack is `0x8240` bytes (33 KiB) deep. That is 20 KiB
  past the marker's end.
- The program has very large stack frames (`frames.txt`): 22,840 bytes at
  `8C06F9D8`, 15,732 bytes at `8C0A5CBA`, 15,700 bytes at `8C0509B4`, and
  others of 6,208, 5,012 and 4,876 bytes. Two of these nested pass 33 KiB.
- `PR 8C03D6A6` lies in the game's GD read routine (entry `8C03D662`). It
  builds its four parameters on its own frame and asks for command 16 or
  17. So the request is the game's ordinary disc read, made from deep in
  its stack.

## What the stack overwrites [code, inference]

- The native readers' resident and their own guarded stack sit in the
  firmware area `8C004000`–`8C007FFF` (`include/kui/retail_loader_layout.h`,
  `KUI_RETAIL_LOW_RESIDENT=1` in `Makefile.dc`). On a plain console that
  area is spare, so a stack this deep does no harm there [inference].
- Under K-UI, Viva's stack writes over the resident's top
  (`8C0071C0`–`8C007FFF`). That holds the end of the resident and the
  reader's guarded stack. The reader's own stack then writes over the
  game's frames when it serves a call.
- The Background Off reader caught it, because it checks every parameter
  address. The CD music reader V and the Background New reader also keep
  their resident in this area. That explains why they died silently, at
  different menu points [inference; their pages were not seen].

## What this means

- Viva's failure is not a CD music fault. It is Viva's own deep stack
  meeting the reader's resident [inference].
- No reader setting avoids it. All three routes failed.
- The deepest point is unmeasured. The page shows only one call at 33 KiB.

## Fix direction (not designed)

- Give Viva a stack that does not cross the reader. The stack would start
  in RAM the game never uses, and be big enough for its deepest path.
  No accepted reader moves a game's stack, so this is a new mechanism.
- Two facts are needed first, both on the host. Is there a free span of at
  least about 48 KiB? How deep can the stack go?
- The retail Viva disc, if the owner has one, may behave differently. This
  image is a prototype. That is unmeasured.
