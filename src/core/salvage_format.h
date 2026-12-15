/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_SALVAGE_FORMAT_H
#define KUI_SALVAGE_FORMAT_H

#include "recovery_identity.h"
#include <string.h>

/* Discovery, Resume, saved rechecks and completion must agree on the
 * immutable header. Optical reads and journal replay are separate checks. */
#define HEADER_BYTES 4096u
#define PROFILE_OFFSET 4064u
#define SALVAGE_JOB_LIMIT 9999u
#define SALVAGE_JOB_PREFIX "/KUI/salvage/"

static inline uint32_t get32(const uint8_t *p) {
    return (uint32_t)p[0] | (uint32_t)p[1]<<8 |
           (uint32_t)p[2]<<16 | (uint32_t)p[3]<<24;
}

static inline unsigned salvage_job_number(const char *name) {
    if(strncmp(name,"job-",4))return 0;
    unsigned number=0;
    for(unsigned i=4;i<8;++i) {
        if(name[i]<'0' || name[i]>'9')return 0;
        number=number*10u+(unsigned)(name[i]-'0');
    }
    return name[8]?0:number;
}

static inline bool salvage_job_valid(const char *job) {
    const size_t prefix=sizeof(SALVAGE_JOB_PREFIX)-1;
    return job && !strncmp(job,SALVAGE_JOB_PREFIX,prefix) && salvage_job_number(job+prefix);
}

static inline bool salvage_plan_valid(const struct kui_capture_plan *plan) {
    if(!recovery_plan_valid(plan))return false;
    if(plan->profile==KUI_CAPTURE_PROFILE_CD_TOC) {
        for(unsigned i=0;i<plan->count;++i) {
            const struct kui_capture_track *t=&plan->tracks[i];
            if(t->toc_end!=t->end || (i && t->start!=plan->tracks[i-1].end))return false;
        }
    }
    return true;
}

static inline int salvage_anchor_track(const struct kui_capture_plan *plan,uint32_t fad) {
    for(unsigned i=0;i<plan->count;++i) {
        const struct kui_capture_track *t=&plan->tracks[i];
        if(fad>=t->start && fad<t->end &&
           (plan->profile==KUI_CAPTURE_PROFILE_CD_TOC || (t->control==4 && t->session==1)))return (int)i;
    }
    return -1;
}

static inline const char *salvage_header_problem(const struct kui_capture_plan *plan,
                                                 const uint8_t header[HEADER_BYTES]) {
    const uint32_t version=get32(header+8);
    const bool cd=plan->profile==KUI_CAPTURE_PROFILE_CD_TOC;
    const char *magic;
    if(cd) {
        if(version!=3 || get32(header+PROFILE_OFFSET)!=KUI_CAPTURE_PROFILE_CD_TOC)
            return "Invalid CD salvage header/profile";
        magic="KUISALV3";
    } else if(version==1)magic="KUISALV1";
    else if(version==2)magic="KUISALV2";
    else return "Invalid GD salvage header/profile";
    if(memcmp(header,magic,8) || get32(header+12)!=HEADER_BYTES ||
       get32(header+16)!=plan->count || get32(header+20)>1 ||
       get32(header+HEADER_BYTES-4)!=kui_crc32(0,header,HEADER_BYTES-4))
        return "Invalid salvage header/profile; original metadata retained";
    for(unsigned i=0;i<plan->count;++i) {
        const struct kui_capture_track *t=&plan->tracks[i];
        const uint8_t *p=header+96+i*24;
        if(get32(p)!=t->number || get32(p+4)!=t->control || get32(p+8)!=t->session ||
           get32(p+12)!=t->start || get32(p+16)!=t->end || get32(p+20)!=t->toc_end)
            return "Inserted disc TOC does not match this salvage job";
    }
    for(unsigned i=96+plan->count*24;i<HEADER_BYTES-4;++i) {
        if(cd && i>=PROFILE_OFFSET && i<PROFILE_OFFSET+4)continue;
        if(header[i])return "Unknown salvage header fields";
    }
    const uint32_t first=get32(header+24),second=get32(header+28);
    if(first==second || (cd && !memcmp(header+32,header+64,32)))
        return "Salvage identity anchors are not distinct";
    if(salvage_anchor_track(plan,first)<0 || salvage_anchor_track(plan,second)<0)
        return "Invalid salvage identity anchor";
    return NULL;
}

#endif
