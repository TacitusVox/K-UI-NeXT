/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_RECOVERY_IDENTITY_H
#define KUI_RECOVERY_IDENTITY_H
#include "kui/capture.h"
#include "kui/recovery_checks.h"

/* Common bounds for prepared optical ranges and saved recovery receipts.
 * The caller still checks the source-specific track layout and identity. */
static inline bool recovery_plan_valid(const struct kui_capture_plan *plan) {
    if(!plan || !plan->count || plan->count>99 ||
       (plan->profile!=KUI_CAPTURE_PROFILE_GD && plan->profile!=KUI_CAPTURE_PROFILE_CD_TOC))
        return false;
    uint64_t bytes=0;
    for(unsigned i=0;i<plan->count;++i) {
        const struct kui_capture_track *t=&plan->tracks[i];
        if(t->number!=i+1 || (t->control!=0 && t->control!=4) ||
           t->start<150 || t->end<=t->start || t->end>KUI_RECOVERY_FAD_MAX+1u ||
           t->toc_end<t->end || t->toc_end>KUI_RECOVERY_FAD_MAX+1u ||
           t->session>1 || (plan->profile==KUI_CAPTURE_PROFILE_CD_TOC && t->session) ||
           (i && t->start<plan->tracks[i-1].end))return false;
        bytes+=(uint64_t)(t->end-t->start)*KUI_RAW_BYTES;
    }
    return bytes==plan->bytes;
}

/* Repetition of a single 16-bit PCM sample is not a useful audio anchor,
 * even when the high and low bytes of that sample differ. */
static inline bool recovery_audio_varies(const uint8_t *raw) {
    for(unsigned i=2;i<KUI_RAW_BYTES;++i)
        if(raw[i]!=raw[i%2u])return true;
    return false;
}

/* Keep the same bounded search order for raw imports and alternate anchors.
 * The caller supplies a nonempty track or committed prefix. */
static inline uint32_t recovery_anchor_sector(uint32_t count,unsigned index,bool reverse) {
    uint32_t sector;
    if(index<16u)sector=index;
    else if(index<48u)sector=(uint32_t)((uint64_t)(count-1u)*(index-15u)/33u);
    else if(index<64u) {
        uint32_t middle=(count-1u)/2u,delta=(index-48u)/2u;
        sector=(index&1u)?middle+delta:middle>=delta?middle-delta:0u;
    } else sector=(uint32_t)(((uint64_t)(index-63u)*2654435761u)%count);
    if(sector>=count)sector=count-1u;
    return reverse?count-1u-sector:sector;
}
#endif
