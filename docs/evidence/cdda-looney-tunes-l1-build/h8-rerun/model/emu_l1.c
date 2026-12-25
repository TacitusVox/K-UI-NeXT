/* Scratch host tool for the F-1 study: run a Dreamcast start-up program on a
 * small SH-4 integer model until it reaches given addresses (the allocator's
 * initializer), and print what it passes. Reads of hardware return a
 * marked ("tainted") value; the mark follows the data. Not a console model.
 * Floating point: the registers are 32-bit containers with marks. A move
 * between them and memory carries the bits and the marks exactly, in single
 * and in pair mode, so a library's copy or clear through FMOV writes memory
 * as on a console. The model does no floating-point arithmetic: a result of
 * arithmetic or of a conversion is marked. A compare of unmarked operands is
 * exact; another compare gives a marked T. The registers start marked.
 * Under a seed, a marked floating-point result holds random bits and a
 * marked compare gives a random T, so the seeds try what the model cannot
 * work out.
 * A store whose address depends on a marked value is counted
 * (marked_address_stores): the model writes where its own value says, and a
 * console may write elsewhere. Those that land in main RAM in the model's run
 * are counted apart (marked_address_stores_to_ram). MOVCA.L stores. The store queues are modelled:
 * writes to E0000000-E3FFFFFF fill them and PREF sends 32 bytes to the
 * address QACR0/1 give (sq_flushes; sq_ram_flushes for main RAM).
 * Firmware calls: the model answers them without doing their work. What the
 * flash calls write for the caller (partition info: 8 bytes at r5; read: r6
 * bytes at r5) is marked, and random under a seed (fw_marked_bytes). Other
 * firmware calls write nothing in the model. */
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
static uint32_t wlo=0xffffffffu,whi=0,lowlo=0xffffffffu,lowhi=0,minsp=0xffffffffu,rlo=0xffffffffu,rhi=0,rlo2=0xffffffffu,rhi2=0;
static int after_first;
/* EMU_ORDER=1 (opt-in, to stderr; the normal output is unchanged): the first write into the low reader area,
 * and each firmware call from then to the first break: vector, r4 to r7 and the caller. */
static int order_on;static uint64_t ord_step;static uint32_t ord_pc,ord_sp;static unsigned ord_n,ord_before;
static struct{uint8_t vec;uint32_t r4,r5,r6,r7,pr;uint64_t step;}ord[64];
/* EMU_ALLOC=allocate[,release] (opt-in, hex entries, to stderr; the normal output is unchanged): after the first
 * break, each entry to the allocator's allocate: how many, the sizes' sum, the largest and its step, the first
 * sixteen sizes; and how many entries to release. */
static uint32_t alloc_at,free_at,alloc_max,alloc_first[16];static uint64_t alloc_n,alloc_sum,alloc_max_step,free_n;
/* EMU_DUMP=path (opt-in; the normal output is unchanged): at the first break, the model's 16 MiB of RAM to the
 * file, and VBR and SR to stderr. The file holds the program as the model has it then; keep it in scratch. */
/* EMU_WATCH=word[,word] (opt-in, hex addresses, to stderr; the normal output is unchanged): for each watched
 * 4-byte word of RAM, the writes that touch it before the first break and after it: how many, and the first
 * one's step and pc. */
static uint32_t watch_at[2];static unsigned watch_n;static struct{uint64_t n,step;uint32_t pc;}watch_w[2][2];
/* EMU_CALL=entry,r4[;entry,r4 ...] (opt-in, hex, with EMU_DUMP; the normal output is unchanged; up to four):
 * at the first break, call the program's function at entry with that r4, returning to the break's address;
 * when it returns, write the RAM to the EMU_DUMP path with ".1" added and r0 and the call's steps to stderr,
 * then make the next call (".2", ...), and stop after the last. An r4 written @N is the r0 call N returned. */
