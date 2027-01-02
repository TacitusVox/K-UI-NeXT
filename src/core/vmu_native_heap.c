/* SPDX-License-Identifier: GPL-3.0-only */
#if defined(KUI_NATIVE_V8J) && KUI_NATIVE_V8J
#include "kui/native_v8j.h"
#endif
#include "kui/vmu_native_heap.h"
#if defined(KUI_NATIVE_POOL_BUFFERS) && KUI_NATIVE_POOL_BUFFERS
#include "kui/native_pool_buffers.h"
#endif
#if defined(KUI_NATIVE_VPOINT) && KUI_NATIVE_VPOINT
#include "kui/native_vpoint.h"
#endif
#include "kui/native_lake13.h"
#include "kui/native_scan_index.h"
#include <string.h>
#if defined(KUI_NATIVE_ZERO_TAIL) && KUI_NATIVE_ZERO_TAIL
#include "kui/hash.h"
#include "kui/vmu_native_program.h"
#endif
#if defined(KUI_NATIVE_ZERO_TAIL_MARKS) && KUI_NATIVE_ZERO_TAIL_MARKS && \
    !(defined(KUI_NATIVE_ZERO_TAIL) && KUI_NATIVE_ZERO_TAIL)
#error "S2 takes a zero-tail row's prefix SHA-256 from the marks (docs/cdda-s2-prefix-sha-spec.md 3.2)"
#endif

#if defined(KUI_NATIVE_ZERO_TAIL_STORE) && KUI_NATIVE_ZERO_TAIL_STORE && !(defined(KUI_NATIVE_ZERO_TAIL) && KUI_NATIVE_ZERO_TAIL)
#error "Stored zero-tail records require the zero-tail rows"
#endif
#ifndef KUI_NATIVE_TWIN_START
#define KUI_NATIVE_TWIN_START 0
#endif
#if KUI_NATIVE_TWIN_START && !(KUI_VMU_NATIVE_HEAP_REVIEWED && \
    defined(KUI_NATIVE_HEAP_RESTART_CALL) && KUI_NATIVE_HEAP_RESTART_CALL)
#error "twin start-up rows use the reviewed call-row checks"
#endif

struct heap_word {uint16_t offset,value;};
/* Sparse authored contracts for the reviewed dispatch-table tail32 variant.
 * The initializer's PC-relative pointer loads are decoded independently. */
static const struct heap_word heap_words[]={
    {0,0x2fe6},{2,0x6e53},{4,0x741f},{0xa,0xe5e0},{0xc,0x2459},
    {0x12,0x2e59},{0x16,0x2342},{0x18,0x2242},{0x1e,0x21e2},
    {0x24,0x2242},{0x26,0x2432},{0x30,0x4e09},{0x32,0x4e09},
    {0x36,0x4e01},{0x3a,0x1de1},{0x3e,0x7420},
    {0x48,0x2448},{0x4a,0x8f03},{0x4c,0x6652},{0x50,0xa001},
    {0x52,0x2522},{0x54,0x2542},{0x56,0x000b},
    {0xe2,0x2fe6},{0xe4,0x7ffc},{0xe6,0x0002},
    {0xfe,0x751f},{0x104,0x4509},{0x106,0x4509},{0x10c,0x4501},
    {0x110,0x7501},{0x114,0x3252},
    {0x144,0x3158},{0x148,0x4308},{0x14a,0x4308},{0x14c,0x1411},
    {0x14e,0x4300},{0x150,0x343c},{0x152,0x1451},{0x16a,0x7020},
    {0x1b0,0x0002},{0x1b4,0x4009},{0x1b6,0x4009},{0x1b8,0xc90f},
    {0x1c0,0xcbf0},{0x1c2,0x400e},{0x1c4,0x2448},{0x1cc,0x75e0}
};
/* Direct syMalloc1.35 initializer. The branch tail-calls its own release;
 * pointer literals are decoded below, never supplied by a synthetic table. */
static const struct heap_word direct_words[]={
    {0x00,0x741f},{0x04,0xe6e0},{0x08,0x2469},{0x0c,0x2569},{0x0e,0x2fe6},
    {0x10,0x2742},{0x12,0x2342},{0x18,0x2252},{0x1a,0xe200},{0x1c,0x4509},
    {0x1e,0x6143},{0x20,0x4509},{0x22,0x2342},{0x24,0x2412},{0x26,0x4501},
    {0x28,0x1421},{0x2a,0x6e72},{0x2c,0x64e3},{0x2e,0x7420},
    {0x30,0x1e51},{0x32,0xa095},{0x34,0x6ef6}
};
#if KUI_NATIVE_STAGE_FAST_SCAN
#include "kui/native_scan_bytes.h"
#define h16 kui_native_scan_le16
#define h32 kui_native_scan_le32
#else
static uint16_t h16(const uint8_t *p) {return (uint16_t)(p[0]|(uint16_t)p[1]<<8);}
static uint32_t h32(const uint8_t *p) {return (uint32_t)h16(p)|(uint32_t)h16(p+2)<<16;}
#endif
static uint32_t phys(uint32_t a) {return a&0x1fffffffu;}
static bool span(uint32_t a,uint32_t n) {
    uint32_t area=a&0xe0000000u,p=phys(a);
    return (area==0u || area==0x80000000u || area==0xa0000000u) &&
        p>=0x0c000000u && p<0x0d000000u && n<=0x0d000000u-p;
}
static bool overlaps(uintptr_t a,size_t an,uintptr_t b,size_t bn) {
    if(an>UINTPTR_MAX-a || bn>UINTPTR_MAX-b) return true;
    if(a<b+bn && b<a+an) return true;
#if UINTPTR_MAX > UINT32_MAX
    if(a>UINT32_MAX || b>UINT32_MAX) return false;
#endif
    return an<=UINT32_MAX && bn<=UINT32_MAX && span((uint32_t)a,(uint32_t)an) &&
        span((uint32_t)b,(uint32_t)bn) && phys((uint32_t)a)<phys((uint32_t)b)+bn &&
        phys((uint32_t)b)<phys((uint32_t)a)+an;
}
static bool index(uint32_t a,uint32_t base,size_t n,size_t need,size_t *at) {
    uint32_t p=phys(a),b=phys(base);
    if((a&3u) || !span(a,4u) || p<b || p-b>n || need>n-(p-b)) return false;
    *at=p-b;return true;
}
static bool literal(const uint8_t *p,size_t n,uint32_t base,size_t at,
    unsigned reg,uint32_t *value) {
    if(at>n || n-at<2u) return false;
    uint16_t op=h16(p+at);
    if((op&0xff00u)!=(0xd000u|(reg<<8))) return false;
    uint32_t address=((base+(uint32_t)at+4u)&~3u)+4u*(op&255u);
    size_t slot;if(!index(address,base,n,4u,&slot)) return false;
    *value=h32(p+slot);return true;
}
struct heap_shape {int16_t extent,allocate,release,initializer_mask;};
#if KUI_NATIVE_PD107
/* Row 4, syMalloc 1.01 (docs/cdda-early-sdk-pd107-spec.md 3.4): the whole
 * module (0x268), allocate at +0xAA, release at +0x166 (2 mod 4) and a
 * 4-aligned initializer. Like 1.35 it has no dispatch cell or table.
 * KUI_NATIVE_PD107 requires KUI_NATIVE_HEAP_V201 (vmu_native_discovery.h). */
#define HEAP_LAYOUT_LIMIT 3u
static const struct heap_shape heap_shapes[4]={
    {0x1d0u,0xe2u,0x1b0u,1u},{0x268u,0xaeu,0x160u,3u},{0x270u,0xe4u,0x1b0u,3u},
    {0x268u,0xaau,0x166u,3u}
};
#elif KUI_NATIVE_HEAP_V201
/* Row 3, syMalloc2.01: the whole module through release's two literals,
 * allocate at +0xE4, and a 4-aligned initializer. Its table, dispatch cell
 * and cells are the dispatch layout's. */
#define HEAP_LAYOUT_LIMIT 2u
static const struct heap_shape heap_shapes[3]={
    {0x1d0u,0xe2u,0x1b0u,1u},{0x268u,0xaeu,0x160u,3u},{0x270u,0xe4u,0x1b0u,3u}
};
#else
#define HEAP_LAYOUT_LIMIT 1u
static const struct heap_shape heap_shapes[2]={
    {0x1d0u,0xe2u,0x1b0u,1u},{0x268u,0xaeu,0x160u,3u}
};
#endif
static bool metadata(const struct kui_vmu_native_heap *h) {
    if(!h || h->layout-1u>HEAP_LAYOUT_LIMIT || h->family+1u!=2u*h->layout) return false;
    const struct heap_shape *shape=&heap_shapes[h->layout-1u];
#if KUI_NATIVE_PD107
    bool direct=h->layout==KUI_VMU_NATIVE_HEAP_DIRECT || h->layout==KUI_VMU_NATIVE_HEAP_LAYOUT_V101;
#else
    bool direct=h->layout==KUI_VMU_NATIVE_HEAP_DIRECT;
#endif
    if(h->version!=KUI_VMU_NATIVE_HEAP_VERSION || h->bytes!=sizeof(*h) ||
       h->image_bytes<(uint32_t)shape->extent || h->image_bytes>0xc00000u || (h->load&3u) ||
       !span(h->load,h->image_bytes) || !span(h->sentinel,0x30u) ||
       (h->sentinel&3u) || (h->initializer&shape->initializer_mask) ||
       h->initializer-h->load>h->image_bytes-shape->extent) return false;
    size_t at;
    /* The admitted image span and bounded initializer offset already prove
     * its complete code extent fits RAM. index independently includes the
     * dispatch table's alias, alignment and complete in-image span. */
    if((direct?(h->dispatch_cell || h->dispatch_table):
           !index(h->dispatch_table,h->load,h->image_bytes,8u,&at)) ||
       (h->initializer_slot &&
        (!index(h->initializer_slot,h->load,h->image_bytes,4u,&at) ||
         !span(h->initializer_target,2u) || phys(h->initializer_target)!=phys(h->initializer))) ||
       (!h->initializer_slot && h->initializer_target)) return false;
    return h->cursor_cell==h->sentinel+0x20u && h->begin_cell==h->sentinel+0x24u &&
        h->bytes_cell==h->sentinel+0x28u && h->begin_copy_cell==h->sentinel+0x2cu &&
        (direct || (h->dispatch_cell==h->sentinel-4u && phys(h->sentinel)>UINT32_C(0x0c000000))) &&
        phys(h->allocate)==phys(h->initializer)+shape->allocate &&
        phys(h->release)==phys(h->initializer)+shape->release &&
        span(h->allocate,2u) && span(h->release,2u);
}
bool kui_vmu_native_heap_metadata_valid(const struct kui_vmu_native_heap *h) {return metadata(h);}
static bool candidate(const uint8_t *p,size_t n,uint32_t base,size_t at,
    struct kui_vmu_native_heap *h) {
    if(n-at<0x1d0u) return false;
    for(unsigned i=0;i<sizeof(heap_words)/sizeof(heap_words[0]);i++)
        if(h16(p+at+heap_words[i].offset)!=heap_words[i].value) return false;
    uint32_t cursor2,begin2;
    if(!literal(p,n,base,at+6u,2u,&h->begin_copy_cell) ||
       !literal(p,n,base,at+8u,3u,&h->begin_cell) ||
       !literal(p,n,base,at+0xeu,1u,&h->bytes_cell) ||
       !literal(p,n,base,at+0x1au,4u,&h->sentinel) ||
       !literal(p,n,base,at+0x1cu,2u,&h->cursor_cell) ||
       !literal(p,n,base,at+0x2eu,2u,&begin2) || begin2!=h->begin_cell ||
       !literal(p,n,base,at+0x46u,5u,&h->dispatch_cell) ||
       !literal(p,n,base,at+0x4eu,2u,&h->dispatch_table) ||
       !literal(p,n,base,at+0xfau,14u,&cursor2) || cursor2!=h->cursor_cell) return false;
    size_t table;if(!index(h->dispatch_table,base,n,8u,&table)) return false;
    h->allocate=h32(p+table);h->release=h32(p+table+4u);
    h->version=KUI_VMU_NATIVE_HEAP_VERSION;h->bytes=sizeof(*h);
    h->family=KUI_VMU_NATIVE_HEAP_TAIL32;h->layout=KUI_VMU_NATIVE_HEAP_DISPATCH2;
    h->image_bytes=(uint32_t)n;h->load=base;h->initializer=base+(uint32_t)at;
    return metadata(h);
}
struct heap_image {const uint8_t *bytes;size_t count;uint32_t base;};
static bool image_word(void *context,uint32_t address,uint32_t *out) {
    const struct heap_image *image=context;size_t at;
    if(!index(address,image->base,image->count,4u,&at)) return false;
    *out=h32(image->bytes+at);return true;
}
static bool direct_candidate(const uint8_t *p,size_t n,uint32_t base,size_t at,
    struct kui_vmu_native_heap *h) {
    if((at&3u) || n-at<0x268u) return false;
    for(unsigned i=0;i<sizeof(direct_words)/sizeof(direct_words[0]);i++)
        if(h16(p+at+direct_words[i].offset)!=direct_words[i].value) return false;
    if(!literal(p,n,base,at+2u,3u,&h->begin_copy_cell) ||
       !literal(p,n,base,at+6u,7u,&h->begin_cell) ||
       !literal(p,n,base,at+0xau,2u,&h->bytes_cell) ||
       !literal(p,n,base,at+0x14u,4u,&h->sentinel) ||
       !literal(p,n,base,at+0x16u,3u,&h->cursor_cell)) return false;
    h->version=KUI_VMU_NATIVE_HEAP_VERSION;h->bytes=sizeof(*h);
    h->family=KUI_VMU_NATIVE_HEAP_DIRECT32;h->layout=KUI_VMU_NATIVE_HEAP_DIRECT;
    h->image_bytes=(uint32_t)n;h->load=base;h->initializer=base+(uint32_t)at;
    h->allocate=h->initializer+0xaeu;h->release=h->initializer+0x160u;
    struct heap_image image={p,n,base};
    return metadata(h) && kui_vmu_native_heap_bottom_code_valid(h,image_word,&image);
}
#if KUI_VMU_NATIVE_HEAP_REVIEWED
#define REVIEWED_SKIP_PARAM ,uint32_t skip
#define REVIEWED_SKIP(x) ,x
#else
#define REVIEWED_SKIP_PARAM
#define REVIEWED_SKIP(x)
#endif
static int call_discover(const void *,size_t,const struct kui_vmu_native_heap *,
    struct kui_vmu_native_heap_call * REVIEWED_SKIP_PARAM);
enum kui_vmu_native_heap_result kui_vmu_native_heap_discover(
    const void *image,size_t n,uint32_t base,struct kui_vmu_native_heap *out) {
    if(!out || overlaps((uintptr_t)image,n,(uintptr_t)out,sizeof(*out)))
        return KUI_VMU_NATIVE_HEAP_INVALID;
    memset(out,0,sizeof(*out));
    if(!image || n<2u || n>0xc00000u || n>UINTPTR_MAX-(uintptr_t)image ||
       (base&3u) || !span(base,(uint32_t)n)) return KUI_VMU_NATIVE_HEAP_INVALID;
    const uint8_t *p=image;struct kui_vmu_native_heap found={0};unsigned count=0;
    KUI_SCAN_FOR(size_t,at,0,at<n && n-at>=0x1d0u,2u,KUI_SCAN_2FE6|KUI_SCAN_741F,p,n,h16(p+at)==0x2fe6u || h16(p+at)==0x741fu) {
        /* Most halfwords cannot start either allocator. Keep that cheap gate
         * ahead of the candidate's scratch initialization: the cold stage's
         * freestanding memset otherwise clears 72 bytes at every offset. */
        uint16_t op=h16(p+at);
        bool dispatch=op==0x2fe6u && h16(p+at+2u)==0x6e53u;
        if(!dispatch && op!=0x741fu) continue;
        struct kui_vmu_native_heap h={0};
        if(dispatch) {
            if(!candidate(p,n,base,at,&h)) continue;
        } else {
            if(!direct_candidate(p,n,base,at,&h)) continue;
        }
        if(++count>1u) return KUI_VMU_NATIVE_HEAP_AMBIGUOUS;
        found=h;
    }
    if(!count) return KUI_VMU_NATIVE_HEAP_NONE;
    /* An SDK export table can retain the initializer address in addition to
     * its actual startup literal. Raw pointer multiplicity alone must not
     * choose a slot: require one and only one complete immutable argument /
     * call proof among the bounded candidates. Reinitialization by any entry
     * remains intercepted independently once the worker owns its lease. */
    enum {REFERENCE_LIMIT=8};
    uint32_t slots[REFERENCE_LIMIT],targets[REFERENCE_LIMIT];unsigned references=0;
    KUI_SCAN_FOR(size_t,at,0,at<n && n-at>=4u,4u,KUI_SCAN_WORD,p,n,span(h32(p+at),2u)) {
        uint32_t value=h32(p+at);
        if(span(value,2u) && phys(value)==phys(found.initializer)) {
            if(references==REFERENCE_LIMIT) return KUI_VMU_NATIVE_HEAP_AMBIGUOUS;
            slots[references]=base+(uint32_t)at;targets[references++]=value;
        }
    }
    if(references==1u) {
        found.initializer_slot=slots[0];found.initializer_target=targets[0];
    } else if(references>1u) {
        unsigned calls=0u;struct kui_vmu_native_heap chosen={0};
        for(unsigned i=0;i<references;i++) {
            struct kui_vmu_native_heap trial=found;struct kui_vmu_native_heap_call call;
            trial.initializer_slot=slots[i];trial.initializer_target=targets[i];
            int result=call_discover(image,n,&trial,&call REVIEWED_SKIP(0u));
            if(result<0) return KUI_VMU_NATIVE_HEAP_AMBIGUOUS;
            if(!result) continue;
            if(++calls>1u) return KUI_VMU_NATIVE_HEAP_AMBIGUOUS;
            chosen=trial;
        }
        if(calls!=1u) return KUI_VMU_NATIVE_HEAP_AMBIGUOUS;
        found=chosen;
    }
    *out=found;return KUI_VMU_NATIVE_HEAP_FOUND;
}
#if KUI_VMU_NATIVE_HEAP_REVIEWED && KUI_NATIVE_HEAP_V201
/* syMalloc2.01 (docs/cdda-e1-allocator-spec.md 3.4): K-UI's scan only, run
 * when asked and where the plain scan found no allocator. Its initializer
 * (36 words) and set-table helper (10 words) are fixed in all 59 programs;
 * their literal loads name the cells, decoded here. Allocate's own cursor
 * load names the same cell; the table's first two entries are allocate and
 * release; then the whole module against the 2.01 code tables. */
static const uint16_t v201_initializer_words[46]={
    0x2fe6,0x6e53,0xd348,0x741f,0xd248,0xe5e0,0x2459,0xd148,0x2e59,0x4f22,0x2342,0x2242,
    0xd446,0xd247,0x21e2,0xe100,0x6343,0x2242,0x2432,0x1411,0xb00e,0x6413,0xd343,0x4e09,
    0xd23d,0x4e09,0x4e01,0x6422,0x14e1,0x6132,0x5011,0x400b,0x7420,0x4f26,0x000b,0x6ef6,
    0xd53c,0x2448,0x8f03,0x6652,0xd23b,0xa001,0x2522,0x2542,0x000b,0x6063
};
static bool v201_candidate(const uint8_t *p,size_t n,uint32_t base,size_t at,
    struct kui_vmu_native_heap *h) {
    if((at&3u) || n-at<0x270u) return false;
    for(unsigned i=0;i<46u;i++)
        if(h16(p+at+2u*i)!=v201_initializer_words[i]) return false;
    uint32_t begin2,dispatch2,cursor2;
    if(!literal(p,n,base,at+4u,3u,&h->begin_cell) ||
       !literal(p,n,base,at+8u,2u,&h->begin_copy_cell) ||
       !literal(p,n,base,at+0xeu,1u,&h->bytes_cell) ||
       !literal(p,n,base,at+0x18u,4u,&h->sentinel) ||
       !literal(p,n,base,at+0x1au,2u,&h->cursor_cell) ||
       !literal(p,n,base,at+0x2cu,3u,&h->dispatch_cell) ||
       !literal(p,n,base,at+0x30u,2u,&begin2) || begin2!=h->begin_cell ||
       !literal(p,n,base,at+0x48u,5u,&dispatch2) || dispatch2!=h->dispatch_cell ||
       !literal(p,n,base,at+0x50u,2u,&h->dispatch_table) ||
       !literal(p,n,base,at+0xfcu,14u,&cursor2) || cursor2!=h->cursor_cell) return false;
    size_t table;if(!index(h->dispatch_table,base,n,8u,&table)) return false;
    h->allocate=h32(p+table);h->release=h32(p+table+4u);
    h->version=KUI_VMU_NATIVE_HEAP_VERSION;h->bytes=sizeof(*h);
    h->family=KUI_VMU_NATIVE_HEAP_V201;h->layout=KUI_VMU_NATIVE_HEAP_LAYOUT_V201;
    h->image_bytes=(uint32_t)n;h->load=base;h->initializer=base+(uint32_t)at;
    struct heap_image image={p,n,base};
    return metadata(h) && kui_vmu_native_heap_bottom_code_valid(h,image_word,&image);
}
enum kui_vmu_native_heap_result kui_vmu_native_heap_discover_v201(
    const void *image,size_t n,uint32_t base,struct kui_vmu_native_heap *out) {
    if(!out || overlaps((uintptr_t)image,n,(uintptr_t)out,sizeof(*out)))
        return KUI_VMU_NATIVE_HEAP_INVALID;
    memset(out,0,sizeof(*out));
    if(!image || n<2u || n>0xc00000u || n>UINTPTR_MAX-(uintptr_t)image ||
       (base&3u) || !span(base,(uint32_t)n)) return KUI_VMU_NATIVE_HEAP_INVALID;
    const uint8_t *p=image;struct kui_vmu_native_heap found={0};unsigned count=0;
    KUI_SCAN_FOR(size_t,at,0,at<n && n-at>=0x270u,4u,KUI_SCAN_2FE6,p,n,h16(p+at)==0x2fe6u) {
        if(h16(p+at)!=0x2fe6u || h16(p+at+2u)!=0x6e53u || h16(p+at+4u)!=0xd348u) continue;
        struct kui_vmu_native_heap h={0};
        if(!v201_candidate(p,n,base,at,&h)) continue;
        if(++count>1u) return KUI_VMU_NATIVE_HEAP_AMBIGUOUS;
        found=h;
    }
    if(!count) return KUI_VMU_NATIVE_HEAP_NONE;
    /* The slot and the call as for the reviewed build (above). */
    enum {REFERENCE_LIMIT=8};
    uint32_t slots[REFERENCE_LIMIT],targets[REFERENCE_LIMIT];unsigned references=0;
    KUI_SCAN_FOR(size_t,at,0,at<n && n-at>=4u,4u,KUI_SCAN_WORD,p,n,span(h32(p+at),2u)) {
        uint32_t value=h32(p+at);
        if(span(value,2u) && phys(value)==phys(found.initializer)) {
            if(references==REFERENCE_LIMIT) return KUI_VMU_NATIVE_HEAP_AMBIGUOUS;
            slots[references]=base+(uint32_t)at;targets[references++]=value;
        }
    }
    if(references==1u) {
        found.initializer_slot=slots[0];found.initializer_target=targets[0];
    } else if(references>1u) {
        unsigned calls=0u;struct kui_vmu_native_heap chosen={0};
        for(unsigned i=0;i<references;i++) {
            struct kui_vmu_native_heap trial=found;struct kui_vmu_native_heap_call call;
            trial.initializer_slot=slots[i];trial.initializer_target=targets[i];
            int result=call_discover(image,n,&trial,&call,0u);
            if(result<0) return KUI_VMU_NATIVE_HEAP_AMBIGUOUS;
            if(!result) continue;
            if(++calls>1u) return KUI_VMU_NATIVE_HEAP_AMBIGUOUS;
            chosen=trial;
        }
        if(calls!=1u) return KUI_VMU_NATIVE_HEAP_AMBIGUOUS;
        found=chosen;
    }
    *out=found;return KUI_VMU_NATIVE_HEAP_FOUND;
}
#endif
/* Evaluate only a bounded immutable integer argument expression. All
 * memory reads must name immutable words inside the supplied executable;
 * unknown instructions, branch outcomes and caller state are never inferred. The
 * one admitted conditional form is a forward TST guard with known operands;
 * its destination cannot skip the target load or call. A failure spin is
 * never followed, and taken backward or unknown control flow refuses. The
 * eventual live initializer hook independently checks both arguments and PR.
 * This admits equivalent SDK startup expressions (BSS-tail or fixed arena),
 * rather than a title-specific instruction/register arrangement. */
