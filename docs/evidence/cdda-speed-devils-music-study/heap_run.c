/* SPDX-License-Identifier: GPL-3.0-only
 * Host tool for docs/cdda-speed-devils-music-study.md. It runs Speed Devils' own routines (the SDK heap, the
 * game's memory blocks, its menu engine, its two picture loaders, its race recorder) on the SH-4 model of
 * ../cdda-f1-study-2026-12-11/emu.c, in the order a script gives, and prints what each asked for and got.
 * Nothing of the disc is read but the program itself. The picture file is authored here, in the loaders' format.
 * It prints addresses, sizes and answers only. Usage: heap_run PROGRAM SCRIPT (heap_run.py writes the scripts).
 * Script lines (numbers in hex):
 *   poke OFFSET OLD NEW          a halfword of the program, checked, then replaced, as the reader's stage does
 *   heap INIT ALLOC FREE CURSOR  the SDK heap's routines and its cursor cell
 *   hook KIND ADDR               run natively: memset, memcpy, stat and read (the disc file), upload (picture to
 *                                the graphics chip), room (free picture memory)
 *   stub ADDR R0                 return R0 at once      set ADDR VALUE      a 32-bit cell      setb ADDR VALUE  a byte
 *   call ADDR R4..               run a routine to its return        upto FROM TO   run from one address to another
 *   lease BYTES                  what the reader's installer does at the first heap start
 *   take NAME BYTES | give NAME  a request kept under a name, and its release        try BYTES  ask, print, release
 *   left TEXT                    one line: what is free in the pool, and the largest request that fits
 *   storm SEED STEPS CAP LARGEST small objects come and go, up to CAP bytes live, none over LARGEST
 *   file new|str TEXT|word N|half N|rec NAME X1 Y1 FLAGS|pix BYTES SKIP      build the authored picture file
 *   open STATE                   the game's stream state at STATE, as its open routine leaves it, on that file
 *   fill ADDR BYTES VALUE        memory filled, as a race leaves it     hits TEXT ADDR   how often a stub was called
 *   back TEXT ADDR R4..          run a routine and print what it returned
 *   show TEXT ADDR | say TEXT | quiet N (1: print refused requests only) */
#define main emu_main
#include "../cdda-f1-study-2026-12-11/emu.c"
#undef main
#define SENT 0x8c001000u
#define RAM0 0x0c000000u
static uint32_t h_alloc,h_free,h_cursor,k_memset,k_memcpy,k_stat,k_read,k_upload,k_room,stub_at[64],stub_r0[64],stub_n[64];
static unsigned n_stub,quiet,inside,refused,n_named,n_up,n_pix;static struct{char n[24];uint32_t p;}named[64];
static uint8_t *file;static uint32_t f_len,f_pos,f_cap,pix_len[64],pix_skip[64];static uint64_t lost;static uint32_t lost_at,until;
static uint32_t rd4(uint32_t a){uint8_t k;return rd(a,4,&k);}
static int same(uint32_t p,uint32_t a){return a&&(p&0x1fffffffu)==(a&0x1fffffffu);}
static uint8_t *mem(uint32_t a,uint32_t n){uint32_t p=a&0x1fffffffu;return p>=RAM0&&p+(uint64_t)n<=RAM0+RAMB?ram+(p-RAM0):NULL;}
/* the authored picture N, byte I: any value that differs from picture to picture and place to place */
static uint8_t pat(unsigned n,uint32_t i){uint32_t v=(i>>2)*2654435761u+(n+1u)*0x9e3779b9u;return (uint8_t)(v>>(8u*(i&3u)));}
static void put(const void *p,uint32_t n){if(f_len+n>f_cap){f_cap=(f_len+n)*2u;file=realloc(file,f_cap);}memcpy(file+f_len,p,n);f_len+=n;}
static void told_lost(void){if(lost)printf("    %llu bytes of the file copied to %08x, which is not RAM: lost\n",(unsigned long long)lost,lost_at);lost=0;}
static uint32_t feed(uint32_t to){uint8_t *d=mem(to,0x8000u);if(!d)return 0;memset(d,0,0x8000u);
    if(f_pos<f_len)memcpy(d,file+f_pos,f_len-f_pos<0x8000u?f_len-f_pos:0x8000u);memset(rt+(d-ram),0,0x8000u);f_pos+=0x8000u;return 1;}
