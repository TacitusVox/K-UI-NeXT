/* SPDX-License-Identifier: GPL-3.0-only */
/* Round B1's route (docs/cdda-b1-build-spec.md 4, commit 6): the trial
 * selector, the repeat key, and K-UI's launch check with the route on and
 * off (the fixture tests/test_games_native_cache.c, built with K-UI's
 * switches by tests/test_games_native_b1_route.py).
 * usage: test-games-native-b1-route PUBLISHED(hex) [PROGRAM...] */
#define KUI_GAMES_NATIVE_CACHE_TEST_MAIN native_cache_tests
#include "test_games_native_cache.c"
#include "kui/game_metadata.h"
#include "../src/apps/games_cdda_trials.inc"
#if !defined(KUI_NATIVE_B1_ARENA) || !KUI_NATIVE_B1_ARENA
#error "build with KUI_NATIVE_B1_ARENA=1"
#endif
static const char *const six[6][3]={{"T30801M","V1.007","J"},{"T40201D 50","V1.001","E"},{"T40202N","V1.001","U"},
    {"T-8101D-50","V1.010","E"},{"T-8102N","V1.000","U"},{"T18805M","V1.002","J"}};
static const struct cdda_trial *find(const char *product,const char *version,const char *region) {
    static struct kui_game_metadata m;memset(&m,0,sizeof(m));
    snprintf(m.product,sizeof(m.product),"%s",product);snprintf(m.version,sizeof(m.version),"%s",version);
    snprintf(m.region,sizeof(m.region),"%s",region);return cdda_trial_find(&m);
}
static void selector(void) {
    for(unsigned i=0;i<6u;i++) {
        const struct cdda_trial *t=find(six[i][0],six[i][1],six[i][2]);
        CHECK(t && t->reader==(i==5u?&trial_fp:&trial_b1) && !cdda_trial_runs_build(t->reader,&(struct kui_runtime_info){.build="1897440c59f4"}));
        CHECK(!find(six[i][0],"V9.999",six[i][2]) && !find(six[i][0],six[i][1],"X") && !find("T-0",six[i][1],six[i][2]));
        for(unsigned k=0;k<i;k++)CHECK(find(six[k][0],six[k][1],six[k][2])->bytes!=t->bytes);
    }
    CHECK(find("T15002M","V1.001","J")->reader==&trial_l);
#if defined(KUI_NATIVE_ROGUE_SPEAR) && KUI_NATIVE_ROGUE_SPEAR
    /* Rogue Spear, Europe (docs/cdda-rogue-spear-study.md 6.3): the
     * launcher's size, the game program's CRC-32, a reader of its own. */
    const struct cdda_trial *spear=find("T45002D-05","V1.001","E");
    CHECK(spear && spear->reader==&trial_r && spear->bytes==169120u && spear->crc==UINT32_C(0xcda7d79c));
    CHECK(!cdda_trial_runs_build(spear->reader,&(struct kui_runtime_info){.build="1897440c59f4"}));
    CHECK(!find("T45002D-05","V1.000","E") && !find("T45002D-05","V1.001","U") && !find("T45002D","V1.001","E"));
#endif
#if defined(KUI_NATIVE_QUAKE3) && KUI_NATIVE_QUAKE3
    /* Quake III Arena, US (docs/pack-quake3-cdda-spec.md 7.3): the launcher's
     * size, the game program's CRC-32, a reader of its own. */
    const struct cdda_trial *quake=find("MK-51061","V0.800","U");
    CHECK(quake && quake->reader==&trial_q3 && quake->bytes==98692u && quake->crc==UINT32_C(0x21b6b077));
    CHECK(!cdda_trial_runs_build(quake->reader,&(struct kui_runtime_info){.build="dfd2c53fd015"}));
    CHECK(!find("MK-51061","V0.801","U") && !find("MK-51061","V0.800","E") && !find("MK-5106150","V0.800","U"));
#endif
#if defined(KUI_NATIVE_VRALLY) && KUI_NATIVE_VRALLY
    CHECK(find("T15110N","V1.001","U")->reader==&trial_vr && find("T15105D 50","V0.002","E")->reader==&trial_vr);
    CHECK(!find("T15110N","V1.001","E") && !find("T15105D 50","V0.001","E") && !find("T15105D","V0.002","E"));
#endif
#if defined(KUI_NATIVE_B2_ARENA) && KUI_NATIVE_B2_ARENA
    /* Round B2's four pressings and Mortal Kombat Gold's two, and no other of
     * the same games. The last three take the Mortal Kombat Gold reader. */
    static const char *const four[6][3]={{"T44303N","V1.001","U"},{"T13004N","V1.000","U"},{"HDR-0040","V1.012","J"},
        {"T-8116N","V1.001","U"},{"T-9701N","V1.006","U"},{"T-9701N","V1.001","U"}};
    for(unsigned i=0;i<6u;i++) {
        const struct cdda_trial *t=find(four[i][0],four[i][1],four[i][2]);CHECK(t && t->reader==(i<3u?&trial_b2:&trial_mk));
        CHECK(!cdda_trial_runs_build(t->reader,&(struct kui_runtime_info){.build=i<3u?"dfd2c53fd015":"ff76b427d4c2"}));
        CHECK(!cdda_trial_runs_build(t->reader,&(struct kui_runtime_info){.build="9f98ffd68fd3"}));
        CHECK(!find(four[i][0],"V9.999",four[i][2]) && !find(four[i][0],four[i][1],"E") && !find("T-0",four[i][1],four[i][2]));
    }
#endif
#if defined(KUI_NATIVE_RALLY_EUROPE) && KUI_NATIVE_RALLY_EUROPE
    /* South Park Rally's European disc has a reader of its own. */
    {
        const struct cdda_trial *t=find("T-8112D-50","V1.001","E");CHECK(t && t->reader==&trial_spe);
        CHECK(!cdda_trial_runs_build(t->reader,&(struct kui_runtime_info){.build="dfd2c53fd015"}));
        CHECK(!find("T-8112D-50","V1.000","E") && !find("T-8112D-50","V1.001","U") && !find("T-8112D","V1.001","E") &&
            !find("T-8116N","V1.001","E"));
    }
#endif
#if defined(KUI_NATIVE_FISHEYES) && KUI_NATIVE_FISHEYES
    /* Fisheyes Wild has a reader of its own; Reel Fishing Wild keeps round B2's. */
    {
        const struct cdda_trial *t=find("T9105M","V1.003","J");CHECK(t && t->reader==&trial_few);
        CHECK(!cdda_trial_runs_build(t->reader,&(struct kui_runtime_info){.build="ff76b427d4c2"}));
        CHECK(!find("T9105M","V9.999","J") && !find("T9105M","V1.003","U") && !find("T44303N","V1.003","J"));
    }
#endif
#if defined(KUI_NATIVE_DEEP_FIGHTER) && KUI_NATIVE_DEEP_FIGHTER
    /* Deep Fighter's four versions have one reader. */
    static const char *const deep[4][3]={{"T17704D 05","V1.002","E"},{"T17705N","V1.002","U"},
        {"T17704D 18","V1.001","E"},{"T17704D 09","V1.002","E"}};
    for(unsigned i=0;i<4u;++i) {
        const struct cdda_trial *t=find(deep[i][0],deep[i][1],deep[i][2]);CHECK(t && t->reader==&trial_df);
        CHECK(!cdda_trial_runs_build(t->reader,&(struct kui_runtime_info){.build="d94198d6b3f1"}));
        CHECK(!find(deep[i][0],"V9.999",deep[i][2]) && !find(deep[i][0],deep[i][1],"J"));
    }
#endif
#if defined(KUI_NATIVE_MK_EUROPE) && KUI_NATIVE_MK_EUROPE
    /* Mortal Kombat Gold's European disc has a reader of its own. */
    {
        const struct cdda_trial *t=find("T9701D","V1.006","E");CHECK(t && t->reader==&trial_mke);
        CHECK(!cdda_trial_runs_build(t->reader,&(struct kui_runtime_info){.build="dfd2c53fd015"}));
        CHECK(!find("T9701D","V1.001","E") && !find("T9701D","V1.006","U") && !find("T-9701N","V1.006","E"));
    }
#endif
#if defined(KUI_NATIVE_HOOPZ) && KUI_NATIVE_HOOPZ
    /* NBA Hoopz and Sega Worldwide Soccer 2000 share one reader. */
    static const char *const hs[5][3]={{"T9709N","V2.000","U"},{"T9713D","V1.000","E"},{"51031-50","V1.200","E"},
        {"51031-50","V1.300","E"},{"MK51083 50","V1.030","E"}};
    for(unsigned i=0;i<5u;++i) {
        const struct cdda_trial *t=find(hs[i][0],hs[i][1],hs[i][2]);CHECK(t && t->reader==&trial_hs);
        CHECK(!cdda_trial_runs_build(t->reader,&(struct kui_runtime_info){.build="174f6ed7ddbc"}));
        CHECK(!find(hs[i][0],"V9.999",hs[i][2]) && !find(hs[i][0],hs[i][1],"J"));
    }
#endif
#if defined(KUI_NATIVE_GGX_ARENA) && KUI_NATIVE_GGX_ARENA
    /* Guilty Gear X (docs/cdda-unknown-sound-driver-study.md 5.2). */
    {
        const struct cdda_trial *t=find("T-2402M","V2.000","J");CHECK(t && t->reader==&trial_ggx);
        CHECK(!cdda_trial_runs_build(t->reader,&(struct kui_runtime_info){.build="dfd2c53fd015"}));
        CHECK(!find("T-2402M","V1.000","J") && !find("T-2402M","V2.000","U"));
    }
#endif
#if defined(KUI_NATIVE_GGS_ARENA) && KUI_NATIVE_GGS_ARENA
    /* Its sample disc has a reader of its own (section 6). */
    {
        const struct cdda_trial *t=find("6107937","V1.001","J");CHECK(t && t->reader==&trial_ggs);
        CHECK(!cdda_trial_runs_build(t->reader,&(struct kui_runtime_info){.build="264290f1b7ce"}));
        CHECK(!find("6107937","V2.000","J") && !find("6107937","V1.001","E") && !find("T-2402M","V1.001","J"));
    }
#endif
    /* The lease descriptor is not the title routes' (0x37000). */
    native_cache_b1_route=true;size_t a=0u,b=0u;
    const int with=native_cache_dual_find(&package,&a);
    native_cache_b1_route=false;CHECK(with==native_cache_dual_find(&package,&b) && a==b);
    printf("selector: six pressings take the B1 reader, each by product, version and region\n");
}
static void key_of(const uint8_t *image,size_t bytes,uint8_t key[32]) {
    uint8_t hash[32];digest(image,bytes,hash);native_repeat_key(key,hash,&map,&package,true,false,false,0u,false);
}
static enum native_cache_result launch(const uint8_t *boot,size_t bytes,bool publish,bool *hit) {
    memset(&io,0,sizeof(io));io.boot=boot;io.bytes=bytes;memcpy(module,before,sizeof(module));log_used=0u;log_text[0]=0;
    struct native_repeat_record *pending=NULL;bool standalone=false;struct native_cache_source_proof proof={0};
    enum native_cache_result r=native_cache_prepare_repeat(&game,&map,true,map.reader,false,&package,"/Games/Route",
        false,logger,cancelled,&proof,&standalone,&pending);
    *hit=strstr(log_text,"reused proof")!=NULL;
    if(pending) {if(publish)native_repeat_publish(pending,logger,cancelled);free(pending);}
    return r;
}
static void programs(uint32_t published,int count,char **paths) {
    test_kui_exit_rule_bits=0x37ffu;test_kui_pd107_allowed=true;test_kui_pd107_ram_end_allowed=true;
    test_kui_data_word_proof=true;test_kui_start_rows=true;test_kui_heap_v201_allowed=true;
    test_kui_layout_unaligned_allowed=true;test_kui_early_sdk_allowed=true;
    for(int i=0;i<count;i++) {
        FILE *f=fopen(paths[i],"rb");CHECK(f && !fseek(f,0,SEEK_END));const long n=ftell(f);rewind(f);
        uint8_t *boot=malloc((size_t)n),with[32],without[32];CHECK(boot && fread(boot,1,(size_t)n,f)==(size_t)n);fclose(f);
        allocator_clear();rule_module(boot,(size_t)n,true,published);
        key_of(boot,(size_t)n,without);native_cache_b1_route=true;key_of(boot,(size_t)n,with);native_cache_b1_route=false;
        CHECK(memcmp(with,without,32u));
        bool hit=false;
        /* Off: refused as today, and nothing is stored. */
        const enum native_cache_result off=launch(boot,(size_t)n,true,&hit);
        CHECK(off==NATIVE_CACHE_POOL_SMALL || off==NATIVE_CACHE_UNSUPPORTED);
        /* On: ready with the arena's record, stored under a key of its own; the
         * next launch replays it, and it is not found without the route. */
        native_cache_b1_route=true;
        CHECK(launch(boot,(size_t)n,true,&hit)==NATIVE_CACHE_READY && !hit);
        const uint8_t *wire=NULL,*pin=NULL;struct kui_vmu_native_resolution r;
        CHECK(kui_vmu_native_cache_seed_read(module+RULE_SEED_AT,KUI_VMU_NATIVE_CACHE_SEED_BYTES,&wire,&pin) &&
            kui_vmu_native_resolution_cache_inspect_config(wire,KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES,&r));
        CHECK(r.heap.family==KUI_VMU_NATIVE_HEAP_ARENA && r.call.entry_bytes==UINT32_C(0x47000));
        /* Round B2's two controller rules (D14, D20) and Mortal Kombat Gold's
         * and NBA Hoopz's (D15) leave no stored record, nor does the soccer
         * games' (D21): those launches run the whole check again. */
        const bool hoopz=n==11634177 || n==11683073;
        const bool kept=n!=1819524 && n!=1816900 && n!=1182628 && n!=1184772 && n!=6326337 && n!=6290273 && n!=6327873 &&
            !hoopz && n!=1089680 && n!=1089744 && n!=1386340;
        /* Mortal Kombat Gold's three programs and NBA Hoopz's two have a reviewed record in K-UI
         * (games_native_large_rows.inc): no launch builds one. */
        const bool reviewed=n==6326337 || n==6290273 || n==6327873 || hoopz;
        CHECK((io.builds==0u)==reviewed);
        CHECK(launch(boot,(size_t)n,true,&hit)==NATIVE_CACHE_READY && hit==kept && (io.builds==0u)==(kept || reviewed));
        native_cache_b1_route=false;
        CHECK(launch(boot,(size_t)n,true,&hit)==off && !hit);
        printf("program %d: refused without the route (%s); with it ready, arena %08X, and %s on the next launch\n",
            i+1,off==NATIVE_CACHE_POOL_SMALL?"pool small":"no pool found",(unsigned)r.call.entry_begin,
            kept?"replayed":reviewed?"from K-UI's reviewed record again":"checked in full again");
        free(boot);
    }
}
int main(int argc,char **argv) {
    if(argc<2)return 2;
    static uint8_t boot[4096];for(unsigned i=0;i<sizeof(boot);i++)boot[i]=(uint8_t)(i*7u+3u);
    const uint32_t published=(uint32_t)strtoul(argv[1],NULL,16);
    allocator_clear();rule_module(boot,sizeof(boot),true,published);
    selector();
    uint8_t a[32],b[32],c[32];key_of(boot,sizeof(boot),a);native_cache_b1_route=true;key_of(boot,sizeof(boot),b);
    native_cache_b1_route=false;key_of(boot,sizeof(boot),c);CHECK(memcmp(a,b,32u) && !memcmp(a,c,32u));
    printf("repeat key: its own with the route, today's without it\n");
    programs(published,argc-2,argv+2);
    printf("B1 route: %u checks passed\n",checks);return 0;
}