static bool call_expression(const uint8_t *p,size_t n,const struct kui_vmu_native_heap *h,
    size_t begin,size_t target_load,size_t call,unsigned target,uint32_t *first,uint32_t *bytes) {
    uint32_t value[16]={0},known=0;bool condition=false,condition_known=false,target_loaded=false;
    /* Words this window itself stored at @(disp,R15). R15 never changes in
     * the window and no call precedes the target call, so a later load of
     * the same slot can only return the known value that was stored there. */
    uint32_t spill[16]={0},spilled=0;
    for(size_t at=begin;at<=call+2u;at+=2u) {
        if(at==call) {
            if(!target_loaded || !(known&(1u<<target)) || value[target]!=h->initializer_target) return false;
            continue;
        }
        uint16_t op=h16(p+at);unsigned r=(op>>8)&15u,m=(op>>4)&15u;
        uint32_t bit=1u<<r,other=1u<<m;
        if(op==0x0009u) continue;
        /* Argument evaluation cannot authorize changing the inherited stack.
         * Only the explicit displacement store below may name R15. */
        bool stack_store=(op&0xff00u)==0x1f00u || (op&0xff0fu)==0x2f02u;
        if(r==15u && !stack_store) return false;
        /* The installer replaces this literal with its low hook. Preserve
         * the transport itself, not just the original computed target: a
         * later mask/add could otherwise transform the replacement pointer. */
        if(at>target_load && at<call && r==target && (op&0xff00u)!=0x1f00u) return false;
        if((op&0xf000u)==0x9000u) {
            /* MOV.W @(disp,PC),Rn: a sign-extended immutable image halfword. */
            uint32_t pool=h->load+(uint32_t)at+4u+2u*(op&255u);size_t slot;
            if((target_loaded && r==target) || phys(pool)-phys(h->initializer_slot)<4u ||
               !index(pool&~3u,h->load,n,4u,&slot)) return false;
            slot+=pool&2u;
            value[r]=(uint32_t)(int32_t)(int16_t)h16(p+slot);known|=bit;
        } else if((op&0xf0f0u)==0x50f0u || (op&0xf0ffu)==0x60f2u) {
            /* MOV.L @(disp,R15),Rn or MOV.L @R15,Rn of a slot this window spilled. */
            unsigned disp=(op&0xf000u)==0x5000u?op&15u:0u;
            if((target_loaded && r==target) || !(spilled&(1u<<disp))) return false;
            value[r]=spill[disp];known|=bit;
        } else if((op&0xf000u)==0xd000u) {
            uint32_t pool=((h->load+(uint32_t)at+4u)&~3u)+4u*(op&255u);
            /* The selected word changes to the hook at installation. No
             * earlier/other read may feed arguments or a conditional from
             * its original value. Compare physical aliases as well. */
            if(at!=target_load && phys(pool)==phys(h->initializer_slot)) return false;
            if(!literal(p,n,h->load,at,r,&value[r])) return false;
            known|=bit;
            if(at==target_load) {
                if(r!=target || value[r]!=h->initializer_target) return false;
                target_loaded=true;
            }
        } else if((op&0xf000u)==0xe000u) {
            value[r]=(uint32_t)(int32_t)(int8_t)op;known|=bit;
        } else if((op&0xf000u)==0x7000u) {
            if(target_loaded && r==target) return false;
            if(!(known&bit)) return false;
            value[r]+=(uint32_t)(int32_t)(int8_t)op;
        } else if((op&0xf00fu)==0x6002u) {
            size_t slot;
            if((target_loaded && m==target) || !(known&other) ||
               phys(value[m])==phys(h->initializer_slot) ||
               !index(value[m],h->load,n,4u,&slot)) return false;
            value[r]=h32(p+slot);known|=bit;
        } else if((op&0xf00fu)==0x6003u) {
            if(target_loaded && m==target) return false;
            if(!(known&other)) return false;
            value[r]=value[m];known|=bit;
        } else if(stack_store) {
            /* Reviewed startup spills a computed boundary to its own stack.
             * MOV.L Rm,@R15 is exactly the zero-displacement encoding of
             * MOV.L Rm,@(0,R15); neither encoding changes R15. The same
             * known-source and no-replacement-target rules apply to both.
             * A later load accepts only a slot spilled earlier in this same
             * window, so the stack never supplies unknown or caller state. */
            if((target_loaded && m==target) || !(known&other)) return false;
            unsigned disp=(op&0xff00u)==0x1f00u?op&15u:0u;
            spill[disp]=value[m];spilled|=1u<<disp;
        } else if((op&0xf00fu)==0x2008u) {
            if(target_loaded && (r==target || m==target)) return false;
            if((known&(bit|other))!=(bit|other)) return false;
            condition=(value[r]&value[m])==0u;condition_known=true;
        } else if((op&0xff00u)==0x8900u || (op&0xff00u)==0x8b00u) {
            if(!condition_known || at>=target_load) return false;
            if(condition==((op&0xff00u)==0x8900u)) {
                int32_t delta=4+2*(int32_t)(int8_t)op;
                if(delta<=0 || (size_t)delta>target_load-at) return false;
                at+=(size_t)delta-2u;
            }
#if defined(KUI_NATIVE_PD107_DISCOVERY) && KUI_NATIVE_PD107_DISCOVERY
        } else if(KUI_VMU_NATIVE_HEAP_IS_V101(h->family) && (op&0xf00fu)==0x600bu) {
            /* NEG Rm,Rn (docs/cdda-early-sdk-pd107-spec.md 3.4): syMalloc
             * 1.01's start-up only, under the other two-register forms' rules. */
            if(target_loaded && (r==target || m==target)) return false;
            if(!(known&other)) return false;
            value[r]=0u-value[m];known|=bit;
#endif
        } else if((op&0xf00fu)==0x2009u || (op&0xf00fu)==0x200bu ||
                  (op&0xf00fu)==0x3008u || (op&0xf00fu)==0x300cu) {
            if(target_loaded && (r==target || m==target)) return false;
            if((known&(bit|other))!=(bit|other)) return false;
            if((op&0xf00fu)==0x2009u) value[r]&=value[m];
            else if((op&0xf00fu)==0x200bu) value[r]|=value[m];
            else if((op&0xf00fu)==0x3008u) value[r]-=value[m];
            else value[r]+=value[m];
        } else return false;
    }
    if((known&0x30u)!=0x30u || !span(value[4],32u) || value[5]<64u ||
       ((value[4]|value[5])&31u) || !span(value[4],value[5])) return false;
    *first=value[4];*bytes=value[5];return true;
}
#if KUI_NATIVE_TAIL_HEAP_PROOF
/* A leaf wrapper can tail-call the SDK initializer with its caller's PR.
 * This compiler form saves no PR, balances its fixed stack frame in the
 * jump delay slot, and computes both arguments exclusively from the image's
 * break cell. The original initializer hook independently checks actual
 * R4, R5 and PR. Require a unique direct BSR into the start of the wrapper. */
static bool tail_initializer(const uint8_t *p,size_t n,const struct kui_vmu_native_heap *h,
    size_t target_load,struct kui_vmu_native_heap_call *out) {
    static const uint16_t code[]={
        0x7f98,0xd200,0xe400,0xd300,0xd100,0x2342,0x2242,0xd200,
        0xd300,0x2142,0x6522,0xd200,0x2539,0xd300,0xd100,0x6032,
        0xe3e0,0x251b,0x202b,0x2039,0xd300,0x6403,0x3508,0x7420,
        0x2f02,0x75e0,0x432b,0x7f68};
    if(target_load<40u || n-target_load<16u || h16(p+target_load+12u)!=0x432bu)return false;
    size_t start=target_load-40u;
    if(start<4u || h16(p+start-4u)!=0x000bu || h16(p+start-2u)!=0x0009u)return false;
    for(size_t i=0;i<sizeof(code)/sizeof(code[0]);i++) {
        uint16_t op=h16(p+start+i*2u);
        if((code[i]>>12)==13u)op&=0xff00u;
        if(op!=code[i])return false;
    }
    uint32_t mid,first,last,cell,cell_again,mask,p1,ram_end;
    if(!literal(p,n,h->load,start+2,2,&mid) || !literal(p,n,h->load,start+6,3,&first) ||
       !literal(p,n,h->load,start+8,1,&last) || !literal(p,n,h->load,start+14,2,&cell) ||
       !literal(p,n,h->load,start+16,3,&mask) || !literal(p,n,h->load,start+22,2,&p1) ||
       !literal(p,n,h->load,start+26,3,&cell_again) || !literal(p,n,h->load,start+28,1,&ram_end) ||
       cell_again!=cell || mask!=UINT32_C(0xe0000000) || p1!=UINT32_C(0x80000000) ||
       ram_end!=UINT32_C(0x0d000000) || !span(first,12u) || (first&3u) ||
       mid!=first+4u || last!=first+8u || phys(first)<phys(h->load)+n)return false;
    size_t at;
    if(!index(cell,h->load,n,4u,&at) || phys(cell)==phys(h->initializer_slot))return false;
    uint32_t raw=h32(p+at);
    if(!span(raw,64u))return false;
    uint32_t begin=((raw|p1)&~UINT32_C(31))+32u;
    uint32_t end=(raw&mask)|ram_end;
    if(begin>=end || end-begin<64u || !span(begin,end-begin) || phys(first)+12u>phys(begin))return false;
    /* The wrapper has no internal branches. Reject other encoded entrances
     * or pointer references to its body, including aliases of game RAM. */
    uint32_t lo=h->load+(uint32_t)start,hi=lo+sizeof(code),caller=0;
    KUI_SCAN_FOR(size_t,i,0,i+2<=n,2u,KUI_SCAN_WORD|KUI_SCAN_MOVW|KUI_SCAN_TRANS,p,n,(!(i&3u) && n-i>=4u && span(h32(p+i),2u)) || (h16(p+i)>>12)==9u || (h16(p+i)>>12)==10u || (h16(p+i)>>12)==11u || (h16(p+i)>>8)==0x89u || (h16(p+i)>>8)==0x8bu || (h16(p+i)>>8)==0x8du || (h16(p+i)>>8)==0x8fu || (h16(p+i)>>8)==0xc7u) {
        uint16_t op=h16(p+i);int32_t disp;
        if(!(i&3u) && n-i>=4u) {
            uint32_t a=h32(p+i);
            if(span(a,2u) && phys(a)>=phys(lo)-2u && phys(a)<phys(hi))return false;
        }
        uint32_t pc=h->load+(uint32_t)i;
        if((op>>12)==9u && phys(pc+4u+2u*(op&255u))-phys(h->initializer_slot)<4u)
            return false;
        if((op>>8)==0xc7u) {
            uint32_t address=((pc+4u)&~3u)+4u*(op&255u);
            if((address>=lo-2u && address<hi) || phys(address)==phys(h->initializer_slot))return false;
        }
        if((op>>12)==10u || (op>>12)==11u)
            disp=(int32_t)((op&4095u)^2048u)-2048;
        else if((op>>8)==0x89u || (op>>8)==0x8bu || (op>>8)==0x8du || (op>>8)==0x8fu)
            disp=(int8_t)op;
        else continue;
        uint32_t dest=pc+4u+2u*(uint32_t)disp;
        if(phys(dest)-phys(h->initializer_slot)<4u)return false;
        if(dest<lo-2u || dest>=hi)continue;
        if(caller || dest!=lo || op>>12!=11u || i+6u>n || h16(p+i+2u)!=0x0009u ||
           (pc>=lo && pc<hi))return false;
        caller=pc;
    }
    if(!caller || (caller>h->load+target_load && caller-(h->load+target_load)<=16u))return false;
    *out=(struct kui_vmu_native_heap_call){h->load+(uint32_t)target_load,caller,caller+4u,begin,end-begin};
    return true;
}
#endif
#if defined(KUI_NATIVE_PD107_DISCOVERY) && KUI_NATIVE_PD107_DISCOVERY
/* syMalloc 1.01's start-up call through a leaf wrapper
 * (docs/cdda-early-sdk-pd107-round-4-spec.md 3.3): K-UI's record builder
 * only. The caller loads the wrapper's address from one image word and
 * calls it with JSR. The wrapper stores R4, R5, 0, R5 and 0 in five
 * consecutive words, clears a table of 0x1000 eight-byte entries after
 * them, then loads the allocator's slot into R3 and jumps there, popping
 * R14 in the delay slot. It writes neither R4, R5 nor PR and leaves SP as
 * it found it, so the initializer starts with the caller's values and
 * returns to the caller. The call is proved one level up, as a direct call
 * with the naming word in the slot's place; the reader's low hook still
 * compares the game's real R4, R5 and PR with the record. target_load is
 * the slot's one load, into R3. */
static bool v101_wrapper(const uint8_t *p,size_t n,const struct kui_vmu_native_heap *h,
    size_t target_load,struct kui_vmu_native_heap_call *out) {
    /* From 0x30 bytes before the slot's load through R14's pop; the
     * PC-relative loads' literal offsets masked. */
    static const uint16_t code[]={
        0xe600,0x2fe6,0xd300,0x6e63,0x2342,0xd200,0x2252,0xd100,0x2162,0xd300,0x2352,0xd200,0x2262,
        0x9100,0xd700,0x7e01,0x6063,0x63ef,0x2762,0x3313,0x8172,0x8173,0x8ff7,0x7708,0xd300,0x432b,0x6ef6};
    /* 1. The allocator is syMalloc 1.01. */
    if(!KUI_VMU_NATIVE_HEAP_IS_V101(h->family) || target_load<0x34u || n-target_load<6u) return false;
    const size_t start=target_load-0x30u;
    /* 2. The code. */
    for(size_t i=0;i<sizeof(code)/sizeof(code[0]);i++) {
        uint16_t op=h16(p+start+2u*i);
        if((code[i]>>12)==0xdu || (code[i]>>12)==9u) op&=0xff00u;
        if(op!=code[i]) return false;
    }
    /* 3. No fall-through: two zero halfwords, or an RTS and its slot. */
    if(!((h16(p+start-4u)==0u && h16(p+start-2u)==0u) || h16(p+start-4u)==0x000bu)) return false;
    /* 4. Five consecutive words, the table after them, the count 0x1000;
     * all in RAM above the image. */
    static const uint8_t store_at[5]={4u,10u,14u,18u,22u},store_reg[5]={3u,2u,1u,3u,2u};
    uint32_t word0=0,table;
    for(unsigned i=0;i<5u;i++) {
        uint32_t w;
        if(!literal(p,n,h->load,start+store_at[i],store_reg[i],&w)) return false;
        if(!i) word0=w;
        else if(w!=word0+4u*i) return false;
    }
    if(!literal(p,n,h->load,start+28u,7u,&table) || table!=word0+20u) return false;
    {
        const uint32_t pool=h->load+(uint32_t)start+26u+4u+2u*(h16(p+start+26u)&255u);size_t slot;
        if(!index(pool&~3u,h->load,n,4u,&slot) || h16(p+slot+(pool&2u))!=0x1000u) return false;
    }
    const uint32_t end=table+8u*0x1000u;
    if(!span(word0,end-word0) || phys(word0)<phys(h->load)+n) return false;
    /* 5 and 6. One image word names the entry, and none any other address
     * of the wrapper or the two halfwords before it (in any RAM alias). One
     * PC-relative load reads that word, into R0..R3. No MOVA reaches the
     * wrapper or the slot; no MOV.W and no branch reaches the slot; no
     * branch enters the wrapper but its own loop's. */
    const uint32_t lo=h->load+(uint32_t)start,hi=h->load+(uint32_t)target_load+6u;
    const uint32_t loop=h->load+(uint32_t)start+0x2cu;
    size_t word=0;unsigned words=0;
    KUI_SCAN_FOR(size_t,i,0,i+4u<=n,4u,KUI_SCAN_WORD,p,n,span(h32(p+i),2u)) {
        const uint32_t a=h32(p+i);
        if(!span(a,2u) || phys(a)<phys(lo)-2u || phys(a)>=phys(hi)) continue;
        if(phys(a)!=phys(lo)) return false;
        word=i;++words;
    }
    if(words!=1u) return false;
    size_t load=0;unsigned loads=0,reg=0;
    KUI_SCAN_FOR(size_t,i,0,i+2u<=n,2u,KUI_SCAN_MOVL|KUI_SCAN_MOVW|KUI_SCAN_TRANS,p,n,(h16(p+i)&0xf000u)==0xd000u || (h16(p+i)>>12)==9u || (h16(p+i)>>12)==10u || (h16(p+i)>>12)==11u || (h16(p+i)>>8)==0x89u || (h16(p+i)>>8)==0x8bu || (h16(p+i)>>8)==0x8du || (h16(p+i)>>8)==0x8fu || (h16(p+i)>>8)==0xc7u) {
        const uint16_t op=h16(p+i);const uint32_t pc=h->load+(uint32_t)i;int32_t disp;
        if((op&0xf000u)==0xd000u && phys(((pc+4u)&~3u)+4u*(op&255u))==phys(h->load+(uint32_t)word)) {
            load=i;reg=(op>>8)&15u;++loads;
        }
        if((op>>12)==9u && phys(pc+4u+2u*(op&255u))-phys(h->initializer_slot)<4u) return false;
        if((op>>8)==0xc7u) {
            const uint32_t address=((pc+4u)&~3u)+4u*(op&255u);
            if((phys(address)>=phys(lo)-2u && phys(address)<phys(hi)) ||
               phys(address)==phys(h->initializer_slot)) return false;
        }
        if((op>>12)==10u || (op>>12)==11u) disp=(int32_t)((op&4095u)^2048u)-2048;
        else if((op>>8)==0x89u || (op>>8)==0x8bu || (op>>8)==0x8du || (op>>8)==0x8fu) disp=(int8_t)op;
        else continue;
        const uint32_t dest=pc+4u+2u*(uint32_t)disp;
        if(phys(dest)-phys(h->initializer_slot)<4u) return false;
        if(phys(dest)>=phys(lo)-2u && phys(dest)<phys(hi) && pc!=loop) return false;
    }
    if(loads!=1u || reg>3u) return false;
    size_t call=0;
    for(size_t c=load+2u;c<=load+16u && c+4u<=n;c+=2u) if(h16(p+c)==(0x400bu|(reg<<8))) {call=c;break;}
    if(!call) return false;
    /* 7. R4 and R5 from the caller's window, every start that resolves
     * giving the same pair, on a record whose slot is the naming word and
     * whose target is the entry. */
    struct kui_vmu_native_heap via=*h;
    via.initializer_slot=h->load+(uint32_t)word;via.initializer_target=lo;
    bool resolved=false;uint32_t first=0,bytes=0;
    for(size_t s=call<48u?0u:call-48u;s<=load;s+=2u) {
        uint32_t f,b;
        if(!call_expression(p,n,&via,s,load,call,reg,&f,&b)) continue;
        if(resolved && (f!=first || b!=bytes)) return false;
        first=f;bytes=b;resolved=true;
    }
    if(!resolved) return false;
    /* 8. The caller's window does not load the allocator's slot. */
    for(size_t s=call<48u?0u:call-48u;s<=call;s+=2u) {
        const uint16_t op=h16(p+s);const uint32_t pc=h->load+(uint32_t)s;
        if(((op&0xf000u)==0xd000u && phys(((pc+4u)&~3u)+4u*(op&255u))==phys(h->initializer_slot)) ||
           ((op>>12)==9u && phys(pc+4u+2u*(op&255u))-phys(h->initializer_slot)<4u)) return false;
    }
    /* 9. The wrapper's stores lie below the pool. */
    if(phys(end)>phys(first)) return false;
    *out=(struct kui_vmu_native_heap_call){h->load+(uint32_t)target_load,h->load+(uint32_t)call,
        h->load+(uint32_t)call+4u,first,bytes};
    return true;
}
#endif
static int call_discover(const void *image,size_t n,
    const struct kui_vmu_native_heap *h,struct kui_vmu_native_heap_call *out REVIEWED_SKIP_PARAM) {
    if(!image || !out || !metadata(h) || !h->initializer_slot || n!=h->image_bytes ||
       overlaps((uintptr_t)image,n,(uintptr_t)out,sizeof(*out))) return false;
    const uint8_t *p=image;struct kui_vmu_native_heap_call chosen={0};unsigned found=0;
    KUI_SCAN_FOR(size_t,at,0,at<n && n-at>=6u,2u,KUI_SCAN_MOVL,p,n,(h16(p+at)&0xf000u)==0xd000u) {
        uint16_t op=h16(p+at);uint32_t target;
        unsigned reg=(op>>8)&15u;
        /* R0..R3 allocations share the same bounded expression and sampled
         * target proof. Argument registers and SP cannot hold this target. */
        if((op&0xf000u)!=0xd000u || reg>3u ||
           phys(((h->load+(uint32_t)at+4u)&~3u)+4u*(op&255u))!=phys(h->initializer_slot) ||
           !literal(p,n,h->load,at,reg,&target) || target!=h->initializer_target) continue;
#if KUI_NATIVE_TAIL_HEAP_PROOF
        struct kui_vmu_native_heap_call tail;
        if(reg==3u && tail_initializer(p,n,h,at,&tail)) {
            if(++found>1u)return -1;
            chosen=tail;continue;
        }
#endif
#if defined(KUI_NATIVE_PD107_DISCOVERY) && KUI_NATIVE_PD107_DISCOVERY
        /* syMalloc 1.01 through the wrapper form: one answer, as the tail
         * rule's. The census below still holds the slot to this load. */
        struct kui_vmu_native_heap_call wrapped;
        if(reg==3u && v101_wrapper(p,n,h,at,&wrapped)) {
            if(++found>1u)return -1;
            chosen=wrapped;continue;
        }
#endif
        for(size_t call=at+2u;call<=at+16u && call<n && n-call>=4u;call+=2u) {
            if(h16(p+call)!=(0x400bu|(reg<<8))) continue;
            bool resolved=false;uint32_t first=0,bytes=0;
            size_t earliest=call<48u?0u:call-48u;
            for(size_t start=earliest;start<=at;start+=2u) {
                uint32_t got_first,got_bytes;
                if(!call_expression(p,n,h,start,at,call,reg,&got_first,&got_bytes)) continue;
                if(resolved && (first!=got_first || bytes!=got_bytes)) return -1;
                first=got_first;bytes=got_bytes;resolved=true;
            }
            if(!resolved) continue;
            if(++found>1u) return -1;
            chosen=(struct kui_vmu_native_heap_call){h->load+(uint32_t)at,
                h->load+(uint32_t)call,h->load+(uint32_t)call+4u,first,bytes};
        }
    }
    if(!found) return false;
    /* Patching a shared pool word could change an earlier conditional even
     * when this bounded expression starts after that conditional. Require
     * the selected literal to have exactly its chosen encoded PC-relative
     * consumer across the entire image, and no immutable address-of-slot
     * word that could supply an indirect consumer. This is deliberately
     * conservative: coincidental data matches also prevent admission. It is
     * not a whole-program proof of synthesized indirect memory accesses. */
    unsigned consumers=0u;
    KUI_SCAN_FOR(size_t,at,0,at<n && n-at>=2u,2u,KUI_SCAN_WORD|KUI_SCAN_MOVL,p,n,(!(at&3u) && n-at>=4u && span(h32(p+at),4u)) || (h16(p+at)&0xf000u)==0xd000u) {
        if(!(at&3u) && n-at>=4u && span(h32(p+at),4u) &&
           phys(h32(p+at))==phys(h->initializer_slot)) return false;
        uint16_t op=h16(p+at);
        if((op&0xf000u)!=0xd000u ||
           phys(((h->load+(uint32_t)at+4u)&~3u)+4u*(op&255u))!=phys(h->initializer_slot)) continue;
#if KUI_VMU_NATIVE_HEAP_REVIEWED
        /* Only the reviewed plan's own data word below its slot. */
        if(skip && h->load+(uint32_t)at==skip) continue;
#endif
        if(h->load+(uint32_t)at!=chosen.load || ++consumers>1u) return false;
    }
    if(consumers!=1u) return false;
    *out=chosen;return true;
}
bool kui_vmu_native_heap_call_discover(const void *image,size_t n,
    const struct kui_vmu_native_heap *h,struct kui_vmu_native_heap_call *out) {
    return call_discover(image,n,h,out REVIEWED_SKIP(0u))==1;
}
#if defined(KUI_NATIVE_VPOINT) && KUI_NATIVE_VPOINT
/* The clear and the initializer have separate single-use literals. The
 * helper itself is shared, so only the call site's literal is armed. */
