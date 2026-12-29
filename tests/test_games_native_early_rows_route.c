/* SPDX-License-Identifier: GPL-3.0-only */
/* The early rows reader's route (docs/cdda-hidden-start-study.md 7.5, commit
 * 6): the trial selector, and K-UI's launch check with the route on and off
 * (the fixture tests/test_games_native_cache.c, built with K-UI's switches by
 * tests/test_games_native_early_rows_route.py).
 * usage: test-games-native-early-rows-route PUBLISHED(hex) [MARIONETTE SEVENTH-CROSS [OTHER...]] */
#define KUI_GAMES_NATIVE_CACHE_TEST_MAIN native_cache_tests
#include "test_games_native_cache.c"
#include "kui/game_metadata.h"
#include "../src/apps/games_cdda_trials.inc"
#if !defined(KUI_NATIVE_EARLY_ROWS) || !KUI_NATIVE_EARLY_ROWS
#error "build with KUI_NATIVE_EARLY_ROWS=1"
#endif
static const struct cdda_trial *find(const char *product,const char *version,const char *region) {
    static struct kui_game_metadata m;memset(&m,0,sizeof(m));
    snprintf(m.product,sizeof(m.product),"%s",product);snprintf(m.version,sizeof(m.version),"%s",version);
    snprintf(m.region,sizeof(m.region),"%s",region);return cdda_trial_find(&m);
}
static void selector(void) {
    const struct cdda_trial *m=find("T2201M","V1.002","J"),*s=find("T41301N","V1.000","U");
    CHECK(m && m->reader==&trial_w && m->bytes==1194948u && m->crc==UINT32_C(0x2a88ba17));
    CHECK(s && s->reader==&trial_w && s->bytes==1709892u && s->crc==UINT32_C(0x84379c0c));
    CHECK(!cdda_trial_runs_build(&trial_w,&(struct kui_runtime_info){.build="1897440c59f4"}));
    CHECK(!find("T2201M","V1.002","U") && !find("T2201M","V1.000","J") && !find("T2202M","V1.002","J") &&
        !find("T41301N","V1.000","J") && !find("T41301N","V1.001","U") && !find("T41301M","V1.000","U"));
    printf("selector: two pressings take the early rows reader, by product, version and region\n");
}
static enum native_cache_result launch(const uint8_t *boot,size_t bytes,bool route,bool *pending_out) {
    memset(&io,0,sizeof(io));io.boot=boot;io.bytes=bytes;memcpy(module,before,sizeof(module));log_used=0u;log_text[0]=0;
    struct native_repeat_record *pending=NULL;bool standalone=false;struct native_cache_source_proof proof={0};
    native_cache_early_rows_route=route;
    enum native_cache_result r=native_cache_prepare_repeat(&game,&map,true,map.reader,false,&package,"/Games/Route",
        false,logger,cancelled,&proof,&standalone,&pending);
    native_cache_early_rows_route=false;*pending_out=pending!=NULL;free(pending);return r;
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
    static const struct {const char *line,*record;} want[]={
        {"Native reader: layout rule D17","09e40bd9bdfdb63a"},
        {"Native reader: layout rule D18","1d99ab5846065f86"}};
    test_kui_exit_rule_bits=0x37ffu;test_kui_pd107_allowed=true;test_kui_pd107_ram_end_allowed=true;
    test_kui_data_word_proof=true;test_kui_start_rows=true;test_kui_heap_v201_allowed=true;
    test_kui_layout_unaligned_allowed=true;test_kui_early_sdk_allowed=true;
    for(int i=0;i<count;i++) {
        size_t n;uint8_t *boot=load_program(paths[i],&n);bool pending=false;char record[17]="";
        allocator_clear();rule_module(boot,n,true,published);
        if(i>=2) {
            /* Another program: the same answer, record and text with the
             * route's flag and without it. */
            static char text[2][sizeof(log_text)];enum native_cache_result r[2];char seed[2][17]={"",""};
            for(unsigned on=0;on<2u;on++) {
                r[on]=launch(boot,n,on!=0u,&pending);memcpy(text[on],log_text,sizeof(log_text));
                if(r[on]==NATIVE_CACHE_READY)digest_text(seed[on]);
            }
            CHECK(r[0]==r[1] && !strcmp(text[0],text[1]) && !strcmp(seed[0],seed[1]));
            CHECK(!strstr(text[0],"layout rule D17") && !strstr(text[0],"layout rule D18"));
            printf("other program %d: result %d, record %s, the same with and without the route\n",i-1,(int)r[0],
                seed[0][0]?seed[0]:"none");free(boot);continue;
        }
        /* Without the route the reader is too old for it; with it the
         * program is ready with its record and its rule's line, and no
         * record is offered to the card, on this launch and the next. */
        CHECK(launch(boot,n,false,&pending)==NATIVE_CACHE_READER_TOO_OLD && !pending && !strstr(log_text,"layout rule"));
        for(unsigned again=0;again<2u;again++) {
            CHECK(launch(boot,n,true,&pending)==NATIVE_CACHE_READY && !pending && strstr(log_text,want[i].line));
            digest_text(record);CHECK(!strcmp(record,want[i].record));
        }
        /* One changed byte: neither rule, so refused as before. */
        boot[n-1u]^=1u;CHECK(launch(boot,n,true,&pending)==NATIVE_CACHE_UNSUPPORTED);
        printf("program %d: too old without the route; with it ready, %s, record %s, never stored\n",i+1,want[i].line+15,record);
        free(boot);
    }
}
int main(int argc,char **argv) {
    if(argc<2)return 2;
    selector();programs((uint32_t)strtoul(argv[1],NULL,16),argc-2,argv+2);
    printf("early rows route: %u checks passed\n",checks);return 0;
}
