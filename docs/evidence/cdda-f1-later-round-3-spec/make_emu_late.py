#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Write emu_late.c: round 3 step 0's start-up model (emu_r3s.c, made by make_emu_r3s.py) with one more
opt-in option for the late route bind study (F-1's later kinds, round 3).

usage: python3 -I make_emu_late.py <emu_r3s.c> <out.c>

EMU_LATE=1   Everything below goes to stderr as JSON lines at the end of the run. Addresses, values of
             registers and counts only; nothing of a program's bytes.
  vbr_log    every change of VBR (step, pc, old, new, before or after the first break).
  table_log  writes that touch the live interrupt area [VBR+0x100, VBR+0x660) with the VBR of that moment, in
             episodes (a new episode starts 20,000 steps after the last such write): its first and last step,
             how many writes, the lowest and highest byte, the first write's pc, PR and SR, how many of the
             writes touched the ERI and RXI entries (VBR+0x25C, VBR+0x260), and the two entries' values after
             the episode's last write. Counted apart before and after the first break.
  fw_log     each firmware call after the first break: step, vector, r4 to r7, caller, SR (the first 512;
             totals per vector).
  reg_log    after the first break, each write to an on-chip register (FF000000 and up) and to the system
             chip's interrupt masks (A05F6900..A05F693F): step, pc, address, value, bytes (the first 1,024;
             the total), and before the first break only their count.
  cache      OCBI, OCBP, OCBWB executed (count, first pc and step, lowest and highest address), and writes to
             the instruction and operand cache address arrays (F0000000.., F4000000..), before and after the
             first break; every write to CCR (FF00001C) with its value, pc and step.
EMU_MARKS=addr[,addr ...]  (hex, up to 24) with EMU_LATE: each time the program reaches one of these addresses
             after the first break: step, the address, PR, SR, r4, r5 (the first 256; the total per address).
EMU_DUMPAT=path:step[,step ...]  (up to 8 steps) at each step, the model's 16 MiB of RAM to path.N (N from 1)
             and VBR, SR, pc to stderr. A dump holds the program as the model has it then: scratch only.
EMU_GUARD=lo,hi  (hex, physical addresses) with EMU_LATE: writes into [lo, hi) after the first break: the
             count and the first one's pc and step. Used for the lease's payload, which nothing in the model
             should write (no reader code runs in the model).