static int vpoint_preclear(const uint8_t *p,size_t n,const uint8_t sha256[32],
    const struct kui_vmu_native_heap *h,const struct kui_vmu_native_heap_call *call,
    struct kui_vmu_native_heap_preclear *out,const struct kui_native_vpoint *v,const uint16_t helper[12]) {
    if(!v || !p || !call || !out || n>UINTPTR_MAX-(uintptr_t)p ||
       !metadata(h) || h->image_bytes!=n || h->load!=0x8c010000u ||
       h->family!=KUI_VMU_NATIVE_HEAP_V201 || h->layout!=KUI_VMU_NATIVE_HEAP_LAYOUT_V201 ||
       h->initializer!=v->initializer || h->initializer_slot!=0x8c08b828u ||
       h->initializer_target!=v->initializer || h->allocate!=v->initializer+0xe4u ||
       h->release!=v->initializer+0x1b0u || h->sentinel!=v->sentinel ||
       h->dispatch_cell!=v->sentinel-4u || h->dispatch_table!=v->table ||
       h->cursor_cell!=v->sentinel+32u || h->begin_cell!=v->sentinel+36u ||
       h->bytes_cell!=v->sentinel+40u || h->begin_copy_cell!=v->sentinel+44u ||
       call->load!=0x8c08b734u || call->call!=0x8c08b738u || call->return_pr!=0x8c08b73cu ||
       call->entry_begin!=0x8c900000u || call->entry_bytes!=0x006f0000u ||
       overlaps((uintptr_t)p,n,(uintptr_t)out,sizeof(*out)) ||
       overlaps((uintptr_t)sha256,32u,(uintptr_t)out,sizeof(*out)) ||
       overlaps((uintptr_t)h,sizeof(*h),(uintptr_t)out,sizeof(*out)) ||
       overlaps((uintptr_t)call,sizeof(*call),(uintptr_t)out,sizeof(*out)))return -1;
    /* MOV.L pool,R8 and clear,R1 / zero R5 / MOV.L size,R6 / JSR with
     * R8 to R4. No intervening load from the deferred area. The second JSR
     * reloads its target and R5, with the same R8 to R4. */
    static const uint16_t path[10]={
        0xd83c,0xd13d,0xe500,0xd63d,0x410b,0x6483,0xd13c,0xd53b,0x410b,0x6483};
    for(unsigned i=0;i<10u;i++)if(h16(p+0x7b728u+2u*i)!=path[i])return -1;
    for(unsigned i=0;i<12u;i++)if(h16(p+(v->clear-h->load)+2u*i)!=helper[i])return -1;
    if(h32(p+0x7b81cu)!=call->entry_begin || h32(p+0x7b820u)!=v->clear ||
       h32(p+0x7b824u)!=call->entry_bytes || h32(p+0x7b828u)!=v->initializer)return -1;
    for(size_t at=0;at+2u<=n;at+=2u) {
        if(!(at&3u)) {
            const uint32_t a=phys(h32(p+at));
            if(a==0x0c08b820u || a==0x0c08b828u)return -1;
        }
        const uint16_t op=h16(p+at);
        if((op&0xf000u)!=0xd000u)continue;
        const size_t word=((at+4u)&~(size_t)3u)+4u*(op&255u);
        if((word==0x7b820u && at!=0x7b72au) || (word==0x7b828u && at!=0x7b734u))return -1;
    }
    *out=(struct kui_vmu_native_heap_preclear){0x8c08b820u,v->clear,0x8c08b734u,
        call->entry_begin,call->entry_bytes};
    return 1;
}
#endif
int kui_vmu_native_heap_preclear_plan(const void *image,size_t n,const uint8_t sha256[32],
    const struct kui_vmu_native_heap *h,const struct kui_vmu_native_heap_call *call,
    struct kui_vmu_native_heap_preclear *out) {
    /* Time Stalkers US MK-51011. Its original memset is followed only by
     * three literal loads, JSR and NOP before the allocator runs. None reads
     * the deferred heap bytes. This source identity is an additional gate,
     * never a substitute for checking the actual call/helper/literal roles. */
    static const uint8_t digest[32]={
        0xa9,0xfa,0x66,0xb6,0xbc,0xc4,0x82,0xdf,0xaa,0x47,0x68,0x3d,0x55,0x2e,0x42,0xf2,
        0x4a,0x82,0x00,0xc8,0xef,0xa5,0xed,0x90,0x5d,0x81,0x84,0xee,0xde,0xba,0x3a,0xc0};
    static const uint16_t path[10]={
        0xd32a,0xd428,0xd627,0x430b,0xe500,0xd228,0xd426,0xd524,0x420b,0x0009};
    static const uint16_t helper[12]={
        0xe700,0x6373,0x3362,0x8d05,0x6043,0x7701,0x2050,0x3762,0x8ffb,0x7001,0x000b,0x6043};
    if(!h) return -1;
#if defined(KUI_NATIVE_VPOINT) && KUI_NATIVE_VPOINT
    const struct kui_native_vpoint *vp=kui_native_vpoint_image(n,sha256);
    if(vp || (h->family==KUI_VMU_NATIVE_HEAP_V201 && phys(h->initializer_slot)==0x0c08b828u))
        return vpoint_preclear(image,n,sha256,h,call,out,vp,helper);
#endif
    bool owner_digest=sha256 && !memcmp(sha256,digest,sizeof(digest));
    if(!owner_digest &&
       (h->family!=KUI_VMU_NATIVE_HEAP_DIRECT32 || phys(h->initializer)!=UINT32_C(0x0c025840)))
        return 0;
    if(!image || !sha256 || !call || !out || n!=661056u ||
       n>UINTPTR_MAX-(uintptr_t)image || !metadata(h) ||
       h->image_bytes!=n || h->family!=KUI_VMU_NATIVE_HEAP_DIRECT32 ||
       h->load!=UINT32_C(0x8c010000) || h->initializer!=UINT32_C(0x8c025840) ||
       h->initializer_slot!=UINT32_C(0x8c0102d4) || h->initializer_target!=h->initializer ||
       h->allocate!=h->initializer+0xaeu || h->release!=h->initializer+0x160u ||
       call->load!=UINT32_C(0x8c010230) || call->call!=UINT32_C(0x8c010236) ||
       call->return_pr!=UINT32_C(0x8c01023a) || call->entry_begin!=UINT32_C(0x8c3b0000) ||
       call->entry_bytes!=UINT32_C(0x00c50000) || !owner_digest ||
       overlaps((uintptr_t)image,n,(uintptr_t)out,sizeof(*out)) ||
       overlaps((uintptr_t)sha256,32u,(uintptr_t)out,sizeof(*out)) ||
       overlaps((uintptr_t)h,sizeof(*h),(uintptr_t)out,sizeof(*out)) ||
       overlaps((uintptr_t)call,sizeof(*call),(uintptr_t)out,sizeof(*out))) return -1;
    const uint8_t *p=image;
    for(unsigned i=0;i<sizeof(path)/sizeof(path[0]);i++)
        if(h16(p+0x226u+2u*i)!=path[i]) return -1;
    for(unsigned i=0;i<sizeof(helper)/sizeof(helper[0]);i++)
        if(h16(p+0xc6e8u+2u*i)!=helper[i]) return -1;
    if(h32(p+0x2d0u)!=UINT32_C(0x8c01c6e8) ||
       h32(p+0x2ccu)!=call->entry_begin || h32(p+0x2c8u)!=call->entry_bytes ||
       h32(p+0x2d4u)!=h->initializer_target || h32(p+0x15998u)!=h->sentinel ||
       h32(p+0x1599cu)!=h->cursor_cell || h32(p+0x1598cu)!=h->begin_cell ||
       h32(p+0x15994u)!=h->bytes_cell || h32(p+0x15990u)!=h->begin_copy_cell) return -1;
    unsigned consumers=0;
    KUI_SCAN_FOR(size_t,at,0,at+2u<=n,2u,KUI_SCAN_WORD|KUI_SCAN_MOVL,p,n,(!(at&3u) && at+4u<=n && span(h32(p+at),4u)) || (h16(p+at)&0xf000u)==0xd000u) {
        if(!(at&3u) && at+4u<=n && span(h32(p+at),4u) &&
           phys(h32(p+at))==UINT32_C(0x0c0102d0)) return -1;
        uint16_t op=h16(p+at);
        if((op&0xf000u)==0xd000u &&
           phys(((h->load+(uint32_t)at+4u)&~3u)+4u*(op&255u))==UINT32_C(0x0c0102d0)) {
            if(at!=0x226u || ++consumers>1u) return -1;
        }
    }
    if(consumers!=1u) return -1;
    *out=(struct kui_vmu_native_heap_preclear){UINT32_C(0x8c0102d0),UINT32_C(0x8c01c6e8),
        UINT32_C(0x8c010230),call->entry_begin,call->entry_bytes};
    return 1;
}
struct fixed_plan {
    uint32_t image_bytes;uint8_t sha256[32];
    uint32_t load,call,slot,target,begin,bytes;
};
static const struct fixed_plan fixed_plans[]={
    /* Crazy Taxi 2, US MK-51136 V1.004: the game's init calls the SDK
     * hardware init once, which installs the interrupt vector the SCI route
     * needs; an arena inside the 1 MiB both console RAM maps left unused
     * (docs/evidence/native-ct2-ram-map-jgr-console-2026-10-28.json). */
    {1452148u,{0x80,0x57,0xa8,0xe3,0x76,0x36,0xad,0x78,0xb1,0xfc,0x70,0xee,0x59,0x0b,0xd3,0x14,
               0x68,0x65,0x46,0xb1,0x3f,0xfe,0x10,0x06,0x23,0xd8,0x6b,0x57,0x2a,0xec,0x53,0xc1},
     UINT32_C(0x8c01aa8a),UINT32_C(0x8c01aa8c),UINT32_C(0x8c01aaf8),UINT32_C(0x0c14b128),
     UINT32_C(0x8cf00000),UINT32_C(0x00080000)},
#ifdef KUI_VMU_NATIVE_HEAP_TEST_FIXED_PLAN
    KUI_VMU_NATIVE_HEAP_TEST_FIXED_PLAN,
#endif
};
/* An even code address inside the image with need bytes from it. */
static bool code(uint32_t a,uint32_t base,size_t n,size_t need,size_t *at) {
    uint32_t p=phys(a),b=phys(base);
    if((a&1u) || !span(a,2u) || p<b || p-b>n || need>n-(p-b)) return false;
    *at=p-b;return true;
}
/* The borrowed call: MOV.L @(disp,PC),Rn; JSR @Rn; NOP, reading exactly
 * the planned literal, which still names the planned target, itself code in
 * the image. As for an initializer slot: one encoded consumer across the
 * image and no immutable word holding the slot's address. */
static bool borrowed_call(const uint8_t *p,size_t n,uint32_t base,const struct fixed_plan *plan) {
    size_t load,call,inside;
    if(!code(plan->load,base,n,6u,&load) || !code(plan->call,base,n,4u,&call) ||
       call!=load+2u || !index(plan->slot,base,n,4u,&inside) ||
       !code(plan->target,base,n,2u,&inside)) return false;
    uint16_t op=h16(p+load);unsigned reg=(op>>8)&15u;uint32_t value;
    if((op&0xf000u)!=0xd000u || phys(((base+(uint32_t)load+4u)&~3u)+4u*(op&255u))!=phys(plan->slot) ||
       !literal(p,n,base,load,reg,&value) || value!=plan->target ||
       h16(p+call)!=(0x400bu|(reg<<8)) || h16(p+call+2u)!=0x0009u) return false;
    unsigned consumers=0u;
    KUI_SCAN_FOR(size_t,at,0,at<n && n-at>=2u,2u,KUI_SCAN_WORD|KUI_SCAN_MOVL,p,n,(!(at&3u) && n-at>=4u && span(h32(p+at),4u)) || (h16(p+at)&0xf000u)==0xd000u) {
        if(!(at&3u) && n-at>=4u && span(h32(p+at),4u) && phys(h32(p+at))==phys(plan->slot)) return false;
        uint16_t word=h16(p+at);
        if((word&0xf000u)!=0xd000u ||
           phys(((base+(uint32_t)at+4u)&~3u)+4u*(word&255u))!=phys(plan->slot)) continue;
        if(at!=load || ++consumers>1u) return false;
    }
    return consumers==1u;
}
static const struct fixed_plan *plan_for(const struct fixed_plan *plans,size_t count,size_t n,
    const uint8_t sha256[32]) {
    const struct fixed_plan *plan=NULL;
    for(size_t i=0;i<count;i++)
        if(plans[i].image_bytes==n && !memcmp(plans[i].sha256,sha256,32u)) plan=&plans[i];
    return plan;
}
bool kui_vmu_native_heap_fixed_plan(const void *image,size_t n,const uint8_t sha256[32],
    const struct kui_vmu_native_heap *h,struct kui_vmu_native_heap_call *out,
    struct kui_vmu_native_heap_fixed_hook *hook) {
    if(!image || !sha256 || !out || !metadata(h) || h->initializer_slot || h->initializer_target ||
       n!=h->image_bytes || overlaps((uintptr_t)image,n,(uintptr_t)out,sizeof(*out)) ||
       (hook && (overlaps((uintptr_t)image,n,(uintptr_t)hook,sizeof(*hook)) ||
                 overlaps((uintptr_t)out,sizeof(*out),(uintptr_t)hook,sizeof(*hook))))) return false;
    const struct fixed_plan *plan=plan_for(fixed_plans,sizeof(fixed_plans)/sizeof(fixed_plans[0]),n,sha256);
    if(!plan || !borrowed_call(image,n,h->load,plan)) return false;
    /* The arena lies in RAM outside the image and the allocator's control
     * cells and dispatch table; stage placement is checked separately. */
    uint32_t begin=phys(plan->begin),image_begin=phys(h->load),control=phys(h->sentinel)-4u;
    if(((plan->begin|plan->bytes)&31u) || plan->bytes<128u ||
       !span(plan->begin,plan->bytes) ||
       (begin<image_begin+(uint32_t)n && image_begin<begin+plan->bytes) ||
       (begin<control+0x34u && control<begin+plan->bytes) ||
       (begin<phys(h->dispatch_table)+8u && phys(h->dispatch_table)<begin+plan->bytes)) return false;
    *out=(struct kui_vmu_native_heap_call){plan->load,plan->call,plan->call+4u,plan->begin,plan->bytes};
    if(hook) *hook=(struct kui_vmu_native_heap_fixed_hook){plan->slot,plan->target};
    return true;
}
/* Exact executables that link no SDK allocator. The arena is the whole
 * lease; nothing in the game manages it. */
static const struct fixed_plan arena_plans[]={
    /* The House of the Dead 2, US MK-51002: the game's init calls the
     * SDK hardware init once (it copies the interrupt vector the SCI route
     * needs); the arena is the top 284 KiB of the 1.375 MiB both test-3 console
     * RAM maps left unwritten, ending where the stage begins
     * (docs/native-zr-family.md). */
    {812268u,{0x37,0x81,0x79,0x67,0xc2,0x94,0x9d,0xe6,0xca,0x4c,0x83,0x52,0x2f,0x7e,0xff,0x36,
              0xfb,0x18,0xea,0x17,0xa5,0xf0,0x6d,0x99,0x5f,0x6e,0x93,0x31,0x95,0x11,0xee,0x6f},
     UINT32_C(0x8c01b112),UINT32_C(0x8c01b114),UINT32_C(0x8c01b184),UINT32_C(0x0c0ae9c4),
     UINT32_C(0x8cdb9000),UINT32_C(0x00047000)},
#ifdef KUI_VMU_NATIVE_HEAP_TEST_ARENA_PLAN
    KUI_VMU_NATIVE_HEAP_TEST_ARENA_PLAN,
#endif
};
#if defined(KUI_NATIVE_B1_ARENA) && KUI_NATIVE_B1_ARENA
/* Round B1 (docs/cdda-b1-build-spec.md 2): six programs whose own SDK pool is
 * too small for a lease. Their arenas are the owner's RAM maps' unwritten
 * pages (docs/cdda-b1-map-round.md). A table of its own: only the reader and
 * the launch check built for these six read it. */
