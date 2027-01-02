/* SPDX-License-Identifier: GPL-3.0-only */
/* Round B1's arena table (docs/cdda-b1-build-spec.md 2 and 4, commit 1):
 * against synthetic images, with arbitrary test identities; then, by path,
 * against the reviewed programs, each of which every other row refuses:
 * round B1's six, with KUI_NATIVE_ROGUE_SPEAR=1 Rogue Spear's, and with
 * KUI_NATIVE_VRALLY=1 the two V-Rally programs', with KUI_NATIVE_B2_ARENA=1
 * the four of docs/cdda-b2-build.md, with KUI_NATIVE_MK_GOLD=1 the two of
 * docs/cdda-mk-gold-study.md, with KUI_NATIVE_GGX_ARENA=1 Guilty Gear X's
 * (docs/cdda-unknown-sound-driver-study.md), with KUI_NATIVE_QUAKE3=1 Quake
 * III's (docs/pack-quake3-cdda-spec.md), with KUI_NATIVE_HOOPZ=1 and
 * KUI_NATIVE_SOCCER=1 the five of docs/stragglers-for-3.0-study.md.
 * Neither table answers for the other's programs. No retail bytes are stored
 * here. usage: test [LIST [REFUSED...]], LIST holding ID<TAB>PATH lines; a
 * program that LIST leaves out is not checked, and the last line says so. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "kui/hash.h"
#define BASE UINT32_C(0x8c010000)
#define IMAGE 0x4000u
#define LOAD (BASE+0x200u)
#define SLOT (BASE+0x400u)
#define TARGET (BASE+0x1000u)
#define ARENA UINT32_C(0x8cd59000)
#define BYTES UINT32_C(0x47000)
#define PLAN(tag,begin,bytes) {IMAGE,{tag,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32}, \
    LOAD,LOAD+2u,SLOT,TARGET,begin,bytes}
/* The good plan, then arenas that overlap the image, are misaligned, too
 * small, or leave main RAM. The old table gets a plan of its own. */
#define KUI_VMU_NATIVE_HEAP_TEST_B1_ARENA_PLAN \
    PLAN(0x51,ARENA,BYTES),PLAN(0x52,BASE+0x2000u,BYTES),PLAN(0x53,ARENA+0x10u,BYTES), \
    PLAN(0x54,ARENA,BYTES+0x10u),PLAN(0x55,ARENA,UINT32_C(0x60)),PLAN(0x56,UINT32_C(0x8cfe0000),BYTES)
#define KUI_VMU_NATIVE_HEAP_TEST_ARENA_PLAN PLAN(0x61,ARENA,BYTES)
#include "../src/core/vmu_native_heap.c"

/* The specs' tables, written again here, in the table's order: size, load,
 * literal, target, arena, and whether the program holds an SDK allocator. */
