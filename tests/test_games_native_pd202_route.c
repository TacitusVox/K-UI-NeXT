/* SPDX-License-Identifier: GPL-3.0-only */
/* The pd 2.02 reader's route (docs/cdda-cleopatra-study.md 4.4, commit 7):
 * the trial selector, the repeat key, the two families' admission, and
 * K-UI's launch check with the route on and off (the fixture
 * tests/test_games_native_cache.c, built with K-UI's switches by
 * tests/test_games_native_pd202_route.py).
 * usage: test-games-native-pd202-route PUBLISHED(hex) [PROGRAM [REFUSED...]] */
#define KUI_GAMES_NATIVE_CACHE_TEST_MAIN native_cache_tests
#include "test_games_native_cache.c"
#include "kui/game_metadata.h"
#include "../src/apps/games_cdda_trials.inc"
#if !defined(KUI_NATIVE_PD202) || !KUI_NATIVE_PD202
#error "build with KUI_NATIVE_PD202=1"
#endif
static const struct cdda_trial *find(const char *product,const char *version,const char *region) {
    static struct kui_game_metadata m;memset(&m,0,sizeof(m));
    snprintf(m.product,sizeof(m.product),"%s",product);snprintf(m.version,sizeof(m.version),"%s",version);
    snprintf(m.region,sizeof(m.region),"%s",region);return cdda_trial_find(&m);
}
static void selector(void) {
    const struct cdda_trial *t=find("T16603M","V2.001","J");
    CHECK(t && t->reader==&trial_pd202 && t->bytes==558756u && t->crc==UINT32_C(0x07c9deef));
    CHECK(!cdda_trial_runs_build(t->reader,&(struct kui_runtime_info){.build="1897440c59f4"}));
    CHECK(!find("T16603M","V2.000","J") && !find("T16603M","V2.001","U") && !find("T16603N","V2.001","J"));
    CHECK(find("T15002M","V1.001","J")->reader==&trial_l);
    /* The lease descriptor is not the title routes' (0x37000). */
    native_cache_pd202_route=true;size_t a=0u,b=0u;
    const int with=native_cache_dual_find(&package,&a);
    native_cache_pd202_route=false;CHECK(with==native_cache_dual_find(&package,&b) && a==b);
    printf("selector: one pressing takes the pd 2.02 reader, by product, version and region\n");
}
/* Driver family 6 and exit family 26 are admitted together, for the
 * combined reader, on the route alone. */
