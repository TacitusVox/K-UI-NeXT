/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_NATIVE_SDK_SCI_LATE_H
#define KUI_NATIVE_SDK_SCI_LATE_H
/* docs/cdda-f1-later-round-3-spec.md 3.2. Programs that call their start-up
 * heap initializer before the SDK has set its interrupt table up: at that
 * call the CD music reader's stage cannot bind the serial route (phase 0xA,
 * detail 7). For these images only, a reader that publishes bit 25 leaves a
 * record in its region and binds at a stream's take-over, once the game has
 * set the table up. Keyed as K-UI's reviewed rows: the image's size and
 * SHA-256 (for a zero-tail row, the prefix's). Shared by the stage, the
 * auxiliary's front page, the worker, K-UI and the host tests. */
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
struct kui_native_sdk_sci_late_row {uint32_t bytes;uint8_t sha256[32];};
static const struct kui_native_sdk_sci_late_row kui_native_sdk_sci_late_rows[] __attribute__((__unused__))={
#if defined(KUI_NATIVE_EXIT_J) && KUI_NATIVE_EXIT_J
    /* UEFA Dream Soccer (PAL, MK-5109506 V1.002) */
    {1670980u,{0x66,0x8d,0x4f,0x62,0x07,0xd1,0x16,0xb3,0xb3,0xf9,0x28,0x92,0x04,0x05,0xb4,0xfd,
        0x14,0x83,0xdf,0xaf,0x60,0xa3,0xf4,0x73,0xe3,0xfa,0x40,0x53,0x31,0x42,0x33,0x01}},
#endif
    /* F1 Racing Championship (PAL, 17706D-50) */
    {2064580u,{0xcf,0x06,0xad,0x94,0xdd,0x54,0xca,0x6d,0xec,0x5e,0x6c,0x41,0x61,0xcf,0x58,0x59,
               0x4b,0xec,0x1c,0xb6,0xfe,0x31,0xc8,0xae,0x9b,0x34,0xcf,0x3a,0x51,0x31,0x51,0x1d}},
    /* Suzuki Alstare Extreme Racing (PAL, T17703D-50) */
    {1033152u,{0x35,0xd3,0x05,0x71,0x47,0x69,0xc5,0x0f,0xd2,0x2a,0xc3,0x07,0x7e,0x76,0x50,0xc3,
               0xc5,0x7c,0x84,0xa4,0x0c,0x65,0x16,0x60,0x85,0xe2,0xfc,0x6c,0x71,0xbf,0xe4,0x8a}},
    /* Suzuki Alstare Extreme Racing (US, T17703N) */
    {1032768u,{0x41,0xd5,0xfb,0xc3,0xfc,0xb4,0xac,0x61,0x9a,0x79,0x67,0x0e,0x1f,0x0d,0x26,0x9e,
               0x3e,0x4e,0x67,0x36,0xa7,0xa1,0x78,0xf1,0xc7,0xf8,0x44,0x74,0x7c,0x2b,0x9e,0xcd}},
    /* Dave Mirra Freestyle BMX (PAL, T8120D-50): the zero-tail row's prefix */
    {3712448u,{0x1c,0x4d,0xbf,0x14,0x5e,0x15,0xaf,0x17,0x20,0x7d,0x86,0x96,0xdc,0x77,0xf3,0xa8,
               0xde,0xc1,0x9a,0xf1,0x0f,0x37,0xb0,0x1f,0x4b,0xa9,0x5a,0x11,0x74,0xc5,0x1d,0x17}},
    /* Dave Mirra Freestyle BMX (US, T-8120N): the zero-tail row's prefix */
    {3755200u,{0xbe,0x0e,0xb2,0xe3,0x68,0x9d,0xa9,0x22,0xbf,0x01,0x51,0x4d,0x96,0x0f,0xfe,0xa3,
               0x05,0x68,0x9a,0xa6,0xbd,0x67,0x21,0xab,0x77,0x51,0x39,0xe9,0x90,0x78,0x06,0xa0}},
};
#if defined(KUI_NATIVE_REDLINE) && KUI_NATIVE_REDLINE
static inline bool kui_native_redline_row(const uint8_t sha256[32],uint32_t bytes) {
    /* Redline Racer (Japan) also requires bit 11. */
    static const struct kui_native_sdk_sci_late_row row=
        {901280u,{0xad,0x84,0xbc,0x99,0x53,0x0a,0x38,0x68,0x9f,0xb6,0x01,0x3e,0xcc,0x7b,0x83,0x25,
                  0xe7,0x02,0x7c,0x3e,0x68,0x58,0x7b,0x5a,0x65,0x06,0x6c,0x47,0x38,0x80,0xef,0x85}};
    return sha256 && row.bytes==bytes && !memcmp(row.sha256,sha256,32u);
}
#endif
static inline bool kui_native_sdk_sci_late_row(const uint8_t sha256[32],uint32_t bytes) {
#if defined(KUI_NATIVE_REDLINE) && KUI_NATIVE_REDLINE
    if(kui_native_redline_row(sha256,bytes))return true;
#endif
    for(unsigned i=0;sha256 && i<sizeof(kui_native_sdk_sci_late_rows)/sizeof(kui_native_sdk_sci_late_rows[0]);i++)
        if(kui_native_sdk_sci_late_rows[i].bytes==bytes &&
           !memcmp(kui_native_sdk_sci_late_rows[i].sha256,sha256,32u))return true;
    return false;
}

