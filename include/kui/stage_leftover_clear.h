/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_STAGE_LEFTOVER_CLEAR_H
#define KUI_STAGE_LEFTOVER_CLEAR_H
#include <stdint.h>
/* docs/cdda-leftover-memory-clear.md: the clear's arithmetic, shared with
 * its host test. Bytes up to the first 32-byte boundary are cleared one by
 * one; the rest in chunks, each short of one video field. */
#define KUI_STAGE_LEFTOVER_CHUNK UINT32_C(0x40000)
static inline uint32_t kui_stage_leftover_body(uint32_t begin) {
    return (begin+31u)&~UINT32_C(31);
}
static inline uint32_t kui_stage_leftover_chunk_end(uint32_t at,uint32_t end) {
    return end-at>KUI_STAGE_LEFTOVER_CHUNK?at+KUI_STAGE_LEFTOVER_CHUNK:end;
}
static inline uint32_t kui_stage_leftover_p2(uint32_t address) {
    return (address&UINT32_C(0x1fffffff))|UINT32_C(0xa0000000);
}
#endif
