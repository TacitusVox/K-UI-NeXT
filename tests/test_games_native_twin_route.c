/* SPDX-License-Identifier: GPL-3.0-only */
/* The route of Shutokou Battle's trial disc (docs/cdda-shutokou-trial-study.md
 * 7.4 and 7.5): the trial selector, and K-UI's launch check of the program
 * with reader T's published word and with others (the fixture
 * tests/test_games_native_cache.c, built with K-UI's switches by
 * tests/test_games_native_twin_route.py).
 * usage: test-games-native-twin-route PUBLISHED(hex) [TRIAL [OTHER...]] */
#define KUI_GAMES_NATIVE_CACHE_TEST_MAIN native_cache_tests
#include "test_games_native_cache.c"
#include "kui/game_metadata.h"
#include "../src/apps/games_cdda_trials.inc"
#if !defined(KUI_NATIVE_TWIN_START) || !KUI_NATIVE_TWIN_START
#error "build with KUI_NATIVE_TWIN_START=1"
#endif
#define EVERYDAY UINT32_C(0xffa407ff)          /* bit 24, not bit 22 */
#define CALL_BIT (UINT32_C(1)<<24)
#define DIRECT_BIT (UINT32_C(1)<<22)
static const struct cdda_trial *find(const char *product,const char *version,const char *region) {
    static struct kui_game_metadata m;memset(&m,0,sizeof(m));
    snprintf(m.product,sizeof(m.product),"%s",product);snprintf(m.version,sizeof(m.version),"%s",version);
    snprintf(m.region,sizeof(m.region),"%s",region);return cdda_trial_find(&m);
}
static void selector(void) {
    const struct cdda_trial *t=find("6107134","V1.002","J");
    CHECK(t && t->reader==&trial_t && t->bytes==1089504u && t->crc==UINT32_C(0x8001924a));
    CHECK(!cdda_trial_runs_build(&trial_t,&(struct kui_runtime_info){.build="1897440c59f4"}));
    CHECK(!find("6107134","V1.002","U") && !find("6107134","V1.007","J") && !find("T30801M","V1.002","J"));
    /* The full game (Japan) keeps its own reader. */
    const struct cdda_trial *full=find("T30801M","V1.007","J");CHECK(!full || full->reader!=&trial_t);
    printf("selector: the trial disc takes reader T, by product, version and region; the full game does not\n");
}
static enum native_cache_result launch(const uint8_t *boot,size_t bytes,uint32_t published,bool *hit) {
    /* A new word is another reader file: a new module on an empty card. */
    static const uint8_t *last;static uint32_t word;
    if(boot!=last || published!=word) {rule_module(boot,bytes,true,published);last=boot;word=published;}
    memset(&io,0,sizeof(io));io.boot=boot;io.bytes=bytes;memcpy(module,before,sizeof(module));log_used=0u;log_text[0]=0;
    struct native_repeat_record *pending=NULL;bool standalone=false;struct native_cache_source_proof proof={0};
    enum native_cache_result r=native_cache_prepare_repeat(&game,&map,true,map.reader,false,&package,"/Games/Route",
        false,logger,cancelled,&proof,&standalone,&pending);
    *hit=strstr(log_text,"reused proof")!=NULL;
    if(pending) {native_repeat_publish(pending,logger,cancelled);free(pending);}
    return r;
}
static uint8_t *load_program(const char *path,size_t *bytes) {
    FILE *f=fopen(path,"rb");CHECK(f && !fseek(f,0,SEEK_END));const long n=ftell(f);rewind(f);
    uint8_t *boot=malloc((size_t)n);CHECK(boot && fread(boot,1,(size_t)n,f)==(size_t)n);fclose(f);
    *bytes=(size_t)n;return boot;
}
static void digest_text(char text[17]) {
    const uint8_t *wire=NULL,*pin=NULL;struct kui_vmu_native_resolution r;
    CHECK(kui_vmu_native_cache_seed_read(module+RULE_SEED_AT,KUI_VMU_NATIVE_CACHE_SEED_BYTES,&wire,&pin) &&
        kui_vmu_native_resolution_cache_inspect_config(wire,KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES,&r));
    uint8_t hash[32];digest(wire,KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES,hash);
    for(unsigned i=0;i<8u;i++)snprintf(text+2u*i,3u,"%02x",hash[i]);
}
static void programs(uint32_t published,int count,char **paths) {
    static const char follows[]="this reader does not follow it",twin[]="Native reader: two start-up copies";
    test_kui_exit_rule_bits=0x37ffu;test_kui_pd107_allowed=true;test_kui_pd107_ram_end_allowed=true;
    test_kui_data_word_proof=true;test_kui_start_rows=true;test_kui_heap_v201_allowed=true;
    test_kui_layout_unaligned_allowed=true;test_kui_early_sdk_allowed=true;
    for(int i=0;i<count;i++) {
        size_t n;uint8_t *boot=load_program(paths[i],&n);bool hit=false;char record[17]="";
        if(i) {
            /* Another program: never the row's line, with either word. */
            const enum native_cache_result e=launch(boot,n,EVERYDAY,&hit);CHECK(!strstr(log_text,"start-up cop"));
            const enum native_cache_result t=launch(boot,n,published,&hit);CHECK(!strstr(log_text,"start-up cop"));
            printf("other program %d: result %d with the everyday word, %d with this one, no line of the row's\n",i,(int)e,(int)t);
            free(boot);continue;
        }
        /* A reader without either bit is refused and the log says why. */
        const uint32_t less[]={EVERYDAY,published&~DIRECT_BIT,published&~CALL_BIT,published&~(CALL_BIT|DIRECT_BIT)};
        for(unsigned k=0;k<4u;k++) {
            CHECK(launch(boot,n,less[k],&hit)==NATIVE_CACHE_UNSUPPORTED && !hit);
            CHECK(strstr(log_text,follows) && !strstr(log_text,twin));
        }
        /* This one is ready with the study's record; the next launch replays
         * it. */
        CHECK(launch(boot,n,published,&hit)==NATIVE_CACHE_READY && !hit && strstr(log_text,twin) && !strstr(log_text,follows));
        digest_text(record);CHECK(!strcmp(record,"ff52c72de4577640"));
        CHECK(launch(boot,n,published,&hit)==NATIVE_CACHE_READY && hit && !io.builds && strstr(log_text,twin));
        digest_text(record);CHECK(!strcmp(record,"ff52c72de4577640"));
        /* One changed byte is not the row's program. */
        boot[n-1u]^=1u;CHECK(launch(boot,n,published,&hit)==NATIVE_CACHE_UNSUPPORTED && !strstr(log_text,"start-up cop"));
        printf("the trial: refused without bit 22 or bit 24, with the reason; with both ready, record %s, replayed next time\n",record);
        free(boot);
    }
}
int main(int argc,char **argv) {
    if(argc<2)return 2;
    const uint32_t published=(uint32_t)strtoul(argv[1],NULL,16);
    CHECK((published&(CALL_BIT|DIRECT_BIT))==(CALL_BIT|DIRECT_BIT));
    selector();programs(published,argc-2,argv+2);
    printf("twin route: %u checks passed\n",checks);return 0;
}
