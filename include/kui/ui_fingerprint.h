/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_UI_FINGERPRINT_H
#define KUI_UI_FINGERPRINT_H
#include <stddef.h>
#include <stdint.h>

/* A cheap position-sensitive checksum (not cryptographic) of the state a
 * frame was drawn from: a pair of running sums over aligned 32-bit words,
 * bytes or text. The idle repaint check in ui_rate.h compares two of them. */
struct kui_ui_fingerprint { uint32_t a,b; };
/* The words usually belong to an object of another type. Their loads must be
 * allowed to alias it: read as plain uint32_t, a strict-aliasing build may
 * order them before a store of another type into the same object (SH-4 GCC
 * 15.2 -O2 drops such a store placed just before the loop). */
typedef uint32_t __attribute__((may_alias)) kui_ui_fingerprint_word;
static inline void kui_ui_fingerprint_init(struct kui_ui_fingerprint *f) {
    f->a=UINT32_C(0x9e3779b9);f->b=UINT32_C(0x85ebca6b);
}
static inline void kui_ui_fingerprint_words(struct kui_ui_fingerprint *f,
        const kui_ui_fingerprint_word *words,size_t count) {
    uint32_t a=f->a,b=f->b;
    for(size_t i=0;i<count;i++) {a+=words[i];b+=a;}
    f->a=a;f->b=b;
}
static inline void kui_ui_fingerprint_bytes(struct kui_ui_fingerprint *f,const void *data,size_t bytes) {
    const unsigned char *p=(const unsigned char *)data;
    uint32_t a=f->a,b=f->b;
    for(size_t i=0;i<bytes;i++) {a+=p[i]+1u;b+=a;}
    f->a=a;f->b=b+(uint32_t)bytes;
}
/* Part of an object: whole words where the address allows them (the SH-4
 * faults on an unaligned 32-bit load), bytes otherwise and for the tail. */
static inline void kui_ui_fingerprint_block(struct kui_ui_fingerprint *f,const void *data,size_t bytes) {
    const unsigned char *p=(const unsigned char *)data;
    size_t words=((uintptr_t)p&3u)?0:bytes/sizeof(kui_ui_fingerprint_word);
    kui_ui_fingerprint_words(f,(const kui_ui_fingerprint_word *)(const void *)p,words);
    kui_ui_fingerprint_bytes(f,p+words*sizeof(kui_ui_fingerprint_word),bytes-words*sizeof(kui_ui_fingerprint_word));
}
/* NULL and "" are distinct; the terminator separates adjacent strings. */
static inline void kui_ui_fingerprint_text(struct kui_ui_fingerprint *f,const char *text) {
    uint32_t a=f->a,b=f->b;
    if(!text) {a+=UINT32_C(0x51ed27);b+=a;}
    else {
        for(const unsigned char *p=(const unsigned char *)text;*p;p++) {a+=*p+1u;b+=a;}
        a+=UINT32_C(0x2f);b+=a;
    }
    f->a=a;f->b=b;
}
/* Both sums are kept. One changed word, byte or character always changes the
 * first; the second depends on where the change is. Folded into 32 bits they
 * could cancel: a flipped top bit of a word an odd number of words from the
 * end always did (about 3% of all single-bit changes went unseen). */
static inline uint64_t kui_ui_fingerprint_value(const struct kui_ui_fingerprint *f) {
    return (uint64_t)f->b<<32|f->a;
}
#endif