Without these variables the output is make_emu_r3s.py's model's output.
"""
import sys

PATCHES = [
    # declarations and the collectors
    ("static uint32_t mmio_value(uint32_t a){",
     r'''/* round 3 late-bind study: EMU_LATE, EMU_MARKS, EMU_DUMPAT, EMU_GUARD */
static unsigned late_on;
static struct{uint64_t step;uint32_t pc,old,now;uint8_t after;}lvbr[32];static unsigned lvbr_n;
static struct{uint64_t first,last,n,eri_n,rxi_n;uint32_t lo,hi,pc,pr,sr,eri,rxi,vbr;uint8_t after;}ltab[64];static unsigned ltab_n;static uint64_t ltab_total[2];
static struct{uint64_t step;uint8_t vec;uint32_t r4,r5,r6,r7,pr,sr;}lfw[512];static unsigned lfw_n;static uint64_t lfw_total[5];
static struct{uint64_t step;uint32_t pc,a,v;uint8_t n;}lreg[1024];static unsigned lreg_n;static uint64_t lreg_total[2];
static struct{uint64_t n,step;uint32_t pc,lo,hi;}lcop[3][2],lcarr[2][2];
static struct{uint64_t step;uint32_t pc,v;uint8_t after;}lccr[32];static unsigned lccr_n;
static uint32_t lmark_at[24];static unsigned lmark_k;static uint64_t lmark_total[24];
static struct{uint64_t step;uint32_t at,pr,sr,r4,r5;}lmark[256];static unsigned lmark_n;
static uint64_t ldump_step[8];static unsigned ldump_k,ldump_i;static char ldump_path[900];
static uint32_t lguard_lo,lguard_hi;static uint64_t lguard_n,lguard_step;static uint32_t lguard_pc;
static void late_vbr(uint32_t now){if(late_on&&now!=vbr){if(lvbr_n<32u){lvbr[lvbr_n].step=steps;lvbr[lvbr_n].pc=pc;lvbr[lvbr_n].old=vbr;lvbr[lvbr_n].now=now;lvbr[lvbr_n].after=(uint8_t)after_first;}++lvbr_n;}}
static void late_tab_close(void){ /* the two entries as they stand now, into the open episode */
    if(!ltab_n)return;unsigned e=ltab_n-1u;uint32_t b=phys(ltab[e].vbr)-0x0c000000u;
    if(b<=RAMB-0x264u){memcpy(&ltab[e].eri,ram+b+0x25cu,4);memcpy(&ltab[e].rxi,ram+b+0x260u,4);}
}
static void late_ram_write(uint32_t p,unsigned n){
    if(!late_on)return;
    if(after_first&&lguard_hi&&p<lguard_hi&&p+n>lguard_lo){if(!lguard_n){lguard_pc=pc;lguard_step=steps;}++lguard_n;}
    uint32_t b=phys(vbr);
    if(p+n<=b+0x100u||p>=b+0x660u)return;
    ++ltab_total[after_first?1:0];
    if(!ltab_n||steps-ltab[ltab_n-1u].last>20000u||ltab[ltab_n-1u].vbr!=vbr||ltab[ltab_n-1u].after!=(uint8_t)after_first){
        late_tab_close();
        if(ltab_n<64u){ltab[ltab_n].first=steps;ltab[ltab_n].n=0;ltab[ltab_n].eri_n=ltab[ltab_n].rxi_n=0;ltab[ltab_n].lo=p;ltab[ltab_n].hi=p+n;
            ltab[ltab_n].pc=pc;ltab[ltab_n].pr=pr;ltab[ltab_n].sr=sr;ltab[ltab_n].vbr=vbr;ltab[ltab_n].after=(uint8_t)after_first;++ltab_n;}
        else return;}
    unsigned e=ltab_n-1u;ltab[e].last=steps;++ltab[e].n;if(p<ltab[e].lo)ltab[e].lo=p;if(p+n>ltab[e].hi)ltab[e].hi=p+n;
    if(p<b+0x260u&&p+n>b+0x25cu)++ltab[e].eri_n;
    if(p<b+0x264u&&p+n>b+0x260u)++ltab[e].rxi_n;
}
static void late_reg_write(uint32_t a,uint32_t v,unsigned n){
    if(!late_on)return;
    if((a&0xff000000u)==0xf0000000u||(a&0xff000000u)==0xf4000000u){unsigned w=(a&0x04000000u)?1u:0u,k=after_first?1u:0u;
        if(!lcarr[w][k].n){lcarr[w][k].pc=pc;lcarr[w][k].step=steps;lcarr[w][k].lo=a;lcarr[w][k].hi=a;}
        ++lcarr[w][k].n;if(a<lcarr[w][k].lo)lcarr[w][k].lo=a;if(a>lcarr[w][k].hi)lcarr[w][k].hi=a;return;}
    if(a==0xff00001cu&&lccr_n<32u){lccr[lccr_n].step=steps;lccr[lccr_n].pc=pc;lccr[lccr_n].v=v;lccr[lccr_n].after=(uint8_t)after_first;++lccr_n;}
    if(a<0xff000000u&&!(phys(a)>=0x005f6900u&&phys(a)<0x005f6940u))return;
    ++lreg_total[after_first?1:0];
    if(after_first&&lreg_n<1024u){lreg[lreg_n].step=steps;lreg[lreg_n].pc=pc;lreg[lreg_n].a=a;lreg[lreg_n].v=v;lreg[lreg_n].n=(uint8_t)n;++lreg_n;}
}
static void late_cop(unsigned which,uint32_t a){if(!late_on)return;unsigned k=after_first?1u:0u;
    if(!lcop[which][k].n){lcop[which][k].pc=pc;lcop[which][k].step=steps;lcop[which][k].lo=a;lcop[which][k].hi=a;}
    ++lcop[which][k].n;if(a<lcop[which][k].lo)lcop[which][k].lo=a;if(a>lcop[which][k].hi)lcop[which][k].hi=a;}
static void late_fw(uint32_t p){if(!late_on||!after_first)return;unsigned v=(p-0x0c001000u)>>4;if(v<5u)++lfw_total[v];
    if(lfw_n<512u){lfw[lfw_n].step=steps;lfw[lfw_n].vec=(uint8_t)v;lfw[lfw_n].r4=r[4];lfw[lfw_n].r5=r[5];lfw[lfw_n].r6=r[6];lfw[lfw_n].r7=r[7];lfw[lfw_n].pr=pr;lfw[lfw_n].sr=sr;++lfw_n;}}
static void late_top(uint32_t p){
    while(ldump_i<ldump_k&&steps>=ldump_step[ldump_i]){char path[1024];snprintf(path,sizeof(path),"%s.%u",ldump_path,ldump_i+1u);
        FILE *d=fopen(path,"wb");if(d){fwrite(ram,1,RAMB,d);fclose(d);}
        fprintf(stderr,"{\"dump\":%u,\"step\":%llu,\"vbr\":\"%08x\",\"sr\":\"%08x\",\"pc\":\"%08x\"}\n",ldump_i+1u,(unsigned long long)steps,vbr,sr,pc);++ldump_i;}
    if(late_on&&after_first)for(unsigned i=0;i<lmark_k;i++)if(p==lmark_at[i]){++lmark_total[i];
        if(lmark_n<256u){lmark[lmark_n].step=steps;lmark[lmark_n].at=pc;lmark[lmark_n].pr=pr;lmark[lmark_n].sr=sr;lmark[lmark_n].r4=r[4];lmark[lmark_n].r5=r[5];++lmark_n;}}
}
static void late_report(void){
    if(!late_on)return;late_tab_close();
    fprintf(stderr,"{\"vbr_changes\":%u,\"vbr_log\":[",lvbr_n);
    for(unsigned i=0;i<lvbr_n&&i<32u;i++)fprintf(stderr,"%s{\"step\":%llu,\"pc\":\"%08x\",\"old\":\"%08x\",\"new\":\"%08x\",\"after\":%u}",i?",":"",(unsigned long long)lvbr[i].step,lvbr[i].pc,lvbr[i].old,lvbr[i].now,lvbr[i].after);
    fprintf(stderr,"]}\n{\"table_writes_before\":%llu,\"table_writes_after\":%llu,\"table_log\":[",(unsigned long long)ltab_total[0],(unsigned long long)ltab_total[1]);
    for(unsigned i=0;i<ltab_n;i++)fprintf(stderr,"%s{\"after\":%u,\"vbr\":\"%08x\",\"first\":%llu,\"last\":%llu,\"writes\":%llu,\"lo\":\"%08x\",\"hi\":\"%08x\",\"pc\":\"%08x\",\"pr\":\"%08x\",\"sr\":\"%08x\",\"eri_writes\":%llu,\"rxi_writes\":%llu,\"eri\":\"%08x\",\"rxi\":\"%08x\"}",
        i?",":"",ltab[i].after,ltab[i].vbr,(unsigned long long)ltab[i].first,(unsigned long long)ltab[i].last,(unsigned long long)ltab[i].n,ltab[i].lo,ltab[i].hi,ltab[i].pc,ltab[i].pr,ltab[i].sr,
        (unsigned long long)ltab[i].eri_n,(unsigned long long)ltab[i].rxi_n,ltab[i].eri,ltab[i].rxi);
    fprintf(stderr,"]}\n{\"fw_totals\":{\"b0\":%llu,\"b4\":%llu,\"b8\":%llu,\"bc\":%llu,\"e0\":%llu},\"fw_log\":[",(unsigned long long)lfw_total[0],(unsigned long long)lfw_total[1],(unsigned long long)lfw_total[2],(unsigned long long)lfw_total[3],(unsigned long long)lfw_total[4]);
    {static const char *const vn[]={"b0","b4","b8","bc","e0"};
    for(unsigned i=0;i<lfw_n;i++)fprintf(stderr,"%s{\"step\":%llu,\"vector\":\"%s\",\"r4\":\"%08x\",\"r5\":\"%08x\",\"r6\":\"%08x\",\"r7\":\"%08x\",\"caller\":\"%08x\",\"sr\":\"%08x\"}",
        i?",":"",(unsigned long long)lfw[i].step,vn[lfw[i].vec<5?lfw[i].vec:0],lfw[i].r4,lfw[i].r5,lfw[i].r6,lfw[i].r7,lfw[i].pr,lfw[i].sr);}
    fprintf(stderr,"]}\n{\"reg_writes_before\":%llu,\"reg_writes_after\":%llu,\"reg_log\":[",(unsigned long long)lreg_total[0],(unsigned long long)lreg_total[1]);
    for(unsigned i=0;i<lreg_n;i++)fprintf(stderr,"%s{\"step\":%llu,\"pc\":\"%08x\",\"a\":\"%08x\",\"v\":\"%08x\",\"n\":%u}",i?",":"",(unsigned long long)lreg[i].step,lreg[i].pc,lreg[i].a,lreg[i].v,lreg[i].n);
    fprintf(stderr,"]}\n{\"cache\":{");
    {static const char *const cn[]={"ocbi","ocbp","ocbwb"};static const char *const an[]={"ic_array","oc_array"};
    for(unsigned w=0;w<3;w++)for(unsigned k=0;k<2;k++)fprintf(stderr,"\"%s_%s\":{\"n\":%llu,\"pc\":\"%08x\",\"step\":%llu,\"lo\":\"%08x\",\"hi\":\"%08x\"},",cn[w],k?"after":"before",(unsigned long long)lcop[w][k].n,lcop[w][k].pc,(unsigned long long)lcop[w][k].step,lcop[w][k].lo,lcop[w][k].hi);
    for(unsigned w=0;w<2;w++)for(unsigned k=0;k<2;k++)fprintf(stderr,"\"%s_writes_%s\":{\"n\":%llu,\"pc\":\"%08x\",\"step\":%llu,\"lo\":\"%08x\",\"hi\":\"%08x\"},",an[w],k?"after":"before",(unsigned long long)lcarr[w][k].n,lcarr[w][k].pc,(unsigned long long)lcarr[w][k].step,lcarr[w][k].lo,lcarr[w][k].hi);}
    fprintf(stderr,"\"ccr_writes\":[");
    for(unsigned i=0;i<lccr_n;i++)fprintf(stderr,"%s{\"step\":%llu,\"pc\":\"%08x\",\"v\":\"%08x\",\"after\":%u}",i?",":"",(unsigned long long)lccr[i].step,lccr[i].pc,lccr[i].v,lccr[i].after);
    fprintf(stderr,"]}}\n{\"mark_totals\":[");
    for(unsigned i=0;i<lmark_k;i++)fprintf(stderr,"%s[\"%08x\",%llu]",i?",":"",lmark_at[i]|0x80000000u,(unsigned long long)lmark_total[i]);
    fprintf(stderr,"],\"mark_log\":[");
    for(unsigned i=0;i<lmark_n;i++)fprintf(stderr,"%s{\"step\":%llu,\"at\":\"%08x\",\"pr\":\"%08x\",\"sr\":\"%08x\",\"r4\":\"%08x\",\"r5\":\"%08x\"}",i?",":"",(unsigned long long)lmark[i].step,lmark[i].at,lmark[i].pr,lmark[i].sr,lmark[i].r4,lmark[i].r5);
    fprintf(stderr,"]}\n{\"guard\":[\"%08x\",\"%08x\"],\"guard_writes\":%llu,\"guard_first_pc\":\"%08x\",\"guard_first_step\":%llu,\"steps\":%llu,\"end\":\"%s\",\"pc\":\"%08x\",\"vbr\":\"%08x\",\"sr\":\"%08x\"}\n",
        lguard_lo,lguard_hi,(unsigned long long)lguard_n,lguard_pc,(unsigned long long)lguard_step,(unsigned long long)steps,stop?why:"step limit",pc,vbr,sr);
}
static uint32_t mmio_value(uint32_t a){'''),
    ("            if(cur_am)++am_ram;if(p<0x0c000020u)top_note(3);\n",
     "            if(cur_am)++am_ram;if(p<0x0c000020u)top_note(3);late_ram_write(p,n);\n"),
    ("    if(!m){++mmio_writes;return;}", "    if(!m){++mmio_writes;late_reg_write(a,v,n);return;}"),
    ("                if(m==9||m==10||m==11)return;                       /* ocbi, ocbp, ocbwb */",
     "                if(m==9||m==10||m==11){late_cop(m-9u,r[n]);return;}                       /* ocbi, ocbp, ocbwb */"),
    ("        case 0x27: vbr=rd(r[n],4,&k);r[n]+=4;return;", "        case 0x27: v=rd(r[n],4,&k);late_vbr(v);vbr=v;r[n]+=4;return;"),
    ("case 0x2e: vbr=r[n];return;", "case 0x2e: late_vbr(r[n]);vbr=r[n];return;"),
    ("    order_on=getenv(\"EMU_ORDER\")!=NULL;top_on=getenv(\"EMU_TOPWATCH\")!=NULL;\n",
     "    order_on=getenv(\"EMU_ORDER\")!=NULL;top_on=getenv(\"EMU_TOPWATCH\")!=NULL;late_on=getenv(\"EMU_LATE\")!=NULL;\n"
     "    if(getenv(\"EMU_MARKS\")){char *e=getenv(\"EMU_MARKS\");while(*e&&lmark_k<24u){lmark_at[lmark_k++]=(uint32_t)strtoul(e,&e,16)&0x1fffffffu;if(*e==',')++e;}}\n"
     "    if(getenv(\"EMU_DUMPAT\")){char *e=getenv(\"EMU_DUMPAT\");char *c=strrchr(e,':');if(c&&(size_t)(c-e)<sizeof(ldump_path)){memcpy(ldump_path,e,(size_t)(c-e));ldump_path[c-e]=0;e=c+1;\n"
     "        while(*e&&ldump_k<8u){ldump_step[ldump_k++]=strtoull(e,&e,10);if(*e==',')++e;}}}\n"
     "    if(getenv(\"EMU_GUARD\")){char *e=getenv(\"EMU_GUARD\");lguard_lo=(uint32_t)strtoul(e,&e,16)&0x1fffffffu;if(*e==',')++e;lguard_hi=(uint32_t)strtoul(e,&e,16)&0x1fffffffu;}\n"),
    ("        uint32_t p=phys(pc);\n", "        uint32_t p=phys(pc);\n        late_top(p);\n"),
    ("            ++bios_calls;r[0]=0;if(seed)", "            late_fw(p);++bios_calls;r[0]=0;if(seed)"),
    ("    if(getenv(\"EMU_TRACE\"))", "    late_report();\n    if(getenv(\"EMU_TRACE\"))"),
]


def main():
    src = open(sys.argv[1]).read()
    for old, new in PATCHES:
        if src.count(old) != 1:
            sys.exit('patch anchor not found once: %r' % old[:70])
        src = src.replace(old, new)
    open(sys.argv[2], 'w').write(src)


if __name__ == '__main__':
    main()
