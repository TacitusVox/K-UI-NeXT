/* SPDX-License-Identifier: GPL-3.0-only */
/* CD music study of cause 2 (4 Wheel Thunder): the everyday CD music reader's own live check of the controller set-up
 * (kui_vmu_native_layout_bind_checked), with the reader's switches, on the memory that the game's start-up leaves in the
 * model at the return of its controller call. The image is the short start: the program's first PREFIX bytes.
 * With RX and TX, the game's two cells hold those values instead: what the check says if the buffers ever stood elsewhere.
 * usage: bind 4WT.BIN PREFIX(decimal) RECORD RAM_DUMP(16 MiB) [RX(hex) TX(hex)]   Prints addresses and answers only. */
#include "vmu_native_resolution_cache.c"
#include <stdio.h>
#include <stdlib.h>
static uint8_t memory[1u<<24],image[16u<<20];
static bool look(void *context,uint32_t address,unsigned width,uint32_t *value) {
    (void)context;const uint32_t at=address&UINT32_C(0x1fffffff);uint32_t v=0u;
    if(at<0x0c000000u || at>0x0d000000u-width) return false;
    for(unsigned i=0;i<width;i++) v|=(uint32_t)memory[at-0x0c000000u+i]<<(8u*i);
    *value=v;return true;
}
int main(int argc,char **argv) {
    uint8_t wire[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES],pin[32];struct kui_vmu_native_resolution r;
    if(argc!=5 && argc!=7) return 2;
    const size_t n=(size_t)strtoul(argv[2],NULL,10);
    FILE *f=fopen(argv[1],"rb");if(!f || fread(image,1u,n,f)!=n) return 3;fclose(f);
    f=fopen(argv[3],"rb");if(!f || fread(wire,1u,sizeof(wire),f)!=sizeof(wire)) return 3;fclose(f);
    f=fopen(argv[4],"rb");if(!f || fread(memory,1u,sizeof(memory),f)!=sizeof(memory)) return 3;fclose(f);
    memcpy(pin,wire+CACHE_DIGEST_OFFSET,32u);
    if(!kui_vmu_native_resolution_cache_replay(image,n,UINT32_C(0x8c010000),wire,sizeof(wire),pin,&r)) {printf("record refused\n");return 1;}
    const uint32_t cell[]={r.layout.input_array,r.layout.index_array};
    if(argc==7) for(unsigned i=0;i<2u;i++) for(unsigned b=0;b<4u;b++)
        memory[(cell[i]&UINT32_C(0x1fffffff))-UINT32_C(0x0c000000)+b]=(uint8_t)(strtoul(argv[5+i],NULL,16)>>(8u*b));
    struct kui_vmu_native_runtime_config c;memset(&c,0,sizeof(c));
    c.version=1u;c.bytes=sizeof(c);c.lease_header_bytes=32u;c.lease_bytes=c.required_lease_bytes=UINT32_C(0x47000);
    c.lease_address=r.call.entry_begin+32u;
    struct kui_vmu_native_layout_diagnostic diag;
    const bool ok=kui_vmu_native_layout_bind_checked(&r.layout,&r.driver,look,NULL,&c,&diag);
    uint32_t held[2]={0,0};
    look(NULL,cell[0],4u,&held[0]);look(NULL,cell[1],4u,&held[1]);
    printf("cells %08X %08X hold %08X %08X, lease at %08X, live controller check %s",(unsigned)cell[0],(unsigned)cell[1],
        (unsigned)held[0],(unsigned)held[1],(unsigned)c.lease_address,ok?"accepts":"REFUSES");
    if(!ok) printf(" (code %u at %08X, found %08X, expected %08X)",(unsigned)diag.code,(unsigned)diag.address,(unsigned)diag.value,(unsigned)diag.expected);
    unsigned same=0u;size_t windows=0u;
    /* the hooked places still hold the file's bytes: submit, heap initializer and release, the exits */
    const uint32_t at[]={r.driver.submit,r.heap.initializer,r.heap.release,r.exits.entries[0],r.exits.entries[1]};
    for(unsigned i=0;i<5u;i++) {
        if(!at[i]) continue;
        const uint32_t o=(at[i]&UINT32_C(0x1fffffff))-UINT32_C(0x0c010000);windows++;
        if(o<n-20u && !memcmp(image+o,memory+0x10000u+o,20u)) same++;
    }
    printf(" | places the reader hooks unchanged %u of %zu\n",same,windows);
    return ok && same==windows?0:1;
}
