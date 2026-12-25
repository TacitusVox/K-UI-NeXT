# Deep Fighter diag A: the independent read

Read-only, to section 8 of docs/cdda-deep-fighter-diag-a-spec.md, of
commits 0dd4c97e, 521fa13c and a23c0014 on base ba3aa8e2. The reader
disassembled the builder's linked `h4/on` and `h4/fix-a` residents and
preprocessed the resident sources with the switch on. Host only.

Verdict: go for packaging. No code fix needed.

1. Recording sites: ok.
   - Start branch (retail_async.c 1229-1236): `e.opened` is set only by
     `open_bus()` (418-420); `locate()` returns only RANGE or OK
     (retail_cursor.c 6-33). So 0x10 = bus did not open, 0x29 = locate.
     Linked 8c006876-8c00688a.
   - failure() (475-477) records 0x30|result once `e.failed` is set:
     RESET gives 7, the ninth failure its last result (2-6). Linked
     8c005204.
   - feed (970-980) records 0x40 plus MODE (12) or RANGE (9). Linked
     8c005792.
   - stop_step (linked 8c0051c8): in_irq from region+0x2CC, port.fault
     from +0x4EC, SCI1 SSR byte from FFE00010; stores +0x3C4; a leaf.
   - I: in_irq is 1 only around deliver(0) in the SCI interrupt entry
     (1856-1859; linked 8c006b48). Its value 2 is Toy-only.
2. `++diag.rejected` gone; STEP cleared and written once: ok.
   Writers with the switch on: the clear in start() (1171, linked
   8c006802) and stop_step. Reader: the STEP row only (retail_resident.c
   794). Dispatch counter lines guarded out (retail_gd.c 1103-1111,
   1213-1215). After a failure the delivery loop returns before
   failure() or feed can run again (895, 914). Harness case
   step_feed_in_interrupt covers both points.
3. No read, retry or timing change beyond spec 3.4: ok, with a note.
   Switch off equals fix A byte for byte. Switch on: the clear, the
   recording, the counters left out. Note: LTO re-allocated registers in
   deliver (frame 48 -> 44 bytes, same instruction count) and in
   gd_dispatch; logic identical; any effect is cycle-level. One more
   reason for the Speed Devils control. calls, read_steps and
   sectors_read have no live writer. Nothing in the resident, K-UI
   source or report rows reads the four counters (the only other reader
   is vmu_native_passive.c 1750, another reader).
4. Renderer: ok. retail_display_line is called only from
   retail_display_values and native_reader_report (restore inlined).
   Every resident string is letters, digits and spaces. Restore fills
   640x480; the last line ends at y=386. x always even. The stage's
   renderer is unchanged. H5's rows 0-217 equal fix A's pixel for pixel.
5. Guards: ok. The switch with each excluded configuration (CE,
   RAM_MAP, VMU background, sound read, foreground, Toy, MAP128=0, no
   stream report, value 2) stops at the #error. The variable defaults
   to 0; only the general recipe defines it; no recipe sets it.
6. Replay tool: ok. Follows spec section 6 steps 1-6, reuses fix A's
   helpers, stops on each mismatch or failed apply/make; the diffs
   re-apply cleanly to bcbd183b in scratch.
7. Decode table 2.4: ok. R 0-3, S 4-7, I 8, F 12, SSR 16-23; RANGE 9,
   MODE 12, RESET 7. H5's sample 00841137 decodes as expected.

README additions (taken into the package README):
- (a) `1010`: bus open failed and the stream open latched a bus fault
  (wait_flag sets port.fault, sci_sd_bus.c 314).
- (b) An interrupt-time failure followed by an accepted non-read
  REQUEST clears s->error without start(); a later refusal page could
  then show an old STEP rather than 00000000. The FN CMD row tells them
  apart.

Builder deviations: none matter for the console run except the
region move (8C007020, STEP at 8C0073E4; .bss size unchanged, stack
bottom unchanged, room now 36 bytes), which the Speed Devils control
covers. The stack check does not cover the SDK SCI root (recorded in
the spec as not established).
