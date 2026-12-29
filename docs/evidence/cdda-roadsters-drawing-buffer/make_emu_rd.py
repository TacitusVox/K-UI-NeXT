#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The study's start-up model with floating-point arithmetic, and a log of who writes a chosen range of RAM.

usage: make_emu_rd.py EMU.C OUT.C   (EMU.C is the model that make_emu_r3s.py writes)
EMU_RANGE=lo,hi   physical addresses, hex: every writer of the range, by program counter (to stderr at the end)
EMU_REGS=1        writes to the drawing hardware's and the transfer unit's registers, as they come (to stderr)
"""
import sys
src = open(sys.argv[1]).read()


def sub(old, new, count=1):
    global src
    if src.count(old) < 1:
        raise SystemExit('not found: ' + old[:80])
    src = src.replace(old, new, count)


sub('#include <string.h>\n', '#include <string.h>\n#include <math.h>\n')
sub('static void wr(uint32_t a,uint32_t v,unsigned n,uint8_t mark){\n    uint32_t p=phys(a);uint8_t *m=NULL,*tm=NULL;\n',
    '''static uint32_t rg_lo,rg_hi;static unsigned rg_n;static int regs_on;
static struct{uint32_t pc,pr,lo,hi;uint64_t n,first,last;}rg[512];
static void rg_note(uint32_t p,unsigned n){unsigned i;
    for(i=0;i<rg_n&&rg[i].pc!=pc;i++);
    if(i==rg_n){if(rg_n==512)return;rg[i].pc=pc;rg[i].pr=pr;rg[i].lo=p;rg[i].hi=p+n;rg[i].first=steps;++rg_n;}
    if(p<rg[i].lo)rg[i].lo=p;if(p+n>rg[i].hi)rg[i].hi=p+n;++rg[i].n;rg[i].last=steps;}
static void wr(uint32_t a,uint32_t v,unsigned n,uint8_t mark){
    uint32_t p=phys(a);uint8_t *m=NULL,*tm=NULL;
    if(rg_hi&&area_ok(a)&&p>=rg_lo&&p<rg_hi)rg_note(p,n);
    if(regs_on&&((a&0x1ffff000u)==0x005f6000u||(a&0x1ffff000u)==0x005f8000u||(a&0xffffff00u)==0xffa00000u||(a&0x1ffffc00u)==0x005f7c00u))
        fprintf(stderr,"{\\"reg\\":\\"%08x\\",\\"value\\":\\"%08x\\",\\"bytes\\":%u,\\"pc\\":\\"%08x\\",\\"step\\":%llu}\\n",a,v,n,pc,(unsigned long long)steps);
''')
# arithmetic
sub('''            ++f_arith;if(dbl)fmark(FRX(n&14u),2);else fmark(FRX(n),1);return;
        case 4: case 5:''', '''            ++f_arith;
            if(dbl){unsigned i=FRX(n&14u),j=FRX(m&14u);uint64_t x=(uint64_t)fr[i]<<32|fr[i+1u],y=(uint64_t)fr[j]<<32|fr[j+1u];
                double dx,dy;memcpy(&dx,&x,8);memcpy(&dy,&y,8);switch(op&15u){case 0:dx+=dy;break;case 1:dx-=dy;break;case 2:dx*=dy;break;default:dx/=dy;}
                memcpy(&x,&dx,8);uint8_t mk=ft[i]|ft[i+1u]|ft[j]|ft[j+1u];fr[i]=(uint32_t)(x>>32);fr[i+1u]=(uint32_t)x;ft[i]=ft[i+1u]=mk;}
            else{float x,y,z;uint8_t mk=ft[FRX(n)]|ft[FRX(m)];memcpy(&x,&fr[FRX(n)],4);memcpy(&y,&fr[FRX(m)],4);
                switch(op&15u){case 0:x+=y;break;case 1:x-=y;break;case 2:x*=y;break;case 3:x/=y;break;
                    default:memcpy(&z,&fr[FRX(0)],4);x=(float)((double)z*(double)y+(double)x);mk|=ft[FRX(0)];}
                memcpy(&fr[FRX(n)],&x,4);ft[FRX(n)]=mk;}
            return;
        case 4: case 5:''')
sub('if(dbl)fmark(FRX(n&14u),2);else{float f=(float)(int32_t)fpul;memcpy(&fr[FRX(n)],&f,4);ft[FRX(n)]=1;}return;',
    '''if(dbl){double d=(double)(int32_t)fpul;uint64_t x;memcpy(&x,&d,8);unsigned i=FRX(n&14u);fr[i]=(uint32_t)(x>>32);fr[i+1u]=(uint32_t)x;ft[i]=ft[i+1u]=tfpul;}
                else{float f=(float)(int32_t)fpul;memcpy(&fr[FRX(n)],&f,4);ft[FRX(n)]=tfpul;}return;''')
sub('if(dbl){tfpul=1;if(seed)fpul=rnd();}else{float f;', '''if(dbl){unsigned i=FRX(n&14u);uint64_t x=(uint64_t)fr[i]<<32|fr[i+1u];double d;memcpy(&d,&x,8);
                    fpul=d>=2147483648.0?0x7fffffffu:d<=-2147483649.0?0x80000000u:d!=d?0x80000000u:(uint32_t)(int32_t)d;tfpul=ft[i]|ft[i+1u];}
                else{float f;''')
sub('case 6: case 7: ++f_arith;if(dbl)fmark(FRX(n&14u),2);else fmark(FRX(n),1);return; /* fsqrt, fsrra */',
    '''case 6: case 7: ++f_arith;if(dbl){unsigned i=FRX(n&14u);uint64_t x=(uint64_t)fr[i]<<32|fr[i+1u];double d;memcpy(&d,&x,8);d=m==6u?sqrt(d):1.0/sqrt(d);
                    memcpy(&x,&d,8);fr[i]=(uint32_t)(x>>32);fr[i+1u]=(uint32_t)x;}
                else{float f;memcpy(&f,&fr[FRX(n)],4);f=m==6u?sqrtf(f):1.0f/sqrtf(f);memcpy(&fr[FRX(n)],&f,4);}return; /* fsqrt, fsrra */''')
sub('case 10: ++f_conv;fmark(FRX(n&14u),2);return;              /* fcnvsd FPUL,DRn */',
    '''case 10: {++f_conv;float f;memcpy(&f,&fpul,4);double d=f;uint64_t x;memcpy(&x,&d,8);unsigned i=FRX(n&14u);
                fr[i]=(uint32_t)(x>>32);fr[i+1u]=(uint32_t)x;ft[i]=ft[i+1u]=tfpul;return;}   /* fcnvsd FPUL,DRn */''')
sub('case 11: ++f_conv;tfpul=1;if(seed)fpul=rnd();return;       /* fcnvds DRn,FPUL */',
    '''case 11: {++f_conv;unsigned i=FRX(n&14u);uint64_t x=(uint64_t)fr[i]<<32|fr[i+1u];double d;memcpy(&d,&x,8);float f=(float)d;
                memcpy(&fpul,&f,4);tfpul=ft[i]|ft[i+1u];return;}       /* fcnvds DRn,FPUL */''')
sub('case 14: ++f_arith;fmark(FRX((n&12u)+3u),1);return;        /* fipr FVm,FVn: the result is FR[n+3] */',
    '''case 14: {++f_arith;double z=0;uint8_t mk=0;unsigned i=FRX(n&12u),j=FRX((n&3u)<<2);for(unsigned q=0;q<4;q++){float x,y;
                memcpy(&x,&fr[i+q],4);memcpy(&y,&fr[j+q],4);z+=(double)x*y;mk|=ft[i+q]|ft[j+q];}
                float f=(float)z;memcpy(&fr[i+3u],&f,4);ft[i+3u]=mk;return;}   /* fipr FVm,FVn: the result is FR[n+3] */''')
sub('if(!(op&0x0100u)){fmark(FRX(n&14u),2);return;}         /* fsca */\n                fmark(FRX(n&12u),4);                                   /* ftrv */',
    '''if(!(op&0x0100u)){double w=(double)(fpul&0xffffu)*(2.0*3.14159265358979323846/65536.0);float s=(float)sin(w),c=(float)cos(w);
                    unsigned i=FRX(n&14u);memcpy(&fr[i],&s,4);memcpy(&fr[i+1u],&c,4);ft[i]=ft[i+1u]=tfpul;return;}   /* fsca */
                {unsigned i=FRX(n&12u),x=fb^16u;float v_[4],o_[4];uint8_t mk=0;for(unsigned q=0;q<4;q++){memcpy(&v_[q],&fr[i+q],4);mk|=ft[i+q];}
                 for(unsigned q=0;q<4;q++){double z=0;for(unsigned c=0;c<4;c++){float e;memcpy(&e,&fr[x+4u*c+q],4);z+=(double)e*v_[c];mk|=ft[x+4u*c+q];}o_[q]=(float)z;}
                 for(unsigned q=0;q<4;q++){memcpy(&fr[i+q],&o_[q],4);ft[i+q]=mk;}}   /* ftrv */''')
sub('    if(getenv("EMU_SEED")){seed=', '''    if(getenv("EMU_RANGE")){char *e=getenv("EMU_RANGE");rg_lo=(uint32_t)strtoul(e,&e,16);if(*e==',')++e;rg_hi=(uint32_t)strtoul(e,0,16);}
    regs_on=getenv("EMU_REGS")!=NULL;
    if(getenv("EMU_SEED")){seed=''')
sub('    if(getenv("EMU_TRACE"))for(', '''    for(unsigned i=0;i<rg_n;i++)fprintf(stderr,"{\\"writer\\":\\"%08x\\",\\"called_from\\":\\"%08x\\",\\"writes\\":%llu,\\"low\\":\\"%08x\\",\\"high\\":\\"%08x\\",\\"first_step\\":%llu,\\"last_step\\":%llu}\\n",
        rg[i].pc,rg[i].pr,(unsigned long long)rg[i].n,rg[i].lo,rg[i].hi,(unsigned long long)rg[i].first,(unsigned long long)rg[i].last);
    if(getenv("EMU_TRACE"))for(''')
open(sys.argv[2], 'w').write(src)
# the small console (rd_hw.inc, next to this script)
import os
inc = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'rd_hw.inc')).read()
src = open(sys.argv[2]).read()
sub('static uint32_t mmio_value(uint32_t a){', 'static int hw_read(uint32_t,unsigned,uint32_t*);static int hw_write(uint32_t,uint32_t,unsigned);\nstatic uint32_t mmio_value(uint32_t a){')
sub('        if(a==0xff00001cu){*mark=0;return 0x00000909u;}', '        if(a==0xff00001cu){*mark=0;return 0x00000909u;}\n        {uint32_t h=0;if(hw_read(a,n,&h)){*mark=0;return h;}}')
sub('    if(!m){++mmio_writes;return;}', '    if(!m){if(hw_write(a,v,n))return;++mmio_writes;return;}')
sub('static void fload(uint32_t a,', inc + 'static void fload(uint32_t a,')
sub('        uint32_t p=phys(pc);\n', '        hw_step();\n        uint32_t p=phys(pc);\n')
sub('        if(p>=0x0c001000u&&p<0x0c001050u){ /* a firmware call */', '''        if(hw_on&&p>=0x0c001040u&&p<0x0c001050u){stop=1;why="the game left for the console's menu";break;}
        if(hw_on&&p>=0x0c001030u&&p<0x0c001040u&&r[6]==0u){r[0]=gd_call(r[4],r[5],r[7],pr);t[0]=0;pc=pr;++steps;continue;}
        if(hw_on&&p>=0x0c001020u&&p<0x0c001030u){r[0]=flash_call(r[4],r[5],r[6],r[7]);t[0]=0;pc=pr;++steps;continue;}
        if(p>=0x0c001000u&&p<0x0c001050u){ /* a firmware call */''')
sub('if(m==1){stop=1;why="sleep";return;}', 'if(m==1){if(!hw_on){stop=1;why="sleep";}return;}')
sub('    regs_on=getenv("EMU_REGS")!=NULL;', '''    regs_on=getenv("EMU_REGS")!=NULL;
    if(getenv("EMU_DISC")){hw_on=1;disc_load(getenv("EMU_DISC"));}
    if(getenv("EMU_TALOG"))talog=fopen(getenv("EMU_TALOG"),"w");
    if(getenv("EMU_GDLOG"))gdlog=fopen(getenv("EMU_GDLOG"),"w");''')
sub('    for(unsigned i=0;i<rg_n;i++)fprintf(stderr,"{\\"writer', '''    if(hw_on){fprintf(stderr,"{\\"screens\\":%u,\\"interrupts\\":[%llu,%llu,%llu],\\"list_transfers\\":%llu,\\"list_bytes\\":%llu,\\"list_ends\\":%llu,\\"unknown_blocks\\":%llu,\\"vertices\\":%llu,\\"renders\\":%llu,\\"direct_bytes\\":%llu,\\"controller_reads\\":%llu,\\"disc_calls\\":[%llu,%llu,%llu,%llu,%llu],\\"sectors\\":%llu,\\"cd_plays\\":%u}\\n",
        vcount,(unsigned long long)ints[0],(unsigned long long)ints[1],(unsigned long long)ints[2],(unsigned long long)ta_dma,(unsigned long long)ta_dma_bytes,(unsigned long long)ta_eol,(unsigned long long)ta_bad,(unsigned long long)ta_verts,(unsigned long long)renders,(unsigned long long)ta_direct,(unsigned long long)maple_n,
        (unsigned long long)gd_n[0],(unsigned long long)gd_n[1],(unsigned long long)gd_n[2],(unsigned long long)gd_n[3],(unsigned long long)gd_n[4],(unsigned long long)gd_sectors,gd_play);
        if(talog)fclose(talog);if(gdlog)fclose(gdlog);}
    for(unsigned i=0;i<rg_n;i++)fprintf(stderr,"{\\"writer''')
open(sys.argv[2], 'w').write(src)

src = open(sys.argv[2]).read()
sub('    if(getenv("EMU_TRACE"))for(', """    if(getenv("EMU_TRACE")){fprintf(stderr,"{\\"registers\\":[");for(int i=0;i<16;i++)fprintf(stderr,"%s\\"%08x\\"",i?",":"",r[i]);
        fprintf(stderr,"],\\"marks\\":\\"");for(int i=0;i<16;i++)fprintf(stderr,"%u",t[i]);fprintf(stderr,"\\",\\"sr\\":\\"%08x\\",\\"pr\\":\\"%08x\\"}\\n",sr,pr);
        const char *q=getenv("EMU_SHOW");while(q&&*q){char *e;uint32_t a=(uint32_t)strtoul(q,&e,16);unsigned c=4;if(*e==':')c=(unsigned)strtoul(e+1,&e,10);
            fprintf(stderr,"{\\"at\\":\\"%08x\\",\\"words\\":[",a);for(unsigned i=0;i<c;i++){uint8_t k;uint32_t v=rd(a+4u*i,4,&k);fprintf(stderr,"%s\\"%08x%s\\"",i?",":"",v,k?"?":"");}fprintf(stderr,"]}\\n");q=*e==','?e+1:e;if(q==e&&*e)break;}}
    if(getenv("EMU_TRACE"))for(""")
open(sys.argv[2], 'w').write(src)

s=open(sys.argv[2]).read()
a='static uint32_t rd(uint32_t a,unsigned n,uint8_t *mark){'
assert s.count(a)==1, s.count(a)
s=s.replace(a,'static int align_on=-1;static uint32_t bad_pc,bad_a;static unsigned bad_n;static int bad_w;\n'
 'static void align(uint32_t a,unsigned n,int w){if(align_on<0)align_on=getenv("EMU_ALIGN")!=NULL;if(align_on&&!bad_n&&(a&(n-1u))){bad_pc=pc;bad_a=a;bad_n=n;bad_w=w;stop=1;why="an odd address";}}\n'+a+'align(a,n,0);')
b='static void wr(uint32_t a,uint32_t v,unsigned n,uint8_t mark){'
assert s.count(b)==1
s=s.replace(b,b+'align(a,n,1);')
c='    if(hw_on){fprintf(stderr,"{\\"screens'
assert s.count(c)==1, s.count(c)
s=s.replace(c,'    if(bad_n)fprintf(stderr,"{\\"address_error\\":\\"%08x\\",\\"bytes\\":%u,\\"write\\":%d,\\"at\\":\\"%08x\\",\\"blocked\\":%u}\\n",bad_a,bad_n,bad_w,bad_pc,(unsigned)(sr>>28&1u));\n'+c)
open(sys.argv[2],'w').write(s)
