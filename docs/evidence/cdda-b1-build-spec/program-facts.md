<!-- SPDX-License-Identifier: GPL-3.0-only -->
# What each program does around the hook (static reading, 24 December 2026)

Read in place from the owner's six files. Addresses are the loaded
program's. No program was run.

## Shutokou Battle (J), Tokyo Highway Challenge (E), Tokyo Xtreme Racer (U)

- The entry goes to the start-up code at `8C0100A0`, then to the routine
  at `8C0102C0`. In order: interrupts off, the hooked hardware-init
  call, the SDK pool (`8CDB0000`, 0x70000 bytes), the game's own heap,
  video, the pad driver, sound, interrupts back on.
- R15 is never moved: the stack at the hook is the boot stack.
- The pad driver gets static buffers at the end of the file
  (`8C1158A0`, `8C1147E0`, `8C114780`).
- **The soft reset does not repeat the hooked call.** Its routine
  (`8C010CA0`, and `8C010D4C` in the two later versions) finds its flag
  set (`8C0708BC`, `8C070A1C`, `8C0709BC`) and takes the light path.
  Depending on the screen, A+B+X+Y+Start restarts in place or leaves for
  the console menu (`8C010408`).

## TrickStyle (E and U)

- **The game moves its stack before the hook.** Its main routine
  (`8C098398` E, `8C097938` U) starts a block heap just above its
  cleared data, takes the first block of 0x8000 bytes, and sets R15 to
  that block's top (`8C0983F6` E, `8C097996` U).
- The heap keeps a 32-byte header before each block and gives out the
  low part of the block it splits. So the stack is
  `8C235FA0`-`8C23DFA0` (E) and `8C235040`-`8C23D040` (U).
- The hooked call follows, from the engine's opening routine. All of its
  callers were traced: it runs once per session. The word at `8C0BCDB4`
  that the study took for a second caller (U) is data.
- The heap's one free block covers the arena at that moment. Only its
  header, below the stack block, has been written.

## Fire Pro Wrestling D (J)

- The start-up routine is `8C0101B0`. In order: the game's heap
  (`8C2CC0A0`-`8CFFFFE0`: it writes its base and its tail header), the
  graphics work area, the hooked hardware-init call (from `8C010DA0`),
  the vertex buffer (`8C15FA32`), the disc wait, sound, and the
  wrestler data.
- The heap is first-fit from the low end, with 32-byte headers.
- **The vertex buffer is the heap's first block:**
  `8C2CC0E0`-`8C349B60`, 514,672 bytes. Nothing else calls the
  allocator it uses. It holds the transparent polygons (128,000 words)
  and, near its end, a small second list.
- The transparent list fills from the low end each frame. In the mapped
  session it never passed `8C2E0000`: at most 81,700 bytes were used.
  The run of three unwritten pages, `8C2E0000`-`8C340000`, is the unused
  middle of this buffer.
- An arena at `8C2F9000`-`8C340000` leaves the list 184,096 bytes, 2.25
  times the most the mapped session can have used.
- R15 is never moved before the hook.
- **The soft reset (A+B+X+Y+Start) does repeat the hooked call.** It
  shuts the SDK down (`8C010E54`), then leaves for the menu or jumps back
  to `8C010090` and runs the whole start-up again.
- The word at `8C12FA1A` that looks like a second soft-reset test is
  data.

## How the exits and layouts came out

See `outputs/records.txt`. The study gave Fire Pro's exit family as 20;
with the submit window alone and the rule bits it is 13, with layout
rule D1.