static const struct fixed_plan b1_arena_plans[]={
    /* Shutokou Battle, Japan T30801M V1.007. The three racers: the top of
     * a run of unwritten 128 KiB pages, just under the SDK pool at 8CDB0000. */
    {1071264u,{0xa1,0x86,0xd8,0x2f,0xad,0x79,0x35,0x14,0x08,0x0a,0x33,0x0c,0xbd,0xa4,0x10,0xb1,
              0x21,0xf1,0x34,0x0f,0xc3,0x39,0xbe,0xce,0x76,0x24,0x84,0x21,0xd1,0xbc,0x69,0x89},
     UINT32_C(0x8c0102e0),UINT32_C(0x8c0102e2),UINT32_C(0x8c010384),UINT32_C(0x8c09ec70),
     UINT32_C(0x8cd59000),UINT32_C(0x00047000)},
    /* Tokyo Highway Challenge, Europe T40201D 50 V1.001. */
    {1066976u,{0x26,0x69,0x41,0xa4,0x27,0xf5,0xe2,0x6a,0xdf,0x70,0x7f,0xba,0x34,0xdf,0x9a,0x77,
              0x0d,0x87,0x8d,0xfc,0xfe,0xff,0xdb,0x2a,0x0a,0x73,0xcc,0x03,0xb4,0xe4,0x98,0x66},
     UINT32_C(0x8c0102e0),UINT32_C(0x8c0102e2),UINT32_C(0x8c010384),UINT32_C(0x8c09f190),
     UINT32_C(0x8cd59000),UINT32_C(0x00047000)},
    /* Tokyo Xtreme Racer, US T40202N V1.001. */
    {1066880u,{0xf5,0x49,0xb4,0xab,0xce,0x1d,0x71,0x44,0xa8,0x82,0xfe,0x24,0x1d,0xb4,0xef,0xfb,
              0x70,0x5e,0x66,0x02,0xd2,0x37,0xd9,0x2c,0x0d,0xee,0x9a,0x2d,0x7a,0x22,0xa1,0x17},
     UINT32_C(0x8c0102e0),UINT32_C(0x8c0102e2),UINT32_C(0x8c010384),UINT32_C(0x8c09f130),
     UINT32_C(0x8cd59000),UINT32_C(0x00047000)},
    /* TrickStyle, Europe T-8101D-50 V1.010. Both: the top of a run of 25 or
     * more unwritten pages, ending where the stage begins. */
    {1100316u,{0xea,0xc8,0xa9,0x41,0x80,0xd8,0x42,0x61,0xb9,0x22,0x07,0x72,0xde,0x7e,0x41,0x90,
              0x44,0x0e,0xb3,0x68,0xf0,0xc3,0xff,0x9a,0x11,0x38,0xed,0x75,0xf3,0x7a,0x39,0x34},
     UINT32_C(0x8c0bd39c),UINT32_C(0x8c0bd39e),UINT32_C(0x8c0bd448),UINT32_C(0x8c10320c),
     UINT32_C(0x8cdb9000),UINT32_C(0x00047000)},
    /* TrickStyle, US T-8102N V1.000. */
    {1096412u,{0x15,0xf1,0x57,0x7f,0x47,0x6c,0xef,0x60,0x2d,0x15,0x72,0xad,0x5e,0x65,0x78,0x37,
              0x2b,0x57,0x62,0x90,0xcd,0x52,0xec,0x0a,0x60,0x5b,0x9f,0x73,0x73,0x36,0xcf,0x36},
     UINT32_C(0x8c0bc914),UINT32_C(0x8c0bc916),UINT32_C(0x8c0bc984),UINT32_C(0x8c0f852c),
     UINT32_C(0x8cdb9000),UINT32_C(0x00047000)},
    /* Fire Pro Wrestling D, Japan T18805M V1.002: the unused middle of the
     * game's vertex buffer, 8C2CC0E0-8C349B60, filled from the bottom. */
    {1653248u,{0xd5,0x5f,0xa6,0x57,0x4c,0xef,0x56,0xce,0xa4,0xc3,0x11,0xab,0x23,0x4c,0x3a,0xbb,
              0x53,0xa0,0x55,0x76,0x6e,0x34,0x92,0x92,0xef,0xfd,0x12,0x72,0x7e,0x70,0x4b,0xbf},
     UINT32_C(0x8c010dc0),UINT32_C(0x8c010dc2),UINT32_C(0x8c010e88),UINT32_C(0x8c15d2c8),
     UINT32_C(0x8c2f9000),UINT32_C(0x00047000)},
#if defined(KUI_NATIVE_ROGUE_SPEAR) && KUI_NATIVE_ROGUE_SPEAR
    /* Rogue Spear, Europe T45002D-05 V1.001: RELEASE.BIN, the program the
     * disc's launcher loads (docs/cdda-rogue-spear-study.md 6.2). The first
     * 0x47000 bytes of the game's own heap, free only with its memory-fit
     * row, which starts that heap above them. */
    {3215524u,{0xd9,0x21,0x1e,0x59,0x3e,0xd3,0x76,0xaa,0x9f,0x65,0x5b,0x22,0x06,0x9f,0xff,0xde,
              0xb8,0x84,0xe2,0x92,0x23,0xaf,0xba,0x2e,0x01,0x80,0xbd,0x07,0xe8,0x81,0x12,0x1d},
     UINT32_C(0x8c212a98),UINT32_C(0x8c212a9a),UINT32_C(0x8c212bac),UINT32_C(0x8c2f90a4),
     UINT32_C(0x8c3d9500),UINT32_C(0x00047000)},
#endif
#if defined(KUI_NATIVE_VRALLY) && KUI_NATIVE_VRALLY
    /* docs/cdda-v-rally-study.md: the first 0x47000 bytes after the program,
     * where the game's own heap starts on the disc. They are free only with
     * the game's memory-fit row, which starts that heap 0x47000 later. */
    /* Test Drive V-Rally, US T15110N V1.001. */
    {2401060u,{0x7b,0x65,0xeb,0x90,0x67,0x04,0x6e,0x2e,0x6c,0x32,0x01,0x1c,0x75,0x64,0xaf,0x43,
              0x0d,0xe2,0x99,0x0b,0x1a,0x00,0xda,0xda,0x0c,0x25,0x25,0x97,0xa1,0xfb,0x2b,0xad},
     UINT32_C(0x8c0b32a2),UINT32_C(0x8c0b32a4),UINT32_C(0x8c0b3388),UINT32_C(0x8c20c484),
     UINT32_C(0x8c35fa80),UINT32_C(0x00047000)},
    /* V-Rally 2 Expert Edition, Europe T15105D 50 V0.002. */
    {2399460u,{0x49,0x3d,0x1e,0x75,0x21,0xab,0x33,0xe5,0xfa,0xf0,0x0c,0x9e,0x00,0x1a,0x1f,0x08,
              0x15,0x91,0x03,0xe8,0x50,0x88,0x77,0x0f,0xf4,0xef,0xb8,0x74,0x7e,0x72,0xa0,0x6c},
     UINT32_C(0x8c0b2c72),UINT32_C(0x8c0b2c74),UINT32_C(0x8c0b2d58),UINT32_C(0x8c20be44),
     UINT32_C(0x8c35f360),UINT32_C(0x00047000)},
#endif
#if defined(KUI_NATIVE_QUAKE3) && KUI_NATIVE_QUAKE3
    /* Quake III Arena, US MK-51061 V0.800, QUAKE3/Q3_USA.BIN (docs/pack-
     * quake3-cdda-spec.md 5.2): the first 0x47000 bytes after the program,
     * where the game's own pool starts on the disc. They are free only with
     * the game's memory-fit row, which starts that pool 0x47000 later. */
    {1316164u,{0x42,0xb4,0x0b,0x4f,0x2e,0x94,0xb5,0x6f,0x16,0xd8,0x1f,0xbb,0x13,0x29,0x87,0xa4,
              0x8f,0x23,0x1a,0x5d,0x02,0x96,0x2d,0x04,0x98,0xe8,0xe5,0xa9,0x17,0xcd,0xd5,0xae},
     UINT32_C(0x8c055058),UINT32_C(0x8c05505a),UINT32_C(0x8c055174),UINT32_C(0x8c11c208),
     UINT32_C(0x8c54b460),UINT32_C(0x00047000)},
#endif
#if defined(KUI_NATIVE_B2_ARENA) && KUI_NATIVE_B2_ARENA
    /* docs/cdda-b2-build.md: four programs, each place among the pages its
     * owner's RAM map left unwritten. The first two: the top of the game's
     * own heap, which gives memory out from its low end. */
    /* Reel Fishing Wild, US T44303N V1.001. */
    {1819524u,{0x0c,0x42,0x4d,0x3c,0x10,0x9a,0xd1,0xda,0x6f,0xf3,0xc4,0xf8,0xd0,0x78,0xa6,0xce,
              0xa0,0x5e,0x97,0xb3,0x63,0x87,0x81,0xdd,0x2c,0x82,0xbe,0x70,0x33,0x53,0xa0,0x52},
     UINT32_C(0x8c016c78),UINT32_C(0x8c016c7a),UINT32_C(0x8c016d58),UINT32_C(0x8c141424),
     UINT32_C(0x8cf99000),UINT32_C(0x00047000)},
    /* South Park Rally, US T-8116N V1.001. */
    {1182628u,{0xe0,0x65,0xc0,0xd3,0x70,0x54,0x05,0xc7,0x3a,0xf6,0x08,0xeb,0xa6,0x54,0xa5,0x8c,
              0x25,0xe5,0xa8,0x78,0x08,0x8c,0x0d,0xa4,0x44,0x2c,0x71,0xc5,0x2e,0xc6,0xcc,0x77},
     UINT32_C(0x8c0b5296),UINT32_C(0x8c0b5298),UINT32_C(0x8c0b52e0),UINT32_C(0x8c014a00),
     UINT32_C(0x8cf99000),UINT32_C(0x00047000)},
    /* Virtual-On Oratorio Tangram, Japan HDR-0040 V1.012: the end of its
     * vertex buffer, which each frame fills from the low end. */
    {2346028u,{0xa5,0x6c,0x60,0x1e,0x53,0x16,0xe8,0x7f,0x7a,0x0a,0x5c,0xbe,0xb1,0x75,0xe8,0x7e,
              0x44,0x6d,0x80,0x64,0x66,0x29,0xa6,0xef,0x69,0x19,0x82,0x8c,0x6b,0x80,0xcf,0x2e},
     UINT32_C(0x8c21e0cc),UINT32_C(0x8c21e0ce),UINT32_C(0x8c21e144),UINT32_C(0x8c06b628),
     UINT32_C(0x8cf77000),UINT32_C(0x00047000)},
    /* Virtual-On Oratorio Tangram, US T13004N V1.000: the gap between the
     * program and the overlay files at 8C270000. */
    {1633612u,{0x9c,0xff,0xbc,0x89,0xb8,0xfb,0x1f,0xe2,0x31,0xec,0xaa,0x51,0xd5,0x4f,0x81,0x6f,
              0xc9,0x3d,0x93,0x74,0xab,0xc0,0x39,0x57,0xa2,0x29,0x86,0xc5,0xbc,0x8a,0xa6,0x8f},
     UINT32_C(0x8c1701ac),UINT32_C(0x8c1701ae),UINT32_C(0x8c170224),UINT32_C(0x8c04c1e8),
     UINT32_C(0x8c1d9000),UINT32_C(0x00047000)},
#endif
#if defined(KUI_NATIVE_MK_GOLD) && KUI_NATIVE_MK_GOLD
    /* docs/cdda-mk-gold-study.md: the game has no heap; every block has a
     * fixed address and the highest one ends more than 1 MB below this place.
     * No RAM map was made. */
    /* Mortal Kombat Gold, US T-9701N V1.006. */
    {6326337u,{0x05,0x18,0x52,0x48,0x20,0xd8,0xa2,0x4d,0x69,0x78,0xb4,0x94,0xcf,0x71,0xa3,0x19,
              0x63,0x5b,0xbe,0x6f,0x8a,0xd2,0xc8,0x94,0x1c,0xf8,0x5b,0xfa,0x41,0xd1,0xe3,0x7a},
     UINT32_C(0x8c05d700),UINT32_C(0x8c05d702),UINT32_C(0x8c05d7b4),UINT32_C(0x8c046114),
     UINT32_C(0x8cdb9000),UINT32_C(0x00047000)},
    /* Mortal Kombat Gold, US T-9701N V1.001. */
    {6290273u,{0xe2,0x42,0x1e,0xa4,0xc5,0x02,0xa5,0x93,0x80,0xe0,0xff,0x7b,0x93,0x35,0xaa,0x84,
              0x87,0x81,0x61,0x06,0x14,0x71,0xd8,0x50,0x5b,0x0c,0x81,0xed,0x36,0x2a,0x99,0x8c},
     UINT32_C(0x8c05cfe0),UINT32_C(0x8c05cfe2),UINT32_C(0x8c05d094),UINT32_C(0x8c045b94),
     UINT32_C(0x8cdb9000),UINT32_C(0x00047000)},
#endif
#if defined(KUI_NATIVE_MK_EUROPE) && KUI_NATIVE_MK_EUROPE
    /* Mortal Kombat Gold, Europe T9701D V1.006: US V1.006's code at the same
     * places, and 1078 KB below this place unused. */
    {6327873u,{0x7a,0x7d,0x07,0xf5,0x6d,0xd5,0xd7,0xa5,0x6e,0xc6,0x0a,0x8f,0x37,0x01,0x68,0xb3,
              0x3e,0xef,0xda,0x74,0xbf,0xfd,0xcc,0x17,0x3f,0x38,0xf2,0x7a,0x97,0xfb,0x34,0x4e},
     UINT32_C(0x8c05d700),UINT32_C(0x8c05d702),UINT32_C(0x8c05d7b4),UINT32_C(0x8c046114),
     UINT32_C(0x8cdb9000),UINT32_C(0x00047000)},
#endif
#if defined(KUI_NATIVE_HOOPZ) && KUI_NATIVE_HOOPZ
    /* docs/stragglers-for-3.0-study.md 5.1: the first 0x47000 bytes after the
     * program, free only with the game's memory-fit row, which starts its
     * memory manager that much later. */
    /* NBA Hoopz, US T9709N V2.000. */
    {11634177u,{0x00,0xd5,0x48,0x03,0xd7,0x8b,0x18,0xe4,0xd5,0x1b,0x80,0xa0,0x0e,0x25,0xd8,0xcc,
               0x50,0x6d,0xeb,0x80,0x2f,0x2d,0x7b,0x7b,0xe5,0xfd,0xb5,0x88,0x9a,0x8b,0xea,0x3f},
     UINT32_C(0x8c058488),UINT32_C(0x8c05848a),UINT32_C(0x8c05853c),UINT32_C(0x8c0348a4),
     UINT32_C(0x8cb48600),UINT32_C(0x00047000)},
    /* NBA Hoopz, Europe T9713D V1.000. */
    {11683073u,{0xd9,0xe0,0x62,0x0c,0x55,0x16,0x6d,0x75,0xe1,0x23,0xab,0x02,0x94,0x78,0x18,0xcc,
               0x2d,0xeb,0x9d,0x0b,0x1c,0x9e,0x95,0xf0,0x52,0x3a,0xfd,0xac,0x90,0x88,0xf7,0x83},
     UINT32_C(0x8c058488),UINT32_C(0x8c05848a),UINT32_C(0x8c05853c),UINT32_C(0x8c0348a4),
     UINT32_C(0x8cb54500),UINT32_C(0x00047000)},
#endif
#if defined(KUI_NATIVE_SOCCER) && KUI_NATIVE_SOCCER
    /* docs/stragglers-for-3.0-study.md 5.2: the first 0x47000 bytes after the
     * program, free only with the game's memory-fit row, which starts its
     * memory manager that much later. */
    /* Sega Worldwide Soccer 2000, Europe 51031-50 V1.200. */
    {1089680u,{0xf9,0xe2,0x88,0xae,0xc7,0x07,0xe7,0x3c,0xed,0x55,0x0d,0xce,0x89,0xa6,0x38,0x8b,
              0x45,0xf5,0x86,0xb4,0xfc,0xbe,0x26,0x84,0xff,0xf2,0xd2,0x86,0x4f,0xce,0x0e,0x20},
     UINT32_C(0x8c081e50),UINT32_C(0x8c081e52),UINT32_C(0x8c081f94),UINT32_C(0x8c0f64c8),
     UINT32_C(0x8c197600),UINT32_C(0x00047000)},
    /* V1.300. */
    {1089744u,{0x83,0xd2,0x7b,0xd0,0xd0,0xaa,0x35,0x57,0xaf,0x70,0xeb,0xdd,0x5b,0x92,0x46,0x58,
              0x87,0xb5,0x5e,0xfb,0x50,0x4c,0x26,0x71,0xbf,0xf7,0xec,0xc6,0x12,0xb6,0x2c,0xfa},
     UINT32_C(0x8c081e50),UINT32_C(0x8c081e52),UINT32_C(0x8c081f94),UINT32_C(0x8c0f6508),
     UINT32_C(0x8c197640),UINT32_C(0x00047000)},
    /* Euro Edition, MK51083 50 V1.030. */
    {1386340u,{0x56,0x77,0xac,0xcc,0x75,0xe2,0xf8,0x99,0x71,0x4b,0xae,0x30,0xb1,0x4e,0x27,0x91,
              0x4c,0x74,0x6d,0x2e,0xb1,0x99,0xcb,0xd5,0x06,0x7f,0x72,0xd1,0xfc,0x93,0x6e,0x62},
     UINT32_C(0x8c08a49a),UINT32_C(0x8c08a49c),UINT32_C(0x8c08a5dc),UINT32_C(0x8c10edd8),
     UINT32_C(0x8c1fd840),UINT32_C(0x00047000)},
#endif
#if defined(KUI_NATIVE_RALLY_EUROPE) && KUI_NATIVE_RALLY_EUROPE
    /* South Park Rally, Europe T-8112D-50 V1.001 (docs/cdda-south-park-
     * lock.md): the US disc's heap and place; the heap starts 0x860 higher. */
    {1184772u,{0xe3,0xdb,0x6d,0x0a,0xa0,0xcb,0x10,0xc9,0x6d,0x0e,0xa6,0x2f,0x82,0xa9,0x12,0xd1,
              0xdd,0x61,0x84,0x7d,0xac,0x49,0x7f,0x3c,0x3f,0x2a,0xc3,0xad,0x74,0x31,0xce,0x4e},
     UINT32_C(0x8c0b5a16),UINT32_C(0x8c0b5a18),UINT32_C(0x8c0b5a60),UINT32_C(0x8c014a00),
     UINT32_C(0x8cf99000),UINT32_C(0x00047000)},
#endif
#if defined(KUI_NATIVE_FISHEYES) && KUI_NATIVE_FISHEYES
    /* Fisheyes Wild, Japan T9105M V1.003 (docs/cdda-fisheyes-wild-build.md):
     * Reel Fishing Wild's program and place; the owner's map left the 356 KB
     * below it unwritten too. */
    {1816900u,{0x5e,0x43,0x0c,0x6a,0x65,0x63,0x15,0x5a,0x9a,0xb7,0xeb,0x41,0x4d,0xf2,0x6e,0x4e,
              0x27,0x78,0x22,0x4a,0x3e,0xde,0x39,0x74,0x18,0xf8,0xa8,0xc7,0x97,0xd6,0x37,0xd2},
     UINT32_C(0x8c017084),UINT32_C(0x8c017086),UINT32_C(0x8c017164),UINT32_C(0x8c1409e4),
     UINT32_C(0x8cf99000),UINT32_C(0x00047000)},
#endif
#if defined(KUI_NATIVE_DEEP_FIGHTER) && KUI_NATIVE_DEEP_FIGHTER
    /* Deep Fighter, disc 1 (docs/cdda-deep-fighter-build.md): the top of the
     * game's own heap, 8C4236A0 or later to 8CFFFFE0, which gives memory out
     * from its low end. */
    /* Europe, T17704D 05 V1.002. */
    {1855868u,{0x6d,0xf8,0x89,0x48,0xf8,0xa9,0x5e,0x79,0xc1,0xd6,0x2b,0xe8,0x16,0xbd,0x68,0xe7,
              0x28,0x95,0x88,0xaf,0xd7,0x43,0x09,0x94,0x3f,0x1d,0x61,0x73,0x1b,0x5e,0x61,0x93},
     UINT32_C(0x8c13ff1c),UINT32_C(0x8c13ff1e),UINT32_C(0x8c13ffc8),UINT32_C(0x8c186c8c),
     UINT32_C(0x8cf99000),UINT32_C(0x00047000)},
    /* US, T17705N V1.002. */
    {1856380u,{0xc9,0x7a,0xc5,0xa5,0xb6,0xd1,0xc2,0xea,0xff,0x76,0x1c,0xde,0x9e,0x73,0x53,0xb6,
              0xe9,0xf6,0xd2,0x85,0x3e,0xc8,0x66,0x0b,0x6e,0xa0,0xf3,0x1c,0x4d,0xc6,0x47,0xc3},
     UINT32_C(0x8c13fa9c),UINT32_C(0x8c13fa9e),UINT32_C(0x8c13fb48),UINT32_C(0x8c186e8c),
     UINT32_C(0x8cf99000),UINT32_C(0x00047000)},
    /* Germany, T17704D 18 V1.001. */
    {1855868u,{0x20,0x81,0x46,0x4d,0xda,0x70,0xa3,0xa1,0xc2,0x81,0x70,0xbf,0x82,0xfd,0xae,0x9a,
              0x08,0x95,0xe7,0x4b,0xc5,0x28,0xe7,0x81,0x2d,0xcc,0xce,0x6b,0xa6,0x22,0x26,0x41},
     UINT32_C(0x8c13ff1c),UINT32_C(0x8c13ff1e),UINT32_C(0x8c13ffc8),UINT32_C(0x8c186c8c),
     UINT32_C(0x8cf99000),UINT32_C(0x00047000)},
    /* France, T17704D 09 V1.002. */
    {1856700u,{0x36,0xe8,0xb8,0x9d,0xe0,0xa0,0x1b,0xbb,0x27,0xe2,0x4b,0x33,0x3a,0x4e,0x2e,0x23,
              0xff,0x5c,0xc3,0xfd,0xea,0x43,0x18,0x3d,0x0e,0x22,0xd2,0xf4,0x40,0x52,0x99,0x53},
     UINT32_C(0x8c14025c),UINT32_C(0x8c14025e),UINT32_C(0x8c140308),UINT32_C(0x8c186fcc),
     UINT32_C(0x8cf99000),UINT32_C(0x00047000)},
#endif
#if defined(KUI_NATIVE_GGX_ARENA) && KUI_NATIVE_GGX_ARENA
    /* Guilty Gear X, Japan T-2402M V2.000 (docs/cdda-unknown-sound-driver-
     * study.md 4.1): the game's own memory manager fills the whole SDK pool
     * with zeros. This place, below the picture buffer, is free once the
     * memory-fit row has moved that buffer and the menu tunes. */
    {1480640u,{0xbf,0xd8,0x00,0xe9,0x13,0xe3,0x94,0x0a,0x2d,0x82,0x78,0xd9,0xe6,0xe4,0x62,0x4a,
              0x4f,0xb5,0x8e,0x4a,0x00,0x3a,0x7e,0xef,0x66,0x5e,0xe9,0xa2,0xa7,0xfc,0x8d,0xc5},
     UINT32_C(0x8c01014a),UINT32_C(0x8c01014c),UINT32_C(0x8c0101ac),UINT32_C(0x8c0c65b0),
     UINT32_C(0x8cf72000),UINT32_C(0x00047000)},
#endif
#if defined(KUI_NATIVE_GGS_ARENA) && KUI_NATIVE_GGS_ARENA
    /* Its sample disc, Japan 6107937 V1.001 (section 6): the same pool, and a
     * place 0x6000 higher. The menu tune that stays ends at 0CF77000, and the
     * resident refuses a read that touches the 32 bytes under the lease
     * (native_resident_lease), so the lease cannot start right there. */
    {1419392u,{0xb9,0x12,0x6b,0x5f,0x9a,0x6e,0x90,0x6b,0x11,0xeb,0x1c,0x2e,0x64,0x4d,0x43,0x6c,
              0x5b,0x44,0xc3,0x23,0x00,0x7b,0x75,0x8e,0x06,0x71,0x12,0x26,0x4b,0x8f,0xbb,0x70},
     UINT32_C(0x8c01014a),UINT32_C(0x8c01014c),UINT32_C(0x8c0101ac),UINT32_C(0x8c0b1850),
     UINT32_C(0x8cf78000),UINT32_C(0x00047000)},
#endif
#ifdef KUI_VMU_NATIVE_HEAP_TEST_B1_ARENA_PLAN
    KUI_VMU_NATIVE_HEAP_TEST_B1_ARENA_PLAN,
#endif
};
#endif
static bool arena_plan_from(const struct fixed_plan *plans,size_t count,
    const void *image,size_t n,const uint8_t sha256[32],uint32_t load,
    struct kui_vmu_native_heap *owner,struct kui_vmu_native_heap_call *call,
    struct kui_vmu_native_heap_fixed_hook *hook) {
    if(!image || !sha256 || !owner || !call || !hook || n<2u || n>0xc00000u || (load&3u) ||
       !span(load,(uint32_t)n) ||
       overlaps((uintptr_t)image,n,(uintptr_t)owner,sizeof(*owner)) ||
       overlaps((uintptr_t)image,n,(uintptr_t)call,sizeof(*call)) ||
       overlaps((uintptr_t)image,n,(uintptr_t)hook,sizeof(*hook)) ||
       overlaps((uintptr_t)owner,sizeof(*owner),(uintptr_t)call,sizeof(*call)) ||
       overlaps((uintptr_t)owner,sizeof(*owner),(uintptr_t)hook,sizeof(*hook)) ||
       overlaps((uintptr_t)call,sizeof(*call),(uintptr_t)hook,sizeof(*hook))) return false;
    const struct fixed_plan *plan=plan_for(plans,count,n,sha256);
    if(!plan || !borrowed_call(image,n,load,plan)) return false;
    uint32_t begin=phys(plan->begin),image_begin=phys(load);
    if(((plan->begin|plan->bytes)&31u) || plan->bytes<128u || !span(plan->begin,plan->bytes) ||
       (begin<image_begin+(uint32_t)n && image_begin<begin+plan->bytes)) return false;
    *owner=(struct kui_vmu_native_heap){.version=KUI_VMU_NATIVE_HEAP_VERSION,.bytes=sizeof(*owner),
        .family=KUI_VMU_NATIVE_HEAP_ARENA,.image_bytes=(uint32_t)n,.load=load,.initializer_slot=plan->slot};
    *call=(struct kui_vmu_native_heap_call){plan->load,plan->call,plan->call+4u,plan->begin,plan->bytes};
    *hook=(struct kui_vmu_native_heap_fixed_hook){plan->slot,plan->target};
    return true;
}
bool kui_vmu_native_heap_arena_plan(const void *image,size_t n,const uint8_t sha256[32],uint32_t load,
    struct kui_vmu_native_heap *owner,struct kui_vmu_native_heap_call *call,
    struct kui_vmu_native_heap_fixed_hook *hook) {
    return arena_plan_from(arena_plans,sizeof(arena_plans)/sizeof(arena_plans[0]),
        image,n,sha256,load,owner,call,hook);
}
#if defined(KUI_NATIVE_B1_ARENA) && KUI_NATIVE_B1_ARENA
bool kui_vmu_native_heap_b1_arena_plan(const void *image,size_t n,const uint8_t sha256[32],uint32_t load,
    struct kui_vmu_native_heap *owner,struct kui_vmu_native_heap_call *call,
    struct kui_vmu_native_heap_fixed_hook *hook) {
    return arena_plan_from(b1_arena_plans,sizeof(b1_arena_plans)/sizeof(b1_arena_plans[0]),
        image,n,sha256,load,owner,call,hook);
}
#endif
/* An arena lease: its owner names only the image and the borrowed literal,
 * every allocator role is zero; begin == payload, the complete arena as both
 * heap and lease bytes, no allocator header, phase 2, one initialization, all
 * of it in RAM outside the image. Nothing is read: this is the whole proof. */