static const struct {const char *id;uint32_t bytes,load,slot,target,begin;bool pool;} rows[]={
    {"1147",1071264u,0x8c0102e0u,0x8c010384u,0x8c09ec70u,0x8cd59000u,true},
    {"1322",1066976u,0x8c0102e0u,0x8c010384u,0x8c09f190u,0x8cd59000u,true},
    {"1324",1066880u,0x8c0102e0u,0x8c010384u,0x8c09f130u,0x8cd59000u,true},
    {"1358",1100316u,0x8c0bd39cu,0x8c0bd448u,0x8c10320cu,0x8cdb9000u,true},
    {"1359",1096412u,0x8c0bc914u,0x8c0bc984u,0x8c0f852cu,0x8cdb9000u,true},
    {"449",1653248u,0x8c010dc0u,0x8c010e88u,0x8c15d2c8u,0x8c2f9000u,true},
#if defined(KUI_NATIVE_ROGUE_SPEAR) && KUI_NATIVE_ROGUE_SPEAR
    /* docs/cdda-rogue-spear-study.md 6.2: RELEASE.BIN, a heap of its own. */
    {"1326",3215524u,0x8c212a98u,0x8c212bacu,0x8c2f90a4u,0x8c3d9500u,false},
#endif
#if defined(KUI_NATIVE_VRALLY) && KUI_NATIVE_VRALLY
    /* docs/cdda-v-rally-study.md 7.2. */
    {"1314",2401060u,0x8c0b32a2u,0x8c0b3388u,0x8c20c484u,0x8c35fa80u,true},
    {"1393",2399460u,0x8c0b2c72u,0x8c0b2d58u,0x8c20be44u,0x8c35f360u,true},
#endif
#if defined(KUI_NATIVE_QUAKE3) && KUI_NATIVE_QUAKE3
    /* docs/pack-quake3-cdda-spec.md 5.2: QUAKE3/Q3_USA.BIN. */
    {"q3u",1316164u,0x8c055058u,0x8c055174u,0x8c11c208u,0x8c54b460u,true},
#endif
#if defined(KUI_NATIVE_B2_ARENA) && KUI_NATIVE_B2_ARENA
    /* docs/cdda-b2-build.md. */
    {"989",1819524u,0x8c016c78u,0x8c016d58u,0x8c141424u,0x8cf99000u,true},
    {"1205",1182628u,0x8c0b5296u,0x8c0b52e0u,0x8c014a00u,0x8cf99000u,true},
    {"239",2346028u,0x8c21e0ccu,0x8c21e144u,0x8c06b628u,0x8cf77000u,true},
    {"183",1633612u,0x8c1701acu,0x8c170224u,0x8c04c1e8u,0x8c1d9000u,true},
#endif
#if defined(KUI_NATIVE_MK_GOLD) && KUI_NATIVE_MK_GOLD
    /* docs/cdda-mk-gold-study.md. */
    {"758",6326337u,0x8c05d700u,0x8c05d7b4u,0x8c046114u,0x8cdb9000u,true},
    {"759",6290273u,0x8c05cfe0u,0x8c05d094u,0x8c045b94u,0x8cdb9000u,true},
#endif
#if defined(KUI_NATIVE_MK_EUROPE) && KUI_NATIVE_MK_EUROPE
    {"757",6327873u,0x8c05d700u,0x8c05d7b4u,0x8c046114u,0x8cdb9000u,true},
#endif
#if defined(KUI_NATIVE_HOOPZ) && KUI_NATIVE_HOOPZ
    /* docs/stragglers-for-3.0-study.md, 5: NBA Hoopz has a memory manager of its own. */
    {"026",11634177u,0x8c058488u,0x8c05853cu,0x8c0348a4u,0x8cb48600u,false},
    {"025",11683073u,0x8c058488u,0x8c05853cu,0x8c0348a4u,0x8cb54500u,false},
#endif
#if defined(KUI_NATIVE_SOCCER) && KUI_NATIVE_SOCCER
    {"049",1089680u,0x8c081e50u,0x8c081f94u,0x8c0f64c8u,0x8c197600u,true},
    {"050",1089744u,0x8c081e50u,0x8c081f94u,0x8c0f6508u,0x8c197640u,true},
    {"051",1386340u,0x8c08a49au,0x8c08a5dcu,0x8c10edd8u,0x8c1fd840u,true},
#endif
#if defined(KUI_NATIVE_RALLY_EUROPE) && KUI_NATIVE_RALLY_EUROPE
    /* docs/cdda-south-park-lock.md. */
    {"1204",1184772u,0x8c0b5a16u,0x8c0b5a60u,0x8c014a00u,0x8cf99000u,true},
#endif
#if defined(KUI_NATIVE_FISHEYES) && KUI_NATIVE_FISHEYES
    /* docs/cdda-fisheyes-wild-build.md. */
    {"454",1816900u,0x8c017084u,0x8c017164u,0x8c1409e4u,0x8cf99000u,true},
#endif
#if defined(KUI_NATIVE_DEEP_FIGHTER) && KUI_NATIVE_DEEP_FIGHTER
    /* docs/cdda-deep-fighter-build.md: Europe, US, Germany, France. */
    {"dfe",1855868u,0x8c13ff1cu,0x8c13ffc8u,0x8c186c8cu,0x8cf99000u,true},
    {"dfu",1856380u,0x8c13fa9cu,0x8c13fb48u,0x8c186e8cu,0x8cf99000u,true},
    {"dfg",1855868u,0x8c13ff1cu,0x8c13ffc8u,0x8c186c8cu,0x8cf99000u,true},
    {"dff",1856700u,0x8c14025cu,0x8c140308u,0x8c186fccu,0x8cf99000u,true},
#endif
#if defined(KUI_NATIVE_GGX_ARENA) && KUI_NATIVE_GGX_ARENA
    /* docs/cdda-unknown-sound-driver-study.md 4.1. */
    {"524",1480640u,0x8c01014au,0x8c0101acu,0x8c0c65b0u,0x8cf72000u,true},
#endif
#if defined(KUI_NATIVE_GGS_ARENA) && KUI_NATIVE_GGS_ARENA
    /* Section 6 of the same file. */
    {"525",1419392u,0x8c01014au,0x8c0101acu,0x8c0b1850u,0x8cf78000u,true},
#endif
};
#define ROWS ((unsigned)(sizeof(rows)/sizeof(rows[0])))
#define TEST_PLANS 6u

