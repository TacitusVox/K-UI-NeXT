/* SPDX-License-Identifier: GPL-3.0-only */
/* Reader B only. The original image is identified by the launcher's full
 * digest after the stage verifies it. The edits below are volatile and
 * affect only the current in-RAM copy. No game files are rewritten. */
#if !KUI_NATIVE_CURRENT_BOTTOM_HEAP || !KUI_NATIVE_DUAL_READERS || !KUI_VMU_NATIVE_PASSIVE_PROBE
#error "Exit J memory ownership requires the native bottom allocator"
#endif

/* MK-5109505 V1.003 initializes a second allocator over the same range
 * immediately after the SDK heap. Its first allocations clear the worker.
 * Obtain a real SDK allocation for the second arena. The remaining 32 KiB
 * covers the intervening 16 KiB temporary plus its header. Leave the BSS
 * bound and first heap call alone. The second call already adds 32 bytes
 * for alignment, so point its new literal at the allocated block header. */
static void __attribute__((noipa)) native_uefa_prepare(
    const struct kui_vmu_native_heap_lease *lease) {
    static const uint8_t hash[32]={
        0x66,0x8d,0x4f,0x62,0x07,0xd1,0x16,0xb3,0xb3,0xf9,0x28,0x92,0x04,0x05,0xb4,0xfd,
        0x14,0x83,0xdf,0xaf,0x60,0xa3,0xf4,0x73,0xe3,0xfa,0x40,0x53,0x31,0x42,0x33,0x01,
    };
    if(exec_bytes!=1670980u || memcmp(native_driver.image_sha256,hash,sizeof(hash)))return;
    const uint32_t base=UINT32_C(0x8c23dc00);
    const uint32_t free_head=base+UINT32_C(0x47000);
    const uint32_t arena=free_head+UINT32_C(0x8000)+32u;
    const uint32_t length=KUI_RETAIL_RAM_END-arena;
    const uint32_t load=UINT32_C(0x8c10fa98),literal=UINT32_C(0x8c10fadc);
    /* mov.l @(disp,PC),r0 at 0x8c10fa98 reads 0x8c10fadc. This alignment
     * padding has no other users. Preserve the adjacent instruction. */
    if(lease->payload!=base || lease->lease_bytes!=UINT32_C(0x47000) ||
       lease->begin!=base-32u || lease->heap_bytes!=KUI_RETAIL_RAM_END-(base-32u) ||
       native_heap.allocate!=UINT32_C(0x8c110d44) ||
       native_heap.initializer_slot!=UINT32_C(0x8c10faf0) ||
       native_call.return_pr!=UINT32_C(0x8c10fa6a) ||
       native_word(UINT32_C(0x8c19aa94))!=base-64u ||
       native_word(UINT32_C(0x8c10fae4))!=UINT32_C(0x8c19aa94) ||
       native_word(UINT32_C(0x8c10fae8))!=UINT32_C(0x0d000000) ||
       native_word(UINT32_C(0x8c10fb04))!=UINT32_C(0x8c12f6e0) ||
       native_word(load)!=UINT32_C(0xe3e06032) || native_word(literal)!=UINT32_C(0x00090009) ||
       native_word(load+20u)!=UINT32_C(0x7420430b) ||
       !kui_vmu_native_heap_bottom_ready(lease,native_read,NULL,1u))
        native_report(6u,0x91u);
    void *(*allocate)(uint32_t)=(void *(*)(uint32_t))(uintptr_t)native_heap.allocate;
    uint32_t result=(uint32_t)(uintptr_t)allocate(length),allocated=0u;
    if(result!=arena || !native_allocator_unchanged() ||
       !kui_vmu_native_heap_lease_valid_with_release(lease,native_read,NULL,1u,result,&allocated) ||
       allocated!=length+32u || native_word(free_head)!=lease->owner.sentinel ||
       native_word(free_head+4u)!=UINT32_C(0x400))
        native_report(6u,0x92u);
    *(volatile uint32_t *)(uintptr_t)literal=result-32u;
    *(volatile uint16_t *)(uintptr_t)load=UINT16_C(0xd010);
    kui_native_passive_publish(load,literal+4u);
    if(native_word(load|UINT32_C(0x20000000))!=UINT32_C(0xe3e0d010) ||
       native_word(literal|UINT32_C(0x20000000))!=result-32u)
        native_report(6u,0x93u);
}

#include "kui/game_tv60.h"
#include "game_vga_cable.h"

/* On the European beta, the two startup comparisons precede a separate
 * game flag. Match the actual console country and broadcast system and
 * retain all three branches. On NTSC TV the game reports mode 0. Use its
 * 60 Hz interval pair and the SDK's NTSC TV output instead of falling
 * through to the exit. Leave VGA timing and all PAL timing alone.
 * These reads use the same factory region and A/V pins as the TV catalog.
 * The caller has already matched the full unmodified beta digest. */
