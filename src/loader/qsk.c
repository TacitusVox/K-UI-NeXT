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
/* CRI Sofdec 1.21, admitted by whole-file digest in qvu_admit.inc.
 * Relative offsets refer to the EXE including its 1024-byte prefix.
 * No first write until every code sector and rollback byte matches. */
static const struct sfd_check {
    uint32_t pos, before, after;
} sfd_checks[]={
    {0x83000u,0x347bd355u,0x0f36fde1u},
    {0x83800u,0x4c51a600u,0x9d89c27bu},
    {0x84000u,0x33355fbeu,0x51545dafu},
    {0x93000u,0x5b36b5acu,0x5db811c5u},
    {0x96000u,0xa9cf5112u,0xf130d1dau},
};
static const struct sfd_range {
    uint32_t pos;
    uint16_t idx, size;
} sfd_ranges[]={
    {0x832dau,0u,2u},
    {0x83390u,2u,2u},
    {0x83968u,4u,1u},
    {0x83f5eu,5u,24u},
    {0x841e2u,29u,28u},
    {0x84232u,57u,46u},
    {0x93172u,103u,1u},
    {0x961bau,104u,46u},
};
static const uint8_t sfd_code[]={
    0x09,0x00,
    0x74,0x46,
    0x02,
    0x3b,0xb1,0xf0,0x7f,0x21,0xd0,0x0b,0x40,0x85,0x54,0x08,0x20,
    0x01,0x8d,0x10,0x7f,0x96,0xe0,0x26,0x4f,0x0b,0x00,0x09,0x00,
    0x27,0xd8,0x82,0x64,0x48,0x24,0x17,0x8d,0x00,0xe5,0x1e,0xd0,
    0x0b,0x40,0x51,0x18,0x08,0x20,0x04,0x8b,0x24,0xd0,0x33,0x94,
    0x0b,0x40,0x09,0x00,
    0x11,0xd8,0x0f,0xd0,0x0b,0x40,0xec,0x7f,0x09,0xa0,0x09,0x00,
    0x09,0x00,0x09,0x00,0x09,0x00,0x05,0xd1,0x12,0x60,0x04,0x88,
    0x01,0x8b,0x94,0xbe,0x09,0x00,0x82,0x61,0x18,0x21,0xf3,0x8b,
    0x0e,0xd0,0x2b,0x40,0x00,0xe4,0xc4,0xf7,0x1f,0x00,
    0x00,
    0x84,0x65,0x58,0x25,0x03,0x8d,0x86,0x3a,0xfa,0x89,0x25,0xa0,
    0x09,0x00,0x23,0x8b,0x84,0x65,0x58,0x25,0xf8,0x8f,0x86,0x3a,
    0x1e,0x8b,0x84,0x65,0x58,0x25,0xfb,0x8d,0x86,0x3a,0x19,0x8b,
    0x01,0xe3,0x30,0x35,0xea,0x8b,0x0a,0xa0,0x84,0x65,
};
_Static_assert(sizeof(sfd_code)<=sizeof(UNDO->data),"SFD rollback overflow");
#define SFD_NR (sizeof(sfd_ranges)/sizeof(sfd_ranges[0]))
static int sfd_check(volatile const uint8_t *piece,unsigned after) {
    for(unsigned i=0;i<sizeof(sfd_checks)/sizeof(sfd_checks[0]);i++) {
        const struct sfd_check *c=sfd_checks+i;
        if(crcbytes(piece+(c->pos-1024u),2048)!=(after?c->after:c->before))return 0;
    }
    return 1;
}
static enum qvu_result sfd_apply(volatile uint8_t *piece) {
    enum qvu_result result=QVU_REJECTED;
    if(!sfd_check(piece,0))return result;
    for(unsigned i=0;i<SFD_NR;i++) {
        const struct sfd_range *r=sfd_ranges+i;
        volatile uint8_t *p=piece+(r->pos-1024u);
        for(unsigned n=0;n<r->size;n++)UNDO->data[r->idx+n]=p[n];
    }
    for(unsigned i=0;i<SFD_NR;i++) {
        const struct sfd_range *r=sfd_ranges+i;
        volatile uint8_t *p=piece+(r->pos-1024u);
        for(unsigned n=0;n<r->size;n++)
            if(UNDO->data[r->idx+n]!=p[n])goto clear;
    }
    for(unsigned attempt=0;attempt<2;attempt++) {
        for(unsigned i=0;i<SFD_NR;i++) {
            const struct sfd_range *r=sfd_ranges+i;
            volatile uint8_t *p=piece+(r->pos-1024u);
            for(unsigned n=0;n<r->size;n++)
                p[n]=attempt?UNDO->data[r->idx+n]:sfd_code[r->idx+n];
        }
        if(sfd_check(piece,!attempt)) {
            result=attempt?QVU_RESTORED:QVU_APPLIED;
            goto clear;
        }
    }
    result=QVU_DISCARD;
clear:
    for(unsigned i=0;i<sizeof(sfd_code);i++)UNDO->data[i]=0;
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
    if(sfd) {total=317u*2048u;first=0x83000u;last=0x96800u;}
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