static bool arena_lease(const struct kui_vmu_native_heap_lease *l,uint32_t initializations) {
    const struct kui_vmu_native_heap *h=&l->owner;
    uint32_t roles=h->layout|h->initializer|h->initializer_target|h->allocate|h->release|
        h->dispatch_cell|h->dispatch_table|h->sentinel|h->cursor_cell|h->begin_cell|h->bytes_cell|
        h->begin_copy_cell|l->header|l->units|l->remaining;
    uint32_t image=phys(h->load),begin=phys(l->begin),slot=phys(h->initializer_slot)-image;
    return !roles && l->version==KUI_VMU_NATIVE_HEAP_VERSION && l->bytes==sizeof(*l) &&
        h->version==KUI_VMU_NATIVE_HEAP_VERSION && h->bytes==sizeof(*h) &&
        h->family==KUI_VMU_NATIVE_HEAP_ARENA && l->phase==2u &&
        initializations==1u && l->initializations==1u && l->payload==l->begin &&
        l->heap_bytes==l->lease_bytes && l->lease_bytes>=128u && !((l->begin|l->lease_bytes)&31u) &&
        span(l->begin,l->lease_bytes) && span(h->load,h->image_bytes) &&
        h->image_bytes>=4u && h->image_bytes<=0xc00000u &&
        !((h->load|h->initializer_slot)&3u) && !((h->initializer_slot^h->load)&UINT32_C(0xe0000000)) &&
        slot<=h->image_bytes-4u && (begin>=image+h->image_bytes || image>=begin+l->lease_bytes);
}
bool kui_vmu_native_heap_arena_lease(const struct kui_vmu_native_heap *owner,uint32_t begin,
    uint32_t bytes,uint32_t lease_bytes,struct kui_vmu_native_heap_lease *out) {
    if(!owner || !out || overlaps((uintptr_t)owner,sizeof(*owner),(uintptr_t)out,sizeof(*out)) ||
       bytes!=lease_bytes) return false;
    struct kui_vmu_native_heap_lease l={.version=KUI_VMU_NATIVE_HEAP_VERSION,.bytes=sizeof(l),.phase=2u,
        .initializations=1u,.owner=*owner,.begin=begin,.heap_bytes=bytes,.lease_bytes=lease_bytes,
        .payload=begin};
    if(!arena_lease(&l,1u)) return false;
    *out=l;return true;
}
static bool read_is(kui_vmu_native_heap_read read,void *ctx,uint32_t at,uint32_t expected) {
    uint32_t value;return read && !(at&3u) && span(at,4u) && read(ctx,at,&value) && value==expected;
}
static bool tail_geometry(const struct kui_vmu_native_heap_lease *l) {
    return l->payload==l->begin+l->heap_bytes-l->lease_bytes && l->header==l->payload-32u;
}
static inline __attribute__((always_inline)) bool bottom_geometry(const struct kui_vmu_native_heap_lease *l) {
    return l->header==l->begin && l->payload==l->begin+32u;
}
static bool identity(const struct kui_vmu_native_heap_lease *l,
    kui_vmu_native_heap_read read,void *ctx,uint32_t initializations) {
    const struct kui_vmu_native_heap *h=&l->owner;
    uint32_t control=phys(h->sentinel)-(KUI_VMU_NATIVE_HEAP_IS_DIRECT(h->family)?0u:4u);
    return metadata(h) && l->version==KUI_VMU_NATIVE_HEAP_VERSION && l->bytes==sizeof(*l) &&
        initializations==1u && l->initializations==1u && !(l->begin&31u) &&
        !(l->heap_bytes&31u) && KUI_VMU_NATIVE_HEAP_POOL_SPAN(span,h->family,l->begin,l->heap_bytes) &&
        l->lease_bytes && !(l->lease_bytes&31u) && l->heap_bytes>=64u &&
        l->lease_bytes<=l->heap_bytes-64u && l->units==l->lease_bytes/32u+1u &&
        l->remaining==l->heap_bytes/32u-l->units &&
        (tail_geometry(l) || bottom_geometry(l)) &&
        /* The old routing cell immediately precedes sentinel, so one span
         * excludes their exact union. Direct control starts at sentinel.
         * metadata also proves the old dispatch table lies inside the image,
         * whose complete exclusion below already protects that table. */
        !(control<phys(l->begin)+l->heap_bytes &&
          phys(l->begin)<phys(h->sentinel)+0x30u) &&
        !(phys(h->load)<phys(l->begin)+l->heap_bytes &&
          phys(l->begin)<phys(h->load)+h->image_bytes) &&
        read_is(read,ctx,h->begin_cell,l->begin) && read_is(read,ctx,h->begin_copy_cell,l->begin) &&
        read_is(read,ctx,h->bytes_cell,l->heap_bytes) &&
        /* The direct allocators' identity literals: 1.35's at +0x14C, 1.01's
         * at +0x148 (docs/cdda-early-sdk-pd107-spec.md 3.4). */
        (KUI_VMU_NATIVE_HEAP_IS_DIRECT(h->family)?
         (read_is(read,ctx,h->initializer+KUI_VMU_NATIVE_HEAP_IDENTITY_AT(h->family),h->begin_cell) &&
          read_is(read,ctx,h->initializer+KUI_VMU_NATIVE_HEAP_IDENTITY_AT(h->family)+4u,h->begin_copy_cell) &&
          read_is(read,ctx,h->initializer+KUI_VMU_NATIVE_HEAP_IDENTITY_AT(h->family)+8u,h->bytes_cell)):
         (read_is(read,ctx,h->dispatch_cell,h->dispatch_table) &&
          read_is(read,ctx,h->dispatch_table,h->allocate) &&
          read_is(read,ctx,h->dispatch_table+4u,h->release))) &&
        read_is(read,ctx,h->sentinel+4u,0u);
}
static bool fresh(const struct kui_vmu_native_heap_lease *l,
    kui_vmu_native_heap_read read,void *ctx,uint32_t initializations) {
    return identity(l,read,ctx,initializations) &&
        read_is(read,ctx,l->owner.sentinel,l->begin) &&
        read_is(read,ctx,l->owner.cursor_cell,l->owner.sentinel) &&
        read_is(read,ctx,l->begin,l->owner.sentinel) &&
        read_is(read,ctx,l->begin+4u,l->heap_bytes/32u);
}
bool kui_vmu_native_heap_fresh(const struct kui_vmu_native_heap *h,
    kui_vmu_native_heap_read read,void *ctx,uint32_t begin,uint32_t bytes,
    uint32_t initializations,uint32_t lease_bytes,struct kui_vmu_native_heap_lease *out) {
    if(!out) return false;
    struct kui_vmu_native_heap_lease l={0};
    if(h) l.owner=*h;
    l.version=KUI_VMU_NATIVE_HEAP_VERSION;l.bytes=sizeof(l);l.phase=1u;
    l.initializations=initializations;l.begin=begin;l.heap_bytes=bytes;l.lease_bytes=lease_bytes;
    if(bytes>=64u && lease_bytes && !(lease_bytes&31u) && lease_bytes<=bytes-64u &&
       KUI_VMU_NATIVE_HEAP_POOL_SPAN(span,l.owner.family,begin,bytes)) {
        l.units=lease_bytes/32u+1u;l.remaining=bytes/32u-l.units;
        l.payload=begin+bytes-lease_bytes;l.header=l.payload-32u;
    }
    if(!fresh(&l,read,ctx,initializations)) {memset(out,0,sizeof(*out));return false;}
    *out=l;return true;
}
bool kui_vmu_native_heap_preallocate(const struct kui_vmu_native_heap_lease *l,
    kui_vmu_native_heap_read read,void *ctx,uint32_t initializations) {
    return l && l->phase==1u && fresh(l,read,ctx,initializations);
}
bool kui_vmu_native_heap_postallocate(struct kui_vmu_native_heap_lease *l,
    kui_vmu_native_heap_read read,void *ctx,uint32_t initializations,uint32_t actual) {
    if(!l || l->phase!=1u || !identity(l,read,ctx,initializations) || !tail_geometry(l) || actual!=l->payload ||
       !read_is(read,ctx,l->owner.sentinel,l->begin) ||
       !read_is(read,ctx,l->owner.cursor_cell,l->owner.sentinel) ||
       !read_is(read,ctx,l->begin,l->owner.sentinel) ||
       !read_is(read,ctx,l->begin+4u,l->remaining) || !read_is(read,ctx,l->header+4u,l->units)) {
        if(l) l->phase=0u;
        return false;
    }
    l->phase=2u;return true;
}
bool kui_vmu_native_heap_bottom_fresh(const struct kui_vmu_native_heap *h,
    kui_vmu_native_heap_read read,void *ctx,uint32_t begin,uint32_t bytes,
    uint32_t initializations,uint32_t lease_bytes,struct kui_vmu_native_heap_lease *out) {
    if(!out) return false;
    struct kui_vmu_native_heap_lease l;
    if(!kui_vmu_native_heap_fresh(h,read,ctx,begin,bytes,initializations,lease_bytes,&l)) {
        memset(out,0,sizeof(*out));return false;
    }
    l.header=begin;l.payload=begin+32u;
    if(!fresh(&l,read,ctx,initializations)) {memset(out,0,sizeof(*out));return false;}
    *out=l;return true;
}
bool kui_vmu_native_heap_bottom_placeholder(struct kui_vmu_native_heap_lease *l,
    kui_vmu_native_heap_read read,void *ctx,uint32_t initializations,uint32_t actual) {
    if(!l || l->phase!=1u || !identity(l,read,ctx,initializations) || !bottom_geometry(l) ||
       actual!=l->payload+l->lease_bytes+32u ||
       !read_is(read,ctx,l->owner.sentinel,l->begin) ||
       !read_is(read,ctx,l->owner.cursor_cell,l->owner.sentinel) ||
       !read_is(read,ctx,l->begin,l->owner.sentinel) ||
       !read_is(read,ctx,l->begin+4u,l->units) ||
       !read_is(read,ctx,actual-28u,l->remaining)) {
        if(l) l->phase=0u;
        return false;
    }
    l->phase=3u;return true;
}
bool kui_vmu_native_heap_bottom_allocated(struct kui_vmu_native_heap_lease *l,
    kui_vmu_native_heap_read read,void *ctx,uint32_t initializations,uint32_t actual) {
    if(!l || l->phase!=3u || !identity(l,read,ctx,initializations) || !bottom_geometry(l) ||
       actual!=l->payload ||
       !read_is(read,ctx,l->owner.sentinel,l->owner.sentinel) ||
       !read_is(read,ctx,l->owner.cursor_cell,l->owner.sentinel) ||
       !read_is(read,ctx,l->header+4u,l->units) ||
       !read_is(read,ctx,l->payload+l->lease_bytes+4u,l->remaining)) {
        if(l) l->phase=0u;
        return false;
    }
    l->phase=2u;return true;
}
bool kui_vmu_native_heap_bottom_ready(const struct kui_vmu_native_heap_lease *l,
    kui_vmu_native_heap_read read,void *ctx,uint32_t initializations) {
    if(!l || !kui_vmu_native_heap_lease_identity_valid(l,read,ctx,initializations) ||
       !bottom_geometry(l)) return false;
    uint32_t upper=l->payload+l->lease_bytes;
    return read_is(read,ctx,l->owner.sentinel,upper) &&
        read_is(read,ctx,l->owner.cursor_cell,l->owner.sentinel) &&
        read_is(read,ctx,upper,l->owner.sentinel) &&
        read_is(read,ctx,upper+4u,l->remaining);
}
bool kui_vmu_native_heap_lease_identity_valid(const struct kui_vmu_native_heap_lease *l,
    kui_vmu_native_heap_read read,void *ctx,uint32_t initializations) {
    return l && l->phase==2u && identity(l,read,ctx,initializations) &&
        read_is(read,ctx,l->header+4u,l->units);
}
bool kui_vmu_native_heap_lease_valid_with_release(const struct kui_vmu_native_heap_lease *l,
    kui_vmu_native_heap_read read,void *ctx,uint32_t initializations,uint32_t payload,
    uint32_t *release_bytes) {
    if(!kui_vmu_native_heap_lease_identity_valid(l,read,ctx,initializations)) return false;
    uint32_t alias=l->begin&UINT32_C(0xe0000000),release_begin=0u,release_end=0u;
    if(payload) {
        uint32_t at=phys(payload),begin=phys(l->begin),end=begin+l->heap_bytes,units;
        if((payload&UINT32_C(0xe0000000))!=alias || (at&31u) ||
           at<begin+32u || at>end) return false;
        release_begin=at-32u;
        uint32_t guard=phys(l->header),guard_end=phys(l->payload)+l->lease_bytes;
        if((at>=guard && at<guard_end) || !read(ctx,(release_begin|alias)+4u,&units) ||
           !units || units>(end-release_begin)/32u) return false;
        release_end=release_begin+units*32u;
        if(release_begin<guard_end && guard<release_end) return false;
    }
    uint32_t node,cursor;bool cursor_seen=false;
    if(!read(ctx,l->owner.sentinel,&node) || !read(ctx,l->owner.cursor_cell,&cursor)) return false;
    if(cursor==l->owner.sentinel) cursor_seen=true;
    uint32_t previous_end=0u;
    for(unsigned i=0;i<KUI_VMU_NATIVE_HEAP_FREE_LIMIT;i++) {
        if(node==l->owner.sentinel) {
            if(cursor_seen && release_bytes) *release_bytes=release_end-release_begin;
            return cursor_seen;
        }
        uint32_t at=phys(node),begin=phys(l->begin),units,next;
        if((payload && (node&UINT32_C(0xe0000000))!=alias) ||
           (node&31u) || !span(node,8u) || at<begin || at-begin>=l->heap_bytes ||
           (previous_end && at<previous_end) || !read(ctx,node+4u,&units) || !units ||
           units>(l->heap_bytes-(at-begin))/32u ||
           (at<phys(l->payload)+l->lease_bytes && phys(l->header)<at+units*32u) ||
           (payload && at<release_end && release_begin<at+units*32u) ||
           !read(ctx,node,&next)) return false;
        if(node==cursor) cursor_seen=true;
        previous_end=at+units*32u;node=next;
    }
    return false;
}
bool kui_vmu_native_heap_lease_valid(const struct kui_vmu_native_heap_lease *l,
    kui_vmu_native_heap_read read,void *ctx,uint32_t initializations) {
    /* No allocator manages an arena lease: its exact geometry is the proof. */
    if(l && l->owner.family==KUI_VMU_NATIVE_HEAP_ARENA) return arena_lease(l,initializations);
    return kui_vmu_native_heap_lease_valid_with_release(l,read,ctx,initializations,0u,NULL);
}
#include "vmu_native_heap_bottom_code.inc"
#if KUI_VMU_NATIVE_HEAP_REVIEWED && defined(KUI_NATIVE_PD107_DISCOVERY) && KUI_NATIVE_PD107_DISCOVERY
#if !KUI_NATIVE_PD107
#error "syMalloc 1.01's scan needs the family-7 record form (KUI_NATIVE_PD107)"
#endif
/* syMalloc 1.01 (docs/cdda-early-sdk-pd107-spec.md 3.4): K-UI's scan only,
 * run when asked and where the plain and 2.01 scans found no allocator. Its
 * initializer at 0 mod 4 is the module table's first 28 halfwords (its five
 * MOV.L loads with their registers); the loads name the cells, decoded here:
 * copy +4 R2, bytes +8 R1, begin +0xc R6, sentinel +0x14 R4, cursor +0x18
 * R2. Allocate at +0xaa and release at +0x166; then the whole module
 * against the table, whose identity literals name the same cells. */
