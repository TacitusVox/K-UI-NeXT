/* SPDX-License-Identifier: GPL-3.0-only */
/* The second family 3 start-up form (docs/cdda-f1-later-round-1b-spec.md
 * 3.2, 3.3 and section 4's commit 1 cases), compiled with
 * KUI_NATIVE_EARLY_P2_FORM2 and without: tests/run_native_exit_rules.sh
 * runs it in every state. startup_p2()'s answer is the driver's family:
 * 1 family 3 (EARLY_P2), 0 family 2 (EARLY), -1 refused (finish()).
 *
 * The originals, where given (paths only, never committed): KUI_TEST_V8_J
 * (1398), KUI_TEST_V8_PAL (1399), KUI_TEST_V8_US (1400), KUI_TEST_MDK2_PAL
 * (681) and KUI_TEST_MDK2_US (682), each a 1ST_READ.BIN. Absent, skipped. */
#include "../src/core/vmu_native_discovery.c"
#include "native_early_p2_form2_image.h"
#include "kui/vmu_native_layout.h"
#include "kui/vmu_native_program.h"
#include <stdio.h>
#include <stdlib.h>

#if defined(KUI_NATIVE_EARLY_P2_FORM2) && KUI_NATIVE_EARLY_P2_FORM2
#define FORM2 1
#else
#define FORM2 0
#endif

static int failures;
#define CHECK(c,...) do { if(!(c)) { fprintf(stderr,"%s:%d: ",__FILE__,__LINE__); \
    fprintf(stderr,__VA_ARGS__);fputc('\n',stderr);++failures; } } while(0)

static uint8_t img[F2_BYTES];
static size_t slots[F2_LOADS];
static struct kui_vmu_native_discovery drv;

static void fresh(void) {f2_image(img,slots);f2_driver(&drv,F2_BYTES);}
static int answer(size_t *chosen) {
    size_t at=SIZE_MAX;const int r=startup_p2(img,F2_BYTES,F2_LOAD,&drv,&at);
    if(chosen)*chosen=at;
    return r;
}
static unsigned anchors_left(unsigned changed) {
    unsigned left=0;
    for(unsigned a=0;a<3u;a++) {
        const unsigned from=a==0?0u:a==1?12u:34u,count=a==0?9u:a==1?3u:6u;
        left+=!(changed>=from && changed<from+count);
    }
    return left;
}
#if FORM2
static bool call(uint32_t out[6]) {return kui_vmu_native_early_p2_form2_call(img,F2_BYTES,&drv,out);}
#endif

