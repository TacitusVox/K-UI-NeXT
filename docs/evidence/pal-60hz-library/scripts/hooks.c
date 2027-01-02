/* hooks.c : host only. For each program named on standard input, the places in it that K-UI's own readers change
 * before the game starts (Maple driver, heap start, the ways back to the console), found by K-UI's own search with
 * every rule of the launch check on. Prints "file kind address bytes". Nothing of a game is in this file. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/vmu_native_program.h"
#include "kui/vmu_native_discovery.h"
#include "kui/vmu_native_layout.h"
#include "kui/vmu_native_heap.h"
#include "kui/vmu_native_exit.h"
#include "kui/vmu_native_resolution_cache.h"
#include "kui/vmu_native_patch.h"
#include "kui/hash.h"
static void ex(const char *n,const char *tag,const struct kui_vmu_native_exit *e) {
    for(unsigned i=0;i<e->count && i<KUI_VMU_NATIVE_EXIT_ENTRIES;i++)
        if(e->entries[i]) printf("%s %s%u.f%u %08x %u\n",n,tag,i,e->family,e->entries[i],kui_vmu_native_exit_window(e,i));
    if(e->bios_vector_literal) printf("%s %s.biosword %08x 4\n",n,tag,e->bios_vector_literal);
    if(e->exec_thunk) printf("%s %s.thunk %08x 12\n",n,tag,e->exec_thunk);
    if(e->cleanup) printf("%s %s.cleanup %08x 12\n",n,tag,e->cleanup);
}
static void dr(const char *n,const char *tag,const struct kui_vmu_native_discovery *d) {
    printf("%s %s.submit.f%u %08x %u\n",n,tag,d->family,d->submit,d->resume-d->submit);
    printf("%s %s.completion_slot %08x 4\n",n,tag,d->completion_slot);
    printf("%s %s.initializer %08x 2\n",n,tag,d->initializer);
}
static void hp(const char *n,const char *tag,const struct kui_vmu_native_heap *h) {
    if(h->initializer_slot) printf("%s %s.slot.f%u %08x 4\n",n,tag,h->family,h->initializer_slot);
    printf("%s %s.initializer %08x 12\n",n,tag,h->initializer);
    printf("%s %s.allocate %08x 12\n",n,tag,h->allocate);
    printf("%s %s.release %08x 20\n",n,tag,h->release);
}
int main(void) {
    char line[1024];
    while(fgets(line,sizeof line,stdin)) {
        char *tab=strchr(line,'\t');if(!tab) continue;
        *tab=0;char *path=tab+1;path[strcspn(path,"\r\n")]=0;
        FILE *f=fopen(path,"rb");if(!f) {printf("%s unreadable 0 0\n",line);continue;}
        fseek(f,0,SEEK_END);long n0=ftell(f);rewind(f);
        uint8_t *im=malloc((size_t)n0);if(fread(im,1,(size_t)n0,f)!=(size_t)n0) return 2;
        fclose(f);
        const uint32_t load=UINT32_C(0x8c010000);size_t sel=0;
        bool extent=kui_vmu_native_program_extent(im,(size_t)n0,load,&sel);size_t n=extent?sel:(size_t)n0;
        printf("%s size %08x %u\n",line,(unsigned)(load+n),(unsigned)extent);
        struct kui_vmu_native_discovery d={0};
        if(kui_vmu_native_discover(im,n,load,&d)==KUI_VMU_NATIVE_RESOLVED) dr(line,"driver",&d);
        memset(&d,0,sizeof d);if(kui_vmu_native_discover_pd109(im,n,load,&d,NULL)==KUI_VMU_NATIVE_RESOLVED) dr(line,"driver109",&d);
        memset(&d,0,sizeof d);if(kui_vmu_native_discover_pd107(im,n,load,&d,NULL)==KUI_VMU_NATIVE_RESOLVED) dr(line,"driver107",&d);
        memset(&d,0,sizeof d);if(kui_vmu_native_discover_pd202(im,n,load,&d,NULL)==KUI_VMU_NATIVE_RESOLVED) dr(line,"driver202",&d);
        struct kui_vmu_native_heap h={0};struct kui_vmu_native_heap_call c={0};
        if(kui_vmu_native_heap_discover(im,n,load,&h)==KUI_VMU_NATIVE_HEAP_FOUND) {
            hp(line,"heap",&h);
            if(kui_vmu_native_heap_call_discover(im,n,&h,&c)) printf("%s heap.call %08x 4\n%s heap.return %08x 2\n%s heap.area %08x %u\n",line,c.call,line,c.return_pr,line,c.entry_begin,c.entry_bytes);
        }
        struct kui_vmu_native_exit e={0};
        if(kui_vmu_native_exit_discover(im,n,load,&e)) ex(line,"exit",&e);
        uint8_t wire[1024]={0};struct kui_vmu_native_resolution r;memset(&r,0,sizeof r);
        if(extent && kui_vmu_native_resolution_cache_build(im,n,load,wire,sizeof wire,&r)) {
            printf("%s RECORD 0 0\n%s filesize %08x %u\n",line,line,(unsigned)n0,(unsigned)r.driver.image_bytes);dr(line,"r.driver",&r.driver);hp(line,"r.heap",&r.heap);ex(line,"r.exit",&r.exits);
        }
        free(im);fflush(stdout);
    }
    return 0;
}
