/* SPDX-License-Identifier: GPL-3.0-only */
/* Hidden-start study (cause 4): the reader's own live check of the controller layout, on the memory the game's start-up
 * leaves in the model. usage: bind PROGRAM WIRE RAM_DUMP   (WIRE from records' WIRE_OUT; the dump is the model's 16 MiB at
 * the instruction after the start-up call). Prints addresses and answers only. */
#include "vmu_native_resolution_cache.c"
#include <stdio.h>
#include <stdlib.h>
static uint8_t memory[1u<<24];
static bool look(void *context,uint32_t address,unsigned width,uint32_t *value) {
    (void)context;const uint32_t at=physical(address);
    if(at<0x0c000000u || at>0x0d000000u-width) return false;
    uint32_t v=0u;for(unsigned i=0;i<width;i++) v|=(uint32_t)memory[at-0x0c000000u+i]<<(8u*i);
    *value=v;return true;
}
int main(int argc,char **argv) {
    static uint8_t image[16u<<20],wire[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES],want[32];
    if(argc!=4) return 2;
    FILE *f=fopen(argv[1],"rb");if(!f) return 3;size_t n=fread(image,1,sizeof(image),f);fclose(f);
    f=fopen(argv[2],"rb");if(!f || fread(wire,1,sizeof(wire),f)!=sizeof(wire)) return 3;fclose(f);
    f=fopen(argv[3],"rb");if(!f || fread(memory,1,sizeof(memory),f)!=sizeof(memory)) return 3;fclose(f);
    memcpy(want,wire+CACHE_DIGEST_OFFSET,32u);
    struct kui_vmu_native_resolution r;
    if(!kui_vmu_native_resolution_cache_replay(image,n,UINT32_C(0x8c010000),wire,sizeof(wire),want,&r)) {printf("record refused\n");return 1;}
    struct kui_vmu_native_runtime_config c;memset(&c,0,sizeof(c));
    c.version=1u;c.bytes=sizeof(c);c.lease_header_bytes=32u;c.lease_bytes=UINT32_C(0x47000);
    c.lease_address=(physical(r.call.entry_begin)|UINT32_C(0x80000000))+32u;c.required_lease_bytes=c.lease_bytes;
    struct kui_vmu_native_layout_diagnostic diag;
    const bool ok=kui_vmu_native_layout_bind_checked(&r.layout,&r.driver,look,NULL,&c,&diag);
    uint32_t manager=0u,lock=0u,tx=0u,rx=0u,byte=0u;
    look(NULL,r.driver.manager_cell,4u,&manager);look(NULL,r.driver.lock_cell,4u,&lock);
    look(NULL,manager+0xfc4u,4u,&tx);look(NULL,manager+0xfc8u,4u,&rx);
    const bool lockram=look(NULL,lock,1u,&byte);
    unsigned used=0u;for(unsigned i=0;i<48u;i++) used+=c.rx_slots[i]!=0u;
    printf("live layout check: %s",ok?"accepted":"refused");
    if(!ok) printf(" (code %u at %08X, found %08X, expected %08X)",(unsigned)diag.code,(unsigned)diag.address,(unsigned)diag.value,(unsigned)diag.expected);
    printf(" | manager %08X send %08X receive %08X slots in use %u\n",(unsigned)manager,(unsigned)tx,(unsigned)rx,used);
    printf("lock pointer: in the game %08X, family %u expects %08X: %s | lock byte %s%02X\n",(unsigned)lock,(unsigned)r.driver.family,
        (unsigned)kui_vmu_native_lock_pointer(&r.driver),lock==kui_vmu_native_lock_pointer(&r.driver)?"same":"DIFFERENT",lockram?"":"unreadable ",(unsigned)byte);
    return ok?0:1;
}