static int step(void){uint8_t k;uint16_t op=(uint16_t)rd(pc,2,&k);uint32_t at=pc,next=pc+2;
    int d=(op&0xf000u)==0xa000u||(op&0xf000u)==0xb000u||(op&0xff00u)==0x8d00u||(op&0xff00u)==0x8f00u||(op&0xf0ffu)==0x400bu||
        (op&0xf0ffu)==0x402bu||op==0x000bu||op==0x002bu||(op&0xf0ffu)==0x0003u||(op&0xf0ffu)==0x0023u;
    if(d){uint32_t tg=at+4,du=0;exec(op,at,0,&tg);exec((uint16_t)rd(at+2,2,&k),at+2,1,&du);next=tg;}else exec(op,at,0,&next);
    ++steps;pc=next;return !stop;}
static int hooked(void){ /* the routines run natively; each returns to pr */
    if(same(pc,k_memset)){uint8_t *d=mem(r[4],r[6]);if(d){memset(d,(int)(r[5]&255u),r[6]);memset(rt+(d-ram),0,r[6]);}
        else if(r[6]&&!inside)printf("    %u bytes cleared at %08x, which is not RAM\n",r[6],r[4]);r[0]=r[4];}
    else if(same(pc,k_memcpy)){uint8_t *d=mem(r[4],r[6]),*s=mem(r[5],r[6]);
        if(d&&s){memmove(d,s,r[6]);memset(rt+(d-ram),0,r[6]);}else if(!d){if(!lost)lost_at=r[4];lost+=r[6];}r[0]=r[4];}
    else if(same(pc,k_stat))r[0]=1;
    else if(same(pc,k_read))r[0]=feed(r[6]);
    else if(same(pc,k_room)){wr(r[4],0x700000u,4,0);wr(r[5],0x700000u,4,0);r[0]=0;}
    else if(same(pc,k_upload)){told_lost();unsigned n=n_up++;uint32_t len=n<n_pix?pix_len[n]-pix_skip[n]:0;const uint8_t *s=mem(r[5],len);
        uint32_t good=0;if(s)while(good<len&&s[good]==pat(n,good+pix_skip[n]))++good;
        printf("    picture %u, %u bytes, sent from %08x: %s\n",n+1u,len,r[5],!s?"not RAM, the console's boot ROM. WRONG PICTURE":
            good==len&&len?"its own data, right to the last byte":"NOT ITS OWN DATA");r[0]=0;}
    else{unsigned i=0;while(i<n_stub&&!same(pc,stub_at[i]))++i;if(i==n_stub)return 0;r[0]=stub_r0[i];++stub_n[i];}
    t[0]=0;pc=pr;return 1;}
static uint32_t call(uint32_t at,const uint32_t *a,unsigned na){
    uint32_t save=r[15];r[15]-=0x40u;for(unsigned i=4;i<na;i++)wr(r[15]+4u*(i-4),a[i],4,0);
    for(unsigned i=0;i<4;i++){r[4+i]=i<na?a[i]:0;t[4+i]=0;}
    pr=SENT;tpr=0;pc=at;stop=0;uint64_t lim=steps+400000000ull;
    while(!stop&&steps<lim&&pc!=SENT&&!same(pc,until)){
        if(hooked())continue;
        if(same(pc,h_alloc)){uint32_t want=r[4],from=pr,sp0=r[15];pr=SENT+4u;
            while(steps<lim&&pc!=SENT+4u&&step());
            if(!r[0]&&!inside)++refused;
            if(!inside&&(!quiet||(quiet==1&&!r[0])))printf("    request %9u from %08x -> %08x%s\n",want,from,r[0],r[0]?"":"   REFUSED");
            if(r[15]!=sp0){printf("stack moved\n");exit(1);}pr=from;pc=from;continue;}
        if(same(pc,h_free)&&!inside&&!quiet)printf("    release %08x from %08x\n",r[4],pr);
        step();}
    if(stop||steps>=lim){printf("STOPPED at %08x: %s, called from %08x\n",pc,stop?why:"too long",pr);exit(1);}
    told_lost();r[15]=save;return r[0];}
