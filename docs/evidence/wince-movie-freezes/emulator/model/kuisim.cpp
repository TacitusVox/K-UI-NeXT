// SPDX-License-Identifier: GPL-2.0-or-later
// Laboratory model of K-UI's card reader inside Flycast. See kuisim.h.
#include "kuisim.h"
#include "hw/sh4/sh4_if.h"
#include "hw/sh4/sh4_sched.h"
#include "hw/sh4/sh4_mem.h"
#include <algorithm>
#include <map>
#include <string>
#include <vector>

int64_t kuiSteal;
double kuiParam(const char *name, double dflt) { const char *v=std::getenv(name); return v&&*v?std::atof(v):dflt; }
bool kuiOn() { static const bool on=std::getenv("KSIM")!=nullptr; return on; }
u64 kuiNow() { return sh4_sched_now64()+SH4_TIMESLICE-p_sh4rcb->cntx.cycle_counter; }

// --- guest memory, read only: Surfer's kernel keeps its page tables here ---
static u32 phys(u32 a) { u32 v=0; if((a&0xff000003)==0x8c000000) std::memcpy(&v,&mem_b[a&0xffffff],4); return v; }
static struct Game { u32 kd=0x8c1e1800, slot=7, player=0x1ff868, rings=0x1ff868+0xbb4, file=0x1ff7d8, counter=0x204abc;
    struct Movie { u32 fad, n; }; std::vector<Movie> movies{{354192,3284},{319729,2349},{322078,27135}}; } G;
static u32 user(u32 v) {
    if(v>=0x2000000||(v&3)) return 0;
    u32 pages=phys(G.kd+0xa0+G.slot*4), table=phys(pages+4*(v>>16)), desc=phys(table+12+4*((v>>12)&15));
    if((desc&0x1f000001)!=0xc000001) return 0;
    return phys(0x8c000000|(desc&0xfff000)|(v&4095));
}
#define P G.player
static u32 thread() { return phys(G.kd+8); }

// --- the log ---
static FILE *logf() {
    static FILE *f;
    if(!f) { f=std::fopen("ksim.csv","w"); if(!f) std::abort();
        std::fprintf(f,"us,event,thread,a,b,c,d,e,f,g,h,file\n"); }
    return f;
}
static double us(u64 c) { return c/200.0; }
struct Rings { u32 state,input,video,audio,ready,committed,late,cap,rate,file; };
static Rings rings() {
    Rings r{}; r.state=user(P+0x40);
    u32 d=user(P+0x33f0), s=user(d+12);
    r.input=user(G.rings+0x38)-user(G.rings+0x3c); r.video=user(G.rings+0x360)-user(G.rings+0x364); r.audio=user(G.rings+0x688)-user(G.rings+0x68c);
    r.file=G.file?user(user(G.file)+0xc):0;
    r.ready=user(s+60); r.committed=user(s+84); r.late=user(P+0x2f2c); r.cap=user(d+72); r.rate=user(s+12);
    return r;
}