/* The waiting route's record: the reader region's first eight words
 * (vector100, which SDK routing leaves unused). The stage writes it once,
 * at the heap call, before the cookie; afterwards only the state word
 * changes, and only the auxiliary's front page writes it. */
#define KUI_NATIVE_SDK_SCI_LATE_OFFSET 0u
#define KUI_NATIVE_SDK_SCI_LATE_MAGIC UINT32_C(0x4c525431)
enum {
    KUI_NATIVE_SDK_SCI_LATE_VECTOR,   /* the family proof's four roles at the heap call */
    KUI_NATIVE_SDK_SCI_LATE_NORMAL,
    KUI_NATIVE_SDK_SCI_LATE_FPU,
    KUI_NATIVE_SDK_SCI_LATE_ORIGINAL,
    KUI_NATIVE_SDK_SCI_LATE_MAGIC_WORD,
    KUI_NATIVE_SDK_SCI_LATE_MARK,     /* the source vector's fixed words, mixed, at the heap call */
    KUI_NATIVE_SDK_SCI_LATE_STATE,
    KUI_NATIVE_SDK_SCI_LATE_SPARE,    /* zero */
    KUI_NATIVE_SDK_SCI_LATE_WORDS
};
/* The state word. Bit 0: the route was bound under the late rule at least
 * once. Bits 8..10: the rule's first refusal, kept once set. Bits 16..20:
 * for STUB, which word of the live copy differed. */
#define KUI_NATIVE_SDK_SCI_LATE_BOUND UINT32_C(1)
#define KUI_NATIVE_SDK_SCI_LATE_REFUSAL_SHIFT 8u
#define KUI_NATIVE_SDK_SCI_LATE_REFUSAL_MASK UINT32_C(0x001f0700)
enum {
    KUI_NATIVE_SDK_SCI_LATE_ROLES = 1,    /* a word of the record is out of place */
    KUI_NATIVE_SDK_SCI_LATE_STUB = 2,     /* a fixed word of the live copy is not the image's */
    KUI_NATIVE_SDK_SCI_LATE_COMMON = 3,   /* the selected handler is not a proved one, or not the image's */
    KUI_NATIVE_SDK_SCI_LATE_MARK_LOST = 4 /* the copy's fixed words are not the ones marked at the heap call */
};
static inline uint32_t kui_native_sdk_sci_late_mix(uint32_t mark,uint32_t word) {
    return ((mark<<5)|(mark>>27))^word;
}
/* The early family's vector is its 13-word INTEVT stub, 0x34 bytes before
 * its plain handler (native_standalone_reader.inc reads the shape so). */
static inline bool kui_native_sdk_sci_late_early(uint32_t vector,uint32_t normal) {
    return (normal&UINT32_C(0x1fffffff))==(vector&UINT32_C(0x1fffffff))+UINT32_C(0x34);
}
#ifdef KUI_NATIVE_SDK_SCI_LATE_WORD
/* KUI_NATIVE_SDK_SCI_LATE_WORD(address) reads one 32-bit word: the includer
 * defines it (the stage, the auxiliary's front page, a host fixture).
 *
 * The mark the stage keeps: the source vector's fixed words in the image,
 * every word but the scratch word and the common word, in order. */
