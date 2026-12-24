#include "cpu.h"
#include "dev.h"
struct cpu c; u64 now, icount; u8 ram[16u<<20];
jmp_buf stop_env; int stop_code; char stop_text[400];
extern void trace_tail(void);
void die(const char *f, ...) { va_list l; va_start(l,f); vsnprintf(stop_text,sizeof stop_text,f,l); va_end(l);
    stop_code=99; longjmp(stop_env,1); }
/* ---- operand cache ---- */
struct line { u32 tag; bool v,d; u8 b[32]; };
static struct line dc[512];
u64 cache_miss, cache_wb;
u32 ccr=0x105u;
static inline struct line *line_of(u32 a){return &dc[(a>>5)&511u];}
static void line_wb(struct line *l,u32 idx){ if(l->v&&l->d){memcpy(ram+(((l->tag<<14)|(idx<<5))&0xffffffu),l->b,32);l->d=false;now+=8;++cache_wb;} }
/* tag: physical bits 28..14; index bits 13..5 */
static struct line *line_get(u32 phys,bool fill){
    struct line *l=line_of(phys); u32 t=phys>>14, idx=(phys>>5)&511u;
    if(l->v&&l->tag==t)return l;
    line_wb(l,idx);
    l->v=true;l->d=false;l->tag=t;
    if(fill){memcpy(l->b,ram+(phys&0xffffe0u),32);now+=24;++cache_miss;}
    else memset(l->b,0xDB,32);
    return l;
}
void cache_flush_all(void){for(u32 i=0;i<512;i++){line_wb(&dc[i],i);dc[i].v=false;}}
void cache_drop_all(void){for(u32 i=0;i<512;i++){dc[i].v=dc[i].d=false;}}
static inline bool is_ram(u32 p){return p>=0x0c000000u&&p<0x10000000u;}
bool cached_dirty(u32 p){struct line *l=line_of(p);return l->v&&l->d&&l->tag==(p&0x1fffffffu)>>14;}
bool cached_line(u32 p){struct line *l=line_of(p);return l->v&&l->tag==(p&0x1fffffffu)>>14;}
u8 peek8(u32 a){u32 p=a&0x1fffffffu; if(!is_ram(p))return 0; if((a>>29)!=5u){struct line *l=line_of(p);if(l->v&&l->tag==p>>14)return l->b[p&31];} return ram[p&0xffffffu];}
u32 peek32(u32 a){return peek8(a)|(u32)peek8(a+1)<<8|(u32)peek8(a+2)<<16|(u32)peek8(a+3)<<24;}
void poke8(u32 a,u8 v){u32 p=a&0x1fffffffu;struct line *l=line_of(p);if(l->v&&l->tag==p>>14)l->b[p&31]=v;ram[p&0xffffffu]=v;}
void poke32(u32 a,u32 v){for(unsigned i=0;i<4;i++)poke8(a+i,(u8)(v>>8*i));}
void (*watch_write)(u32 phys,u32 v,int n);
u32 bus_read(u32 a,int n){
    if(a&(u32)(n-1))die("ADDRESS ERROR read %d at %08x pc %08x pr %08x",n,a,c.pc,c.pr);
    u32 area=a>>29,p=a&0x1fffffffu;
    if(area==7u){ if(a>=0xff000000u)return dev_read(a,n); die("P4 read %08x pc %08x",a,c.pc);}
    if(!is_ram(p))return ext_read(p,n);
    const u8 *b;
    if(area!=5u&&(ccr&1u)){struct line *l=line_get(p,true);b=l->b+(p&31u);}
    else {now+=22;if(now>=dev_next)dev_run();b=ram+(p&0xffffffu);}
    return n==1?b[0]:n==2?(u32)(b[0]|b[1]<<8):(u32)b[0]|(u32)b[1]<<8|(u32)b[2]<<16|(u32)b[3]<<24;
}
void bus_write(u32 a,u32 v,int n){
    if(a&(u32)(n-1))die("ADDRESS ERROR write %d at %08x pc %08x pr %08x",n,a,c.pc,c.pr);
    u32 area=a>>29,p=a&0x1fffffffu;
    if(area==7u){ if(a>=0xff000000u){dev_write(a,v,n);return;} if((a>>26)==0x38)return; die("P4 write %08x pc %08x",a,c.pc);}
    if(!is_ram(p)){ext_write(p,v,n);return;}
    if(watch_write)watch_write(p,v,n);
    u8 *b;
    bool copyback=area==4u?(ccr&4u)!=0:!(ccr&2u);
    if(area!=5u&&(ccr&1u)&&copyback){struct line *l=line_get(p,true);l->d=true;b=l->b+(p&31u);}
    else { now+=6;b=ram+(p&0xffffffu);
        if(area!=5u&&(ccr&1u)){struct line *l=line_of(p);if(l->v&&l->tag==p>>14)for(int i=0;i<n;i++)l->b[(p&31u)+(u32)i]=(u8)(v>>8*i);} }
    for(int i=0;i<n;i++)b[i]=(u8)(v>>8*i);
}
static u16 fetch(u32 a){u32 p=a&0x1fffffffu; if(!is_ram(p))die("fetch outside RAM %08x pr %08x r15 %08x",a,c.pr,c.r[15]); return (u16)(ram[p&0xffffffu]|ram[(p+1u)&0xffffffu]<<8);}
static void set_sr(u32 v){
    v&=0x700083f3u;
    if((v^c.sr)&SR_RB) for(int i=0;i<8;i++){u32 t=c.r[i];c.r[i]=c.bank[i];c.bank[i]=t;}
    c.sr=v; dev_irq_check=true;
}
extern bool cached_dirty(u32 p); extern void cache_drop_all(void);
#define T_SET(x) (c.sr=(x)?c.sr|SR_T:c.sr&~SR_T)
#define R c.r
static u32 delay_pc; static bool in_delay;
static void exec(u16 op);
static void branch(u32 target){ u32 slot=c.pc+2u; u16 op=fetch(slot); c.pc=slot; in_delay=true; exec(op); in_delay=false; c.pc=target; now+=1; }
u32 pc_ring[64]; unsigned pc_ringi;
static void exec(u16 op){
    unsigned n=(op>>8)&15u,m=(op>>4)&15u; u32 pc=c.pc; (void)delay_pc;
    now+=1; ++icount;
    switch(op>>12){
    case 0x0:
        switch(op&15u){
        case 2: if(op&0x80u){R[n]=c.bank[(op>>4)&7u];} else switch(m){case 0:R[n]=c.sr;break;case 1:R[n]=c.gbr;break;case 2:R[n]=c.vbr;break;case 3:R[n]=c.ssr;break;case 4:R[n]=c.spc;break;default:goto bad;} break;
        case 3: switch(m){case 0:{u32 t=pc+4u+R[n];u32 ret=pc+4u;branch(t);c.pr=ret;return;}
            /* BSRF sets PR before the slot; no slot here reads PR */
            case 2:{u32 t=pc+4u+R[n];branch(t);return;}
            case 8: if((R[n]>>26)!=0x38&&is_ram(R[n]&0x1fffffffu))line_get(R[n]&0x1fffffffu,true); break;
            case 9:{struct line*l=line_of(R[n]);if(l->v&&l->tag==(R[n]&0x1fffffffu)>>14){l->v=l->d=false;}break;}
            case 10:{struct line*l=line_of(R[n]);if(l->v&&l->tag==(R[n]&0x1fffffffu)>>14){line_wb(l,(R[n]>>5)&511u);l->v=false;}break;}
            case 11:{struct line*l=line_of(R[n]);if(l->v&&l->tag==(R[n]&0x1fffffffu)>>14)line_wb(l,(R[n]>>5)&511u);break;}
            case 12:{u32 p=R[n]&0x1fffffffu;struct line*l=line_get(p,false);l->d=true;for(int i=0;i<4;i++)l->b[(p&31u)+(u32)i]=(u8)(R[0]>>8*i);break;}
            default:goto bad;} break;
        case 4: bus_write(R[0]+R[n],R[m]&0xffu,1);break;
        case 5: bus_write(R[0]+R[n],R[m]&0xffffu,2);break;
        case 6: bus_write(R[0]+R[n],R[m],4);break;
        case 7: c.macl=R[n]*R[m];now+=1;break;
        case 8: switch(op){case 0x0008:T_SET(0);break;case 0x0018:T_SET(1);break;case 0x0028:c.mach=c.macl=0;break;case 0x0048:c.sr&=~SR_S;break;case 0x0058:c.sr|=SR_S;break;default:goto bad;}break;
        case 9: if(op==0x0009)break; if(op==0x0019){c.sr&=~(SR_M|SR_Q|SR_T);break;} if(m==2){R[n]=c.sr&1u;break;} goto bad;
        case 10: switch(m){case 0:R[n]=c.mach;break;case 1:R[n]=c.macl;break;case 2:R[n]=c.pr;break;case 3:R[n]=c.sgr;break;case 5:R[n]=c.fpul;break;case 6:R[n]=c.fpscr;break;case 15:R[n]=c.dbr;break;default:goto bad;}break;
        case 11: if(op==0x000b){u32 t=c.pr;branch(t);return;} if(op==0x001b)break; if(op==0x002b){u32 t=c.spc,s=c.ssr;branch(t);set_sr(s);return;} goto bad;
        case 12:{u8 v=(u8)bus_read(R[0]+R[m],1);R[n]=(u32)(s32)(int8_t)v;break;}
        case 13:{u16 v=(u16)bus_read(R[0]+R[m],2);R[n]=(u32)(s32)(int16_t)v;break;}
        case 14: R[n]=bus_read(R[0]+R[m],4);break;
        case 15:{s64 a=(s32)bus_read(R[n],4);R[n]+=4;s64 b=(s32)bus_read(R[m],4);R[m]+=4;s64 mac=(s64)((u64)c.mach<<32|c.macl);
            if(c.sr&SR_S)die("MAC.L saturate"); mac+=a*b;c.mach=(u32)((u64)mac>>32);c.macl=(u32)mac;now+=2;break;}
        default:goto bad;} break;
    case 0x1: bus_write(R[n]+4u*(op&15u),R[m],4);break;
    case 0x2: switch(op&15u){
        case 0:bus_write(R[n],R[m]&0xffu,1);break; case 1:bus_write(R[n],R[m]&0xffffu,2);break; case 2:bus_write(R[n],R[m],4);break;
        case 4:{u32 v=R[m]&0xffu;bus_write(R[n]-1u,v,1);R[n]-=1u;break;} case 5:{u32 v=R[m]&0xffffu;bus_write(R[n]-2u,v,2);R[n]-=2u;break;}
        case 6:{u32 v=R[m];bus_write(R[n]-4u,v,4);R[n]-=4u;break;}
        case 7:{bool q=R[n]>>31,mm=R[m]>>31;c.sr=(c.sr&~(SR_Q|SR_M|SR_T))|(q?SR_Q:0)|(mm?SR_M:0)|(q!=mm?SR_T:0);break;}
        case 8:T_SET(!(R[n]&R[m]));break; case 9:R[n]&=R[m];break; case 10:R[n]^=R[m];break; case 11:R[n]|=R[m];break;
        case 12:{u32 x=R[n]^R[m];T_SET(!(x&0xff)||!(x&0xff00)||!(x&0xff0000)||!(x&0xff000000u));break;}
        case 13:R[n]=(R[n]>>16)|(R[m]<<16);break;
        case 14:c.macl=(R[n]&0xffffu)*(R[m]&0xffffu);break; case 15:c.macl=(u32)((s32)(int16_t)R[n]*(s32)(int16_t)R[m]);break;
        default:goto bad;} break;
    case 0x3: switch(op&15u){
        case 0:T_SET(R[n]==R[m]);break; case 2:T_SET(R[n]>=R[m]);break; case 3:T_SET((s32)R[n]>=(s32)R[m]);break;
        case 4:{ bool oq=(c.sr&SR_Q)!=0,mm=(c.sr&SR_M)!=0,q; q=R[n]>>31; u32 t0=c.sr&1u; R[n]=(R[n]<<1)|t0; u32 before=R[n]; bool t1;
            if(!oq){ if(!mm){R[n]-=R[m];t1=R[n]>before;q=!q?t1:!t1;} else {R[n]+=R[m];t1=R[n]<before;q=!q?!t1:t1;} }
            else { if(!mm){R[n]+=R[m];t1=R[n]<before;q=!q?t1:!t1;} else {R[n]-=R[m];t1=R[n]>before;q=!q?!t1:t1;} }
            c.sr=(c.sr&~(SR_Q|SR_T))|(q?SR_Q:0)|(q==mm?SR_T:0);break;}
        case 5:{u64 v=(u64)R[n]*R[m];c.mach=(u32)(v>>32);c.macl=(u32)v;now+=1;break;}
        case 6:T_SET(R[n]>R[m]);break; case 7:T_SET((s32)R[n]>(s32)R[m]);break; case 8:R[n]-=R[m];break;
        case 10:{u32 t1=R[n]-R[m],t0=R[n];R[n]=t1-(c.sr&1u);T_SET(t0<t1||t1<R[n]);break;}
        case 11:{s64 v=(s64)(s32)R[n]-(s32)R[m];R[n]=(u32)v;T_SET(v!=(s32)v);break;}
        case 12:R[n]+=R[m];break;
        case 13:{s64 v=(s64)(s32)R[n]*(s32)R[m];c.mach=(u32)((u64)v>>32);c.macl=(u32)v;now+=1;break;}
        case 14:{u32 t1=R[n]+R[m],t0=R[n];R[n]=t1+(c.sr&1u);T_SET(t0>t1||t1>R[n]);break;}
        case 15:{s64 v=(s64)(s32)R[n]+(s32)R[m];R[n]=(u32)v;T_SET(v!=(s32)v);break;}
        default:goto bad;} break;
    case 0x4:
        if((op&15u)==12){s32 s=(s32)R[m];if(s>=0)R[n]<<=(s&31);else if(!(s&31))R[n]=(u32)((s32)R[n]>>31);else R[n]=(u32)((s32)R[n]>>((~s&31)+1));break;}
        if((op&15u)==13){s32 s=(s32)R[m];if(s>=0)R[n]<<=(s&31);else if(!(s&31))R[n]=0;else R[n]>>=((~s&31)+1);break;}
        if((op&15u)==15){s32 a=(int16_t)bus_read(R[n],2);R[n]+=2;s32 b=(int16_t)bus_read(R[m],2);R[m]+=2;if(c.sr&SR_S)die("MAC.W saturate");s64 mac=(s64)((u64)c.mach<<32|c.macl);mac+=(s64)a*b;c.mach=(u32)((u64)mac>>32);c.macl=(u32)mac;now+=2;break;}
        switch(op&0xffu){
        case 0x00:case 0x20:T_SET(R[n]>>31);R[n]<<=1;break; case 0x01:T_SET(R[n]&1u);R[n]>>=1;break;
        case 0x21:T_SET(R[n]&1u);R[n]=(u32)((s32)R[n]>>1);break;
        case 0x04:T_SET(R[n]>>31);R[n]=R[n]<<1|R[n]>>31;break; case 0x05:T_SET(R[n]&1u);R[n]=R[n]>>1|R[n]<<31;break;
        case 0x24:{u32 t=c.sr&1u;T_SET(R[n]>>31);R[n]=R[n]<<1|t;break;} case 0x25:{u32 t=c.sr&1u;T_SET(R[n]&1u);R[n]=R[n]>>1|t<<31;break;}
        case 0x08:R[n]<<=2;break; case 0x09:R[n]>>=2;break; case 0x18:R[n]<<=8;break; case 0x19:R[n]>>=8;break; case 0x28:R[n]<<=16;break; case 0x29:R[n]>>=16;break;
        case 0x10:--R[n];T_SET(!R[n]);break; case 0x11:T_SET((s32)R[n]>=0);break; case 0x15:T_SET((s32)R[n]>0);break;
        case 0x02:R[n]-=4;bus_write(R[n],c.mach,4);break; case 0x12:R[n]-=4;bus_write(R[n],c.macl,4);break; case 0x22:R[n]-=4;bus_write(R[n],c.pr,4);break;
        case 0x52:R[n]-=4;bus_write(R[n],c.fpul,4);break; case 0x62:R[n]-=4;bus_write(R[n],c.fpscr,4);break;
        case 0x03:R[n]-=4;bus_write(R[n],c.sr,4);break; case 0x13:R[n]-=4;bus_write(R[n],c.gbr,4);break; case 0x23:R[n]-=4;bus_write(R[n],c.vbr,4);break;
        case 0x33:R[n]-=4;bus_write(R[n],c.ssr,4);break; case 0x43:R[n]-=4;bus_write(R[n],c.spc,4);break; case 0x32:R[n]-=4;bus_write(R[n],c.sgr,4);break; case 0xf2:R[n]-=4;bus_write(R[n],c.dbr,4);break;
        case 0x06:c.mach=bus_read(R[n],4);R[n]+=4;break; case 0x16:c.macl=bus_read(R[n],4);R[n]+=4;break; case 0x26:c.pr=bus_read(R[n],4);R[n]+=4;break;
        case 0x56:c.fpul=bus_read(R[n],4);R[n]+=4;break; case 0x66:c.fpscr=bus_read(R[n],4);R[n]+=4;break;
        case 0x07:{u32 v=bus_read(R[n],4);R[n]+=4;set_sr(v);break;} case 0x17:c.gbr=bus_read(R[n],4);R[n]+=4;break; case 0x27:c.vbr=bus_read(R[n],4);R[n]+=4;break;
        case 0x37:c.ssr=bus_read(R[n],4);R[n]+=4;break; case 0x47:c.spc=bus_read(R[n],4);R[n]+=4;break; case 0xf6:c.dbr=bus_read(R[n],4);R[n]+=4;break;
        case 0x0a:c.mach=R[n];break; case 0x1a:c.macl=R[n];break; case 0x2a:c.pr=R[n];break; case 0x5a:c.fpul=R[n];break; case 0x6a:c.fpscr=R[n];break;
        case 0x0b:{u32 t=R[n],ret=pc+4u;c.pr=ret;branch(t);return;} case 0x2b:{u32 t=R[n];branch(t);return;}
        case 0x0e:set_sr(R[n]);break; case 0x1e:c.gbr=R[n];break; case 0x2e:c.vbr=R[n];break; case 0x3e:c.ssr=R[n];break; case 0x4e:c.spc=R[n];break; case 0xfa:c.dbr=R[n];break;
        case 0x1b:{u32 v=bus_read(R[n],1);T_SET(!v);bus_write(R[n],v|0x80u,1);break;}
        default:
            if((op&0x8fu)==0x83u){R[n]-=4;bus_write(R[n],c.bank[m&7u],4);break;}
            if((op&0x8fu)==0x87u){c.bank[m&7u]=bus_read(R[n],4);R[n]+=4;break;}
            if((op&0x8fu)==0x8eu){c.bank[m&7u]=R[n];break;}
            goto bad;} break;
    case 0x5: R[n]=bus_read(R[m]+4u*(op&15u),4);break;
    case 0x6: switch(op&15u){
        case 0:R[n]=(u32)(s32)(int8_t)bus_read(R[m],1);break; case 1:R[n]=(u32)(s32)(int16_t)bus_read(R[m],2);break; case 2:R[n]=bus_read(R[m],4);break; case 3:R[n]=R[m];break;
        case 4:{u32 v=(u32)(s32)(int8_t)bus_read(R[m],1);if(n!=m)R[m]+=1;R[n]=v;break;} case 5:{u32 v=(u32)(s32)(int16_t)bus_read(R[m],2);if(n!=m)R[m]+=2;R[n]=v;break;}
        case 6:{u32 v=bus_read(R[m],4);if(n!=m)R[m]+=4;R[n]=v;break;}
        case 7:R[n]=~R[m];break; case 8:R[n]=(R[m]&0xffff0000u)|((R[m]&0xffu)<<8)|((R[m]>>8)&0xffu);break; case 9:R[n]=R[m]>>16|R[m]<<16;break;
        case 10:{u32 t=0u-R[m];u32 o=t-(c.sr&1u);T_SET(0u<t||t<o);R[n]=o;break;} case 11:R[n]=0u-R[m];break;
        case 12:R[n]=R[m]&0xffu;break; case 13:R[n]=R[m]&0xffffu;break; case 14:R[n]=(u32)(s32)(int8_t)R[m];break; case 15:R[n]=(u32)(s32)(int16_t)R[m];break;} break;
    case 0x7: R[n]+=(u32)(s32)(int8_t)op;break;
    case 0x8: { u32 d=op&0xffu; s32 sd=(int8_t)op; switch(n){
        case 0:bus_write(R[m]+(op&15u),R[0]&0xffu,1);break; case 1:bus_write(R[m]+2u*(op&15u),R[0]&0xffffu,2);break;
        case 4:R[0]=(u32)(s32)(int8_t)bus_read(R[m]+(op&15u),1);break; case 5:R[0]=(u32)(s32)(int16_t)bus_read(R[m]+2u*(op&15u),2);break;
        case 8:T_SET(R[0]==(u32)sd);break; (void)d;
        case 9:if(c.sr&1u){c.pc=pc+4u+(u32)(sd*2);now+=1;return;}break; case 11:if(!(c.sr&1u)){c.pc=pc+4u+(u32)(sd*2);now+=1;return;}break;
        case 13:if(c.sr&1u){branch(pc+4u+(u32)(sd*2));return;}break; case 15:if(!(c.sr&1u)){branch(pc+4u+(u32)(sd*2));return;}break;
        default:goto bad;} break;}
    case 0x9:{u32 a=pc+4u+2u*(op&0xffu);R[n]=(u32)(s32)(int16_t)fetch(a);break;}
    case 0xa:{s32 d=(s32)((u32)op<<20)>>20;branch(pc+4u+(u32)(d*2));return;}
    case 0xb:{s32 d=(s32)((u32)op<<20)>>20;c.pr=pc+4u;branch(pc+4u+(u32)(d*2));return;}
    case 0xc:{u32 d=op&0xffu;switch(n){
        case 0:bus_write(c.gbr+d,R[0]&0xffu,1);break; case 1:bus_write(c.gbr+2u*d,R[0]&0xffffu,2);break; case 2:bus_write(c.gbr+4u*d,R[0],4);break;
        case 4:R[0]=(u32)(s32)(int8_t)bus_read(c.gbr+d,1);break; case 5:R[0]=(u32)(s32)(int16_t)bus_read(c.gbr+2u*d,2);break; case 6:R[0]=bus_read(c.gbr+4u*d,4);break;
        case 7:R[0]=(pc&~3u)+4u+4u*d;break;
        case 8:T_SET(!(R[0]&d));break; case 9:R[0]&=d;break; case 10:R[0]^=d;break; case 11:R[0]|=d;break;
        case 12:{u32 v=bus_read(c.gbr+R[0],1);T_SET(!(v&d));break;} case 13:{u32 v=bus_read(c.gbr+R[0],1);bus_write(c.gbr+R[0],v&d,1);break;}
        case 14:{u32 v=bus_read(c.gbr+R[0],1);bus_write(c.gbr+R[0],v^d,1);break;} case 15:{u32 v=bus_read(c.gbr+R[0],1);bus_write(c.gbr+R[0],v|d,1);break;}
        default:goto bad;} break;}
    case 0xd:{u32 a=(pc&~3u)+4u+4u*(op&0xffu);R[n]=(u32)fetch(a)|(u32)fetch(a+2u)<<16;break;}
    case 0xe: R[n]=(u32)(s32)(int8_t)op;break;
    default: goto bad;
    }
    c.pc=pc+2u; return;
bad: die("instruction %04x at %08x pr %08x r15 %08x",op,pc,c.pr,c.r[15]);
}
u64 insn_limit=400000000ull;
extern bool pc_event(u32 pc); /* true: handled (a stop) */
u32 min_sp_aux=0xffffffffu, min_sp_low=0xffffffffu;
static int depth;
extern bool pc_is_watched[1u<<13];
void run_until(u32 ret){
    u64 limit=icount+insn_limit;
    while(c.pc!=ret){
        if(now>=dev_next)dev_run();
        if(dev_irq_check){dev_irq_check=false; if(dev_irq_pending())dev_take_irq();
            if(c.pc==ret)break;}
        pc_ring[pc_ringi++&63u]=c.pc;
        u32 w=(c.pc>>5)&0x1fffu; if(pc_is_watched[w]&&pc_event(c.pc))return;
        exec(fetch(c.pc));
        u32 s=c.r[15]&0x1fffffffu;
        if(s>=0x0c427000u&&s<0x0c428000u&&s<min_sp_aux)min_sp_aux=s;
        if(s>=0x0c007e00u&&s<0x0c008000u&&s<min_sp_low)min_sp_low=s;
        if(icount>limit)die("LOOP: %llu instructions without return, pc %08x pr %08x",(unsigned long long)insn_limit,c.pc,c.pr);
    }
}
u32 call_sh(u32 entry,u32 r4,u32 r5,u32 r6,u32 r7,u32 sp){
    c.r[4]=r4;c.r[5]=r5;c.r[6]=r6;c.r[7]=r7;c.r[15]=sp;c.pr=MAGIC_RET;c.pc=entry;
    ++depth; dev_irq_check=true; run_until(MAGIC_RET); --depth;
    return c.r[0];
}
