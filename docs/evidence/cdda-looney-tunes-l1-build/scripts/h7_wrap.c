/* SPDX-License-Identifier: GPL-3.0-only */
/* Looney Tunes L1 build, checks H6 and H7: wraps K-UI's production record builder
 * (kui_vmu_native_resolution_cache_build_heap) inside the real route tool, and for the
 * 2,217,196-byte program writes the record's fields, the encoded record's named size
 * (wire bytes 24-27) and every window the spec names against the edit (8C078954-8C078957)
 * to the file H7_OUT. Addresses and values only. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/vmu_native_resolution_cache.h"
bool __real_kui_vmu_native_resolution_cache_build_heap(const void *,size_t,uint32_t,void *,size_t,
    struct kui_vmu_native_resolution *,const struct kui_sha256_prefix *,uint32_t,bool *,uint32_t *,bool);
static FILE *o;static unsigned meets;
static void win(const char *name,uint32_t a,uint32_t len) {
    const uint32_t lo=0x8c078954u,hi=0x8c078958u;
    if(!a){fprintf(o,"  %-34s 00000000 (none)\n",name);return;}
    uint32_t p=a&0x1fffffffu|0x80000000u;
    bool m=p<hi && p+len>lo;meets+=m;
    long d=p>=hi?(long)(p-hi):(long)lo-(long)(p+len);
    fprintf(o,"  %-34s %08x +%-5u %s\n",name,a,len,m?"MEETS THE EDIT":"");
    if(!m)fprintf(o,"  %-34s %ld bytes %s the edit\n","",d<0?-d:d,p>=hi?"past":"before");
}
bool __wrap_kui_vmu_native_resolution_cache_build_heap(const void *image,size_t n,uint32_t load,void *wire,
    size_t wire_bytes,struct kui_vmu_native_resolution *r,const struct kui_sha256_prefix *source,uint32_t rules,
    bool *proof,uint32_t *layout_rule,bool heap_v201) {
    bool ok=__real_kui_vmu_native_resolution_cache_build_heap(image,n,load,wire,wire_bytes,r,source,rules,proof,
        layout_rule,heap_v201);
    if(n!=2217196u || !getenv("H7_OUT"))return ok;
    o=fopen(getenv("H7_OUT"),"a");if(!o)return ok;meets=0;
    const uint8_t *w=wire;
    fprintf(o,"record built %s; rules %08x layout rule %u heap_v201 %d\n",ok?"yes":"NO",rules,layout_rule?*layout_rule:0u,heap_v201);
    fprintf(o,"wire bytes 24-27 (the record's named size): %u\n",(unsigned)(w[24]|w[25]<<8|w[26]<<16|(uint32_t)w[27]<<24));
    fprintf(o,"driver: family %u image_bytes %u load %08x submit %08x resume %08x initializer %08x\n",
        r->driver.family,r->driver.image_bytes,r->driver.load_address,r->driver.submit,r->driver.resume,r->driver.initializer);
    fprintf(o,"heap: family %u layout %u image_bytes %u load %08x initializer %08x slot %08x target %08x allocate %08x release %08x\n",
        r->heap.family,r->heap.layout,r->heap.image_bytes,r->heap.load,r->heap.initializer,r->heap.initializer_slot,
        r->heap.initializer_target,r->heap.allocate,r->heap.release);
    fprintf(o,"call: load %08x call %08x return_pr %08x entry_begin %08x entry_bytes %08x\n",
        r->call.load,r->call.call,r->call.return_pr,r->call.entry_begin,r->call.entry_bytes);
    fprintf(o,"layout: initializer %08x wrapper %08x call %08x tx_base %08x rx_base %08x input_array %08x index_array %08x\n",
        r->layout.initializer,r->layout.initializer_wrapper,r->layout.initializer_call,r->layout.tx_base,r->layout.rx_base,
        r->layout.input_array,r->layout.index_array);
    fprintf(o,"exits: family %u count %u image_bytes %u bios_vector_literal %08x cleanup %08x\n",
        r->exits.family,r->exits.count,r->exits.image_bytes,r->exits.bios_vector_literal,r->exits.cleanup);
    fprintf(o,"windows against the edit 8C078954-8C078957 (file 0x68954-0x68957):\n");
    win("driver.submit",r->driver.submit,12u);
    win("heap.initializer (hashed module)",r->heap.initializer,0x270u);
    win("heap.release",r->heap.release,20u);
    if(r->call.load && r->call.return_pr>=r->call.load) win("call.load .. call.return_pr",r->call.load,r->call.return_pr-r->call.load+2u);
    else {win("call.load",r->call.load,2u);win("call.call",r->call.call,6u);win("call.return_pr",r->call.return_pr,2u);}
    win("layout.initializer_call",r->layout.initializer_call,4u);
    win("layout.input_array (slot)",r->layout.input_array,4u);
    win("layout.index_array (slot)",r->layout.index_array,4u);
    for(unsigned i=0;i<r->exits.count && i<KUI_VMU_NATIVE_EXIT_ENTRIES;i++){char t[32];snprintf(t,sizeof t,"exit entry %u",i);win(t,r->exits.entries[i],12u);}
    win("exits.cleanup",r->exits.cleanup,12u);
    win("exits.bios_vector_literal",r->exits.bios_vector_literal,4u);
    fprintf(o,"windows meeting the edit: %u\n\n",meets);
    fclose(o);
    return ok;
}