static void admission(void) {
    static struct kui_vmu_native_resolution r;
    for(unsigned i=0;i<16u;i++) {
        memset(&r,0,sizeof(r));
        r.driver.family=i&1u?KUI_VMU_NATIVE_FAMILY_PD202_V1:1u;r.exits.family=i&2u?KUI_VMU_NATIVE_EXIT_PD202_PAIR:1u;
        native_cache_pd202_route=(i&4u)!=0u;const bool dual=(i&8u)!=0u;
        const bool ours=(i&3u)==3u,neither=!(i&3u);
        CHECK(kui_native_exit_rule_admitted(package.data,package.info.payload_bytes,dual,r.exits.family)==
            (!(i&2u) || ((i&4u) && dual)));
        CHECK(kui_native_reader_admits_sdk_proof(package.data,package.info.payload_bytes,dual,&r)==
            (neither || (ours && (i&4u) && dual)));
    }
    native_cache_pd202_route=false;
    /* No published bit stands for the rule: the reader's word names Lake
     * Masters with it. */
    CHECK(!(kui_native_exit_rules_allowed(package.data,package.info.payload_bytes,true)&
        KUI_VMU_NATIVE_EXIT_RULE_BIT(KUI_VMU_NATIVE_EXIT_PD202_PAIR)));
    printf("admission: driver family 6 with exit family 26, on the route alone\n");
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
static uint8_t *load_program(const char *path,size_t *bytes) {
    FILE *f=fopen(path,"rb");CHECK(f && !fseek(f,0,SEEK_END));const long n=ftell(f);rewind(f);
    uint8_t *boot=malloc((size_t)n);CHECK(boot && fread(boot,1,(size_t)n,f)==(size_t)n);fclose(f);
    *bytes=(size_t)n;return boot;
}
static void programs(uint32_t published,int count,char **paths) {
    test_kui_exit_rule_bits=0x37ffu;test_kui_pd107_allowed=true;test_kui_pd107_ram_end_allowed=true;
    test_kui_data_word_proof=true;test_kui_start_rows=true;test_kui_heap_v201_allowed=true;
    test_kui_layout_unaligned_allowed=true;test_kui_early_sdk_allowed=true;
    for(int i=0;i<count;i++) {
        size_t n;uint8_t *boot=load_program(paths[i],&n),with[32],without[32];
        allocator_clear();rule_module(boot,n,true,published);
        key_of(boot,n,without);native_cache_pd202_route=true;key_of(boot,n,with);native_cache_pd202_route=false;
        CHECK(memcmp(with,without,32u));
        bool hit=false;
        const enum native_cache_result off=launch(boot,n,true,&hit);
        CHECK(off==NATIVE_CACHE_UNSUPPORTED && !strstr(log_text,"pd 2.02"));
        if(i) {
            /* Another pd 2.02 program is refused even with the route's flag. */
            native_cache_pd202_route=true;CHECK(launch(boot,n,true,&hit)==NATIVE_CACHE_UNSUPPORTED && !hit);
            native_cache_pd202_route=false;free(boot);continue;
        }
        /* On: ready with its own record, stored under a key of its own; the
         * next launch replays it, and it is not found without the route. */
        native_cache_pd202_route=true;
        CHECK(launch(boot,n,true,&hit)==NATIVE_CACHE_READY && !hit);
        CHECK(strstr(log_text,"controller pd 2.02") && strstr(log_text,"exit rule family 26") &&
            strstr(log_text,"reviewed start-up pool"));
        const uint8_t *wire=NULL,*pin=NULL;struct kui_vmu_native_resolution r;
        CHECK(kui_vmu_native_cache_seed_read(module+RULE_SEED_AT,KUI_VMU_NATIVE_CACHE_SEED_BYTES,&wire,&pin) &&
            kui_vmu_native_resolution_cache_inspect_config(wire,KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES,&r));
        CHECK(r.driver.family==KUI_VMU_NATIVE_FAMILY_PD202_V1 && r.exits.family==KUI_VMU_NATIVE_EXIT_PD202_PAIR &&
            r.call.entry_begin==UINT32_C(0x8c18c940) && r.call.entry_bytes==UINT32_C(0x00e736c0));
        CHECK(launch(boot,n,true,&hit)==NATIVE_CACHE_READY && hit && !io.builds &&
            strstr(log_text,"controller pd 2.02"));
        native_cache_pd202_route=false;
        CHECK(launch(boot,n,true,&hit)==off && !hit);
        /* A reader without start rows, the data-word proof or unaligned
         * buffers refuses it on the route as well. */
        native_cache_pd202_route=true;
        test_kui_start_rows=false;CHECK(launch(boot,n,false,&hit)==NATIVE_CACHE_UNSUPPORTED);test_kui_start_rows=true;
        test_kui_layout_unaligned_allowed=false;CHECK(launch(boot,n,false,&hit)!=NATIVE_CACHE_READY);
        test_kui_layout_unaligned_allowed=true;
        /* One changed bit of the program: no start-up row, so no record. */
        boot[n-1u]^=1u;CHECK(launch(boot,n,false,&hit)==NATIVE_CACHE_UNSUPPORTED);
        native_cache_pd202_route=false;
        printf("the program: refused without the route; with it ready, pool %08X + %08X, and replayed on the next launch\n",
            (unsigned)r.call.entry_begin,(unsigned)r.call.entry_bytes);
        free(boot);
    }
    if(count>1)printf("%d other programs: refused with and without the route\n",count-1);
}
int main(int argc,char **argv) {
    if(argc<2)return 2;
    static uint8_t boot[4096];for(unsigned i=0;i<sizeof(boot);i++)boot[i]=(uint8_t)(i*7u+3u);
    const uint32_t published=(uint32_t)strtoul(argv[1],NULL,16);
    allocator_clear();rule_module(boot,sizeof(boot),true,published);
    selector();admission();
    uint8_t a[32],b[32],c[32];key_of(boot,sizeof(boot),a);native_cache_pd202_route=true;key_of(boot,sizeof(boot),b);
    native_cache_pd202_route=false;key_of(boot,sizeof(boot),c);CHECK(memcmp(a,b,32u) && !memcmp(a,c,32u));
    printf("repeat key: its own with the route, today's without it\n");
    programs(published,argc-2,argv+2);
    printf("pd 2.02 route: %u checks passed\n",checks);return 0;
}
