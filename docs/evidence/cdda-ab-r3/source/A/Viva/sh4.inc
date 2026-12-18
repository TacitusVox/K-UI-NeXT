/* SPDX-License-Identifier: GPL-3.0-only
 * Adapted from the K-UI F-1 study, docs/evidence/cdda-f1-study-2026-12-11/emu.c,
 * SHA-256 fe0915ad831b8547b329de869b80e8ecb57052a40685f32ac7760d544574f59c.
 * Retains the integer CPU, SH-4 store queues, marked FPU and memory model.
 * Replaces the trace options with a memory observer. Adds explicit cable,
 * PowerVR ID and RTC replies. The remaining MMIO is still approximate.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define RAMB 0x1000000u
#define VRB  0x0800000u
#define ARB  0x0200000u
static uint8_t *ram,*rt,*vr,*ar; /* memory, its marks, video RAM, sound RAM */
static uint32_t r[16],pc,pr,sr,gbr,vbr,mach,macl,fpscr,fpul,ssr,spc,sgr,dbr,rb[8];
static uint8_t t[16],tT,tpr,tmac,tgbr;
static uint32_t fr[32];static uint8_t ft[32],tfpul;
static uint64_t f_load,f_store,f_move,f_cmp,f_cmp_marked,f_arith,f_conv,f_mode;
static uint64_t am_stores,am_ram,sq_flushes,sq_ram_flushes,fw_marked;static uint32_t am_first;static uint8_t cur_am;
static uint8_t sq[2][32],sqt[2][32];static uint32_t qacr[2];
static uint64_t steps,mmio_reads,mmio_writes,bios_calls,fpu_ops,tbranches,unknown_ops;
static uint32_t first_tb[8];static unsigned n_tb;
static uint32_t mm_last[16];static unsigned mm_n;
static uint32_t mm_addr[4096];static uint32_t mm_count[4096];
static int stop;static const char *why="";
static unsigned cable;
static void observe(uint32_t p, unsigned n, int write);
static uint32_t phys(uint32_t a){return a&0x1fffffffu;}
static int area_ok(uint32_t a){uint32_t s=a&0xe0000000u;return s==0||s==0x80000000u||s==0xa0000000u||s==0xc0000000u;}
static uint64_t seed;
static uint32_t rnd(void){seed^=seed>>12;seed^=seed<<25;seed^=seed>>27;return (uint32_t)((seed*0x2545F4914F6CDD1DULL)>>32);}
static unsigned clock_started, elapsed, clock_reads;
static uint32_t mmio_value(uint32_t a){
    if (clock_started && a == 0xffd8000cu) return 0x12345678u - (clock_reads++ ? elapsed : 0u);
    unsigned i;uint32_t p=a;
    if(a==0xff800030u)return cable << 8;
    if(phys(a)==0x005f8000)return 0x17fd11db;
    if(phys(a)==0x005f8004)return 0x11;
    if(phys(a)==0x00710000)return 0x4435;
    if(phys(a)==0x00710004)return 0x8975;
    if(seed){uint32_t k=rnd()&3u;return k==0?0u:k==1?0xffffffffu:rnd();}
    for(i=0;i<4096&&mm_addr[i]&&mm_addr[i]!=p;i++);
    if(i==4096)return 0;
    mm_addr[i]=p;uint32_t c=mm_count[i]++;
    return (c&2u)?0xffffffffu:0u;
}
static uint32_t rd(uint32_t a,unsigned n,uint8_t *mark){
    uint32_t p=phys(a),v=0;uint8_t *m=NULL,*tm=NULL;
    if(area_ok(a)){
        observe(p,n,0);
        if(p>=0x0c000000u&&p<=0x0d000000u-n){m=ram+(p-0x0c000000u);tm=rt+(p-0x0c000000u);}
        else if(p>=0x0d000000u&&p<0x10000000u&&p%0x1000000u<=RAMB-n){m=ram+(p%0x1000000u);tm=rt+(p%0x1000000u);} /* RAM mirrors */
        else if(p>=0x04000000u&&p<0x06000000u&&(p&0x7fffffu)<=VRB-n){m=vr+(p&0x7fffffu);}
        else if(p>=0x00800000u&&p<=0x00a00000u-n){m=ar+(p-0x00800000u);}
    }
    if(!m){
        if(a==0xff00001cu){*mark=0;return 0x00000909u;}
        ++mmio_reads;*mark=1;if(mm_n<16)mm_last[mm_n++]=a;
        return mmio_value(a);
    }
    for(unsigned i=0;i<n;i++)v|=(uint32_t)m[i]<<(8u*i);
    uint8_t k=0;if(tm)for(unsigned i=0;i<n;i++)k|=tm[i];
    *mark=k;return v;
}
static void wr(uint32_t a,uint32_t v,unsigned n,uint8_t mark){
    uint32_t p=phys(a);uint8_t *m=NULL,*tm=NULL;
    if(area_ok(a)){
        observe(p,n,1);
        if(p>=0x0c000000u&&p<=0x0d000000u-n){m=ram+(p-0x0c000000u);tm=rt+(p-0x0c000000u);
            if(cur_am)++am_ram;
        }
        else if(p>=0x0d000000u&&p<0x10000000u&&p%0x1000000u<=RAMB-n){m=ram+(p%0x1000000u);tm=rt+(p%0x1000000u);if(cur_am)++am_ram;}
        else if(p>=0x04000000u&&p<0x06000000u&&(p&0x7fffffu)<=VRB-n){m=vr+(p&0x7fffffu);}
        else if(p>=0x00800000u&&p<=0x00a00000u-n){m=ar+(p-0x00800000u);}
    }
    if((a&0xfc000000u)==0xe0000000u){unsigned q=a>>5&1u,o=a&31u;
        for(unsigned i=0;i<n&&o+i<32u;i++){sq[q][o+i]=(uint8_t)(v>>(8u*i));sqt[q][o+i]=mark;}
        return;}
    if(a==0xff000038u)qacr[0]=v;
    if(a==0xff00003cu)qacr[1]=v;
    if(!m){++mmio_writes;return;}
    for(unsigned i=0;i<n;i++)m[i]=(uint8_t)(v>>(8u*i));
    if(tm)for(unsigned i=0;i<n;i++)tm[i]=mark;
}
static void setT(int v){sr=(sr&~1u)|(uint32_t)!!v;}
static int T(void){return sr&1u;}
static int32_t sx8(uint32_t x){return (int8_t)x;}
static int32_t sx12(uint32_t x){x&=0xfffu;return (x&0x800u)?(int32_t)(x|0xfffff000u):(int32_t)x;}
static void tbranch(uint32_t at){if(tT){++tbranches;if(n_tb<8)first_tb[n_tb++]=at;}}
static void swap_bank(void){for(int i=0;i<8;i++){uint32_t x=r[i];r[i]=rb[i];rb[i]=x;}}
static void set_sr(uint32_t v){uint32_t old=sr;sr=v&0x700083f3u;if((old^sr)&0x20000000u)swap_bank();}
static void fload(uint32_t a,unsigned n,unsigned fb,unsigned sz,uint8_t am){uint8_t k;++f_load;
    if(sz){unsigned i=(n&1u)?((fb^16u)+(n&14u)):(fb+n);fr[i]=rd(a,4,&k);ft[i]=k|am;fr[i+1u]=rd(a+4u,4,&k);ft[i+1u]=k|am;}
    else{fr[fb+n]=rd(a,4,&k);ft[fb+n]=k|am;}}
