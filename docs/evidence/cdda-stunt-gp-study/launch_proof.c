/* SPDX-License-Identifier: GPL-3.0-only */
/* Stunt GP (E) study: K-UI's own launch check (native_cache_prepare_repeat, through the fixture tests/test_games_native_cache.c
 * as tools/native_large_rows.c uses it) with the real reader file. launch_proof.sh builds it twice: with K-UI's source as it is,
 * and with the proposed change on a private copy (PROPOSED=1). Each program is asked with the reader as it is and with a copy
 * of the reader that also publishes extension bit 2 (16 bytes at payload +0x0F0, zero today), as the new reader would.
 * Prints answers, log lines and hashes only.
 * usage: launch_proof MODULE.kui PROGRAM... */
#define KUI_GAMES_NATIVE_CACHE_TEST_MAIN native_cache_tests
#include "test_games_native_cache.c"
#include "kui/native_extension_capability.h"
static uint8_t payload[1u<<20],kept[1u<<20];static size_t payload_bytes;
static const char *result_name(enum native_cache_result r) {
    static const char *names[]={"SKIPPED","READY","CANCELLED","POOL_OVERLAP","READER_TOO_OLD","POOL_SMALL",
        "UNSUPPORTED","UNCHECKED","POOL_STAGE"};
    return (unsigned)r<sizeof(names)/sizeof(names[0])?names[r]:"?";
}
static void ask(const char *name,const uint8_t *boot,size_t bytes,bool bit) {
    rule_module(boot,bytes,true,kui_native_exit_rules_published(kept,payload_bytes));
    io.authored_resolution=false;
    memcpy(payload,kept,payload_bytes);
    if(bit) {
        const uint8_t word[16]={'K','U','I','X','R','L','0','2',KUI_NATIVE_EXTENSION_VERSION,0,0,0,KUI_NATIVE_LARGE_ROWS_BIT,0,0,0};
        for(unsigned i=0;i<16u;i++)CHECK(!payload[KUI_NATIVE_EXTENSION_OFFSET+i]);
        memcpy(payload+KUI_NATIVE_EXTENSION_OFFSET,word,16u);
    }
    package=(struct kui_runtime_image){.data=payload,.info={.payload_bytes=(uint32_t)payload_bytes}};
    package.info.crc32=kui_crc32(0,payload,payload_bytes);memcpy(package.info.build,"000000000000",13u);
    log_used=0u;log_text[0]=0;
    struct native_repeat_record *pending=NULL;bool standalone=false;struct native_cache_source_proof proof={0};
    const enum native_cache_result r=native_cache_prepare_repeat(&game,&map,true,map.reader,false,
        &package,"/Games/Rows",false,logger,cancelled,&proof,&standalone,&pending);
    const size_t slot=kui_vmu_native_cache_seed_find(payload,payload_bytes);const uint8_t *wire=NULL,*pin=NULL;
    printf("%-10s %-20s %-14s whole program hashed %s, record stored on the card %s",name,
        bit?"reader with the bit":"reader as it is",result_name(r),proof.complete?"yes":"no",pending?"yes":"no");
    if(r==NATIVE_CACHE_READY && slot!=SIZE_MAX && kui_vmu_native_cache_seed_read(payload+slot,KUI_VMU_NATIVE_CACHE_SEED_BYTES,&wire,&pin)) {
        struct kui_vmu_native_resolution out;size_t program=0u;
        const bool extent=kui_vmu_native_program_extent(boot,bytes,KUI_RETAIL_EXEC_ADDRESS,&program);
        printf(", record %02x%02x%02x%02x..., stage replays it: %s",pin[0],pin[1],pin[2],pin[3],
            extent && kui_vmu_native_resolution_cache_replay(boot,program,KUI_RETAIL_EXEC_ADDRESS,wire,1024u,pin,&out)?"yes":"NO");
    }
    printf("\n");
    for(char *line=strtok(log_text,"\n");line;line=strtok(NULL,"\n"))
        if(strstr(line,"Native reader:") || strstr(line,"reviewed record") || strstr(line,"complete executable proof"))
            printf("             log: %s\n",line);
    free(pending);
}
int main(int argc,char **argv) {
    if(argc<3)return 2;
    static uint8_t m[1u<<20];FILE *f=fopen(argv[1],"rb");if(!f)return 2;
    const size_t n=fread(m,1,sizeof(m),f);fclose(f);if(n<=64u)return 2;
    payload_bytes=n-64u;memcpy(kept,m+64,payload_bytes);
    if(kui_crc32(0,kept,payload_bytes)!=get32(m+32))return 2;
    test_kui_exit_rule_bits=RULE_BITS;test_kui_pd107_allowed=true;test_kui_pd107_ram_end_allowed=true;
    test_kui_data_word_proof=true;test_kui_start_rows=true;test_kui_heap_v201_allowed=true;
    test_kui_layout_unaligned_allowed=true;test_kui_early_sdk_allowed=true;
    printf("reader %.12s\n",(const char *)m+40);
    for(int a=2;a<argc;a++) {
        f=fopen(argv[a],"rb");if(!f)return 2;
        fseek(f,0,SEEK_END);const size_t bytes=(size_t)ftell(f);rewind(f);
        uint8_t *boot=(malloc)(bytes);if(!boot || fread(boot,1,bytes,f)!=bytes)return 2;fclose(f);
        char name[16];const char *p=argv[a],*s=strstr(p,"/games/");snprintf(name,sizeof name,"%.10s",s?s+7:p);
        char *dash=strchr(name,'-');if(dash)*dash=0;
        ask(name,boot,bytes,false);ask(name,boot,bytes,true);
        if(a==2) {
            /* the same size, one byte changed near the end: not the reviewed program */
            boot[bytes-3u]^=1u;ask("changed",boot,bytes,true);
        }
        free(boot);
    }
    return 0;
}
