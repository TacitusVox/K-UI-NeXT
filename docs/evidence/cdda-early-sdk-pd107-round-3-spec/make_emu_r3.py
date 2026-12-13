#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Write emu_r3.c: the PenPen memory check's model (make_emu_pd107.py) with one more opt-in option.

usage: python3 -I make_emu_r3.py <make_emu_pd107.py> <make_emu_sound.py> <emu.c> <out.c>

EMU_TOPWATCH=1
    Count every write and read whose physical address falls in 0D000000..0D00001F (the 32 bytes past
    main RAM, which the model maps onto 0C000000..0C00001F as the console's mirror) and in 0C000000..0C00001F
    itself, with the first and last program counter and step of each. Printed to stderr at the end as one
    JSON line ("top_watch"). Addresses and counts only.
Without EMU_TOPWATCH the output is make_emu_pd107.py's model's output.
"""
import importlib.util, sys

spec = importlib.util.spec_from_file_location('make_emu_pd107', sys.argv[1])
mep = importlib.util.module_from_spec(spec)
sys.argv_saved = list(sys.argv)
spec2 = importlib.util.spec_from_file_location('make_emu_sound', sys.argv[2])
mes = importlib.util.module_from_spec(spec2)
spec2.loader.exec_module(mes)
# make_emu_pd107 loads make_emu_sound from its own argv[1] at import time: give it that.
sys.argv = [sys.argv[1], sys.argv[2]]
spec.loader.exec_module(mep)
sys.argv = sys.argv_saved

TOP = [
    ("static uint32_t mmio_value(uint32_t a){",
     "static unsigned top_on;static uint64_t top_n[4],top_first_step[4],top_last_step[4];static uint32_t top_first_pc[4],top_last_pc[4];\n"
     "static void top_note(unsigned k){if(!top_on)return;if(!top_n[k]){top_first_pc[k]=pc;top_first_step[k]=steps;}++top_n[k];top_last_pc[k]=pc;top_last_step[k]=steps;}\n"
     "static uint32_t mmio_value(uint32_t a){"),
    # reads: 0 = past RAM, 1 = the first 32 bytes of RAM
    ("        if(p>=0x0c000000u&&p<=0x0d000000u-n){m=ram+(p-0x0c000000u);tm=rt+(p-0x0c000000u);}\n"
     "        else if(p>=0x0d000000u&&p<0x10000000u&&p%0x1000000u<=RAMB-n){m=ram+(p%0x1000000u);tm=rt+(p%0x1000000u);} /* RAM mirrors */\n",
     "        if(p>=0x0c000000u&&p<=0x0d000000u-n){m=ram+(p-0x0c000000u);tm=rt+(p-0x0c000000u);if(p<0x0c000020u)top_note(1);}\n"
     "        else if(p>=0x0d000000u&&p<0x10000000u&&p%0x1000000u<=RAMB-n){m=ram+(p%0x1000000u);tm=rt+(p%0x1000000u);if(p<0x0d000020u)top_note(0);} /* RAM mirrors */\n"),
    # writes: 2 = past RAM, 3 = the first 32 bytes of RAM
    ("        if(p>=0x0c000000u&&p<=0x0d000000u-n){m=ram+(p-0x0c000000u);tm=rt+(p-0x0c000000u);\n            if(cur_am)++am_ram;\n",
     "        if(p>=0x0c000000u&&p<=0x0d000000u-n){m=ram+(p-0x0c000000u);tm=rt+(p-0x0c000000u);\n            if(cur_am)++am_ram;if(p<0x0c000020u)top_note(3);\n"),
    ("        else if(p>=0x0d000000u&&p<0x10000000u&&p%0x1000000u<=RAMB-n){m=ram+(p%0x1000000u);tm=rt+(p%0x1000000u);if(cur_am)++am_ram;}\n",
     "        else if(p>=0x0d000000u&&p<0x10000000u&&p%0x1000000u<=RAMB-n){m=ram+(p%0x1000000u);tm=rt+(p%0x1000000u);if(cur_am)++am_ram;if(p<0x0d000020u)top_note(2);}\n"),
    ("    order_on=getenv(\"EMU_ORDER\")!=NULL;\n",
     "    order_on=getenv(\"EMU_ORDER\")!=NULL;top_on=getenv(\"EMU_TOPWATCH\")!=NULL;\n"),
    ("    if(getenv(\"EMU_TRACE\"))",
     "    if(top_on){fprintf(stderr,\"{\\\"top_watch\\\":[\");for(unsigned k=0;k<4;k++)fprintf(stderr,\"%s{\\\"what\\\":\\\"%s\\\",\\\"n\\\":%llu,\\\"first_pc\\\":\\\"%08x\\\",\\\"first_step\\\":%llu,\\\"last_pc\\\":\\\"%08x\\\",\\\"last_step\\\":%llu}\",\n"
     "        k?\",\":\"\",k==0?\"read past RAM\":k==1?\"read first 32\":k==2?\"write past RAM\":\"write first 32\",(unsigned long long)top_n[k],top_first_pc[k],(unsigned long long)top_first_step[k],top_last_pc[k],(unsigned long long)top_last_step[k]);\n"
     "        fprintf(stderr,\"]}\\n\");}\n"
     "    if(getenv(\"EMU_TRACE\"))"),
]


def main():
    src = open(sys.argv[3]).read()
    for old, new in mes.PATCHES + mep.EXTRA + TOP:
        if src.count(old) != 1:
            sys.exit('patch anchor not found once: %r' % old[:70])
        src = src.replace(old, new)
    open(sys.argv[4], 'w').write(src)


if __name__ == '__main__':
    main()
