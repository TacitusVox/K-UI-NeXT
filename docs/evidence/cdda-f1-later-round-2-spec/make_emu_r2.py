# SPDX-License-Identifier: GPL-3.0-only
"""F-1 later kinds, round 2 spec: the start-up model as round 1 ran it (emu_r3s.c, written by
docs/evidence/cdda-early-sdk-pd107-round-3-step0/make_emu_r3s.py) with one opt-in addition, EMU_LEASE2=ret2 (hex):
every time the program reaches ret2 (the return of the game's second call to its pool initializer), after the first
lease (EMU_LEASE) is in place, make the heap restart handler's three allocator calls again with EMU_LEASE's values:
allocate(placeholder), allocate(lease), release(the first result); then restore the registers and go on at ret2.
Each set of three results goes to stderr as {"lease2_calls":[...],"at_step":N,"start":K}. Without EMU_LEASE2 the
model is round 1's. Each patch names the text it expects once and stops if the source moved on.
usage: make_emu_r2.py emu_r3s.c OUT.c"""
import sys
PATCHES = [
    ("static uint8_t lease_t[16],lease_tpr;static unsigned lease_on,lease_state;\n",
     "static uint8_t lease_t[16],lease_tpr;static unsigned lease_on,lease_state;\n"
     "/* round 2 spec: EMU_LEASE2 */\n"
     "static uint32_t lease2_ret,lease2_r0[3],lease2_r[16],lease2_pr,lease2_sr;static uint8_t lease2_t[16],lease2_tpr;\n"
     "static unsigned lease2_state,lease2_n;\n"),
    ("        if(q==5){lease_ret=v[0];lease_alloc=v[1];lease_release=v[2];lease_place=v[3];lease_size=v[4];lease_on=1;}}\n",
     "        if(q==5){lease_ret=v[0];lease_alloc=v[1];lease_release=v[2];lease_place=v[3];lease_size=v[4];lease_on=1;}}\n"
     "    if(getenv(\"EMU_LEASE2\"))lease2_ret=(uint32_t)strtoul(getenv(\"EMU_LEASE2\"),NULL,16);\n"),
    ("lease_r0[0],lease_r0[1],lease_r0[2],(unsigned long long)steps);}\n",
     "lease_r0[0],lease_r0[1],lease_r0[2],(unsigned long long)steps);}\n"
     "        if(lease_on&&lease2_ret&&lease_state==4&&p==phys(lease2_ret)){\n"
     "            if(lease2_state==0){memcpy(lease2_r,r,sizeof r);memcpy(lease2_t,t,sizeof t);lease2_pr=pr;lease2_tpr=tpr;lease2_sr=sr;}\n"
     "            else lease2_r0[lease2_state-1u]=r[0];\n"
     "            if(lease2_state<3){pr=lease2_ret;tpr=0;r[4]=lease2_state==0?lease_place:lease2_state==1?lease_size:lease2_r0[0];t[4]=0;\n"
     "                pc=lease2_state==2?lease_release:lease_alloc;++lease2_state;continue;}\n"
     "            memcpy(r,lease2_r,sizeof r);memcpy(t,lease2_t,sizeof t);pr=lease2_pr;tpr=lease2_tpr;sr=lease2_sr;lease2_state=0;++lease2_n;\n"
     "            fprintf(stderr,\"{\\\"lease2_calls\\\":[\\\"%08x\\\",\\\"%08x\\\",\\\"%08x\\\"],\\\"at_step\\\":%llu,\\\"start\\\":%u}\\n\",lease2_r0[0],lease2_r0[1],lease2_r0[2],(unsigned long long)steps,lease2_n);}\n"),
]
src = open(sys.argv[1]).read()
for old, new in PATCHES:
    if src.count(old) != 1: sys.exit('patch anchor not found once: %r' % old[:60])
    src = src.replace(old, new)
open(sys.argv[2], 'w').write(src)
