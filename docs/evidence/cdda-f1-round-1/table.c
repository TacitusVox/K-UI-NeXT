/* SPDX-License-Identifier: GPL-3.0-only */
/* F-1 round 1 (host only), docs/cdda-f1-pool-table.md 7.6 check 2: the compiled start-up pool table.
 * Built with K-UI's defines, it includes the production src/core/vmu_native_heap.c, so the table it prints
 * is the one K-UI's build compiles. With no argument: one JSON line per row. With program paths: for each
 * program, its size, SHA-256, K-UI's extent, the heap the production discovery finds, the ordinary proof's
 * answer (call_discover: 1 proved, 0 none, -1 two answers) and the row check's record.
 * Prints sizes, hashes and addresses only; no program bytes. usage: table [PROGRAM...] */
#include <stdio.h>
#include <stdlib.h>
#include "vmu_native_heap.c"
#include "kui/hash.h"
#include "kui/vmu_native_program.h"
static void hex(const uint8_t *p,unsigned n) {for(unsigned i=0;i<n;i++) printf("%02x",p[i]);}
int main(int argc,char **argv) {
    if(argc==1) {
        for(size_t i=0;i<sizeof(start_rows)/sizeof(start_rows[0]);i++) {
            const struct start_row *r=&start_rows[i];
            printf("{\"bytes\":%u,\"sha256\":\"",r->bytes);hex(r->sha256,32);
            printf("\",\"load\":\"%08x\",\"call\":\"%08x\",\"begin\":\"%08x\",\"pool_bytes\":\"%08x\"}\n",
                r->load,r->call,r->begin,r->pool_bytes);
        }
        return 0;
    }
    for(int a=1;a<argc;a++) {
        FILE *f=fopen(argv[a],"rb");if(!f) return 2;
        fseek(f,0,SEEK_END);long length=ftell(f);fseek(f,0,SEEK_SET);
        uint8_t *image=malloc((size_t)length);if(!image || fread(image,1,(size_t)length,f)!=(size_t)length) return 2;
        fclose(f);
        const uint32_t load=UINT32_C(0x8c010000);size_t extent=0u;
        bool ext=kui_vmu_native_program_extent(image,(size_t)length,load,&extent);
        size_t n=ext?extent:(size_t)length;
        struct kui_sha256 s;uint8_t sha[32];kui_sha256_init(&s);kui_sha256_update(&s,image,n);kui_sha256_digest(&s,sha);
        struct kui_vmu_native_heap h;memset(&h,0,sizeof h);
        int hr=(int)kui_vmu_native_heap_discover(image,n,load,&h),hv=0;
        if(hr==KUI_VMU_NATIVE_HEAP_NONE) {
            struct kui_vmu_native_heap v;hv=(int)kui_vmu_native_heap_discover_v201(image,n,load,&v);
            if(hv==KUI_VMU_NATIVE_HEAP_FOUND) h=v;
        }
        bool found=hr==KUI_VMU_NATIVE_HEAP_FOUND || hv==KUI_VMU_NATIVE_HEAP_FOUND;
        struct kui_vmu_native_heap_call c;memset(&c,0,sizeof c);
        int ordinary=found && h.initializer_slot?call_discover(image,n,&h,&c REVIEWED_SKIP(0u)):-2;
        struct kui_vmu_native_heap_call row;memset(&row,0,sizeof row);
        bool listed=n<=UINT32_MAX && kui_vmu_native_heap_start_row_image(sha,(uint32_t)n);
        bool given=found && kui_vmu_native_heap_start_row(image,n,sha,&h,&row);
        printf("{\"bytes\":%ld,\"extent_ok\":%s,\"extent\":%zu,\"sha256\":\"",length,ext?"true":"false",n);hex(sha,32);
        printf("\",\"heap\":%s,\"heap_family\":%u,\"slot\":\"%08x\",\"ordinary_proof\":%d,\"listed\":%s,\"row\":%s",
            found?"true":"false",found?h.family:0u,found?h.initializer_slot:0u,ordinary,listed?"true":"false",
            given?"true":"false");
        if(given) printf(",\"record_call\":[\"%08x\",\"%08x\",\"%08x\",\"%08x\",\"%08x\"]",row.load,row.call,
            row.return_pr,row.entry_begin,row.entry_bytes);
        printf("}\n");free(image);
    }
    return 0;
}
