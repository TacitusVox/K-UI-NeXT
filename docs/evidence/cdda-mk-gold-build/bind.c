/* SPDX-License-Identifier: GPL-3.0-only */
/* The reader's own check of the controller buffers (docs/cdda-south-park-lock.md, docs/cdda-mk-gold-study.md), on memory as the game's
 * start-up leaves it and on memory that differs from it. ../cdda-b2-build/bind_rally.c for every program and this round's switches.
 * usage: bind PROGRAM RECORD   (bind.py makes the record and compiles this with the reader stage's switches)
 * Prints addresses and answers only, never program bytes. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/vmu_native_layout.h"
#include "kui/vmu_native_resolution_cache.h"
#define BASE UINT32_C(0x8c010000)
static uint8_t image[16u<<20],memory[16u<<20],wire[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES];
static unsigned failures;
static uint32_t at(uint32_t address) {return (address&UINT32_C(0x1fffffff))-UINT32_C(0x0c000000);}
static bool look(void *context,uint32_t address,unsigned width,uint32_t *value) {
    (void)context;const uint32_t p=at(address);if(p>sizeof(memory)-width)return false;
    *value=0u;for(unsigned i=0;i<width;i++)*value|=(uint32_t)memory[p+i]<<(8u*i);
    return true;
}
static void put(uint32_t address,uint32_t value) {for(unsigned i=0;i<4u;i++)memory[at(address)+i]=(uint8_t)(value>>(8u*i));}
static size_t load(const char *path,uint8_t *to,size_t room) {
    FILE *f=fopen(path,"rb");if(!f)exit(3);
    const size_t n=fread(to,1,room,f);fclose(f);return n;
}
static void one(const struct kui_vmu_native_resolution *r,const char *what,bool want) {
    struct kui_vmu_native_runtime_config c;memset(&c,0,sizeof(c));
    c.version=1u;c.bytes=sizeof(c);c.lease_header_bytes=32u;c.lease_bytes=r->call.entry_bytes-32u;
    c.lease_address=r->call.entry_begin+32u;c.required_lease_bytes=c.lease_bytes;
    struct kui_vmu_native_layout_diagnostic d;
    const bool ok=kui_vmu_native_layout_bind_checked(&r->layout,&r->driver,look,NULL,&c,&d);
    if(ok!=want)++failures;
    printf("%s %s: %s",ok==want?"PASS":"FAIL",what,ok?"accepted":"refused");
    if(!ok)printf(" (code %u at %08X: found %08X, expected %08X)",(unsigned)d.code,(unsigned)d.address,(unsigned)d.value,(unsigned)d.expected);
    printf("\n");
}
int main(int argc,char **argv) {
    if(argc!=3)return 2;
    const size_t n=load(argv[1],image,sizeof(image));uint8_t digest[32];struct kui_vmu_native_resolution r;
    if(load(argv[2],wire,sizeof(wire))!=sizeof(wire) || !kui_vmu_native_resolution_cache_record_digest(wire,sizeof(wire),digest) ||
       !kui_vmu_native_resolution_cache_replay(image,n,BASE,wire,sizeof(wire),digest,&r)) {printf("FAIL the record does not replay\n");return 1;}
    const struct kui_vmu_native_layout *l=&r.layout;const uint32_t receive=l->input_array,send=l->index_array,manager=r.driver.manager_initial;
    printf("receive cell %08X holds %08X, send cell %08X holds %08X; hardware sees %08X and %08X\n",(unsigned)receive,(unsigned)l->input_values[0],
        (unsigned)send,(unsigned)l->indices[0],(unsigned)l->rx_base,(unsigned)l->tx_base);
    const uint32_t values[2]={l->input_values[0],l->indices[0]};
#define RIGHT() do {memset(memory,0,sizeof(memory));memcpy(memory+0x10000,image,n);put(receive,values[0]);put(send,values[1]); \
        put(r.driver.manager_cell,manager);put(manager+0xfc4u,l->tx_base);put(manager+0xfc8u,l->rx_base); \
        for(unsigned i=0;i<48u;i++)put(manager+0xfe8u+4u*i,l->rx_slots[i]);} while(0)
    RIGHT();one(&r,"both cells and the SDK's own words as the model leaves them",true);
    RIGHT();put(receive,values[0]+0x20u);one(&r,"the receive cell 32 bytes off",false);
    RIGHT();put(receive,0u);one(&r,"the receive cell zero",false);
    RIGHT();put(send,values[1]-0x20u);one(&r,"the send cell 32 bytes off",false);
    RIGHT();put(send,0u);one(&r,"the send cell zero",false);
    RIGHT();put(manager+0xfc8u,l->rx_base+0x20u);one(&r,"the SDK's receive address 32 bytes off",false);
    RIGHT();put(manager+0xfc4u,l->tx_base+0x20u);one(&r,"the SDK's send address 32 bytes off",false);
    RIGHT();put(manager+0xfe8u+4u*47u,l->rx_slots[47]+0x400u);one(&r,"the SDK's last receive slot off",false);
    RIGHT();put(r.driver.manager_cell,0u);one(&r,"the SDK not started yet",false);
    return failures?1:0;
}
