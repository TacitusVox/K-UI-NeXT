#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Write emu-df.c: the F-1 study's SH-4 start-up model (docs/evidence/
cdda-f1-study-2026-12-11/emu.c, unchanged there) with opt-in additions for
the Deep Fighter RET study. Without them it behaves as before. Each anchor
must occur exactly once, or nothing is written. Not a console model.

  EMU_HITS (compile-time, default 6 as before): how many break hits end a run.
  EMU_HW=addr=value[,..] (hex): fixed, unmarked values for those hardware
      reads (a chip's identity registers). Other reads are as before.
  EMU_FN1_STOP=1: a call through 8C0000E0 with r4 = 1 (the BIOS menu) ends
      the run, as K-UI's resident does (its RET page). The caller is printed.
  EMU_FN2_HEADER=1: a call through 8C0000E0 with r4 = 2 (the disc check)
      first copies the 7 sectors that start the disc (here: the IP.BIN bytes
      the model loaded at 8C008000) to 8C008100, the firmware contract that
      the Windows CE record cites from Flycast's BIOS model. Without it the
      call writes nothing, as K-UI's resident answers it (r0 = 0).
  EMU_START=entry,r4,r5 (hex): instead of the program's entry, call one of
      its functions with those arguments; the run ends when it returns
      (to 8C00FFF0, a return address nothing else uses) and prints r0.
  EMU_SKIP=entry[=r0][,..] (hex, up to 4): a call to that function returns at
      once, with r0 = 0 or the value given (a step the model cannot run).
  EMU_PAGES=1: on stderr, the runs of 8 KiB pages from 8C424000 up that
      the run wrote (any store), to set beside a console RAM map.
  EMU_HOT=1: on stderr, the 16 most executed 16-byte code spans of the
      run's last half (where a run that ends at its step limit is waiting).
  Every call through 8C0000E0 is listed on stderr: r4, the caller, the step.

usage: python3 -I patch_emu.py <F-1 emu.c> <output emu-df.c>
"""
import sys

src = open(sys.argv[1], encoding='ascii').read()


def once(old, new):
    global src
    n = src.count(old)
    if n != 1:
        sys.exit('anchor found %d times: %r' % (n, old[:60]))
    src = src.replace(old, new)


once('#include <string.h>\n',
     '#include <string.h>\n#ifndef EMU_HITS\n#define EMU_HITS 6\n#endif\n')
once('static uint32_t mmio_value(uint32_t a){',
     'static uint32_t hw_at[16],hw_val[16];static unsigned hw_n;static uint64_t hw_fixed;\n'
     'static uint32_t e0_r4[64],e0_pr[64],fn1_pr;static uint64_t e0_step[64];static unsigned e0_n;\n'
     'static uint32_t *hot;static uint64_t hot_from;static uint32_t start_at,skip_at[4],skip_r0[4];static unsigned skip_n;static uint8_t page_w[2048];\n'
     'static uint32_t mmio_value(uint32_t a){')
once('        ++mmio_reads;*mark=1;if(mm_n<16)mm_last[mm_n++]=a;',
     '        for(unsigned i=0;i<hw_n;i++)if(hw_at[i]==a){*mark=0;++hw_fixed;return hw_val[i];}\n'
     '        ++mmio_reads;*mark=1;if(mm_n<16)mm_last[mm_n++]=a;')
once('if(++hits>=6)stop=1,why="six hits";',
     'if(++hits>=EMU_HITS)stop=1,why="hit limit";')
once('        if(p>=0x0c001000u&&p<0x0c001050u){ /* a firmware call */\n',
     '        if(p>=0x0c001000u&&p<0x0c001050u){ /* a firmware call */\n'
     '            if(p>=0x0c001040u){ /* through 8C0000E0 */\n'
     '                if(e0_n<64){e0_r4[e0_n]=r[4];e0_pr[e0_n]=pr;e0_step[e0_n]=steps;}++e0_n;\n'
     '                if(r[4]==1u&&getenv("EMU_FN1_STOP")){stop=1;why="function 1 (the BIOS menu)";fn1_pr=pr;break;}\n'
     '                if(r[4]==2u&&getenv("EMU_FN2_HEADER"))memmove(ram+0x8100u,ram+0x8000u,0x3800u);\n'
     '            }\n')
once('    order_on=getenv("EMU_ORDER")!=NULL;\n',
     '    order_on=getenv("EMU_ORDER")!=NULL;\n'
     '    if(getenv("EMU_HOT")){hot=calloc(RAMB/16u,4);hot_from=max/2u;}\n'
     '    uint32_t start_r4=0,start_r5=0;\n'
     '    if(getenv("EMU_START")){char *e=getenv("EMU_START");start_at=(uint32_t)strtoul(e,&e,16);\n'
     '        if(*e!=\',\')return 2;start_r4=(uint32_t)strtoul(e+1,&e,16);if(*e!=\',\')return 2;start_r5=(uint32_t)strtoul(e+1,&e,16);}\n'
     '    if(getenv("EMU_SKIP")){char *e=getenv("EMU_SKIP");while(*e&&skip_n<4){skip_at[skip_n]=(uint32_t)strtoul(e,&e,16)&0x1fffffffu;\n'
     '        if(*e==\'=\')skip_r0[skip_n]=(uint32_t)strtoul(e+1,&e,16);++skip_n;if(*e==\',\')e++;else break;}}\n'
     '    if(getenv("EMU_HW")){char *e=getenv("EMU_HW");\n'
     '        while(*e&&hw_n<16){hw_at[hw_n]=(uint32_t)strtoul(e,&e,16);if(*e!=\'=\')return 2;\n'
     '            hw_val[hw_n++]=(uint32_t)strtoul(e+1,&e,16);if(*e==\',\')e++;}}\n')
once('    if(!m){++mmio_writes;return;}\n',
     '    if(!m){++mmio_writes;return;}\n'
     '    if(m>=ram&&m<ram+RAMB)page_w[(m-ram)>>13]=1;\n')
once('    unsigned hits=0;uint64_t limit=max;\n',
     '    if(start_at){pc=start_at;r[4]=start_r4;r[5]=start_r5;t[4]=0;t[5]=0;pr=0x8c00fff0u;tpr=0;}\n'
     '    unsigned hits=0;uint64_t limit=max;\n')
once('        if(p>=0x0c001000u&&p<0x0c001050u){ /* a firmware call */\n            if(p>=0x0c001040u)',
     '        if(start_at&&p==0x0c00fff0u){stop=1;why="the call returned";break;}\n'
     '        {unsigned q=0;while(q<skip_n&&skip_at[q]!=p)++q;if(q<skip_n){r[0]=skip_r0[q];t[0]=0;pc=pr;continue;}}\n'
     '        if(p>=0x0c001000u&&p<0x0c001050u){ /* a firmware call */\n            if(p>=0x0c001040u)')
once('        ring_pc[ring_n&63u]=pc;ring_op[ring_n&63u]=op;++ring_n;\n',
     '        ring_pc[ring_n&63u]=pc;ring_op[ring_n&63u]=op;++ring_n;\n'
     '        if(hot&&steps>=hot_from)++hot[(p-0x0c000000u)/16u];\n')
once('    if(getenv("EMU_TRACE"))',
     '    fprintf(stderr,"{\\"r0\\":\\"%08x\\",\\"e0_calls\\":%u,\\"fixed_hw_reads\\":%llu,\\"fn1_caller\\":\\"%08x\\",\\"calls\\":[",r[0],e0_n,(unsigned long long)hw_fixed,fn1_pr);\n'
     '    for(unsigned i=0;i<e0_n&&i<64;i++)fprintf(stderr,"%s{\\"r4\\":\\"%08x\\",\\"caller\\":\\"%08x\\",\\"step\\":%llu}",i?",":"",e0_r4[i],e0_pr[i],(unsigned long long)e0_step[i]);\n'
     '    fprintf(stderr,"]}\\n");\n'
     '    if(getenv("EMU_PAGES")){fprintf(stderr,"{\\"written_8k_runs_from_8c424000\\":[");int first=1;\n'
     '        for(unsigned i=0x424000u>>13;i<2048u;){if(!page_w[i]){++i;continue;}unsigned j=i;while(j<2048u&&page_w[j])++j;\n'
     '            fprintf(stderr,"%s[\\"%08x\\",\\"%08x\\"]",first?"":",",0x8c000000u+(i<<13),0x8c000000u+(j<<13));first=0;i=j;}\n'
     '        fprintf(stderr,"]}\\n");}\n'
     '    if(hot){fprintf(stderr,"{\\"hot\\":[");for(int k=0;k<16;k++){uint32_t best=0,bi=0;\n'
     '        for(uint32_t i=0;i<RAMB/16u;i++)if(hot[i]>best){best=hot[i];bi=i;}\n'
     '        if(!best)break;fprintf(stderr,"%s{\\"at\\":\\"%08x\\",\\"count\\":%u}",k?",":"",0x8c000000u+bi*16u,best);hot[bi]=0;}\n'
     '        fprintf(stderr,"]}\\n");}\n'
     '    if(getenv("EMU_TRACE"))')
open(sys.argv[2], 'w', encoding='ascii').write(src)
