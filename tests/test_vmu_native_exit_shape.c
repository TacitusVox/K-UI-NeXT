/* SPDX-License-Identifier: GPL-3.0-only */
/* An independent branch-form specification for the factored descriptor
 * predicate. This proves metadata equivalence, never executable admission. */
#include "kui/vmu_native_exit.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned checks;
#if KUI_NATIVE_PD107
#if KUI_NATIVE_PD202
#define TEST_RULE_LAST 26u
#else
#define TEST_RULE_LAST 21u
#endif
_Static_assert(KUI_VMU_NATIVE_EXIT_PD107_PAIR==21u && KUI_VMU_NATIVE_EXIT_RULE_BIT(21u)==512u,
    "docs/cdda-early-sdk-pd107-spec.md 3.5: family 21, rule bit 9");
#else
#define TEST_RULE_LAST 20u
#endif
#define CHECK(x) do {++checks;if(!(x)){fprintf(stderr,"exit shape reference failed at %u\n",__LINE__);exit(1);}}while(0)
static bool reference(const struct kui_vmu_native_exit *e) {
    if(!e || e->version!=2u || e->bytes!=52u)return false;
    switch(e->family) {
    case 1:case 2:case 3:return e->count==3u && !e->entries[3];
    case 4:return e->count==2u && !e->entries[2] && !e->entries[3] && !e->exec_thunk;
    case 5:return e->count==3u && e->entries[2] && !e->entries[3] && e->exec_thunk;
    case 6:return e->count==4u && e->entries[3];
    case 7:return e->count==2u && e->entries[0] && e->entries[1]==e->entries[0]+8u &&
        !e->entries[2] && !e->entries[3] && !e->exec_thunk;
    case 8:return e->count==3u && e->entries[0] && e->entries[1]==e->entries[0]+8u &&
        e->entries[2] && !e->entries[3] && e->exec_thunk==e->entries[2]+76u;
    case 9:return e->count==3u && e->entries[2] && !e->entries[3] && !e->exec_thunk;
    case 10:case 11:return e->count==3u && e->entries[0] && e->entries[1]==e->entries[0]+8u &&
        e->entries[2] && !e->entries[3] && !e->exec_thunk;
#if KUI_NATIVE_EXIT_RULE_FORMS
    /* The exit rule families: the pair's distance and the loader's thunk are
     * part of the form (docs/cdda-group-b-exit-study.md, "The record"). */
    case 12:return e->count==2u && e->entries[0] && e->entries[1]==e->entries[0]+54u &&
        !e->entries[2] && !e->entries[3] && !e->exec_thunk;
    case 13:return e->count==3u && e->entries[0] && e->entries[1]==e->entries[0]+54u &&
        e->entries[2] && !e->entries[3] && e->exec_thunk && e->exec_thunk==e->entries[2]+106u;
    case 14:return e->count==3u && e->entries[0] && e->entries[1]==e->entries[0]+8u &&
        e->entries[2] && !e->entries[3] && e->exec_thunk && e->exec_thunk==e->entries[2]+106u;
    case 15:return e->count==4u && e->entries[0] && e->entries[1]==e->entries[0]+54u &&
        e->entries[2] && e->entries[3] && e->exec_thunk && e->exec_thunk==e->entries[2]+76u;
    case 16:return e->count==3u && e->entries[0] && e->entries[1]==e->entries[0]+48u &&
        e->entries[2] && !e->entries[3] && e->exec_thunk && e->exec_thunk==e->entries[2]+106u;
    case 17:return e->count==3u && e->entries[0] && e->entries[1]==e->entries[0]+54u &&
        e->entries[2] && !e->entries[3] && e->exec_thunk && e->exec_thunk==e->entries[2]+112u;
    /* Round 3 (docs/cdda-groups-b-d-after-e1-study.md, "The rules, exactly"):
     * the ordinary pair (48) beside the compact loader (thunk + 76), beside
     * one restart routine (no thunk), and beside the firmware check and one
     * restart routine (four entries, no thunk). */
    case 18:return e->count==3u && e->entries[0] && e->entries[1]==e->entries[0]+48u &&
        e->entries[2] && !e->entries[3] && e->exec_thunk && e->exec_thunk==e->entries[2]+76u;
    case 19:return e->count==3u && e->entries[0] && e->entries[1]==e->entries[0]+48u &&
        e->entries[2] && !e->entries[3] && !e->exec_thunk;
    case 20:return e->count==4u && e->entries[0] && e->entries[1]==e->entries[0]+48u &&
        e->entries[2] && e->entries[3] && !e->exec_thunk;
#if KUI_NATIVE_PD107
    /* docs/cdda-early-sdk-pd107-spec.md 3.5: syBt 1.01's pair, 18 apart. */
    case 21:return e->count==2u && e->entries[0] && e->entries[1]==e->entries[0]+18u &&
        !e->entries[2] && !e->entries[3] && !e->exec_thunk;
#endif
#if KUI_NATIVE_PD202
    /* docs/cdda-cleopatra-study.md 1.4: the pd 2.02 pair, 58 apart. */
    case 26:return e->count==2u && e->entries[0] && e->entries[1]==e->entries[0]+58u &&
        !e->entries[2] && !e->entries[3] && !e->exec_thunk;
#endif
#endif
    default:return false;
    }
}
static void compare(const struct kui_vmu_native_exit *e) {
    CHECK(kui_vmu_native_exit_shape_valid(e)==reference(e));
    if(!e)return;
    const unsigned indices[]={0u,1u,2u,3u,UINT32_MAX};
    for(unsigned i=0;i<sizeof(indices)/sizeof(indices[0]);i++) {
        unsigned expected=!indices[i] && (e->family==7u || e->family==8u || e->family==10u || e->family==11u
#if KUI_NATIVE_EXIT_RULE_FORMS
            || e->family==14u
#endif
            )?8u:12u;
        CHECK(kui_vmu_native_exit_window(e,indices[i])==expected);
    }
}
static uint32_t random_word(uint32_t *state) {
    *state^=*state<<13;*state^=*state>>17;*state^=*state<<5;return *state;
}
int main(void) {
    CHECK(sizeof(struct kui_vmu_native_exit)==52u && KUI_VMU_NATIVE_EXIT_VERSION==2u);
    CHECK(KUI_VMU_NATIVE_EXIT_FAMILY==1u && KUI_VMU_NATIVE_EXIT_PVR_CLEAR==2u && KUI_VMU_NATIVE_EXIT_PVR_COMPACT==3u &&
        KUI_VMU_NATIVE_EXIT_PAIR_ONLY==4u && KUI_VMU_NATIVE_EXIT_TERMINAL_DISPATCH==5u && KUI_VMU_NATIVE_EXIT_CRT_BOOTSTRAP==6u &&
        KUI_VMU_NATIVE_EXIT_EARLY_PAIR==7u && KUI_VMU_NATIVE_EXIT_EARLY_COMPACT==8u &&
        KUI_VMU_NATIVE_EXIT_FIRMWARE_CHECK==9u && KUI_VMU_NATIVE_EXIT_EARLY_FIRMWARE_CHECK==10u &&
        KUI_VMU_NATIVE_EXIT_EARLY_FIRMWARE_LITERAL_POOL==11u);
    compare(NULL);
#if KUI_NATIVE_EXIT_RULE_FORMS
    CHECK(KUI_VMU_NATIVE_EXIT_PVR_PAIR_ONLY==12u && KUI_VMU_NATIVE_EXIT_PVR_PAIR_LOADER==13u &&
        KUI_VMU_NATIVE_EXIT_EARLY_LOADER==14u && KUI_VMU_NATIVE_EXIT_PVR_COMPACT_FIRMWARE==15u &&
        KUI_VMU_NATIVE_EXIT_FAMILY_FILL==16u && KUI_VMU_NATIVE_EXIT_PVR_CLEAR_POOL==17u &&
        KUI_VMU_NATIVE_EXIT_PAIR_COMPACT==18u && KUI_VMU_NATIVE_EXIT_PAIR_RESTART==19u &&
        KUI_VMU_NATIVE_EXIT_PAIR_FIRMWARE_RESTART==20u &&
        KUI_VMU_NATIVE_EXIT_RULE_FIRST==12u && KUI_VMU_NATIVE_EXIT_RULE_LAST==TEST_RULE_LAST &&
        KUI_VMU_NATIVE_EXIT_RULE_BIT(12u)==1u && KUI_VMU_NATIVE_EXIT_RULE_BIT(17u)==32u &&
        KUI_VMU_NATIVE_EXIT_RULE_BIT(18u)==64u && KUI_VMU_NATIVE_EXIT_RULE_BIT(20u)==256u);
#if KUI_NATIVE_PD107
    const uint32_t families[]={0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,
#if KUI_NATIVE_PD202
        23,24,25,26,27,
#endif
        UINT32_MAX};
    const uint32_t starts[]={0,1,UINT32_C(0x8c020000),UINT32_MAX-7u,UINT32_MAX-17u,UINT32_MAX-47u,UINT32_MAX-53u,UINT32_MAX-75u,UINT32_MAX};
#else
    const uint32_t families[]={0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,UINT32_MAX};
    const uint32_t starts[]={0,1,UINT32_C(0x8c020000),UINT32_MAX-7u,UINT32_MAX-47u,UINT32_MAX-53u,UINT32_MAX-75u,UINT32_MAX};
#endif
    const uint32_t counts[]={0,1,2,3,4,5,UINT32_MAX};
    const uint32_t thirds[]={0,1,UINT32_C(0x8c030000),UINT32_MAX-75u,UINT32_MAX-105u,UINT32_MAX-111u,UINT32_MAX};
#else
    const uint32_t families[]={0,1,2,3,4,5,6,7,8,9,10,11,12,UINT32_MAX};
    const uint32_t counts[]={0,1,2,3,4,5,UINT32_MAX};
    const uint32_t starts[]={0,1,UINT32_C(0x8c020000),UINT32_MAX-7u,UINT32_MAX-75u,UINT32_MAX};
    const uint32_t thirds[]={0,1,UINT32_C(0x8c030000),UINT32_MAX-75u,UINT32_MAX};
#endif
    const uint32_t fourths[]={0,1,UINT32_MAX};
    struct kui_vmu_native_exit e={.version=2u,.bytes=52u};
    for(unsigned f=0;f<sizeof(families)/sizeof(families[0]);f++)
    for(unsigned c=0;c<sizeof(counts)/sizeof(counts[0]);c++)
    for(unsigned a=0;a<sizeof(starts)/sizeof(starts[0]);a++) {
        e.family=families[f];e.count=counts[c];e.entries[0]=starts[a];
#if KUI_NATIVE_EXIT_RULE_FORMS
        const uint32_t seconds[]={0,e.entries[0]+6u,e.entries[0]+8u,e.entries[0]+10u,
#if KUI_NATIVE_PD107
            e.entries[0]+16u,e.entries[0]+18u,e.entries[0]+20u,
#endif
            e.entries[0]+46u,e.entries[0]+48u,e.entries[0]+52u,e.entries[0]+54u,e.entries[0]+56u,
#if KUI_NATIVE_PD202
            e.entries[0]+58u,e.entries[0]+60u,
#endif
            UINT32_MAX};
#else
        const uint32_t seconds[]={0,e.entries[0]+6u,e.entries[0]+8u,e.entries[0]+10u,UINT32_MAX};
#endif
        for(unsigned b=0;b<sizeof(seconds)/sizeof(seconds[0]);b++)
        for(unsigned d=0;d<sizeof(thirds)/sizeof(thirds[0]);d++)
        for(unsigned h=0;h<sizeof(fourths)/sizeof(fourths[0]);h++) {
            e.entries[1]=seconds[b];e.entries[2]=thirds[d];e.entries[3]=fourths[h];
#if KUI_NATIVE_EXIT_RULE_FORMS
            const uint32_t thunks[]={0,1,e.entries[2]+74u,e.entries[2]+76u,e.entries[2]+104u,
                e.entries[2]+106u,e.entries[2]+108u,e.entries[2]+110u,e.entries[2]+112u,UINT32_MAX};
#else
            const uint32_t thunks[]={0,1,e.entries[2]+74u,e.entries[2]+76u,UINT32_MAX};
#endif
            for(unsigned t=0;t<sizeof(thunks)/sizeof(thunks[0]);t++){e.exec_thunk=thunks[t];compare(&e);}
        }
    }
    uint32_t state=UINT32_C(0x7a12539b);
    for(unsigned i=0;i<200000u;i++) {
        uint32_t words[13];for(unsigned j=0;j<13u;j++)words[j]=random_word(&state);
#if KUI_NATIVE_EXIT_RULE_FORMS
        memcpy(&e,words,sizeof(e));e.family=random_word(&state)%28u;
#else
        memcpy(&e,words,sizeof(e));e.family=random_word(&state)%14u;
#endif
        e.version=(i&1u)?2u:random_word(&state);e.bytes=(i&2u)?52u:random_word(&state);
        e.count=random_word(&state)%6u;compare(&e);
    }
    for(unsigned family=1;family<=11;family++) {
        e=(struct kui_vmu_native_exit){.version=2u,.bytes=52u,.family=family,.count=3u,
            .entries={UINT32_C(0x8c020000),UINT32_C(0x8c020008),UINT32_C(0x8c030000),0u},
            .exec_thunk=UINT32_C(0x8c03004c)};
        if(family==4u || family==7u){e.count=2u;e.entries[2]=e.exec_thunk=0u;}
        if(family==6u){e.count=4u;e.entries[3]=UINT32_C(0x8c040000);}
        if(family==9u || family==10u || family==11u)e.exec_thunk=0u;
        CHECK(reference(&e));compare(&e);
        uint32_t words[13];memcpy(words,&e,sizeof(e));
        for(unsigned word=0;word<13;word++)for(unsigned bit=0;bit<32;bit++) {
            words[word]^=UINT32_C(1)<<bit;memcpy(&e,words,sizeof(e));compare(&e);
            words[word]^=UINT32_C(1)<<bit;
        }
    }
#if KUI_NATIVE_EXIT_RULE_FORMS
    /* One valid record of each rule family, then every single-bit change of
     * it: each either stays a valid record by the reference or is refused. */
    for(unsigned family=12;family<=20;family++) {
        const uint32_t pair=family==14u?8u:family==16u||family>=18u?48u:54u;
        const uint32_t thunk=family==15u||family==18u?76u:family==17u?112u:106u;
        const bool no_thunk=family==12u||family==19u||family==20u,four=family==15u||family==20u;
        e=(struct kui_vmu_native_exit){.version=2u,.bytes=52u,.family=family,.count=3u,
            .entries={UINT32_C(0x8c020000),UINT32_C(0x8c020000)+pair,UINT32_C(0x8c030000),0u},
            .exec_thunk=UINT32_C(0x8c030000)+thunk};
        if(family==12u){e.count=2u;e.entries[2]=e.exec_thunk=0u;}
        if(four){e.count=4u;e.entries[3]=UINT32_C(0x8c040000);}
        if(no_thunk)e.exec_thunk=0u;
        CHECK(reference(&e) && kui_vmu_native_exit_shape_valid(&e));compare(&e);
        /* One field wrong, each alone: the pair's distance (also 54, the
         * PVR pair's, and 8, the early pair's), no first entry, the count,
         * a fourth entry where none belongs or none where one does, a thunk
         * moved, a thunk where none belongs and none where one does, the
         * third entry. */
        struct kui_vmu_native_exit wrong=e;
        wrong.entries[1]+=2u;CHECK(!kui_vmu_native_exit_shape_valid(&wrong));wrong=e;
        wrong.entries[1]=wrong.entries[0]+(pair==54u?48u:54u);CHECK(!kui_vmu_native_exit_shape_valid(&wrong));wrong=e;
        wrong.entries[1]=wrong.entries[0]+8u;CHECK(family==14u || !kui_vmu_native_exit_shape_valid(&wrong));wrong=e;
        wrong.entries[0]=0u;wrong.entries[1]=pair;CHECK(!kui_vmu_native_exit_shape_valid(&wrong));wrong=e;
        wrong.count^=1u;CHECK(!kui_vmu_native_exit_shape_valid(&wrong));wrong=e;
        wrong.entries[3]=four?0u:UINT32_C(0x8c040000);CHECK(!kui_vmu_native_exit_shape_valid(&wrong));wrong=e;
        if(no_thunk) {
            wrong.exec_thunk=e.entries[2]?e.entries[2]+76u:UINT32_C(0x8c03004c);
            CHECK(!kui_vmu_native_exit_shape_valid(&wrong));wrong=e;
        } else {
            wrong.exec_thunk+=2u;CHECK(!kui_vmu_native_exit_shape_valid(&wrong));wrong=e;
            wrong.exec_thunk=0u;CHECK(!kui_vmu_native_exit_shape_valid(&wrong));wrong=e;
            wrong.exec_thunk=e.entries[2]+(thunk==76u?106u:76u);CHECK(!kui_vmu_native_exit_shape_valid(&wrong));wrong=e;
        }
        wrong.entries[2]=family==12u?UINT32_C(0x8c030000):0u;CHECK(!kui_vmu_native_exit_shape_valid(&wrong));
        uint32_t words[13];memcpy(words,&e,sizeof(e));
        for(unsigned word=0;word<13;word++)for(unsigned bit=0;bit<32;bit++) {
            words[word]^=UINT32_C(1)<<bit;memcpy(&e,words,sizeof(e));compare(&e);
            words[word]^=UINT32_C(1)<<bit;
        }
    }
#if KUI_NATIVE_PD107
    /* Family 21 (docs/cdda-early-sdk-pd107-spec.md 3.5), named cases: the
     * pair 18 apart, two entries, no third, fourth or thunk; 12 bytes for
     * both windows. */
    e=(struct kui_vmu_native_exit){.version=2u,.bytes=52u,.family=21u,.count=2u,
        .entries={UINT32_C(0x8c0a0000),UINT32_C(0x8c0a0012),0u,0u}};
    CHECK(reference(&e) && kui_vmu_native_exit_shape_valid(&e));compare(&e);
    CHECK(kui_vmu_native_exit_window(&e,0u)==12u && kui_vmu_native_exit_window(&e,1u)==12u);
    {
        struct kui_vmu_native_exit wrong=e;
        const uint32_t distances[]={8u,16u,20u,48u,54u};
        for(unsigned i=0;i<sizeof(distances)/sizeof(distances[0]);i++) {
            wrong.entries[1]=wrong.entries[0]+distances[i];CHECK(!kui_vmu_native_exit_shape_valid(&wrong));wrong=e;
        }
        wrong.entries[0]=0u;wrong.entries[1]=18u;CHECK(!kui_vmu_native_exit_shape_valid(&wrong));wrong=e;
        wrong.count=3u;CHECK(!kui_vmu_native_exit_shape_valid(&wrong));wrong=e;
        wrong.entries[2]=UINT32_C(0x8c0b0000);CHECK(!kui_vmu_native_exit_shape_valid(&wrong));wrong=e;
        wrong.entries[3]=UINT32_C(0x8c0b0000);CHECK(!kui_vmu_native_exit_shape_valid(&wrong));wrong=e;
        wrong.exec_thunk=UINT32_C(0x8c0b0000);CHECK(!kui_vmu_native_exit_shape_valid(&wrong));wrong=e;
        wrong.family=22u;CHECK(!kui_vmu_native_exit_shape_valid(&wrong));
    }
#endif
#if KUI_NATIVE_DISC_CHECK_PASS
    /* docs/cdda-disc-check-a1-spec.md 3.2 and 5 (fix A1): for one
     * shape-valid record of each family, entries[1] (the disc check) is
     * never hooked; entries[0] is not hooked exactly for the early pair
     * (families 7, 8, 10, 11, 14), whose eight-byte head borrows the second
     * entry's veneer; entries[2] and entries[3] are hooked. */
    for(unsigned family=1;family<=TEST_RULE_LAST;family++) {
        if(family>21u && family<26u)continue; /* not offered in this build */
        const bool early=family==7u || family==8u || family==10u || family==11u || family==14u;
        const uint32_t pair=early?8u:family==12u||family==13u||family==15u||family==17u?54u:
            family==16u||(family>=18u&&family<=20u)?48u:family==21u?18u:family==26u?58u:0x100u;
        const unsigned count=family==4u||family==7u||family==12u||family==21u||family==26u?2u:
            family==6u||family==15u||family==20u?4u:3u;
        const uint32_t thunk=family==5u?64u:family==8u||family==15u||family==18u?76u:
            family==13u||family==14u||family==16u?106u:family==17u?112u:0u;
        e=(struct kui_vmu_native_exit){.version=2u,.bytes=52u,.family=family,.count=count,
            .entries={UINT32_C(0x8c020000),UINT32_C(0x8c020000)+pair,count>2u?UINT32_C(0x8c030000):0u,
                count>3u?UINT32_C(0x8c040000):0u}};
        e.exec_thunk=thunk?e.entries[2]+thunk:0u;
        CHECK(reference(&e) && kui_vmu_native_exit_shape_valid(&e));
        CHECK(!kui_vmu_native_exit_hooked(&e,1u));
        CHECK(kui_vmu_native_exit_hooked(&e,0u)==!early);
        CHECK(kui_vmu_native_exit_hooked(&e,2u) && kui_vmu_native_exit_hooked(&e,3u));
    }
    printf("Disc check pass (A1): entries[1] dropped in families 1 to %u, entries[0] in 7, 8, 10, 11, 14 only\n",TEST_RULE_LAST);
#endif
    printf("Exit descriptor reference: %u checks across twenty families, null roles, aliases, wrap, invalid tags and bit mutants\n",checks);
#else
    printf("Exit descriptor reference: %u checks across eleven families, null roles, aliases, wrap, invalid tags and bit mutants\n",checks);
#endif
    return 0;
}