// --- the card reader ---
static struct {
    double hold; bool holding;
    bool active, rx, rxslow, held, doomed;   // doomed: this reception ends early, in a loss
    u32 fad, left, next, last;       // next, last: card blocks of this request
    u32 pos;                         // the block the open stream would send next
    u32 base, first;                 // file start (fad) and its card offset
    int slow, level, since; bool polled;
    u64 start, end, issued, finished;
    u32 rafirst, racount; bool instant;  // the pool: card blocks held, from rafirst
    u64 blocks, slowblocks, losses, slowlosses, starts, stolen, reads, ahead;
} K;
static u32 movieBase(u32 fad) {
    for(auto &m:G.movies) if(fad-m.fad<m.n) return m.fad;
    return 0;
}
static void readGame();
bool kuiMovie(u32 fad) { readGame(); return kuiOn() && movieBase(fad)!=0; }
bool kuiActive() { return kuiOn() && K.active; }
static u64 cyc(double v) { return (u64)(v*200.0+0.5); }
static struct { double good,gap,cpu,loss,losscpu,slow,pf,ps,g2,pollcpu,yf,ys,xf,xs,copy; int win,adapt,ra; } T;
static void params() {
    static bool done; if(done) return; done=true;
    T.good=kuiParam("KSIM_GOOD",330); T.gap=kuiParam("KSIM_GAP",22); T.cpu=kuiParam("KSIM_CPU",77);
    T.loss=kuiParam("KSIM_LOSS",1050); T.losscpu=kuiParam("KSIM_LOSSCPU",900); T.slow=kuiParam("KSIM_SLOW",330);
    T.pf=kuiParam("KSIM_PF",1.0); T.ps=kuiParam("KSIM_PS",0.1); T.g2=kuiParam("KSIM_G2",1.5);
    T.pollcpu=kuiParam("KSIM_POLLCPU",350);
    // other holds of the bus: a picture copied to the graphics chip (chance per copy), and a steady rate (a second of reception)
    // what-ifs: the half-speed window's size (0: none), blocks read ahead into a pool between requests, and what taking one from it costs
    T.win=(int)kuiParam("KSIM_WIN",16); T.adapt=(int)kuiParam("KSIM_ADAPT",2); T.ra=(int)kuiParam("KSIM_RA",0)*2; T.copy=kuiParam("KSIM_RACOPY",12);
    T.yf=kuiParam("KSIM_YF",0); T.ys=kuiParam("KSIM_YS",0); T.xf=kuiParam("KSIM_XF",0); T.xs=kuiParam("KSIM_XS",0);
}
static void steal(double v) { kuiSteal+=(int64_t)cyc(v); K.stolen+=cyc(v); }
static double rnd() { static u32 s=12345u+(u32)kuiParam("KSIM_SEED",0)*7919u; s^=s<<13; s^=s>>17; s^=s<<5; return (s&0xffffff)/16777216.0; }
// The next reception, from now (gap: what the processor needs first).
static int arm(double gap, u64 now) {
    K.rx=true; K.rxslow=K.slow>0;
    const double len=T.good+(K.rxslow?T.slow:0), rate=K.rxslow?T.xs:T.xf;
    K.start=now+cyc(gap); K.end=K.start+cyc(len); K.doomed=rate>0 && rnd()<rate*len/1e6;
    return (int)((K.doomed?K.start+cyc(len*rnd()):K.end)-now);
}
// A byte was lost now: the card is stopped and started again, and a window at half speed follows. Returns the next event's delay.
static int lose(u64 now) {
    ++K.losses; ++K.starts;
    if(K.rxslow) { ++K.slowlosses; K.slow=0; K.polled=true; }
    else {
        if(K.since<8) { if(K.level<T.adapt) ++K.level; } else if(K.level) --K.level;
        K.since=0; K.slow=T.win<<K.level;
    }
    steal(T.losscpu);
    u64 again=std::max(now,K.start+cyc(T.loss));
    return arm(us(again-now),now);
}
// The sector's payload as the card holds it: raw 2352-byte sectors, 16 bytes of header.
static u32 blockOf(u32 fad, u32 byte) { return (u32)(((u64)(fad-150u)*2352u+16u+byte)/512u); }
static int raEvent=-1;
static int raBlock(int,int,int,void*);
static void raStop() { if(raEvent>=0) sh4_sched_request(raEvent,-1); }
static void raGo(u64 now) {      // between requests: the stream goes on into the pool
    if(!T.ra||(int)K.racount>=T.ra) return;
    if(raEvent<0) raEvent=sh4_sched_register(0,raBlock,nullptr);
    sh4_sched_request(raEvent,arm(T.gap,now));
}
int kuiStart(u32 fad, u32 n) {
    params(); u64 now=kuiNow();
    K.active=true; K.fad=fad; K.left=n; K.next=blockOf(fad,0); K.last=blockOf(fad+n-1,2047); K.issued=now; ++K.reads; K.instant=false;
    Rings r=rings();
    std::fprintf(logf(),"%.1f,start,%u,%u,%u,%.1f,%u,%u,%u,%u,%u,%u\n",us(now),thread(),fad,n,us(now-K.finished),r.input,r.video,r.audio,r.ready,K.racount,r.file);
    if(movieBase(fad)==fad) { K.slow=K.level=0; K.since=15; }
    if(T.ra) {
        const bool flying=K.rx; raStop();
        // the pool holds rafirst..rafirst+racount-1; a reception in flight is of the block after them
        if(K.next+1==K.rafirst) ++K.next;     // the block the last request ended in is still held
        if(K.next==K.rafirst) {
            u32 take=std::min(K.racount,K.last+1-K.next); steal(T.copy*take); K.ahead+=take;
            K.next+=take; K.rafirst+=take; K.racount-=take;
            if(K.next>K.last) {
                // all there; what is in flight stays the pool's
                K.instant=true;
                if(flying) { if(raEvent>=0) sh4_sched_request(raEvent,K.end>now?(int)(K.end-now):1); } else raGo(now);
                return (int)cyc(T.copy*take+1000);   // not before CE's driver waits for the interrupt: it would hang
            }
            if(flying) return K.end>now?(int)(K.end-now):1;
            return arm(T.gap,now);
        }
        K.rx=false; K.racount=0;
    }
    double wait=0;
    // KSIM_STALLAT=n KSIM_STALL=ms: the nth movie read waits this long once (the scheduler takes at most a second a step)
    if(K.reads==(u64)kuiParam("KSIM_STALLAT",0)) { K.hold=kuiParam("KSIM_STALL",0)*1000; K.holding=true; K.rx=false; std::fprintf(logf(),"%.1f,STALL,0,%.1f,,,,,,,,\n",us(now),K.hold); return 2000; }
    if(K.pos!=K.next && K.pos!=K.next+1) { ++K.starts; wait+=T.loss; }   // the card is somewhere else
    if(K.pos==K.next+1) ++K.next;                                       // its first block is still held
    return arm(T.gap+wait,now);
}
// A reception has ended well: what every one costs.
static void received() {
    K.rx=false; ++K.blocks;
    if(K.rxslow) ++K.slowblocks; else if(K.since<15) ++K.since;
    if(K.slow>0) --K.slow;
    steal(K.polled?T.pollcpu:T.cpu); K.polled=false;
}
static int raBlock(int,int,int,void*) {
    u64 now=kuiNow();
    if(K.doomed) return lose(now);
    received(); ++K.racount; K.pos=K.rafirst+K.racount;
    if((int)K.racount>=T.ra) return 0;
    return arm(T.gap,now);
}
// The reception in flight has ended. Returns the sectors that are complete now.
u32 kuiBlock(int *delay) {
    u64 now=kuiNow(); u32 done=0;
    if(K.holding) {
        const double step=std::min(K.hold,400000.0); K.hold-=step;
        if(step>0) { *delay=(int)cyc(step); return 0; }
        K.holding=false; K.pos=0; *delay=arm(T.gap+T.loss,now); return 0;
    }
    if(K.instant) { K.instant=false; done=K.left; K.fad+=K.left; K.left=0; }
    else {
        if(K.doomed) { *delay=lose(now); return 0; }
        received(); K.pos=K.next+1;
        while(K.left && blockOf(K.fad,2047)<=K.next) { ++K.fad; --K.left; ++done; }
        if(K.left) { ++K.next; *delay=arm(T.gap,now); return done; }
        K.rafirst=K.next+1; K.racount=0; raGo(now);
    }
    K.active=false; K.finished=now; *delay=0;
    std::fprintf(logf(),"%.1f,done,%u,%.1f,%llu,%llu,%llu,%llu,%.1f,%u,%llu\n",us(now),thread(),us(now-K.issued),
        (unsigned long long)K.blocks,(unsigned long long)K.slowblocks,(unsigned long long)K.losses,(unsigned long long)K.slowlosses,us(K.stolen),(unsigned)K.starts,(unsigned long long)K.ahead);
    return done;
}
extern int kuiSchedId;   // gdrom_hle.cpp's event
// during a request its own event waits for the block, between requests the pool's
static void lost_(u64 now) { const bool pool=T.ra&&(!K.active||K.instant); int d=lose(now); sh4_sched_request(pool?raEvent:kuiSchedId,d); }
extern "C" void kuiSound(u32 reads) {
    if(!kuiOn()) return;
    params();
    kuiSteal+=(int64_t)cyc(T.g2*reads);
    static const bool polls=std::getenv("KSIM_POLLS")!=nullptr;
    if(polls) { u32 sp=p_sh4rcb->cntx.r[15]; std::fprintf(logf(),"%.1f,poll,%u,%u,%d,%d,%x,%x,,,,\n",us(kuiNow()),thread(),reads,(int)K.rx,K.slow,p_sh4rcb->cntx.pr,user(sp&0x1ffffff)); }
    if(!K.rx) return;
    u64 now=kuiNow();
    if(now<K.start||now>=K.end) return;
    const double p=K.rxslow?T.ps:T.pf; bool lost=false;
    for(u32 i=0;i<reads&&!lost;i++) lost=rnd()<p;
    if(lost) lost_(now);
}
// A picture goes to the graphics chip through the store queues: three looks over its first 0.9 ms.
static int copier=-1, copies;
static int copying(int,int,int,void*) {
    u64 now=kuiNow();
    if(K.rx && now>=K.start && now<K.end && rnd()<(K.rxslow?T.ys:T.yf)) lost_(now);
    return --copies>0?(int)cyc(300):0;
}
static void copyPicture() {
    params(); if(T.yf<=0&&T.ys<=0) return;
    if(copier<0) copier=sh4_sched_register(0,copying,nullptr);
    copies=3; sh4_sched_request(copier,200);
}