static void native_rush_video(void) {
    uint8_t region[KUI_GAME_TV60_REGION_BYTES];
    const volatile uint8_t *factory=(const volatile uint8_t *)(uintptr_t)KUI_GAME_TV60_REGION_ADDRESS;
    for(unsigned i=0;i<sizeof(region);++i) region[i]=factory[i];
    if(!kui_game_tv60_region_ntsc(region))return;
    const volatile uint32_t *ctrl=(const volatile uint32_t *)(uintptr_t)0xff80002cu;
    const volatile uint16_t *data=(const volatile uint16_t *)(uintptr_t)0xff800030u;
    bool tv=kui_game_tv60_cable_is_tv(*ctrl,*data);
    if(!tv && !kui_game_vga_connected())return;
    const uint32_t base=UINT32_C(0x8c039400);
    static const uint16_t offsets[]={0xa6,0xac,0x1f6,0x21c};
    static const uint16_t before[]={0x8832,0x8831,0x8801,0xed31};
    const uint16_t after[]={(uint16_t)(0x8800u|region[2]),0x8830,0x8800,0xed38};
    const unsigned count=tv?4u:2u;
    for(unsigned i=0;i<count;i++)
        if(*(volatile const uint16_t *)(uintptr_t)(base+offsets[i])!=before[i])
            native_report(2u,0x98u);
    for(unsigned i=0;i<count;i++)
        *(volatile uint16_t *)(uintptr_t)(base+offsets[i])=after[i];
    kui_native_passive_publish(base+offsets[0],base+offsets[count-1u]+2u);
    for(unsigned i=0;i<count;i++)
        if(*(volatile const uint16_t *)(uintptr_t)(base+UINT32_C(0x20000000)+offsets[i])!=after[i])
            native_report(2u,0x99u);
}

/* Rush 2049 beta, 9D-0800-50 V1.000. Its clear covers the resident reader,
 * and the game keeps two 8 KiB working areas there. Move these into a
 * 16 KiB-aligned extension of the program's BSS. Its own clear initializes
 * them. The SDK reads the same BSS end to compute its heap. Update both
 * checked heap arguments and preserve its upper bound. Only the reviewed
 * game literal pools are in scope. The SDK debug probe and uncacheable
 * address constants lie outside that range. */
static void __attribute__((noipa)) native_rush_prepare(void) {
    static const uint8_t hash[32]={
        0xfd,0x71,0x39,0x02,0x76,0x47,0x34,0xad,0xb6,0xbb,0x3f,0x22,0x34,0x56,0x0e,0xf1,
        0x97,0x10,0x8b,0xfe,0x7d,0xbc,0x2f,0xf1,0xad,0x11,0x26,0x47,0xe4,0x46,0xd2,0x63,
    };
    if(exec_bytes!=1131300u || memcmp(native_driver.image_sha256,hash,sizeof(hash)))return;
    const uint32_t low=UINT32_C(0x8c004000),scratch=UINT32_C(0x8c210000);
    const uint32_t end_cell=UINT32_C(0x8c117050),new_end=scratch+UINT32_C(0x4000);
    const uint32_t old_begin=UINT32_C(0x8c20cec0),new_begin=new_end+32u;
    if(native_call.entry_begin!=old_begin || native_call.entry_bytes!=KUI_RETAIL_RAM_END-old_begin ||
       native_call.return_pr!=UINT32_C(0x8c039316) ||
       native_heap.initializer_slot!=UINT32_C(0x8c0393e4) ||
       native_word(end_cell)!=old_begin-32u || native_word(UINT32_C(0x8c0393d8))!=end_cell ||
       native_word(UINT32_C(0x8c0d44d4))!=end_cell ||
       native_word(UINT32_C(0x8c010294))!=low ||
       !allocation_safe(new_begin,KUI_RETAIL_RAM_END-new_begin))native_report(2u,0x94u);
    /* Preflight the complete ordered address/value list before changing
     * any cell. All 307 have SH-4 PC-relative longword loads. */
    for(unsigned pass=0;pass<2u;pass++) {
        uint32_t count=0,mark=UINT32_C(2166136261);
        for(uint32_t at=UINT32_C(0x8c010294);at<=UINT32_C(0x8c098e04);at+=4u) {
            uint32_t v=native_word(at);
            if(v-low>=UINT32_C(0x4000))continue;
            mark=(mark^at)*UINT32_C(16777619);mark=(mark^v)*UINT32_C(16777619);
            ++count;
            if(pass) {
                uint32_t target=scratch+(v-low);
                *(volatile uint32_t *)(uintptr_t)at=target;
                native_publish(at);
                if(native_word(at|UINT32_C(0x20000000))!=target)native_report(2u,0x95u);
            }
        }
        if(count!=307u || mark!=UINT32_C(0x204c0ef6))native_report(2u,0x96u);
    }
    *(volatile uint32_t *)(uintptr_t)end_cell=new_end;
    native_publish(end_cell);
    if(native_word(end_cell|UINT32_C(0x20000000))!=new_end)native_report(2u,0x97u);
    native_rush_video();
    native_call.entry_begin=new_begin;
    native_call.entry_bytes=KUI_RETAIL_RAM_END-new_begin;
}
