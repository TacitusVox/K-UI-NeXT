/* Study tool (data-word proof): an independent check that the proof's rules never class reachable code as data.
 * 1. Every island the rules can form in the program (from every boundary), and the largest set of them that
 *    satisfies the rules together (a greatest fixed point: an island falls when a live source branches into it,
 *    a live load reads it wrongly, any aligned RAM word names it, or one of its entries has no live reader).
 *    Every set the scanner's proof can establish is inside this one.
 * 2. A plain recursive-descent walk of the code from the program's entry: fall-through, direct branches and
 *    calls, and calls or jumps through a register loaded from a literal; plus every literal-loaded address whose
 *    target starts with a usual function prologue.
 * Prints counts and, for an overlap, offsets only. usage: dw_audit STARTUP [EXTENT] [MOVA] [WEAK] */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
static const uint8_t *p;static uint32_t n;
static uint16_t h(uint32_t a){return (uint16_t)(p[a]|p[a+1]<<8);}
static uint32_t w(uint32_t a){return h(a)|(uint32_t)h(a+2)<<16;}
static bool ramv(uint32_t v){uint32_t ar=v&0xe0000000u,ph=v&0x1fffffffu;return (ar==0||ar==0x80000000u||ar==0xa0000000u)&&ph>=0x0c010000u&&ph<0x0d000000u;}
static int transfer(uint16_t op){if(op==0x000b)return 0;if((op&0xf000)==0xa000)return 1;if((op&0xf0ff)==0x402b)return 2;if((op&0xf0ff)==0x0023)return 3;if(op==0x002b)return 4;return -1;}
static bool branchlike(uint16_t op){return (op&0xe000)==0xa000||(op&0xff00)==0x8900||(op&0xff00)==0x8b00||(op&0xff00)==0x8d00||(op&0xff00)==0x8f00||op==0x000b||op==0x002b||(op&0xf0ff)==0x402b||(op&0xf0ff)==0x400b||(op&0xf0ff)==0x0023||(op&0xf0ff)==0x0003;}
static bool btarget(uint16_t op,uint32_t at,int64_t *t){int32_t d;
    if((op&0xe000)==0xa000){d=op&0xfff;if(d&0x800)d-=0x1000;}
    else if((op&0xff00)==0x8900||(op&0xff00)==0x8b00||(op&0xff00)==0x8d00||(op&0xff00)==0x8f00){d=op&0xff;if(d&0x80)d-=0x100;}
    else return false; *t=(int64_t)at+4+2*d;return true;}
