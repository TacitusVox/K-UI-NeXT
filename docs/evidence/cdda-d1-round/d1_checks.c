/* Round D-1 (docs/cdda-groups-c-d-study.md, "Round D-1: the written spec"), host checks 2 and 4 on the owner's
 * programs, K-UI's build (KUI_NATIVE_LAYOUT_RULES):
 *   bind    the record as K-UI's launch check builds it; the root's argument transport run on an SH integer model
 *           (tests/test_vmu_native_layout.c's model, copied) from the root's literal loads into the SDK's own
 *           initializer; then the reader's binding, kui_vmu_native_layout_bind_checked, over that memory with
 *           the lease at the record pool's bottom.
 *   mutate  each refusal the spec names, made in a copy of the program at the rule's root (or a second copy of
 *           the root appended after the program): the layout proof with the rules asked for finds no layout and
 *           K-UI's record path gives no record. The unchanged program is the control.
 * For rule D2 the model starts at the earlier call's delay slot, a store through a register the model has not
 * set; that one word is a no-op in the model's memory only (never in the program the proof reads).
 * Prints flags, numbers, offsets and digests only, never program bytes. usage: d1_checks bind|mutate STARTUP */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/vmu_native_background.h"
#include "kui/vmu_native_discovery.h"
#include "kui/vmu_native_layout.h"
#include "kui/vmu_native_program.h"
#include "kui/vmu_native_resolution_cache.h"
#include "kui/sha256_prefix.h"
#if !KUI_NATIVE_LAYOUT_RULES
#error "K-UI's build with the layout rules"
#endif
static const uint32_t LOAD=UINT32_C(0x8c010000);
static void fail(const char *what,unsigned line) {printf("{\"error\":\"%s\",\"line\":%u}\n",what,line);exit(3);}
#define CHECK(x) do {if(!(x)) fail(#x,__LINE__);} while(0)
static uint8_t *memory;
static uint32_t physical(uint32_t a) {return a&0x1fffffffu;}
static void put(uint32_t a,uint32_t v) {
    CHECK(physical(a)>=0x0c000000u && physical(a)<=0x0cfffffcu);memcpy(memory+physical(a)-0x0c000000u,&v,4u);
}
static bool read_memory(void *context,uint32_t a,unsigned width,uint32_t *v) {
    (void)context;uint32_t p=physical(a),area=a&0xe0000000u;
    if((area!=0 && area!=0x80000000u && area!=0xa0000000u) || width!=4u ||
       p<0x0c000000u || p>0x0cfffffcu || (p&3u)) return false;
    memcpy(v,memory+p-0x0c000000u,4u);return true;
}
/* tests/test_vmu_native_layout.c's SH integer model, copied. */
struct sh_model {uint32_t r[16],pc,pr,sr;bool t;unsigned calls;};
static uint16_t sh_word(uint32_t a) {uint16_t v;CHECK(physical(a)>=0x0c000000u && physical(a)<=0x0cfffffeu);memcpy(&v,memory+physical(a)-0x0c000000u,2u);return v;}
static uint32_t sh_long(uint32_t a) {uint32_t v;CHECK(read_memory(NULL,a,4u,&v));return v;}
static void sh_simple(struct sh_model *m,uint16_t op,uint32_t pc) {
    unsigned n=(op>>8)&15u,s=(op>>4)&15u;
    if(op==0x0009u) return;
    if((op&0xf000u)==0xe000u) m->r[n]=(uint32_t)(int32_t)(int8_t)op;
    else if((op&0xf000u)==0x7000u) m->r[n]+=(uint32_t)(int32_t)(int8_t)op;
    else if((op&0xf000u)==0xd000u) m->r[n]=sh_long(((pc+4u)&~3u)+4u*(op&255u));
    else if((op&0xf000u)==0x9000u) m->r[n]=(uint32_t)(int32_t)(int16_t)sh_word(pc+4u+2u*(op&255u));
    else if((op&0xf000u)==0x1000u) put(m->r[n]+4u*(op&15u),m->r[s]);
    else if((op&0xf000u)==0x5000u) m->r[n]=sh_long(m->r[s]+4u*(op&15u));
    else if((op&0xf00fu)==0x6003u) m->r[n]=m->r[s];
    else if((op&0xf00fu)==0x6002u) m->r[n]=sh_long(m->r[s]);
    else if((op&0xf00fu)==0x2006u) {m->r[n]-=4u;put(m->r[n],m->r[s]);}
    else if((op&0xf00fu)==0x2002u) put(m->r[n],m->r[s]);
    else if((op&0xf00fu)==0x0006u) put(m->r[0]+m->r[n],m->r[s]);
    else if((op&0xf00fu)==0x000eu) m->r[n]=sh_long(m->r[0]+m->r[s]);
    else if((op&0xf00fu)==0x300cu) m->r[n]+=m->r[s];
    else if((op&0xf00fu)==0x3002u) m->t=m->r[n]>=m->r[s];
    else if((op&0xf00fu)==0x3003u) m->t=(int32_t)m->r[n]>=(int32_t)m->r[s];
    else if((op&0xf00fu)==0x2008u) m->t=!(m->r[n]&m->r[s]);
    else if((op&0xf00fu)==0x2009u) m->r[n]&=m->r[s];
    else if((op&0xf00fu)==0x200bu) m->r[n]|=m->r[s];
    else if((op&0xf0ffu)==0x4008u) m->r[n]<<=2u;
    else if((op&0xf0ffu)==0x4009u) m->r[n]>>=2u;
    else if((op&0xf0ffu)==0x4015u) m->t=(int32_t)m->r[n]>0;
    else if((op&0xf0ffu)==0x0002u) m->r[n]=m->sr;
    else if((op&0xf0ffu)==0x400eu) m->sr=m->r[n];
    else if(op==0x4f22u) {m->r[15]-=4u;put(m->r[15],m->pr);}
    else if((op&0xff00u)==0xc900u) m->r[0]&=op&255u;
    else if((op&0xff00u)==0xcb00u) m->r[0]|=op&255u;
    else {fprintf(stderr,"Unsupported transport-model op %04x at %08x\n",op,pc);fail("model op",__LINE__);}
}
/* tests/test_vmu_native_layout.c's transport_model, copied; returns the calls entered. */
static unsigned transport_model(const struct kui_vmu_native_discovery *d,const struct kui_vmu_native_layout *l) {
    bool uniform=l->rx_layout==KUI_VMU_NATIVE_RX_UNIFORM48;
    uint32_t constructor=0u;
    if(uniform) {uint32_t pc=l->initializer+108u;constructor=sh_long(((pc+4u)&~3u)+4u*(sh_word(pc)&255u));}
    bool tail=uniform && (sh_word(l->initializer_call)&0xf0ffu)==0x402bu;
    uint32_t filled=kui_vmu_native_early_server(d->family)?90u:86u;
    struct sh_model m={0};m.pc=l->initializer_call-(uniform?(tail?6u:8u):12u);m.sr=0x600000e0u;m.r[15]=0x0c900000u;m.r[10]=0x12345678u;
    for(unsigned step=0;step<10000u;step++) {
        if(physical(m.pc)==(uniform?physical(constructor)+filled:physical(l->initializer)+238u)) {
            CHECK(m.calls==(uniform?4u:3u));
            CHECK(sh_long(d->manager_initial+0xfc4u)==l->tx_base);
            CHECK(sh_long(d->manager_initial+0xfc8u)==l->rx_base);
            for(unsigned i=0;i<48u;i++) CHECK(sh_long(d->manager_initial+0xfe8u+4u*i)==l->rx_slots[i]);
            return m.calls;
        }
        uint16_t op=sh_word(m.pc);uint32_t next=m.pc+2u;
        if((op&0xf0ffu)==0x400bu || (op&0xf0ffu)==0x402bu || (op&0xf000u)==0xb000u) {
            uint32_t target;
            if((op&0xf000u)==0xb000u) {int32_t delta=(int32_t)((op&4095u)^2048u)-2048;target=m.pc+4u+(uint32_t)(2*delta);}
            else target=m.r[(op>>8)&15u];
            if((op&0xf0ffu)!=0x402bu) m.pr=m.pc+4u;
            sh_simple(&m,sh_word(m.pc+2u),m.pc+2u);next=m.pc+4u;
            bool enter=m.calls==0u || physical(target)==physical(l->initializer_wrapper) || physical(target)==physical(l->initializer) ||
                (uniform && physical(target)==physical(constructor));
            if(enter) {++m.calls;next=target;} else {
                for(unsigned i=0;i<8u;i++) m.r[i]=0xc0ffee00u+i;
                m.r[0]=0u;
            }
        } else if((op&0xff00u)==0x8900u || (op&0xff00u)==0x8b00u ||
                  (op&0xff00u)==0x8d00u || (op&0xff00u)==0x8f00u) {
            bool wanted=(op&0x0200u)?!m.t:m.t;bool delayed=(op&0x0400u)!=0;
            if(delayed) {sh_simple(&m,sh_word(m.pc+2u),m.pc+2u);next+=2u;}
            if(wanted) next=m.pc+4u+(uint32_t)(2*(int32_t)(int8_t)op);
        } else sh_simple(&m,op,m.pc);
        m.pc=next;
    }
    fail("model ran out of steps",__LINE__);return 0u;
}
static uint16_t u16(const uint8_t *p) {return (uint16_t)(p[0]|(uint16_t)p[1]<<8);}
static void w16(uint8_t *p,uint16_t v) {p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}
/* The proof with the rules asked for, and K-UI's record path. */
struct answer {bool layout,record;uint32_t layout_rule,record_rule;struct kui_vmu_native_layout l;
    struct kui_vmu_native_discovery d;};
