/* SPDX-License-Identifier: GPL-3.0-only */
/* F-2 round 1 (host only), docs/cdda-f2-handover-spec.md 5.6 check 1: the compiled direct start row.
 * It includes the production src/core/native_direct_start.c, so the row it prints is the one K-UI's build
 * compiles. With no argument: the row as JSON. With IP.BIN, the boot file and the game file (the owner's,
 * read in place): the IP fields K-UI parses, the boot sectors' CRC32, both files' sizes and SHA-256, and the
 * three answers of the production functions. Prints sizes, hashes and fields only; no file bytes.
 * usage: row [IP.BIN BOOT-FILE GAME-FILE] */
#include <stdio.h>
#include <stdlib.h>
#include "native_direct_start.c"
#include "kui/hash.h"
static void hex(const uint8_t *p) {for(unsigned i=0;i<32u;i++) printf("%02x",p[i]);}
static uint8_t *load(const char *path,uint32_t *bytes) {
    FILE *f=fopen(path,"rb");if(!f) exit(2);
    fseek(f,0,SEEK_END);long n=ftell(f);fseek(f,0,SEEK_SET);
    uint8_t *data=malloc((size_t)n);if(!data || fread(data,1,(size_t)n,f)!=(size_t)n) exit(2);
    fclose(f);*bytes=(uint32_t)n;return data;
}
static void sha(const uint8_t *data,uint32_t n,uint8_t out[32]) {
    struct kui_sha256 s;kui_sha256_init(&s);kui_sha256_update(&s,data,n);kui_sha256_digest(&s,out);
}
int main(int argc,char **argv) {
    if(argc==1) {
        for(size_t i=0;i<sizeof(rows)/sizeof(rows[0]);i++) {
            const struct kui_native_direct_start *r=&rows[i];
            printf("{\"product\":\"%s\",\"version\":\"%s\",\"region\":\"%s\",\"ip_crc32\":\"%08x\","
                "\"launcher_bytes\":%u,\"launcher_sha256\":\"",r->product,r->version,r->region,r->ip_crc32,
                r->launcher_bytes);
            hex(r->launcher_sha256);
            printf("\",\"target\":\"%s\",\"target_bytes\":%u,\"target_sha256\":\"",r->target,r->target_bytes);
            hex(r->target_sha256);printf("\"}\n");
        }
        return 0;
    }
    if(argc!=4) return 2;
    uint32_t ip_bytes,boot_bytes,game_bytes;
    uint8_t *ip=load(argv[1],&ip_bytes),*boot=load(argv[2],&boot_bytes),*game=load(argv[3],&game_bytes);
    if(ip_bytes!=KUI_RETAIL_IP_BYTES) return 3;
    struct kui_game_metadata m;
    bool parsed=kui_game_metadata_ip(ip,&m);
    /* The boot file was found in the root directory (boot_valid) with this size, as K-UI's metadata read
     * gives it on the disc. */
    m.boot_valid=true;m.boot_bytes=boot_bytes;
    uint32_t ip_crc=kui_retail_crc32(0u,ip,ip_bytes);
    uint8_t boot_sha[32],game_sha[32];sha(boot,boot_bytes,boot_sha);sha(game,game_bytes,game_sha);
    const struct kui_native_direct_start *row=kui_native_direct_start_candidate(&m);
    printf("{\"ip_parsed\":%s,\"native_gd\":%s,\"windows_ce\":%s,\"product\":\"%s\",\"version\":\"%s\","
        "\"region\":\"%s\",\"bootfile\":\"%s\",\"ip_crc32\":\"%08x\",\"boot_bytes\":%u,\"boot_crc32\":\"%08x\","
        "\"boot_sha256\":\"",parsed?"true":"false",m.native_gd?"true":"false",m.windows_ce?"true":"false",
        m.product,m.version,m.region,m.bootfile,ip_crc,boot_bytes,kui_retail_crc32(0u,boot,boot_bytes));
    hex(boot_sha);
    printf("\",\"game_bytes\":%u,\"game_crc32\":\"%08x\",\"game_sha256\":\"",game_bytes,
        kui_retail_crc32(0u,game,game_bytes));
    hex(game_sha);
    printf("\",\"candidate\":%s,\"launcher\":%s,\"target\":%s}\n",row?"true":"false",
        row && kui_native_direct_start_launcher(row,ip_crc,boot_sha)?"true":"false",
        row && kui_native_direct_start_target(row,game_bytes,game_sha)?"true":"false");
    free(ip);free(boot);free(game);
    return 0;
}
