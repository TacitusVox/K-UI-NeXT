/* SPDX-License-Identifier: GPL-3.0-only */
/* Group E exit study: the record the launch check builds for one program (K-UI switches, every exit rule bit, the
 * data-word proof, the rows), and the reader-requirement predicates K-UI applies to it. Flags and addresses only.
 * usage: gx_record STARTUP */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/vmu_native_resolution_cache.h"
#include "kui/vmu_native_heap.h"
#include "kui/sha256_prefix.h"
#include "kui/native_exit_rule_capability.h"
int kx_line,kx_census_at,kx_proto,kx_isl;unsigned kx_census_val,kx_int_site,kx_int_target,kx_int_kind;
int main(int argc,char **argv){
    FILE *f=fopen(argv[1],"rb");fseek(f,0,SEEK_END);long len=ftell(f);fseek(f,0,SEEK_SET);
    uint8_t *img=malloc(len);fread(img,1,len,f);fclose(f);
    size_t n=(size_t)len; const uint32_t load=0x8c010000u;
    struct kui_sha256_prefix marks={0};uint8_t whole[32];kui_sha256_prefix_hash(&marks,img,n,whole);
    static uint8_t wire[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES];
    struct kui_vmu_native_resolution *r=calloc(1,sizeof *r);bool proof=false;uint32_t lr=0;
    bool ok=kui_vmu_native_resolution_cache_build_heap(img,n,load,wire,sizeof wire,r,&marks,
        0x7ffu|KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF|KUI_VMU_NATIVE_RESOLUTION_START_ROWS|
        KUI_VMU_NATIVE_RESOLUTION_LAYOUT_UNALIGNED|KUI_VMU_NATIVE_RESOLUTION_EARLY_SDK|KUI_VMU_NATIVE_RESOLUTION_PD107,&proof,&lr,true);
    printf("{\"record\":%s",ok?"true":"false");
    if(ok) printf(",\"exit_family\":%u,\"driver_family\":%u,\"heap_family\":%u,\"call\":\"%08x\",\"load\":\"%08x\",\"init_call\":\"%08x\",\"extended\":%s,\"viva\":%s,\"tail\":%s,\"proof\":%s,\"layout_rule\":%u",
        r->exits.family,r->driver.family,r->heap.family,r->call.call,r->call.load,r->layout.initializer_call,
        kui_vmu_native_extended_sdk_proof(r)?"true":"false",kui_native_viva_start(r)?"true":"false",
        kui_vmu_native_heap_call_is_tail(&r->heap,&r->call)?"true":"false",proof?"true":"false",lr);
    printf("}\n");return 0;
}