// --- marked addresses in the game ---
KuiBlockHook kuiHooks[]={
    {0x5e9bc,0xd018,0x400b,"loop"}, {0x9c974,0x2f86,0x2f96,"snd"}, {0x9cdb8,0x2f86,0x2f96,"work"},
    {0x94684,0x7f10,0x4f26,"workend"}, {0x949ac,0x2f86,0x4f22,"feed"}, {0x9472c,0x2f86,0x4f22,"feedend"},
    {0x94c3c,0x2f86,0x2f96,"show"}, {0x56774,0x2f86,0x2f96,"flip"}, {0x5e9d4,0xafec,0x0009,"flipend"},
    {0x9c040,0xd001,0x6002,"read"}, {0x9ba22,0x2008,0x8b0a,"readend"}, {0x95990,0x5b8d,0xe301,"SHORT"},
    {0x9ea18,0x51ce,0x7101,"late"}, {0x9eb46,0xe068,0x05fe,"pic"}, {0x97db8,0x2f86,0x2f96,"yuv"},
    {0x94b78,0x4f22,0x7ff0,"file"}, {0x95990,0xb55b,0x5b8d,"SHORT"},  // the second form: Surfer 3 and 4 count here
};
const unsigned kuiHookCount=sizeof(kuiHooks)/sizeof(*kuiHooks);
static std::vector<std::pair<u32,u16>> soundAt;
enum { H_WORK=2, H_SHORT=11, H_YUV=14, H_FILE=15, H_SHORT2=16 };
static void readGame() {
    static bool done; if(done) return; done=true;
    const char *name=std::getenv("KSIM_GAME"); if(!name) return;
    FILE *f=std::fopen(name,"r"); if(!f) std::abort();
    char k[32]; unsigned a,b; G.movies.clear(); for(auto &h:kuiHooks) h.va=0xffffffff;
    while(std::fscanf(f,"%31s %x %x",k,&a,&b)==3) {
        std::string s=k;
        if(s=="kd") { G.kd=a; G.slot=b; } else if(s=="player") G.player=a; else if(s=="rings") G.rings=a; else if(s=="file") G.file=a; else if(s=="counter") G.counter=a;
        else if(s=="movie") G.movies.push_back({a,b}); else if(s=="sound") soundAt.push_back({a,0}); else if(s=="hook"||s=="code") { if(a>=kuiHookCount) std::abort(); if(s=="hook") kuiHooks[a].va=b; else { kuiHooks[a].first=(u16)b; kuiHooks[a].second=(u16)(b>>16); } } else std::abort();
    }
    std::fclose(f);
}
int kuiHookFor(u32 va, const u16 *c, u32 bytes) {
    readGame();
    for(unsigned i=0;i<kuiHookCount;i++)
        if(kuiHooks[i].va==va && bytes>=4 && c[0]==kuiHooks[i].first && c[1]==kuiHooks[i].second) return (int)i;
    return -1;
}
bool kuiSoundAt(u32 va, const u16 *c) { readGame(); for(auto &s:soundAt) if(s.first==va) return (c[0]&0xf00e)==0x6000||(c[0]&0xf00f)==0x6001||(c[0]&0xf00f)==0x6002; return false; }
// The sound driver's repeated read: a long load, fifty NOPs or more, the load again.
u32 kuiSoundReads(const u16 *c, u32 bytes) {
    u32 n=bytes/2, reads=0;
    for(u32 i=0;i+60<n;i++) if((c[i]&0xf00f)==0x6002) {
        u32 j=i+1; while(j<n && j<i+4 && c[j]!=9) ++j;
        u32 k=j; while(k<n && c[k]==9) ++k;
        if(k-j>=50 && k<n && (c[k]&0xf00f)==0x6002) { reads+=2; i=k; }
    }
    return reads;
}
u32 kuiScale(u32 va, u32 cycles) {
    static const double all=kuiParam("KSIM_ALL",1.0), player=kuiParam("KSIM_PLAYER",1.0);
    double k=all; if(va>=0x93c00&&va<0xb6000) k*=player;
    u32 v=(u32)(cycles*k+0.5); return v?v:1u;
}
// --- processor time by thread, sampled; ring levels every 5 ms ---
static int sampler=-1; static u64 idle;
static std::map<u32,u32> share, pcs;
// The report's own code (TT: the linked test program, put at 8C009000) hooked on CE's timer entry TT_AT seconds into the
// sampling. TT_HOLD: seconds after that the pad is held (0: never). TT_DEAD: the game's own pad polling is cut off then.
// TT_WATCH: words printed each second. ttIn: samples with the processor in that program.
unsigned ttMine=0,ttGame=0; bool ttHeld=false, ttDead=false; static unsigned ttIn=0;
static void ttVisit(unsigned n) {
    static const char *name=std::getenv("TT"); if(!name) return;
    auto num=[](const char *k,int b){ const char *v=std::getenv(k); return v?(unsigned)std::strtoul(v,0,b):0u; };
    static const unsigned at=num("TT_AT",10)*4000u, hold=num("TT_HOLD",10)*4000u, dead=num("TT_DEAD",10), boot=num("TT_BOOT",16), menu=num("TT_MENU",16);
    static bool said=false; static unsigned held=0;
    u32 *m=(u32*)&mem_b[0]; auto w=[&](u32 a)->u32&{return m[(a&0xffffff)/4];};
    const u32 kd=0x8c000000u|(G.kd&0xffffff), te=kd+0x404+0x80, pc=p_sh4rcb->cntx.pc;
    if(n>at && (pc&0x1fffffff)>=0xc009000 && (pc&0x1fffffff)<0xc00cff0) ++ttIn;
    if(n==at) {
        unsigned used=0; for(u32 a=0x8c009000;a<0x8c00e000;a+=4) used+=w(a)!=0;
        std::fprintf(stderr,"TT kd %08x used words %u timer entry %08x ms %u\n",kd,used,w(te),w(kd+0x88));
        FILE *f=std::fopen(name,"rb"); static u8 b[0x5000]; std::memset(b,0,sizeof b); size_t k=std::fread(b,1,sizeof b,f); (void)k; std::fclose(f);
        std::memcpy(&w(0x8c009000),b,0x4ff0);
        w(0x8c008324)=kd+0x340; w(0x8c008328)=kd+0x2a8; w(0x8c00832c)=kd+0x84; w(0x8c008330)=kd+0x404; w(0x8c0000e0)=menu;
        w(0x8c009008)=w(te); w(te)=boot;
    }
    if(n==at+4000) std::fprintf(stderr,"TT installs %u original %08x entry now %08x\n",w(0x8c00900c),w(0x8c009010),w(te));
    if(hold && n==at+hold) { ttHeld=true; ttDead=dead&1; held=n; std::fprintf(stderr,"TT held at %.2f\n",us(sh4_sched_now64())/1e6); }
    if(n>at && (n-at)%4000==0) if(const char *q=std::getenv("TT_WATCH")) {
        std::fprintf(stderr,"TW %.2f in %u of %u, asked by it %u, by the game %u:",us(sh4_sched_now64())/1e6,ttIn,n-at,ttMine,ttGame);
        while(*q) { char *e; u32 a=std::strtoul(q,&e,16); q=*e?e+1:e; std::fprintf(stderr," %x=%x",a&0xffff,w(a)); } std::fputc('\n',stderr); }
    if(!said && n>at && w(0x8c00cffc)==0x454e4f44) { said=true; std::fprintf(stderr,"TT ENDED %.2f s after the hold\n%.1024s\nTT mine %u game %u\n",(n-held)/4000.0,(char*)&w(0x8c00d000),ttMine,ttGame);std::fflush(stderr); }
}
static int sample(int,int,int,void*) {
    static unsigned n; static u64 lastIdle;
    ++share[kuiSteal>=448?1u:thread()]; { static const double at=kuiParam("KSIM_DUMP",0); static bool dumped; if(at>0&&!dumped&&us(sh4_sched_now64())>=at*1e6) { dumped=true; FILE *f=std::fopen("ram.bin","wb"); std::fwrite(&mem_b[0],1,16<<20,f); std::fclose(f); } } ++pcs[p_sh4rcb->cntx.pc];
    ttVisit(n+1);
    if(++n%20==0) {
        Rings r=rings();
        if(r.state==4||r.state==3||r.state==2)
            std::fprintf(logf(),"%.1f,ring,%u,%u,%u,%u,%u,%u,%u,%08x,%d,%u\n",us(sh4_sched_now64()),thread(),r.state,r.input,r.video,r.audio,r.ready,r.late,user(G.counter),K.active?(int)K.left:-1,r.file);
    }
    if(n%4000==0) {
        for(auto &x:share) std::fprintf(logf(),"%.1f,share,%u,%u,%.1f,,,,,,\n",us(sh4_sched_now64()),x.first,x.second,us(idle-lastIdle));
        share.clear(); lastIdle=idle;
        if(std::getenv("KSIM_PCS")) { static FILE *pf=std::fopen("pcs.csv","w"); for(auto &x:pcs) if(x.second>1) std::fprintf(pf,"%.1f,%08x,%u\n",us(sh4_sched_now64()),x.first,x.second); std::fflush(pf); } pcs.clear(); std::fflush(logf());
    }
    return 50000;  // 0.25 ms
}
extern "C" void kuiIdle(u32 c) { idle+=c; }
// The program's own slot of CE's memory map: the one whose page tables show the code that is running.
static void findSlot(u32 id) {
    static bool done; if(done) return;
    const u32 va=kuiHooks[id].va, was=G.slot; 
    for(u32 s=1;s<33;s++) { G.slot=s; u32 w=user(va&~3u); if((va&2?w>>16:w&0xffff)==kuiHooks[id].first) { done=true; if(s!=was) std::fprintf(stderr,"KSIM slot %u\n",s); return; } }
    G.slot=was;
}
extern "C" void kuiHook(u32 id) {
    if(!kuiOn()) return;
    findSlot(id);
    if(sampler<0) { sampler=sh4_sched_register(0,sample,nullptr); sh4_sched_request(sampler,50000); }
    static u64 last[32]; u64 now=kuiNow(); u64 gap=now-last[id]; last[id]=now;
    if(id==H_YUV) copyPicture();
    if((id==H_FILE) && gap<cyc(1000)) return;          // the worker spins: only its gaps
    if((id==H_WORK) && gap<cyc(200)) return;
    if(id==H_SHORT||id==H_SHORT2||id==H_FILE) {
        Rings r=rings();
        std::fprintf(logf(),"%.1f,%s,%u,%.1f,%u,%u,%u,%u,%u,%d,%.1f,%u\n",us(now),kuiHooks[id].name,thread(),us(gap),
            r.input,r.video,r.audio,r.ready,r.late,K.active?(int)K.left:-1,us(now-(K.active?K.issued:K.finished)),r.file);
    } else std::fprintf(logf(),"%.1f,%s,%u,%.1f,,,,,,,\n",us(now),kuiHooks[id].name,thread(),us(gap));
}