static void exact(void) {
    fresh();size_t at;const int r=answer(&at);
    const bool calls=kui_vmu_native_early_p2_calls_valid(img,F2_BYTES,&drv,F2_LOAD+F2_HEAD+0x6au,F2_LOAD+F2_HEAD+0x92u);
#if FORM2
    CHECK(r==1 && at==F2_HEAD,"the exact form: %d at %zx",r,at);
    CHECK(calls,"the exact form's heap call at +0x6A and Maple call at +0x92");
    CHECK(kui_vmu_native_early_p2_layout_call_valid(img,F2_BYTES,&drv,F2_LOAD+F2_HEAD+0x92u),"the layout's Maple call");
    uint32_t out[6]={0};
    CHECK(call(out),"the exact form's closed form");
    CHECK(out[0]==F2_LOAD+slots[10] && out[1]==F2_HEAP_TARGET && out[2]==F2_LOAD+F2_HEAD+0x68u &&
          out[3]==F2_LOAD+F2_HEAD+0x6au && out[4]==f2_pool_first(F2_END_WORD) && out[5]==f2_pool_bytes(F2_END_WORD),
          "closed form %08x %08x %08x %08x %08x %08x",out[0],out[1],out[2],out[3],out[4],out[5]);
    CHECK(out[4]==UINT32_C(0x8c100020) && out[5]==UINT32_C(0x00efbfe0),"the pool %08x + %08x",out[4],out[5]);
#else
    CHECK(r==0 && !calls,"without the switch the second form is family 2: %d",r);
#endif
}
static void each_word(void) {
    for(unsigned i=0;i<F2_WORDS;i++) {
        fresh();
        f2_put16(img,F2_HEAD+f2_words[i].offset,f2_words[i].value==0x0009u?0x0019u:0x0009u);
        const int r=answer(NULL),want=FORM2 && anchors_left(i)>=2u?-1:0;
        CHECK(r==want,"word %u (+%02x) changed: %d, not %d",i,f2_words[i].offset,r,want);
    }
    /* Two anchors broken: one left, family 2. */
    static const unsigned firsts[3]={0u,12u,34u};
    for(unsigned a=0;a<3u;a++) for(unsigned b=a+1u;b<3u;b++) {
        fresh();
        f2_put16(img,F2_HEAD+f2_words[firsts[a]].offset,0x0009u);
        f2_put16(img,F2_HEAD+f2_words[firsts[b]].offset,0x0009u);
        CHECK(answer(NULL)==0,"anchors %u and %u broken: not family 2",a,b);
    }
}
static void literal(unsigned i,uint32_t value,const char *what) {
    fresh();
    if(f2_loads[i].wide) f2_put16(img,slots[i],(uint16_t)value);
    else f2_put32(img,slots[i],value);
    const int r=answer(NULL);
    CHECK(r==(FORM2?-1:0),"%s (+%02x = %08x): %d",what,f2_loads[i].offset,value,r);
}
static void literals(void) {
    const uint32_t outside=F2_LOAD+F2_BYTES;
    literal(0,UINT32_C(0xff00001d),"the CCR address");
    literal(1,F2_LOCK+4u,"a lock cell other than the driver's");
    literal(2,UINT32_C(0x80000000),"A0000000");
    literal(3,0xff0eu,"FF0F");
    literal(4,0x0122u,"0121");
    literal(5,outside,"an end cell outside the image");
    literal(6,UINT32_C(0xa0000000),"80000000");
    literal(7,UINT32_C(0xc0000000),"E0000000");
    literal(8,UINT32_C(0x0c000000),"0D000000");
    literal(9,0xbfffu,"C000");
    literal(10,outside,"a heap target not code");
    literal(11,UINT32_C(0x00200000),"R5 not RAM");
    literal(12,UINT32_C(0x00200100),"R6 not RAM");
    for(unsigned i=13;i<F2_LOADS;i++) literal(i,outside,"a code target not code");
    /* The end cell's word not naming RAM. */
    fresh();f2_put32(img,F2_END_CELL-F2_LOAD,0u);
    CHECK(answer(NULL)==(FORM2?-1:0),"an end cell not naming RAM");
}
static void entry(uint16_t op,int want,const char *what) {
    fresh();f2_put16(img,0x3f0u,op);
    const int r=answer(NULL);
    CHECK(r==(FORM2?want:0),"%s (%04x at +3F0): %d",what,op,r);
}
static uint16_t branch(uint16_t kind,uint32_t target) {
    const int32_t d=((int32_t)target-(int32_t)(0x3f0u+4u))/2;
    return kind==0xa000u || kind==0xb000u ? (uint16_t)(kind|((uint32_t)d&0xfffu)) : (uint16_t)(kind|((uint32_t)d&0xffu));
}
static void entries(void) {
    static const uint16_t kinds[6]={0xa000u,0xb000u,0x8900u,0x8b00u,0x8d00u,0x8f00u};
    static const char *const names[6]={"BRA","BSR","BT","BF","BT/S","BF/S"};
    for(unsigned k=0;k<6u;k++) {
        entry(branch(kinds[k],F2_HEAD+2u),-1,names[k]);
        entry(branch(kinds[k],F2_HEAD+0x94u),-1,names[k]);
        entry(branch(kinds[k],F2_HEAD),1,names[k]);
        entry(branch(kinds[k],F2_HEAD+0x96u),1,names[k]);
    }
    /* MOVA: ((at+4)&~3)+4d; its targets are aligned, so head+0x98 for the end. */
    entry((uint16_t)(0xc700u|(F2_HEAD+4u-0x3f4u)/4u),-1,"MOVA");
    entry((uint16_t)(0xc700u|(F2_HEAD+0x94u-0x3f4u)/4u),-1,"MOVA");
    entry((uint16_t)(0xc700u|(F2_HEAD-0x3f4u)/4u),1,"MOVA");
    entry((uint16_t)(0xc700u|(F2_HEAD+0x98u-0x3f4u)/4u),1,"MOVA");
    static const uint32_t words[3]={F2_HEAD+2u,F2_HEAD,F2_HEAD+0x96u};
    static const int want[3]={-1,1,1};
    for(unsigned i=0;i<3u;i++) {
        fresh();f2_put32(img,0x3f0u,F2_LOAD+words[i]);
        const int r=answer(NULL);
        CHECK(r==(FORM2?want[i]:0),"an aligned RAM word naming +%x: %d",words[i]-F2_HEAD,r);
    }
}
static void heads(void) {
    fresh();
    f2_put_head(img,0xa00u,0xa0u,f2_words,F2_WORDS,f2_loads,F2_LOADS,NULL);
    CHECK(answer(NULL)==(FORM2?-1:0),"two complete heads");
    /* The first form alone, then one of each. */
    for(size_t i=0;i<F2_BYTES;i+=2u) f2_put16(img,i,0x0009u);
    f2_put32(img,F2_LOCK-F2_LOAD,F2_LOCK+4u);f2_put32(img,F2_END_CELL-F2_LOAD,F2_END_WORD);
    f2_first_form(img);
    size_t at;int r=answer(&at);
    CHECK(r==1 && at==F2_FIRST_HEAD,"the first form alone: %d at %zx",r,at);
    CHECK(kui_vmu_native_early_p2_calls_valid(img,F2_BYTES,&drv,F2_LOAD+F2_FIRST_HEAD+82u,F2_LOAD+F2_FIRST_HEAD+108u),
          "the first form's calls");
#if FORM2
    uint32_t out[6];
    CHECK(!call(out),"the first form has no closed form");
#endif
    f2_put_head(img,F2_HEAD,0xa0u,f2_words,F2_WORDS,f2_loads,F2_LOADS,NULL);
    r=answer(&at);
    CHECK(r==(FORM2?-1:1),"one head of each form: %d",r);
}
static void closed_form(void) {
#if FORM2
    uint32_t out[6];
    /* A pool under 64 bytes: W = 8CFFBFC0 gives 32. */
    fresh();f2_put32(img,F2_END_CELL-F2_LOAD,UINT32_C(0x8cffbfc0));
    CHECK(f2_pool_bytes(UINT32_C(0x8cffbfc0))==32u,"the small pool's size");
    CHECK(answer(NULL)==1 && !call(out),"a pool under 64 bytes");
    /* The slot named by a second, aligned word. */
    fresh();f2_put32(img,0x3f8u,F2_LOAD+slots[10]);
    CHECK(answer(NULL)==1 && !call(out),"a slot named by a word");
    /* The slot loaded by a second MOV.L, after the head. */
    fresh();f2_put16(img,0x498u,(uint16_t)(0xd100u|(slots[10]-0x49cu)/4u));
    CHECK(answer(NULL)==1 && !call(out),"a slot loaded twice");
    fresh();
    CHECK(call(out),"the closed form again");
#endif
}