static inline __attribute__((__always_inline__)) uint32_t kui_native_sdk_sci_late_mark(uint32_t vector,bool early) {
    const unsigned words=early?13u:24u,scratch=early?11u:20u,common=early?12u:22u;
    uint32_t mark=KUI_NATIVE_SDK_SCI_LATE_MAGIC;
    for(unsigned word=0u;word<words;++word)
        if(word!=scratch && word!=common)
            mark=kui_native_sdk_sci_late_mix(mark,KUI_NATIVE_SDK_SCI_LATE_WORD(vector+4u*word));
    return mark;
}
/* The late rule: is the table at `vbr` the one the stage proved in the
 * image? Zero when it is; else a refusal, with the word for STUB in bits 8
 * up. `fallback` is the reader's saved default; `load` and `most` bound the
 * program (KUI_RETAIL_EXEC_ADDRESS, KUI_RETAIL_EXEC_MAX_BYTES). The caller
 * has proved the saved words, the vector base and the two entries. This is
 * native_standalone_reader.inc's comparison, and the mark besides. */
static inline __attribute__((__always_inline__)) uint32_t kui_native_sdk_sci_late_rule(
    const uint32_t *record,uint32_t vbr,uint32_t fallback,uint32_t load,uint32_t most) {
    const uint32_t vector=record[KUI_NATIVE_SDK_SCI_LATE_VECTOR];
    const uint32_t normal=record[KUI_NATIVE_SDK_SCI_LATE_NORMAL],fpu=record[KUI_NATIVE_SDK_SCI_LATE_FPU];
    const bool early=kui_native_sdk_sci_late_early(vector,normal);
    if(record[KUI_NATIVE_SDK_SCI_LATE_MAGIC_WORD]!=KUI_NATIVE_SDK_SCI_LATE_MAGIC ||
       record[KUI_NATIVE_SDK_SCI_LATE_SPARE] || !fallback ||
       record[KUI_NATIVE_SDK_SCI_LATE_ORIGINAL]!=fallback ||
       (vector&3u) || vector-load>most-96u || (early && vector<load+UINT32_C(0x34)))
        return KUI_NATIVE_SDK_SCI_LATE_ROLES;
    const unsigned words=early?13u:24u,scratch=early?11u:20u,common=early?12u:22u;
    uint32_t mark=KUI_NATIVE_SDK_SCI_LATE_MAGIC;
    for(unsigned word=0u;word<words;++word) {
        if(word==scratch)continue; /* the copied vector's own mutable scratch word */
        const uint32_t live=KUI_NATIVE_SDK_SCI_LATE_WORD(vbr+UINT32_C(0x600)+4u*word);
        const uint32_t image=KUI_NATIVE_SDK_SCI_LATE_WORD(vector+4u*word);
        if(word==common) {
            if((live!=normal && live!=fpu) || (image!=normal && image!=fpu) ||
               (early && (live!=image || KUI_NATIVE_SDK_SCI_LATE_WORD(vector-4u)!=live)))
                return KUI_NATIVE_SDK_SCI_LATE_COMMON;
        } else {
            if(live!=image)return KUI_NATIVE_SDK_SCI_LATE_STUB|word<<8;
            mark=kui_native_sdk_sci_late_mix(mark,live);
        }
    }
    return mark==record[KUI_NATIVE_SDK_SCI_LATE_MARK]?0u:KUI_NATIVE_SDK_SCI_LATE_MARK_LOST;
}
#endif
/* The stage's condition for the waiting route (spec 3.4): an identity the
 * exact owners do not know (`unknown`), which the structural discovery
 * refused (-1); the replayed record's image is the executable and is listed;
 * the live vector base is valid (kui_native_sdk_sci_vbr_address); SR has MD
 * set and the interrupt mask at 15. Otherwise the stage keeps today's
 * detail. */
static inline bool kui_native_sdk_sci_late_waits(bool unknown,int admitted,uint32_t image_bytes,
    uint32_t exec_bytes,const uint8_t sha256[32],bool vbr_valid,uint32_t sr) {
    return unknown && admitted==-1 && image_bytes==exec_bytes &&
        kui_native_sdk_sci_late_row(sha256,image_bytes) && vbr_valid &&
        (sr&UINT32_C(0x400000f0))==UINT32_C(0x400000f0);
}
#if defined(KUI_NATIVE_SDK_SCI_LATE_WORD) && defined(KUI_NATIVE_SDK_SCI_LATE_PUBLISH)
#include "kui/native_sdk_sci_family.h"
#include "kui/native_sdk_sci_runtime.h"
/* The stage's waiting route (spec 3.4), with the includer's word read and
 * its publication of one cache line (KUI_NATIVE_SDK_SCI_LATE_PUBLISH). The
 * family the image-only finder proved (NULL: none); `record` is the
 * region's first eight words and `saved` its vector600 words, at `address`
 * in the console's view. In this order: the record, read back uncached;
 * the default and the vector base, read back; the cookie last, read back.
 * Nothing is written to the game's memory. Zero when every step held; else
 * the stage page's detail: 0x0D no family in the image, 0x0E the record's
 * words are not zero, 0x0F the record's read-back, 8 the saved words', 9 the
 * cookie's. A failing step writes nothing after it. */
