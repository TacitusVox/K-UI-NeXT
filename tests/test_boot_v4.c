/* SPDX-License-Identifier: GPL-3.0-only */
#include "kui/boot_ui.h"
#include "kui/splash.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned decodes,failures;
static uint16_t *decode(const uint8_t *data,size_t bytes) {
    ++decodes;
    if(decodes<=failures) return NULL;
    return kui_splash_art_decode(data,bytes);
}
/* Exercise the real once-per-process cache, including its private selector. */
#define kui_splash_art_decode decode
#include "../src/apps/boot_splash.c"
#undef kui_splash_art_decode

static unsigned seconds_calls,timer_calls;
static uint32_t seconds,micros;
time_t rtc_boot_time(void) {++seconds_calls;return seconds;}
uint64_t timer_us_gettime64(void) {++timer_calls;return micros;}
static uint16_t full[640*480],frame[640*480];

static void distribution(void) {
    enum { SCENES=sizeof(scenes)/sizeof(scenes[0]) };
    unsigned a[SCENES]={0},b[SCENES]={0};
    assert(scene_index(0,0)==0);
    for(unsigned i=0;i<30000;++i) {
        ++a[scene_index(1700000000u+i,20000)];
        ++b[scene_index(0,20000+i)];
    }
    for(unsigned i=0;i<SCENES;++i) {
        const unsigned share=30000u/SCENES;
        assert(a[i]>share-600u && a[i]<share+600u && b[i]>share-600u && b[i]<share+600u);
        printf("Scene %u of 30000 per clock: RTC %u, timer only %u\n",i,a[i],b[i]);
    }
}

int main(int argc,char **argv) {
    assert(argc==3);
    unsigned pick=(unsigned)atoi(argv[1]);
    failures=(unsigned)atoi(argv[2]);
    assert(pick<sizeof(scenes)/sizeof(scenes[0]) && failures<=2);
    distribution();
    seconds=1700000000u;
    while(scene_index(seconds,micros)!=pick) { ++micros;assert(micros<100); }
    if(failures>=2 || (failures && !pick)) memset(full,0,sizeof(full));
    else {
        unsigned expected=failures?0:pick;
        assert(kui_splash_art_inflate(scenes[expected].data,scenes[expected].size,full));
    }
    struct kui_boot_ui ui;
    struct kui_boot_view view={.worker_available=true,.countdown=3,.build="0123456789ab",.status="Ready"};
    kui_boot_ui_init(&ui,0);
    kui_boot_ui_draw(frame,&ui,&view);
    /* Simulate the second init after drive STOP and two subsequent ticks. */
    seconds+=20;micros+=20000000;
    kui_boot_ui_init(&ui,20000);
    for(unsigned t=3;t;t--) {
        view.countdown=t;
        kui_boot_ui_draw(frame,&ui,&view);
        assert(memcmp(frame,full,80u*640u*2u));
        assert(!memcmp(frame+80*640,full+80*640,(480-80)*640*2));
    }
    view.countdown=0;
    kui_boot_ui_draw(frame,&ui,&view);
    kui_boot_splash_draw_dimmed(frame);
    for(unsigned i=0;i<640u*480u;++i) assert(frame[i]==((full[i]&0xe79cu)>>2));
    kui_boot_splash_draw(frame);
    assert(!memcmp(full,frame,sizeof(full)));
    assert(seconds_calls==1 && timer_calls==1);
    assert(decodes==(failures && pick?2u:1u));
    printf("PASS scene %u, simulated failures %u, decode calls %u, stable countdown and dimmed menu\n",
           pick,failures,decodes);
    return 0;
}