static struct{uint32_t at,r4;int from;}calls[4];static unsigned call_n,call_i;static uint32_t call_r0[4];static uint64_t call_step;
static uint32_t mm_last[16];static unsigned mm_n;
static uint32_t mm_addr[4096];static uint32_t mm_count[4096];
static int stop;static const char *why="";
static uint32_t ring_pc[64];static uint16_t ring_op[64];static unsigned ring_n;
static uint32_t phys(uint32_t a){return a&0x1fffffffu;}
static int area_ok(uint32_t a){uint32_t s=a&0xe0000000u;return s==0||s==0x80000000u||s==0xa0000000u||s==0xc0000000u;}
static uint64_t seed;
static uint32_t rnd(void){seed^=seed>>12;seed^=seed<<25;seed^=seed>>27;return (uint32_t)((seed*0x2545F4914F6CDD1DULL)>>32);}
/* this study: EMU_HW, EMU_LEASE, EMU_ALLOCLOG */
static uint32_t hw_at[8],hw_val[8];static unsigned hw_n;static uint64_t hw_hits;
static uint32_t skip_at[8],skip_r0[8];static unsigned skip_n;static uint64_t skip_hits[8];
static uint32_t lease_ret,lease_alloc,lease_release,lease_place,lease_size,lease_r0[3],lease_r[16],lease_pr,lease_sr;
static uint8_t lease_t[16],lease_tpr;static unsigned lease_on,lease_state;
static uint32_t alog_at[2],alog_pending;static unsigned alog_n,alog_k,alog_open;
static struct{uint32_t kind,r4,pr,r0;uint64_t step;}alog[65536];
static uint32_t jump_from[8],jump_to[8];static unsigned jump_n;static uint64_t jump_hits[8];
static uint32_t fs_open,fs_read,fs_flag=0x48u;static unsigned fs_on,fs_n;static char fs_name[4096][40];static uint32_t fs_bytes[4096];
static unsigned top_on;static uint64_t top_n[4],top_first_step[4],top_last_step[4];static uint32_t top_first_pc[4],top_last_pc[4];
static void top_note(unsigned k){if(!top_on)return;if(!top_n[k]){top_first_pc[k]=pc;top_first_step[k]=steps;}++top_n[k];top_last_pc[k]=pc;top_last_step[k]=steps;}
static uint32_t mmio_value(uint32_t a){
    unsigned i;uint32_t p=a;
    if(seed){uint32_t k=rnd()&3u;return k==0?0u:k==1?0xffffffffu:rnd();}
    for(i=0;i<4096&&mm_addr[i]&&mm_addr[i]!=p;i++);
    if(i==4096)return 0;
    mm_addr[i]=p;uint32_t c=mm_count[i]++;
    return (c&2u)?0xffffffffu:0u;
}
static uint32_t rd(uint32_t a,unsigned n,uint8_t *mark){
    uint32_t p=phys(a),v=0;uint8_t *m=NULL,*tm=NULL;
    if(area_ok(a)){
        if(p>=0x0c000000u&&p<=0x0d000000u-n){m=ram+(p-0x0c000000u);tm=rt+(p-0x0c000000u);if(p<0x0c000020u)top_note(1);}
        else if(p>=0x0d000000u&&p<0x10000000u&&p%0x1000000u<=RAMB-n){m=ram+(p%0x1000000u);tm=rt+(p%0x1000000u);if(p<0x0d000020u)top_note(0);} /* RAM mirrors */
        else if(p>=0x04000000u&&p<0x06000000u&&(p&0x7fffffu)<=VRB-n){m=vr+(p&0x7fffffu);}
        else if(p>=0x00800000u&&p<=0x00a00000u-n){m=ar+(p-0x00800000u);}
    }
    if(!m){
        if(a==0xff00001cu){*mark=0;return 0x00000909u;}
        {unsigned h_;for(h_=0;h_<hw_n;h_++)if(a==hw_at[h_]){*mark=0;++hw_hits;return hw_val[h_];}}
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
        if(p>=0x0c000000u&&p<=0x0d000000u-n){m=ram+(p-0x0c000000u);tm=rt+(p-0x0c000000u);
            if(cur_am)++am_ram;if(p<0x0c000020u)top_note(3);
            for(unsigned i=0;i<watch_n;i++)if(p<watch_at[i]+4u&&p+n>watch_at[i]){unsigned k=after_first?1u:0u;
                if(!watch_w[i][k].n){watch_w[i][k].step=steps;watch_w[i][k].pc=pc;}++watch_w[i][k].n;}
            if(p>=0x0ce00000u&&p<0x0cff0000u){if(p<wlo)wlo=p;if(p+n>whi)whi=p+n;}
            if(p>=0x0c008000u&&p<0x0c010000u&&(p<0x0c00e000u)){if(p<lowlo)lowlo=p;if(p+n>lowhi)lowhi=p+n;}
            if(p>=0x0c004000u&&p<0x0c008000u){if(order_on&&!ord_step){ord_step=steps+1u;ord_pc=pc;ord_sp=r[15];}if(p<rlo)rlo=p;if(p+n>rhi)rhi=p+n;if(after_first){if(p<rlo2)rlo2=p;if(p+n>rhi2)rhi2=p+n;}}
        }
        else if(p>=0x0d000000u&&p<0x10000000u&&p%0x1000000u<=RAMB-n){m=ram+(p%0x1000000u);tm=rt+(p%0x1000000u);if(cur_am)++am_ram;if(p<0x0d000020u)top_note(2);}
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
int main(int argc,char **argv){
    if(argc<5){fprintf(stderr,"usage: emu IP.BIN PROGRAM MAXSTEPS BREAK[,BREAK..] [after-steps]\n");return 2;}
    ram=calloc(1,RAMB);rt=calloc(1,RAMB);vr=calloc(1,VRB);ar=calloc(1,ARB);
    FILE *f=fopen(argv[1],"rb");size_t ipn=0;if(f){ipn=fread(ram+0x8000u,1,0x8000u,f);fclose(f);}
    f=fopen(argv[2],"rb");if(!f){perror(argv[2]);return 2;}
    size_t n=fread(ram+0x10000u,1,RAMB-0x10000u,f);fclose(f);
    if(getenv("EMU_POKE")){char *e=getenv("EMU_POKE");unsigned q=0;
        while(*e&&q<4){uint32_t o=(uint32_t)strtoul(e,&e,16);if(*e=='=')++e;uint32_t v=(uint32_t)strtoul(e,&e,16);if(*e==',')++e;
            if((o&1u)||o+2u>n)return 3;ram[0x10000u+o]=(uint8_t)v;ram[0x10001u+o]=(uint8_t)(v>>8);++q;
            fprintf(stderr,"{\"poke\":\"%06x\",\"halfword\":\"%04x\"}\n",o,v&0xffffu);}}
    uint64_t max=strtoull(argv[3],0,0),after=argc>5?strtoull(argv[5],0,0):0;
    uint32_t brk[8];unsigned nb=0;char *s=argv[4];
    while(*s&&nb<8){brk[nb++]=(uint32_t)strtoul(s,&s,16)&0x1fffffffu;if(*s==',')s++;}
    /* firmware cells: every system-call vector leads to a stub the model answers */
    static const uint32_t vec[]={0x0c0000b0u,0x0c0000b4u,0x0c0000b8u,0x0c0000bcu,0x0c0000e0u};
    for(unsigned i=0;i<5;i++){uint32_t a=0x8c001000u+16u*i;memcpy(ram+(vec[i]-0x0c000000u),&a,4);}
    memset(rt,1,0x8000u); /* everything below the IP is firmware state: marked */
    for(unsigned i=0;i<5;i++)memset(rt+(vec[i]-0x0c000000u),0,4);
    order_on=getenv("EMU_ORDER")!=NULL;top_on=getenv("EMU_TOPWATCH")!=NULL;
    if(getenv("EMU_JUMP")){char *e=getenv("EMU_JUMP");
        while(*e&&jump_n<8){jump_from[jump_n]=(uint32_t)strtoul(e,&e,16)&0x1fffffffu;if(*e=='=')++e;jump_to[jump_n++]=(uint32_t)strtoul(e,&e,16);if(*e==',')++e;}}
    if(getenv("EMU_FSFLAG"))fs_flag=(uint32_t)strtoul(getenv("EMU_FSFLAG"),0,16)&0x7fu;
    if(getenv("EMU_FS")){char *e=getenv("EMU_FS");fs_open=(uint32_t)strtoul(e,&e,16)&0x1fffffffu;if(*e==',')++e;
        fs_read=(uint32_t)strtoul(e,&e,16)&0x1fffffffu;if(*e==',')++e;FILE *z=fopen(e,"r");
        if(z){while(fs_n<4096&&fscanf(z,"%39s %u",fs_name[fs_n],&fs_bytes[fs_n])==2)++fs_n;fclose(z);fs_on=1;}}
    if(getenv("EMU_HW")){char *e=getenv("EMU_HW");
        while(*e&&hw_n<8){hw_at[hw_n]=(uint32_t)strtoul(e,&e,16);if(*e=='=')++e;hw_val[hw_n++]=(uint32_t)strtoul(e,&e,16);if(*e==',')++e;}}
    if(getenv("EMU_SKIP")){char *e=getenv("EMU_SKIP");
        while(*e&&skip_n<8){skip_at[skip_n]=(uint32_t)strtoul(e,&e,16)&0x1fffffffu;if(*e=='=')++e;skip_r0[skip_n++]=(uint32_t)strtoul(e,&e,16);if(*e==',')++e;}}
    if(getenv("EMU_LEASE")){char *e=getenv("EMU_LEASE");uint32_t v[5];unsigned q=0;
        while(*e&&q<5){v[q++]=(uint32_t)strtoul(e,&e,16);if(*e==',')++e;}
        if(q==5){lease_ret=v[0];lease_alloc=v[1];lease_release=v[2];lease_place=v[3];lease_size=v[4];lease_on=1;}}
    if(getenv("EMU_ALLOCLOG")){char *e=getenv("EMU_ALLOCLOG");
        while(*e&&alog_k<2){alog_at[alog_k++]=(uint32_t)strtoul(e,&e,16)&0x1fffffffu;if(*e==',')++e;}}
    if(getenv("EMU_ALLOC")){char *e=getenv("EMU_ALLOC");alloc_at=(uint32_t)strtoul(e,&e,16)&0x1fffffffu;
        if(*e==',')free_at=(uint32_t)strtoul(e+1,0,16)&0x1fffffffu;}
    if(getenv("EMU_WATCH")){char *e=getenv("EMU_WATCH");
        while(*e&&watch_n<2){watch_at[watch_n++]=(uint32_t)strtoul(e,&e,16)&0x1ffffffcu;if(*e==',')e++;}}
    if(getenv("EMU_CALL")){char *e=getenv("EMU_CALL");
        while(*e&&call_n<4){calls[call_n].at=(uint32_t)strtoul(e,&e,16);if(*e==','){++e;
                if(*e=='@'){calls[call_n].from=(int)strtol(e+1,&e,10);if(calls[call_n].from<1||calls[call_n].from>(int)call_n)return 2;}
                else calls[call_n].r4=(uint32_t)strtoul(e,&e,16);}
            ++call_n;if(*e==';')++e;}}
    if(getenv("EMU_SEED")){seed=strtoull(getenv("EMU_SEED"),0,0);if(seed){seed=seed*0x9E3779B97F4A7C15ULL+1u;
        for(uint32_t i=0x10000u+(uint32_t)n;i<RAMB;i++){ram[i]=(uint8_t)rnd();rt[i]=1;}
        for(uint32_t i=0x8000u+(uint32_t)ipn;i<0x10000u;i++){ram[i]=(uint8_t)rnd();rt[i]=1;}
        for(uint32_t i=0x2000u;i<0x8000u;i++)ram[i]=(uint8_t)rnd();
        for(int i=0;i<15;i++)r[i]=rnd();}}
    pc=0x8c010000u;r[15]=0x8c00f400u;sr=0x700000f0u;vbr=0x8c00f400u;fpscr=0x00040001u;
    for(int i=0;i<15;i++)t[i]=1; t[15]=0;
    for(int i=0;i<32;i++){ft[i]=1;if(seed)fr[i]=rnd();} tfpul=1;
    unsigned hits=0;uint64_t limit=max;
    printf("{\"bytes\":%zu,\"ip\":%zu,\"hits\":[",n,ipn);
    while(!stop&&steps<limit){
        uint32_t p=phys(pc);
        {unsigned j_;for(j_=0;j_<jump_n;j_++)if(p==jump_from[j_]){++jump_hits[j_];pc=jump_to[j_];p=phys(pc);break;}}
        if(fs_on&&p==fs_open){char nm[64];unsigned k_=0,f_;uint32_t q_=phys(r[4]);
            while(k_<63&&q_>=0x0c000000u&&q_<0x0d000000u&&ram[q_-0x0c000000u]){nm[k_++]=(char)ram[q_-0x0c000000u];++q_;}nm[k_]=0;
            const char *b_=strrchr(nm,'/');b_=b_?b_+1:nm;
            for(f_=0;f_<fs_n;f_++)if(!strcasecmp(fs_name[f_],b_))break;
            if(f_<fs_n){memset(ram+0x1800u,0,128);memset(rt+0x1800u,0,128);uint32_t v_=fs_bytes[f_];memcpy(ram+0x180cu,&v_,4);
                v_=(fs_bytes[f_]+2047u)>>11;memcpy(ram+0x1810u,&v_,4);ram[0x1800u+fs_flag]=1;r[0]=0x8c001800u;}else r[0]=0;
            fprintf(stderr,"{\"fs_open\":\"%s\",\"bytes\":%d,\"caller\":\"%08x\",\"step\":%llu}\n",nm,f_<fs_n?(int)fs_bytes[f_]:-1,pr,(unsigned long long)steps);
            t[0]=0;pc=pr;++steps;continue;}
        if(fs_on&&p==fs_read){fprintf(stderr,"{\"fs_read\":%u,\"buffer\":\"%08x\",\"caller\":\"%08x\",\"step\":%llu}\n",r[5],r[6],pr,(unsigned long long)steps);
            r[0]=0;t[0]=0;pc=pr;++steps;continue;}
        {unsigned s_;for(s_=0;s_<skip_n;s_++)if(p==skip_at[s_])break;
         if(s_<skip_n){++skip_hits[s_];r[0]=skip_r0[s_];t[0]=0;pc=pr;++steps;continue;}}
        if(alog_k&&alog_open&&p==phys(alog_pending)){if(alog_n<=65536u)alog[alog_n-1u].r0=r[0];alog_open=0;}
        if(lease_on&&lease_state<4&&p==phys(lease_ret)){
            if(lease_state==0){memcpy(lease_r,r,sizeof r);memcpy(lease_t,t,sizeof t);lease_pr=pr;lease_tpr=tpr;lease_sr=sr;}
            else lease_r0[lease_state-1u]=r[0];
            if(lease_state<3){pr=lease_ret;tpr=0;r[4]=lease_state==0?lease_place:lease_state==1?lease_size:lease_r0[0];t[4]=0;
                pc=lease_state==2?lease_release:lease_alloc;++lease_state;continue;}
            memcpy(r,lease_r,sizeof r);memcpy(t,lease_t,sizeof t);pr=lease_pr;tpr=lease_tpr;sr=lease_sr;lease_state=4;
            fprintf(stderr,"{\"lease_calls\":[\"%08x\",\"%08x\",\"%08x\"],\"at_step\":%llu}\n",lease_r0[0],lease_r0[1],lease_r0[2],(unsigned long long)steps);}
        if(alog_k){
            for(unsigned j=0;j<alog_k;j++)if(p==alog_at[j]&&!alog_open){if(alog_n<65536u){alog[alog_n].kind=j;alog[alog_n].r4=r[4];alog[alog_n].pr=pr;
                alog[alog_n].r0=0xffffffffu;alog[alog_n].step=steps;}++alog_n;alog_pending=pr;alog_open=1;}}
        for(unsigned i=0;i<nb;i++)if(p==brk[i]){
            fprintf(stderr,"{\"hit\":\"%08x\",\"steps\":%llu,\"r0\":\"%08x\",\"r5\":\"%08x\",\"r6\":\"%08x\",\"r12\":\"%08x\",\"m0\":%u,\"m5\":%u,\"m12\":%u}\n",
                pc,(unsigned long long)steps,r[0],r[5],r[6],r[12],t[0],t[5],t[12]);
            printf("%s{\"at\":\"%08x\",\"steps\":%llu,\"r4\":\"%08x\",\"r5\":\"%08x\",\"pr\":\"%08x\",\"sp\":\"%08x\",\"m4\":%u,\"m5\":%u,\"mpr\":%u,\"msp\":%u,"
                   "\"marked_branches\":%llu,\"hw_reads\":%llu,\"firmware_calls\":%llu,\"fpu\":%llu,\"minsp\":\"%08x\","
                   "\"stage_writes\":[\"%08x\",\"%08x\"],\"low_writes\":[\"%08x\",\"%08x\"],\"reader_low_writes\":[\"%08x\",\"%08x\"],\"sr\":\"%08x\","
                   "\"fp\":{\"loads\":%llu,\"stores\":%llu,\"moves\":%llu,\"compares\":%llu,\"compares_marked\":%llu,\"arithmetic\":%llu,\"conversions\":%llu,\"mode_changes\":%llu},"
                   "\"marked_address_stores\":%llu,\"marked_address_stores_to_ram\":%llu,\"first_marked_address_store\":\"%08x\",\"sq_flushes\":%llu,\"sq_ram_flushes\":%llu,\"fw_marked_bytes\":%llu,\"r8_14\":[",
                   hits?",":"",pc,(unsigned long long)steps,r[4],r[5],pr,r[15],t[4],t[5],tpr,t[15],
                   (unsigned long long)tbranches,(unsigned long long)mmio_reads,(unsigned long long)bios_calls,(unsigned long long)fpu_ops,minsp,
                   wlo,whi,lowlo,lowhi,rlo,rhi,sr,
                   (unsigned long long)f_load,(unsigned long long)f_store,(unsigned long long)f_move,(unsigned long long)f_cmp,(unsigned long long)f_cmp_marked,
                   (unsigned long long)f_arith,(unsigned long long)f_conv,(unsigned long long)f_mode,
                   (unsigned long long)am_stores,(unsigned long long)am_ram,am_first,(unsigned long long)sq_flushes,(unsigned long long)sq_ram_flushes,(unsigned long long)fw_marked);
            for(int j=8;j<15;j++)printf("%s\"%08x\"",j>8?",":"",r[j]);
            printf("],\"first_marked_branches\":[");
            for(unsigned j=0;j<n_tb;j++)printf("%s\"%08x\"",j?",":"",first_tb[j]);
            printf("]}");
            if(!hits&&getenv("EMU_DUMP")){FILE *d=fopen(getenv("EMU_DUMP"),"wb");if(d){fwrite(ram,1,RAMB,d);fclose(d);}
                fprintf(stderr,"{\"vbr\":\"%08x\",\"sr\":\"%08x\"}\n",vbr,sr);}
            if(call_n&&getenv("EMU_DUMP")){
                if(call_i){char path[1024];snprintf(path,sizeof(path),"%s.%u",getenv("EMU_DUMP"),call_i);FILE *d=fopen(path,"wb");
                    if(d){fwrite(ram,1,RAMB,d);fclose(d);}
                    call_r0[call_i-1u]=r[0];
                    fprintf(stderr,"{\"call\":%u,\"r0\":\"%08x\",\"call_steps\":%llu}\n",call_i,r[0],(unsigned long long)(steps-call_step));}
                if(call_i<call_n){call_step=steps;pr=pc;tpr=0;r[4]=calls[call_i].from?call_r0[calls[call_i].from-1]:calls[call_i].r4;t[4]=0;
                    pc=calls[call_i].at;++call_i;}
                else{stop=1;why="calls returned";}}
            if(!hits&&after)limit=steps+after;
            after_first=1;
            if(++hits>=6)stop=1,why="six hits";
        }
        if(alloc_at&&after_first){
            if(p==alloc_at){if(alloc_n<16)alloc_first[alloc_n]=r[4];++alloc_n;alloc_sum+=r[4];
                if(r[4]>alloc_max){alloc_max=r[4];alloc_max_step=steps;}}
            else if(p==free_at)++free_n;
        }
        if(p>=0x0c001000u&&p<0x0c001050u){ /* a firmware call */
            if(order_on&&!after_first){if(!ord_step)++ord_before;else if(ord_n<64){ord[ord_n].vec=(uint8_t)((p-0x0c001000u)>>4);ord[ord_n].r4=r[4];ord[ord_n].r5=r[5];
                ord[ord_n].r6=r[6];ord[ord_n].r7=r[7];ord[ord_n].pr=pr;ord[ord_n].step=steps;++ord_n;}else ++ord_n;}
            if(p>=0x0c001020u&&p<0x0c001030u&&(r[7]==0u||r[7]==1u)){ /* flash: what it writes for the caller is unknown */
                uint32_t len=r[7]==0u?8u:r[6];if(len>0x20000u)len=0x20000u;
                cur_am=t[5];if(cur_am){if(!am_stores)am_first=pr;++am_stores;}
                for(uint32_t i=0;i<len;i++){uint8_t k2;uint32_t old=rd(r[5]+i,1,&k2);wr(r[5]+i,seed?rnd():old,1,1);}
                cur_am=0;fw_marked+=len;}
            ++bios_calls;r[0]=0;if(seed){uint32_t k=rnd()&7u;r[0]=k<4?0u:k==4?1u:k==5?0xffffffffu:rnd();}t[0]=1;for(int i=1;i<8;i++)t[i]=1;pc=pr;continue;
        }
        if(p<0x0c008000u||p>=0x0d000000u||(pc&1u)||!area_ok(pc)){stop=1;why="the program counter left the program";break;}
        if(phys(r[15])<minsp)minsp=phys(r[15]);
        uint8_t k;uint16_t op=(uint16_t)rd(pc,2,&k);uint32_t at=pc,next=pc+2;
        ring_pc[ring_n&63u]=pc;ring_op[ring_n&63u]=op;++ring_n;
        int delayed=0;
        if((op&0xf000u)==0xa000u||(op&0xf000u)==0xb000u||(op&0xff00u)==0x8d00u||(op&0xff00u)==0x8f00u||
           (op&0xf0ffu)==0x400bu||(op&0xf0ffu)==0x402bu||op==0x000bu||op==0x002bu||(op&0xf0ffu)==0x0003u||(op&0xf0ffu)==0x0023u)delayed=1;
        if(delayed){
            uint32_t target=at+4;uint32_t save_pr=pr;uint8_t save_tpr=tpr;(void)save_pr;(void)save_tpr;
            /* decide first (reads the registers as they are), then run the slot */
            exec(op,at,0,&target);
            uint16_t slot=(uint16_t)rd(at+2,2,&k);uint32_t dummy=0;
            exec(slot,at+2,1,&dummy);
            ++steps;next=target;
        } else exec(op,at,0,&next);
        ++steps;pc=next;
    }
    if(!stop&&steps>=limit)why="step limit";
    if(order_on){static const char *const vn[]={"b0","b4","b8","bc","e0"};
        fprintf(stderr,"{\"first_low_write\":{\"step\":%llu,\"pc\":\"%08x\",\"sp\":\"%08x\"},\"firmware_calls_before_it\":%u,\"firmware_calls_from_it_to_the_first_break\":%u,\"calls\":[",
            (unsigned long long)ord_step,ord_pc,ord_sp,ord_before,ord_n);
        for(unsigned i=0;i<ord_n&&i<64;i++)fprintf(stderr,"%s{\"vector\":\"%s\",\"r4\":\"%08x\",\"r5\":\"%08x\",\"r6\":\"%08x\",\"r7\":\"%08x\",\"caller\":\"%08x\",\"step\":%llu}",
            i?",":"",vn[ord[i].vec<5?ord[i].vec:0],ord[i].r4,ord[i].r5,ord[i].r6,ord[i].r7,ord[i].pr,(unsigned long long)ord[i].step);
        fprintf(stderr,"]}\n");}
    if(alloc_at){fprintf(stderr,"{\"allocate_entries\":%llu,\"sizes_sum\":%llu,\"largest\":%u,\"largest_at_step\":%llu,\"release_entries\":%llu,\"first_sizes\":[",
            (unsigned long long)alloc_n,(unsigned long long)alloc_sum,alloc_max,(unsigned long long)alloc_max_step,(unsigned long long)free_n);
        for(unsigned i=0;i<alloc_n&&i<16;i++)fprintf(stderr,"%s%u",i?",":"",alloc_first[i]);
        fprintf(stderr,"],\"steps\":%llu,\"end\":\"%s\"}\n",(unsigned long long)steps,stop?why:"step limit");}
    if(watch_n){fprintf(stderr,"{\"watch\":[");
        for(unsigned i=0;i<watch_n;i++)fprintf(stderr,"%s{\"word\":\"%08x\",\"writes_before_first_break\":%llu,\"first_step\":%llu,\"first_pc\":\"%08x\","
            "\"writes_after_first_break\":%llu,\"first_after_step\":%llu,\"first_after_pc\":\"%08x\"}",i?",":"",watch_at[i],
            (unsigned long long)watch_w[i][0].n,(unsigned long long)watch_w[i][0].step,watch_w[i][0].pc,
            (unsigned long long)watch_w[i][1].n,(unsigned long long)watch_w[i][1].step,watch_w[i][1].pc);
        fprintf(stderr,"],\"steps\":%llu,\"end\":\"%s\"}\n",(unsigned long long)steps,stop?why:"step limit");}
    if(alog_k){fprintf(stderr,"{\"alloc_log\":[");
        for(unsigned i=0;i<alog_n&&i<65536u;i++)fprintf(stderr,"%s{\"kind\":\"%s\",\"r4\":\"%08x\",\"caller\":\"%08x\",\"r0\":\"%08x\",\"step\":%llu}",
            i?",":"",alog[i].kind?"release":"allocate",alog[i].r4,alog[i].pr,alog[i].r0,(unsigned long long)alog[i].step);
        fprintf(stderr,"],\"jumps\":[%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu],\"entries\":%u,\"hw_answers\":%llu,\"skips\":[%llu,%llu,%llu,%llu],\"steps\":%llu,\"end\":\"%s\",\"pc\":\"%08x\"}\n",(unsigned long long)jump_hits[0],(unsigned long long)jump_hits[1],(unsigned long long)jump_hits[2],(unsigned long long)jump_hits[3],(unsigned long long)jump_hits[4],(unsigned long long)jump_hits[5],(unsigned long long)jump_hits[6],(unsigned long long)jump_hits[7],alog_n,(unsigned long long)hw_hits,
            (unsigned long long)skip_hits[0],(unsigned long long)skip_hits[1],(unsigned long long)skip_hits[2],(unsigned long long)skip_hits[3],
            (unsigned long long)steps,stop?why:"step limit",pc);}
    if(top_on){fprintf(stderr,"{\"top_watch\":[");for(unsigned k=0;k<4;k++)fprintf(stderr,"%s{\"what\":\"%s\",\"n\":%llu,\"first_pc\":\"%08x\",\"first_step\":%llu,\"last_pc\":\"%08x\",\"last_step\":%llu}",
        k?",":"",k==0?"read past RAM":k==1?"read first 32":k==2?"write past RAM":"write first 32",(unsigned long long)top_n[k],top_first_pc[k],(unsigned long long)top_first_step[k],top_last_pc[k],(unsigned long long)top_last_step[k]);
        fprintf(stderr,"]}\n");}
    if(getenv("EMU_TRACE"))for(unsigned i=ring_n>64?ring_n-64:0;i<ring_n;i++)fprintf(stderr,"%08x %04x\n",ring_pc[i&63u],ring_op[i&63u]);
    printf("],\"reader_low_writes_after_first_hit\":[\"%08x\",\"%08x\"]",rlo2,rhi2);
    printf(",\"end\":\"%s\",\"pc\":\"%08x\",\"steps\":%llu,\"marked_branches\":%llu,\"hw_reads\":%llu,\"firmware_calls\":%llu,\"unknown\":%llu,\"last_hw\":[",
        why,pc,(unsigned long long)steps,(unsigned long long)tbranches,(unsigned long long)mmio_reads,(unsigned long long)bios_calls,(unsigned long long)unknown_ops);
    for(unsigned j=0;j<mm_n;j++)printf("%s\"%08x\"",j?",":"",mm_last[j]);
    printf("]}\n");
    return 0;
}
