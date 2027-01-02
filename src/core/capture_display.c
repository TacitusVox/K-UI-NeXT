/* SPDX-License-Identifier: GPL-3.0-only */
#include "kui/capture_display.h"
#include <inttypes.h>
#include <stdio.h>
#include <string.h>
void kui_capture_display_start(struct kui_capture_display *out,const char *title) {
    *out=(struct kui_capture_display){0};
    if(title) snprintf(out->title,sizeof(out->title),"%s",title);
}
void kui_capture_display_progress(struct kui_capture_display *out,const struct kui_capture_progress *p) {
    /* The first capture update precedes the first new checkpoint. Its
     * committed count excludes even the first chunk of a resumed rip. */
    if(p->phase==KUI_CAPTURING && !out->capture_bytes && p->total>p->committed)
        out->capture_bytes=p->total-p->committed;
    out->retries=p->retries;
    out->retry_attempt=out->retry_limit=0;out->retry_fad=0;
}
static unsigned average_kib(uint64_t bytes,uint64_t us) {
    return us?(unsigned)((bytes*1000000/us+512)/1024):0;
}
void kui_capture_display_finish(struct kui_capture_display *out,const struct kui_capture_stats *stats) {
    out->rip_avg_kib=average_kib(out->capture_bytes,stats->phase_us[KUI_TIME_CAPTURE]);
    /* A full prefix check of an already complete job can be its only readback. */
    uint64_t readback=stats->phase_us[KUI_TIME_VERIFY];
    if(!readback && !out->capture_bytes) readback=stats->phase_us[KUI_TIME_RESUME];
    out->verify_avg_kib=stats->verified?average_kib(stats->bytes,readback):0;
}
void kui_capture_display_log(struct kui_capture_display *out,const char *text) {
    unsigned attempt,limit,track;uint32_t fad,total;uint64_t bytes;int end=0;
    if(!strncmp(text,"Disc: ",6)) {
        snprintf(out->title,sizeof(out->title),"%s",text+6);return;
    }
    if(sscanf(text,"Read retry %u/%u: track %u FAD=%" SCNu32 "%n",
              &attempt,&limit,&track,&fad,&end)==4 && !text[end] &&
       attempt && attempt<=limit && kui_capture_retry_limit_valid(limit) && track && track<=99) {
        if(out->retries!=UINT32_MAX) ++out->retries;
        out->retry_attempt=attempt;out->retry_limit=limit;out->retry_fad=fad;
        return;
    }
    if(sscanf(text,"Drive still reading FAD=%" SCNu32 "%n",&fad,&end)==1 && !text[end]) {
        out->retry_fad=fad;return; /* a retry in progress keeps its own count */
    }
    const char *summary=!strncmp(text,"STOPPED: ",9)?text+9:
        !strncmp(text,"CAPTURE/VERIFY FAILED: ",23)?text+23:NULL;
    if(summary && sscanf(summary,"last committed bytes=%" SCNu64 "; retries=%" SCNu32 "%n",
                         &bytes,&total,&end)==2 && !summary[end]) out->retries=total;
}
