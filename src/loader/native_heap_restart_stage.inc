/* SPDX-License-Identifier: GPL-3.0-only */
/* docs/cdda-unreal-round-2.md 5.2-5.4: the stage's side of Unreal
 * Tournament's second heap start. For the two images of the reviewed table
 * only, check the words the handler relies on (phase 9, 0x57), find the
 * worker's handler behind the trace table (0x58) and fill its block before
 * the worker is armed; then, after the release entry and the exits are
 * patched, point the second slot at the handler (0x59). Any other image
 * selects no row and nothing here happens. */
#include "kui/native_heap_restart.h"
/* RAM through a pointer; a host test maps it onto its own memory. */
#ifndef NATIVE_RESTART_POINTER
#define NATIVE_RESTART_POINTER(address) ((void *)(uintptr_t)(address))
#endif
static const struct kui_native_heap_restart_row *native_restart_row;
static uint32_t native_restart_entry;
static uint16_t native_restart_half(uint32_t address) {
    return *(volatile const uint16_t *)NATIVE_RESTART_POINTER(address);
}
/* The literal a PC-relative long load at this address reads. */
static uint32_t native_restart_literal(uint32_t at,uint16_t op) {
    return ((at+4u)&~3u)+4u*(op&255u);
}
static void __attribute__((noipa)) native_restart_bind(const struct kui_vmu_native_passive_exports *e,
    uint32_t dest,uint32_t bytes) {
    native_restart_row=NULL;
    for(unsigned i=0;i<2u;i++)
        if(native_driver.image_bytes==kui_native_heap_restart_rows[i].bytes &&
           !memcmp(native_driver.image_sha256,kui_native_heap_restart_rows[i].sha256,32u))
            native_restart_row=&kui_native_heap_restart_rows[i];
    const struct kui_native_heap_restart_row *row=native_restart_row;
    if(!row) return;
    /* In RAM, before any patch: the record's startup slot is the row's; the
     * second slot holds the initializer; the data word below it holds
     * 0CFDD000, whose low halfword is a load of the slot; the call loads
     * the slot into R1, then ADD #-32,R5, SUB R4,R5, JSR @R1, ADD #32,R4 and
     * returns to the row's address; and the initializer's original six
     * instructions (the copy taken before any patch) are the ones the
     * handler replays, their two loads naming the record's cells. */
    const uint32_t pr=row->pr,init=native_heap.initializer;
    const uint16_t load=native_restart_half(pr-10u),data=native_restart_half(row->data);
    const uint16_t *w=readonly_init_window;
    if(native_arena || native_heap.initializer_slot!=row->startup_slot ||
       (native_word(row->slot)&0x1fffffffu)!=(init&0x1fffffffu) ||
       native_word(row->data)!=KUI_NATIVE_HEAP_RESTART_DATA ||
       (data&0xf000u)!=0xd000u || native_restart_literal(row->data,data)!=row->slot ||
       (load&0xff00u)!=0xd100u || native_restart_literal(pr-10u,load)!=row->slot ||
       native_restart_half(pr-8u)!=0x75e0u || native_restart_half(pr-6u)!=0x3548u ||
       native_restart_half(pr-4u)!=0x410bu || native_restart_half(pr-2u)!=0x7420u ||
       w[0]!=0x2fe6u || w[1]!=0x6e53u || w[2]!=0x741fu ||
       (w[3]&0xff00u)!=0xd200u || (w[4]&0xff00u)!=0xd300u || w[5]!=0xe5e0u ||
       native_word(native_restart_literal(init+6u,w[3]))!=native_heap.begin_copy_cell ||
       native_word(native_restart_literal(init+8u,w[4]))!=native_heap.begin_cell)
        native_report(9u,0x57u);
    /* KHR1 behind the player's descriptor: the handler's entry inside the
     * worker's image, its block inside the data this stage has cleared. */
    const uint32_t table=e->trace_exports,at=table&0x1fffffffu,begin=dest&0x1fffffffu;
    if((table&3u) || bytes<84u || at<begin || at-begin>bytes-84u) native_report(9u,0x58u);
    const uint32_t *d=NATIVE_RESTART_POINTER(table+68u);
    const uint32_t room=e->bss_end-e->bss_begin;
    if(d[0]!=(uint32_t)KUI_NATIVE_HEAP_RESTART_MAGIC || d[1]!=1u || !passive_entry(d[2],dest,bytes) ||
       (d[3]&3u) || d[3]<e->bss_begin || room<KUI_NATIVE_HEAP_RESTART_BLOCK_BYTES ||
       d[3]-e->bss_begin>room-KUI_NATIVE_HEAP_RESTART_BLOCK_BYTES) native_report(9u,0x58u);
    volatile struct kui_native_heap_restart_block *k=NATIVE_RESTART_POINTER(d[3]);
    k->slot=row->slot;k->pr=row->pr;
    k->begin_cell=native_heap.begin_cell;k->begin_copy_cell=native_heap.begin_copy_cell;
    k->resume=init+12u;k->allocate=native_heap.allocate;k->release=native_heap.release;
    k->count=0u;k->armed=0u;
    native_restart_entry=d[2];
}
/* After the release entry and the exits are patched: the handler's entry
 * into the second slot, as the release hook's entry is written; publish the
 * line and read it back through P2. */
static void __attribute__((noipa)) native_restart_install(void) {
    const struct kui_native_heap_restart_row *row=native_restart_row;
    if(!row) return;
    *(volatile uint32_t *)NATIVE_RESTART_POINTER(row->slot)=native_restart_entry;
    native_publish(row->slot);
    if(native_word(row->slot|0x20000000u)!=native_restart_entry) native_report(9u,0x59u);
}