static unsigned checks,accepted;
#define CHECK(x) do {++checks;assert(x);} while(0)
static uint8_t image[IMAGE];
static void put16(size_t at,uint16_t v) {image[at]=(uint8_t)v;image[at+1u]=(uint8_t)(v>>8);}
static void put32(size_t at,uint32_t v) {put16(at,(uint16_t)v);put16(at+2u,(uint16_t)(v>>16));}
static void digest(uint8_t tag,uint8_t out[32]) {
    for(unsigned i=0;i<32u;i++) out[i]=(uint8_t)(i+1u);
    out[0]=tag;
}
static void fixture(void) {
    memset(image,0,sizeof(image));
    /* MOV.L @(127,PC),R2 reads SLOT; JSR @R2; NOP. */
    put16(LOAD-BASE,0xd27fu);put16(LOAD-BASE+2u,0x420bu);put16(LOAD-BASE+4u,0x0009u);
    put32(SLOT-BASE,TARGET);
}
static struct kui_vmu_native_heap owner;
static struct kui_vmu_native_heap_call call;
static struct kui_vmu_native_heap_fixed_hook hook;
static bool plan(uint8_t tag) {
    uint8_t sha[32];digest(tag,sha);
    return kui_vmu_native_heap_b1_arena_plan(image,IMAGE,sha,BASE,&owner,&call,&hook);
}
static void synthetic(void) {
    fixture();CHECK(plan(0x51));
    CHECK(owner.version==KUI_VMU_NATIVE_HEAP_VERSION && owner.bytes==sizeof(owner) &&
        owner.family==KUI_VMU_NATIVE_HEAP_ARENA && !owner.layout && owner.image_bytes==IMAGE &&
        owner.load==BASE && owner.initializer_slot==SLOT && !owner.initializer && !owner.initializer_target &&
        !owner.allocate && !owner.release && !owner.sentinel && !owner.dispatch_table);
    CHECK(call.load==LOAD && call.call==LOAD+2u && call.return_pr==LOAD+6u &&
        call.entry_begin==ARENA && call.entry_bytes==BYTES);
    CHECK(hook.slot==SLOT && hook.target==TARGET);
    /* Each table answers for its own identities alone. */
    uint8_t sha[32];digest(0x51,sha);
    CHECK(!kui_vmu_native_heap_arena_plan(image,IMAGE,sha,BASE,&owner,&call,&hook));
    CHECK(!plan(0x61));digest(0x61,sha);
    CHECK(kui_vmu_native_heap_arena_plan(image,IMAGE,sha,BASE,&owner,&call,&hook));
    CHECK(!plan(0x50) && !plan(0x57));
    /* The House of the Dead 2's identity is in the old table alone, and none
     * of the reviewed programs is in it. The table holds them and no more. */
    CHECK(sizeof(b1_arena_plans)/sizeof(b1_arena_plans[0])==ROWS+TEST_PLANS);
    CHECK(!plan_for(b1_arena_plans,sizeof(b1_arena_plans)/sizeof(b1_arena_plans[0]),
        arena_plans[0].image_bytes,arena_plans[0].sha256));
    for(unsigned i=0;i<ROWS;i++)
        CHECK(!plan_for(arena_plans,sizeof(arena_plans)/sizeof(arena_plans[0]),
            b1_arena_plans[i].image_bytes,b1_arena_plans[i].sha256));
    digest(0x51,sha);sha[31]^=1u;
    CHECK(!kui_vmu_native_heap_b1_arena_plan(image,IMAGE,sha,BASE,&owner,&call,&hook));
    digest(0x51,sha);
    CHECK(!kui_vmu_native_heap_b1_arena_plan(image,IMAGE-2u,sha,BASE,&owner,&call,&hook));
    CHECK(!kui_vmu_native_heap_b1_arena_plan(image,IMAGE,sha,BASE+2u,&owner,&call,&hook));
    CHECK(!kui_vmu_native_heap_b1_arena_plan(image,IMAGE,sha,BASE+0x100u,&owner,&call,&hook));
    for(uint8_t tag=0x52;tag<=0x56;tag++) CHECK(!plan(tag));
    /* The literal still names the target; one consumer; no immutable word
     * holds the slot's address. */
    put32(SLOT-BASE,TARGET+2u);CHECK(!plan(0x51));fixture();
    put16(0x100u,0xd3bfu);CHECK(!plan(0x51));fixture();
    put32(0x800u,SLOT);CHECK(!plan(0x51));fixture();
    put32(0x800u,(SLOT&UINT32_C(0x1fffffff))|UINT32_C(0xa0000000));CHECK(!plan(0x51));fixture();
    for(unsigned position=0;position<3u;position++) {
        size_t at=LOAD-BASE+2u*position;uint16_t original=(uint16_t)(image[at]|image[at+1u]<<8);
        for(unsigned value=0;value<=UINT16_MAX;value++) {
            put16(at,(uint16_t)value);
            if(plan(0x51)) {++accepted;CHECK(value==original);}
        }
        put16(at,original);
    }
    CHECK(accepted==3u);
    CHECK(!kui_vmu_native_heap_b1_arena_plan(image,IMAGE,sha,BASE,(void *)image,&call,&hook));
    CHECK(!kui_vmu_native_heap_b1_arena_plan(image,IMAGE,sha,BASE,&owner,(void *)(image+64u),&hook));
    CHECK(!kui_vmu_native_heap_b1_arena_plan(image,IMAGE,sha,BASE,&owner,&call,(void *)&call));
    CHECK(!kui_vmu_native_heap_b1_arena_plan(image,IMAGE,sha,BASE,&owner,(void *)&owner,&hook));
    CHECK(!kui_vmu_native_heap_b1_arena_plan(NULL,IMAGE,sha,BASE,&owner,&call,&hook));
    CHECK(!kui_vmu_native_heap_b1_arena_plan(image,IMAGE,NULL,BASE,&owner,&call,&hook));
    CHECK(!kui_vmu_native_heap_b1_arena_plan(image,IMAGE,sha,BASE,NULL,&call,&hook));
    CHECK(!kui_vmu_native_heap_b1_arena_plan(image,IMAGE,sha,BASE,&owner,NULL,&hook));
    CHECK(!kui_vmu_native_heap_b1_arena_plan(image,IMAGE,sha,BASE,&owner,&call,NULL));
}
static uint8_t *load_file(const char *path,size_t *bytes) {
    FILE *f=fopen(path,"rb");CHECK(f);CHECK(!fseek(f,0,SEEK_END));long n=ftell(f);CHECK(n>0);rewind(f);
    uint8_t *data=malloc((size_t)n);CHECK(data);CHECK(fread(data,1,(size_t)n,f)==(size_t)n);fclose(f);
    *bytes=(size_t)n;return data;
}
static void sha_of(const uint8_t *data,size_t n,uint8_t sha[32]) {
    struct kui_sha256 s;kui_sha256_init(&s);kui_sha256_update(&s,data,n);kui_sha256_digest(&s,sha);
}
static unsigned real(const char *list) {
    FILE *f=fopen(list,"r");CHECK(f);char line[4096];unsigned seen=0u;
    while(fgets(line,sizeof(line),f)) {
        char *tab=strchr(line,'\t');CHECK(tab);*tab=0;tab[1u+strcspn(tab+1u,"\n")]=0;
        line[strcspn(line,"-")]=0;
        unsigned row=0u;while(row<ROWS && strcmp(rows[row].id,line)) ++row;
        CHECK(row<ROWS && !(seen&(1u<<row)));seen|=1u<<row;
        size_t n;uint8_t *data=load_file(tab+1u,&n),sha[32];sha_of(data,n,sha);
        CHECK(n==rows[row].bytes);
        CHECK(kui_vmu_native_heap_b1_arena_plan(data,n,sha,BASE,&owner,&call,&hook));
        CHECK(owner.family==KUI_VMU_NATIVE_HEAP_ARENA && owner.image_bytes==n && owner.load==BASE &&
            owner.initializer_slot==rows[row].slot);
        CHECK(call.load==rows[row].load && call.call==rows[row].load+2u && call.return_pr==rows[row].load+6u &&
            call.entry_begin==rows[row].begin && call.entry_bytes==BYTES);
        CHECK(hook.slot==rows[row].slot && hook.target==rows[row].target);
        struct kui_vmu_native_heap_lease lease;
        CHECK(kui_vmu_native_heap_arena_lease(&owner,call.entry_begin,call.entry_bytes,BYTES,&lease));
        CHECK(kui_vmu_native_heap_lease_valid(&lease,NULL,NULL,1u));
        /* It has an SDK allocator or none as listed, and the old table has
         * no row. */
        struct kui_vmu_native_heap heap;struct kui_vmu_native_heap_call c;struct kui_vmu_native_heap_fixed_hook h;
        CHECK(kui_vmu_native_heap_discover(data,n,BASE,&heap)==
            (rows[row].pool?KUI_VMU_NATIVE_HEAP_FOUND:KUI_VMU_NATIVE_HEAP_NONE));
        CHECK(!kui_vmu_native_heap_arena_plan(data,n,sha,BASE,&owner,&c,&h));
        /* Each row refuses this program unless it is its own: the row's
         * identity forced onto it, only its own borrowed call is there. */
        for(unsigned other=0;other<ROWS;other++) {
            const struct fixed_plan *p=&b1_arena_plans[other];
            CHECK((plan_for(p,1u,n,sha)!=NULL)==(other==row));
            struct fixed_plan forced=*p;forced.image_bytes=(uint32_t)n;memcpy(forced.sha256,sha,32u);
            /* Two versions of Deep Fighter have the same call at the same place. */
            const bool same=p->load==rows[row].load && p->slot==rows[row].slot && p->target==rows[row].target;
            CHECK(borrowed_call(data,n,BASE,&forced)==same);
        }
        /* A changed byte of the borrowed call or its literal is refused,
         * with the digest of the changed program and with its own. */
        const uint32_t load=rows[row].load-BASE,slot=rows[row].slot-BASE;
        const size_t sites[]={load,load+1u,load+2u,load+3u,load+4u,load+5u,slot,slot+2u};
        for(unsigned i=0;i<sizeof(sites)/sizeof(sites[0]);i++) {
            uint8_t changed[32];data[sites[i]]^=1u;sha_of(data,n,changed);
            CHECK(!kui_vmu_native_heap_b1_arena_plan(data,n,changed,BASE,&owner,&call,&hook));
            CHECK(!kui_vmu_native_heap_b1_arena_plan(data,n,sha,BASE,&owner,&call,&hook));
            data[sites[i]]^=1u;
        }
        free(data);
    }
    fclose(f);CHECK(seen);
    unsigned given=0u;for(unsigned row=0;row<ROWS;row++) given+=seen>>row&1u;
    return given;
}
int main(int argc,char **argv) {
    synthetic();
    unsigned programs=argc>1?real(argv[1]):0u,refused=0u;
    for(int arg=2;arg<argc;arg++) {
        size_t n;uint8_t *data=load_file(argv[arg],&n),sha[32];sha_of(data,n,sha);
        CHECK(!kui_vmu_native_heap_b1_arena_plan(data,n,sha,BASE,&owner,&call,&hook));free(data);++refused;
    }
    printf("B1 arena table: %u checks; %u of the %u programs given, %u other programs refused\n",
        checks,programs,ROWS,refused);
    return 0;
}
