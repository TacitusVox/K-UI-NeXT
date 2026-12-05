/* SPDX-License-Identifier: GPL-3.0-only */
/* An independent branch-form specification for the factored descriptor
 * predicate. This proves metadata equivalence, never executable admission. */
#include "kui/vmu_native_exit.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned checks;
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
        KUI_VMU_NATIVE_EXIT_RULE_FIRST==12u && KUI_VMU_NATIVE_EXIT_RULE_LAST==17u &&
        KUI_VMU_NATIVE_EXIT_RULE_BIT(12u)==1u && KUI_VMU_NATIVE_EXIT_RULE_BIT(17u)==32u);
    const uint32_t families[]={0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,UINT32_MAX};
    const uint32_t counts[]={0,1,2,3,4,5,UINT32_MAX};
    const uint32_t starts[]={0,1,UINT32_C(0x8c020000),UINT32_MAX-7u,UINT32_MAX-47u,UINT32_MAX-53u,UINT32_MAX-75u,UINT32_MAX};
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
            e.entries[0]+46u,e.entries[0]+48u,e.entries[0]+52u,e.entries[0]+54u,e.entries[0]+56u,UINT32_MAX};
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
        memcpy(&e,words,sizeof(e));e.family=random_word(&state)%20u;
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
    for(unsigned family=12;family<=17;family++) {
        const uint32_t pair=family==14u?8u:family==16u?48u:54u;
        const uint32_t thunk=family==15u?76u:family==17u?112u:106u;
        e=(struct kui_vmu_native_exit){.version=2u,.bytes=52u,.family=family,.count=3u,
            .entries={UINT32_C(0x8c020000),UINT32_C(0x8c020000)+pair,UINT32_C(0x8c030000),0u},
            .exec_thunk=UINT32_C(0x8c030000)+thunk};
        if(family==12u){e.count=2u;e.entries[2]=e.exec_thunk=0u;}
        if(family==15u){e.count=4u;e.entries[3]=UINT32_C(0x8c040000);}
        CHECK(reference(&e) && kui_vmu_native_exit_shape_valid(&e));compare(&e);
        /* One field wrong, each alone. */
        struct kui_vmu_native_exit wrong=e;
        wrong.entries[1]+=2u;CHECK(!kui_vmu_native_exit_shape_valid(&wrong));wrong=e;
        wrong.entries[0]=0u;wrong.entries[1]=pair;CHECK(!kui_vmu_native_exit_shape_valid(&wrong));wrong=e;
        wrong.count^=1u;CHECK(!kui_vmu_native_exit_shape_valid(&wrong));wrong=e;
        wrong.entries[3]=family==15u?0u:UINT32_C(0x8c040000);CHECK(!kui_vmu_native_exit_shape_valid(&wrong));wrong=e;
        wrong.exec_thunk+=2u;CHECK(!kui_vmu_native_exit_shape_valid(&wrong));wrong=e;
        wrong.entries[2]=family==12u?UINT32_C(0x8c030000):0u;CHECK(!kui_vmu_native_exit_shape_valid(&wrong));
        uint32_t words[13];memcpy(words,&e,sizeof(e));
        for(unsigned word=0;word<13;word++)for(unsigned bit=0;bit<32;bit++) {
            words[word]^=UINT32_C(1)<<bit;memcpy(&e,words,sizeof(e));compare(&e);
            words[word]^=UINT32_C(1)<<bit;
        }
    }
    printf("Exit descriptor reference: %u checks across seventeen families, null roles, aliases, wrap, invalid tags and bit mutants\n",checks);
#else
    printf("Exit descriptor reference: %u checks across eleven families, null roles, aliases, wrap, invalid tags and bit mutants\n",checks);
#endif
    return 0;
}