static void fstore(uint32_t a,unsigned m,unsigned fb,unsigned sz){++f_store;
    if(sz){unsigned i=(m&1u)?((fb^16u)+(m&14u)):(fb+m);wr(a,fr[i],4,ft[i]);wr(a+4u,fr[i+1u],4,ft[i+1u]);}
    else wr(a,fr[fb+m],4,ft[fb+m]);}
static void fmark(unsigned i,unsigned c){for(unsigned q=0;q<c;q++){ft[i+q]=1;if(seed)fr[i+q]=rnd();}}
/* the mark of the address a store instruction writes through; 0 for an instruction that stores nothing */
static uint8_t store_amark(uint16_t op){
    unsigned n=op>>8&15u,m=op>>4&15u;
    switch(op>>12){
    case 0: switch(op&15u){case 4:case 5:case 6:return t[n]|t[0];case 3:if(m==12u||(m==8u&&(r[n]&0xfc000000u)==0xe0000000u))return t[n];} return 0;
    case 1: return t[n];
    case 2: switch(op&15u){case 0:case 1:case 2:case 4:case 5:case 6:return t[n];} return 0;
    case 4: switch(op&0xffu){case 0x02:case 0x12:case 0x22:case 0x52:case 0x62:case 0x03:case 0x13:case 0x23:case 0x33:case 0x43:case 0x1b:return t[n];}
            if((op&0x8fu)==0x83u)return t[n];
            return 0;
    case 8: if(n==0u||n==1u)return t[m]; return 0;
    case 12: switch(n){case 0:case 1:case 2:return tgbr;case 13:case 14:case 15:return tgbr|t[0];} return 0;
    case 15: switch(op&15u){case 7:return t[n]|t[0];case 10:case 11:return t[n];} return 0;
    }
    return 0;
}
static void exec(uint16_t op,uint32_t at,int slot,uint32_t *next){
    unsigned n=op>>8&15u,m=op>>4&15u;uint8_t k;uint32_t v,a;
    cur_am=store_amark(op);if(cur_am){if(!am_stores)am_first=at;++am_stores;}
    switch(op>>12){
    case 0:
        switch(op&15u){
        case 2: switch(m){case 0:r[n]=sr;t[n]=tT;break;case 1:r[n]=gbr;t[n]=tgbr;break;case 2:r[n]=vbr;t[n]=0;break;
                 case 3:r[n]=ssr;t[n]=0;break;case 4:r[n]=spc;t[n]=0;break;default:r[n]=rb[m&7u];t[n]=0;break;} return;
        case 3: if(m==0){pr=at+4;tpr=0;*next=at+4+r[n];if(t[n]){stop=1;why="bsrf on a marked register";}return;}
                if(m==2){*next=at+4+r[n];if(t[n]){stop=1;why="braf on a marked register";}return;}
                if(m==12){wr(r[n],r[0],4,t[0]);return;}             /* movca.l R0,@Rn */
                if(m==8){                                           /* pref @Rn: a store queue's 32 bytes go out */
                    if((r[n]&0xfc000000u)==0xe0000000u){unsigned q=r[n]>>5&1u;uint32_t d=((qacr[q]>>2&7u)<<26)|(r[n]&0x03ffffe0u);
                        ++sq_flushes;if(d>=0x0c000000u&&d<0x10000000u)++sq_ram_flushes;
                        for(unsigned i=0;i<32u;i++)wr((0x80000000u|d)+i,sq[q][i],1,sqt[q][i]|t[n]);}
                    return;}
                if(m==9||m==10||m==11)return;                       /* ocbi, ocbp, ocbwb */
                break;
        case 4: wr(r[n]+r[0],r[m],1,t[m]);return;
        case 5: wr(r[n]+r[0],r[m],2,t[m]);return;
        case 6: wr(r[n]+r[0],r[m],4,t[m]);return;
        case 7: {int64_t x=(int64_t)(int32_t)r[n]*(int32_t)r[m];macl=(uint32_t)x;tmac=t[n]|t[m];return;}
        case 8: switch(m){case 0:setT(0);tT=0;return;case 1:setT(1);tT=0;return;case 2:mach=macl=0;tmac=0;return;
                 case 3:return;case 4:sr&=~2u;return;case 5:sr|=2u;return;}break;
        case 9: if(m==0)return; if(m==1){sr&=~0x301u;tT=0;return;} if(m==2){r[n]=T();t[n]=tT;return;} break;
        case 10: switch(m){case 0:r[n]=mach;t[n]=tmac;return;case 1:r[n]=macl;t[n]=tmac;return;case 2:r[n]=pr;t[n]=tpr;return;
                 case 3:r[n]=sgr;t[n]=0;return;case 5:r[n]=fpul;t[n]=tfpul;return;case 6:r[n]=fpscr;t[n]=0;return;case 15:r[n]=dbr;t[n]=0;return;}break;
        case 11: if(m==0){*next=pr;if(tpr){stop=1;why="rts to a marked address";}return;}
                 if(m==1){stop=1;why="sleep";return;}
                 if(m==2){set_sr(ssr);*next=spc;return;} break;
        case 12: r[n]=(uint32_t)(int32_t)(int8_t)rd(r[m]+r[0],1,&k);t[n]=k|t[m]|t[0];return;
        case 13: r[n]=(uint32_t)(int32_t)(int16_t)rd(r[m]+r[0],2,&k);t[n]=k|t[m]|t[0];return;
        case 14: r[n]=rd(r[m]+r[0],4,&k);t[n]=k|t[m]|t[0];return;
        case 15: {int64_t x=(int64_t)(int32_t)rd(r[n],4,&k)*(int32_t)rd(r[m],4,&k);r[n]+=4;r[m]+=4;
                  uint64_t acc=((uint64_t)mach<<32|macl)+(uint64_t)x;mach=(uint32_t)(acc>>32);macl=(uint32_t)acc;tmac|=k;return;}
        }
        break;
    case 1: wr(r[n]+4u*(op&15u),r[m],4,t[m]);return;
    case 2:
        switch(op&15u){
        case 0: wr(r[n],r[m],1,t[m]);return; case 1: wr(r[n],r[m],2,t[m]);return; case 2: wr(r[n],r[m],4,t[m]);return;
        case 4: v=r[m];k=t[m];r[n]-=1;wr(r[n],v,1,k);return; case 5: v=r[m];k=t[m];r[n]-=2;wr(r[n],v,2,k);return;
        case 6: v=r[m];k=t[m];r[n]-=4;wr(r[n],v,4,k);return;
        case 7: {uint32_t q=sr>>8&1u;sr=(sr&~0x300u)|((r[n]>>31)<<8)|((r[m]>>31)<<9);(void)q;setT((r[n]^r[m])>>31);tT=t[n]|t[m];return;}
        case 8: setT((r[n]&r[m])==0);tT=t[n]|t[m];return;
        case 9: r[n]&=r[m];t[n]|=t[m];return; case 10: r[n]^=r[m];t[n]=(n==m)?0:(t[n]|t[m]);return; case 11: r[n]|=r[m];t[n]|=t[m];return;
        case 12: {uint32_t x=r[n]^r[m];setT(!(x&0xff)||!(x&0xff00)||!(x&0xff0000)||!(x&0xff000000u));tT=t[n]|t[m];return;}
        case 13: r[n]=(r[m]<<16)|(r[n]>>16);t[n]|=t[m];return;
        case 14: macl=(uint32_t)(uint16_t)r[n]*(uint16_t)r[m];tmac=t[n]|t[m];return;
        case 15: macl=(uint32_t)((int32_t)(int16_t)r[n]*(int32_t)(int16_t)r[m]);tmac=t[n]|t[m];return;
        }
        break;
    case 3:
        switch(op&15u){
        case 0: setT(r[n]==r[m]);tT=t[n]|t[m];return; case 2: setT(r[n]>=r[m]);tT=t[n]|t[m];return;
        case 3: setT((int32_t)r[n]>=(int32_t)r[m]);tT=t[n]|t[m];return;
        case 4: {uint32_t q=sr>>8&1u,mm=sr>>9&1u,old=r[n]>>31,tmp0,tmp2=r[m];uint8_t tmp1;r[n]=(r[n]<<1)|(uint32_t)T();
                 if(!q){ if(!mm){tmp0=r[n];r[n]-=tmp2;tmp1=r[n]>tmp0;q=old?tmp1==0:tmp1;} else {tmp0=r[n];r[n]+=tmp2;tmp1=r[n]<tmp0;q=old?tmp1:tmp1==0;} }
                 else { if(!mm){tmp0=r[n];r[n]+=tmp2;tmp1=r[n]<tmp0;q=old?tmp1==0:tmp1;} else {tmp0=r[n];r[n]-=tmp2;tmp1=r[n]>tmp0;q=old?tmp1:tmp1==0;} }
                 sr=(sr&~0x100u)|(q<<8);setT(q==mm);t[n]|=t[m]|tT;tT=t[n];return;}
        case 5: {uint64_t x=(uint64_t)r[n]*r[m];mach=(uint32_t)(x>>32);macl=(uint32_t)x;tmac=t[n]|t[m];return;}
        case 6: setT(r[n]>r[m]);tT=t[n]|t[m];return; case 7: setT((int32_t)r[n]>(int32_t)r[m]);tT=t[n]|t[m];return;
        case 8: r[n]-=r[m];t[n]=(n==m)?0:(t[n]|t[m]);return;
        case 10: {uint32_t x=r[n]-r[m],y=x-(uint32_t)T();int b=(r[n]<x)||(x<y);r[n]=y;setT(b);t[n]|=t[m]|tT;tT=t[n];return;}
        case 11: {int32_t x=(int32_t)r[n],y=(int32_t)r[m];int32_t z=(int32_t)((uint32_t)x-(uint32_t)y);setT(((x^y)&(x^z))<0);r[n]=(uint32_t)z;t[n]|=t[m];tT=t[n];return;}
        case 12: r[n]+=r[m];t[n]|=t[m];return;
        case 13: {int64_t x=(int64_t)(int32_t)r[n]*(int32_t)r[m];mach=(uint32_t)((uint64_t)x>>32);macl=(uint32_t)x;tmac=t[n]|t[m];return;}
        case 14: {uint32_t x=r[n]+r[m],y=x+(uint32_t)T();int c=(r[n]>x)||(x>y);r[n]=y;setT(c);t[n]|=t[m]|tT;tT=t[n];return;}
        case 15: {int32_t x=(int32_t)r[n],y=(int32_t)r[m];int32_t z=(int32_t)((uint32_t)x+(uint32_t)y);setT((~(x^y)&(x^z))<0);r[n]=(uint32_t)z;t[n]|=t[m];tT=t[n];return;}
        }
        break;
    case 4:
        switch(op&0xffu){
        case 0x00: setT(r[n]>>31);r[n]<<=1;tT=t[n];return; case 0x01: setT(r[n]&1);r[n]>>=1;tT=t[n];return;
        case 0x02: r[n]-=4;wr(r[n],mach,4,tmac);return; case 0x12: r[n]-=4;wr(r[n],macl,4,tmac);return;
        case 0x22: r[n]-=4;wr(r[n],pr,4,tpr);return;
        case 0x52: r[n]-=4;wr(r[n],fpul,4,tfpul);return; case 0x62: r[n]-=4;wr(r[n],fpscr,4,0);return;
        case 0x03: r[n]-=4;wr(r[n],sr,4,tT);return; case 0x13: r[n]-=4;wr(r[n],gbr,4,tgbr);return;
        case 0x23: r[n]-=4;wr(r[n],vbr,4,0);return; case 0x33: r[n]-=4;wr(r[n],ssr,4,0);return; case 0x43: r[n]-=4;wr(r[n],spc,4,0);return;
        case 0x04: setT(r[n]>>31);r[n]=(r[n]<<1)|(r[n]>>31);tT=t[n];return; case 0x05: setT(r[n]&1);r[n]=(r[n]>>1)|(r[n]<<31);tT=t[n];return;
        case 0x06: mach=rd(r[n],4,&k);r[n]+=4;tmac=k;return; case 0x16: macl=rd(r[n],4,&k);r[n]+=4;tmac=k;return;
        case 0x26: pr=rd(r[n],4,&k);tpr=k;r[n]+=4;return;
        case 0x56: fpul=rd(r[n],4,&k);tfpul=k;r[n]+=4;return; case 0x66: fpscr=rd(r[n],4,&k)&0x003fffffu;r[n]+=4;return;
        case 0x07: v=rd(r[n],4,&k);r[n]+=4;set_sr(v);tT=k;return; case 0x17: gbr=rd(r[n],4,&k);tgbr=k;r[n]+=4;return;
        case 0x27: vbr=rd(r[n],4,&k);r[n]+=4;return; case 0x37: ssr=rd(r[n],4,&k);r[n]+=4;return; case 0x47: spc=rd(r[n],4,&k);r[n]+=4;return;
        case 0x08: r[n]<<=2;return; case 0x18: r[n]<<=8;return; case 0x28: r[n]<<=16;return;
        case 0x09: r[n]>>=2;return; case 0x19: r[n]>>=8;return; case 0x29: r[n]>>=16;return;
        case 0x0a: mach=r[n];tmac=t[n];return; case 0x1a: macl=r[n];tmac=t[n];return; case 0x2a: pr=r[n];tpr=t[n];return;
        case 0x5a: fpul=r[n];tfpul=t[n];return; case 0x6a: fpscr=r[n]&0x003fffffu;return; case 0xfa: dbr=r[n];return;
        case 0x0b: pr=at+4;tpr=0;*next=r[n];if(t[n]){stop=1;why="jsr to a marked address";}return;
        case 0x1b: v=rd(r[n],1,&k);setT((v&0xff)==0);wr(r[n],v|0x80u,1,k);tT=k|t[n];return;
        case 0x2b: *next=r[n];if(t[n]){stop=1;why="jmp to a marked address";}return;
        case 0x0e: set_sr(r[n]);tT=t[n];return; case 0x1e: gbr=r[n];tgbr=t[n];return; case 0x2e: vbr=r[n];return;
        case 0x3e: ssr=r[n];return; case 0x4e: spc=r[n];return;
        case 0x10: r[n]-=1;setT(r[n]==0);tT=t[n];return; case 0x11: setT((int32_t)r[n]>=0);tT=t[n];return; case 0x15: setT((int32_t)r[n]>0);tT=t[n];return;
        case 0x20: setT(r[n]>>31);r[n]<<=1;tT=t[n];return; case 0x21: setT(r[n]&1);r[n]=(uint32_t)((int32_t)r[n]>>1);tT=t[n];return;
        case 0x24: {uint32_t c=r[n]>>31;r[n]=(r[n]<<1)|(uint32_t)T();setT(c);tT=t[n];return;}
        case 0x25: {uint32_t c=r[n]&1;r[n]=(r[n]>>1)|((uint32_t)T()<<31);setT(c);tT=t[n];return;}
        }
        if((op&15u)==12){int32_t s=(int32_t)r[m];if(s>=0)r[n]=(uint32_t)((int32_t)r[n]<<(s&31));else if(!(s&31))r[n]=(uint32_t)((int32_t)r[n]>>31);else r[n]=(uint32_t)((int32_t)r[n]>>((~s&31)+1));t[n]|=t[m];return;}
        if((op&15u)==13){int32_t s=(int32_t)r[m];if(s>=0)r[n]<<=(s&31);else if(!(s&31))r[n]=0;else r[n]>>=((~s&31)+1);t[n]|=t[m];return;}
        if((op&0x8fu)==0x8e){rb[m&7u]=r[n];return;}      /* ldc Rn,Rm_BANK */
        if((op&0x8fu)==0x87){rb[m&7u]=rd(r[n],4,&k);r[n]+=4;return;}
        if((op&0x8fu)==0x83){r[n]-=4;wr(r[n],rb[m&7u],4,0);return;}
        if((op&15u)==15){int64_t x=(int64_t)(int16_t)rd(r[n],2,&k)*(int16_t)rd(r[m],2,&k);r[n]+=2;r[m]+=2;
            uint64_t acc=((uint64_t)mach<<32|macl)+(uint64_t)x;mach=(uint32_t)(acc>>32);macl=(uint32_t)acc;tmac|=k;return;}
        break;
    case 5: r[n]=rd(r[m]+4u*(op&15u),4,&k);t[n]=k|t[m];return;
    case 6:
        switch(op&15u){
        case 0: r[n]=(uint32_t)(int32_t)(int8_t)rd(r[m],1,&k);t[n]=k|t[m];return; case 1: r[n]=(uint32_t)(int32_t)(int16_t)rd(r[m],2,&k);t[n]=k|t[m];return;
        case 2: r[n]=rd(r[m],4,&k);t[n]=k|t[m];return; case 3: r[n]=r[m];t[n]=t[m];return;
        case 4: v=(uint32_t)(int32_t)(int8_t)rd(r[m],1,&k);if(n!=m)r[m]+=1;r[n]=v;t[n]=k|t[m];return;
        case 5: v=(uint32_t)(int32_t)(int16_t)rd(r[m],2,&k);if(n!=m)r[m]+=2;r[n]=v;t[n]=k|t[m];return;
        case 6: v=rd(r[m],4,&k);if(n!=m)r[m]+=4;r[n]=v;t[n]=k|t[m];return;
        case 7: r[n]=~r[m];t[n]=t[m];return;
        case 8: r[n]=(r[m]&0xffff0000u)|((r[m]&0xff)<<8)|((r[m]>>8)&0xff);t[n]=t[m];return;
        case 9: r[n]=(r[m]>>16)|(r[m]<<16);t[n]=t[m];return;
        case 10: {uint32_t x=0u-r[m],y=x-(uint32_t)T();int b=(0u<x)||(x<y);r[n]=y;setT(b);t[n]=t[m]|tT;tT=t[n];return;}
        case 11: r[n]=0u-r[m];t[n]=t[m];return; case 12: r[n]=r[m]&0xff;t[n]=t[m];return; case 13: r[n]=r[m]&0xffff;t[n]=t[m];return;
        case 14: r[n]=(uint32_t)(int32_t)(int8_t)r[m];t[n]=t[m];return; case 15: r[n]=(uint32_t)(int32_t)(int16_t)r[m];t[n]=t[m];return;
        }
        break;
    case 7: r[n]+=(uint32_t)sx8(op);return;
    case 8:
        switch(n){
        case 0: wr(r[m]+(op&15u),r[0],1,t[0]);return; case 1: wr(r[m]+2u*(op&15u),r[0],2,t[0]);return;
        case 4: r[0]=(uint32_t)(int32_t)(int8_t)rd(r[m]+(op&15u),1,&k);t[0]=k|t[m];return;
        case 5: r[0]=(uint32_t)(int32_t)(int16_t)rd(r[m]+2u*(op&15u),2,&k);t[0]=k|t[m];return;
        case 8: setT(r[0]==(uint32_t)sx8(op));tT=t[0];return;
        case 9: tbranch(at);if(T())*next=at+4+2*(uint32_t)sx8(op);return;
        case 11: tbranch(at);if(!T())*next=at+4+2*(uint32_t)sx8(op);return;
        case 13: tbranch(at);if(T())*next=at+4+2*(uint32_t)sx8(op);else *next=at+4;return; /* delayed; caller runs the slot */
        case 15: tbranch(at);if(!T())*next=at+4+2*(uint32_t)sx8(op);else *next=at+4;return;
        }
        break;
    case 9: r[n]=(uint32_t)(int32_t)(int16_t)rd(at+4+2u*(op&255u),2,&k);t[n]=k;return;
    case 10: *next=at+4+2*(uint32_t)sx12(op);return;
    case 11: pr=at+4;tpr=0;*next=at+4+2*(uint32_t)sx12(op);return;
    case 12:
        switch(n){
        case 0: wr(gbr+(op&255u),r[0],1,t[0]);return; case 1: wr(gbr+2u*(op&255u),r[0],2,t[0]);return; case 2: wr(gbr+4u*(op&255u),r[0],4,t[0]);return;
        case 3: ++unknown_ops;return; /* trapa */
        case 4: r[0]=(uint32_t)(int32_t)(int8_t)rd(gbr+(op&255u),1,&k);t[0]=k|tgbr;return;
        case 5: r[0]=(uint32_t)(int32_t)(int16_t)rd(gbr+2u*(op&255u),2,&k);t[0]=k|tgbr;return;
        case 6: r[0]=rd(gbr+4u*(op&255u),4,&k);t[0]=k|tgbr;return;
        case 7: r[0]=((at+4)&~3u)+4u*(op&255u);t[0]=0;return;
        case 8: setT((r[0]&(op&255u))==0);tT=t[0];return; case 9: r[0]&=op&255u;return; case 10: r[0]^=op&255u;return; case 11: r[0]|=op&255u;return;
        case 12: v=rd(gbr+r[0],1,&k);setT((v&(op&255u))==0);tT=k;return;
        case 13: a=gbr+r[0];v=rd(a,1,&k);wr(a,v&(op&255u),1,k);return;
        case 14: a=gbr+r[0];v=rd(a,1,&k);wr(a,v^(op&255u),1,k);return;
        case 15: a=gbr+r[0];v=rd(a,1,&k);wr(a,v|(op&255u),1,k);return;
        }
        break;
    case 13: r[n]=rd(((at+4)&~3u)+4u*(op&255u),4,&k);t[n]=k;return;
    case 14: r[n]=(uint32_t)sx8(op);t[n]=0;return;
    case 15: {++fpu_ops;
        const unsigned fb=(fpscr>>21&1u)<<4,sz=fpscr>>20&1u,dbl=fpscr>>19&1u;
#define FRX(x) (fb+(x))
#define DRX(x) (((x)&1u)?((fb^16u)+((x)&14u)):(fb+(x)))
        switch(op&15u){
        case 0: case 1: case 2: case 3: case 14: /* fadd fsub fmul fdiv fmac: no arithmetic, a marked result */
            ++f_arith;if(dbl)fmark(FRX(n&14u),2);else fmark(FRX(n),1);return;
        case 4: case 5: { /* fcmp/eq, fcmp/gt: T = FRn == FRm, FRn > FRm */
            int res;uint8_t mk;++f_cmp;
            if(dbl){unsigned i=FRX(n&14u),j=FRX(m&14u);uint64_t x=(uint64_t)fr[i]<<32|fr[i+1u],y=(uint64_t)fr[j]<<32|fr[j+1u];
                double dx,dy;memcpy(&dx,&x,8);memcpy(&dy,&y,8);res=(op&15u)==4u?dx==dy:dx>dy;mk=ft[i]|ft[i+1u]|ft[j]|ft[j+1u];}
            else{float fx,fy;memcpy(&fx,&fr[FRX(n)],4);memcpy(&fy,&fr[FRX(m)],4);res=(op&15u)==4u?fx==fy:fx>fy;mk=ft[FRX(n)]|ft[FRX(m)];}
            if(mk){++f_cmp_marked;if(seed)res=(int)(rnd()&1u);}
            setT(res);tT=mk;return;}
        case 6: fload(r[m]+r[0],n,fb,sz,t[m]|t[0]);return;           /* fmov @(R0,Rm),FRn */
        case 8: fload(r[m],n,fb,sz,t[m]);return;                      /* fmov @Rm,FRn */
        case 9: fload(r[m],n,fb,sz,t[m]);r[m]+=sz?8u:4u;return;       /* fmov @Rm+,FRn */
        case 7: fstore(r[n]+r[0],m,fb,sz);return;                     /* fmov FRm,@(R0,Rn) */
        case 10: fstore(r[n],m,fb,sz);return;                         /* fmov FRm,@Rn */
        case 11: r[n]-=sz?8u:4u;fstore(r[n],m,fb,sz);return;          /* fmov FRm,@-Rn */
        case 12: ++f_move;                                            /* fmov FRm,FRn */
            if(sz){unsigned i=DRX(n),j=DRX(m);fr[i]=fr[j];ft[i]=ft[j];fr[i+1u]=fr[j+1u];ft[i+1u]=ft[j+1u];}
            else{fr[FRX(n)]=fr[FRX(m)];ft[FRX(n)]=ft[FRX(m)];}
            return;
        case 13:
            switch(m){
            case 0: ++f_conv;fr[FRX(n)]=fpul;ft[FRX(n)]=tfpul;return;  /* fsts FPUL,FRn */
            case 1: ++f_conv;fpul=fr[FRX(n)];tfpul=ft[FRX(n)];return;  /* flds FRn,FPUL */
            case 2: ++f_conv;                                         /* float FPUL,FRn: a marked result */
                if(dbl)fmark(FRX(n&14u),2);else{float f=(float)(int32_t)fpul;memcpy(&fr[FRX(n)],&f,4);ft[FRX(n)]=1;}return;
            case 3: ++f_conv;                                         /* ftrc FRn,FPUL: exact for an unmarked single */
                if(dbl){tfpul=1;if(seed)fpul=rnd();}else{float f;memcpy(&f,&fr[FRX(n)],4);
                    fpul=f>=2147483648.0f?0x7fffffffu:f<=-2147483648.0f?0x80000000u:f!=f?0x80000000u:(uint32_t)(int32_t)f;tfpul=ft[FRX(n)];}
                return;
            case 4: fr[FRX(dbl?n&14u:n)]^=0x80000000u;return;         /* fneg */
            case 5: fr[FRX(dbl?n&14u:n)]&=0x7fffffffu;return;         /* fabs */
            case 6: case 7: ++f_arith;if(dbl)fmark(FRX(n&14u),2);else fmark(FRX(n),1);return; /* fsqrt, fsrra */
            case 8: fr[FRX(n)]=0u;ft[FRX(n)]=0;return;                 /* fldi0 */
            case 9: fr[FRX(n)]=0x3f800000u;ft[FRX(n)]=0;return;        /* fldi1 */
            case 10: ++f_conv;fmark(FRX(n&14u),2);return;              /* fcnvsd FPUL,DRn */
            case 11: ++f_conv;tfpul=1;if(seed)fpul=rnd();return;       /* fcnvds DRn,FPUL */
            case 14: ++f_arith;fmark(FRX((n&12u)+3u),1);return;        /* fipr FVm,FVn: the result is FR[n+3] */
            case 15:
                if(op==0xf3fdu){++f_mode;fpscr^=0x100000u;return;}     /* fschg */
                if(op==0xfbfdu){++f_mode;fpscr^=0x200000u;return;}     /* frchg */
                ++f_arith;
                if(!(op&0x0100u)){fmark(FRX(n&14u),2);return;}         /* fsca */
                fmark(FRX(n&12u),4);                                   /* ftrv */
                return;
            }
            return;
        }
        return;}
#undef FRX
#undef DRX
    }
    (void)slot;++unknown_ops;stop=1;why="an instruction the model does not know";
}
