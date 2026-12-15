#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Write emu_ccr.c: round 3's late model (make_emu_late.py's emu_late.c) with one more opt-in option for the
S5 spec (docs/cdda-s5-cached-route-bind-spec.md): EMU_CCR=1 models CCR (FF00001C) as a register instead of
answering every read with 0x909.

- The register starts at 0: bootstrap 2's routine at 8C00E0D0 writes CCR = 0, and the relay's exit writes
  that entry value | 0x808 (both invalidates), which reads back 0 (diagnosis 2, steps 1-2).
- A write stores value & 0x81A7: ICI (0x800) and OCI (0x008) always read 0 on the SH-4; the reserved bits
  are dropped. A read returns the register.
- At the first break (the heap call the stage hooks) it prints {"ccr_at_call": "<hex>"} to stderr.
Without EMU_CCR the output is make_emu_late.py's model's output.
usage: python3 -I make_emu_ccr.py <emu_late.c> <out.c>
"""
import sys
src = open(sys.argv[1]).read()
P = [
 ("        if(a==0xff00001cu){*mark=0;return 0x00000909u;}",
  "        if(a==0xff00001cu){*mark=0;return ccr_on?ccr_reg:0x00000909u;}"),
 ("    if(!m){++mmio_writes;late_reg_write(a,v,n);return;}",
  "    if(a==0xff00001cu)ccr_reg=v&0x81a7u;\n    if(!m){++mmio_writes;late_reg_write(a,v,n);return;}"),
 ("            after_first=1;\n",
  "            if(ccr_on&&!hits)fprintf(stderr,\"{\\\"ccr_at_call\\\":\\\"%08x\\\",\\\"sr_at_ccr\\\":\\\"%08x\\\"}\\n\",ccr_reg,sr);\n            after_first=1;\n"),
 ("static uint32_t mmio_value(uint32_t a){",
  "/* S5 spec: EMU_CCR */\nstatic unsigned ccr_on;static uint32_t ccr_reg;\nstatic uint32_t mmio_value(uint32_t a){"),
 ("late_on=getenv(\"EMU_LATE\")!=NULL;",
  "late_on=getenv(\"EMU_LATE\")!=NULL;ccr_on=getenv(\"EMU_CCR\")!=NULL;"),
]
for a, b in P:
    assert src.count(a) == 1, a
    src = src.replace(a, b)
open(sys.argv[2], 'w').write(src)
