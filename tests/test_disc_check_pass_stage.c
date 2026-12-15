/* SPDX-License-Identifier: GPL-3.0-only */
/* docs/cdda-disc-check-a1-spec.md 5 (fix A1): the production exit loop of
 * vmu_native_passive_stage.inc and its writers, extracted by
 * tests/test_disc_check_pass_stage.py, on shared P1/P2 RAM. */
#define _GNU_SOURCE
#include "kui/vmu_native_exit.h"
#include <setjmp.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#define KUI_VMU_NATIVE_PERSISTENT_PROBE 1
#define HOOK UINT32_C(0x8ce00100)
#define NATIVE_LOW_RETURN_HOOK HOOK
#define AREA UINT32_C(0x8c018000)
static struct kui_vmu_native_exit native_exits;
static uint16_t persistent_exit_windows[KUI_VMU_NATIVE_EXIT_ENTRIES][6];
static unsigned checks,published_count,report_phase,report_detail;
static uint32_t published[16][2];
static jmp_buf report_return;
#define CHECK(x) do {++checks;if(!(x)) {fprintf(stderr,"%s:%u: %s\n",__FILE__,__LINE__,#x);exit(1);}} while(0)
static void kui_native_passive_publish(uint32_t first,uint32_t last) {
    CHECK(published_count<16u);published[published_count][0]=first;published[published_count++][1]=last;
}
static void native_report(uint32_t phase,uint32_t detail) {
    report_phase=phase;report_detail=detail;longjmp(report_return,1);
}
#include "disc-check-exit-writer-fixture.h"
#include "disc-check-exit-loop-fixture.h"

static uint8_t original[0x400];
static bool early_family(uint32_t family) {
    return family==7u || family==8u || family==10u || family==11u || family==14u;
}
static void setup(uint32_t family,uint32_t alignment) {
    for(unsigned i=0;i<sizeof(original);i++) original[i]=(uint8_t)(0x31u+7u*i+(i>>8));
    memcpy((void *)(uintptr_t)AREA,original,sizeof(original));
    const uint32_t pair=early_family(family)?8u:family==21u?18u:family==9u?0x100u:48u;
    const unsigned count=family==4u||family==7u||family==21u?2u:3u;
    native_exits=(struct kui_vmu_native_exit){.version=KUI_VMU_NATIVE_EXIT_VERSION,.bytes=sizeof(native_exits),
        .family=family,.count=count,.entries={AREA+alignment,AREA+alignment+pair,
            count>2u?AREA+0x200u+alignment:0u,0u}};
    if(family==8u) native_exits.exec_thunk=native_exits.entries[2]+76u;
    CHECK(kui_vmu_native_exit_shape_valid(&native_exits));
    for(unsigned i=0;i<native_exits.count;i++)
        memcpy(persistent_exit_windows[i],(const void *)(uintptr_t)native_exits.entries[i],12u);
    published_count=report_phase=report_detail=0u;
}
static bool hooked(unsigned i) {
#if KUI_NATIVE_DISC_CHECK_PASS
    return kui_vmu_native_exit_hooked(&native_exits,i);
#else
    (void)i;return true;
#endif
}
static bool run_loop(void) {
    if(setjmp(report_return)) return false;
    actual_installer_exit_loop();return true;
}
static void one(uint32_t family,uint32_t alignment) {
    setup(family,alignment);
    CHECK(run_loop());
    const bool early=kui_vmu_native_exit_window(&native_exits,0u)==8u;
    CHECK(early==early_family(family));
    unsigned expected_publications=0u;
    for(unsigned i=0;i<native_exits.count;i++) {
        const uint32_t entry=native_exits.entries[i];
        if(!hooked(i)) {
            /* The game's own bytes, in both views. */
            CHECK(!memcmp((const void *)(uintptr_t)entry,original+(entry-AREA),12u));
            CHECK(!memcmp((const void *)(uintptr_t)(entry|UINT32_C(0x20000000)),original+(entry-AREA),12u));
            continue;
        }
        if(i==0u && early) {
            uint16_t head[4];CHECK(kui_vmu_native_patch_encode_head(entry,head));
            CHECK(!memcmp((const void *)(uintptr_t)(entry|UINT32_C(0x20000000)),head,sizeof(head)));
        } else {
            uint16_t patch[6];CHECK(kui_vmu_native_patch_encode(entry,HOOK,patch));
            CHECK(!memcmp((const void *)(uintptr_t)(entry|UINT32_C(0x20000000)),patch,sizeof(patch)));
        }
        ++expected_publications;
    }
    CHECK(published_count==expected_publications);
    for(unsigned p=0;p<published_count;p++) {
        bool owned=false;
        for(unsigned i=0;i<native_exits.count;i++)
            if(hooked(i) && published[p][0]==native_exits.entries[i] &&
               published[p][1]==native_exits.entries[i]+(i==0u&&early?8u:12u)) owned=true;
        CHECK(owned);
    }
    /* Bytes outside every exit window are untouched. */
    for(unsigned at=0;at<sizeof(original);at++) {
        bool inside=false;
        for(unsigned i=0;i<native_exits.count;i++)
            if(hooked(i) && AREA+at>=native_exits.entries[i] &&
               AREA+at<native_exits.entries[i]+(i==0u&&early?8u:12u)) inside=true;
        if(!inside) CHECK(((const uint8_t *)(uintptr_t)AREA)[at]==original[at]);
    }
    /* The comparison before each entry still stops with 9/7 when that
     * entry's bytes changed before install, dropped or kept. */
    for(unsigned i=0;i<native_exits.count;i++) {
        setup(family,alignment);
        ((uint8_t *)(uintptr_t)native_exits.entries[i])[i==1u&&early?11u:0u]^=1u;
        CHECK(!run_loop() && report_phase==9u && report_detail==7u);
    }
}
int main(void) {
    FILE *backing=tmpfile();CHECK(backing && !ftruncate(fileno(backing),0x1000000));
    for(unsigned i=0u;i<2u;i++) {
        void *at=(void *)(uintptr_t)(i?UINT32_C(0xac000000):UINT32_C(0x8c000000));
        CHECK(mmap(at,0x1000000u,PROT_READ|PROT_WRITE,MAP_SHARED|MAP_FIXED_NOREPLACE,fileno(backing),0)==at);
    }
    /* The early pair, the early pair with a loader, the ordinary pair, a
     * pair with a third entry, pd 1.07's pair and a restart family. */
    const uint32_t families[]={7u,8u,4u,9u,21u,19u};
    for(unsigned f=0;f<sizeof(families)/sizeof(families[0]);f++)
        for(uint32_t alignment=0u;alignment<=2u;alignment+=2u) one(families[f],alignment);
    CHECK(!munmap((void *)(uintptr_t)UINT32_C(0x8c000000),0x1000000u));
    CHECK(!munmap((void *)(uintptr_t)UINT32_C(0xac000000),0x1000000u));CHECK(!fclose(backing));
    printf("Stage exit loop, switch %s: %u checks; families 7, 8, 4, 9, 21, 19 at both alignments; %s\n",
        KUI_NATIVE_DISC_CHECK_PASS?"on":"off",checks,
        KUI_NATIVE_DISC_CHECK_PASS?"entries[1] and the early head keep the game's bytes, kept entries hold today's patch, 9/7 on any changed window":
        "every entry patched as today, 9/7 on any changed window");
    return 0;
}
