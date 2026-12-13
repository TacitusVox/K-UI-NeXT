#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Write emu_sound.c: the F-1 start-up model with three opt-in additions.

usage: python3 -I make_emu_sound.py <docs/evidence/cdda-f1-study-2026-12-11/emu.c> <out.c>

Each patch names the text it expects and stops if the source moved on.
Without the new variables set, the model's output is unchanged.

EMU_HW=addr=value[,addr=value ...]  (hex, up to 8)
    A hardware read of exactly that address returns that value, unmarked.
    Used for the graphics chip's ID and revision, which the model cannot know.
EMU_LEASE=ret,allocate,release,placeholder,lease  (hex)
    The first time the program reaches ret (the pool initializer's return),
    make the stage's three allocator calls: allocate(placeholder),
    allocate(lease), release(first result); then restore the registers and
    go on at ret. The three results go to stderr.
EMU_ALLOCLOG=entry[,entry]  (hex)
    Every entry to the allocator (and to the release routine, if given): the
    size or pointer in r4, the caller, and r0 when it returns. To stderr.
EMU_SKIP=addr=r0[,addr=r0 ...]  (hex, up to 4)
    Entering addr returns at once to the caller with that r0. Used for the
    disc library's set-up, which needs a drive the model does not have.
A break also writes r0, r5, r6 and r12 to stderr.
"""
import sys

PATCHES = [
    # 1. declarations, before mmio_value
    ("static uint32_t mmio_value(uint32_t a){",
     "/* this study: EMU_HW, EMU_LEASE, EMU_ALLOCLOG */\n"
     "static uint32_t hw_at[8],hw_val[8];static unsigned hw_n;static uint64_t hw_hits;\n"
     "static uint32_t skip_at[4],skip_r0[4];static unsigned skip_n;static uint64_t skip_hits[4];\n"
     "static uint32_t lease_ret,lease_alloc,lease_release,lease_place,lease_size,lease_r0[3],lease_r[16],lease_pr,lease_sr;\n"
     "static uint8_t lease_t[16],lease_tpr;static unsigned lease_on,lease_state;\n"
     "static uint32_t alog_at[2],alog_pending;static unsigned alog_n,alog_k,alog_open;\n"
     "static struct{uint32_t kind,r4,pr,r0;uint64_t step;}alog[64];\n"
     "static uint32_t mmio_value(uint32_t a){"),
    # 2. fixed answers for named hardware reads
    ("        if(a==0xff00001cu){*mark=0;return 0x00000909u;}\n",
     "        if(a==0xff00001cu){*mark=0;return 0x00000909u;}\n"
     "        {unsigned h_;for(h_=0;h_<hw_n;h_++)if(a==hw_at[h_]){*mark=0;++hw_hits;return hw_val[h_];}}\n"),
    # 3. options
    ("    order_on=getenv(\"EMU_ORDER\")!=NULL;\n",
     "    order_on=getenv(\"EMU_ORDER\")!=NULL;\n"
     "    if(getenv(\"EMU_HW\")){char *e=getenv(\"EMU_HW\");\n"
     "        while(*e&&hw_n<8){hw_at[hw_n]=(uint32_t)strtoul(e,&e,16);if(*e=='=')++e;hw_val[hw_n++]=(uint32_t)strtoul(e,&e,16);if(*e==',')++e;}}\n"
     "    if(getenv(\"EMU_SKIP\")){char *e=getenv(\"EMU_SKIP\");\n"
     "        while(*e&&skip_n<4){skip_at[skip_n]=(uint32_t)strtoul(e,&e,16)&0x1fffffffu;if(*e=='=')++e;skip_r0[skip_n++]=(uint32_t)strtoul(e,&e,16);if(*e==',')++e;}}\n"
     "    if(getenv(\"EMU_LEASE\")){char *e=getenv(\"EMU_LEASE\");uint32_t v[5];unsigned q=0;\n"
     "        while(*e&&q<5){v[q++]=(uint32_t)strtoul(e,&e,16);if(*e==',')++e;}\n"
     "        if(q==5){lease_ret=v[0];lease_alloc=v[1];lease_release=v[2];lease_place=v[3];lease_size=v[4];lease_on=1;}}\n"
     "    if(getenv(\"EMU_ALLOCLOG\")){char *e=getenv(\"EMU_ALLOCLOG\");\n"
     "        while(*e&&alog_k<2){alog_at[alog_k++]=(uint32_t)strtoul(e,&e,16)&0x1fffffffu;if(*e==',')++e;}}\n"),
    # 4. the lease, the log and the break's registers, at the top of each step
    ("        uint32_t p=phys(pc);\n        for(unsigned i=0;i<nb;i++)if(p==brk[i]){\n",
     "        uint32_t p=phys(pc);\n"
     "        {unsigned s_;for(s_=0;s_<skip_n;s_++)if(p==skip_at[s_])break;\n"
     "         if(s_<skip_n){++skip_hits[s_];r[0]=skip_r0[s_];t[0]=0;pc=pr;++steps;continue;}}\n"
     "        if(alog_k&&alog_open&&p==phys(alog_pending)){if(alog_n<=64u)alog[alog_n-1u].r0=r[0];alog_open=0;}\n"
     "        if(lease_on&&lease_state<4&&p==phys(lease_ret)){\n"
     "            if(lease_state==0){memcpy(lease_r,r,sizeof r);memcpy(lease_t,t,sizeof t);lease_pr=pr;lease_tpr=tpr;lease_sr=sr;}\n"
     "            else lease_r0[lease_state-1u]=r[0];\n"
     "            if(lease_state<3){pr=lease_ret;tpr=0;r[4]=lease_state==0?lease_place:lease_state==1?lease_size:lease_r0[0];t[4]=0;\n"
     "                pc=lease_state==2?lease_release:lease_alloc;++lease_state;continue;}\n"
     "            memcpy(r,lease_r,sizeof r);memcpy(t,lease_t,sizeof t);pr=lease_pr;tpr=lease_tpr;sr=lease_sr;lease_state=4;\n"
     "            fprintf(stderr,\"{\\\"lease_calls\\\":[\\\"%08x\\\",\\\"%08x\\\",\\\"%08x\\\"],\\\"at_step\\\":%llu}\\n\",lease_r0[0],lease_r0[1],lease_r0[2],(unsigned long long)steps);}\n"
     "        if(alog_k){\n"
     "            for(unsigned j=0;j<alog_k;j++)if(p==alog_at[j]&&!alog_open){if(alog_n<64u){alog[alog_n].kind=j;alog[alog_n].r4=r[4];alog[alog_n].pr=pr;\n"
     "                alog[alog_n].r0=0xffffffffu;alog[alog_n].step=steps;}++alog_n;alog_pending=pr;alog_open=1;}}\n"
     "        for(unsigned i=0;i<nb;i++)if(p==brk[i]){\n"
     "            fprintf(stderr,\"{\\\"hit\\\":\\\"%08x\\\",\\\"steps\\\":%llu,\\\"r0\\\":\\\"%08x\\\",\\\"r5\\\":\\\"%08x\\\",\\\"r6\\\":\\\"%08x\\\",\\\"r12\\\":\\\"%08x\\\",\\\"m0\\\":%u,\\\"m5\\\":%u,\\\"m12\\\":%u}\\n\",\n"
     "                pc,(unsigned long long)steps,r[0],r[5],r[6],r[12],t[0],t[5],t[12]);\n"),
    # 5. print the log and the hardware answers at the end
    ("    if(getenv(\"EMU_TRACE\"))",
     "    if(alog_k){fprintf(stderr,\"{\\\"alloc_log\\\":[\");\n"
     "        for(unsigned i=0;i<alog_n&&i<64u;i++)fprintf(stderr,\"%s{\\\"kind\\\":\\\"%s\\\",\\\"r4\\\":\\\"%08x\\\",\\\"caller\\\":\\\"%08x\\\",\\\"r0\\\":\\\"%08x\\\",\\\"step\\\":%llu}\",\n"
     "            i?\",\":\"\",alog[i].kind?\"release\":\"allocate\",alog[i].r4,alog[i].pr,alog[i].r0,(unsigned long long)alog[i].step);\n"
     "        fprintf(stderr,\"],\\\"entries\\\":%u,\\\"hw_answers\\\":%llu,\\\"skips\\\":[%llu,%llu,%llu,%llu],\\\"steps\\\":%llu,\\\"end\\\":\\\"%s\\\",\\\"pc\\\":\\\"%08x\\\"}\\n\",alog_n,(unsigned long long)hw_hits,\n"
     "            (unsigned long long)skip_hits[0],(unsigned long long)skip_hits[1],(unsigned long long)skip_hits[2],(unsigned long long)skip_hits[3],\n"
     "            (unsigned long long)steps,stop?why:\"step limit\",pc);}\n"
     "    if(getenv(\"EMU_TRACE\"))"),
]


def main():
    src = open(sys.argv[1]).read()
    for old, new in PATCHES:
        if src.count(old) != 1:
            sys.exit('patch anchor not found once: %r' % old[:60])
        src = src.replace(old, new)
    src = src.replace('/* Scratch host tool for the F-1 study:',
                      '/* emu_sound.c: written by make_emu_sound.py from the F-1 study\'s emu.c\n'
                      ' * (CART sound-buffer study, 13 December 2026). Original header:\n * Scratch host tool for the F-1 study:', 1)
    open(sys.argv[2], 'w').write(src)


if __name__ == '__main__':
    main()