/* The originals (read in place, never kept). */
static uint8_t *slurp(const char *name,size_t *n) {
    FILE *f=fopen(name,"rb");if(!f) return NULL;
    if(fseek(f,0,SEEK_END)) {fclose(f);return NULL;}
    long l=ftell(f);if(l<=0 || fseek(f,0,SEEK_SET)) {fclose(f);return NULL;}
    uint8_t *p=malloc((size_t)l);
    if(!p || fread(p,1,(size_t)l,f)!=(size_t)l) {free(p);fclose(f);return NULL;}
    fclose(f);*n=(size_t)l;return p;
}
static bool discover(const uint8_t *p,size_t n,struct kui_vmu_native_discovery *d) {
    struct kui_vmu_native_layout l;memset(d,0,sizeof(*d));memset(&l,0,sizeof(l));
    return kui_vmu_native_discover_layout(p,n,F2_LOAD,d,&l);
}
static unsigned originals;
static void vigilante(const char *env,uint32_t first,uint32_t bytes) {
    const char *path=getenv(env);if(!path || !*path) return;
    size_t length=0,n=0;uint8_t *p=slurp(path,&length);
    CHECK(p!=NULL,"%s unreadable",env);if(!p) return;
    if(!kui_vmu_native_program_extent(p,length,F2_LOAD,&n)) n=length;
    struct kui_vmu_native_discovery d;
    const bool found=discover(p,n,&d);
    CHECK(found && d.lock_cell==UINT32_C(0x8c0305f8),"%s: the driver",env);
    const bool calls=found && kui_vmu_native_early_p2_calls_valid(p,n,&d,UINT32_C(0x8c05baca),UINT32_C(0x8c05baf2));
#if FORM2
    CHECK(d.family==KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1 && calls,"%s: family %u, calls %d",env,d.family,calls);
    uint32_t out[6]={0};
    const bool closed=kui_vmu_native_early_p2_form2_call(p,n,&d,out);
    const uint32_t slot=out[0]-F2_LOAD;
    CHECK(closed && out[2]==UINT32_C(0x8c05bac8) && out[3]==UINT32_C(0x8c05baca) && out[4]==first && out[5]==bytes &&
          slot<=n-4u && f2_get32(p,slot)==out[1] && source_code(out[1],F2_LOAD,n),
          "%s: slot %08x target %08x load %08x call %08x pool %08x + %08x",env,out[0],out[1],out[2],out[3],out[4],out[5]);
    printf("%s: family 3; slot %08x, target %08x, load %08x, call %08x, pool %08x + %08x\n",
        env,out[0],out[1],out[2],out[3],out[4],out[5]);
#else
    (void)first;(void)bytes;
    CHECK(d.family==KUI_VMU_NATIVE_FAMILY_EARLY_V1 && !calls,"%s: family %u without the switch",env,d.family);
    printf("%s: family 2\n",env);
#endif
    ++originals;free(p);
}
static void second_battle(void) {
    const char *path=getenv("KUI_TEST_V8_J");if(!path || !*path) return;
    size_t length=0,n=0;uint8_t *p=slurp(path,&length);
    CHECK(p!=NULL,"KUI_TEST_V8_J unreadable");if(!p) return;
    if(!kui_vmu_native_program_extent(p,length,F2_LOAD,&n)) n=length;
    struct kui_vmu_native_discovery d;
    /* The entry is the halfword at 8C05B564 (the low half of 8C05B11C,
     * decoding as BSR to head+0x80). With it replaced, the head is found. */
    const size_t at=UINT32_C(0x8c05b564)-F2_LOAD;
    CHECK(at<n-2u && f2_get32(p,at)==UINT32_C(0x8c05b11c),"KUI_TEST_V8_J: the word at 8C05B564");
    bool found=discover(p,n,&d);
#if FORM2
    CHECK(!found && kui_vmu_native_discover(p,n,F2_LOAD,&d)==KUI_VMU_NATIVE_INCOMPLETE,"KUI_TEST_V8_J: refused");
#else
    CHECK(found && d.family==KUI_VMU_NATIVE_FAMILY_EARLY_V1,"KUI_TEST_V8_J: family 2 without the switch");
#endif
    f2_put16(p,at,0x0009u);
    found=discover(p,n,&d);
    CHECK(found && d.family==(FORM2?KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1:KUI_VMU_NATIVE_FAMILY_EARLY_V1),
          "KUI_TEST_V8_J with 8C05B564 a NOP: family %u",d.family);
    printf("KUI_TEST_V8_J: %s at 8C05B564\n",FORM2?"refused":"family 2, not refused");
    ++originals;free(p);
}
static void mdk2(const char *env,uint32_t lock,uint32_t maple) {
    const char *path=getenv(env);if(!path || !*path) return;
    size_t length=0,n=0;uint8_t *p=slurp(path,&length);
    CHECK(p!=NULL,"%s unreadable",env);if(!p) return;
    if(!kui_vmu_native_program_extent(p,length,F2_LOAD,&n)) n=length;
    struct kui_vmu_native_discovery d;
    const bool found=discover(p,n,&d);
    /* The deferred first form: the heap call 44 bytes before the Maple call. */
    CHECK(found && d.family==KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1 && d.lock_cell==lock &&
          kui_vmu_native_early_p2_calls_valid(p,n,&d,maple-44u,maple),"%s: today's driver and calls",env);
#if FORM2
    uint32_t out[6];
    CHECK(!kui_vmu_native_early_p2_form2_call(p,n,&d,out),"%s: no second form",env);
#endif
    printf("%s: family 3, the first form (Maple call %08x)\n",env,maple);
    ++originals;free(p);
}

int main(void) {
    exact();each_word();literals();entries();heads();closed_form();
    vigilante("KUI_TEST_V8_PAL",UINT32_C(0x8c34e1c0),UINT32_C(0x00cade40));
    vigilante("KUI_TEST_V8_US",UINT32_C(0x8c34dea0),UINT32_C(0x00cae160));
    second_battle();
    mdk2("KUI_TEST_MDK2_PAL",UINT32_C(0x8c0a8444),UINT32_C(0x8c0694ce));
    mdk2("KUI_TEST_MDK2_US",UINT32_C(0x8c0a8144),UINT32_C(0x8c069246));
    if(failures) {fprintf(stderr,"second start-up form: %d failures\n",failures);return 1;}
    printf("second start-up form (%s): the authored cases passed; %u originals\n",FORM2?"switch on":"switch off",originals);
    return 0;
}
