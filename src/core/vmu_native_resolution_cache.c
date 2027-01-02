/* SPDX-License-Identifier: GPL-3.0-only */
#if defined(KUI_NATIVE_V8J) && KUI_NATIVE_V8J
#include "kui/native_v8j.h"
#endif
#if defined(KUI_NATIVE_AIRFORCE) && KUI_NATIVE_AIRFORCE
#include "kui/native_airforce.h"
#endif
#include "kui/vmu_native_resolution_cache.h"
#if defined(KUI_NATIVE_RALLY_LOCK) && KUI_NATIVE_RALLY_LOCK && \
    !(defined(KUI_NATIVE_EARLY_P2_FORM3) && KUI_NATIVE_EARLY_P2_FORM3)
#error "KUI_NATIVE_RALLY_LOCK needs KUI_NATIVE_EARLY_P2_FORM3"
#endif
#if defined(KUI_NATIVE_VPOINT) && KUI_NATIVE_VPOINT
#include "kui/native_vpoint.h"
#endif
#include "kui/native_lake13.h"
#include "kui/native_ggx6.h"
#include "kui/hash.h"
#ifndef KUI_NATIVE_TWIN_START
#define KUI_NATIVE_TWIN_START 0
#endif
#if KUI_NATIVE_TWIN_START && !KUI_NATIVE_EARLY_SDK_DISCOVERY
#error "twin start-up rows are pd 1.09 records: K-UI's record builder only"
#endif
#if !KUI_ON_CONSOLE || KUI_GUI_DIGEST_REUSE
#include "kui/sha256_prefix.h"
/* Detached builds keep the original discover signature and call graph. */
#define GUI_DIGEST_ARG(value) ,value
#else
#define GUI_DIGEST_ARG(value)
#endif
#if KUI_NATIVE_EXIT_RULES
#if KUI_ON_CONSOLE && !KUI_GUI_DIGEST_REUSE
#error "The exit rules are for K-UI's record builder and host tests"
#endif
/* K-UI's builds and host tests carry the exit rule bits of the second pass
 * the same way; every other build keeps the original signatures. */
#define EXIT_RULES_ARG(value) ,value
#else
#define EXIT_RULES_ARG(value)
#endif
#if KUI_NATIVE_LAYOUT_RULES
#if !KUI_NATIVE_EXIT_RULES
#error "The layout rules run beside the exit rules in K-UI's record builder"
#endif
#define LAYOUT_RULE_ARG(value) ,value
#else
#define LAYOUT_RULE_ARG(value)
#endif
#if KUI_NATIVE_EXIT_RULES && KUI_NATIVE_HEAP_V201
/* syMalloc2.01 (docs/cdda-e1-allocator-spec.md 3.4): K-UI's builder asks
 * for the 2.01 scan by its own argument, never by a bit of the rules. */
#define HEAP_V201_ARG(value) ,value
#define RELEASE_SAVE save
#if KUI_NATIVE_LAYOUT_RULES
#define BUILD_HEAP_V201 heap_v201
#else
#define BUILD_HEAP_V201 false
#endif
#else
#define HEAP_V201_ARG(value)
#define RELEASE_SAVE 0x6703u
#endif
#include <string.h>
#ifndef KUI_NATIVE_EARLY_SDK_DISCOVERY
#define KUI_NATIVE_EARLY_SDK_DISCOVERY 0
#endif
#if KUI_NATIVE_EARLY_SDK_DISCOVERY && !KUI_NATIVE_LAYOUT_RULES
#error "The pd 1.09 discovery runs beside the layout rules in K-UI's record builder"
#endif
#ifndef KUI_NATIVE_PD107_DISCOVERY
#define KUI_NATIVE_PD107_DISCOVERY 0
#endif
#if KUI_NATIVE_PD107_DISCOVERY && (!KUI_NATIVE_EARLY_SDK_DISCOVERY || !KUI_NATIVE_HEAP_V201)
#error "The pd 1.07 discovery runs beside the pd 1.09 discovery and syMalloc2.01 in K-UI's record builder"
#endif
#ifndef KUI_NATIVE_PD202_DISCOVERY
#define KUI_NATIVE_PD202_DISCOVERY 0
#endif
#if KUI_NATIVE_PD202_DISCOVERY && !KUI_NATIVE_PD107_DISCOVERY
#error "The pd 2.02 discovery runs beside the pd 1.07 discovery in K-UI's record builder"
#endif

#define CACHE_HEADER_BYTES 64u
#define CACHE_PAYLOAD_END 752u
#define CACHE_DIGEST_OFFSET 992u
_Static_assert(sizeof(struct kui_vmu_native_discovery)==104u,"Update cache codec/schema for driver changes");
_Static_assert(sizeof(struct kui_vmu_native_layout)==440u,"Update cache codec/schema for layout changes");
_Static_assert(sizeof(struct kui_vmu_native_heap)==72u,"Update cache codec/schema for heap changes");
_Static_assert(sizeof(struct kui_vmu_native_heap_call)==20u,"Update cache codec/schema for call changes");
_Static_assert(sizeof(struct kui_vmu_native_exit)==52u,"Update cache codec/schema for exit changes");
static const uint8_t magic[8]={'K','U','I','N','V','R','0','1'};
/* Header word 20 names the proof's kind. Kind 2, a reviewed fixed arena,
 * and kind 3, the arena lease of an executable without an SDK allocator, are
 * newer: older readers accept fewer kinds and treat the rest as a cache miss. */
enum {KIND_INITIALIZER_CALL=1u,KIND_FIXED_ARENA=2u,KIND_ARENA_LEASE=3u,KIND_TAIL_INITIALIZER=4u,
      KIND_EXTENDED_SDK=5u};
#if KUI_NATIVE_EXIT_RULE_FORMS
/* Kind 6: the exits came through an exit rule (family 12 or higher). A
 * reader from before the rules does not know the kind and misses. */
enum {KIND_EXIT_RULES=6u};
#endif
#if defined(KUI_NATIVE_VIVA_START) && KUI_NATIVE_VIVA_START
enum {KIND_VIVA_INITIALIZER=7u};
/* The reviewed long JSR is inseparable from its exact program and all
 * resolved roles. Bind both directions on the canonical LE encoding.
 * Recomputing the wire digest after changing a field cannot turn this
 * owner into an ordinary record or another program into this owner. */
static bool viva_bound(const struct kui_vmu_native_resolution *r,const uint8_t digest[32]) {
    static const uint8_t owner[32]={
        0xde,0x2e,0x2d,0x76,0xfb,0x01,0xb5,0x0d,0xf1,0xb8,0x2b,0x51,0x57,0x6f,0xcb,0xad,
        0x88,0xb3,0x26,0x64,0x48,0xa4,0x80,0x11,0x33,0x31,0x7b,0x54,0x17,0x8b,0x88,0x4c};
#if defined(KUI_NATIVE_VIVA_STACK) && KUI_NATIVE_VIVA_STACK
    /* docs/cdda-viva-stack-spec.md 3: the same record with the start row's
     * pool size 0x00DE4B20 (tests/test_vmu_native_resolution_cache.c with
     * KUI_TEST_VIVA prints and checks it). */
    static const uint8_t record[32]={
        0x87,0x05,0x34,0x80,0xea,0xca,0xb5,0x48,0x26,0xf6,0x1a,0xc7,0x81,0x25,0x1c,0xc6,
        0xf8,0x73,0x30,0xce,0x32,0x43,0xd6,0xaf,0x79,0x66,0x1a,0x8f,0xbe,0x2e,0x0f,0x32};
#else
    static const uint8_t record[32]={
        0x69,0x6c,0x99,0xf4,0xdb,0x58,0xf7,0x7f,0x2f,0x8b,0x17,0x2b,0x41,0x5f,0x98,0x41,
        0xec,0xec,0x83,0x2b,0xbc,0xa8,0x92,0x4a,0xea,0xc2,0x9c,0x31,0x3a,0x46,0x56,0x7b};
#endif
#ifdef KUI_TEST_VIVA_RECORD_UNPINNED
    /* The host test's build for a new pin only: the owner's binding stays,
     * the record's digest is not checked. K-UI and the readers never set it. */
    (void)digest;(void)record;
    return kui_native_viva_start(r)==!memcmp(r->driver.image_sha256,owner,32u);
#else
    return (!kui_native_viva_start(r) && memcmp(r->driver.image_sha256,owner,32u)) ||
        !memcmp(digest,record,32u);
#endif
}
#endif
#if defined(KUI_NATIVE_VPOINT) && KUI_NATIVE_VPOINT
/* Earlier readers must miss this seed before the program clears the stage. */
enum {KIND_VPOINT_PRECLEAR=9u};
/* The digest covers the canonical wire, including the clear owner's full
 * SHA-256, the paired heap call, layout and all guarded exit roles. */
static bool vpoint_record(const struct kui_vmu_native_resolution *r,const uint8_t digest[32]) {
    const struct kui_native_vpoint *vp=kui_native_vpoint_image(r->driver.image_bytes,r->driver.image_sha256);
    if(vp)return !memcmp(vp->record,digest,32u);
    return r->heap.family!=KUI_VMU_NATIVE_HEAP_V201 ||
        (r->heap.initializer_slot&0x1fffffffu)!=0x0c08b828u;
}
#endif
#if defined(KUI_NATIVE_LAKE13) && KUI_NATIVE_LAKE13
enum {KIND_LAKE13=8u};
/* This one record carries a different TX stride. Bind its entire payload
 * and header in both directions, even if an edited record is rehashed. */
