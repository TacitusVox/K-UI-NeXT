/* SPDX-License-Identifier: GPL-3.0-only */
/* pd 1.07 round 3, check 4 (docs/cdda-early-sdk-pd107-round-3-spec.md 5), round 2's check 6 harness with this
 * round's K-UI value: the RAM-end withdraw value 1 where the tree has it (games_retail.o's).
 * pd 1.07 round 2, check 6 (docs/cdda-early-sdk-pd107-spec.md 5): K-UI's launch check
 * (src/apps/games_native_cache.inc, as tests/test_games_native_cache.c includes it, with its file and card
 * fixtures) over the owner's programs as the CD music route: the combined reader, Virtual VMU Off, a first
 * launch with an empty card. From docs/evidence/cdda-e1-round/route59.c. The packaged reader's published
 * word (KUIXRL01) and its lease (KDR1DUAL) are read from the module file and go into the harness's
 * combined-reader module. K-UI's values as games_retail.o has them: exit rule bits 0x1ff (0x3ff with the
 * pd 1.07 forms), the data-word proof, the start-up rows, syMalloc 2.01, layout rule D3/D4, pd 1.09 and
 * (with its switch) pd 1.07 allowed. route426.sh compiles this against a copy of the test file whose
 * fixture_build_heap, for an original program, calls the production builder first.
 * Prints per program: the result, the refusal text, K-UI's "Native reader:" log lines; for READY, the
 * record's digest, its driver, heap and exit families and its pool as the stage replays them. Never
 * program bytes.
 * usage: route426 MODULE.kui STARTUP... */
#define KUI_GAMES_NATIVE_CACHE_TEST_MAIN native_cache_tests
#include "test_games_native_cache.c"
#if !NATIVE_REPEAT_EARLY_SDK
#error "K-UI's launch check with pd 1.09"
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
    uint32_t lease=0u;unsigned caps=0u;
    for(size_t at=64u;at+32u<=n;at+=4u)
        if(get32(m+at)==KUI_NATIVE_DUAL_MAGIC0 && get32(m+at+4u)==KUI_NATIVE_DUAL_MAGIC1) {lease=get32(m+at+24u);++caps;}
    if(caps!=1u || lease!=KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES) {fprintf(stderr,"lease %u caps %u\n",lease,caps);return 3;}
#if defined(KUI_NATIVE_PD107) && KUI_NATIVE_PD107
    test_kui_exit_rule_bits=0x3ffu;test_kui_pd107_allowed=true;
#if defined(KUI_NATIVE_PD107_RAM_END_ALLOWED)
    test_kui_pd107_ram_end_allowed=true;
#endif
#else
    test_kui_exit_rule_bits=0x1ffu;
#endif
    test_kui_data_word_proof=true;test_kui_start_rows=true;test_kui_heap_v201_allowed=true;
    test_kui_layout_unaligned_allowed=true;test_kui_early_sdk_allowed=true;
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
        printf("{\"published\":\"0x%08x\",\"lease\":%u,\"result\":\"%s\",\"standalone\":%s",(unsigned)published,
            (unsigned)lease,result_name(r),standalone?"true":"false");
        if(r==NATIVE_CACHE_READY) {
            const uint8_t *wire=NULL,*pin=NULL;struct kui_vmu_native_resolution out;size_t program_bytes=0;
            bool seeded=kui_vmu_native_cache_seed_read(module+RULE_SEED_AT,KUI_VMU_NATIVE_CACHE_SEED_BYTES,&wire,&pin) &&
                kui_vmu_native_program_extent(boot,(size_t)length,load,&program_bytes) &&
                kui_vmu_native_resolution_cache_replay(boot,program_bytes,load,wire,1024u,pin,&out);
            printf(",\"replay\":%s",seeded?"true":"false");
            if(seeded) {
                uint8_t d[32];digest(wire,1024u,d);printf(",\"record\":\"");
                for(unsigned i=0;i<32u;i++)printf("%02x",d[i]);
                printf("\",\"driver_family\":%u,\"heap_family\":%u,\"heap_layout\":%u,\"exit_family\":%u,\"kind\":%u,"
                    "\"pool\":\"%08X\",\"pool_bytes\":%u",(unsigned)out.driver.family,(unsigned)out.heap.family,
                    (unsigned)out.heap.layout,(unsigned)out.exits.family,(unsigned)get32(wire+20u),
                    (unsigned)out.call.entry_begin,(unsigned)out.call.entry_bytes);
            }
            printf(",\"stored\":%s",pending?"true":"false");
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