static bool v101_candidate(const uint8_t *p,size_t n,uint32_t base,size_t at,
    struct kui_vmu_native_heap *h) {
    if((at&3u) || n-at<0x268u) return false;
    for(unsigned i=0;i<28u;i++)
        if(h16(p+at+2u*i)!=heap_v101_module_words[i]) return false;
    if(!literal(p,n,base,at+4u,2u,&h->begin_copy_cell) ||
       !literal(p,n,base,at+8u,1u,&h->bytes_cell) ||
       !literal(p,n,base,at+0xcu,6u,&h->begin_cell) ||
       !literal(p,n,base,at+0x14u,4u,&h->sentinel) ||
       !literal(p,n,base,at+0x18u,2u,&h->cursor_cell)) return false;
    h->version=KUI_VMU_NATIVE_HEAP_VERSION;h->bytes=sizeof(*h);
    h->family=KUI_VMU_NATIVE_HEAP_V101;h->layout=KUI_VMU_NATIVE_HEAP_LAYOUT_V101;
    h->image_bytes=(uint32_t)n;h->load=base;h->initializer=base+(uint32_t)at;
    h->allocate=h->initializer+0xaau;h->release=h->initializer+0x166u;
    struct heap_image image={p,n,base};
    return metadata(h) && kui_vmu_native_heap_bottom_code_valid(h,image_word,&image);
}
/* The slot and the call as for the reviewed build (kui_vmu_native_heap_discover). */
static enum kui_vmu_native_heap_result v101_slot(const void *image,size_t n,uint32_t base,
    struct kui_vmu_native_heap *found) {
    const uint8_t *p=image;
    enum {REFERENCE_LIMIT=8};
    uint32_t slots[REFERENCE_LIMIT],targets[REFERENCE_LIMIT];unsigned references=0;
    KUI_SCAN_FOR(size_t,at,0,at<n && n-at>=4u,4u,KUI_SCAN_WORD,p,n,span(h32(p+at),2u)) {
        uint32_t value=h32(p+at);
        if(span(value,2u) && phys(value)==phys(found->initializer)) {
            if(references==REFERENCE_LIMIT) return KUI_VMU_NATIVE_HEAP_AMBIGUOUS;
            slots[references]=base+(uint32_t)at;targets[references++]=value;
        }
    }
    if(references==1u) {
        found->initializer_slot=slots[0];found->initializer_target=targets[0];
    } else if(references>1u) {
        unsigned calls=0u;struct kui_vmu_native_heap chosen={0};
        for(unsigned i=0;i<references;i++) {
            struct kui_vmu_native_heap trial=*found;struct kui_vmu_native_heap_call call;
            trial.initializer_slot=slots[i];trial.initializer_target=targets[i];
            int result=call_discover(image,n,&trial,&call,0u);
            if(result<0) return KUI_VMU_NATIVE_HEAP_AMBIGUOUS;
            if(!result) continue;
            if(++calls>1u) return KUI_VMU_NATIVE_HEAP_AMBIGUOUS;
            chosen=trial;
        }
        if(calls!=1u) return KUI_VMU_NATIVE_HEAP_AMBIGUOUS;
        *found=chosen;
    }
    return KUI_VMU_NATIVE_HEAP_FOUND;
}
enum kui_vmu_native_heap_result kui_vmu_native_heap_discover_v101(
    const void *image,size_t n,uint32_t base,struct kui_vmu_native_heap *out) {
    if(!out || overlaps((uintptr_t)image,n,(uintptr_t)out,sizeof(*out)))
        return KUI_VMU_NATIVE_HEAP_INVALID;
    memset(out,0,sizeof(*out));
    if(!image || n<2u || n>0xc00000u || n>UINTPTR_MAX-(uintptr_t)image ||
       (base&3u) || !span(base,(uint32_t)n)) return KUI_VMU_NATIVE_HEAP_INVALID;
    const uint8_t *p=image;struct kui_vmu_native_heap found={0};unsigned count=0;
    KUI_SCAN_FOR(size_t,at,0,at<n && n-at>=0x268u,4u,KUI_SCAN_2FE6,p,n,h16(p+at)==0x2fe6u) {
        if(h16(p+at)!=0x2fe6u || h16(p+at+2u)!=0x7420u || h16(p+at+4u)!=0xd251u) continue;
        struct kui_vmu_native_heap h={0};
        if(!v101_candidate(p,n,base,at,&h)) continue;
        if(++count>1u) return KUI_VMU_NATIVE_HEAP_AMBIGUOUS;
        found=h;
    }
    if(!count) return KUI_VMU_NATIVE_HEAP_NONE;
    enum kui_vmu_native_heap_result result=v101_slot(image,n,base,&found);
    if(result!=KUI_VMU_NATIVE_HEAP_FOUND) return result;
    *out=found;return KUI_VMU_NATIVE_HEAP_FOUND;
}
#endif
#if KUI_VMU_NATIVE_HEAP_REVIEWED
/* A reviewed second heap start (docs/cdda-unreal-round-1.md). Unreal
 * Tournament (US UTDC.BIN, T15125N; PAL 1ST_READ.BIN, T15113D 50) starts its
 * one TAIL32 pool from two literal slots: the engine's start-up, and the
 * engine's shutdown, which stops the heap and starts the same pool again.
 * Below each slot lies the pool's end constant 0CFDD000, whose low halfword
 * D000 reads as a load of the slot; it is a constant the proved call itself
 * loads, never code. The plan names, for its exact image, the start-up slot
 * and its data word, then the second slot and its data word. Everything
 * else is proved here as for any program: the one allocator, no other
 * pointer copy, both calls with the same pool, and no other load of either
 * slot or word that names it. The reader takes its lease at the first call
 * and stops the game at any later entry to the initializer, as for every
 * game; the second call comes only from the engine's shutdown. */
static const struct reviewed_reinit {
    uint32_t bytes;uint8_t sha256[32];uint32_t slot,data,again,again_data,data_value;
} reviewed_reinits[]={
    {2609020u,{0x7d,0xa4,0x38,0x73,0x4a,0xb6,0x9a,0xa8,0x23,0x03,0x3d,0xa4,0x3d,0xca,0xda,0x5c,
               0x2f,0x7a,0x28,0x1f,0x7e,0x07,0x8d,0x20,0x18,0x9d,0x73,0x73,0xa7,0x10,0xad,0xb3},
     UINT32_C(0x8c05b17c),UINT32_C(0x8c05b178),UINT32_C(0x8c05b224),UINT32_C(0x8c05b220),UINT32_C(0x0cfdd000)},
    {2611836u,{0x10,0x1b,0x81,0x46,0x42,0x33,0x01,0x9e,0x37,0xb4,0xe6,0xc4,0xc7,0xdd,0x5b,0x93,
               0x23,0xc7,0xae,0xcf,0xd4,0x20,0x89,0xa4,0x54,0x4d,0x06,0xcc,0x32,0x3e,0x4d,0xa1},
     UINT32_C(0x8c05b1fc),UINT32_C(0x8c05b1f8),UINT32_C(0x8c05b2a4),UINT32_C(0x8c05b2a0),UINT32_C(0x0cfdd000)},
#if defined(KUI_NATIVE_HEAP_RESTART_CALL) && KUI_NATIVE_HEAP_RESTART_CALL
    /* The call rows (docs/cdda-f1-later-round-2-spec.md 3.2): the same
     * second heap start with no data word below either slot (0 for both
     * words and the value), so each call excuses no other word. The game
     * calls the initializer once at start-up and once again, through the
     * second slot, from its own routine. Each row is also in
     * include/kui/native_heap_restart.h. */
    /* Rippin' Riders (US, MK-51010) */
    {1395392u,{0x91,0x52,0x6a,0x90,0x85,0x2e,0xb2,0x21,0x34,0x30,0x17,0x8c,0x21,0xd2,0xfd,0x91,
          0xe1,0x89,0x4d,0xba,0x72,0x0e,0xaf,0x61,0xd3,0x5c,0xa7,0xc1,0x57,0x68,0x6b,0xfb},
     UINT32_C(0x8c081938),0u,UINT32_C(0x8c081a44),0u,0u},
    /* Snow Surfers (PAL, MK-5101050) */
    {1396352u,{0x96,0xb6,0xc7,0x98,0x7f,0x1b,0x4d,0xb3,0xdc,0xbc,0x84,0x22,0x40,0xb2,0x95,0x32,
          0x43,0x24,0xa2,0x64,0x4a,0x53,0x82,0x1b,0x8f,0x31,0x75,0xe8,0xe1,0x3b,0x61,0x55},
     UINT32_C(0x8c081c78),0u,UINT32_C(0x8c081d84),0u,0u},
    /* Spec Ops II: Omega Squad (PAL, T45004D 50) */
    {1004180u,{0xc8,0x56,0x46,0x2f,0x6c,0xa3,0xc0,0xf4,0x19,0x7b,0x8b,0x6f,0xff,0xd0,0x3b,0xca,
          0xe9,0x8a,0xef,0xfa,0xff,0x4a,0xf1,0xd3,0x34,0x59,0xf2,0x3d,0x94,0x6a,0xf1,0x3f},
     UINT32_C(0x8c04f2f0),0u,UINT32_C(0x8c04f3f0),0u,0u},
#endif
#if defined(KUI_NATIVE_HEAP_RESTART_DIRECT) && KUI_NATIVE_HEAP_RESTART_DIRECT
    /* docs/cdda-f1-later-round-2b-spec.md 3.2: the same call row on a
     * DIRECT32 initializer. It is also a DIRECT32 restart row below. */
    /* Cool Boarders Burrrn (J, 6107174) */
    {1232256u,{0x09,0x22,0x39,0xf9,0x49,0xfd,0x0a,0x31,0x33,0xe9,0x0b,0x0a,0xc4,0x43,0x6d,0x2e,
          0xab,0x64,0x33,0xa2,0x36,0x59,0x0a,0x68,0x0e,0x3c,0xfe,0x5a,0x4d,0xef,0x1a,0x85},
     UINT32_C(0x8c063298),0u,UINT32_C(0x8c0633a4),0u,0u},
#if KUI_NATIVE_BURRRN
    /* Cool Boarders Burrrn (J, T36901M), the full game's own R3 call. */
    {1360672u,{0xd6,0xc9,0x86,0x2b,0x8d,0x8c,0x65,0x70,0x8f,0x4d,0xd6,0x91,0x28,0xa9,0xd6,0x56,
          0x73,0xf0,0x29,0x3f,0x4e,0xf6,0x7f,0xa6,0x4c,0xb7,0xbc,0x81,0x64,0x2f,0x7d,0x06},
     UINT32_C(0x8c07bb58),0u,UINT32_C(0x8c07bc64),0u,0u},
#endif
#endif
};
static const struct reviewed_reinit *reviewed_plan(const uint8_t sha256[32],uint32_t bytes) {
    for(size_t i=0;i<sizeof(reviewed_reinits)/sizeof(reviewed_reinits[0]);i++)
        if(reviewed_reinits[i].bytes==bytes && !memcmp(reviewed_reinits[i].sha256,sha256,32u))
            return &reviewed_reinits[i];
    return NULL;
}
bool kui_vmu_native_heap_reviewed_image(const uint8_t sha256[32],uint32_t image_bytes) {
    return sha256 && reviewed_plan(sha256,image_bytes);
}
#if defined(KUI_NATIVE_HEAP_RESTART_DIRECT) && KUI_NATIVE_HEAP_RESTART_DIRECT
/* docs/cdda-f1-later-round-2b-spec.md 3.2 and 3.3: the DIRECT32 restart
 * rows. Cool Boarders Burrrn's is a call row (above): routine 0. Roadsters'
 * name the restart routine and its load of the one slot. */
static const struct direct_restart_row {
    uint32_t bytes;uint8_t sha256[32];uint32_t slot,routine,routine_load;
} direct_restart_rows[]={
    /* Cool Boarders Burrrn (J, 6107174) */
    {1232256u,{0x09,0x22,0x39,0xf9,0x49,0xfd,0x0a,0x31,0x33,0xe9,0x0b,0x0a,0xc4,0x43,0x6d,0x2e,
          0xab,0x64,0x33,0xa2,0x36,0x59,0x0a,0x68,0x0e,0x3c,0xfe,0x5a,0x4d,0xef,0x1a,0x85},UINT32_C(0x8c063298),0u,0u},
    /* Roadsters (PAL, T22901D 50) */
    {840576u,{0x3e,0xf4,0x8a,0x63,0x27,0x96,0xa9,0x51,0xb6,0x8a,0xe3,0xd5,0xb3,0x49,0x9b,0x12,
          0xca,0xa3,0xea,0xe0,0xc1,0xa3,0xa6,0xc1,0x14,0xbc,0xfd,0x46,0x52,0x22,0x59,0x5d},UINT32_C(0x8c0156b8),UINT32_C(0x8c015670),UINT32_C(0x8c01568a)},
    /* Roadsters (US, T22901N) */
    {815104u,{0x65,0x34,0xc7,0xc7,0x3a,0xbc,0x65,0x71,0x80,0x17,0x92,0x5d,0x0c,0x0a,0xf8,0x6c,
          0x3b,0x6d,0x1c,0x9e,0x09,0x40,0x7e,0xe6,0x48,0xf5,0x1a,0x5f,0xdc,0x46,0xda,0x56},UINT32_C(0x8c015538),UINT32_C(0x8c0154f0),UINT32_C(0x8c01550a)},
#if KUI_NATIVE_BURRRN
    /* Cool Boarders Burrrn (J, T36901M), the full game's own R3 call. */
    {1360672u,{0xd6,0xc9,0x86,0x2b,0x8d,0x8c,0x65,0x70,0x8f,0x4d,0xd6,0x91,0x28,0xa9,0xd6,0x56,
          0x73,0xf0,0x29,0x3f,0x4e,0xf6,0x7f,0xa6,0x4c,0xb7,0xbc,0x81,0x64,0x2f,0x7d,0x06},
     UINT32_C(0x8c07bb58),0u,0u},
#endif
};
static const struct direct_restart_row *direct_restart_row(const uint8_t sha256[32],uint32_t bytes) {
    for(size_t i=0;i<sizeof(direct_restart_rows)/sizeof(direct_restart_rows[0]);i++)
        if(direct_restart_rows[i].bytes==bytes && !memcmp(direct_restart_rows[i].sha256,sha256,32u))
            return &direct_restart_rows[i];
    return NULL;
}
bool kui_vmu_native_heap_restart_direct_image(const uint8_t sha256[32],uint32_t image_bytes) {
    return sha256 && direct_restart_row(sha256,image_bytes);
}
#endif
#if defined(KUI_NATIVE_HEAP_RESTART_CALL) && KUI_NATIVE_HEAP_RESTART_CALL
bool kui_vmu_native_heap_restart_call_image(const uint8_t sha256[32],uint32_t image_bytes) {
    const struct reviewed_reinit *plan=sha256?reviewed_plan(sha256,image_bytes):NULL;
    return plan && !plan->data;
}
#endif
/* The slot holds the initializer and the word below it is the plan's data
 * word, whose low halfword is exactly a load of the slot. */
static bool reviewed_slot(const uint8_t *p,size_t n,uint32_t base,const struct kui_vmu_native_heap *found,
    uint32_t slot,uint32_t data,uint32_t value,struct kui_vmu_native_heap *out) {
    size_t at,word;
#if defined(KUI_NATIVE_HEAP_RESTART_CALL) && KUI_NATIVE_HEAP_RESTART_CALL
    /* A call row's slot has no data word: only the initializer. */
    if(!data) {
        if(!index(slot,base,n,4u,&at) || phys(h32(p+at))!=phys(found->initializer)) return false;
        *out=*found;out->initializer_slot=slot;out->initializer_target=h32(p+at);
        return true;
    }
#endif
    if(data!=slot-4u || !index(slot,base,n,4u,&at) || !index(data,base,n,4u,&word) ||
       h32(p+word)!=value || phys(h32(p+at))!=phys(found->initializer)) return false;
    uint16_t op=h16(p+word);
    if((op&0xf000u)!=0xd000u || ((data+4u)&~3u)+4u*(op&255u)!=slot) return false;
    *out=*found;out->initializer_slot=slot;out->initializer_target=h32(p+at);
    return true;
}
bool kui_vmu_native_heap_reviewed_reinit(const void *image,size_t n,uint32_t base,
    const uint8_t sha256[32],struct kui_vmu_native_heap *out,struct kui_vmu_native_heap_call *call) {
    if(!image || !sha256 || !out || !call || n>UINT32_MAX ||
       overlaps((uintptr_t)image,n,(uintptr_t)out,sizeof(*out)) ||
       overlaps((uintptr_t)image,n,(uintptr_t)call,sizeof(*call)) ||
       overlaps((uintptr_t)out,sizeof(*out),(uintptr_t)call,sizeof(*call))) return false;
    const struct reviewed_reinit *plan=reviewed_plan(sha256,(uint32_t)n);
    struct kui_vmu_native_heap ordinary;
    if(!plan || kui_vmu_native_heap_discover(image,n,base,&ordinary)!=KUI_VMU_NATIVE_HEAP_AMBIGUOUS)
        return false;
    /* The one allocator, found as the discovery above finds it. */
    const uint8_t *p=image;struct kui_vmu_native_heap found={0};unsigned count=0;
    KUI_SCAN_FOR(size_t,at,0,at<n && n-at>=0x1d0u,2u,KUI_SCAN_2FE6|KUI_SCAN_741F,p,n,h16(p+at)==0x2fe6u || h16(p+at)==0x741fu) {
        uint16_t op=h16(p+at);
        bool dispatch=op==0x2fe6u && h16(p+at+2u)==0x6e53u;
        if(!dispatch && op!=0x741fu) continue;
        struct kui_vmu_native_heap h={0};
        if(dispatch?!candidate(p,n,base,at,&h):!direct_candidate(p,n,base,at,&h)) continue;
        if(++count>1u) return false;
        found=h;
    }
#if defined(KUI_NATIVE_HEAP_RESTART_DIRECT) && KUI_NATIVE_HEAP_RESTART_DIRECT
    /* docs/cdda-f1-later-round-2b-spec.md 3.2: a DIRECT32 allocator for a
     * listed DIRECT32 call row only. */
    const struct direct_restart_row *direct=direct_restart_row(sha256,(uint32_t)n);
    if(count!=1u || (found.family!=KUI_VMU_NATIVE_HEAP_TAIL32 &&
       !(found.family==KUI_VMU_NATIVE_HEAP_DIRECT32 && direct && !direct->routine))) return false;
#else
    if(count!=1u || found.family!=KUI_VMU_NATIVE_HEAP_TAIL32) return false;
#endif
    /* Exactly the plan's two pointer copies. */
    unsigned references=0u;
    KUI_SCAN_FOR(size_t,at,0,at<n && n-at>=4u,4u,KUI_SCAN_WORD,p,n,span(h32(p+at),2u)) {
        uint32_t value=h32(p+at),address=base+(uint32_t)at;
        if(!span(value,2u) || phys(value)!=phys(found.initializer)) continue;
        if(address!=plan->slot && address!=plan->again) return false;
        ++references;
    }
    struct kui_vmu_native_heap first,second;struct kui_vmu_native_heap_call a,b;
    if(references!=2u ||
       !reviewed_slot(p,n,base,&found,plan->slot,plan->data,plan->data_value,&first) ||
       !reviewed_slot(p,n,base,&found,plan->again,plan->again_data,plan->data_value,&second) ||
       call_discover(image,n,&first,&a,plan->data)!=1 ||
       call_discover(image,n,&second,&b,plan->again_data)!=1 ||
       a.entry_begin!=b.entry_begin || a.entry_bytes!=b.entry_bytes) return false;
    *out=first;*call=a;return true;
}
#if KUI_NATIVE_TWIN_START
/* docs/cdda-early-sdk-leftovers-spec.md 3.2: a twin start-up row. The
 * program holds two identical copies of the system start-up, each with its
 * own initializer slot and API call: the first runs at a cold start, the
 * second at every restart (docs/cdda-shutokou-trial-study.md). K-UI keeps the
 * first copy's slot, and its launch check asks the reader for the bits of a
 * second heap call and of the DIRECT32 replay. */
static const struct kui_vmu_native_twin_start twin_start_rows[]={
    /* Shutokou Battle (J, trial, 6107134 V1.002) */
    {1089504u,{0xe7,0xd6,0x1e,0x11,0xa1,0xe9,0x17,0xc7,0x65,0x2d,0xce,0x94,0x4e,0x75,0x33,0x81,
               0x73,0xff,0x0b,0x82,0x9c,0xa0,0xeb,0x04,0x62,0x5f,0x0b,0x9b,0xad,0xa7,0xea,0x41},
     UINT32_C(0x8c010278),UINT32_C(0x8c0101e8),UINT32_C(0x8c010418),UINT32_C(0x8c010388),
     UINT32_C(0x8c42caa0),UINT32_C(0x00bd3560),UINT32_C(0x8c01020a),UINT32_C(0x8c0103aa)},
#ifdef KUI_VMU_NATIVE_TWIN_START_TEST_ROWS
    KUI_VMU_NATIVE_TWIN_START_TEST_ROWS,
#endif
};
const struct kui_vmu_native_twin_start *kui_vmu_native_twin_start_row(
    const uint8_t sha256[32],uint32_t image_bytes) {
    for(size_t i=0;sha256 && i<sizeof(twin_start_rows)/sizeof(twin_start_rows[0]);i++)
        if(twin_start_rows[i].bytes==image_bytes && !memcmp(twin_start_rows[i].sha256,sha256,32u))
            return &twin_start_rows[i];
    return NULL;
}
bool kui_vmu_native_heap_twin_start(const void *image,size_t n,uint32_t base,
    const uint8_t sha256[32],struct kui_vmu_native_heap *out) {
    if(!image || !sha256 || !out || n>UINT32_MAX ||
       overlaps((uintptr_t)image,n,(uintptr_t)out,sizeof(*out))) return false;
    const struct kui_vmu_native_twin_start *row=kui_vmu_native_twin_start_row(sha256,(uint32_t)n);
    struct kui_vmu_native_heap ordinary;
    if(!row || kui_vmu_native_heap_discover(image,n,base,&ordinary)!=KUI_VMU_NATIVE_HEAP_AMBIGUOUS)
        return false;
    /* The one allocator, found as the discovery finds it: DIRECT32. */
    const uint8_t *p=image;struct kui_vmu_native_heap found={0};unsigned count=0;
    KUI_SCAN_FOR(size_t,at,0,at<n && n-at>=0x1d0u,2u,KUI_SCAN_2FE6|KUI_SCAN_741F,p,n,
        h16(p+at)==0x2fe6u || h16(p+at)==0x741fu) {
        uint16_t op=h16(p+at);
        bool dispatch=op==0x2fe6u && h16(p+at+2u)==0x6e53u;
        if(!dispatch && op!=0x741fu) continue;
        struct kui_vmu_native_heap h={0};
        if(dispatch?!candidate(p,n,base,at,&h):!direct_candidate(p,n,base,at,&h)) continue;
        if(++count>1u) return false;
        found=h;
    }
    if(count!=1u || found.family!=KUI_VMU_NATIVE_HEAP_DIRECT32) return false;
    /* Exactly the row's two pointer copies. */
    unsigned references=0u;
    KUI_SCAN_FOR(size_t,at,0,at<n && n-at>=4u,4u,KUI_SCAN_WORD,p,n,span(h32(p+at),2u)) {
        uint32_t value=h32(p+at),address=base+(uint32_t)at;
        if(!span(value,2u) || phys(value)!=phys(found.initializer)) continue;
        if(address!=row->slot && address!=row->twin_slot) return false;
        ++references;
    }
    /* Both calls proved, each at the row's address, each with the row's pool. */
    struct kui_vmu_native_heap kept,twin;struct kui_vmu_native_heap_call a,b;
    if(references!=2u ||
       !reviewed_slot(p,n,base,&found,row->slot,0u,0u,&kept) ||
       !reviewed_slot(p,n,base,&found,row->twin_slot,0u,0u,&twin) ||
       call_discover(image,n,&kept,&a REVIEWED_SKIP(0u))!=1 ||
       call_discover(image,n,&twin,&b REVIEWED_SKIP(0u))!=1 ||
       a.call!=row->call || b.call!=row->twin_call ||
       a.entry_begin!=row->pool || a.entry_bytes!=row->pool_bytes ||
       b.entry_begin!=row->pool || b.entry_bytes!=row->pool_bytes) return false;
    *out=kept;return true;
}
#endif
/* Reviewed start-up pools (docs/cdda-f1-pool-table.md, 7.1 and 7.2). For
 * each listed program the ordinary call proof stops at an instruction it
 * cannot follow, so it finds no call. The host review of each row ran the
 * program's start-up on a model of the processor to this call, under six
 * seeds for every unknown (section 5.2): the pool, the caller and the stack
 * are the row's every time. The row names the load of the initializer's
 * slot, the JSR through that register and the pool the call passes. The
 * proved extent of each listed program is its whole file, and K-UI's key
 * for a stored row record names the table's version (games_native_repeat.inc):
 * a change to a listed row's values raises it. The reader's hook compares
 * the game's real R4, R5 and PR with the record before any lease. */
