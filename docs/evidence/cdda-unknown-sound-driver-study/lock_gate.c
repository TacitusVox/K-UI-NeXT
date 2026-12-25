/* SPDX-License-Identifier: GPL-3.0-only */
/* The reader's gate on the controller library's lock, asked about Guilty Gear X. The gate's own source runs here, on the
 * program at its own addresses and with the trial launch record. Its installer refuses the game when this answer is no.
 * ggx_record.sh builds it twice: as this reader is meant to be, and with Cleopatra Fortune's switch (KUI_NATIVE_PD202).
 * usage: lock_gate PROGRAM ; prints addresses and answers only. */
#define _GNU_SOURCE
#include "kui/sha256_prefix.h"
#include "kui/vmu_native_passive.h"
#include "kui/vmu_native_resolution_cache.h"
#include "kui/vmu_native_stage_window.h"
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#define KUI_RETAIL_EXEC_ADDRESS UINT32_C(0x8c010000)
#define NATIVE_LOW_HEAP_HOOK UINT32_C(0x8c004200)
static uint32_t exec_bytes;
static struct kui_vmu_native_discovery native_driver;
static struct kui_vmu_native_layout passive_layout;
static struct kui_vmu_native_heap native_heap;
static struct kui_vmu_native_heap_call native_call;
static struct kui_vmu_native_exit native_exits;
static uint32_t native_word(uint32_t at) {return *(const uint32_t *)(uintptr_t)at;}
/* used by the installer alone, which is not called here */
static bool passive_entry(uint32_t at,uint32_t dest,uint32_t bytes) {(void)at;(void)dest;(void)bytes;return false;}
static void kui_native_passive_publish(uint32_t begin,uint32_t end) {(void)begin;(void)end;}
#include "loader/vmu_native_sdk_coherence_stage.inc"
static uint8_t image[4u<<20];
int main(int argc,char **argv) {
    FILE *f=argc>1?fopen(argv[1],"rb"):NULL;if(!f) return 2;
    size_t n=fread(image,1u,sizeof(image),f);fclose(f);
    const uint32_t bits=UINT32_C(0x37ff)|KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF|KUI_VMU_NATIVE_RESOLUTION_LAYOUT_UNALIGNED|
        KUI_VMU_NATIVE_RESOLUTION_START_ROWS|KUI_VMU_NATIVE_RESOLUTION_B1_ARENA;
    struct kui_vmu_native_resolution r;uint8_t wire[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES],digest[32];
    bool proof=false;uint32_t rule=0u;struct kui_sha256_prefix whole={0};
    kui_sha256_prefix_hash(&whole,image,n,digest);
    if(!kui_vmu_native_resolution_cache_build_heap(image,n,KUI_RETAIL_EXEC_ADDRESS,wire,sizeof(wire),&r,&whole,bits,&proof,
        &rule,true)) return 1;
    void *want=(void *)(uintptr_t)UINT32_C(0x8c000000);
    if(mmap(want,0x1000000u,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0)!=want) return 2;
    memcpy((void *)(uintptr_t)KUI_RETAIL_EXEC_ADDRESS,image,n);
    exec_bytes=(uint32_t)n;native_driver=r.driver;passive_layout=r.layout;native_heap=r.heap;native_call=r.call;native_exits=r.exits;
    uint32_t slot=0u;bool window=native_sdk_coherence_window_valid(),found=native_sdk_coherence_slot(&slot);
    bool admitted=native_sdk_coherence_after_image_proof();
#if KUI_NATIVE_PD202
    const char *with="with";
#else
    const char *with="without";
#endif
    printf("the reader's gate on the library's lock, %s Cleopatra Fortune's switch: window %s, call place %s",with,
        window?"yes":"no",found?"yes":"no");
    if(found) printf(" (%08X)",(unsigned)slot);
    printf(", admitted %s\n",admitted?"yes":"no");
    (void)native_sdk_coherence_install;return admitted?0:1;
}
