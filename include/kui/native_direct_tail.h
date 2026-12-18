/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_NATIVE_DIRECT_TAIL_H
#define KUI_NATIVE_DIRECT_TAIL_H
#include "kui/vmu_native_resolution_cache.h"
#include <string.h>

/* These three DIRECT32 originals extend six bytes beyond the beginning of
 * the pool. K-UI binds the whole source. The stage requires both the exact
 * six bytes and the replayed prefix SHA-256, covering the same source.
 * The stage still loads and verifies the entire file before this check. */
enum {KUI_DIRECT_TAIL_BYTES=6};
struct kui_native_direct_tail {
    uint32_t bytes,initializer,slot,load,exits;
    uint8_t prefix[32];
#if KUI_NATIVE_EXIT_RULES
    bool proof;
    uint8_t whole[32];
#endif
};
static inline const struct kui_native_direct_tail *kui_native_direct_tail_size(size_t n) {
    static const struct kui_native_direct_tail rows[]={
    /* Expendable (J) */
    {4932582u,0x8c0b4c60u,0x8c014a24u,0x8c01493au,7u,
        {0x99,0xac,0xf1,0xd6,0x1e,0x55,0x62,0x68,0xc9,0xc4,0x53,0xe1,0xf7,0x95,0x8a,0x89,
         0x54,0xab,0x47,0x5f,0xf4,0xc0,0x4d,0x55,0xb8,0x86,0x29,0xfc,0x48,0x64,0xe4,0xb3},
#if KUI_NATIVE_EXIT_RULES
        false,{0xa8,0xa0,0xf3,0x73,0x53,0xf2,0xf4,0xe3,0x8e,0xde,0xd8,0x16,0xcf,0xf7,0xbc,0xc6,
         0x51,0xaa,0x70,0xc3,0x48,0x1f,0xca,0x36,0x46,0x02,0x9d,0xfd,0x42,0xab,0xbd,0xe2},
#endif
    },
    /* Millennium Soldier (E) */
    {4936198u,0x8c0ba700u,0x8c014adcu,0x8c0149e6u,10u,
        {0x5d,0xa5,0x84,0xc3,0x3e,0x8c,0x1b,0x6a,0x01,0x27,0x3d,0xa1,0x1c,0xca,0x16,0x4d,
         0x0d,0x07,0x2d,0x6f,0x71,0xe8,0xd3,0x03,0xc6,0x63,0x8d,0xab,0x2a,0xae,0xde,0xcc},
#if KUI_NATIVE_EXIT_RULES
        false,{0x8e,0x6c,0x98,0x7b,0x57,0xe1,0x5e,0xd1,0x40,0x01,0xa1,0x6f,0x80,0x40,0x73,0x71,
         0xce,0x24,0x6e,0x6e,0x27,0xec,0xb7,0x8b,0xce,0x2f,0xef,0xdb,0xac,0x2d,0x9f,0x96},
#endif
    },
    /* Expendable (U) */
    {4936230u,0x8c0ba720u,0x8c014adcu,0x8c0149e6u,10u,
        {0x67,0x91,0xd1,0x4c,0x14,0x80,0xbb,0x3c,0x62,0x82,0x70,0xb8,0x59,0xf8,0x02,0x3b,
         0xf8,0x3f,0x5b,0xb6,0xb0,0x0b,0xcc,0xcd,0x77,0xd4,0xc2,0xb8,0xfd,0xea,0x13,0xce},
#if KUI_NATIVE_EXIT_RULES
        true,{0xee,0x70,0x9e,0xf9,0x1b,0xf7,0x56,0x91,0x59,0xdc,0xdf,0x4d,0x14,0x3f,0x1f,0xe6,
         0x91,0x36,0x94,0x80,0xee,0xbe,0xca,0xa7,0xd0,0x04,0x17,0x83,0x9c,0xcd,0x6d,0x93},
#endif
    },
    };
    for(size_t i=0;i<sizeof(rows)/sizeof(rows[0]);i++)
        if(n==rows[i].bytes)return &rows[i];
    return NULL;
}
#if KUI_NATIVE_EXIT_RULES
/* K-UI's cold proof, before its ordinary record builder and guarded exits.
 * The digest is the whole source's freshly computed SHA-256. */
bool kui_vmu_native_program_direct_tail(const uint8_t *image,size_t n,const uint8_t digest[32]);
static inline const struct kui_native_direct_tail *kui_native_direct_tail_image(size_t n,const uint8_t sha[32]) {
    const struct kui_native_direct_tail *row=kui_native_direct_tail_size(n);
    return row && sha && !memcmp(row->whole,sha,32u)?row:NULL;
}
#endif
static inline uint16_t kui_native_direct_tail_op(const uint8_t *p) {
    return (uint16_t)(p[0]|(uint16_t)p[1]<<8);
}
static inline bool kui_native_direct_tail_suffix(const struct kui_native_direct_tail *row,
    const uint8_t *image,size_t prefix) {
    /* The final RTS delay slot and its two padding NOPs. The original
     * initializer writes the free block header across this boundary. */
    return row && image && prefix==row->bytes-KUI_DIRECT_TAIL_BYTES &&
        kui_native_direct_tail_op(image+prefix-2u)==0x000bu &&
        kui_native_direct_tail_op(image+prefix)==0x60f3u &&
        kui_native_direct_tail_op(image+prefix+2u)==0x0009u &&
        kui_native_direct_tail_op(image+prefix+4u)==0x0009u;
}
static inline bool kui_native_direct_tail_record(const struct kui_native_direct_tail *row,
    const struct kui_vmu_native_resolution *r) {
    const uint32_t base=UINT32_C(0x8c010000),n=r->driver.image_bytes;
    return row && n==row->bytes-KUI_DIRECT_TAIL_BYTES && r->driver.load_address==base &&
        r->driver.family==KUI_VMU_NATIVE_FAMILY_EARLY_V1 &&
        !memcmp(row->prefix,r->driver.image_sha256,32u) &&
        r->heap.image_bytes==n && r->heap.load==base && r->exits.image_bytes==n && r->exits.load==base &&
        r->heap.family==KUI_VMU_NATIVE_HEAP_DIRECT32 && r->heap.layout==KUI_VMU_NATIVE_HEAP_DIRECT &&
        r->heap.initializer==row->initializer && r->heap.initializer_target==row->initializer &&
        r->heap.initializer_slot==row->slot && r->call.load==row->load &&
        r->call.call==row->load+12u && r->call.return_pr==row->load+16u &&
        r->call.entry_begin==base+n && r->call.entry_bytes==UINT32_C(0x8d000000)-(base+n) &&
        r->exits.family==row->exits;
}
#endif