static inline __attribute__((__always_inline__)) uint32_t kui_native_sdk_sci_late_wait(
    uint32_t *record,uint32_t *saved,uint32_t address,uint32_t vbr,
    const struct kui_native_sdk_sci_family *f,uint32_t load,uint32_t exec_bytes) {
    /* The finder bounds every role inside the image; the mark below reads
     * the vector's words, so its place is checked here as well. */
    if(!f || (f->vector&3u) || f->vector<load || exec_bytes<96u || f->vector-load>exec_bytes-96u ||
       !f->original || (f->original&1u))return 0x0du;
    const bool early=kui_native_sdk_sci_late_early(f->vector,f->normal);
    if(early && f->vector<load+UINT32_C(0x34))return 0x0du;
    for(unsigned i=0u;i<KUI_NATIVE_SDK_SCI_LATE_WORDS;i++)
        if(record[i])return 0x0eu;
    const uint32_t mark=kui_native_sdk_sci_late_mark(f->vector,early);
    record[KUI_NATIVE_SDK_SCI_LATE_VECTOR]=f->vector;
    record[KUI_NATIVE_SDK_SCI_LATE_NORMAL]=f->normal;
    record[KUI_NATIVE_SDK_SCI_LATE_FPU]=f->fpu;
    record[KUI_NATIVE_SDK_SCI_LATE_ORIGINAL]=f->original;
    record[KUI_NATIVE_SDK_SCI_LATE_MARK]=mark;
    record[KUI_NATIVE_SDK_SCI_LATE_MAGIC_WORD]=KUI_NATIVE_SDK_SCI_LATE_MAGIC;
    KUI_NATIVE_SDK_SCI_LATE_PUBLISH(address+KUI_NATIVE_SDK_SCI_LATE_OFFSET);
    const uint32_t line=(address+KUI_NATIVE_SDK_SCI_LATE_OFFSET)|UINT32_C(0x20000000);
    if(KUI_NATIVE_SDK_SCI_LATE_WORD(line)!=f->vector || KUI_NATIVE_SDK_SCI_LATE_WORD(line+4u)!=f->normal ||
       KUI_NATIVE_SDK_SCI_LATE_WORD(line+8u)!=f->fpu || KUI_NATIVE_SDK_SCI_LATE_WORD(line+12u)!=f->original ||
       KUI_NATIVE_SDK_SCI_LATE_WORD(line+16u)!=KUI_NATIVE_SDK_SCI_LATE_MAGIC ||
       KUI_NATIVE_SDK_SCI_LATE_WORD(line+20u)!=mark || KUI_NATIVE_SDK_SCI_LATE_WORD(line+24u) ||
       KUI_NATIVE_SDK_SCI_LATE_WORD(line+28u))return 0x0fu;
    saved[KUI_NATIVE_SDK_SCI_DEFAULT_INDEX]=f->original;
    saved[KUI_NATIVE_SDK_SCI_VBR_INDEX]=vbr;
    KUI_NATIVE_SDK_SCI_LATE_PUBLISH(address+KUI_NATIVE_SDK_SCI_DEFAULT_OFFSET);
    if(KUI_NATIVE_SDK_SCI_LATE_WORD((address+KUI_NATIVE_SDK_SCI_DEFAULT_OFFSET)|UINT32_C(0x20000000))!=f->original ||
       KUI_NATIVE_SDK_SCI_LATE_WORD((address+KUI_NATIVE_SDK_SCI_VBR_OFFSET)|UINT32_C(0x20000000))!=vbr)
        return 8u;
    saved[KUI_NATIVE_SDK_SCI_COOKIE_INDEX]=KUI_NATIVE_SDK_SCI_COOKIE;
    KUI_NATIVE_SDK_SCI_LATE_PUBLISH(address+KUI_NATIVE_SDK_SCI_COOKIE_OFFSET);
    if(KUI_NATIVE_SDK_SCI_LATE_WORD((address+KUI_NATIVE_SDK_SCI_COOKIE_OFFSET)|UINT32_C(0x20000000))!=
       KUI_NATIVE_SDK_SCI_COOKIE)return 9u;
    return 0u;
}
#endif
#endif
