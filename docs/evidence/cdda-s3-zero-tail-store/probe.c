/* SPDX-License-Identifier: GPL-3.0-only */
/* Host test only. lookup_fixture.c substitutes the public digest and stops
 * at the first extent check. No executable bytes, game runs or replay. */
#define KUI_GAMES_NATIVE_CACHE_TEST_MAIN native_cache_tests
#include "lookup_fixture.c"

int main(int argc,char **argv) {
    if(argc!=3)return 2;
    FILE *f=fopen(argv[1],"rb");
    if(!f)return 2;
    static uint8_t reader[1u<<20];
    size_t size=fread(reader,1,sizeof(reader),f);fclose(f);
    if(size<64 || size-64!=get32(reader+16))return 2;
    const uint32_t published=kui_native_exit_rules_published(reader+64,size-64);
    const bool fixture=!strcmp(argv[2],"fixture") || !strcmp(argv[2],"vmu");
    const bool vmu=!strcmp(argv[2],"vmu");
    const bool cart=!strcmp(argv[2],"cart");
    test_kui_exit_rule_bits=0x3ffu;
    char sha[65],preload[65];unsigned bytes;
    while(scanf("%u %64s %64s",&bytes,sha,preload)==3) {
        for(unsigned i=0;i<32;i++)
            if(sscanf(sha+2*i,"%2hhx",&lookup_digest[i])!=1)return 2;
        allocator_clear();
        rule_module(NULL,bytes,true,published);
        io.fail_extent=true;
        native_cache_cart_route=cart;
        if(!fixture) {
            package.data=reader+64;
            package.info.payload_bytes=get32(reader+16);
            package.info.memory_bytes=get32(reader+28);
            package.info.crc32=get32(reader+32);
            memcpy(package.info.build,reader+40,13u);
        }
        if(strcmp(preload,"-")) {
            char path[120];
            snprintf(path,sizeof(path),"0:/KUI/GMCACHE/%s.nvr",preload);
            /* Present but truncated, hence always a miss. */
            unsigned slot=node_add(path,false);
            disk[slot].size=4u;
        }
        log_used=0;log_text[0]=0;
        struct native_repeat_record *pending=NULL;
        bool standalone=false;
        enum native_cache_result result=native_cache_prepare_repeat(&game,&map,true,map.reader,false,
            &package,"/Games/Route",vmu,logger,cancelled,NULL,&standalone,&pending);
        if(result!=NATIVE_CACHE_UNSUPPORTED || io.extent_calls!=1u || io.builds || io.opens || io.writes ||
           pending || !io.gmcache_stats || io.gmcache_stats>sizeof(io.gmcache)/sizeof(io.gmcache[0])) {
            fprintf(stderr,"unexpected stop: %d extent %u queries %u\n",result,io.extent_calls,io.gmcache_stats);
            return 3;
        }
        printf("%u %u %u",published,io.gmcache_skipped,io.stats);
        for(unsigned i=0;i<io.gmcache_stats;i++)printf(" %s",io.gmcache[i]);
        putchar('\n');
    }
    return ferror(stdin)?4:0;
}