static uint8_t *rd;           /* 1 mov.l, 2 mov.w, 4 mova, from any position */
static int mova_ok,weak;
struct isl{uint32_t t,begin,split,end;bool alive;};
static struct isl *I;static uint32_t ni;
static void shape(uint32_t t){
    uint32_t pos=t+4;
    while(pos+2<=n && (rd[pos/2]&2) && !(rd[pos/2]&5)) pos+=2;
    uint32_t split=pos;
    if(pos&3){uint16_t pad=h(pos);if(pos+2<=n&&(pad==9||pad==0)&&!rd[pos/2])pos+=2;}
    if(!(pos&3)) while(pos+4<=n && pos-t<1024 && ((rd[pos/2]&1)||(mova_ok&&(rd[pos/2]&4))) && !(rd[pos/2+1]&7)) pos+=4;
    if(pos>t+4) I[ni++]=(struct isl){t,t+4,split,pos,true};
}
/* islands covering x in [lo(x),end): lo is t+2 for "cover", begin for "dead" */
static int cov(uint32_t x,bool dead,uint32_t *list,int max){
    int c=0; /* islands sorted by t; t >= x-1024 */
    uint32_t lo=x>1030?x-1030:0; uint32_t a=0,b=ni;
    while(a<b){uint32_t m=(a+b)/2;if(I[m].t<lo)a=m+1;else b=m;}
    for(uint32_t i=a;i<ni&&I[i].t<=x;i++) if(I[i].alive && x>=(dead?I[i].begin:I[i].t+2)&&x<I[i].end){if(c<max)list[c]=i;c++;}
    return c;
}
static uint8_t *reach;
static uint32_t *stack;static uint32_t sp;
static void push(int64_t t){if(t>=0&&t+2<=n&&!(t&1)&&!reach[t/2])stack[sp++]=(uint32_t)t;}
static bool prologue(uint16_t op){return (op&0xf0ff)==0x2f06 || op==0x4f22 || (op&0xff00)==0x7f00;}
int main(int argc,char**argv){
    FILE*f=fopen(argv[1],"rb");if(!f)return 2;fseek(f,0,SEEK_END);long L=ftell(f);fseek(f,0,SEEK_SET);
    uint8_t*buf=malloc(L);if(fread(buf,1,L,f)!=(size_t)L)return 2;fclose(f);p=buf;
    n=(uint32_t)((argc>2&&atol(argv[2]))?atol(argv[2]):L);n&=~1u;mova_ok=argc>3?atoi(argv[3]):0;weak=argc>4?atoi(argv[4]):0;
    rd=calloc(n/2+2,1);
    for(uint32_t a=0;a+2<=n;a+=2){uint16_t op=h(a);uint32_t t;
        if((op&0xf000)==0xd000){t=((a+4)&~3u)+4*(op&255);if(t+4<=n)rd[t/2]|=1;}
        else if((op&0xff00)==0xc700){t=((a+4)&~3u)+4*(op&255);if(t+4<=n)rd[t/2]|=4;}
        else if((op&0xf000)==0x9000){t=a+4+2*(op&255);if(t+2<=n)rd[t/2]|=2;}}
    I=malloc(sizeof(*I)*(n/2+1));
    /* weak (a check of this audit only): 1 any halfword may open an island; 2 a call (BSR/JSR) opens one too */
    for(uint32_t t=0;t+4<=n;t+=2) if(weak==1 || (transfer(h(t))>=0 || (weak==2 && ((h(t)&0xf000)==0xb000 || (h(t)&0xf0ff)==0x400b))) && !branchlike(h(t+2))) shape(t);
    uint32_t candidates=ni;
    /* greatest fixed point */
    uint8_t *dead=calloc(n/2+2,1);uint32_t list[64];
    uint32_t (*marks)=NULL;
    for(int round=0;;round++){
        bool killed=false;
        memset(dead,0,n/2+2);
        for(uint32_t i=0;i<ni;i++) if(I[i].alive) for(uint32_t x=I[i].begin;x<I[i].end;x+=2) dead[x/2]=1;
        /* reads tracked per island: bitmap of entries read live */
        free(marks); marks=NULL;
        static uint8_t *rl; free(rl); rl=calloc(n/2+2,1);  /* per-halfword: read by a proper live load (any island) */
        for(uint32_t a=0;a+2<=n;a+=2){uint16_t op=h(a);int64_t t;int c;
            if(!(a&3)&&a+4<=n){uint32_t v=w(a);if(ramv(v)&&(v&0x1fffffffu)>=0x0c010000u){uint32_t x=(v&0x1fffffffu)-0x0c010000u;
                if(x<n&&(c=cov(x,false,list,64))) {for(int k=0;k<c&&k<64;k++)I[list[k]].alive=false;killed=true;}}}
            if(dead[a/2])continue;
            if((op&0xf000)==0xd000||(op&0xff00)==0xc700){uint32_t x=((a+4)&~3u)+4*(op&255);bool mv=(op&0xff00)==0xc700;
                if(x<n&&(c=cov(x,false,list,64))){for(int k=0;k<c&&k<64;k++){struct isl*s=&I[list[k]];
                    if(x<s->split||(x&3)||x+4>s->end||(mv&&!mova_ok)){s->alive=false;killed=true;} } rl[x/2]=1;}}
            else if((op&0xf000)==0x9000){uint32_t x=a+4+2*(op&255);
                if(x<n&&(c=cov(x,false,list,64))){for(int k=0;k<c&&k<64;k++){struct isl*s=&I[list[k]];
                    if(x<s->begin||x>=s->split){s->alive=false;killed=true;}} rl[x/2]=1;}}
            if(btarget(op,a,&t)&&t>=0&&t<n&&(c=cov((uint32_t)t,false,list,64))){
                /* a live source (or a delay slot) entering: the islands fall */
                for(int k=0;k<c&&k<64;k++)I[list[k]].alive=false;killed=true;}
        }
        for(uint32_t i=0;i<ni;i++) if(I[i].alive){struct isl*s=&I[i];
            for(uint32_t e=s->begin;e<s->end;){bool word=e>=s->split&&!(e&3);
                if(!word&&e>=s->split){e+=2;continue;}
                if(!rl[e/2]){s->alive=false;killed=true;break;}
                e+=word?4:2;}}
        if(!killed)break;
    }
    uint32_t alive=0,deadh=0;memset(dead,0,n/2+2);
    for(uint32_t i=0;i<ni;i++) if(I[i].alive){alive++;for(uint32_t x=I[i].begin;x<I[i].end;x+=2)dead[x/2]=1;}
    for(uint32_t x=0;x<n/2;x++)deadh+=dead[x];
    /* recursive descent */
    reach=calloc(n/2+2,1);stack=malloc(sizeof(uint32_t)*(n/2+64));sp=0;push(0);
    for(uint32_t a=0;a+2<=n;a+=2){uint16_t op=h(a);if((op&0xf000)==0xd000){uint32_t x=((a+4)&~3u)+4*(op&255);
        if(x+4<=n){uint32_t v=w(x);if(ramv(v)&&(v&0x1fffffffu)>=0x0c010000u){uint32_t y=(v&0x1fffffffu)-0x0c010000u;
            if(y+2<=n&&!(y&1)&&prologue(h(y)))push(y);}}}}
    uint32_t seeds=sp;
    while(sp){uint32_t pc=stack[--sp];int64_t regs[16];for(int i=0;i<16;i++)regs[i]=-1;
        for(;;){ if(pc+2>n||reach[pc/2])break; uint16_t op=h(pc);reach[pc/2]=1;int64_t t;
            int r=(op>>8)&15;
            if((op&0xf000)==0xd000){uint32_t x=((pc+4)&~3u)+4*(op&255);if(x+4<=n){uint32_t v=w(x);regs[r]=ramv(v)&&(v&0x1fffffffu)>=0x0c010000u?(int64_t)((v&0x1fffffffu)-0x0c010000u):-1;}pc+=2;continue;}
            if(op==0x000b||op==0x002b){if(pc+4<=n)reach[(pc+2)/2]=1;break;}
            if((op&0xf000)==0xa000){btarget(op,pc,&t);push(t);if(pc+4<=n)reach[(pc+2)/2]=1;break;}
            if((op&0xf0ff)==0x402b){push(regs[r]);if(pc+4<=n)reach[(pc+2)/2]=1;break;}
            if((op&0xf0ff)==0x0023){if(pc+4<=n)reach[(pc+2)/2]=1;break;}
            if((op&0xf000)==0xb000){btarget(op,pc,&t);push(t);pc+=2;for(int i=0;i<16;i++)regs[i]=-1;continue;}
            if((op&0xf0ff)==0x400b){push(regs[r]);pc+=2;for(int i=0;i<16;i++)regs[i]=-1;continue;}
            if((op&0xff00)==0x8900||(op&0xff00)==0x8b00||(op&0xff00)==0x8d00||(op&0xff00)==0x8f00){btarget(op,pc,&t);push(t);pc+=2;continue;}
            if(op==0xfffd||op==0xffff) break;                 /* undefined: stop */
            /* any instruction naming Rn in bits 8..11 may write it */
            if((op&0xf000)!=0x8000&&(op&0xf000)!=0xc000) regs[r]=-1; else if((op&0xff00)==0xc700) regs[0]=-1;
            pc+=2;}
    }
    uint32_t rh=0,over=0;uint32_t first[8];int fc=0;
    for(uint32_t x=0;x<n/2;x++){rh+=reach[x];if(reach[x]&&dead[x]){if(fc<8)first[fc++]=x*2;over++;}}
    printf("{\"bytes\":%u,\"candidates\":%u,\"alive\":%u,\"dead_halfwords\":%u,\"seeds\":%u,\"reached_halfwords\":%u,\"overlap\":%u,\"at\":[",
        n,candidates,alive,deadh,seeds,rh,over);
    for(int i=0;i<fc;i++)printf("%s%u",i?",":"",first[i]);printf("]}\n");
    return 0;
}