static bool gdlog() { static const bool on=std::getenv("KSIM_GDLOG")!=nullptr; return on && user(P+0x40)==(u32)std::atoi(std::getenv("KSIM_GDLOG")); }
void kuiGdCall(u32 f, u32 a, u32 b) { if(kuiOn()&&gdlog()) std::fprintf(logf(),"%.1f,gd,%u,%u,%u,%08x,%d,,,,,\n",us(kuiNow()),thread(),f,a,b,K.active?(int)K.left:-1); }
void kuiGdRet(u32 r, u32 s, u32 n) { if(kuiOn()&&gdlog()) std::fprintf(logf(),"%.1f,gdret,%u,%d,%u,%u,,,,,,\n",us(kuiNow()),thread(),(int)r,s,n); }
void kuiNote(u32 a, u32 b, u32 c) { if(gdlog()) std::fprintf(logf(),"%.1f,note,%u,%x,%x,%x,%x,,,,,\n",us(kuiNow()),thread(),a,b,c,p_sh4rcb->cntx.sr.getFull()); }

// --- tracing any program's block starts. RTRACE: a file of "va first second mode name"
// mode c: count (a line each second of the game), l: a line each time, w: with the wide string at R4, a: the narrow one
struct ReHook { u32 va; u16 first, second; char mode; std::string name; u64 n, last; std::string words; };
static std::vector<ReHook> reHooks;
static u32 reWord(u32 v) { // the running process's word at v
    if(v&3) return 0;
    if(v>=0x80000000) return phys(v);
    const u32 slot=phys(phys(G.kd+0x90)+12)>>25; if(v<0x2000000) v|=slot<<25;
    u32 pages=phys(G.kd+0xa0+(v>>25)*4), table=phys(pages+4*((v>>16)&0x1ff)), desc=phys(table+12+4*((v>>12)&15));
    if(!(desc&1)) return 0;
    return phys(0x8c000000|(desc&0xfff000)|(v&4095));
}
static u32 reByte(u32 v) { return reWord(v&~3u)>>(8*(v&3))&255; }
static void reLoad() {
    static bool done; if(done) return; done=true;
    const char *n=std::getenv("RTRACE"); if(!n) return; FILE *f=std::fopen(n,"r"); if(!f) std::abort();
    unsigned a,b,c; char m,k[160]; while(std::fscanf(f,"%x %x %x %c %159s",&a,&b,&c,&m,k)==5) { std::string nm=k, wd; size_t at=nm.find('@'); if(at!=std::string::npos) { wd=nm.substr(at+1); nm.resize(at); } reHooks.push_back({a,(u16)b,(u16)c,m,nm,0,0,wd}); } std::fclose(f);
    if(const char *kd=std::getenv("RKD")) G.kd=std::strtoul(kd,0,16);
}
int reHookFor(u32 va, const u16 *c, u32 bytes) {
    reLoad();
    for(unsigned i=0;i<reHooks.size();i++) if(reHooks[i].va==va && c[0]==reHooks[i].first && (bytes<4 || c[1]==reHooks[i].second)) return (int)i;
    return -1;
}
void reHook(u32 id) {
    ReHook &h=reHooks[id]; u64 now=kuiNow(); auto &r=p_sh4rcb->cntx.r; ++h.n;
    if(h.mode=='c') {
        static u64 next; if(now>=next) { next=now+200000000ull; std::fprintf(stderr,"RC %.3f",now/2e8); for(auto &x:reHooks) { std::fprintf(stderr," %s=%llu",x.name.c_str(),(unsigned long long)(x.n-x.last)); x.last=x.n; } std::fputc('\n',stderr); }
        return;
    }
    std::fprintf(stderr,"RE %.4f t%08x %s %x %x %x %x pr %x",now/2e8,thread(),h.name.c_str(),r[4],r[5],r[6],r[7],p_sh4rcb->cntx.pr);
    if(h.mode=='w') { std::fputs(" \"",stderr); for(u32 a=r[4],i=0;i<80;i++,a+=2) { u32 b=reByte(a); if(!b) break; std::fputc(b,stderr); } std::fputc('"',stderr); }
    if(h.mode=='a') { std::fputs(" \"",stderr); for(u32 a=r[4],i=0;i<80;i++,a++) { u32 b=reByte(a); if(!b) break; std::fputc(b,stderr); } std::fputc('"',stderr); }
    std::fprintf(stderr," r0 %x",r[0]);
    for(const char *q=h.words.c_str();*q;) { // words: [rN+]hex, comma separated
        u32 a=0; if(*q=='r') { char *e; a=r[std::strtoul(q+1,&e,10)]; q=e; if(*q=='+') ++q; }
        char *e; a+=std::strtoul(q,&e,16); q=e; if(*q==',') ++q; std::fprintf(stderr," [%x]=%x",a,reWord(a));
    }
    std::fputc('\n',stderr);
}
