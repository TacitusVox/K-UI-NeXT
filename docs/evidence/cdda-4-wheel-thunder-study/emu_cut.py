#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""emu_cut.py EMU.C OUT.c: the start-up model of ../cdda-f1-study-2026-12-11/emu.c with four more options.
  EMU_CUT=BYTES (decimal): the file's last BYTES are not loaded, as with the page's short start; the memory there is empty,
      or random and marked unknown with EMU_SEED.
  EMU_RWATCH=FROM,TO (hex): counts the reads and writes the program makes in that range, with the first eight places
      (program counters) of each.
  EMU_POKE=ADDRESS=WORD,... (hex): these words of the loaded program are changed first, as a reader's memory row would.
  EMU_TB=1: at the first break, every branch so far whose condition came from a hardware or firmware answer: place x times.
  Nothing else changes."""
import sys
s = open(sys.argv[1]).read()


def once(old, new):
    global s
    assert s.count(old) == 1, (s.count(old), old[:70])
    s = s.replace(old, new)


once("static uint32_t rd(uint32_t a,unsigned n,uint8_t *mark){\n    uint32_t p=phys(a),v=0;uint8_t *m=NULL,*tm=NULL;\n",
     "static uint32_t rw_from,rw_to,rw_pc[2][8];static uint64_t rw_n[2];static unsigned rw_k[2];static unsigned rw_fetch;\n"
     "static void rw_note(unsigned k,uint32_t p,unsigned n){if(!rw_to||rw_fetch||p>=rw_to||p+n<=rw_from)return;++rw_n[k];\n"
     "    for(unsigned i=0;i<rw_k[k];i++)if(rw_pc[k][i]==pc)return;\n    if(rw_k[k]<8u)rw_pc[k][rw_k[k]++]=pc;}\n"
     "static uint32_t rd(uint32_t a,unsigned n,uint8_t *mark){\n    uint32_t p=phys(a),v=0;uint8_t *m=NULL,*tm=NULL;\n    if(area_ok(a))rw_note(0,p,n);\n")
once("static void wr(uint32_t a,uint32_t v,unsigned n,uint8_t mark){\n    uint32_t p=phys(a);uint8_t *m=NULL,*tm=NULL;\n",
     "static void wr(uint32_t a,uint32_t v,unsigned n,uint8_t mark){\n    uint32_t p=phys(a);uint8_t *m=NULL,*tm=NULL;\n    if(area_ok(a))rw_note(1,p,n);\n")
once("    size_t n=fread(ram+0x10000u,1,RAMB-0x10000u,f);fclose(f);\n",
     "    size_t n=fread(ram+0x10000u,1,RAMB-0x10000u,f);fclose(f);\n"
     "    if(getenv(\"EMU_CUT\")){size_t cut_=(size_t)strtoul(getenv(\"EMU_CUT\"),0,10);if(cut_>=n)return 2;n-=cut_;memset(ram+0x10000u+n,0,cut_);}\n"
     "    if(getenv(\"EMU_POKE\")){char *e=getenv(\"EMU_POKE\");while(*e){uint32_t a_=(uint32_t)strtoul(e,&e,16)&0x1fffffffu;if(*e=='=')++e;\n"
     "        uint32_t v_=(uint32_t)strtoul(e,&e,16);if(*e==',')++e;if(a_<0x0c010000u||a_>0x0cfffffcu)return 2;memcpy(ram+(a_-0x0c000000u),&v_,4);}}\n"
     "    if(getenv(\"EMU_RWATCH\")){char *e=getenv(\"EMU_RWATCH\");rw_from=(uint32_t)strtoul(e,&e,16)&0x1fffffffu;if(*e==',')rw_to=(uint32_t)strtoul(e+1,0,16)&0x1fffffffu;}\n")
once("    if(watch_n){fprintf(stderr,\"{\\\"watch\\\":[\");",
     "    if(rw_to){fprintf(stderr,\"{\\\"range\\\":\\\"%08x-%08x\\\",\\\"reads\\\":%llu,\\\"read_by\\\":[\",rw_from,rw_to,(unsigned long long)rw_n[0]);\n"
     "        for(unsigned i=0;i<rw_k[0];i++)fprintf(stderr,\"%s\\\"%08x\\\"\",i?\",\":\"\",rw_pc[0][i]);\n"
     "        fprintf(stderr,\"],\\\"writes\\\":%llu,\\\"written_by\\\":[\",(unsigned long long)rw_n[1]);\n"
     "        for(unsigned i=0;i<rw_k[1];i++)fprintf(stderr,\"%s\\\"%08x\\\"\",i?\",\":\"\",rw_pc[1][i]);fprintf(stderr,\"]}\\n\");}\n"
     "    if(watch_n){fprintf(stderr,\"{\\\"watch\\\":[\");")
once("static void tbranch(uint32_t at){if(tT){++tbranches;if(n_tb<8)first_tb[n_tb++]=at;}}",
     "static uint32_t all_tb[512];static unsigned long all_n[512];static unsigned n_all;\n"
     "static void tbranch(uint32_t at){if(tT){++tbranches;if(n_tb<8)first_tb[n_tb++]=at;unsigned i=0;while(i<n_all&&all_tb[i]!=at)i++;\n"
     "    if(i<n_all)all_n[i]++;else if(n_all<512){all_tb[n_all]=at;all_n[n_all++]=1;}}}")
once('            if(!hits&&after)limit=steps+after;\n',
     '            if(!hits&&getenv("EMU_TB")){fprintf(stderr,"{\\"console_branches\\":[");for(unsigned i_=0;i_<n_all;i_++)'
     'fprintf(stderr,"%s\\"%08x x%lu\\"",i_?",":"",all_tb[i_],all_n[i_]);fprintf(stderr,"]}\\n");}\n'
     '            if(!hits&&after)limit=steps+after;\n')
open(sys.argv[2], "w").write(s)