struct start_row {
    uint32_t bytes;uint8_t sha256[32];uint32_t load,call,begin,pool_bytes;
#if defined(KUI_NATIVE_ZERO_TAIL) && KUI_NATIVE_ZERO_TAIL
    /* A zero-tail row (docs/cdda-f1-later-round-1-spec.md 3.4): the whole
     * file's size. Its bytes and SHA-256 are the prefix's, which ends where
     * the row's pool begins. 0 in every other row: its extent is its file. */
    uint32_t whole;
#endif
};
/* The field's value in a row; nothing without the switch. */
#if defined(KUI_NATIVE_ZERO_TAIL) && KUI_NATIVE_ZERO_TAIL
#define START_ROW_WHOLE(n) ,n
#else
#define START_ROW_WHOLE(n)
#endif
#if defined(KUI_NATIVE_MH2_WRAPPER) && KUI_NATIVE_MH2_WRAPPER
enum {MH2_ROW=0};
#endif
static const struct start_row start_rows[]={
#if defined(KUI_NATIVE_MH2_WRAPPER) && KUI_NATIVE_MH2_WRAPPER
    /* Marionette Handler 2 (J, T2204M). The caller's load and JSR are
     * distinct from the thunk's load of the actual initializer slot. */
    [MH2_ROW]={1650382u,{0x45,0x26,0x09,0x0c,0xb9,0x08,0x40,0x37,0x05,0x18,0xbe,0xb4,0x04,0xfe,0x1e,0xc4,
                         0x5c,0x6a,0xa2,0x0e,0xf0,0x24,0x7c,0x46,0x13,0x45,0x73,0xa5,0x95,0xa9,0x69,0xbf},
     UINT32_C(0x8c049610),UINT32_C(0x8c049612),UINT32_C(0x8c3c9fc0),UINT32_C(0x00c36040)START_ROW_WHOLE(0u)},
#endif
#if defined(KUI_NATIVE_VIVA_START) && KUI_NATIVE_VIVA_START
    /* Viva Rock Vegas (Europe, T-45003D-50), R13 saved across two calls. */
    {1581356u,{0xde,0x2e,0x2d,0x76,0xfb,0x01,0xb5,0x0d,0xf1,0xb8,0x2b,0x51,0x57,0x6f,0xcb,0xad,
               0x88,0xb3,0x26,0x64,0x48,0xa4,0x80,0x11,0x33,0x31,0x7b,0x54,0x17,0x8b,0x88,0x4c},
#if defined(KUI_NATIVE_VIVA_STACK) && KUI_NATIVE_VIVA_STACK
    /* docs/cdda-viva-stack-spec.md 3: the stage's memory-fit row cuts the
     * pool's RAM end to 0CFF0000, 64 KiB below the stack it moves there. */
     UINT32_C(0x8c0b1480),UINT32_C(0x8c0b14d0),UINT32_C(0x8c20b4e0),UINT32_C(0x00de4b20)START_ROW_WHOLE(0u)},
#else
     UINT32_C(0x8c0b1480),UINT32_C(0x8c0b14d0),UINT32_C(0x8c20b4e0),UINT32_C(0x00df4b20)START_ROW_WHOLE(0u)},
#endif
#endif
#if defined(KUI_NATIVE_VPOINT) && KUI_NATIVE_VPOINT
    /* Vanishing Point PAL and US have a real, cleared pool. Neither
     * executable is shortened. Both require the paired clear proof. */
    {1514304u,KUI_VPOINT_PAL_SHA,0x8c08b734u,0x8c08b738u,0x8c900000u,0x006f0000u START_ROW_WHOLE(0u)},
    {1512224u,KUI_VPOINT_US_SHA,0x8c08b734u,0x8c08b738u,0x8c900000u,0x006f0000u START_ROW_WHOLE(0u)},
#endif
#if defined(KUI_NATIVE_POOL_BUFFERS) && KUI_NATIVE_POOL_BUFFERS
    /* 4 Wheel Thunder (Europe and US), as the short start hands them over.
     * The JSR reaches the initializer through two tail jumps; the inner ones
     * are in native_pool_buffers.h. */
    {3629280u,KUI_POOL_BUFFERS_EU_SHA,0x8c015d80u,0x8c015d82u,0x8c3a6100u,0x00c41860u START_ROW_WHOLE(0u)},
    {3629088u,KUI_POOL_BUFFERS_US_SHA,0x8c015d80u,0x8c015d82u,0x8c3a6040u,0x00c41920u START_ROW_WHOLE(0u)},
#endif
#if defined(KUI_NATIVE_LAKE13) && KUI_NATIVE_LAKE13
    /* Lake Masters Pro Dreamcast Plus (C-L kit C). The second D7CC is a literal. */
    {KUI_LAKE13_BYTES,KUI_LAKE13_SHA256,
     0x8c0107dcu,0x8c0107e8u,0x8c2bc080u,0x00d43f80u START_ROW_WHOLE(0u)},
#endif
#if defined(KUI_NATIVE_AIRFORCE) && KUI_NATIVE_AIRFORCE
    /* 032-T9502M-AIRFORCE-DELTA */
    {1641376u,{0x52,0x3d,0x8f,0xd7,0xef,0x31,0xee,0xa7,0x0e,0x3e,0x97,0x8c,0x93,0xa4,0x05,0x9a,
               0x54,0x28,0xc7,0x55,0xd9,0x42,0x7f,0x93,0x56,0x79,0x80,0x7a,0xa0,0x3b,0x05,0xda},
     0x8c01ff42u,0x8c01ff4eu,0x8c988a00u,0x00677600u START_ROW_WHOLE(0u)},
    /* 033-T9501N-AIRFORCE-DELTA */
    {1639040u,{0xed,0xfd,0x6a,0x06,0x91,0x57,0xe5,0x7a,0x71,0x96,0x6d,0xa0,0x14,0xe6,0xd2,0x74,
               0x92,0x57,0xa2,0x6d,0x16,0x05,0x80,0xd3,0xd1,0x77,0x73,0xaa,0x5a,0xcb,0xdd,0x74},
     0x8c01fef6u,0x8c01ff02u,0x8c986f00u,0x00679100u START_ROW_WHOLE(0u)},
    /* 220-T9501N-50-DEADLY-SKIES */
    {1864896u,{0xd6,0x20,0x70,0x8a,0x91,0x1c,0x5a,0xbf,0x47,0x0f,0xeb,0xfc,0x19,0x92,0xef,0xe6,
               0xce,0xc5,0x6e,0xb4,0xeb,0x45,0xb3,0xd9,0x5b,0x8e,0x17,0x6d,0x12,0xa8,0x2c,0xbc},
     0x8c01fefeu,0x8c01ff0au,0x8c9b4fa0u,0x0064b060u START_ROW_WHOLE(0u)},
#endif
#if defined(KUI_NATIVE_HYDRO_US) && KUI_NATIVE_HYDRO_US
    /* Hydro Thunder (US, T-9702N V1.002; docs/cdda-sound-memory-games-study.md
     * 8.5). K-UI's builder alone: the stage takes the record without the row. */
    {1922582u,{0x57,0x49,0x21,0x1d,0xaa,0x4b,0xb3,0x71,0xe4,0xd9,0xda,0x4f,0x60,0x0b,0xcd,0xa3,
               0x8f,0xb5,0xb4,0xc1,0xb1,0x45,0x07,0x62,0xf7,0x2a,0x58,0xef,0x33,0x7f,0xb1,0xdc},
     UINT32_C(0x8c0a8970),UINT32_C(0x8c0a897c),UINT32_C(0x8c3f1d00),UINT32_C(0x00c0e300)START_ROW_WHOLE(0u)},
#endif
    /* Hydro Thunder (PAL, T-9702D-50) */
    {1888290u,{0xd6,0xe4,0xe7,0x48,0x28,0x28,0x1c,0xd0,0x63,0x66,0xc5,0xd1,0x9d,0x8b,0x30,0xd3,
               0x3c,0x01,0x66,0x77,0x28,0x8a,0x1b,0xed,0x24,0x3a,0xb1,0x87,0x44,0x3e,0x8c,0x2c},
     UINT32_C(0x8c09642e),UINT32_C(0x8c09643a),UINT32_C(0x8c3f32e0),UINT32_C(0x00c0cd20)START_ROW_WHOLE(0u)},
    /* Monaco Grand Prix (US, 17701N) */
    {1399652u,{0xae,0xdd,0xd1,0xf5,0xf6,0xab,0x7e,0x47,0x07,0xd2,0x60,0x81,0x67,0xd7,0xa3,0xa2,
               0xaf,0xd7,0x0d,0x73,0x99,0xd0,0x3d,0x40,0x85,0xba,0x17,0x51,0x6b,0x36,0xea,0x50},
     UINT32_C(0x8c0cd79a),UINT32_C(0x8c0cd7a2),UINT32_C(0x8c44eda0),UINT32_C(0x00bb1260)START_ROW_WHOLE(0u)},
    /* Monaco Grand Prix Racing Simulation 2 (PAL, 17701D) */
    {1399876u,{0x24,0xd6,0x93,0xe6,0xe9,0x43,0xc4,0xac,0xbb,0xd5,0xfe,0x30,0x71,0x17,0x1f,0x8b,
               0x2f,0xd7,0xeb,0xd3,0x43,0x18,0x54,0xad,0x34,0x6b,0x6d,0x5a,0x53,0xa2,0x3b,0x5a},
     UINT32_C(0x8c0cd87a),UINT32_C(0x8c0cd882),UINT32_C(0x8c44ee80),UINT32_C(0x00bb1180)START_ROW_WHOLE(0u)},
#if defined(KUI_NATIVE_PD107_DISCOVERY) && KUI_NATIVE_PD107_DISCOVERY
    /* Monaco Grand Prix Racing Simulation 2 (J, T17701M): syMalloc 1.01
     * (family 7), K-UI's record builder only
     * (docs/cdda-early-sdk-pd107-round-4-spec.md 3.6) */
    {1678946u,{0xb1,0xd4,0x5e,0x4b,0x00,0xd2,0x5b,0xc8,0xd0,0x37,0xfe,0x8f,0x0a,0x71,0x2a,0xa9,
               0x4c,0x23,0x26,0x1c,0xbc,0x79,0x3a,0xf0,0xa8,0x7c,0x81,0xfa,0xcc,0x64,0x78,0x15},
     UINT32_C(0x8c0f4814),UINT32_C(0x8c0f481c),UINT32_C(0x8c4a2860),UINT32_C(0x00b5d7a0)START_ROW_WHOLE(0u)},
#endif
    /* PenPen (PAL, T15103D-50) */
    {2286684u,{0xaf,0x54,0x2a,0xce,0x65,0xdb,0xd5,0xdc,0x17,0x1c,0x38,0x3e,0x3e,0x0a,0x35,0x60,
               0x5a,0x44,0x06,0xc8,0x54,0xfe,0xbe,0xab,0x12,0x60,0x9d,0x7a,0x26,0x49,0x00,0x64},
     UINT32_C(0x8c0101b6),UINT32_C(0x8c0101c2),UINT32_C(0x8c23e460),UINT32_C(0x00c01ba0)START_ROW_WHOLE(0u)},
    /* PenPen TriIcelon (US, T15105N) */
    {2287804u,{0xe1,0xf1,0x6c,0xe1,0xd4,0x6c,0xba,0x45,0x8b,0x26,0xf3,0xb7,0x91,0xa6,0xf2,0x93,
               0x9f,0xcc,0x54,0xe0,0x64,0xb8,0x0c,0x75,0xc1,0x3d,0xac,0x9b,0x45,0x83,0xc5,0x9d},
     UINT32_C(0x8c0101b6),UINT32_C(0x8c0101c2),UINT32_C(0x8c23e8c0),UINT32_C(0x00c01740)START_ROW_WHOLE(0u)},
    /* NFL Blitz 2001 (US, T9712N) */
    {1955320u,{0x34,0x2a,0x9a,0x09,0x7c,0x38,0x78,0x00,0xd2,0xdf,0x7f,0xf0,0x17,0xe5,0xcc,0xa7,
               0x16,0x4a,0x75,0x17,0x56,0x00,0x6f,0xea,0x65,0xa8,0x85,0x52,0x3b,0xc3,0x50,0x07},
     UINT32_C(0x8c11542a),UINT32_C(0x8c115432),UINT32_C(0x8c493fe0),UINT32_C(0x00b6c020)START_ROW_WHOLE(0u)},
#if defined(KUI_NATIVE_ZERO_TAIL) && KUI_NATIVE_ZERO_TAIL
    /* The zero-tail rows (docs/cdda-f1-later-round-1-spec.md 3.4): K-UI's
     * record builder only. The two Star Wars Demolition rows are syMalloc
     * 2.01's (family 5). */
#if defined(KUI_NATIVE_V8J) && KUI_NATIVE_V8J
    /* Vigilante 8: Second Battle (Japan). Same closed-form DIRECT32
     * startup as US and PAL, with its own P2 and restart evidence. */
    {V8J_PROGRAM_BYTES,V8J_DIGEST,
     UINT32_C(0x8c05b788),UINT32_C(0x8c05b78a),UINT32_C(0x8c354400),UINT32_C(0x00ca7c00),3556324u},
#endif
    /* Vigilante 8: Second Offense (PAL, T13002D) */
    {3400128u,{0x68,0x80,0x6c,0x19,0x08,0x4e,0x33,0xa9,0x22,0x83,0x59,0x45,0x4d,0xbc,0x23,0x02,
               0xbc,0x3e,0x08,0x14,0x5b,0x98,0xc4,0x32,0x4d,0x29,0x93,0x52,0x39,0x49,0x8a,0x73},
     UINT32_C(0x8c05bac8),UINT32_C(0x8c05baca),UINT32_C(0x8c34e1c0),UINT32_C(0x00cade40),3531172u},
    /* Vigilante 8: Second Offense (US, T13002N) */
    {3399328u,{0x66,0x72,0x1a,0x60,0x4d,0x9f,0x75,0x82,0xcb,0x65,0x91,0x71,0x70,0xda,0x5e,0xbe,
               0xfc,0xd9,0x9b,0x4a,0x2f,0x67,0x03,0x45,0x19,0x9e,0x2f,0xd8,0x80,0x8d,0xf6,0x08},
     UINT32_C(0x8c05bac8),UINT32_C(0x8c05baca),UINT32_C(0x8c34dea0),UINT32_C(0x00cae160),3530372u},
    /* Star Wars Demolition (PAL, T13010D-05) */
    {3681216u,{0x50,0x0f,0xe6,0x62,0x32,0xdb,0xf6,0xa3,0x5c,0xd5,0x4d,0x78,0x14,0xb4,0xf4,0x67,
               0xeb,0x8e,0x6a,0xe5,0x77,0x7a,0xc2,0xdc,0x6b,0x32,0x1f,0x12,0xe8,0x0d,0xe4,0x31},
     UINT32_C(0x8c0c088a),UINT32_C(0x8c0c088c),UINT32_C(0x8c392bc0),UINT32_C(0x00c69440),3812260u},
    /* Star Wars Demolition (US, T23003N) */
    {3682176u,{0xfe,0x89,0x0c,0x81,0x84,0x83,0xc4,0x27,0x88,0x79,0x60,0x30,0xc4,0x8c,0xdf,0xc1,
               0x2d,0xba,0x6b,0x69,0x46,0x90,0x33,0x1f,0x54,0xe3,0x3a,0x91,0x21,0x8a,0x8c,0xed},
     UINT32_C(0x8c0c0c2a),UINT32_C(0x8c0c0c2c),UINT32_C(0x8c392f80),UINT32_C(0x00c69080),3813220u},
#if defined(KUI_NATIVE_ENTRY_ROOT) && KUI_NATIVE_ENTRY_ROOT
    /* Group E round 1 (docs/cdda-group-e-round-1-spec.md 3.3): Re-Volt's
     * zero-tail rows, with layout rule D9 (the entry root). */
    /* Re-Volt (PAL, T8107D-50) */
    {2809024u,{0x35,0x3d,0x70,0xbe,0x96,0xa5,0x4b,0xac,0x7d,0x27,0xde,0x0e,0x8c,0xf4,0xa3,0x24,
               0x96,0x04,0xf8,0xb9,0x60,0x87,0x54,0x99,0x9e,0xde,0x5b,0xe8,0x95,0x84,0xe6,0x79},
     UINT32_C(0x8c078678),UINT32_C(0x8c078680),UINT32_C(0x8c2bdcc0),UINT32_C(0x00d42340),2940068u},
    /* Re-Volt (J, T-8101M) */
    {2809440u,{0xf6,0x4a,0xe1,0x48,0xd8,0xed,0x2d,0x50,0x7d,0x5c,0xed,0x9f,0xce,0xd7,0xb4,0x01,
               0x7f,0x40,0xda,0x92,0x4d,0x2d,0x57,0xc3,0x09,0xd8,0xaf,0x4f,0xc7,0xfc,0x9e,0x94},
     UINT32_C(0x8c078678),UINT32_C(0x8c078680),UINT32_C(0x8c2bde60),UINT32_C(0x00d421a0),2940484u},
    /* Re-Volt (US, T-8109N) */
    {2806112u,{0xcd,0x3c,0xee,0x4b,0x22,0x38,0x3c,0x21,0x8d,0xff,0xad,0x0a,0xfd,0xab,0xdb,0x03,
               0xa8,0xf4,0x64,0x03,0xff,0x4f,0x62,0xce,0x01,0xa4,0x53,0x96,0x4b,0x0d,0x6a,0x21},
     UINT32_C(0x8c0785d8),UINT32_C(0x8c0785e0),UINT32_C(0x8c2bd160),UINT32_C(0x00d42ea0),2937156u},
#endif
#endif
#if defined(KUI_NATIVE_PD202_DISCOVERY) && KUI_NATIVE_PD202_DISCOVERY
    /* Cleopatra Fortune (Japan, T16603M; docs/cdda-cleopatra-study.md 1.3).
     * The pool's size comes through a NEG, which the call proof does not
     * follow. K-UI's builder alone; its own trial reader. */
    {558756u,{0x84,0x8f,0xee,0xfa,0xa1,0x77,0xdf,0x2f,0xdf,0xb0,0x82,0xc2,0xd9,0xbe,0xcb,0x53,
              0xf4,0xcf,0xd2,0xc2,0x77,0x91,0xba,0x5d,0xf1,0x10,0xf6,0xcc,0xdf,0x16,0x65,0x8d},
     UINT32_C(0x8c03b4ce),UINT32_C(0x8c03b4da),UINT32_C(0x8c18c940),UINT32_C(0x00e736c0)START_ROW_WHOLE(0u)},
#endif
#if defined(KUI_NATIVE_LATE_ROUTE) && KUI_NATIVE_LATE_ROUTE
    /* The late-route rows (docs/cdda-f1-later-round-3-spec.md 3.2): K-UI's
     * record builder only; each is also listed in
     * include/kui/native_sdk_sci_late.h. */
#if defined(KUI_NATIVE_REDLINE) && KUI_NATIVE_REDLINE
    /* Redline Racer (Japan), pd 1.09, one DIRECT32 start before the vector copy. */
    {901280u,{0xad,0x84,0xbc,0x99,0x53,0x0a,0x38,0x68,0x9f,0xb6,0x01,0x3e,0xcc,0x7b,0x83,0x25,
              0xe7,0x02,0x7c,0x3e,0x68,0x58,0x7b,0x5a,0x65,0x06,0x6c,0x47,0x38,0x80,0xef,0x85},
     UINT32_C(0x8c097f22),UINT32_C(0x8c097f24),UINT32_C(0x8c221fa0),UINT32_C(0x00dde060)START_ROW_WHOLE(0u)},
