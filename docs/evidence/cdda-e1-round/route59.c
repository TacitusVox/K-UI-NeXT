/* Rule E1, production routing (docs/cdda-e1-allocator-spec.md section 5, check 7): K-UI's launch check
 * (src/apps/games_native_cache.inc, as tests/test_games_native_cache.c includes it, with its file and card
 * fixtures) over the owner's programs as the CD music route: the combined reader, Virtual VMU Off, a first
 * launch with an empty card. The packaged reader's published word (KUIXRL01, read from the module file)
 * goes into the harness's combined-reader module; its other records are the harness's (the packaged
 * module's own admission is make test-games-native-cdda-route). K-UI's values as games_retail.o:
 * exit rule bits 0x3F, the data-word proof on, the 2.01 rule allowed.
 * route59.sh compiles this against a copy of the test file whose fixture_build_heap, for an original
 * program, calls the production kui_vmu_native_resolution_cache_build_heap (the test's own chain stops
 * at the exit rules' builder there).
 * Prints the result, the refusal text and K-UI's "Native reader:" log lines; for READY, the record's heap
 * family and layout as the reader's stage replays them. Never program bytes.
 * usage: route59 MODULE.kui STARTUP... */
#define KUI_GAMES_NATIVE_CACHE_TEST_MAIN native_cache_tests
#include "test_games_native_cache.c"
#if !KUI_NATIVE_HEAP_V201 || !NATIVE_REPEAT_HEAP_V201
#error "K-UI's launch check with the 2.01 rule"
#endif
static const char *result_name(enum native_cache_result r) {
    static const char *names[]={"SKIPPED","READY","CANCELLED","POOL_OVERLAP","READER_TOO_OLD","POOL_SMALL",
        "UNSUPPORTED","UNCHECKED","POOL_STAGE"};
    return (unsigned)r<sizeof(names)/sizeof(names[0])?names[r]:"?";
}
static void json_string(const char *s) {
    putchar('"');
    for(;*s;s++) {if(*s=='"'||*s=='\\')putchar('\\');if(*s=='\n')fputs("\\n",stdout);else putchar(*s);}
    putchar('"');
}
int main(int argc,char **argv) {
    if(argc<3) return 2;
    FILE *f=fopen(argv[1],"rb");if(!f)return 2;
    static uint8_t m[1u<<20];size_t n=fread(m,1,sizeof(m),f);fclose(f);
    if(n<64u+KUI_NATIVE_EXIT_RULE_OFFSET+16u) return 2;
    const uint32_t published=kui_native_exit_rules_published(m+64,n-64u);
    test_kui_exit_rule_bits=0x3fu;test_kui_data_word_proof=true;test_kui_heap_v201_allowed=true;
    for(int a=2;a<argc;a++) {
        FILE *p=fopen(argv[a],"rb");if(!p)return 2;
        fseek(p,0,SEEK_END);long length=ftell(p);rewind(p);
        uint8_t *boot=malloc((size_t)length);
        if(!boot || fread(boot,1,(size_t)length,p)!=(size_t)length) return 2;
        fclose(p);
        allocator_clear();rule_module(boot,(size_t)length,true,published);
        memset(&io,0,sizeof(io));io.boot=boot;io.bytes=(size_t)length;io.authored_resolution=false;
        memcpy(module,before,sizeof(module));log_used=0u;log_text[0]=0;
        struct native_repeat_record *pending=NULL;bool standalone=false;struct native_cache_source_proof proof={0};
        enum native_cache_result r=native_cache_prepare_repeat(&game,&map,true,map.reader,false,
            &package,"/Games/Route",false,logger,cancelled,&proof,&standalone,&pending);
        printf("{\"published\":\"0x%08x\",\"result\":\"%s\",\"standalone\":%s",(unsigned)published,result_name(r),
            standalone?"true":"false");
        if(r==NATIVE_CACHE_READY) {
            const uint8_t *wire=NULL,*pin=NULL;struct kui_vmu_native_resolution out;size_t program_bytes=0;
            bool seeded=kui_vmu_native_cache_seed_read(module+RULE_SEED_AT,KUI_VMU_NATIVE_CACHE_SEED_BYTES,&wire,&pin) &&
                kui_vmu_native_program_extent(boot,(size_t)length,load,&program_bytes) &&
                kui_vmu_native_resolution_cache_replay(boot,program_bytes,load,wire,1024u,pin,&out);
            printf(",\"replay\":%s",seeded?"true":"false");
            if(seeded) printf(",\"heap_family\":%u,\"heap_layout\":%u,\"kind\":%u",(unsigned)out.heap.family,
                (unsigned)out.heap.layout,(unsigned)get32(wire+20u));
        } else {
            printf(",\"text\":");json_string(native_cache_refusal(r,false,false,true)?native_cache_refusal(r,false,false,true):"");
        }
        printf(",\"log\":[");
        bool first=true;
        for(char *line=strtok(log_text,"\n");line;line=strtok(NULL,"\n"))
            if(!strncmp(line,"Native reader:",14)) {if(!first)putchar(',');json_string(line);first=false;}
        printf("]}\n");
        if(pending) free(pending);
        free(boot);
    }
    return 0;
}