static uint32_t ask(uint32_t n){uint32_t x[1]={n};++inside;uint32_t v=call(h_alloc,x,1);--inside;return v;}
static void giveback(uint32_t p){uint32_t x[1]={p};if(!p)return;++inside;call(h_free,x,1);--inside;}
static void left(const char *text){ /* the heap's circular list: {next, units of 32} */
    uint32_t s=rd4(h_cursor),p=s,mx=0;unsigned n=0;uint64_t sum=0;
    do{uint32_t u=32u*rd4(p+4u);sum+=u;if(u>mx)mx=u;p=rd4(p);}while(p!=s&&++n<64);
    printf("  %-60s free %9llu  largest request %9u\n",text,(unsigned long long)sum,mx?mx-32u:0u);}
static uint32_t dice_at;static uint32_t dice(uint32_t m){dice_at=dice_at*1103515245u+12345u;return (dice_at>>8)%m;}
static void storm(uint32_t steps_,uint32_t cap,uint32_t largest){
    uint32_t live[512],sz[512],nl=0,sum=0,peak=0,asked=0,bad=0;
    for(uint32_t s=0;s<steps_;s++){
        if(dice(10u)<6u&&nl<512u){uint32_t n=dice(3u)?16u+dice(512u):16u+dice(largest-15u);if(sum+n+64u>cap)continue;
            ++asked;uint32_t v=ask(n);if(!v)++bad;else{live[nl]=v;sz[nl++]=n+64u;sum+=n+64u;if(sum>peak)peak=sum;}}
        else if(nl){uint32_t i=dice(nl);giveback(live[i]);sum-=sz[i];live[i]=live[--nl];sz[i]=sz[nl];}}
    while(nl)giveback(live[--nl]);
    printf("  %u small requests of 16 to %u bytes, up to %u bytes live at once: %u refused\n",asked,largest,peak,bad);}
