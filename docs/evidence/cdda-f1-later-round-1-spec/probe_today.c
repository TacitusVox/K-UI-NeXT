/* SPDX-License-Identifier: GPL-3.0-only */
/* F-1 later kinds, round 1 spec 3.1, host only: the steps of K-UI's record builder that decide the 14 programs
 * today, each on its own, from the production sources: the executable extent; the heap scan (the plain one, then
 * syMalloc 2.01's when the plain one finds none); the start-up call proof for the heap found; the controller
 * driver's SCI family. Prints answers and addresses only, never program bytes.
 * usage: probe_today 1ST_READ.BIN... */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/vmu_native_program.h"
#include "kui/vmu_native_heap.h"
#include "kui/native_sdk_sci_family.h"
static uint8_t *readall(const char *path,size_t *n) {
    FILE *f=fopen(path,"rb");if(!f) return NULL;
    fseek(f,0,SEEK_END);long z=ftell(f);fseek(f,0,SEEK_SET);
    uint8_t *b=malloc(z?(size_t)z:1u);
    if(!b || fread(b,1,(size_t)z,f)!=(size_t)z) {fclose(f);return NULL;}
    fclose(f);*n=(size_t)z;return b;
}
int main(int argc,char **argv) {
    for(int a=1;a<argc;a++) {
        size_t n=0,ext=0;uint8_t *p=readall(argv[a],&n);
        if(!p) {printf("%s: unreadable\n",argv[a]);continue;}
        const uint32_t load=0x8c010000u;
        bool ok=kui_vmu_native_program_extent(p,n,load,&ext);
        struct kui_vmu_native_heap h;memset(&h,0,sizeof h);
        int hr=kui_vmu_native_heap_discover(p,ok?ext:n,load,&h),v201=0;
        if(hr==0) {memset(&h,0,sizeof h);v201=kui_vmu_native_heap_discover_v201(p,ok?ext:n,load,&h);}
        struct kui_vmu_native_heap_call c;memset(&c,0,sizeof c);
        bool cr=(hr==KUI_VMU_NATIVE_HEAP_FOUND || v201==1) && kui_vmu_native_heap_call_discover(p,ok?ext:n,&h,&c);
        struct kui_native_sdk_sci_family fam;memset(&fam,0,sizeof fam);
        int fr=kui_native_sdk_sci_family_find(p,ok?ext:n,load,&fam);
        printf("%s\n  extent %s %zu of %zu; heap scan %d", argv[a],ok?"proved":"not proved",ext,n,hr);
        if(hr==0) printf(", syMalloc 2.01 scan %d",v201);
        if(hr==KUI_VMU_NATIVE_HEAP_FOUND || v201==1)
            printf(": family %u layout %u, initializer %08x (slot %08x), allocate %08x, release %08x",
                   h.family,h.layout,h.initializer,h.initializer_slot,h.allocate,h.release);
        printf("\n  call proof %s",cr?"proved":"none");
        if(cr) printf(": load %08x call %08x pool %08x+%08x",c.load,c.call,c.entry_begin,c.entry_bytes);
        printf("; SCI family %d\n",fr);
        free(p);
    }
    return 0;
}
