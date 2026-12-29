/* SPDX-License-Identifier: GPL-3.0-only */
/* Round B1's arena route (docs/cdda-b1-build-spec.md 5, check 5) on the
 * owner's own programs, read in place; the form of
 * test_vmu_native_arena_route.c. tests/test_native_b1_arena_route.py compiles
 * it twice from the production sources, with K-UI's switches and with the
 * stage's, and runs
 *   build  PATH RECORD   K-UI: the record the builder makes with K-UI's rule
 *                        bits and round B1's flag, encoded
 *   replay PATH RECORD   either: replay, the arena's plan again, the lease,
 *                        the spans the worker protects and its lifetime plan
 * Prints addresses, families and answers only, never program bytes. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/hash.h"
#ifdef B1_BUILD
#include "kui/sha256_prefix.h"
#endif
#include "kui/vmu_native_lifetime.h"
#include "kui/vmu_native_program.h"
#include "kui/vmu_native_resolution_cache.h"
#include "kui/vmu_native_stage_placement.h"

#define BASE UINT32_C(0x8c010000)
#define STAGE UINT32_C(0x8ce00000)
#define STAGE_END UINT32_C(0x8cf00000)
#define LEASE UINT32_C(0x47000)
static unsigned checks;
#define CHECK(x) do {++checks;if(!(x)) {fprintf(stderr,"B1 arena route failed at line %u: %s\n",__LINE__,#x);exit(1);}} while(0)
static uint8_t image[16u<<20],wire[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES];
static size_t load_file(const char *path,uint8_t *to,size_t room) {
    FILE *f=fopen(path,"rb");CHECK(f);size_t n=fread(to,1,room,f);CHECK(n && n<=room && fgetc(f)==EOF);fclose(f);return n;
}
static bool overlap(uint32_t a,uint32_t an,uint32_t b,uint32_t bn) {
    a&=UINT32_C(0x1fffffff);b&=UINT32_C(0x1fffffff);return a<b+bn && b<a+an;
}
static bool header_reader(void *context,uint32_t address,uint32_t *value) {
    (void)context;*value=UINT32_C(0x4b554900)|(address&31u);return true;
}
#ifdef B1_BUILD
static void build(const char *path,const char *record) {
    size_t source=load_file(path,image,sizeof(image)),n=0u;
    CHECK(kui_vmu_native_program_extent(image,source,BASE,&n) && n==source);
    /* The words K-UI passes for a reader that publishes FFA407FF. */
    const uint32_t rules=UINT32_C(0x7ff)|KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF|
        KUI_VMU_NATIVE_RESOLUTION_START_ROWS|KUI_VMU_NATIVE_RESOLUTION_LAYOUT_UNALIGNED|
        KUI_VMU_NATIVE_RESOLUTION_EARLY_SDK|KUI_VMU_NATIVE_RESOLUTION_PD107;
    struct kui_sha256_prefix marks={0};uint8_t whole[32];
    kui_sha256_prefix_hash(&marks,image,n,whole);
    struct kui_vmu_native_resolution r,without;bool proof=true;uint32_t rule=99u;
    /* Without the flag the program keeps its own pool: never an arena. */
    if(kui_vmu_native_resolution_cache_build_heap(image,n,BASE,wire,sizeof(wire),&without,&marks,rules,&proof,&rule,true))
        CHECK(without.heap.family!=KUI_VMU_NATIVE_HEAP_ARENA);
    CHECK(kui_vmu_native_resolution_cache_build_heap(image,n,BASE,wire,sizeof(wire),&r,&marks,
        rules|KUI_VMU_NATIVE_RESOLUTION_B1_ARENA,&proof,&rule,true));
    CHECK(!proof && r.heap.family==KUI_VMU_NATIVE_HEAP_ARENA && r.call.entry_bytes==LEASE);
    printf("  built: layout rule %u, exits family %u count %u, kind %u\n",(unsigned)rule,(unsigned)r.exits.family,
        (unsigned)r.exits.count,(unsigned)wire[20]);
    kui_sha256_prefix_free(&marks);
    /* One changed byte of the program: never an arena. */
    static uint8_t scratch[sizeof(wire)];struct kui_sha256_prefix changed={0};
    image[n-1u]^=1u;kui_sha256_prefix_hash(&changed,image,n,whole);
    if(kui_vmu_native_resolution_cache_build_heap(image,n,BASE,scratch,sizeof(scratch),&without,&changed,
        rules|KUI_VMU_NATIVE_RESOLUTION_B1_ARENA,&proof,&rule,true)) CHECK(without.heap.family!=KUI_VMU_NATIVE_HEAP_ARENA);
    image[n-1u]^=1u;kui_sha256_prefix_free(&changed);
    FILE *f=fopen(record,"wb");CHECK(f && fwrite(wire,1,sizeof(wire),f)==sizeof(wire));fclose(f);
}
#endif
static void replay(const char *path,const char *record) {
    const size_t n=load_file(path,image,sizeof(image));
    CHECK(load_file(record,wire,sizeof(wire))==sizeof(wire));
    uint8_t digest[32];struct kui_vmu_native_resolution r;
    CHECK(kui_vmu_native_resolution_cache_record_digest(wire,sizeof(wire),digest));
    CHECK(kui_vmu_native_resolution_cache_replay(image,n,BASE,wire,sizeof(wire),digest,&r));
    /* native_arena_plan_bind(true): exactly the plan reviewed for the image. */
    struct kui_vmu_native_heap owner;struct kui_vmu_native_heap_call call;struct kui_vmu_native_heap_fixed_hook hook;
    CHECK(kui_vmu_native_heap_b1_arena_plan(image,n,r.driver.image_sha256,BASE,&owner,&call,&hook));
    CHECK(!memcmp(&owner,&r.heap,sizeof(owner)) && !memcmp(&call,&r.call,sizeof(call)));
    CHECK(!kui_vmu_native_heap_arena_plan(image,n,r.driver.image_sha256,BASE,&owner,&call,&hook));
    CHECK(kui_vmu_native_stage_arena_safe((uint32_t)n,STAGE,STAGE_END,call.entry_begin,call.entry_bytes));
    struct kui_vmu_native_heap_lease lease;
    CHECK(kui_vmu_native_heap_arena_lease(&r.heap,call.entry_begin,call.entry_bytes,LEASE,&lease) &&
        lease.lease_bytes==LEASE);
    CHECK(kui_vmu_native_heap_lease_valid(&lease,NULL,NULL,1u));
    CHECK(call.load>=BASE && call.load+6u<=BASE+n && call.call==call.load+2u && hook.slot==r.heap.initializer_slot);
    for(unsigned i=0;i<r.exits.count;i++) CHECK(!overlap(r.exits.entries[i],12u,r.driver.submit,12u));
    /* protect_sdk() in the worker, and its lifetime plan. */
    struct kui_vmu_native_lifetime_range ranges[KUI_VMU_NATIVE_LIFETIME_RANGES];size_t count=0u;
    const struct kui_vmu_native_discovery *d=&r.driver;const struct kui_vmu_native_layout *l=&r.layout;
#define PROTECT(address,size) do {CHECK(count<KUI_VMU_NATIVE_LIFETIME_RANGES); \
    ranges[count++]=(struct kui_vmu_native_lifetime_range){(address),(size)}; \
    CHECK(!overlap((address),(size),lease.payload,lease.lease_bytes));} while(0)
    CHECK(l->inputs && l->inputs<=KUI_VMU_NATIVE_LAYOUT_INPUTS);
    PROTECT(d->load_address,d->image_bytes);PROTECT(l->tx_base,2u*KUI_NATIVE_TX_STRIDE(l->inputs));
    PROTECT(d->manager_initial,0x1100u);PROTECT(d->manager_cell,4u);PROTECT(d->lock_cell,5u);
    PROTECT(d->completion_slot,4u);PROTECT(l->rx_base,4u);PROTECT(l->input_array,l->inputs*4u);
    PROTECT(l->index_array,l->inputs*4u);
    if(kui_vmu_native_has_gun(d->family))PROTECT(l->gun_flag,4u);
    PROTECT(l->timer1_callback,4u);PROTECT(l->timer2_callback,4u);
    for(unsigned i=0;i<KUI_VMU_NATIVE_RX_SLOTS;i++) if(l->rx_slots[i])PROTECT(l->rx_slots[i],1024u);
