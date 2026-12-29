/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_NATIVE_EXTENSION_CAPABILITY_H
#define KUI_NATIVE_EXTENSION_CAPABILITY_H

/* An independent optional word in the combined reader's .entry padding.
 * KUIXRL01 at +0x150 keeps its established bits and version. */
#define KUI_NATIVE_EXTENSION_OFFSET 0x0f0
#define KUI_NATIVE_EXTENSION_MAGIC "KUIXRL02"
#define KUI_NATIVE_EXTENSION_VERSION 1
#define KUI_NATIVE_AIRFORCE_BIT 0x00000001
/* Bit 1 is kit K's (Hydro Thunder US), not ported: see
 * docs/cdda-cl-batch2-review.md. Keep it unassigned here. */
/* Trial reader M (docs/cdda-sg2-plasma-study.md, 7.1): its stage applies
 * the memory-fit rows that raise the SDK pool above these large programs,
 * so K-UI may admit their reviewed records (N1) for this reader only.
 * A reader with Stunt GP's rows (docs/cdda-stunt-gp-study.md) publishes it
 * too, for that program's record. */
#define KUI_NATIVE_LARGE_ROWS_BIT 0x00000004

#ifndef __ASSEMBLER__
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
static inline uint32_t kui_native_extensions_published(const void *module,size_t bytes,bool dual) {
    static const uint8_t head[12]={ 'K','U','I','X','R','L','0','2',
        KUI_NATIVE_EXTENSION_VERSION,0,0,0 };
    if(!dual || !module || bytes<KUI_NATIVE_EXTENSION_OFFSET+16u ||
       memcmp((const uint8_t *)module+KUI_NATIVE_EXTENSION_OFFSET,head,sizeof(head)))return 0u;
    const uint8_t *p=(const uint8_t *)module+KUI_NATIVE_EXTENSION_OFFSET+12u;
    return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
#endif
#endif
