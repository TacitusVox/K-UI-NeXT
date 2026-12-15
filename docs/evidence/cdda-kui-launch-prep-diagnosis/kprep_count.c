/* SPDX-License-Identifier: GPL-3.0-only */
/* K-UI launch-preparation diagnosis (docs/evidence/cdda-kui-launch-prep-diagnosis): ONE first launch per program
 * (an empty card) of K-UI's launch check, native_cache_prepare_repeat, through the S3 spec's fixture
 * (make_fixture.py), as the CD music route (the combined reader's published word and lease, Virtual VMU Off), or with
 * VMU=1 as the Virtual VMU On form (allow_persistent_cache true, the rule switches off) used by the older console
 * launch-timing files. Run under callgrind; this program prints only the result, the SHA-256 bytes, the GMCACHE names
 * asked and the builds. Never program bytes.
 * usage: [VMU=1] kprep_count MODULE.kui ID PATH */
#define KUI_GAMES_NATIVE_CACHE_TEST_MAIN native_cache_tests
#include "test_games_native_cache.c"
static const char *result_name(enum native_cache_result r) {
    static const char *names[]={"SKIPPED","READY","CANCELLED","POOL_OVERLAP","READER_TOO_OLD","POOL_SMALL",
        "UNSUPPORTED","UNCHECKED","POOL_STAGE"};
    return (unsigned)r<sizeof(names)/sizeof(names[0])?names[r]:"?";
}
int main(int argc,char **argv) {
    if(argc<4) return 2;
    FILE *f=fopen(argv[1],"rb");if(!f)return 2;
    static uint8_t m[1u<<20];size_t n=fread(m,1,sizeof(m),f);fclose(f);
    const uint32_t published=kui_native_exit_rules_published(m+64,n-64u);
    const bool vmu=getenv("VMU") && !strcmp(getenv("VMU"),"1");
    if(!vmu) {
        test_kui_exit_rule_bits=0x3ffu;test_kui_pd107_allowed=true;test_kui_pd107_ram_end_allowed=true;
        test_kui_data_word_proof=true;test_kui_start_rows=true;test_kui_heap_v201_allowed=true;
        test_kui_layout_unaligned_allowed=true;test_kui_early_sdk_allowed=true;
    }
    FILE *p=fopen(argv[3],"rb");if(!p)return 2;
    fseek(p,0,SEEK_END);long length=ftell(p);rewind(p);
    uint8_t *boot=malloc((size_t)length);
    if(!boot || fread(boot,1,(size_t)length,p)!=(size_t)length) return 2;
    fclose(p);
    allocator_clear();rule_module(boot,(size_t)length,true,published);
    memset(&io,0,sizeof(io));io.boot=boot;io.bytes=(size_t)length;io.authored_resolution=false;
    log_used=0u;log_text[0]=0;
    struct native_repeat_record *pending=NULL;bool standalone=false;struct native_cache_source_proof proof={0};
    enum native_cache_result r=native_cache_prepare_repeat(&game,&map,true,map.reader,false,
        &package,"/Games/Route",vmu,logger,cancelled,&proof,&standalone,&pending);
    printf("{\"id\":\"%s\",\"bytes\":%ld,\"vmu\":%d,\"result\":\"%s\",\"builds\":%u,\"sha_bytes\":%zu,\"asked\":%u,\"stored\":%s,\"lines\":[",
        argv[2],length,vmu?1:0,result_name(r),io.builds,io.source_sha_bytes,io.gmcache_stats,pending?"true":"false");
    bool first=true;
    for(char *line=strtok(log_text,"\n");line;line=strtok(NULL,"\n"))
        if(!strncmp(line,"Native reader",13)) {printf("%s\"%s\"",first?"":",",line);first=false;}
    printf("]}\n");
    free(pending);free(boot);
    return 0;
}
