/* SPDX-License-Identifier: GPL-3.0-only */
/* CD music group E round 1 (docs/cdda-group-e-round-1-spec.md 0 and 5): S2's prefix SHA path for a zero-tail
 * row's file, read in place. K-UI's launch check's own calls: kui_sha256_prefix_hash over the whole file (the
 * marks), then kui_vmu_native_heap_start_row_extent with those marks (the row and its prefix), then
 * kui_sha256_prefix_digest for that prefix with its rehashed count. Prints the path (the mark it resumes from,
 * the bytes rehashed) and whether the resumed digest equals one plain SHA-256 of the prefix and the row's own
 * digest. No program bytes are printed. Built by prefix_probe.sh in a tree with the round's rows.
 * usage: prefix_probe ID FILE */
#include "kui/hash.h"
#include "kui/sha256_prefix.h"
#include "kui/vmu_native_heap.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void hex(const uint8_t d[32],char out[65]) {for(unsigned i=0;i<32u;i++)snprintf(out+2u*i,3u,"%02x",d[i]);}
int main(int argc,char **argv) {
    if(argc!=3) return 2;
    FILE *f=fopen(argv[2],"rb");if(!f) return 2;
    if(fseek(f,0,SEEK_END)) return 2;
    const long size=ftell(f);if(size<=0 || fseek(f,0,SEEK_SET)) return 2;
    uint8_t *p=malloc((size_t)size);if(!p || fread(p,1u,(size_t)size,f)!=(size_t)size) return 2;
    fclose(f);
    const size_t n=(size_t)size;
    struct kui_sha256_prefix marks={0};uint8_t whole[32];
    kui_sha256_prefix_hash(&marks,p,n,whole);
    size_t cut=0u;
    const bool row=kui_vmu_native_heap_start_row_extent(p,n,UINT32_C(0x8c010000),&marks,&cut);
    uint8_t resumed[32]={0},plain[32]={0};size_t rehashed=0u;
    const bool given=row && kui_sha256_prefix_digest(&marks,p,cut,resumed,&rehashed);
    struct kui_sha256 s;kui_sha256_init(&s);kui_sha256_update(&s,p,cut);kui_sha256_digest(&s,plain);
    const bool listed=row && kui_vmu_native_heap_start_row_image(resumed,(uint32_t)cut);
    char a[65],b[65];hex(resumed,a);hex(plain,b);
    printf("{\"id\":\"%s\",\"whole\":%zu,\"marks\":%zu,\"row\":%s,\"prefix\":%zu,\"mark\":%zu,\"mark_bytes\":%zu,"
        "\"rehashed\":%zu,\"digest\":\"%s\",\"equals_plain\":%s,\"listed\":%s}\n",
        argv[1],n,marks.count,row?"true":"false",cut,cut/KUI_SHA256_PREFIX_STRIDE,
        cut/KUI_SHA256_PREFIX_STRIDE*KUI_SHA256_PREFIX_STRIDE,rehashed,a,
        given && !strcmp(a,b)?"true":"false",listed?"true":"false");
    kui_sha256_prefix_free(&marks);free(p);
    return given && listed?0:1;
}
