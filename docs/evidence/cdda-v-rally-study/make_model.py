#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Add four options to the shared start-up model for the V-Rally study.

usage: make_model.py EMU_IN.c EMU_OUT.c

EMU_IN.c is the model that ../cdda-odd-yamazaki/model.sh builds (its hash
is checked by model.sh before this runs). The new options change nothing
when they are not set:

EMU_POKES=addr:old:new[,addr:old:new ...]
    halfwords of the loaded image checked and replaced before the first
    step, as the stage's memory-fit row does it.
EMU_PLACE=hook,begin,end
    counts the program's writes into [begin,end) before and after it first
    reaches the hook, and the first writer of each; at the hook, whether
    every byte of the place is zero.
EMU_R0=address
    prints R0 each time the program reaches the address (at most 8).
EMU_MEMSEED=n
    fills the memory outside the program and its IP with random bytes and
    leaves the registers and every hardware answer as they are without it.
    (The model's own EMU_SEED makes those random too.)
"""
import sys


def put(text, at, new):
    assert text.count(at) == 1, at[:60]
    return text.replace(at, new)


def main():
    s = open(sys.argv[1]).read()
    s = put(s, "static int stop;static const char *why=\"\";\n", """static int stop;static const char *why="";
static uint32_t pl_hook,pl_lo,pl_hi,r0_at,r0_n;static int pl_seen,pl_zero=-1;static uint64_t pl_w[2];static uint32_t pl_pc[2],pl_a[2];
""")
    s = put(s, "    if(a==0xff000038u)qacr[0]=v;\n", """    if(pl_hi&&m>=ram&&m<ram+RAMB){uint32_t q=(uint32_t)(m-ram)+0x0c000000u;
        if(q<pl_hi&&q+n>pl_lo){unsigned k=pl_seen?1u:0u;if(!pl_w[k]++){pl_pc[k]=pc;pl_a[k]=q;}}}
    if(a==0xff000038u)qacr[0]=v;
""")
    s = put(s, "    size_t n=fread(ram+0x10000u,1,RAMB-0x10000u,f);fclose(f);\n",
            """    size_t n=fread(ram+0x10000u,1,RAMB-0x10000u,f);fclose(f);
    if(getenv("EMU_POKES")){char *e=getenv("EMU_POKES");
        while(*e){uint32_t a=(uint32_t)strtoul(e,&e,16)&0xffffffu;++e;unsigned o=(unsigned)strtoul(e,&e,16);++e;
            unsigned v=(unsigned)strtoul(e,&e,16);if(*e==',')++e;
            if((ram[a]|ram[a+1]<<8)!=(int)o){fprintf(stderr,"poke mismatch at %06x\\n",a);return 2;}
            ram[a]=(uint8_t)v;ram[a+1]=(uint8_t)(v>>8);}}
    if(getenv("EMU_PLACE")){char *e=getenv("EMU_PLACE");pl_hook=(uint32_t)strtoul(e,&e,16)&0x1fffffffu;++e;
        pl_lo=(uint32_t)strtoul(e,&e,16)&0x1fffffffu;++e;pl_hi=(uint32_t)strtoul(e,&e,16)&0x1fffffffu;}
    if(getenv("EMU_R0"))r0_at=(uint32_t)strtoul(getenv("EMU_R0"),0,16)&0x1fffffffu;
""")
    s = put(s, "    pc=0x8c010000u;r[15]=0x8c00f400u;", """    if(getenv("EMU_MEMSEED")){seed=strtoull(getenv("EMU_MEMSEED"),0,0);if(seed){seed=seed*0x9E3779B97F4A7C15ULL+1u;
        for(uint32_t i=0x10000u+(uint32_t)n;i<RAMB;i++){ram[i]=(uint8_t)rnd();rt[i]=1;}
        for(uint32_t i=0x8000u+(uint32_t)ipn;i<0x10000u;i++){ram[i]=(uint8_t)rnd();rt[i]=1;}
        for(uint32_t i=0x2000u;i<0x8000u;i++)ram[i]=(uint8_t)rnd();
        seed=0;}}
    pc=0x8c010000u;r[15]=0x8c00f400u;""")
    s = put(s, "        for(unsigned i=0;i<nb;i++)if(p==brk[i]){\n", """        if(pl_hi&&!pl_seen&&p==pl_hook){pl_seen=1;pl_zero=1;for(uint32_t q=pl_lo;q<pl_hi;q++)if(ram[q-0x0c000000u]){pl_zero=0;break;}}
        if(r0_at&&p==r0_at&&r0_n<8){++r0_n;fprintf(stderr,"{\\"r0_at\\":\\"%08x\\",\\"r0\\":\\"%08x\\",\\"step\\":%llu}\\n",pc,r[0],(unsigned long long)steps);}
        for(unsigned i=0;i<nb;i++)if(p==brk[i]){
""")
    s = put(s, "    if(!stop&&steps>=limit)why=\"step limit\";\n", """    if(!stop&&steps>=limit)why="step limit";
    if(pl_hi)fprintf(stderr,"{\\"place\\":[\\"%08x\\",\\"%08x\\"],\\"hook_reached\\":%d,\\"zero_at_hook\\":%d,\\"writes_before\\":%llu,\\"first_before\\":[\\"%08x\\",\\"%08x\\"],"
        "\\"writes_after\\":%llu,\\"first_after\\":[\\"%08x\\",\\"%08x\\"]}\\n",pl_lo,pl_hi,pl_seen,pl_zero,(unsigned long long)pl_w[0],pl_pc[0],pl_a[0],
        (unsigned long long)pl_w[1],pl_pc[1],pl_a[1]);
""")
    open(sys.argv[2], "w").write(s)


main()