#endif
    /* Suzuki Alstare Extreme Racing (PAL, T17703D-50) */
    {1033152u,{0x35,0xd3,0x05,0x71,0x47,0x69,0xc5,0x0f,0xd2,0x2a,0xc3,0x07,0x7e,0x76,0x50,0xc3,
               0xc5,0x7c,0x84,0xa4,0x0c,0x65,0x16,0x60,0x85,0xe2,0xfc,0x6c,0x71,0xbf,0xe4,0x8a},
     UINT32_C(0x8c0aa8b8),UINT32_C(0x8c0aa8c0),UINT32_C(0x8c23f500),UINT32_C(0x00dc0b00)START_ROW_WHOLE(0u)},
    /* Suzuki Alstare Extreme Racing (US, T17703N) */
    {1032768u,{0x41,0xd5,0xfb,0xc3,0xfc,0xb4,0xac,0x61,0x9a,0x79,0x67,0x0e,0x1f,0x0d,0x26,0x9e,
               0x3e,0x4e,0x67,0x36,0xa7,0xa1,0x78,0xf1,0xc7,0xf8,0x44,0x74,0x7c,0x2b,0x9e,0xcd},
     UINT32_C(0x8c0aaa98),UINT32_C(0x8c0aaaa0),UINT32_C(0x8c23f3e0),UINT32_C(0x00dc0c20)START_ROW_WHOLE(0u)},
#if defined(KUI_NATIVE_ZERO_TAIL) && KUI_NATIVE_ZERO_TAIL
    /* Dave Mirra Freestyle BMX (PAL, T8120D-50): a zero-tail row */
    {3712448u,{0x1c,0x4d,0xbf,0x14,0x5e,0x15,0xaf,0x17,0x20,0x7d,0x86,0x96,0xdc,0x77,0xf3,0xa8,
               0xde,0xc1,0x9a,0xf1,0x0f,0x37,0xb0,0x1f,0x4b,0xa9,0x5a,0x11,0x74,0xc5,0x1d,0x17},
     UINT32_C(0x8c1417cc),UINT32_C(0x8c1417d4),UINT32_C(0x8c39a5c0),UINT32_C(0x00c65a40),3843492u},
    /* Dave Mirra Freestyle BMX (US, T-8120N): a zero-tail row */
    {3755200u,{0xbe,0x0e,0xb2,0xe3,0x68,0x9d,0xa9,0x22,0xbf,0x01,0x51,0x4d,0x96,0x0f,0xfe,0xa3,
               0x05,0x68,0x9a,0xa6,0xbd,0x67,0x21,0xab,0x77,0x51,0x39,0xe9,0x90,0x78,0x06,0xa0},
     UINT32_C(0x8c14790c),UINT32_C(0x8c147914),UINT32_C(0x8c3a4cc0),UINT32_C(0x00c5b340),3886244u},
#endif
#endif
};
static const struct start_row *start_row_for(const uint8_t sha256[32],uint32_t bytes) {
    for(size_t i=0;i<sizeof(start_rows)/sizeof(start_rows[0]);i++)
        if(start_rows[i].bytes==bytes && !memcmp(start_rows[i].sha256,sha256,32u)) return &start_rows[i];
    return NULL;
}
bool kui_vmu_native_heap_start_row_image(const uint8_t sha256[32],uint32_t image_bytes) {
    return sha256 && start_row_for(sha256,image_bytes);
}
#if defined(KUI_NATIVE_MH2_WRAPPER) && KUI_NATIVE_MH2_WRAPPER
bool kui_vmu_native_heap_mh2_image(const uint8_t sha256[32],uint32_t image_bytes) {
    return sha256 && start_row_for(sha256,image_bytes)==&start_rows[MH2_ROW];
}
#endif
#if defined(KUI_NATIVE_LAKE13) && KUI_NATIVE_LAKE13
/* `literal` is a reviewed literal word's offset that line 7 passes over
 * (Lake Masters Pro alone), or ROW_NO_LITERAL. Without the switch the
 * function is unchanged. */
#define ROW_NO_LITERAL SIZE_MAX
#define ROW_LITERAL_PARAM ,size_t literal
#define ROW_LITERAL(x) ,x
#else
#define ROW_LITERAL_PARAM
#define ROW_LITERAL(x)
#endif
static bool row_slot_exclusive(const uint8_t *p,size_t n,const struct kui_vmu_native_heap *h,size_t at
    ROW_LITERAL_PARAM) {
    /* 7. No word naming the slot, and the row's load the slot's only
     * PC-relative consumer, as the ordinary proof requires. */
    KUI_SCAN_FOR(size_t,i,0,i<n && n-i>=2u,2u,KUI_SCAN_WORD|KUI_SCAN_MOVL,p,n,(!(i&3u) && n-i>=4u && span(h32(p+i),4u)) || (h16(p+i)&0xf000u)==0xd000u) {
        if(!(i&3u) && n-i>=4u && span(h32(p+i),4u) && phys(h32(p+i))==phys(h->initializer_slot)) return false;
        const uint16_t o=h16(p+i);
#if defined(KUI_NATIVE_LAKE13) && KUI_NATIVE_LAKE13
        if(i==literal) continue;
#endif
        if((o&0xf000u)==0xd000u && i!=at &&
           phys(((h->load+(uint32_t)i+4u)&~3u)+4u*(o&255u))==phys(h->initializer_slot)) return false;
    }
    return true;
}
/* The row's call record, only when every line holds; each line is one
 * refusal (docs/cdda-f1-pool-table.md, 7.2, lines 1 to 8). */
static bool start_row_call(const void *image,size_t n,const struct kui_vmu_native_heap *h,
    const struct start_row *row,struct kui_vmu_native_heap_call *out) {
    /* 1. The arguments. */
    if(!image || !row || !out || !metadata(h) || !h->initializer_slot || n!=h->image_bytes ||
       overlaps((uintptr_t)image,n,(uintptr_t)out,sizeof(*out))) return false;
    /* 2. The heap family; with syMalloc 1.01's scan, family 7 as well
     * (docs/cdda-early-sdk-pd107-round-4-spec.md 3.6). */
#if defined(KUI_NATIVE_VPOINT) && KUI_NATIVE_VPOINT
    const struct kui_native_vpoint *vp=kui_native_vpoint_image(n,row->sha256);
#endif
    if(h->family!=KUI_VMU_NATIVE_HEAP_TAIL32 && h->family!=KUI_VMU_NATIVE_HEAP_DIRECT32
#if defined(KUI_NATIVE_PD107_DISCOVERY) && KUI_NATIVE_PD107_DISCOVERY
       && !KUI_VMU_NATIVE_HEAP_IS_V101(h->family)
#endif
#if defined(KUI_NATIVE_ZERO_TAIL) && KUI_NATIVE_ZERO_TAIL && defined(KUI_NATIVE_HEAP_V201) && KUI_NATIVE_HEAP_V201
       /* and family 5 for a zero-tail row (round 1 spec 3.4) */
       && !(row->whole && KUI_VMU_NATIVE_HEAP_IS_V201(h->family))
#endif
#if defined(KUI_NATIVE_VPOINT) && KUI_NATIVE_VPOINT
       && !(vp && KUI_VMU_NATIVE_HEAP_IS_V201(h->family))
#endif
       ) return false;
    /* 3. The ordinary proof finds no call: neither proved (1) nor two answers (-1). */
    struct kui_vmu_native_heap_call ordinary;
    if(call_discover(image,n,h,&ordinary REVIEWED_SKIP(0u))!=0) return false;
    /* 4. The load and the call in the image, the call 2 to 16 bytes after
     * the load: the plain form. */
    if(row->load<h->load || row->call<row->load) return false;
    const size_t at=row->load-h->load,call=at+(row->call-row->load);
    if((at&1u) || at>=n || n-at<6u || row->call-row->load<2u ||
       ((row->call-row->load)&1u) || call>=n || n-call<4u) return false;
    /* 5. The load: mov.l @(disp,PC),Rn with n 0 to 3 whose literal is the
     * slot, and the slot holds the initializer. */
    const uint8_t *p=image;
#if defined(KUI_NATIVE_MH2_WRAPPER) && KUI_NATIVE_MH2_WRAPPER
    if(row==&start_rows[MH2_ROW]) {
        /* The JSR's delay slot finishes R5. Its target does exactly
         * MOV.L @(1,PC),R0 / JMP @R0 / NOP, preserving both arguments and
         * the caller's PR. Prove the inner slot before checking the outer
         * load and call below. Only the inner slot is ever hooked. */
        static const struct kui_vmu_native_heap via={
            .load=UINT32_C(0x8c010000),.initializer_slot=UINT32_C(0x8c0496c4),
            .initializer_target=UINT32_C(0x8c089464)};
        uint32_t first,bytes;
        if(n!=1650382u || h->load!=via.load || h->family!=KUI_VMU_NATIVE_HEAP_TAIL32 ||
           h->initializer_slot!=UINT32_C(0x8c08946c) || h->initializer!=UINT32_C(0x8c15ce5c) ||
           h->initializer_target!=h->initializer || h32(p+0x7946cu)!=h->initializer ||
           h32(p+0x79464u)!=UINT32_C(0x402bd001) || h16(p+0x79468u)!=0x0009u ||
           h16(p+at)!=0xd02cu || h16(p+call+2u)!=0x3548u ||
           !call_expression(p,n,&via,0x395f8u,at,call,0u,&first,&bytes) ||
           first!=row->begin || bytes!=row->pool_bytes ||
           !row_slot_exclusive(p,n,h,0x79464u ROW_LITERAL(ROW_NO_LITERAL))) return false;
        h=&via;
    }
#endif
#if defined(KUI_NATIVE_POOL_BUFFERS) && KUI_NATIVE_POOL_BUFFERS
    /* 4 Wheel Thunder (docs/cdda-4-wheel-thunder-study.md 2.3), the form of
     * the row above with one jump more. The JSR's target loads the second
     * routine's address and jumps; that routine works the pool out in R4 and
     * R5, loads the slot and jumps. Both keep the caller's PR. The inner
     * slot, the only one that is ever hooked, is proved here; the lines
     * below then check the outer load and call, on a heap whose slot is the
     * outer literal. */
    struct kui_vmu_native_heap outer;
    const struct kui_native_pool_buffers *inner=kui_native_pool_buffers_image(n,row->sha256);
    if(inner) {
        uint32_t seen;
        const size_t relay=inner->relay-h->load,jump=inner->relay_load-h->load,
            routine=inner->routine-h->load,load=inner->slot_load-h->load;
        if(h->load!=UINT32_C(0x8c010000) || h->family!=KUI_VMU_NATIVE_HEAP_TAIL32 ||
           h->initializer_slot!=inner->slot || h->initializer_target!=h->initializer ||
           /* the caller's load names the first jump */
           !literal(p,n,h->load,at,1u,&seen) || seen!=inner->relay ||
           /* the first jump: its load names the second routine, JMP @R1 */
           jump-relay>8u || !literal(p,n,h->load,jump,1u,&seen) || seen!=inner->routine ||
           h16(p+jump+4u)!=0x412bu ||
           /* the second routine: its load is the slot's, JMP @R3 */
           load-routine>16u || !literal(p,n,h->load,load,3u,&seen) || seen!=h->initializer ||
           ((inner->slot_load+4u)&~3u)+4u*(h16(p+load)&255u)!=inner->slot || h16(p+load+8u)!=0x432bu ||
           /* and nothing else loads the slot */
           !row_slot_exclusive(p,n,h,load ROW_LITERAL(ROW_NO_LITERAL))) return false;
        outer=*h;outer.initializer_target=inner->relay;
        outer.initializer_slot=((row->load+4u)&~3u)+4u*(h16(p+at)&255u);h=&outer;
    }
#endif
    const uint16_t op=h16(p+at);const unsigned reg=(op>>8)&15u;uint32_t target;
#if defined(KUI_NATIVE_VIVA_START) && KUI_NATIVE_VIVA_START
    /* Exactly one reviewed row is a long JSR. Keep both real PCs and
     * prove the slot, its sole consumer, the JSR and its delay slot. */
    if(row->load==0x8c0b1480u) {
        if(h->load!=0x8c010000u || h->family!=KUI_VMU_NATIVE_HEAP_TAIL32 ||
           h->initializer_slot!=0x8c0b15e0u || h->initializer_target!=0x8c036b4cu ||
           op!=0xdd57u || h16(p+call+2u)!=0x7420u) return false;
    } else
#endif
    if(row->call-row->load>16u || reg>3u) return false;
    if((op&0xf000u)!=0xd000u ||
       phys(((h->load+(uint32_t)at+4u)&~3u)+4u*(op&255u))!=phys(h->initializer_slot) ||
       !literal(p,n,h->load,at,reg,&target) || target!=h->initializer_target) return false;
    /* 6. The call: jsr @Rn with the same n. */
    if(h16(p+call)!=(0x400bu|(reg<<8))) return false;
#if defined(KUI_NATIVE_LAKE13) && KUI_NATIVE_LAKE13
    /* Lake Masters Pro's row alone (C-L kit C). BRA back to 02bc and its
     * delay close the block. The long at 0594 is the target loaded at 04e6
     * and called at 04ea, fully covered by the reviewed source hash. Its low
     * half D7CC only resembles another PC-relative load of the allocator
     * slot, so line 7 passes over that one word. */
    static const uint8_t lake_sha[32]=KUI_LAKE13_SHA256;
    const bool lake=row->bytes==KUI_LAKE13_BYTES && row->load==0x8c0107dcu &&
        !memcmp(row->sha256,lake_sha,32u);
    if(lake && (h->family!=KUI_VMU_NATIVE_HEAP_TAIL32 || h->load!=0x8c010000u ||
       n!=KUI_LAKE13_BYTES || h->initializer_slot!=0x8c0108c8u || target!=0x8c0a1f3cu ||
       h16(p+0x4e6)!=0xd32bu || h16(p+0x4e8)!=0xe514u ||
       h16(p+0x4ea)!=0x430bu || h16(p+0x4ec)!=0x6422u ||
       h16(p+0x522)!=0xaecbu || h16(p+0x524)!=0x6ef6u ||
       h32(p+0x594)!=0x8c0bd7ccu)) return false;
    if(!row_slot_exclusive(p,n,h,at,lake?0x594u:ROW_NO_LITERAL)) return false;
#else
    if(!row_slot_exclusive(p,n,h,at)) return false;
#endif
    /* 8. The pool, as call_expression requires of a pool. */
    if(!span(row->begin,32u) || row->pool_bytes<64u || ((row->begin|row->pool_bytes)&31u) ||
       !span(row->begin,row->pool_bytes)) return false;
#if defined(KUI_NATIVE_VPOINT) && KUI_NATIVE_VPOINT
    if(vp) {
        const struct kui_vmu_native_heap_call startup={row->load,row->call,row->call+4u,row->begin,row->pool_bytes};
        struct kui_vmu_native_heap_preclear plan;
        if(kui_vmu_native_heap_preclear_plan(p,n,row->sha256,h,&startup,&plan)!=1)return false;
    }
#endif
    *out=(struct kui_vmu_native_heap_call){row->load,row->call,row->call+4u,row->begin,row->pool_bytes};
    return true;
}
#if defined(KUI_NATIVE_HEAP_RESTART_DIRECT) && KUI_NATIVE_HEAP_RESTART_DIRECT
/* Roadsters' restart routine (docs/cdda-f1-later-round-2b-spec.md 3.3), 21
 * instructions; a PC-relative load (Dnxx) is compared by opcode and register.
 * It works the pool out from the cell as the start-up call does, loads the
 * slot into R3 (instruction 13) and jumps through it with ADD #4,R15 in the
 * delay slot, so the initializer returns to the routine's caller. */
static const uint16_t direct_routine_ops[21]={
    0x7ffc,0xd200,0xd300,0x6522,0xd200,0x2539,0xd300,0xd100,0x6032,0xe3e0,0x251b,
    0x202b,0x2039,0xd300,0x6403,0x3508,0x7420,0x2f02,0x75e0,0x432b,0x7f04};
bool kui_vmu_native_heap_restart_routine(const void *image,size_t n,const uint8_t sha256[32],
    const struct kui_vmu_native_heap *h,struct kui_vmu_native_heap_call *out) {
    if(!image || !sha256 || !out || !metadata(h) || n>UINT32_MAX || n!=h->image_bytes ||
       overlaps((uintptr_t)image,n,(uintptr_t)out,sizeof(*out))) return false;
    const struct direct_restart_row *row=direct_restart_row(sha256,(uint32_t)n);
    /* 1. A listed routine row, its one DIRECT32 allocator and its slot. */
    if(!row || !row->routine || h->family!=KUI_VMU_NATIVE_HEAP_DIRECT32 ||
       h->initializer_slot!=row->slot || row->routine_load!=row->routine+26u) return false;
    /* 2. The ordinary proof finds no call: the slot has two loads. */
    struct kui_vmu_native_heap_call ordinary;
    if(call_discover(image,n,h,&ordinary,0u)!=0) return false;
    /* 3. The routine's 21 instructions and its literals. */
    const uint8_t *p=image;size_t at;uint32_t lit[21];
    if(!index(row->routine,h->load,n,42u,&at)) return false;
    for(unsigned i=0;i<21u;i++) {
        const uint16_t op=h16(p+at+2u*i),want=direct_routine_ops[i];
        const bool load=(want&0xf000u)==0xd000u;
        if((load?op&0xff00u:op)!=want) return false;
        lit[i]=load?((row->routine+2u*i+4u)&~3u)+4u*(op&255u):0u;
    }
    size_t c1,c2,k1,k2,k3,cell;
    if(lit[13]!=row->slot || !index(lit[1],h->load,n,4u,&c1) || !index(lit[6],h->load,n,4u,&c2) ||
       !index(lit[2],h->load,n,4u,&k1) || !index(lit[4],h->load,n,4u,&k2) || !index(lit[7],h->load,n,4u,&k3) ||
       h32(p+c1)!=h32(p+c2) || h32(p+k1)!=UINT32_C(0xe0000000) || h32(p+k2)!=UINT32_C(0x80000000) ||
       h32(p+k3)!=UINT32_C(0x0d000000) || !index(h32(p+c1),h->load,n,4u,&cell)) return false;
    /* 4. The start-up call: the ordinary proof with the routine's load
     * excused, as UT's data word is. */
    struct kui_vmu_native_heap_call call;
    if(call_discover(image,n,h,&call,row->routine_load)!=1) return false;
    /* 5. The routine's pool, from the cell's word in the file, is the call's. */
    const uint32_t end=h32(p+cell),base=(end|UINT32_C(0x80000000))&~31u;
    if(base+32u!=call.entry_begin ||
       ((end&UINT32_C(0xe0000000))|UINT32_C(0x0d000000))-base-32u!=call.entry_bytes) return false;
    *out=call;return true;
}
#endif
#if defined(KUI_NATIVE_ZERO_TAIL) && KUI_NATIVE_ZERO_TAIL
/* The zero tail (docs/cdda-f1-later-round-1-spec.md 3.4): a listed file
 * whose prefix ends where its row's pool begins, whose tail passes
 * kui_vmu_native_program_extent's zero-tail check, and whose prefix has the
 * row's SHA-256. */
#if defined(KUI_NATIVE_ZERO_TAIL_MARKS) && KUI_NATIVE_ZERO_TAIL_MARKS
/* docs/cdda-s2-prefix-sha-spec.md 3.2: the prefix's SHA-256 resumes from the
 * whole-file pass's nearest 64 KiB state at or below the prefix. */
#include "kui/sha256_prefix.h"
#define START_ROW_MARKS(x) ,x
#else
#define START_ROW_MARKS(x)
#endif
static bool start_row_extent(const struct start_row *row,const void *image,size_t n,uint32_t load
    START_ROW_MARKS(const struct kui_sha256_prefix *marks)) {
    if(!row->whole || row->whole!=n || row->bytes>=n ||
       phys(load)+row->bytes!=phys(row->begin) ||
       !kui_vmu_native_program_zero_tail(image,n,load,row->bytes)) return false;
#if defined(KUI_NATIVE_ZERO_TAIL_MARKS) && KUI_NATIVE_ZERO_TAIL_MARKS
    uint8_t digest[32];
    if(!kui_sha256_prefix_digest(marks,image,row->bytes,digest,NULL)) return false;
#else
    uint8_t digest[32];struct kui_sha256 s;
    kui_sha256_init(&s);kui_sha256_update(&s,image,row->bytes);kui_sha256_digest(&s,digest);
#endif
    return !memcmp(digest,row->sha256,32u);
}
bool kui_vmu_native_heap_start_row_extent(const void *image,size_t n,uint32_t load
    START_ROW_MARKS(const struct kui_sha256_prefix *marks),size_t *out) {
    if(!image || !out || n>UINT32_MAX) return false;
    for(size_t i=0;i<sizeof(start_rows)/sizeof(start_rows[0]);i++)
        if(start_row_extent(&start_rows[i],image,n,load START_ROW_MARKS(marks))) {*out=start_rows[i].bytes;return true;}
    return false;
}
#undef START_ROW_MARKS
#if defined(KUI_NATIVE_ZERO_TAIL_STORE) && KUI_NATIVE_ZERO_TAIL_STORE
bool kui_vmu_native_heap_start_row_whole(size_t n) {
    if(!n) return false;
    for(size_t i=0;i<sizeof(start_rows)/sizeof(start_rows[0]);i++)
        if(start_rows[i].whole==n) return true;
    return false;
}
bool kui_vmu_native_heap_start_row_prefix(size_t whole,const uint8_t sha256[32],size_t bytes) {
    if(!sha256 || bytes>=whole || whole>UINT32_MAX) return false;
    const struct start_row *row=start_row_for(sha256,(uint32_t)bytes);
    return row && row->whole==whole;
}
#endif
#endif
bool kui_vmu_native_heap_start_row(const void *image,size_t n,const uint8_t sha256[32],
    const struct kui_vmu_native_heap *h,struct kui_vmu_native_heap_call *out) {
    if(!image || !sha256 || !h || !out || n>UINT32_MAX) return false;
    const struct start_row *row=start_row_for(sha256,(uint32_t)n);
    return row && start_row_call(image,n,h,row,out);
}
#endif