int main(int argc,char **argv){
    if(argc!=3){fprintf(stderr,"usage: heap_run PROGRAM SCRIPT\n");return 2;}
    ram=calloc(1,RAMB);rt=calloc(1,RAMB);vr=calloc(1,VRB);ar=calloc(1,ARB);
    FILE *f=fopen(argv[1],"rb");if(!f)return 2;(void)!fread(ram+0x10000u,1,RAMB-0x10000u,f);fclose(f);
    r[15]=0x8c00f400u;sr=0x40000000u;vbr=0x8c00f400u;fpscr=0x00040001u;
    f=fopen(argv[2],"r");if(!f)return 2;char l[1024];
    while(fgets(l,sizeof l,f)){char w[32]="",nm[64]="";int at=0,a2=0;char *e=strchr(l,'\n');if(e)*e=0;
        if(sscanf(l,"%31s%n",w,&at)<1||w[0]=='#')continue;sscanf(l+at,"%63s%n",nm,&a2);
        uint32_t a[16]={0};unsigned n=0;int named_line=!strcmp(w,"take")||!strcmp(w,"give")||!strcmp(w,"hook")||!strcmp(w,"file")||!strcmp(w,"show")||!strcmp(w,"hits")||!strcmp(w,"back");
        for(char *q=l+at+(named_line?a2:0);n<16;n++){unsigned long v=strtoul(q,&e,16);if(e==q)break;a[n]=(uint32_t)v;q=e;}
        if(!strcmp(w,"say"))printf("%s\n",l[at]?l+at+1:"");
        else if(!strcmp(w,"left"))left(l+at+1);
        else if(!strcmp(w,"quiet"))quiet=a[0];
        else if(!strcmp(w,"heap")){h_alloc=a[1];h_free=a[2];h_cursor=a[3];}
        else if(!strcmp(w,"stub")){if(n_stub==64)return 1;stub_at[n_stub]=a[0];stub_r0[n_stub++]=a[1];}
        else if(!strcmp(w,"set"))wr(a[0],a[1],4,0);
        else if(!strcmp(w,"setb"))wr(a[0],a[1],1,0);
        else if(!strcmp(w,"show"))printf("  %s: %08x\n",nm,rd4(a[0]));
        else if(!strcmp(w,"back"))printf("  %s: %x\n",nm,call(a[0],a+1,n-1));
        else if(!strcmp(w,"hits")){unsigned i=0;while(i<n_stub&&!same(a[0],stub_at[i]))++i;if(i==n_stub)return 1;printf("  %s: %u\n",nm,stub_n[i]);}
        else if(!strcmp(w,"fill")){uint8_t *d=mem(a[0],a[1]);if(!d)return 1;memset(d,(int)a[2],a[1]);memset(rt+(d-ram),0,a[1]);}
        else if(!strcmp(w,"hook")){uint32_t *k=!strcmp(nm,"memset")?&k_memset:!strcmp(nm,"memcpy")?&k_memcpy:!strcmp(nm,"stat")?&k_stat:
                !strcmp(nm,"read")?&k_read:!strcmp(nm,"upload")?&k_upload:!strcmp(nm,"room")?&k_room:NULL;if(!k)return 1;*k=a[0];}
        else if(!strcmp(w,"poke")){uint8_t *p=ram+0x10000u+a[0];if((unsigned)(p[0]|p[1]<<8)!=a[1]){printf("poke: %x does not hold %04x\n",a[0],a[1]);return 1;}
            p[0]=(uint8_t)a[2];p[1]=(uint8_t)(a[2]>>8);}
        else if(!strcmp(w,"call")){uint32_t v=call(a[0],a+1,n-1);if(!quiet)printf("  %08x returned %08x\n",a[0],v);}
        else if(!strcmp(w,"upto")){until=a[1];(void)call(a[0],NULL,0);if(!same(pc,until))return 1;until=0;}
        else if(!strcmp(w,"lease")){ /* all but the lease, the lease, then the first given back: it lands at the pool's bottom */
            uint32_t s=rd4(h_cursor),p=rd4(s),u=rd4(p+4u);if(!u){p=s;u=rd4(p+4u);}
            uint32_t hi=ask(32u*u-32u-(a[0]+32u)),lo=ask(a[0]);giveback(hi);printf("  the reader's lease: %u bytes at %08x\n",a[0],lo);}
        else if(!strcmp(w,"take")||!strcmp(w,"give")){unsigned i=0;while(i<n_named&&strcmp(named[i].n,nm))++i;
            if(i==n_named){if(n_named==64||w[0]=='g')return 1;strncpy(named[n_named++].n,nm,23);}
            if(w[0]=='t'){named[i].p=ask(a[0]);if(!named[i].p){++refused;printf("    %s, %u bytes: REFUSED\n",nm,a[0]);}}else{giveback(named[i].p);named[i].p=0;}}
        else if(!strcmp(w,"try")){uint32_t v=ask(a[0]);printf("  a request of %u bytes here: %s\n",a[0],v?"granted":"refused");giveback(v);}
        else if(!strcmp(w,"storm")){dice_at=a[0];storm(a[1],a[2],a[3]);}
        else if(!strcmp(w,"open")){f_pos=0;n_up=0;uint32_t s=a[0];uint32_t b0=rd4(s+0x128u);
            for(uint32_t o=0x11cu;o<=0x13cu;o+=4u)if(o!=0x128u&&o!=0x12cu)wr(s+o,0,4,0);
            wr(s,2,4,0);wr(s+0x130u,1,4,0);wr(s+0x138u,1,4,0);feed(b0);}
        else if(!strcmp(w,"file")){char what[64],arg[64]="";unsigned long x=0,y=0,g=0;if(sscanf(l+at,"%63s %63s %lx %lx %lx",what,arg,&x,&y,&g)<1)return 1;
            if(!strcmp(what,"new")){f_len=0;n_pix=0;}
            else if(!strcmp(what,"str")){uint32_t k=(uint32_t)strlen(arg);char c[64];for(uint32_t i=0;i<k;i++)c[i]=(char)(arg[i]-((i&1u)?0x80:0));put(&k,4);put(c,k);}
            else if(!strcmp(what,"word")){uint32_t v=(uint32_t)strtoul(arg,0,16);put(&v,4);}
            else if(!strcmp(what,"half")){uint16_t v=(uint16_t)strtoul(arg,0,16);put(&v,2);}
            else if(!strcmp(what,"rec")){uint8_t b[0x2c]={0};uint32_t v[5]={0,0,(uint32_t)x,(uint32_t)y,(uint32_t)g};strncpy((char *)b,arg,23);memcpy(b+0x18,v,20);put(b,0x2c);}
            else if(!strcmp(what,"pix")){uint32_t k=(uint32_t)strtoul(arg,0,16);if(n_pix==64)return 1;for(uint32_t i=0;i<k;i++){uint8_t c=pat(n_pix,i);put(&c,1);}pix_len[n_pix]=k;pix_skip[n_pix++]=(uint32_t)x;}
            else return 1;}
        else{printf("unknown line: %s\n",l);return 1;}}
    printf("  requests refused in this run: %u\n",refused);return 0;}