static struct answer ask(const uint8_t *image,size_t n,struct kui_vmu_native_resolution *r) {
    struct answer a;memset(&a,0,sizeof(a));
    a.layout=kui_vmu_native_discover_layout_rules(image,n,LOAD,&a.d,&a.l,NULL,true,&a.layout_rule);
    static uint8_t wire[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES];
    struct kui_sha256_prefix marks={0};uint8_t whole[32];
    kui_sha256_prefix_hash(&marks,image,n,whole);
    bool proof=false;
    a.record=kui_vmu_native_resolution_cache_build_layout(image,n,LOAD,wire,sizeof(wire),r,&marks,
        0x3fu|KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF,&proof,&a.record_rule);
    kui_sha256_prefix_free(&marks);
    return a;
}
static uint32_t literal_at(size_t pc,const uint8_t *p) {return (uint32_t)(((pc+4u)&~(size_t)3u)+4u*(u16(p+pc)&255u));}
int main(int argc,char **argv) {
    if(argc!=3) return 2;
    bool bind=!strcmp(argv[1],"bind");if(!bind && strcmp(argv[1],"mutate")) return 2;
    FILE *file=fopen(argv[2],"rb");if(!file)return 2;
    fseek(file,0,SEEK_END);long length=ftell(file);fseek(file,0,SEEK_SET);
    uint8_t *image=malloc((size_t)length);if(!image||fread(image,1,(size_t)length,file)!=(size_t)length)return 2;
    fclose(file);
    size_t selected=0u;size_t n=kui_vmu_native_program_extent(image,(size_t)length,LOAD,&selected)?selected:(size_t)length;
    struct kui_vmu_native_resolution *r=calloc(1,sizeof(*r));
    struct answer a=ask(image,n,r);
    printf("{\"extent\":%zu,\"layout\":%s,\"layout_rule\":%u,\"record\":%s,\"record_rule\":%u",n,a.layout?"true":"false",
        a.layout_rule,a.record?"true":"false",a.record_rule);
    if(!a.layout || !a.layout_rule) {printf("}\n");return 0;}
    const bool uniform=a.l.rx_layout==KUI_VMU_NATIVE_RX_UNIFORM48;
    const size_t call=physical(a.l.initializer_call)-physical(LOAD);
    printf(",\"uniform\":%s,\"root\":%zu",uniform?"true":"false",call);
    if(bind) {
        CHECK(a.record && a.record_rule==a.layout_rule && !memcmp(&r->layout,&a.l,sizeof(a.l)));
        memory=calloc(1,0x1000000u);CHECK(memory);
        CHECK(physical(LOAD)+n<=0x0d000000u);
        memcpy(memory+physical(LOAD)-0x0c000000u,image,n);
        if(a.layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D2) {
            CHECK((u16(image+call-8u)&0xf00fu)==0x2002u);
            w16(memory+physical(LOAD)-0x0c000000u+call-8u,0x0009u);
        }
        unsigned calls=transport_model(&r->driver,&r->layout);
        const uint32_t lease=KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES;
        struct kui_vmu_native_runtime_config c={.version=1u,.bytes=sizeof(c),
            .lease_address=((r->call.entry_begin+31u)&~31u)+32u,.lease_bytes=lease,.lease_header_bytes=32u,
            .required_lease_bytes=lease};
        struct kui_vmu_native_layout_diagnostic diag;
        bool bound=kui_vmu_native_layout_bind_checked(&r->layout,&r->driver,read_memory,NULL,&c,&diag);
        bool slots=bound && c.rx_base==r->layout.rx_base && !memcmp(c.rx_slots,r->layout.rx_slots,sizeof(c.rx_slots));
        printf(",\"model_calls\":%u,\"bound\":%s,\"slots\":%s,\"diag\":[%u,%u,%u,%u],\"inputs\":%u,\"lease\":%u}\n",
            calls,bound?"true":"false",slots?"true":"false",diag.code,diag.address,diag.value,diag.expected,
            r->layout.inputs,c.lease_address);
        return 0;
    }
    /* Mutations. Each is made alone on a fresh copy; the root is the rule's. */
    CHECK(a.record==(a.record_rule!=0u));
    uint8_t *p=malloc(n+4096u);CHECK(p);
    struct {const char *name;size_t at;uint16_t value;} m[24];unsigned count=0;
#define MUT(nm,a_,v) do {m[count].name=(nm);m[count].at=(a_);m[count].value=(v);++count;} while(0)
    size_t lo,hi;
    if(a.layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D2) {
        const unsigned target=(u16(image+call)>>8)&15u;
        MUT("delay slot writes R5",call-8u,0x6523u);
        MUT("delay slot writes R6",call-8u,0x6623u);
        MUT("delay slot writes the target",call-8u,(uint16_t)(0x6023u|target<<8));
        MUT("pre-decrement store",call-8u,(uint16_t)((u16(image+call-8u)&0xfff0u)|6u));
        MUT("displacement store",call-8u,(uint16_t)(0x1000u|(u16(image+call-8u)&0x0ff0u)|1u));
        MUT("mode other than zero",call+2u,0xe401u);
        MUT("earlier call not a JSR",call-10u,0x0009u);
        lo=(call-10u)&~(size_t)3u;
        hi=call+4u;
        for(size_t at=call-6u;at<call;at+=2u) {size_t lit=literal_at(at,image)+4u;if(lit>hi)hi=lit;}
    } else {
        MUT("count 11",call-10u,0xe30bu);
        MUT("count 13",call-10u,0xe30du);
        MUT("mode other than zero",call+2u,0xe401u);
        MUT("earlier delay slot writes R5",call-14u,0x6523u);
        MUT("earlier delay slot writes R6",call-14u,0x6623u);
        MUT("earlier delay slot writes the target R2",call-14u,0x6223u);
        MUT("earlier delay slot is a store",call-14u,0x2122u);
        MUT("earlier call not a JSR",call-16u,0x0009u);
        MUT("call through R3",call,0x430bu);
        lo=(call-16u)&~(size_t)3u;
        hi=call+4u;
        for(size_t at=call-12u;at<call;at+=2u) if((u16(image+at)&0xf000u)==0xd000u) {
            size_t lit=literal_at(at,image)+4u;if(lit>hi)hi=lit;
        }
    }
    printf(",\"mutations\":[");
    unsigned refused=0;
    for(unsigned i=0;i<count;i++) {
        memcpy(p,image,n);CHECK(u16(p+m[i].at)!=m[i].value);w16(p+m[i].at,m[i].value);
        struct answer b=ask(p,n,r);bool ok=!b.layout && !b.record;refused+=ok;
        printf("%s{\"what\":\"%s\",\"at\":%zu,\"layout\":%s,\"record\":%s}",i?",":"",m[i].name,m[i].at,
            b.layout?"true":"false",b.record?"true":"false");
    }
    /* A second root: the root, its window and its literals copied to a second place at the same alignment,
     * after the program or, where a longer image changes the proof, over other bytes of it. The control at
     * that place is the same copy with its root call made a no-op: it must give the program's own answer, so
     * that the refusal is the second root's alone. */
    size_t span=hi-lo;CHECK(span<=4000u);
    size_t place=0u,total=0u;bool placed=false;unsigned tried=0u;struct answer b={0};
    for(size_t candidate=0u;!placed && tried<64u;candidate++) {
        size_t to,bytes;
        if(!candidate) {to=(n+3u)&~(size_t)3u;bytes=to+span;}
        else {to=0x1000u+(candidate-1u)*0x8000u;bytes=n;if(to+span>n)break;
            if(to<hi && lo<to+span) continue;}
        ++tried;
        memset(p,0,n+4096u);memcpy(p,image,n);memcpy(p+to,image+lo,span);
        w16(p+to+(call-lo),0x0009u);
        struct answer c=ask(p,bytes,r);
        if(!c.layout || c.layout_rule!=a.layout_rule || c.record!=a.record) continue;
        memcpy(p+to,image+lo,span);
        b=ask(p,bytes,r);place=to;total=bytes;placed=true;
    }
    bool ok=placed && !b.layout && !b.record;refused+=ok;
    printf(",{\"what\":\"second root\",\"span\":%zu,\"placed\":%s,\"at\":%zu,\"after_program\":%s,\"tried\":%u,"
        "\"layout\":%s,\"record\":%s}],\"refused\":%u,\"of\":%u}\n",span,placed?"true":"false",place,
        placed && total>n?"true":"false",tried,b.layout?"true":"false",b.record?"true":"false",refused,count+1u);
    free(p);free(r);free(image);
    return 0;
}
