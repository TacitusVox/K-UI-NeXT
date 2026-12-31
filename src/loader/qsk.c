/* SPDX-License-Identifier: GPL-3.0-only */
/* QVU3. Only called for a completed physical 248-sector Mode 1 stream
 * piece, before DMA_END. No page walking, scheduling, frame or PCM writes. */
#include <stdint.h>
#include "qvu_apply.c"
typedef uint32_t u32;
#define D9 0x8cf90000u
#define H ((volatile u32 *)(D9+704u))
#define LO 0x8c010000u
#define FIRST 0x45000u
#define LAST  0x6da00u
#define TOTAL (248u*2048u)
#define UNDO ((volatile struct qvu_backup *)0xacfc9400u)
_Static_assert(0x39400u+sizeof(*UNDO)<=0x3a000u,"undo overlaps requests");
int __attribute__((section(".entry"))) qsk_entry(u32 dest,u32 begin,u32 n,u32 lba) {
    if(H[0]!=0x33555651u || *(volatile u32 *)D9!=0x4d454357u ||
       H[16]!=lba || (lba!=541089u && lba!=541843u && lba!=547886u))return 0;
    ++H[1];
    if(!n || begin>=TOTAL || n>TOTAL-begin) {++H[3];return 0;}
    if(begin>=LAST || begin+n<=FIRST)return 0;
    ++H[2]; H[12]=begin; H[13]=n; H[14]=dest; H[15]=*(volatile u32 *)(D9+56);
    /* Never splice fragments. A partial match locks out further attempts.
     * Refuse a new mixed transfer after a successful modification. */
    if(H[11] || begin>FIRST || begin+n<LAST || ((dest|begin|n)&3u) ||
       dest<LO || dest>D9-n) {
        ++H[3]; H[11]=1;
        return H[7]!=0;
    }
    volatile uint8_t *w=(volatile uint8_t *)((dest+(FIRST-begin))|0x20000000u);
    /* The approved stage chooses an exact filename buffer and DLL layout.
     * The full request identity, including this LBA, was checked above. */
    unsigned profile=lba==541089u ? 0u : (lba==541843u ? 1u : 2u);
    enum qvu_result rc=qvu_apply(w,FIRST,LAST-FIRST,UNDO,profile);
    H[8]=rc;
    if(rc==QVU_APPLIED){++H[7];H[9]=QVU_COUNT;H[10]=QVU_SIZE;return 0;}
    H[11]=1;
    if(rc==QVU_REJECTED)++H[4];
    else if(rc==QVU_RESTORED)++H[5];
    else ++H[6];
    return rc==QVU_DISCARD || H[7]!=0;
}
