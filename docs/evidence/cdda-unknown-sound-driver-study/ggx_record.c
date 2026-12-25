/* SPDX-License-Identifier: GPL-3.0-only */
/* Guilty Gear X's launch record, made and replayed by K-UI's own functions with the trial copies of six_inputs.py, and the
 * reader's own bind of the controller layout and its live check of the game's serial-card interrupts, on the memory the
 * game's own start-up left in the host model. With a second memory file the interrupt check runs once more as the reader's
 * stage runs it: right after the borrowed call has come back, on the edited program as it lies in memory.
 * usage: ggx_record PROGRAM [RAM16M [INSTALL16M]] ; prints addresses, families and answers only, never program bytes. */
#include "cache.c"
#include "kui/vmu_native_stage_window.h"
#include "kui/vmu_native_stage_placement.h"
#include "kui/native_sdk_sci_route.h"
#include <stdio.h>
#include <stdlib.h>
static const char *yes(bool b) {return b?"yes":"no";}
static uint8_t image[4u<<20],ram_[1u<<24];
static uint32_t source_;
static bool live(void *context,uint32_t a,unsigned width,uint32_t *value) {
    (void)context;
    switch(a) {case 0xa05f6c18u: case 0xa05f6c10u: *value=0u;return true;case 0xa05f6c14u: *value=1u;return true;
        case 0xa05f6c04u: *value=source_;return true;default: break;}
    uint32_t p=a&0x1fffffffu;if(p<0x0c000000u || p>0x0d000000u-width) return false;
    *value=0u;memcpy(value,ram_+(p&0xffffffu),width);return true;
}
static bool live_word(void *context,uint32_t a,uint32_t *value) {return live(context,a,4u,value);}
int main(int argc,char **argv) {
    const uint32_t load=UINT32_C(0x8c010000);
    FILE *f=argc>1?fopen(argv[1],"rb"):NULL;if(!f) return 2;
    size_t n=fread(image,1u,sizeof(image),f);fclose(f);
    const uint32_t bits=UINT32_C(0x37ff)|KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF|KUI_VMU_NATIVE_RESOLUTION_LAYOUT_UNALIGNED|
        KUI_VMU_NATIVE_RESOLUTION_START_ROWS;
    struct kui_vmu_native_resolution r,back;uint8_t wire[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES],digest[32];
    bool proof=false;uint32_t rule=0u;struct kui_sha256_prefix whole={0};
    kui_sha256_prefix_hash(&whole,image,n,digest);
    bool plain=kui_vmu_native_resolution_cache_build_heap(image,n,load,wire,sizeof(wire),&r,&whole,bits,&proof,&rule,true);
    printf("without the arena flag (today's way to its SDK pool): record %s",yes(plain));
    if(plain) printf(", lease 8C%06X+%X, which the game's own heap at 0C190000 fills with zeros",
        (unsigned)(r.call.entry_begin&0xffffffu),0x47000u);
    printf("\n");
    bool made=kui_vmu_native_resolution_cache_build_heap(image,n,load,wire,sizeof(wire),&r,&whole,
        bits|KUI_VMU_NATIVE_RESOLUTION_B1_ARENA,&proof,&rule,true);
    printf("with the arena flag: record %s\n",yes(made));if(!made) return 1;
    printf("  driver family %u submit %08X | layout rule code %u (2 is D1), %u inputs, TX %08X, two banks of %X, RX pointer %08X\n",
        (unsigned)r.driver.family,(unsigned)r.driver.submit,(unsigned)rule,(unsigned)r.layout.inputs,(unsigned)r.layout.tx_base,
        (unsigned)KUI_NATIVE_TX_STRIDE(r.layout.inputs),(unsigned)r.layout.rx_base);
    printf("  exits family %u, %u of them | heap family %u (arena) | borrowed call %08X, return %08X, arena %08X-%08X\n",
        (unsigned)r.exits.family,(unsigned)r.exits.count,(unsigned)r.heap.family,(unsigned)r.call.call,(unsigned)r.call.return_pr,
        (unsigned)r.call.entry_begin,(unsigned)(r.call.entry_begin+r.call.entry_bytes));
    memcpy(digest,wire+CACHE_DIGEST_OFFSET,32u);
    bool replayed=kui_vmu_native_resolution_cache_replay(image,n,load,wire,sizeof(wire),digest,&back) && !memcmp(&back,&r,sizeof(r));
    struct kui_vmu_native_heap_lease lease;
    bool leased=kui_vmu_native_heap_arena_lease(&r.heap,r.call.entry_begin,r.call.entry_bytes,UINT32_C(0x47000),&lease);
    printf("  record kind %u, replayed equal %s | lease made %s | clear of the stage %s, K-UI's window %s\n",(unsigned)kind(&r),
        yes(replayed),yes(leased),yes(kui_vmu_native_stage_arena_safe((uint32_t)n,UINT32_C(0x8ce00000),UINT32_C(0x8cf00000),
            r.call.entry_begin,r.call.entry_bytes)),yes(!kui_vmu_native_pool_meets_stage(UINT32_C(0x47000),&r)));
    bool good=replayed && leased;
    if(argc>2) {
        f=fopen(argv[2],"rb");if(!f || fread(ram_,1u,sizeof(ram_),f)!=sizeof(ram_)) return 2;fclose(f);
        struct kui_vmu_native_runtime_config c={.version=1u,.bytes=sizeof(c),.lease_address=r.call.entry_begin+32u,
            .lease_bytes=UINT32_C(0x47000)-32u,.lease_header_bytes=32u,.required_lease_bytes=UINT32_C(0x40000)};
        struct kui_vmu_native_layout_diagnostic diag;memset(&diag,0,sizeof(diag));
        bool bound=kui_vmu_native_layout_bind_checked(&r.layout,&r.driver,live,NULL,&c,&diag);
        printf("the reader's bind on the game's own memory after its controller start: %s",yes(bound));
        if(!bound) printf(" (code %u address %08X value %08X expected %08X)",(unsigned)diag.code,(unsigned)diag.address,
            (unsigned)diag.value,(unsigned)diag.expected);
        printf("\n");good=good && bound;
        /* the vector base and the interrupt level are the start-up's; the callback only has to lie in the low reader */
        struct kui_native_sdk_sci_route_plan route;
        int found=kui_native_sdk_sci_route_discover(image,n,load,UINT32_C(0x8c00f400),UINT32_C(0x400000f0),UINT32_C(0x8c004100),
            live_word,NULL,&route);
        printf("the reader's live check of the game's serial-card interrupts: %d (1 is found), places %08X and %08X\n",found,
            (unsigned)route.eri_slot,(unsigned)route.rxi_slot);good=good && found==1;
        /* the state the pad library leaves just before its first submission: bank 0 built, lock held, ready to send */
        uint32_t m=r.driver.manager_initial&0xffffffu,lock;memcpy(&lock,ram_+(r.driver.lock_cell&0xffffffu),4u);
        #define PUT(a,v) do {uint32_t v_=(v);memcpy(ram_+(a),&v_,4u);} while(0)
        PUT(m+0xfc0u,1u);PUT(m+0x10b0u,(r.layout.tx_base));PUT(m+0x10b4u,0u);PUT(m+0x10b8u,0u);PUT(m+0x10c4u,0u);
        ram_[lock&0xffffffu]=0x80u;
        for(unsigned bank=0;bank<2u && bound;bank++) {
            source_=(r.layout.tx_base&0x1fffffffu)+bank*KUI_NATIVE_TX_STRIDE(6u);
            PUT(m+0x10b0u,source_|0xa0000000u);PUT(m+0x10b4u,bank);PUT(m+0x10b8u,bank);
            struct kui_vmu_native_runtime_boundary b={.phase=KUI_VMU_NATIVE_BEFORE_SUBMIT,.worker_sr=0x400000f0u,
                .inherited_sr=0x400000f0u,.inherited_pr=r.driver.completion_call+4u,.sdk_source_physical=source_,
                .dma_source_physical=source_,.dma_bytes=0x40u};
            struct kui_vmu_native_runtime_snapshot s;
            int v=(int)kui_vmu_native_runtime_check(&r.driver,&c,&b,live,NULL,&s);
            printf("the reader's check before a submission from bank %u at %08X: %d (0 is good), %u receive places\n",bank,
                (unsigned)source_,v,v?0u:(unsigned)s.rx_slots_nonzero);good=good && !v;
        }
    }
    if(argc>3) {
        f=fopen(argv[3],"rb");if(!f || fread(ram_,1u,sizeof(ram_),f)!=sizeof(ram_)) return 2;fclose(f);
        struct kui_native_sdk_sci_route_plan route;uint32_t picture;memcpy(&picture,ram_+0x10318u,4u);
        int found=kui_native_sdk_sci_route_discover(ram_+0x10000u,n,load,UINT32_C(0x8c00f400),UINT32_C(0x400000f0),
            UINT32_C(0x8c004100),live_word,NULL,&route);
        printf("the same interrupt check at the moment of the install, on the edited program in memory (picture buffer at %08X): %d\n",
            (unsigned)picture,found);good=good && found==1;
    }
    printf("%s\n",good?"all good":"NOT GOOD");return good?0:1;
}