#undef PROTECT
    struct kui_vmu_native_lifetime_plan plan;
    CHECK(kui_vmu_native_lifetime_prepare(&plan,&lease,header_reader,NULL,1u,ranges,count));
    ranges[1].begin=lease.payload+0x100u;
    CHECK(!kui_vmu_native_lifetime_prepare(&plan,&lease,header_reader,NULL,1u,ranges,count));
    /* One changed bit of the program or of the record: no replay. */
    image[call.load-BASE]^=1u;
    CHECK(!kui_vmu_native_resolution_cache_replay(image,n,BASE,wire,sizeof(wire),digest,&r));
    image[call.load-BASE]^=1u;wire[100]^=1u;
    CHECK(!kui_vmu_native_resolution_cache_replay(image,n,BASE,wire,sizeof(wire),digest,&r));
    printf("  replayed: arena %08X-%08X, call %08X, %zu protected spans outside it, lease %X\n",(unsigned)call.entry_begin,
        (unsigned)(call.entry_begin+call.entry_bytes),(unsigned)call.call,count,(unsigned)lease.lease_bytes);
}
int main(int argc,char **argv) {
    if(argc!=4)return 2;
#ifdef B1_BUILD
    if(!strcmp(argv[1],"build"))build(argv[2],argv[3]);else
#endif
    if(!strcmp(argv[1],"replay"))replay(argv[2],argv[3]);else return 2;
    printf("  %u checks\n",checks);return 0;
}
