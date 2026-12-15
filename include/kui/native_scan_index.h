/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_NATIVE_SCAN_INDEX_H
#define KUI_NATIVE_SCAN_INDEX_H
/* A posting index of one executable for K-UI's whole-image scans
 * (docs/kui-launch-prep-speed-spec.md section 3). Preparation attaches the
 * executable it read; the first converted loop that scans it builds, once,
 * the ascending positions of 16 classes of aligned halfwords and words. A
 * converted loop then visits only the positions of the classes its first
 * test implies, in its own order, and keeps its body and its condition. A
 * position it skips is one where that first test fails, so the loop does
 * nothing there. No index, a refused buffer or another parity: the loop
 * steps as before.
 *
 * KUI_NATIVE_SCAN_INDEX 0 (readers, and K-UI with GUI_SCAN_INDEX=0) makes
 * KUI_SCAN_FOR exactly the original for header. */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#ifndef KUI_NATIVE_SCAN_INDEX
#define KUI_NATIVE_SCAN_INDEX 0
#endif
#ifndef KUI_NATIVE_SCAN_INDEX_SHADOW
#define KUI_NATIVE_SCAN_INDEX_SHADOW 0
#endif
/* The classes (spec 3.2), on halfwords at even image offsets; WORD on words
 * at image offsets that are multiples of 4. */
enum {
    KUI_SCAN_2FE6=1u<<0,KUI_SCAN_4F22=1u<<1,KUI_SCAN_420B=1u<<2,KUI_SCAN_430B=1u<<3,
    KUI_SCAN_432B=1u<<4,KUI_SCAN_9028=1u<<5,KUI_SCAN_741F=1u<<6,KUI_SCAN_D206=1u<<7,
    /* 0x2fe6, 0x6242, 0x20e9, 0x2f86, 0x6122, 0x251b */
    KUI_SCAN_P2=1u<<8,
    /* (op&0xf0ff)==0x400b */
    KUI_SCAN_JSR=1u<<9,
    /* (op&0xff00)==0xd300, 0xd100 */
    KUI_SCAN_D3XX=1u<<10,KUI_SCAN_D1XX=1u<<11,
    /* bra/bsr, bt, bf, bt/s, bf/s, mova */
    KUI_SCAN_TRANS=1u<<12,
    /* (op&0xf000)==0xd000, 0x9000 */
    KUI_SCAN_MOVL=1u<<13,KUI_SCAN_MOVW=1u<<14,
    /* (v&0x1fffffff) in [0x0c000000,0x0d000000) */
    KUI_SCAN_WORD=1u<<15
};
#if KUI_NATIVE_SCAN_INDEX || KUI_NATIVE_SCAN_INDEX_SHADOW
#define KUI_SCAN_CURSORS 4
#define KUI_SCAN_DONE SIZE_MAX
struct kui_native_scan {
    size_t at,delta;
    uint32_t pos[KUI_SCAN_CURSORS],index[KUI_SCAN_CURSORS];
    uint16_t set,init;
    uint8_t cls[KUI_SCAN_CURSORS],page[KUI_SCAN_CURSORS],classes,step;
    bool on;
};
/* Only native_cache_prepare_repeat and the physical disc preflight attach.
 * Detach frees the index and returns its entries (0: none was built). */
void kui_native_scan_index_attach(const void *image,size_t bytes);
uint32_t kui_native_scan_index_detach(void);
/* Mode: the class set, a step of 4 and the start, packed by KUI_SCAN_MODE. */
struct kui_native_scan *kui_native_scan_open(struct kui_native_scan *scan,const void *p,size_t n,uint32_t mode);
size_t kui_native_scan_next(struct kui_native_scan *scan);
#define KUI_SCAN_MODE(INIT,STEP,SET) \
    ((uint32_t)(SET)|((STEP)==4u?UINT32_C(1)<<16:0u)|(uint32_t)(INIT)<<17)
#define KUI_SCAN_LOOP(T,V,COND,STEP) \
    for(T V=(T)V##_scan.at;V##_scan.at!=KUI_SCAN_DONE && (COND); \
        V=V##_scan.on?(T)kui_native_scan_next(&V##_scan):(T)(V+(STEP)))
#endif
#if KUI_NATIVE_SCAN_INDEX_SHADOW
/* Host only. Before each converted loop runs, the shadow steps every
 * position the original loop would test and checks that the loop's first
 * test (TEST) never passes off its class set, and that the index yields
 * exactly the positions where the class set holds, in order. */
struct kui_native_scan_shadow {
    struct kui_native_scan copy;
    const uint8_t *p;
    size_t last;
    const char *file;
    int line;
    bool any;
};
void kui_native_scan_shadow_begin(struct kui_native_scan_shadow *shadow,const struct kui_native_scan *scan,
    const void *p,const char *file,int line);
void kui_native_scan_shadow_visit(struct kui_native_scan_shadow *shadow,size_t at,bool test);
void kui_native_scan_shadow_end(struct kui_native_scan_shadow *shadow);
unsigned long kui_native_scan_shadow_failures(void);
#define KUI_SCAN_FOR(T,V,INIT,COND,STEP,SET,P,N,TEST) \
    for(struct kui_native_scan V##_scan,*V##_once=kui_native_scan_open(&V##_scan,(P),(N),KUI_SCAN_MODE(INIT,STEP,SET)); \
        V##_once && __extension__({struct kui_native_scan_shadow V##_shadow; \
            kui_native_scan_shadow_begin(&V##_shadow,&V##_scan,(P),__FILE__,__LINE__); \
            for(T V=(T)(INIT);(COND);V=(T)(V+(STEP))) kui_native_scan_shadow_visit(&V##_shadow,(size_t)V,(TEST)); \
            kui_native_scan_shadow_end(&V##_shadow);1;});V##_once=NULL) \
    KUI_SCAN_LOOP(T,V,COND,STEP)
#elif KUI_NATIVE_SCAN_INDEX
#define KUI_SCAN_FOR(T,V,INIT,COND,STEP,SET,P,N,TEST) \
    for(struct kui_native_scan V##_scan,*V##_once=kui_native_scan_open(&V##_scan,(P),(N),KUI_SCAN_MODE(INIT,STEP,SET)); \
        V##_once;V##_once=NULL) \
    KUI_SCAN_LOOP(T,V,COND,STEP)
#else
#define KUI_SCAN_FOR(T,V,INIT,COND,STEP,SET,P,N,TEST) for(T V=INIT;COND;V+=STEP)
#endif
#if defined(KUI_NATIVE_SCAN_INDEX_TEST)
/* Host tests: fail the index allocation, or one deliberate fault that the
 * shadow or the corpus comparison must catch (spec 9.3). */
extern bool kui_native_scan_test_no_memory;
enum {
    KUI_SCAN_MUTATE_NONE,KUI_SCAN_MUTATE_DROP,KUI_SCAN_MUTATE_EXTRA,KUI_SCAN_MUTATE_ODD,
    KUI_SCAN_MUTATE_CLASS,KUI_SCAN_MUTATE_FIRST,KUI_SCAN_MUTATE_LAST,KUI_SCAN_MUTATE_REVERSE,
    KUI_SCAN_MUTATE_PARITY,KUI_SCAN_MUTATE_OFFSET,KUI_SCAN_MUTATE_STALE
};
extern int kui_native_scan_test_mutation;
#endif
#endif