static bool lake_record(const struct kui_vmu_native_resolution *r,const uint8_t digest[32]) {
    static const uint8_t reviewed[32]={
        0x27,0xc1,0xc5,0xb3,0x2c,0xf2,0xdf,0x6d,0x57,0xce,0x57,0xba,0x2a,0xef,0x7f,0xc9,
        0x06,0x21,0x73,0x97,0x12,0xb7,0x8a,0x44,0x53,0x19,0x81,0x26,0x82,0xf6,0xbc,0x5c};
    return r->layout.inputs!=13u || !memcmp(digest,reviewed,32u);
}
#endif
static uint32_t kind(const struct kui_vmu_native_resolution *r) {
#if defined(KUI_NATIVE_VIVA_START) && KUI_NATIVE_VIVA_START
    if(kui_native_viva_start(r))return KIND_VIVA_INITIALIZER;
#endif
#if defined(KUI_NATIVE_VPOINT) && KUI_NATIVE_VPOINT
    if(kui_native_vpoint_image(r->driver.image_bytes,r->driver.image_sha256))return KIND_VPOINT_PRECLEAR;
#endif
#if defined(KUI_NATIVE_LAKE13) && KUI_NATIVE_LAKE13
    if(r->layout.inputs==13u) return KIND_LAKE13;
#endif
#if KUI_NATIVE_EXIT_RULE_FORMS
    if(r->exits.family>=KUI_VMU_NATIVE_EXIT_RULE_FIRST)return KIND_EXIT_RULES;
#endif
    if(kui_vmu_native_extended_sdk_proof(r))return KIND_EXTENDED_SDK;
    if(kui_vmu_native_heap_call_is_tail(&r->heap,&r->call))return KIND_TAIL_INITIALIZER;
    return r->heap.family==KUI_VMU_NATIVE_HEAP_ARENA?KIND_ARENA_LEASE:
        r->heap.initializer_slot?KIND_INITIALIZER_CALL:KIND_FIXED_ARENA;
}
static uint32_t physical(uint32_t a) {return a&UINT32_C(0x1fffffff);}
static bool ram_span(uintptr_t address,size_t bytes,uint32_t *p) {
#if UINTPTR_MAX>UINT32_MAX
    if(address>UINT32_MAX) return false;
#endif
    uint32_t a=(uint32_t)address,area=a&UINT32_C(0xe0000000);*p=physical(a);
    return (area==0u || area==UINT32_C(0x80000000) || area==UINT32_C(0xa0000000)) &&
        *p>=UINT32_C(0x0c000000) && *p<UINT32_C(0x0d000000) && bytes<=UINT32_C(0x0d000000)-*p;
}
static bool object(const void *p,size_t n) {return p && n<=UINTPTR_MAX-(uintptr_t)p;}
static bool overlap(const void *a,size_t an,const void *b,size_t bn) {
    if(!object(a,an) || !object(b,bn)) return true;
    uintptr_t aa=(uintptr_t)a,bb=(uintptr_t)b;
    if(aa<bb+bn && bb<aa+an) return true;
    uint32_t ap,bp;
    return ram_span(aa,an,&ap) && ram_span(bb,bn,&bp) && ap<bp+bn && bp<ap+an;
}
static bool image_valid(const void *image,size_t n,uint32_t load) {
    uint32_t p;
    return object(image,n) && n>=0x300u && n<=UINT32_C(0xc00000) && !(load&3u) &&
        ram_span(load,n,&p) && p>=UINT32_C(0x0c010000);
}
static void hash(const void *p,size_t n,uint8_t digest[32]) {
    struct kui_sha256 h;kui_sha256_init(&h);kui_sha256_update(&h,p,n);kui_sha256_digest(&h,digest);
}
static uint32_t get32(const uint8_t *p) {
    return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
static void put32(uint8_t *p,uint32_t value) {
    p[0]=(uint8_t)value;p[1]=(uint8_t)(value>>8);p[2]=(uint8_t)(value>>16);p[3]=(uint8_t)(value>>24);
}
struct cursor {uint8_t *out;const uint8_t *in;size_t at;};
static void word(struct cursor *c,uint32_t *value) {
    if(c->out) put32(c->out+c->at,*value);else *value=get32(c->in+c->at);
    c->at+=4u;
}
/* Enumerate every field explicitly. The wire ABI never copies C struct bytes
 * or depends on compiler padding, alignment, host byte order or pointer size. */
static size_t codec(struct cursor *c,struct kui_vmu_native_resolution *r) {
#define WORD(x) word(c,&(x))
#define DRIVER(x) WORD(r->driver.x)
    DRIVER(version);DRIVER(bytes);DRIVER(family);DRIVER(image_bytes);DRIVER(load_address);DRIVER(requirements);
    DRIVER(submit);DRIVER(resume);DRIVER(initializer);DRIVER(manager_cell);DRIVER(manager_initial);DRIVER(lock_cell);
    DRIVER(completion_slot);DRIVER(completion_call);DRIVER(consumer);DRIVER(gate);DRIVER(ready);DRIVER(gate_register);
    if(c->out) memcpy(c->out+c->at,r->driver.image_sha256,32u);
    else memcpy(r->driver.image_sha256,c->in+c->at,32u);
    c->at+=32u;
#undef DRIVER
#define LAYOUT(x) WORD(r->layout.x)
    LAYOUT(version);LAYOUT(bytes);LAYOUT(initializer);LAYOUT(initializer_wrapper);LAYOUT(initializer_call);
    LAYOUT(tx_base);LAYOUT(rx_layout);LAYOUT(rx_base);
    for(unsigned i=0;i<KUI_VMU_NATIVE_RX_SLOTS;i++) LAYOUT(rx_slots[i]);
    LAYOUT(gun_flag);LAYOUT(timer1_callback);LAYOUT(timer2_callback);
    LAYOUT(inputs);LAYOUT(input_array);LAYOUT(index_array);
    for(unsigned i=0;i<KUI_VMU_NATIVE_LAYOUT_INPUTS;i++) LAYOUT(indices[i]);
    for(unsigned i=0;i<KUI_VMU_NATIVE_LAYOUT_INPUTS;i++) LAYOUT(input_values[i]);
#undef LAYOUT
#define HEAP(x) WORD(r->heap.x)
    HEAP(version);HEAP(bytes);HEAP(family);HEAP(layout);HEAP(image_bytes);HEAP(load);
    HEAP(initializer);HEAP(initializer_slot);HEAP(initializer_target);HEAP(allocate);HEAP(release);
    HEAP(dispatch_cell);HEAP(dispatch_table);HEAP(sentinel);HEAP(cursor_cell);HEAP(begin_cell);HEAP(bytes_cell);HEAP(begin_copy_cell);
#undef HEAP
    WORD(r->call.load);WORD(r->call.call);WORD(r->call.return_pr);WORD(r->call.entry_begin);WORD(r->call.entry_bytes);
#define EXIT(x) WORD(r->exits.x)
    EXIT(version);EXIT(bytes);EXIT(family);EXIT(load);EXIT(image_bytes);EXIT(count);
    for(unsigned i=0;i<KUI_VMU_NATIVE_EXIT_ENTRIES;i++) EXIT(entries[i]);
    EXIT(bios_vector_literal);EXIT(exec_thunk);EXIT(cleanup);
#undef EXIT
#undef WORD
    return c->at;
}
/* An SDK allocator with its initializer call or a reviewed fixed arena; or an
 * arena lease, whose owner names only the image and the borrowed literal. */
static bool heap_schema(const struct kui_vmu_native_resolution *r) {
    const struct kui_vmu_native_heap *h=&r->heap;
    if(h->version!=KUI_VMU_NATIVE_HEAP_VERSION || h->bytes!=sizeof(*h) ||
       h->load!=r->driver.load_address || h->image_bytes!=r->driver.image_bytes) return false;
    if(h->family==KUI_VMU_NATIVE_HEAP_ARENA)
        return !(h->layout|h->initializer|h->initializer_target|h->allocate|h->release|
                 h->dispatch_cell|h->dispatch_table|h->sentinel|h->cursor_cell|h->begin_cell|
                 h->bytes_cell|h->begin_copy_cell) && h->initializer_slot &&
            r->call.return_pr==r->call.call+4u && r->call.entry_bytes;
    /* The earlier direct allocator has no dispatch pointer or table. Its
     * descriptor keeps the same wire size, but all role addresses and the
     * absent dispatch words must have the direct family's exact geometry. */
    if(h->family==KUI_VMU_NATIVE_HEAP_DIRECT32)
        return kui_vmu_native_heap_metadata_valid(h) && h->initializer_slot;
#if KUI_NATIVE_PD107
    /* syMalloc 1.01 (docs/cdda-early-sdk-pd107-spec.md 3.4): its own family
     * and layout, its slot, and a start-up call, direct or through the
     * wrapper form (docs/cdda-early-sdk-pd107-round-4-spec.md 3.3); never
     * today's tail kind. */
    if(h->family==KUI_VMU_NATIVE_HEAP_V101)
        return h->layout==KUI_VMU_NATIVE_HEAP_LAYOUT_V101 && kui_vmu_native_heap_metadata_valid(h) &&
            h->initializer_slot && !kui_vmu_native_heap_call_is_tail(h,&r->call);
#endif
#if KUI_NATIVE_HEAP_V201
    /* syMalloc2.01 (docs/cdda-e1-allocator-spec.md 3.3): its own family and
     * layout, its slot, and a direct start-up call only. A tail-form call
     * is kind 4 for it too, and no record of one is decoded. */
    if(h->family==KUI_VMU_NATIVE_HEAP_V201)
        return h->layout==KUI_VMU_NATIVE_HEAP_LAYOUT_V201 && kui_vmu_native_heap_metadata_valid(h) &&
            h->initializer_slot && !kui_vmu_native_heap_call_is_tail(h,&r->call);
#endif
    return h->family==KUI_VMU_NATIVE_HEAP_TAIL32 && h->layout==KUI_VMU_NATIVE_HEAP_DISPATCH2 &&
        (h->initializer_slot || (!h->initializer_target &&
         r->call.return_pr==r->call.call+4u && r->call.entry_bytes));
}
static bool early_startup_schema(const struct kui_vmu_native_resolution *r) {
    const struct kui_vmu_native_discovery *d=&r->driver;
#if KUI_NATIVE_MH2_LAYOUT && KUI_NATIVE_MH2_WRAPPER && KUI_NATIVE_EXIT_RULES
    /* Replay must bind the same outer call and inner slot as first launch. */
    if(kui_vmu_native_heap_mh2_image(d->image_sha256,d->image_bytes))
        return d->family==KUI_VMU_NATIVE_FAMILY_UNIFORM_V1 && d->load_address==0x8c010000u &&
            d->lock_cell==0x8c158278u && d->initializer==0x8c156628u &&
            r->layout.initializer==0x8c156744u && r->layout.initializer_wrapper==0x8c1553b2u &&
            r->layout.initializer_call==0x8c04963au && r->layout.rx_layout==KUI_VMU_NATIVE_RX_EXPLICIT48 &&
            r->layout.input_array==0x8c14c450u && r->layout.index_array==0x8c14c420u &&
            r->layout.tx_base==0xac35dc40u && r->layout.rx_base==0xac14c460u &&
            r->heap.family==KUI_VMU_NATIVE_HEAP_TAIL32 && r->heap.initializer_slot==0x8c08946cu &&
            r->heap.initializer_target==0x8c15ce5cu && r->heap.initializer==r->heap.initializer_target &&
            r->call.load==0x8c049610u && r->call.call==0x8c049612u && r->call.return_pr==0x8c049616u &&
            r->call.entry_begin==0x8c3c9fc0u && r->call.entry_bytes==0x00c36040u && r->exits.family==2u;
#endif
#if defined(KUI_NATIVE_EARLY_P2_FORM3) && KUI_NATIVE_EARLY_P2_FORM3
    /* Also reached for GUI hints and stored records. Reject the old cached
     * family for these identities before its ordinary non-tail fast path. */
#if defined(KUI_NATIVE_F3_TAILS) && KUI_NATIVE_F3_TAILS
    const struct kui_native_f3_start *f3=kui_native_f3_start(d);
    if(f3) {
        uint32_t first=0x8c010000u+f3->bytes;
        return d->family==KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1 && d->load_address==0x8c010000u &&
            d->lock_cell==f3->cell && d->initializer==f3->init && d->submit==f3->submit &&
            r->layout.initializer==d->initializer && r->layout.initializer_wrapper==f3->wrapper &&
            r->layout.initializer_call==f3->controller && r->layout.rx_layout==KUI_VMU_NATIVE_RX_UNIFORM48 &&
            r->heap.family==KUI_VMU_NATIVE_HEAP_DIRECT32 && r->heap.initializer_slot==f3->slot &&
            r->heap.initializer_target==f3->allocator && r->heap.initializer==f3->allocator &&
            r->call.load==f3->heap-8u && r->call.call==f3->heap && r->call.return_pr==f3->heap+4u &&
            r->call.entry_begin==first && r->call.entry_bytes==0x8d000000u-first;
    }
#endif
#if defined(KUI_NATIVE_RALLY_LOCK) && KUI_NATIVE_RALLY_LOCK
    /* The lease is the reviewed arena; its plan binds the begin and bytes. */
    const struct kui_native_f3_start *rally=kui_native_rally_start(d);
    if(rally)
        return d->family==KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1 && d->load_address==0x8c010000u &&
            d->lock_cell==rally->cell && d->initializer==rally->init && d->submit==rally->submit &&
            r->layout.initializer==d->initializer && r->layout.initializer_wrapper==rally->wrapper &&
            r->layout.initializer_call==rally->controller && r->layout.rx_layout==KUI_VMU_NATIVE_RX_UNIFORM48 &&
            r->heap.family==KUI_VMU_NATIVE_HEAP_ARENA && r->heap.initializer_slot==rally->slot &&
            r->call.load==rally->heap-2u && r->call.call==rally->heap && r->call.return_pr==rally->heap+4u;
#endif
    const struct kui_native_split_start *row=kui_native_split_start(d);
    if(row) {
        uint32_t first=0x8c010000u+row->bytes;
        return d->family==KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1 && d->load_address==0x8c010000u &&
            d->lock_cell==0x8c012124u && r->layout.initializer==d->initializer &&
            r->layout.initializer_wrapper==0x8c01be3cu && r->layout.initializer_call==row->maple+12u &&
            r->layout.rx_layout==KUI_VMU_NATIVE_RX_UNIFORM48 &&
            r->heap.family==KUI_VMU_NATIVE_HEAP_DIRECT32 && r->heap.initializer_slot==row->heap+0x4cu &&
            r->heap.initializer_target==0x8c014bc8u && r->heap.initializer==r->heap.initializer_target &&
            r->call.load==row->heap+0x18u && r->call.call==row->heap+0x20u &&
            r->call.return_pr==row->heap+0x24u && r->call.entry_begin==first &&
            r->call.entry_bytes==0x8d000000u-first;
    }
#endif
    if(d->family!=KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1)return true;
    const uint32_t target=r->layout.initializer_call,call=r->call.call;
#if defined(KUI_NATIVE_EARLY_P2_FORM2) && KUI_NATIVE_EARLY_P2_FORM2
    /* The second start-up form (docs/cdda-f1-later-round-1b-spec.md 3.3). */
    if(r->heap.initializer_slot && call>=d->load_address && call-d->load_address>=0x6au &&
       r->call.load==call-2u && r->call.return_pr==call+4u)
        return target>=d->load_address && target-d->load_address<=d->image_bytes-4u &&
            target>=call && target-call==0x28u;
#endif
    if(!r->heap.initializer_slot || call<d->load_address || call-d->load_address<82u ||
       r->call.load!=call-12u || r->call.return_pr!=call+4u)return false;
    /* Both calls and their delay slots must lie in the verified executable. */
    return target>=d->load_address && target-d->load_address<=d->image_bytes-4u &&
        ((target>=call && target-call==26u) || kui_vmu_native_deferred_maple_startup(d->family,call,target));
}
#if defined(KUI_NATIVE_EARLY_P2_FORM2) && KUI_NATIVE_EARLY_P2_FORM2
/* The record's slot and heap call are the second start-up form's, in closed
 * form from the image (docs/cdda-f1-later-round-1b-spec.md 3.3). */
static bool early_p2_form2_call_valid(const void *image,size_t n,const struct kui_vmu_native_resolution *r) {
    uint32_t f[6];
    return kui_vmu_native_early_p2_form2_call(image,n,&r->driver,f) &&
        r->heap.initializer_slot==f[0] && r->heap.initializer_target==f[1] &&
        r->call.load==f[2] && r->call.call==f[3] && r->call.return_pr==f[3]+4u &&
        r->call.entry_begin==f[4] && r->call.entry_bytes==f[5];
}
#endif
static bool schema(const struct kui_vmu_native_resolution *r) {
    const struct kui_vmu_native_discovery *d=&r->driver;
    return d->version==KUI_VMU_NATIVE_DISCOVERY_VERSION && d->bytes==sizeof(*d) &&
        kui_vmu_native_family_valid(d->family) && d->requirements==KUI_VMU_NATIVE_REQUIREMENTS &&
        d->image_bytes>=0x300u && d->image_bytes<=UINT32_C(0xc00000) &&
        kui_vmu_native_gate_register_valid(d) &&
#if KUI_NATIVE_PD202
        /* pd 2.02 and its exit pair are one reviewed combination, both ways. */
        (d->family==KUI_VMU_NATIVE_FAMILY_PD202_V1)==(r->exits.family==KUI_VMU_NATIVE_EXIT_PD202_PAIR) &&
#endif
        (r->layout.version==KUI_VMU_NATIVE_LAYOUT_VERSION ||
         r->layout.version==KUI_VMU_NATIVE_LAYOUT_INFILE_VERSION
#if defined(KUI_NATIVE_AIRFORCE) && KUI_NATIVE_AIRFORCE
         || kui_native_airforce_pair(&r->layout,d)
#endif
        ) && r->layout.bytes==sizeof(r->layout) &&
#if defined(KUI_NATIVE_GGX6) && KUI_NATIVE_GGX6
        ((r->layout.inputs==6u)==kui_native_ggx6_image(d)) &&
#endif
        #if defined(KUI_NATIVE_LAKE13) && KUI_NATIVE_LAKE13
        ((r->layout.inputs==13u)==kui_native_lake13_image(d)) &&
        ((r->layout.rx_layout==KUI_VMU_NATIVE_RX_EXPLICIT48 && (r->layout.inputs==12u || r->layout.inputs==13u
#else
        ((r->layout.rx_layout==KUI_VMU_NATIVE_RX_EXPLICIT48 && (r->layout.inputs==12u
#endif
#if defined(KUI_NATIVE_GGX6) && KUI_NATIVE_GGX6
          || r->layout.inputs==6u
#endif
          )) ||
         (r->layout.rx_layout==KUI_VMU_NATIVE_RX_UNIFORM48 && r->layout.inputs==1u)) &&
        heap_schema(r) &&
        early_startup_schema(r) &&
        kui_vmu_native_exit_shape_valid(&r->exits) &&
        r->exits.load==d->load_address && r->exits.image_bytes==d->image_bytes &&
        r->exits.count<=KUI_VMU_NATIVE_EXIT_ENTRIES;
}
#if defined(KUI_NATIVE_EXIT_J) && KUI_NATIVE_EXIT_J
/* Only the two reviewed PAL owners and their complete canonical records.
 * Keep the pairing on fresh and cached routes, including the R14 sources.
 * In order, Rush 2049 (9D-0800-50) and UEFA Dream Soccer (MK-5109505). */
static bool exit_j_record(const struct kui_vmu_native_resolution *r,const uint8_t digest[32]) {
    static const uint8_t bindings[][64]={
        {0xfd,0x71,0x39,0x02,0x76,0x47,0x34,0xad,0xb6,0xbb,0x3f,0x22,0x34,0x56,0x0e,0xf1,
        0x97,0x10,0x8b,0xfe,0x7d,0xbc,0x2f,0xf1,0xad,0x11,0x26,0x47,0xe4,0x46,0xd2,0x63,
        0xde,0xdc,0xe0,0xdc,0x1c,0x0d,0xbe,0x83,0x71,0x5a,0x56,0xdb,0x67,0xbe,0xff,0x14,
        0x4c,0xcc,0xe7,0xed,0x66,0xd4,0x90,0xbc,0xe5,0x6f,0xe2,0x04,0xf0,0x26,0x3c,0xbb},
        {0x66,0x8d,0x4f,0x62,0x07,0xd1,0x16,0xb3,0xb3,0xf9,0x28,0x92,0x04,0x05,0xb4,0xfd,
        0x14,0x83,0xdf,0xaf,0x60,0xa3,0xf4,0x73,0xe3,0xfa,0x40,0x53,0x31,0x42,0x33,0x01,
        0x33,0x50,0x34,0x7e,0xde,0xb5,0xf5,0x10,0xf7,0xe8,0x51,0x63,0x96,0x41,0x9d,0xbb,
        0xff,0x17,0xd6,0x09,0x65,0xf6,0xe3,0x1b,0x18,0x34,0x6a,0x3c,0xad,0x57,0x9a,0x65},
    };
    for(unsigned i=0;i<sizeof(bindings)/sizeof(bindings[0]);++i)
        if(!memcmp(r->driver.image_sha256,bindings[i],32u))
            return !memcmp(digest,bindings[i]+32u,32u);
    return r->exits.family!=KUI_VMU_NATIVE_EXIT_PAIR_COMPACT_FIRMWARE;
}
#endif
#if KUI_NATIVE_BURRRN
/* The full T36901M image, and its only allowed record. Keep the filled
 * early loader, first call and second slot as one reviewed combination
 * both ways. Never decode a recomputed family-24 record for a sibling. */
static bool burrrn_record(const struct kui_vmu_native_resolution *r,const uint8_t digest[32]) {
    static const uint8_t image[32]={0xd6,0xc9,0x86,0x2b,0x8d,0x8c,0x65,0x70,0x8f,0x4d,0xd6,0x91,0x28,0xa9,0xd6,0x56,
          0x73,0xf0,0x29,0x3f,0x4e,0xf6,0x7f,0xa6,0x4c,0xb7,0xbc,0x81,0x64,0x2f,0x7d,0x06};
    static const uint8_t record[32]={0xc1,0x36,0x4e,0xfd,0xdc,0xc2,0x6f,0x72,0x0c,0x06,0xf4,0x0a,0x6e,0xf9,0xb1,0x39,
          0x58,0x64,0x2e,0xa3,0x51,0x43,0x5a,0xee,0x52,0x8a,0x3a,0xa2,0x01,0xe3,0xbb,0xca};
    if(!memcmp(r->driver.image_sha256,image,32u))
        return r->exits.family==KUI_VMU_NATIVE_EXIT_BURRRN && !memcmp(digest,record,32u);
#if !KUI_NATIVE_EXIT_RULES
    /* This reader has no second-call binding for the demo or either
     * Roadsters. Refuse even a record supplied by a bit-22 GUI. */
    static const uint8_t unbound[][32]={
        {0x09,0x22,0x39,0xf9,0x49,0xfd,0x0a,0x31,0x33,0xe9,0x0b,0x0a,0xc4,0x43,0x6d,0x2e,
          0xab,0x64,0x33,0xa2,0x36,0x59,0x0a,0x68,0x0e,0x3c,0xfe,0x5a,0x4d,0xef,0x1a,0x85},
        {0x3e,0xf4,0x8a,0x63,0x27,0x96,0xa9,0x51,0xb6,0x8a,0xe3,0xd5,0xb3,0x49,0x9b,0x12,
          0xca,0xa3,0xea,0xe0,0xc1,0xa3,0xa6,0xc1,0x14,0xbc,0xfd,0x46,0x52,0x22,0x59,0x5d},
        {0x65,0x34,0xc7,0xc7,0x3a,0xbc,0x65,0x71,0x80,0x17,0x92,0x5d,0x0c,0x0a,0xf8,0x6c,
          0x3b,0x6d,0x1c,0x9e,0x09,0x40,0x7e,0xe6,0x48,0xf5,0x1a,0x5f,0xdc,0x46,0xda,0x56}
    };
    for(unsigned i=0;i<sizeof(unbound)/sizeof(unbound[0]);i++)
        if(!memcmp(r->driver.image_sha256,unbound[i],32u)) return false;
#endif
    return r->exits.family!=KUI_VMU_NATIVE_EXIT_BURRRN;
}
#endif
#if defined(KUI_NATIVE_V8J) && KUI_NATIVE_V8J
/* Family 25 authorizes two specific post-init entries. Tie every role in
 * both directions to the reviewed LE record, including on repeat launches.
 * A fresh wire checksum alone cannot substitute a different restart head. */
static bool v8j_bound(const struct kui_vmu_native_resolution *r,const uint8_t digest[32]) {
    static const uint8_t record[32]={
        0xcc,0x76,0x42,0xc2,0x3d,0xd0,0x97,0x6a,0x6f,0x38,0xe8,0x83,0x88,0x3a,0x28,0x16,
        0xda,0x18,0x72,0x89,0xfa,0x51,0x8c,0x63,0x93,0x95,0x46,0x04,0xf4,0x6d,0x47,0x4d};
    if(r->exits.family!=KUI_VMU_NATIVE_EXIT_V8J && !kui_native_v8j_owner(r->driver.image_sha256))
        return true;
    return !memcmp(digest,record,32u);
}
#endif
#if defined(KUI_NATIVE_AIRFORCE) && KUI_NATIVE_AIRFORCE
/* A typed record must be the reviewed wire for its complete program.
 * Reject substitutions even when a saved record has been re-checksummed,
 * including an old layout relabelled with one of the three image hashes. */
static bool computed_record(const struct kui_vmu_native_resolution *r,const uint8_t digest[32]) {
    const struct kui_native_airforce *row=kui_native_airforce_row(&r->driver);
    if(!row)return r->layout.version!=KUI_VMU_NATIVE_LAYOUT_COMPUTED_VERSION;
    return r->layout.version==KUI_VMU_NATIVE_LAYOUT_COMPUTED_VERSION && !memcmp(row->record,digest,32u);
}
#endif
static bool decode(const void *wire,size_t n,struct kui_vmu_native_resolution *r,uint8_t digest[32]) {
    if(n!=KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES || !object(wire,n)) return false;
    const uint8_t *p=wire;
    if(memcmp(p,magic,sizeof(magic)) || get32(p+8u)!=KUI_VMU_NATIVE_RESOLUTION_CACHE_VERSION ||
       get32(p+12u)!=KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES ||
       get32(p+16u)!=KUI_VMU_NATIVE_RESOLUTION_DETECTOR_EPOCH ||
       (get32(p+20u)!=KIND_INITIALIZER_CALL && get32(p+20u)!=KIND_FIXED_ARENA &&
        get32(p+20u)!=KIND_ARENA_LEASE && get32(p+20u)!=KIND_TAIL_INITIALIZER && get32(p+20u)!=KIND_EXTENDED_SDK
#if KUI_NATIVE_EXIT_RULE_FORMS
        && get32(p+20u)!=KIND_EXIT_RULES
#endif
#if defined(KUI_NATIVE_VIVA_START) && KUI_NATIVE_VIVA_START
        && get32(p+20u)!=KIND_VIVA_INITIALIZER
#endif
#if defined(KUI_NATIVE_VPOINT) && KUI_NATIVE_VPOINT
        && get32(p+20u)!=KIND_VPOINT_PRECLEAR
#endif
#if defined(KUI_NATIVE_LAKE13) && KUI_NATIVE_LAKE13
        && get32(p+20u)!=KIND_LAKE13
#endif
        )) return false;
    for(size_t i=CACHE_PAYLOAD_END;i<CACHE_DIGEST_OFFSET;i++) if(p[i]) return false;
    hash(p,CACHE_DIGEST_OFFSET,digest);
    if(memcmp(digest,p+CACHE_DIGEST_OFFSET,32u)) return false;
    memset(r,0,sizeof(*r));struct cursor c={.in=p,.at=CACHE_HEADER_BYTES};
    if(codec(&c,r)!=CACHE_PAYLOAD_END || !schema(r) || get32(p+20u)!=kind(r) ||
#if defined(KUI_NATIVE_AIRFORCE) && KUI_NATIVE_AIRFORCE
       !computed_record(r,digest) ||
#endif
       get32(p+24u)!=r->driver.image_bytes ||
       get32(p+28u)!=r->driver.load_address || memcmp(p+32u,r->driver.image_sha256,32u)) return false;
#if defined(KUI_NATIVE_VIVA_START) && KUI_NATIVE_VIVA_START
    if(!viva_bound(r,digest)) return false;
#endif
#if defined(KUI_NATIVE_EXIT_J) && KUI_NATIVE_EXIT_J
    if(!exit_j_record(r,digest)) return false;
#endif
#if defined(KUI_NATIVE_VPOINT) && KUI_NATIVE_VPOINT
    if(!vpoint_record(r,digest))return false;
#endif
#if KUI_NATIVE_BURRRN
    if(!burrrn_record(r,digest)) return false;
#endif
#if defined(KUI_NATIVE_V8J) && KUI_NATIVE_V8J
    if(!v8j_bound(r,digest)) return false;
#endif
#if defined(KUI_NATIVE_LAKE13) && KUI_NATIVE_LAKE13
    if(!lake_record(r,digest)) return false;
#endif
    return true;
}
bool kui_vmu_native_resolution_cache_encode(const struct kui_vmu_native_resolution *r,void *wire,size_t n) {
    if(!object(r,sizeof(*r)) || n!=KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES || !object(wire,n) ||
       overlap(r,sizeof(*r),wire,n) || !schema(r)) return false;
    struct kui_vmu_native_resolution copy=*r;
    uint8_t result[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES]={0};memcpy(result,magic,sizeof(magic));
    put32(result+8u,KUI_VMU_NATIVE_RESOLUTION_CACHE_VERSION);put32(result+12u,sizeof(result));
    put32(result+16u,KUI_VMU_NATIVE_RESOLUTION_DETECTOR_EPOCH);put32(result+20u,kind(r));
    put32(result+24u,r->driver.image_bytes);put32(result+28u,r->driver.load_address);
    memcpy(result+32u,r->driver.image_sha256,32u);
    struct cursor c={.out=result,.at=CACHE_HEADER_BYTES};
    if(codec(&c,&copy)!=CACHE_PAYLOAD_END) return false;
    hash(result,CACHE_DIGEST_OFFSET,result+CACHE_DIGEST_OFFSET);
#if defined(KUI_NATIVE_VIVA_START) && KUI_NATIVE_VIVA_START
    if(!viva_bound(r,result+CACHE_DIGEST_OFFSET)) return false;
#endif
#if defined(KUI_NATIVE_EXIT_J) && KUI_NATIVE_EXIT_J
    if(!exit_j_record(r,result+CACHE_DIGEST_OFFSET)) return false;
#endif
#if defined(KUI_NATIVE_VPOINT) && KUI_NATIVE_VPOINT
    if(!vpoint_record(r,result+CACHE_DIGEST_OFFSET))return false;
#endif
#if KUI_NATIVE_BURRRN
    if(!burrrn_record(r,result+CACHE_DIGEST_OFFSET)) return false;
#endif
#if defined(KUI_NATIVE_V8J) && KUI_NATIVE_V8J
    if(!v8j_bound(r,result+CACHE_DIGEST_OFFSET)) return false;
#endif
#if defined(KUI_NATIVE_LAKE13) && KUI_NATIVE_LAKE13
    if(!lake_record(r,result+CACHE_DIGEST_OFFSET)) return false;
#endif
#if defined(KUI_NATIVE_AIRFORCE) && KUI_NATIVE_AIRFORCE
    if(!computed_record(r,result+CACHE_DIGEST_OFFSET))return false;
#endif
    memcpy(wire,result,sizeof(result));return true;
}
bool kui_vmu_native_resolution_cache_record_digest(const void *wire,size_t n,uint8_t digest[32]) {
    if(!object(digest,32u) || overlap(wire,n,digest,32u)) return false;
    struct kui_vmu_native_resolution decoded;uint8_t result[32];
    if(!decode(wire,n,&decoded,result)) return false;
    memcpy(digest,result,32u);return true;
}
/* Keep GUI hint inspection out of the unchanged detached-stage binaries. */
#if !KUI_ON_CONSOLE || KUI_GUI_DIGEST_REUSE
bool kui_vmu_native_resolution_cache_inspect_config(const void *wire,size_t n,
    struct kui_vmu_native_resolution *out) {
    if(!object(out,sizeof(*out)) || overlap(wire,n,out,sizeof(*out)))return false;
    struct kui_vmu_native_resolution decoded;uint8_t digest[32];
    if(!decode(wire,n,&decoded,digest))return false;
    *out=decoded;return true;
}
#endif
static bool release_window(const void *image,size_t n,uint32_t load,uint32_t release
    HEAP_V201_ARG(uint16_t save)) {
    uint32_t address=physical(release),base=physical(load);
    if(address<base || address-base>n || n-(address-base)<20u) return false;
    const uint8_t *p=(const uint8_t *)image+address-base;
    uint16_t op[10];for(unsigned i=0;i<10u;i++) op[i]=(uint16_t)(p[2u*i]|(uint16_t)p[2u*i+1u]<<8);
    if(op[0]!=0x0002u || (op[1]&0xff00u)!=0x9300u || op[2]!=0x4009u || op[3]!=0x4009u ||
       op[4]!=0xc90fu || op[5]!=RELEASE_SAVE || op[6]!=0x0002u || op[7]!=0x2039u ||
       op[8]!=0xcbf0u || op[9]!=0x400eu) return false;
    uint32_t literal=address+6u+2u*(op[1]&255u);
    if(literal<base || literal-base>n-2u) return false;
    p=(const uint8_t *)image+literal-base;return p[0]==0x0fu && p[1]==0xffu;
}
#if defined(KUI_NATIVE_B1_ARENA) && KUI_NATIVE_B1_ARENA && KUI_NATIVE_EXIT_RULES
#define KUI_NATIVE_B1_BUILDER 1 /* K-UI's builder; a stage only replays */
#else
#define KUI_NATIVE_B1_BUILDER 0
#endif
static bool discover(const void *image,size_t n,uint32_t load,struct kui_vmu_native_resolution *r
    GUI_DIGEST_ARG(const struct kui_sha256_prefix *source) EXIT_RULES_ARG(uint32_t rules) EXIT_RULES_ARG(bool *proof)
    LAYOUT_RULE_ARG(uint32_t *layout_rule) HEAP_V201_ARG(bool heap_v201)) {
    memset(r,0,sizeof(*r));
#if KUI_NATIVE_B1_BUILDER
    /* Round B1's flag (docs/cdda-b1-build-spec.md 4) is no rule bit: taken
     * off before any use. */
    const bool b1_arena=(rules&KUI_VMU_NATIVE_RESOLUTION_B1_ARENA)!=0u;
    rules&=~KUI_VMU_NATIVE_RESOLUTION_B1_ARENA;
#endif
#if KUI_NATIVE_EARLY_SDK_DISCOVERY
    /* The pd 1.09 flag (docs/cdda-early-sdk-spec.md 3.4) is no rule bit:
     * taken off before any use. */
    const bool early_sdk=(rules&KUI_VMU_NATIVE_RESOLUTION_EARLY_SDK)!=0u;
    rules&=~KUI_VMU_NATIVE_RESOLUTION_EARLY_SDK;
#endif
#if KUI_NATIVE_PD107_DISCOVERY
    /* The pd 1.07 flag (docs/cdda-early-sdk-pd107-spec.md 3.6) is no rule
     * bit either: taken off before any use. */
    const bool pd107=(rules&KUI_VMU_NATIVE_RESOLUTION_PD107)!=0u;
    rules&=~KUI_VMU_NATIVE_RESOLUTION_PD107;
#endif
#if KUI_NATIVE_PD202_DISCOVERY
    /* Nor is the pd 2.02 flag (docs/cdda-cleopatra-study.md 4.4). */
    const bool pd202=(rules&KUI_VMU_NATIVE_RESOLUTION_PD202)!=0u;
    rules&=~KUI_VMU_NATIVE_RESOLUTION_PD202;
#endif
#if KUI_VMU_NATIVE_HEAP_REVIEWED
    /* The start-up pool rows' flag (docs/cdda-f1-pool-table.md, 7.3) is no
     * rule bit: taken off before any use. */
    const bool start_rows=(rules&KUI_VMU_NATIVE_RESOLUTION_START_ROWS)!=0u;
    rules&=~KUI_VMU_NATIVE_RESOLUTION_START_ROWS;
#endif
#if KUI_NATIVE_LAYOUT_RULES
    /* D3's flag (round 3) is no rule bit: taken off before any use. */
    const bool unaligned=(rules&KUI_VMU_NATIVE_RESOLUTION_LAYOUT_UNALIGNED)!=0u;
    rules&=~KUI_VMU_NATIVE_RESOLUTION_LAYOUT_UNALIGNED;
    /* The layout rules run where the reviewed second heap start may: the
     * data-word proof asked for, beside at least one rule bit; and only for
     * a caller that is told which rule applied. */
    const bool layout_rules=layout_rule && (rules&KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF) &&
        (rules&~KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF);
    if(!kui_vmu_native_discover_layout_rules(image,n,load,&r->driver,&r->layout,source,
        layout_rules?KUI_VMU_NATIVE_LAYOUT_RULES_D12|(unaligned?KUI_VMU_NATIVE_LAYOUT_RULES_UNALIGNED:0u)
#if KUI_NATIVE_B1_BUILDER
            |(b1_arena?KUI_VMU_NATIVE_LAYOUT_RULES_B2:0u)
#endif
            :0u,
        layout_rule)
#if KUI_NATIVE_EARLY_SDK_DISCOVERY
       /* Only where the layout proof finds nothing, and only when asked:
        * the pd 1.09 driver and its layout. */
       && !(early_sdk && kui_vmu_native_discover_layout_pd109(image,n,load,&r->driver,&r->layout,source))
#endif
#if KUI_NATIVE_PD107_DISCOVERY
       /* Only where both find nothing, and only when asked: the pd 1.07
        * driver and its layout, with layout rule D2 where the rules are
        * asked (docs/cdda-early-sdk-pd107-round-4-spec.md 3.5). */
       && !(pd107 && kui_vmu_native_discover_layout_pd107(image,n,load,&r->driver,&r->layout,source,
            layout_rules?KUI_VMU_NATIVE_LAYOUT_RULES_D12:0u,layout_rule))
#endif
#if KUI_NATIVE_PD202_DISCOVERY
       /* Only where all of them find nothing, and only when asked: the
        * pd 2.02 driver and its layout. */
       && !(pd202 && kui_vmu_native_discover_layout_pd202(image,n,load,&r->driver,&r->layout,source))
#endif
       )
        return false;
#elif !KUI_ON_CONSOLE || KUI_GUI_DIGEST_REUSE
    if(!kui_vmu_native_discover_layout_prefixed(image,n,load,&r->driver,&r->layout,source))return false;
#else
    if(!kui_vmu_native_discover_layout(image,n,load,&r->driver,&r->layout)) return false;
#endif
#if KUI_NATIVE_B1_BUILDER
    /* Round B1 (docs/cdda-b1-build-spec.md 4, commit 4): the reviewed arena
     * of one of its six programs, before any allocator scan. The exits are
     * guarded by the submit window alone, as every arena's below: the
     * program's own allocator is neither hooked nor replaced. */
    if(b1_arena) {
        struct kui_vmu_native_heap_fixed_hook hook;
        const struct kui_vmu_native_patch_window window={r->driver.submit,12u};
        if(kui_vmu_native_heap_b1_arena_plan(image,n,r->driver.image_sha256,load,&r->heap,&r->call,&hook)) {
            if(kui_vmu_native_exit_discover_guarded(image,n,load,&window,1u,&r->exits)) return schema(r);
            /* Commit 5: where today's check refuses, the rule pass with the
             * same window and K-UI's rule bits (Fire Pro Wrestling D's exits
             * need it). Never for the deferred start-up, as below. */
            const uint32_t bits=rules&~KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF;
            if(kui_vmu_native_deferred_maple_startup(r->driver.family,r->call.call,r->layout.initializer_call))
                return false;
#if defined(KUI_NATIVE_B2_ARENA) && KUI_NATIVE_B2_ARENA
            /* Round B2: today's check again for South Park Rally (US), with
             * its own start-up's load of the boot entry passed by. */
            if(kui_vmu_native_exit_discover_rally(image,n,load,&window,1u,r->driver.image_sha256,&r->exits))
                return schema(r);
#endif
#if defined(KUI_NATIVE_MK_GOLD) && KUI_NATIVE_MK_GOLD
            /* And for Mortal Kombat Gold (US), in the same way. */
            if(kui_vmu_native_exit_discover_mk_gold(image,n,load,&window,1u,r->driver.image_sha256,&r->exits))
                return schema(r);
#endif
            if(!bits) return false;
            if(kui_vmu_native_exit_discover_rules(image,n,load,&window,1u,bits,&r->exits)) return schema(r);
#if defined(KUI_NATIVE_B2_ARENA) && KUI_NATIVE_B2_ARENA
            /* And the rules' check for Virtual-On (US), whose data pool is
             * proved beside an earlier one. */
            if(kui_vmu_native_exit_discover_half(image,n,load,&window,1u,bits,r->driver.image_sha256,&r->exits))
                return schema(r);
#endif
            return false;
        }
    }
#endif
    enum kui_vmu_native_heap_result heap=kui_vmu_native_heap_discover(image,n,load,&r->heap);
#if KUI_VMU_NATIVE_HEAP_REVIEWED
    /* A reviewed second heap start (docs/cdda-unreal-round-1.md): only where
     * the data-word proof may run, beside at least one rule bit, and only for
     * the listed images. Its record counts as one through the proof pass. */
    const bool reviewed=heap==KUI_VMU_NATIVE_HEAP_AMBIGUOUS &&
        (rules&KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF) &&
        (rules&~KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF) &&
        kui_vmu_native_heap_reviewed_reinit(image,n,load,r->driver.image_sha256,&r->heap,&r->call);
    if(reviewed) heap=KUI_VMU_NATIVE_HEAP_FOUND;
#if KUI_NATIVE_TWIN_START
    /* A twin start-up row (docs/cdda-early-sdk-leftovers-spec.md 3.3): a
     * pd 1.09 record only, only where the reviewed second start did not
     * take it. The kept slot alone: the call proof below runs on it. */
    if(heap==KUI_VMU_NATIVE_HEAP_AMBIGUOUS && early_sdk && kui_vmu_native_pd109(r->driver.family) &&
       kui_vmu_native_heap_twin_start(image,n,load,r->driver.image_sha256,&r->heap))
        heap=KUI_VMU_NATIVE_HEAP_FOUND;
#endif
    /* A reviewed start-up pool (docs/cdda-f1-pool-table.md, 7.3): only when
     * asked, where the data-word proof may run beside a rule bit, never for
     * the early P2 family (its replay proves the call again), and only where
     * the ordinary call proof finds no call. Its record counts as one through
     * the proof pass. */
    const bool rows_asked=start_rows && (rules&KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF) &&
        (rules&~KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF) &&
#if defined(KUI_NATIVE_EARLY_P2_FORM2) && KUI_NATIVE_EARLY_P2_FORM2
        /* or the second start-up form's, whose call is proved again in
         * closed form (docs/cdda-f1-later-round-1b-spec.md 3.4) */
        (r->driver.family!=KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1 ||
#if defined(KUI_NATIVE_EARLY_P2_FORM3) && KUI_NATIVE_EARLY_P2_FORM3
         kui_native_split_start(&r->driver) ||
#endif
         kui_vmu_native_early_p2_form2_call(image,n,&r->driver,(uint32_t[6]){0}));
#else
        r->driver.family!=KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1;
#endif
    bool row=false;
#if defined(KUI_NATIVE_HEAP_RESTART_DIRECT) && KUI_NATIVE_HEAP_RESTART_DIRECT
    bool routine=false;
#endif
#endif
#if KUI_NATIVE_EXIT_RULES && KUI_NATIVE_HEAP_V201
    /* syMalloc2.01, only when asked and where neither scan above found an
     * allocator. Only its FOUND is taken: any other answer leaves NONE, so
     * the arena plan runs as before. */
    if(heap==KUI_VMU_NATIVE_HEAP_NONE && heap_v201) {
        struct kui_vmu_native_heap v201;
        if(kui_vmu_native_heap_discover_v201(image,n,load,&v201)==KUI_VMU_NATIVE_HEAP_FOUND) {
            r->heap=v201;heap=KUI_VMU_NATIVE_HEAP_FOUND;
        }
    }
#endif
#if KUI_NATIVE_PD107_DISCOVERY
    /* syMalloc 1.01 (docs/cdda-early-sdk-pd107-spec.md 3.4), only when
     * asked and where the plain and 2.01 scans found no allocator. Only its
     * FOUND is taken, as 2.01's. */
    if(heap==KUI_VMU_NATIVE_HEAP_NONE && pd107) {
        struct kui_vmu_native_heap v101;
        if(kui_vmu_native_heap_discover_v101(image,n,load,&v101)==KUI_VMU_NATIVE_HEAP_FOUND) {
            r->heap=v101;heap=KUI_VMU_NATIVE_HEAP_FOUND;
        }
    }
#endif
    if(heap==KUI_VMU_NATIVE_HEAP_NONE) {
        /* No SDK allocator: only the reviewed arena plan for this exact image,
         * whose exits are guarded by the submit window alone. */
        struct kui_vmu_native_heap_fixed_hook hook;
        const struct kui_vmu_native_patch_window window={r->driver.submit,12u};
        return kui_vmu_native_heap_arena_plan(image,n,r->driver.image_sha256,load,&r->heap,&r->call,&hook) &&
            kui_vmu_native_exit_discover_guarded(image,n,load,&window,1u,&r->exits) && schema(r);
    }
    if(heap!=KUI_VMU_NATIVE_HEAP_FOUND ||
#if KUI_VMU_NATIVE_HEAP_REVIEWED
       (!reviewed &&
#endif
#if KUI_VMU_NATIVE_HEAP_REVIEWED
       (r->heap.initializer_slot?!kui_vmu_native_heap_call_discover(image,n,&r->heap,&r->call) &&
            !(row=rows_asked && kui_vmu_native_heap_start_row(image,n,r->driver.image_sha256,&r->heap,&r->call))
#if defined(KUI_NATIVE_HEAP_RESTART_DIRECT) && KUI_NATIVE_HEAP_RESTART_DIRECT
            /* docs/cdda-f1-later-round-2b-spec.md 3.3: Roadsters' routine rows,
             * where the data-word proof may run beside a rule bit; its record
             * counts as one through the proof pass, as a start row's. */
            && !(routine=(rules&KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF) &&
                 (rules&~KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF) &&
                 kui_vmu_native_heap_restart_routine(image,n,r->driver.image_sha256,&r->heap,&r->call))
#endif
            :
#else
       (r->heap.initializer_slot?!kui_vmu_native_heap_call_discover(image,n,&r->heap,&r->call):
#endif
        !kui_vmu_native_heap_fixed_plan(image,n,r->driver.image_sha256,&r->heap,&r->call,NULL))
#if KUI_VMU_NATIVE_HEAP_REVIEWED
       )
#endif
       ||
#if KUI_NATIVE_PD107
       /* syMalloc 1.01's release sits at 2 mod 4 (pd 1.07 spec 3.4) and
        * saves its mask in R5, as 2.01's. */
       (r->heap.initializer&3u) || (r->heap.release&3u)!=KUI_VMU_NATIVE_HEAP_RELEASE_PHASE(r->heap.family) ||
       !release_window(image,n,load,r->heap.release
           HEAP_V201_ARG(KUI_VMU_NATIVE_HEAP_IS_V201(r->heap.family) ||
                         KUI_VMU_NATIVE_HEAP_IS_V101(r->heap.family)?0x6503u:0x6703u))) return false;
#else
       ((r->heap.initializer|r->heap.release)&3u) ||
       !release_window(image,n,load,r->heap.release
           HEAP_V201_ARG(KUI_VMU_NATIVE_HEAP_IS_V201(r->heap.family)?0x6503u:0x6703u))) return false;
#endif
    if(r->driver.family==KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1 &&
       !kui_vmu_native_early_p2_calls_valid(image,n,&r->driver,r->call.call,r->layout.initializer_call)) return false;
#if defined(KUI_NATIVE_EARLY_P2_FORM2) && KUI_NATIVE_EARLY_P2_FORM2
    if(r->driver.family==KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1 && r->call.load==r->call.call-2u &&
       !early_p2_form2_call_valid(image,n,r)) return false;
#endif
    const struct kui_vmu_native_patch_window windows[]={
        {r->driver.submit,12u},{r->heap.initializer,12u},{r->heap.release,20u}};
#if KUI_NATIVE_EXIT_RULES
    /* Today's check first, unchanged. Only where it fails, and only with a
     * rule bit, the second pass. A program whose controller start-up is the
     * deferred form gets none: a stage replays its record by running today's
     * check again, and would stop the launch after the bootstrap. */
#if KUI_NATIVE_PD202_DISCOVERY
    /* The pd 2.02 driver's own exit pair (rule 26), beside another rule bit
     * and for that driver alone: no reader's capability names it. */
    if(kui_vmu_native_pd202(r->driver.family) && (rules&~KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF))
        rules|=KUI_VMU_NATIVE_EXIT_RULE_BIT(KUI_VMU_NATIVE_EXIT_PD202_PAIR);
#endif
    const uint32_t bits=rules&~KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF;
#if defined(KUI_NATIVE_HEAP_RESTART_DIRECT) && KUI_NATIVE_HEAP_RESTART_DIRECT
    if(routine && proof) *proof=true;
#endif
    if((reviewed || row) && proof) *proof=true;
    if(kui_vmu_native_exit_discover_guarded(image,n,load,windows,3u,&r->exits)) return schema(r);
    if(!bits || kui_vmu_native_deferred_maple_startup(r->driver.family,r->call.call,r->layout.initializer_call))
        return false;
    if(kui_vmu_native_exit_discover_rules(image,n,load,windows,3u,bits,&r->exits)) return schema(r);
    /* The data-word proof pass (docs/cdda-data-word-proof.md), only where
     * both passes refused and only when asked: the same two checks with the
     * literal island proof in every interior scan, first with no rule. */
    if(!(rules&KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF) ||
       (!kui_vmu_native_exit_discover_proof(image,n,load,windows,3u,0u,&r->exits) &&
        !kui_vmu_native_exit_discover_proof(image,n,load,windows,3u,bits,&r->exits)
#if KUI_NATIVE_ISLAND_PAIR
        && !kui_vmu_native_exit_discover_pair(image,n,load,windows,3u,bits,r->driver.image_sha256,&r->exits)
#endif
        ))
#if defined(KUI_NATIVE_EXIT_LEFTOVER) && KUI_NATIVE_EXIT_LEFTOVER
        /* Last of all, so that no other program's answer can change: Sydney
         * 2000's second start-up routine, which nothing leads to. */
        return kui_vmu_native_exit_discover_leftover(image,n,load,windows,3u,&r->exits) && schema(r);
#else
        return false;
#endif
    if(!schema(r)) return false;
    if(proof) *proof=true;
    return true;
#else
    return kui_vmu_native_exit_discover_guarded(image,n,load,windows,3u,&r->exits) && schema(r);
#endif
}
#if !KUI_ON_CONSOLE || KUI_GUI_DIGEST_REUSE
static bool build(const void *image,size_t n,uint32_t load,void *wire,size_t wire_bytes,
    struct kui_vmu_native_resolution *out,const struct kui_sha256_prefix *source
    EXIT_RULES_ARG(uint32_t rules) EXIT_RULES_ARG(bool *proof) LAYOUT_RULE_ARG(uint32_t *layout_rule)
    HEAP_V201_ARG(bool heap_v201)) {
#else
bool kui_vmu_native_resolution_cache_build(const void *image,size_t n,uint32_t load,
    void *wire,size_t wire_bytes,struct kui_vmu_native_resolution *out) {
#endif
    if(!image_valid(image,n,load) || wire_bytes!=KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES ||
       !object(wire,wire_bytes) || overlap(image,n,wire,wire_bytes) ||
       (out && (!object(out,sizeof(*out)) || overlap(out,sizeof(*out),image,n) ||
        overlap(out,sizeof(*out),wire,wire_bytes)))) return false;
    struct kui_vmu_native_resolution fresh;
#if KUI_NATIVE_EXIT_RULES
    bool through=false;
    if(proof) *proof=false;
#endif
#if KUI_NATIVE_LAYOUT_RULES
    uint32_t applied=0u;
    if(layout_rule) *layout_rule=0u;
#endif
    if(!discover(image,n,load,&fresh GUI_DIGEST_ARG(source) EXIT_RULES_ARG(rules) EXIT_RULES_ARG(&through)
                 LAYOUT_RULE_ARG(layout_rule?&applied:NULL) HEAP_V201_ARG(heap_v201)) ||
       !kui_vmu_native_resolution_cache_encode(&fresh,wire,wire_bytes)) return false;
#if KUI_NATIVE_EXIT_RULES
    if(proof) *proof=through;
#endif
#if KUI_NATIVE_LAYOUT_RULES
    if(layout_rule) *layout_rule=applied;
#endif
    if(out) *out=fresh;
    return true;
}
#if !KUI_ON_CONSOLE || KUI_GUI_DIGEST_REUSE
bool kui_vmu_native_resolution_cache_build(const void *image,size_t n,uint32_t load,
    void *wire,size_t wire_bytes,struct kui_vmu_native_resolution *out) {
    return build(image,n,load,wire,wire_bytes,out,NULL EXIT_RULES_ARG(0u) EXIT_RULES_ARG(NULL) LAYOUT_RULE_ARG(NULL)
                 HEAP_V201_ARG(false));
}
#if KUI_NATIVE_EXIT_RULES
bool kui_vmu_native_resolution_cache_build_prefixed(const void *image,size_t n,uint32_t load,
    void *wire,size_t wire_bytes,struct kui_vmu_native_resolution *out,const struct kui_sha256_prefix *source) {
    return kui_vmu_native_resolution_cache_build_rules(image,n,load,wire,wire_bytes,out,source,0u);
}
bool kui_vmu_native_resolution_cache_build_rules(const void *image,size_t n,uint32_t load,
    void *wire,size_t wire_bytes,struct kui_vmu_native_resolution *out,const struct kui_sha256_prefix *source,
    uint32_t rules) {
    return kui_vmu_native_resolution_cache_build_proof(image,n,load,wire,wire_bytes,out,source,
        rules&~KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF,NULL);
}
#if KUI_NATIVE_LAYOUT_RULES
bool kui_vmu_native_resolution_cache_build_proof(const void *image,size_t n,uint32_t load,
    void *wire,size_t wire_bytes,struct kui_vmu_native_resolution *out,const struct kui_sha256_prefix *source,
    uint32_t rules,bool *proof) {
    return kui_vmu_native_resolution_cache_build_layout(image,n,load,wire,wire_bytes,out,source,rules,proof,NULL);
}
#if KUI_NATIVE_HEAP_V201
bool kui_vmu_native_resolution_cache_build_layout(const void *image,size_t n,uint32_t load,
    void *wire,size_t wire_bytes,struct kui_vmu_native_resolution *out,const struct kui_sha256_prefix *source,
    uint32_t rules,bool *proof,uint32_t *layout_rule) {
    return kui_vmu_native_resolution_cache_build_heap(image,n,load,wire,wire_bytes,out,source,rules,proof,
        layout_rule,false);
}
bool kui_vmu_native_resolution_cache_build_heap(const void *image,size_t n,uint32_t load,
    void *wire,size_t wire_bytes,struct kui_vmu_native_resolution *out,const struct kui_sha256_prefix *source,
    uint32_t rules,bool *proof,uint32_t *layout_rule,bool heap_v201) {
#else
bool kui_vmu_native_resolution_cache_build_layout(const void *image,size_t n,uint32_t load,
    void *wire,size_t wire_bytes,struct kui_vmu_native_resolution *out,const struct kui_sha256_prefix *source,
    uint32_t rules,bool *proof,uint32_t *layout_rule) {
#endif
    if(layout_rule) *layout_rule=0u;
#else
bool kui_vmu_native_resolution_cache_build_proof(const void *image,size_t n,uint32_t load,
    void *wire,size_t wire_bytes,struct kui_vmu_native_resolution *out,const struct kui_sha256_prefix *source,
    uint32_t rules,bool *proof) {
#endif
    if(proof) *proof=false;
#else
bool kui_vmu_native_resolution_cache_build_prefixed(const void *image,size_t n,uint32_t load,
    void *wire,size_t wire_bytes,struct kui_vmu_native_resolution *out,const struct kui_sha256_prefix *source) {
#endif
    if(!source || source->source!=image || n>source->bytes ||
       !image_valid(image,source->bytes,load) || overlap(wire,wire_bytes,image,source->bytes) ||
       overlap(wire,wire_bytes,source,sizeof(*source)) ||
       (out && (overlap(out,sizeof(*out),image,source->bytes) ||
                overlap(out,sizeof(*out),source,sizeof(*source)))))return false;
    if(source->marks) {
        if(source->count!=source->bytes/KUI_SHA256_PREFIX_STRIDE+1u)return false;
        size_t marks_bytes=source->count*sizeof(*source->marks);
        if(overlap(wire,wire_bytes,source->marks,marks_bytes) ||
           (out && overlap(out,sizeof(*out),source->marks,marks_bytes)))return false;
    } else if(source->count)return false;
    return build(image,n,load,wire,wire_bytes,out,source EXIT_RULES_ARG(rules) EXIT_RULES_ARG(proof)
                 LAYOUT_RULE_ARG(layout_rule) HEAP_V201_ARG(BUILD_HEAP_V201));
}
#endif
static bool replay_arguments(const void *image,size_t n,uint32_t load,const void *wire,size_t wire_bytes,
    struct kui_vmu_native_resolution *out) {
    return image_valid(image,n,load) && wire_bytes==KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES &&
        object(wire,wire_bytes) && object(out,sizeof(*out)) &&
        !overlap(image,n,out,sizeof(*out)) && !overlap(wire,wire_bytes,out,sizeof(*out));
}
static bool replay_sdk_roles(const void *image,size_t n,const struct kui_vmu_native_resolution *r) {
    if(r->exits.family==KUI_VMU_NATIVE_EXIT_EARLY_FIRMWARE_LITERAL_POOL) {
        if(!kui_vmu_native_exit_literal_pool_valid(image,n,&r->exits))return false;
    } else if(kui_vmu_native_deferred_maple_startup(r->driver.family,r->call.call,r->layout.initializer_call)) {
        /* A different SDK can pair this controller startup with older exits.
         * Prove that combination independently before accepting its entries.
         * The known pair above uses the bounded literal-pool replay. */
        struct kui_vmu_native_exit exits;
        const struct kui_vmu_native_patch_window windows[]={
            {r->driver.submit,12u},{r->heap.initializer,12u},{r->heap.release,20u}};
        if(!kui_vmu_native_exit_discover_guarded(image,n,r->driver.load_address,windows,3u,&exits) ||
           memcmp(&exits,&r->exits,sizeof(exits)))return false;
    }
#if defined(KUI_NATIVE_VIVA_START) && KUI_NATIVE_VIVA_START
    /* After the wire binding, expected pin and fresh image digest. This
     * JSR saves the initializer in R13 across two calls. Check its actual
     * load, JSR/delay and slot instead of treating it as a BSR wrapper. */
    if(kui_native_viva_start(r)) {
        const uint8_t *p=image;
        return get32(p+0xa1480u)==0x2118dd57u && get32(p+0xa14d0u)==0x74204d0bu &&
            get32(p+0xa15e0u)==0x8c036b4cu;
    }
#endif
    if(r->driver.family!=KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1 &&
       !kui_vmu_native_heap_call_is_tail(&r->heap,&r->call))return true;
    if(r->driver.family==KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1 &&
       !kui_vmu_native_early_p2_calls_valid(image,n,&r->driver,r->call.call,r->layout.initializer_call))return false;
#if defined(KUI_NATIVE_RALLY_LOCK) && KUI_NATIVE_RALLY_LOCK
    /* Schema bound the whole row, an arena's; its call sites were just read
     * again. There is no allocator call to find. */
    if(kui_native_rally_start(&r->driver))return true;
#endif
#if defined(KUI_NATIVE_EARLY_P2_FORM2) && KUI_NATIVE_EARLY_P2_FORM2
    if(r->driver.family==KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1 && r->call.load==r->call.call-2u)
        return early_p2_form2_call_valid(image,n,r);
#endif
#if defined(KUI_NATIVE_EARLY_P2_FORM3) && KUI_NATIVE_EARLY_P2_FORM3
    /* Schema checked this exact pool and call against the reviewed prefix.
     * The immutable call-site check above also checked the original slots.
     * These reviewed start rows have no ordinary discoverable heap call. */
    if(r->driver.family==KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1 && kui_native_split_start(&r->driver))
        return true;
#endif
    struct kui_vmu_native_heap_call call;
    return kui_vmu_native_heap_call_discover(image,n,&r->heap,&call) && !memcmp(&call,&r->call,sizeof(call));
}
bool kui_vmu_native_resolution_cache_replay(const void *image,size_t n,uint32_t load,
    const void *wire,size_t wire_bytes,const uint8_t expected[32],struct kui_vmu_native_resolution *out) {
    if(!replay_arguments(image,n,load,wire,wire_bytes,out) || !object(expected,32u) ||
       overlap(expected,32u,wire,wire_bytes) || overlap(expected,32u,image,n) ||
       overlap(expected,32u,out,sizeof(*out))) return false;
    struct kui_vmu_native_resolution decoded;uint8_t digest[32];
    if(!decode(wire,wire_bytes,&decoded,digest) || memcmp(digest,expected,32u) ||
       decoded.driver.image_bytes!=n || decoded.driver.load_address!=load) return false;
    hash(image,n,digest);
    if(memcmp(digest,decoded.driver.image_sha256,32u)) return false;
    if(!replay_sdk_roles(image,n,&decoded))return false;
    *out=decoded;return true;
}
/* The ordinary console stage/worker translation units retain precisely
 * their old function set and static call counts. Only the GUI opts in. */
#if !KUI_ON_CONSOLE || KUI_GUI_DIGEST_REUSE
bool kui_vmu_native_resolution_cache_replay_hashed(const void *image,size_t n,uint32_t load,
    const void *wire,size_t wire_bytes,const uint8_t expected[32],
    const uint8_t fresh_image_digest[32],struct kui_vmu_native_resolution *out) {
    if(!replay_arguments(image,n,load,wire,wire_bytes,out) || !object(expected,32u) ||
       overlap(expected,32u,wire,wire_bytes) || overlap(expected,32u,image,n) ||
       overlap(expected,32u,out,sizeof(*out)) || !object(fresh_image_digest,32u) ||
       overlap(fresh_image_digest,32u,image,n) || overlap(fresh_image_digest,32u,wire,wire_bytes) ||
       overlap(fresh_image_digest,32u,expected,32u) || overlap(fresh_image_digest,32u,out,sizeof(*out))) return false;
    struct kui_vmu_native_resolution decoded;uint8_t digest[32];
    if(!decode(wire,wire_bytes,&decoded,digest) || memcmp(digest,expected,32u) ||
       decoded.driver.image_bytes!=n || decoded.driver.load_address!=load ||
       memcmp(fresh_image_digest,decoded.driver.image_sha256,32u)) return false;
    if(!replay_sdk_roles(image,n,&decoded))return false;
    *out=decoded;return true;
}
#endif
bool kui_vmu_native_resolution_cache_validate_untrusted(const void *image,size_t n,uint32_t load,
    const void *wire,size_t wire_bytes,struct kui_vmu_native_resolution *out) {
    if(!replay_arguments(image,n,load,wire,wire_bytes,out)) return false;
    struct kui_vmu_native_resolution decoded,fresh;uint8_t digest[32];
    if(!decode(wire,wire_bytes,&decoded,digest) || decoded.driver.image_bytes!=n ||
       decoded.driver.load_address!=load || !discover(image,n,load,&fresh GUI_DIGEST_ARG(NULL) EXIT_RULES_ARG(0u) EXIT_RULES_ARG(NULL)
       LAYOUT_RULE_ARG(NULL) HEAP_V201_ARG(false))) return false;
    uint8_t canonical[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES];
    if(!kui_vmu_native_resolution_cache_encode(&fresh,canonical,sizeof(canonical)) ||
       memcmp(canonical,wire,sizeof(canonical))) return false;
    *out=fresh;return true;
}
