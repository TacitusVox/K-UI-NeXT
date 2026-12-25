#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Write emu_pd107.c: the CART sound-buffer study's model with one more option.

usage: python3 -I make_emu_pd107.py <make_emu_sound.py> <docs/evidence/cdda-f1-study-2026-12-11/emu.c> <out.c>

It first applies make_emu_sound.py's patches (EMU_HW, EMU_SKIP, EMU_LEASE,
EMU_ALLOCLOG; see its docstring), then adds:

EMU_JUMP=from=to[,from=to ...]  (hex, up to 8)
    Reaching `from` goes on at `to` instead, registers unchanged. Used to step
    past a wait for a word that only an interrupt changes (the model has no
    interrupts), e.g. a vertical-blank counter. Counted per pair, printed in
    the allocator log's line as "jumps".

EMU_FS=open,read,sizes  (hex, hex, path)
    A stand-in for the game's file system, which needs a drive the model does
    not have. Entering `open` (r4 = the file's name) returns a handle record
    at 8C001800 that holds only what the disc's directory says: the bytes at
    +12, the sectors at +16 and the open flag at +72; or 0 if the name is not
    in `sizes` (lines "NAME BYTES", from the disc's inventory). Entering
    `read` returns 0 ("done") at once and loads nothing: the model's buffers
    stay as they were. Each open and read is logged to stderr.

Without EMU_JUMP and EMU_FS set, the output is make_emu_sound.py's model's output.
"""
import importlib.util, sys

spec = importlib.util.spec_from_file_location('make_emu_sound', sys.argv[1])
mes = importlib.util.module_from_spec(spec)
spec.loader.exec_module(mes)

EXTRA = [
    ("static uint32_t mmio_value(uint32_t a){",
     "static uint32_t jump_from[8],jump_to[8];static unsigned jump_n;static uint64_t jump_hits[8];\n"
     "static uint32_t fs_open,fs_read;static unsigned fs_on,fs_n;static char fs_name[256][40];static uint32_t fs_bytes[256];\n"
     "static uint32_t mmio_value(uint32_t a){"),
    ("    order_on=getenv(\"EMU_ORDER\")!=NULL;\n",
     "    order_on=getenv(\"EMU_ORDER\")!=NULL;\n"
     "    if(getenv(\"EMU_JUMP\")){char *e=getenv(\"EMU_JUMP\");\n"
     "        while(*e&&jump_n<8){jump_from[jump_n]=(uint32_t)strtoul(e,&e,16)&0x1fffffffu;if(*e=='=')++e;jump_to[jump_n++]=(uint32_t)strtoul(e,&e,16);if(*e==',')++e;}}\n"
     "    if(getenv(\"EMU_FS\")){char *e=getenv(\"EMU_FS\");fs_open=(uint32_t)strtoul(e,&e,16)&0x1fffffffu;if(*e==',')++e;\n"
     "        fs_read=(uint32_t)strtoul(e,&e,16)&0x1fffffffu;if(*e==',')++e;FILE *z=fopen(e,\"r\");\n"
     "        if(z){while(fs_n<256&&fscanf(z,\"%39s %u\",fs_name[fs_n],&fs_bytes[fs_n])==2)++fs_n;fclose(z);fs_on=1;}}\n"),
    ("        uint32_t p=phys(pc);\n        {unsigned s_;",
     "        uint32_t p=phys(pc);\n"
     "        {unsigned j_;for(j_=0;j_<jump_n;j_++)if(p==jump_from[j_]){++jump_hits[j_];pc=jump_to[j_];p=phys(pc);break;}}\n"
     "        if(fs_on&&p==fs_open){char nm[64];unsigned k_=0,f_;uint32_t q_=phys(r[4]);\n"
     "            while(k_<63&&q_>=0x0c000000u&&q_<0x0d000000u&&ram[q_-0x0c000000u]){nm[k_++]=(char)ram[q_-0x0c000000u];++q_;}nm[k_]=0;\n"
     "            const char *b_=strrchr(nm,'/');b_=b_?b_+1:nm;\n"
     "            for(f_=0;f_<fs_n;f_++)if(!strcasecmp(fs_name[f_],b_))break;\n"
     "            if(f_<fs_n){memset(ram+0x1800u,0,128);memset(rt+0x1800u,0,128);uint32_t v_=fs_bytes[f_];memcpy(ram+0x180cu,&v_,4);\n"
     "                v_=(fs_bytes[f_]+2047u)>>11;memcpy(ram+0x1810u,&v_,4);ram[0x1848u]=1;r[0]=0x8c001800u;}else r[0]=0;\n"
     "            fprintf(stderr,\"{\\\"fs_open\\\":\\\"%s\\\",\\\"bytes\\\":%d,\\\"caller\\\":\\\"%08x\\\",\\\"step\\\":%llu}\\n\",nm,f_<fs_n?(int)fs_bytes[f_]:-1,pr,(unsigned long long)steps);\n"
     "            t[0]=0;pc=pr;++steps;continue;}\n"
     "        if(fs_on&&p==fs_read){fprintf(stderr,\"{\\\"fs_read\\\":%u,\\\"buffer\\\":\\\"%08x\\\",\\\"caller\\\":\\\"%08x\\\",\\\"step\\\":%llu}\\n\",r[5],r[6],pr,(unsigned long long)steps);\n"
     "            r[0]=0;t[0]=0;pc=pr;++steps;continue;}\n"
     "        {unsigned s_;"),
    ("\"],\\\"entries\\\":%u,",
     "\"],\\\"jumps\\\":[%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu],\\\"entries\\\":%u,"),
    (",alog_n,(unsigned long long)hw_hits,",
     ",(unsigned long long)jump_hits[0],(unsigned long long)jump_hits[1],(unsigned long long)jump_hits[2],(unsigned long long)jump_hits[3],"
     "(unsigned long long)jump_hits[4],(unsigned long long)jump_hits[5],(unsigned long long)jump_hits[6],(unsigned long long)jump_hits[7],alog_n,(unsigned long long)hw_hits,"),
]


def main():
    src = open(sys.argv[2]).read()
    for old, new in mes.PATCHES + EXTRA:
        if src.count(old) != 1:
            sys.exit('patch anchor not found once: %r' % old[:60])
        src = src.replace(old, new)
    src = src.replace('/* Scratch host tool for the F-1 study:',
                      '/* emu_pd107.c: written by make_emu_pd107.py (PenPen memory check,\n'
                      ' * 13 December 2026) from the F-1 study\'s emu.c, with the CART\n'
                      ' * sound-buffer study\'s patches. Original header:\n * Scratch host tool for the F-1 study:', 1)
    open(sys.argv[3], 'w').write(src)


if __name__ == '__main__':
    main()
