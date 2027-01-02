/* SPDX-License-Identifier: GPL-3.0-only */
#include "kui/capture_display.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void) {
    struct kui_capture_display v;
    /* Phase averages use all saved bytes for Verify, only new bytes for Rip. */
    struct kui_capture_stats stats={.bytes=1202443536,.verified=true,
        .phase_us={[KUI_TIME_CAPTURE]=948173936,[KUI_TIME_VERIFY]=830922535}};
    kui_capture_display_start(&v,NULL);
    struct kui_capture_progress first={.phase=KUI_CAPTURING,.total=stats.bytes,.done=301056};
    kui_capture_display_progress(&v,&first);
    kui_capture_display_finish(&v,&stats);
    assert(v.rip_avg_kib==1238 && v.verify_avg_kib==1413);
    kui_capture_display_start(&v,NULL);
    assert(!v.rip_avg_kib && !v.verify_avg_kib);
    stats.bytes=first.total=4096u*1024;
    first.committed=2048u*1024;first.done=first.committed+32768;
    kui_capture_display_progress(&v,&first);
    first.committed=3072u*1024;first.done=first.total;
    kui_capture_display_progress(&v,&first);
    stats.phase_us[KUI_TIME_CAPTURE]=2000000;
    stats.phase_us[KUI_TIME_VERIFY]=3000000;
    stats.phase_us[KUI_TIME_RESUME]=4000000;
    kui_capture_display_finish(&v,&stats);
    assert(v.rip_avg_kib==1024 && v.verify_avg_kib==1365);
    kui_capture_display_start(&v,NULL);
    stats.phase_us[KUI_TIME_CAPTURE]=0;
    kui_capture_display_finish(&v,&stats);
    assert(!v.rip_avg_kib && v.verify_avg_kib==1365);
    stats.phase_us[KUI_TIME_VERIFY]=0;
    kui_capture_display_finish(&v,&stats);
    assert(!v.rip_avg_kib && v.verify_avg_kib==1024);
    stats.verified=false;
    kui_capture_display_finish(&v,&stats);
    assert(!v.rip_avg_kib && !v.verify_avg_kib);
    kui_capture_display_start(&v,"Dead or Alive 2");
    assert(!strcmp(v.title,"Dead or Alive 2"));
    kui_capture_display_log(&v,"Disc: DEAD OR ALIVE 2");
    assert(!strcmp(v.title,"DEAD OR ALIVE 2"));
    struct kui_capture_progress p={.retries=1};
    kui_capture_display_progress(&v,&p);
    for(unsigned i=1;i<=10;i++) {
        char text[128];snprintf(text,sizeof(text),"Read retry %u/10: track 03 FAD=380111",i);
        kui_capture_display_log(&v,text);
        assert(v.retries==i+1 && v.retry_attempt==i && v.retry_fad==380111);
    }
    kui_capture_display_log(&v,"CAPTURE/VERIFY FAILED: last committed bytes=823364640; retries=11");
    assert(v.retries==11 && v.retry_attempt==10);
    kui_capture_display_start(&v,NULL);
    p.retries=11;kui_capture_display_progress(&v,&p);
    assert(v.retries==11 && v.retry_attempt==0);
    kui_capture_display_log(&v,"Read retry 1/10: track 03 FAD=380111");
    p.retries=12;kui_capture_display_progress(&v,&p);
    assert(v.retries==12 && v.retry_attempt==0);
    /* A slow first read names its spot until the next progress update. */
    kui_capture_display_log(&v,"Drive still reading FAD=380200");
    assert(v.retries==12 && !v.retry_attempt && v.retry_fad==380200);
    kui_capture_display_progress(&v,&p);
    assert(!v.retry_fad);
    kui_capture_display_log(&v,"Read retry 2/10: track 03 FAD=380111");
    kui_capture_display_log(&v,"STOPPED: last committed bytes=823364640; retries=13");
    assert(v.retries==13);
    kui_capture_display_log(&v,"Read retry 99/10: track 03 FAD=380111");
    kui_capture_display_log(&v,"Read retry 1/10: track 03 FAD=380111 junk");
    assert(v.retries==13);
    kui_capture_display_log(&v,"Read retry 1/2: track 03 FAD=380111");
    assert(v.retries==13);
    const unsigned limits[]={1,5,10,20,50};
    for(unsigned i=0;i<sizeof(limits)/sizeof(limits[0]);i++) {
        char text[96];
        snprintf(text,sizeof(text),"Read retry 1/%u: track 03 FAD=380111",limits[i]);
        kui_capture_display_log(&v,text);
        assert(v.retries==14+i && v.retry_limit==limits[i] && v.retry_attempt==1);
    }
    p.retries=UINT32_MAX;kui_capture_display_progress(&v,&p);
    kui_capture_display_log(&v,"Read retry 1/10: track 03 FAD=380111");
    assert(v.retries==UINT32_MAX);
    puts("capture display: title, retry attempts, persistent totals and saturation passed");
}
