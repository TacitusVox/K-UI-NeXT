/* SPDX-License-Identifier: GPL-3.0-only */
/* File-backed player only. The resident calls this routine on a fully
 * placed physical piece of its admitted stream before DMA_END.
 * No card accesses, counters, timer hooks or page tables in this helper. */
#include <stdint.h>
#include "qvu_apply.c"

#define FIRST 0x45000u
#define LAST  0x6da00u
#define TOTAL (248u*2048u)
#define STATE ((volatile uint32_t *)QVU_STATE_ADDR)
#define UNDO ((volatile struct qvu_backup *)(QVU_UNDO_ADDR|0x20000000u))
enum { CLEAN=0, INSTALLED=1, INACTIVE=2, FAILED=3 };
_Static_assert(QVU_UNDO_ADDR+sizeof(*UNDO)<=QVU_SPACE_END,"Quartz rollback outside pool");
#if KUI_CE_CDDA_QUARTZ && KUI_CE_CDDA_COMPACT
/* CRI SFD 1.21. Use the player's existing timing path and raise ADX's
 * per-service limit. Neither its sample rate nor its buffers change.
 * The only accepted PE piece contains all three code sectors. */
static enum qvu_result sfd_apply(volatile uint8_t *piece) {
    volatile uint8_t *a=piece+0x83800u-1024u;
    volatile uint8_t *b=piece+0x93000u-1024u;
    volatile uint8_t *c=piece+0x96000u-1024u;
    /* The start-code scanner is a byte-at-a-time state machine. Keep the
     * player's original fourth-byte classifier, mask, and EOF branches.
     * Only this pinned instruction layout can use the relative branches. */
    static const uint8_t scan[]={
        0x84,0x65,0x58,0x25,0x03,0x8d,0x86,0x3a,0xfa,0x89,0x25,0xa0,
        0x09,0x00,0x23,0x8b,0x84,0x65,0x58,0x25,0xf8,0x8f,0x86,0x3a,
        0x1e,0x8b,0x84,0x65,0x58,0x25,0xfb,0x8d,0x86,0x3a,0x19,0x8b,
        0x01,0xe3,0x30,0x35,0xea,0x8b,0x0a,0xa0,0x84,0x65
    };
    _Static_assert(sizeof(scan)==46,"bad scan replacement");
    if(a[0x168]!=1 || a[0x169]!=0xe6 || b[0x172]!=0x21 || b[0x173]!=0x44 ||
       crcbytes(a,2048)!=0x4c51a600u || crcbytes(b,2048)!=0x5b36b5acu ||
       crcbytes(c,2048)!=0xa9cf5112u)return QVU_REJECTED;
    for(unsigned i=0;i<sizeof(scan);i++)UNDO->data[i]=c[0x1ba+i];
    for(unsigned i=0;i<sizeof(scan);i++)
        if(UNDO->data[i]!=c[0x1ba+i]) {
            for(unsigned j=0;j<sizeof(scan);j++)UNDO->data[j]=0;
            return QVU_REJECTED;
        }
    a[0x168]=2; /* MOV #2,R6 */
    b[0x172]=0; /* SHLL R4 in place of SHAR R4 */
    for(unsigned i=0;i<sizeof(scan);i++)c[0x1ba+i]=scan[i];
    enum qvu_result result=QVU_APPLIED;
    if(crcbytes(a,2048)!=0x6553ebdeu || crcbytes(b,2048)!=0x5db811c5u ||
       crcbytes(c,2048)!=0xf130d1dau) {
        a[0x168]=1;b[0x172]=0x21;
        for(unsigned i=0;i<sizeof(scan);i++)c[0x1ba+i]=UNDO->data[i];
        result=QVU_RESTORED;
        if(crcbytes(a,2048)!=0x4c51a600u || crcbytes(b,2048)!=0x5b36b5acu ||
           crcbytes(c,2048)!=0xa9cf5112u)result=QVU_DISCARD;
    }
    for(unsigned i=0;i<sizeof(scan);i++)UNDO->data[i]=0;
    return result;
}
#endif
int __attribute__((section(".entry"))) qsk_entry(uint32_t dest,uint32_t begin,
                                                uint32_t n,uint32_t lba) {
    const volatile struct qvu_binding *plan=(const volatile void *)QVU_BIND_ADDR;
    uint32_t total=TOTAL,first=FIRST,last=LAST;
#if KUI_CE_CDDA_QUARTZ && KUI_CE_CDDA_COMPACT
    int sfd=plan->mode==QVU_SFD1;
    if((lba>>20)!=(sfd?317u:248u))return 0;
    lba&=0xfffffu;
    if(sfd) {total=317u*2048u;first=0x83800u;last=0x96800u;}
#endif
    if(!n || begin>=total || n>total-begin)return 1;
    if(begin>=last || begin+n<=first)return 0;
    uint32_t state=*STATE;
    if(state==INACTIVE)return 0;
    if(state!=CLEAN && state!=INSTALLED)return 1;
    /* Do not splice a transfer from pieces. A partial or stale copy can
     * fall back before any success. After success never mix both images. */
#if KUI_CE_CDDA_QUARTZ && KUI_CE_CDDA_COMPACT
    if(sfd) {
        if(lba>=45000u && lba==plan->lba && plan->movie_bytes==QVU_SFD_BYTES &&
           begin==1024u && n==647168u && !(dest&3u) &&
           dest>=0x8c010000u && dest<=QVU_RAM_LIMIT-n &&
           crcbytes((const volatile uint8_t *)plan,offsetof(struct qvu_binding,crc))==plan->crc) {
            enum qvu_result rc=sfd_apply((volatile uint8_t *)(dest|0x20000000u));
            if(rc==QVU_APPLIED) { *STATE=INSTALLED;return 0; }
            if(rc==QVU_DISCARD) { *STATE=FAILED;return 1; }
        }
    } else
#endif
    if(lba>=45000u && lba==plan->lba && begin<=FIRST && begin+n>=LAST &&
       !((dest|begin|n)&3u) && dest>=0x8c010000u && dest<=QVU_RAM_LIMIT-n) {
        volatile uint8_t *w=(volatile uint8_t *)((dest+(FIRST-begin))|0x20000000u);
        enum qvu_result rc=qvu_apply(w,FIRST,LAST-FIRST,UNDO,plan);
        if(rc==QVU_APPLIED) { *STATE=INSTALLED;return 0; }
        if(rc==QVU_DISCARD) { *STATE=FAILED;return 1; }
    }
    *STATE=state==CLEAN?INACTIVE:FAILED;
    return state!=CLEAN;
}
