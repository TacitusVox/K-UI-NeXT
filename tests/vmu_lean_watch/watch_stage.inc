/* SPDX-License-Identifier: GPL-3.0-only */
/* TEST ONLY. Puts the watch into the BIOS disc driver's unused body after
 * bootstrap 2, right before the game's entry; the relay's caches are off and
 * all writes are uncached. The reader in low memory is not changed: the watch
 * keeps its two vectors and jumps on to them. */
#include "watch.h"
#include "watch_home.h" /* watch_home[], watch_home_memory: generated */
#define WATCH_WORD(at) (*(volatile uint32_t *)((at)|UINT32_C(0xa0000000)))
static void watch_fill(uint32_t from,uint32_t to) {
    for(;from<to;from+=4u) WATCH_WORD(from)=WATCH_PATTERN(from);
}
static bool watch_dead(uint32_t at) {
    at&=UINT32_C(0x1fffffff);
    return at>=UINT32_C(0x0c001000) && at<UINT32_C(0x0c004000);
}
/* The routine nine games have, which copies the system area back from the
 * start-up ROM: its three constants stand together in the program. */
static uint32_t watch_copies(void) {
    const uint32_t *at=(const uint32_t *)(uintptr_t)KUI_RETAIL_EXEC_ADDRESS;
    for(uint32_t i=0u;i+2u<exec_bytes/4u;i++)
        if(at[i]==UINT32_C(0xa0001000) && at[i+1u]==UINT32_C(0x8c001000) && at[i+2u]==0xc00u) return 1u;
    return 0u;
}
static __attribute__((noinline)) void lean_watch_install(void) {
    const struct watch_header *head=(const struct watch_header *)(const void *)watch_home;
    const uint32_t home_end=WATCH_HOME+watch_home_memory;
    uint32_t differs=0u,lowest=UINT32_C(0x8c004000),references=0u,sum=0u;
    if(head->magic!=WATCH_MAGIC) relay_stopped("WATCH CODE INVALID",head->magic);
    for(uint32_t at=UINT32_C(0x1000);at<0x4000u;at+=4u)
        if(WATCH_WORD(UINT32_C(0x0c000000)+at)!=*(volatile uint32_t *)(UINT32_C(0xa0000000)+at)) differs++;
    /* Services that stay in use: system information, font, flash memory. */
    for(uint32_t slot=UINT32_C(0x0c0000b0);slot<=UINT32_C(0x0c0000b8);slot+=4u) {
        uint32_t entry=WATCH_WORD(slot);
        if(watch_dead(entry) && (entry|UINT32_C(0x80000000))<lowest) lowest=(entry|UINT32_C(0x80000000))&~3u;
    }
    for(uint32_t at=lowest;at<UINT32_C(0x8c004000);at+=4u) {
        uint32_t value=WATCH_WORD(at);
        if(watch_dead(value) && (value&UINT32_C(0x1fffffff))<(lowest&UINT32_C(0x1fffffff))) references++;
    }
    /* Both marks the routine asks for, then whether this game has it. */
    uint32_t marks=(*(volatile uint32_t *)UINT32_C(0xa00007c0)&UINT32_C(0xffffff00))==UINT32_C(0x42414b00) &&
        *(volatile uint8_t *)UINT32_C(0xa00007ce)==0x30u;
    uint32_t routine=watch_copies();
    retail_display_line("VMU WATCH TEST - NO SAVES");
    retail_display_hex("GAME CRC32",boot_crc);
    retail_display_hex("COPY ROUTINE",routine);
    retail_display_hex("ROM MARKS MATCH",marks);
    retail_display_hex("ROM WORDS DIFFERENT",differs);
    retail_display_hex("LOWEST SERVICE",lowest);
    /* The SCI-DMA-async reader keeps the game's R0 in DBR at every interrupt. */
    const bool dbr_used=resident_blob==__retail_resident_scia_blob_start;
    if(lowest<home_end || (routine && marks) || dbr_used) {
        /* The copy would write over the watch: nothing is installed. */
        retail_display_line(dbr_used?"WRONG READER SETTING - WATCH NOT USED":
            lowest<home_end?"NO ROOM - WATCH NOT USED":"THIS GAME COPIES THE ROM - WATCH NOT USED");
        retail_display_line("TAKE THE PHOTO NOW - 30 SECONDS");
        retail_display_pause(1800u);
        return;
    }
    watch_fill(UINT32_C(0x8c00100c),UINT32_C(0x8c0010f0));
    watch_fill(WATCH_DEAD_START,WATCH_HOME);
    watch_fill(home_end,lowest);
    for(uint32_t i=0u;i<watch_home_memory;i+=4u)
        WATCH_WORD(WATCH_HOME+i)=i<sizeof(watch_home)?*(const uint32_t *)(const void *)(watch_home+i):0u;
    for(uint32_t i=0u;i<watch_home_stack;i+=4u)
        WATCH_WORD(home_end-watch_home_stack+i)=UINT32_C(0xa5c35a3c);
    for(uint32_t at=WATCH_HOME;at<head->code_end;at+=4u) sum=(sum<<1|sum>>31)+WATCH_WORD(at);
    volatile struct watch_launch *launch=(volatile struct watch_launch *)(uintptr_t)head->launch;
    launch->next_gd=WATCH_WORD(UINT32_C(0x0c0000bc));
    launch->next_menu=WATCH_WORD(UINT32_C(0x0c0000e0));
    launch->game_crc=boot_crc;
    launch->rom_differs=differs;
    launch->lowest=lowest;
    launch->references=references;
    launch->copy=routine<<4|marks;
    launch->code_sum=sum;
    for(unsigned i=0u;i<14u;i++) launch->display.regs[i]=display.regs[i];
    WATCH_WORD(UINT32_C(0x0c0000bc))=head->gd_entry;
    WATCH_WORD(UINT32_C(0x0c0000e0))=head->menu_entry;
    retail_display_line("WATCH INSTALLED");
}
