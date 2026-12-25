/* SPDX-License-Identifier: GPL-3.0-only */
/* docs/cdda-unreal-round-2.md 5.2-5.4: the stage's side of Unreal
 * Tournament's second heap start. For the two images of the reviewed table
 * only, check the words the handler relies on (phase 9, 0x57), find the
 * worker's handler behind the trace table (0x58) and fill its block before
 * the worker is armed; then, after the release entry and the exits are
 * patched, point the second slot at the handler (0x59). Any other image
 * selects no row and nothing here happens. With KUI_NATIVE_HEAP_RESTART_ROUTINE
 * (docs/cdda-d1-spec-s-h1.md section 3, fix H1) the routine rows of Heisei
 * Mahjong J and Spec Ops U are proved as well (0x5A) and their slot, the
 * routine's word for the initializer, is pointed at the same handler. With
 * KUI_NATIVE_HEAP_RESTART_START (docs/cdda-h2-spec.md 5.4, fix H2-A) the
 * start rows of four programs that run their whole system start again are
 * proved (0x5B) and their startup slot itself is pointed at the handler.
 * With KUI_NATIVE_HEAP_RESTART_DIRECT (docs/cdda-f1-later-round-2b-spec.md
 * 3.4) the initializer's check knows DIRECT32's six instructions, Cool
 * Boarders Burrrn (J, 6107174) is a fourth call row, and Roadsters' direct
 * rows are proved (0x5D) and point their startup slot at the handler; the
 * block's family word picks the handler's replay. */
#include "kui/native_heap_restart.h"
/* RAM through a pointer; a host test maps it onto its own memory. */
#ifndef NATIVE_RESTART_POINTER
#define NATIVE_RESTART_POINTER(address) ((void *)(uintptr_t)(address))
#endif
static const struct kui_native_heap_restart_row *native_restart_row;
static uint32_t native_restart_entry,native_restart_slot;
static uint16_t native_restart_half(uint32_t address) {
    return *(volatile const uint16_t *)NATIVE_RESTART_POINTER(address);
}
/* The literal a PC-relative long load at this address reads. */
static uint32_t native_restart_literal(uint32_t at,uint16_t op) {
    return ((at+4u)&~3u)+4u*(op&255u);
}
/* Shared by both kinds of row: not an arena; the record's startup slot is
 * the row's; the slot holds the initializer; and the initializer's original
 * six instructions (the copy taken before any patch) are the ones the
 * handler replays, their two loads naming the record's cells. */
#if KUI_NATIVE_HEAP_RESTART_START
/* Fix H2-A: the slot may hold another word (the low heap hook). */
#define native_restart_init_ok(startup_slot,slot) \
    native_restart_init_holds(startup_slot,slot,native_heap.initializer)
static bool native_restart_init_holds(uint32_t startup_slot,uint32_t slot,uint32_t holds) {
#else
static bool native_restart_init_ok(uint32_t startup_slot,uint32_t slot) {
#endif
    const uint32_t init=native_heap.initializer;
    const uint16_t *w=readonly_init_window;
#if KUI_NATIVE_HEAP_RESTART_DIRECT
    /* docs/cdda-f1-later-round-2b-spec.md 3.4: a DIRECT32 record's six:
     * ADD #31,R4; the copy cell into R3; MOV #-32,R6; the begin cell into
     * R7; AND R6,R4; the bytes cell into R2. Every other record: below. */
    if(native_heap.family==KUI_VMU_NATIVE_HEAP_DIRECT32)
        return !native_arena && native_heap.initializer_slot==startup_slot &&
           (native_word(slot)&0x1fffffffu)==(holds&0x1fffffffu) &&
           w[0]==0x741fu && (w[1]&0xff00u)==0xd300u && w[2]==0xe6e0u &&
           (w[3]&0xff00u)==0xd700u && w[4]==0x2469u && (w[5]&0xff00u)==0xd200u &&
           native_word(native_restart_literal(init+2u,w[1]))==native_heap.begin_copy_cell &&
           native_word(native_restart_literal(init+6u,w[3]))==native_heap.begin_cell &&
           native_word(native_restart_literal(init+10u,w[5]))==native_heap.bytes_cell;
#endif
    return !native_arena && native_heap.initializer_slot==startup_slot &&
#if KUI_NATIVE_HEAP_RESTART_START
       (native_word(slot)&0x1fffffffu)==(holds&0x1fffffffu) &&
#else
       (native_word(slot)&0x1fffffffu)==(init&0x1fffffffu) &&
#endif
       w[0]==0x2fe6u && w[1]==0x6e53u && w[2]==0x741fu &&
       (w[3]&0xff00u)==0xd200u && (w[4]&0xff00u)==0xd300u && w[5]==0xe5e0u &&
       native_word(native_restart_literal(init+6u,w[3]))==native_heap.begin_copy_cell &&
       native_word(native_restart_literal(init+8u,w[4]))==native_heap.begin_cell;
}
#if KUI_NATIVE_HEAP_RESTART_ROUTINE
/* docs/cdda-d1-spec-s-h1.md 3.3 (fix H1), steps 4 to 6, after steps 1 to 3
 * (native_restart_init_ok): the routine's 26 instructions and its literals;
 * the pool it works out is the record's; each caller loads the routine into
 * R3 and calls it. */
static bool native_routine_ok(const struct kui_native_heap_routine_row *r) {
    if(!native_restart_init_ok(r->startup_slot,r->slot)) return false;
    const unsigned reg=(native_restart_half(r->routine+4u)>>8)&15u;
    if(reg!=2u && reg!=3u) return false;
    uint32_t lit[26];
    for(unsigned i=0;i<26u;i++) {
        const uint32_t pc=r->routine+2u*i;
        const uint16_t op=native_restart_half(pc);
        uint16_t want=kui_native_heap_routine_ops[i];
        if(i==2u || i==3u) want=(uint16_t)((want&0xf0ffu)|reg<<8);
        const bool load=(want&0xf000u)==0xd000u;
        if((load?op&0xff00u:op)!=want) return false;
        lit[i]=native_restart_literal(pc,op);
    }
    /* The first call: a function that returns at once. */
    const uint32_t first=native_word(lit[2]);
    if((first&UINT32_C(0xff000001))!=UINT32_C(0x8c000000) ||
       native_restart_half(first)!=0x000bu || native_restart_half(first+2u)!=0x0009u ||
       native_word(lit[5])!=r->cell || native_word(lit[10])!=r->cell ||
       native_word(lit[6])!=UINT32_C(0xe0000000) || native_word(lit[8])!=UINT32_C(0x80000000) ||
       native_word(lit[11])!=UINT32_C(0x0d000000) || lit[23]!=r->slot) return false;
    /* The pool, as the routine works it out from the cell's word. */
    const uint32_t end=native_word(r->cell),base=(end|UINT32_C(0x80000000))&~31u;
    if(base+32u!=native_call.entry_begin ||
       ((end&UINT32_C(0xe0000000))|UINT32_C(0x0d000000))-base-32u!=native_call.entry_bytes) return false;
    for(unsigned i=0;i<KUI_NATIVE_HEAP_ROUTINE_CALLERS;i++) {
        const uint16_t op=native_restart_half(r->load[i]);
#if KUI_NATIVE_HEAP_RESTART_CALLERS
        /* docs/cdda-hidden-start-study.md: each caller's own register, R2 or
         * R3. */
        const unsigned by=(op>>8)&15u;
        if((by!=2u && by!=3u) || (op&0xf000u)!=0xd000u ||
           native_word(native_restart_literal(r->load[i],op))!=r->routine ||
           native_restart_half(r->pr[i]-4u)!=(0x400bu|by<<8)) return false;
#else
        if((op&0xff00u)!=0xd300u || native_word(native_restart_literal(r->load[i],op))!=r->routine ||
           native_restart_half(r->pr[i]-4u)!=0x430bu) return false;
#endif
    }
    return true;
}
#endif
#if KUI_NATIVE_HEAP_RESTART_START
/* docs/cdda-h2-spec.md 5.4 (fix H2-A), in RAM before any patch: the record
 * is the row's and not an arena; the startup slot holds the low heap hook,
 * as the install checks after arm; the initializer's six instructions are
 * the ones the handler replays (native_restart_init_holds). Then the call:
 * the load is a long load into the row's register whose literal is the
 * startup slot, JSR @ that register at the return - 4 and NOP (R3) or
 * ADD #32,R4 (R2) in its delay slot; for R2, the five instructions between
 * are Sengoku's. */
static bool native_start_ok(const struct kui_native_heap_start_row *s) {
    if(!native_restart_init_holds(s->startup_slot,s->startup_slot,NATIVE_LOW_HEAP_HOOK)) return false;
    const uint32_t reg=s->reg;
    const uint16_t op=native_restart_half(s->load);
    if((op&0xff00u)!=(0xd000u|reg<<8) || native_restart_literal(s->load,op)!=s->startup_slot ||
       native_restart_half(s->pr-4u)!=(0x400bu|reg<<8) ||
       native_restart_half(s->pr-2u)!=(reg==3u?0x0009u:0x7420u)) return false;
    for(unsigned i=0;reg==2u && i<5u;i++)
        if(native_restart_half(s->load+2u+2u*i)!=kui_native_heap_start_r2[i]) return false;
    return true;
}
#endif
#if KUI_NATIVE_HEAP_RESTART_CALL
#if KUI_NATIVE_HEAP_RESTART_TWIN
/* docs/cdda-shutokou-trial-study.md: a second slot's call in H2-A's R2
 * form: five instructions between the load and the JSR. */
static bool native_call_r2_ok(const struct kui_native_heap_call_row *c) {
    if(native_restart_half(c->load)>>8!=0xd2u || c->load+12u!=c->pr-4u ||
       native_restart_literal(c->load,native_restart_half(c->load))!=c->slot ||
       native_restart_half(c->pr-4u)!=0x420bu || native_restart_half(c->pr-2u)!=c->delay) return false;
    for(unsigned i=0;i<5u;i++)
        if(native_restart_half(c->load+2u+2u*i)!=kui_native_heap_start_r2[i]) return false;
    return true;
}
#endif
/* docs/cdda-f1-later-round-2-spec.md 3.5, in RAM before any patch:
 * native_restart_init_ok (the record's startup slot is the row's, the second
 * slot holds the initializer, the initializer's six instructions); then the
 * call: a long load into the row's register whose literal is the second
 * slot; for R3 the four instructions between are kui_native_heap_call_r3's;
 * JSR @ that register at the return - 4, with the row's word in its delay
 * slot. */
static bool native_call_ok(const struct kui_native_heap_call_row *c) {
    if(!native_restart_init_ok(c->startup_slot,c->slot)) return false;
#if KUI_NATIVE_HEAP_RESTART_TWIN
    if(c->reg==2u) return native_call_r2_ok(c);
#endif
    const uint32_t reg=c->reg,between=reg==3u?4u:0u;
    const uint16_t op=native_restart_half(c->load);
    if((reg!=0u && reg!=3u) || (op&0xff00u)!=(0xd000u|reg<<8) ||
       native_restart_literal(c->load,op)!=c->slot || c->load+2u+2u*between!=c->pr-4u ||
       native_restart_half(c->pr-4u)!=(0x400bu|reg<<8) || native_restart_half(c->pr-2u)!=c->delay) return false;
    for(unsigned i=0;i<between;i++)
        if(native_restart_half(c->load+2u+2u*i)!=kui_native_heap_call_r3[i]) return false;
    return true;
}
#endif
#if KUI_NATIVE_HEAP_RESTART_DIRECT && !KUI_NATIVE_BURRRN && !KUI_NATIVE_PLASMA_E
/* docs/cdda-f1-later-round-2b-spec.md 3.4 (0x5D), in RAM before any patch,
 * as H1's routine proof: the record is DIRECT32, its startup slot is the
 * row's and holds the low heap hook, and the initializer's six instructions
 * are DIRECT32's (native_restart_init_holds); the routine's 21 instructions;
 * its 2nd's and 7th's literals hold the cell, its 3rd's, 5th's and 8th's
 * E0000000, 80000000 and 0D000000, and its 14th's literal is the slot; the
 * pool it works out from the cell's word is the record's call; the caller
 * loads the routine into the row's register, and each of the three returns
 * follows JSR @ that register with a NOP in its delay slot. */
static bool native_direct_ok(const struct kui_native_heap_direct_row *d) {
    if(native_heap.family!=KUI_VMU_NATIVE_HEAP_DIRECT32 ||
       !native_restart_init_holds(d->slot,d->slot,NATIVE_LOW_HEAP_HOOK)) return false;
    uint32_t lit[21];
    for(unsigned i=0;i<21u;i++) {
        const uint32_t pc=d->routine+2u*i;
        const uint16_t op=native_restart_half(pc),want=kui_native_heap_direct_ops[i];
        const bool load=(want&0xf000u)==0xd000u;
        if((load?op&0xff00u:op)!=want) return false;
        lit[i]=native_restart_literal(pc,op);
    }
    if(native_word(lit[1])!=d->cell || native_word(lit[6])!=d->cell ||
       native_word(lit[2])!=UINT32_C(0xe0000000) || native_word(lit[4])!=UINT32_C(0x80000000) ||
       native_word(lit[7])!=UINT32_C(0x0d000000) || lit[13]!=d->slot) return false;
    const uint32_t end=native_word(d->cell),base=(end|UINT32_C(0x80000000))&~31u;
    if(base+32u!=native_call.entry_begin ||
       ((end&UINT32_C(0xe0000000))|UINT32_C(0x0d000000))-base-32u!=native_call.entry_bytes) return false;
    const uint16_t op=native_restart_half(d->load);
    if((op&0xff00u)!=(0xd000u|d->reg<<8) || native_word(native_restart_literal(d->load,op))!=d->routine) return false;
    for(unsigned i=0;i<3u;i++)
        if(native_restart_half(d->pr[i]-4u)!=(0x400bu|d->reg<<8) ||
           native_restart_half(d->pr[i]-2u)!=0x0009u) return false;
    return true;
}
#endif
static void __attribute__((noipa)) native_restart_bind(const struct kui_vmu_native_passive_exports *e,
    uint32_t dest,uint32_t bytes) {
    native_restart_row=NULL;native_restart_slot=0u;
    for(unsigned i=0;i<2u;i++)
        if(native_driver.image_bytes==kui_native_heap_restart_rows[i].bytes &&
           !memcmp(native_driver.image_sha256,kui_native_heap_restart_rows[i].sha256,32u))
            native_restart_row=&kui_native_heap_restart_rows[i];
    const struct kui_native_heap_restart_row *row=native_restart_row;
    const uint32_t init=native_heap.initializer;
    uint32_t slot,pr,pr2;
#if KUI_NATIVE_HEAP_RESTART_DIRECT
    /* The third return: a direct row's; every other row takes pr. */
    uint32_t pr3=0u;
#endif
#if KUI_NATIVE_HEAP_RESTART_CALLERS
    uint32_t pr4=0u,pr5=0u;
#endif
    if(row) {
        /* In RAM, before any patch: native_restart_init_ok; the data word
         * below the second slot holds 0CFDD000, whose low halfword is a load
         * of the slot; the call loads the slot into R1, then ADD #-32,R5,
         * SUB R4,R5, JSR @R1, ADD #32,R4 and returns to the row's address. */
        pr=row->pr;
        const uint16_t load=native_restart_half(pr-10u),data=native_restart_half(row->data);
        if(!native_restart_init_ok(row->startup_slot,row->slot) ||
           native_word(row->data)!=KUI_NATIVE_HEAP_RESTART_DATA ||
           (data&0xf000u)!=0xd000u || native_restart_literal(row->data,data)!=row->slot ||
           (load&0xff00u)!=0xd100u || native_restart_literal(pr-10u,load)!=row->slot ||
           native_restart_half(pr-8u)!=0x75e0u || native_restart_half(pr-6u)!=0x3548u ||
           native_restart_half(pr-4u)!=0x410bu || native_restart_half(pr-2u)!=0x7420u)
            native_report(9u,0x57u);
        slot=row->slot;pr2=pr;
    } else {
#if KUI_NATIVE_HEAP_RESTART_ROUTINE
        const struct kui_native_heap_routine_row *r=NULL;
        for(unsigned i=0;i<KUI_NATIVE_HEAP_ROUTINE_ROWS;i++)
            if(native_driver.image_bytes==kui_native_heap_routine_rows[i].bytes &&
               !memcmp(native_driver.image_sha256,kui_native_heap_routine_rows[i].sha256,32u))
                r=&kui_native_heap_routine_rows[i];
#if KUI_NATIVE_HEAP_RESTART_START
        const struct kui_native_heap_start_row *s=NULL;
        for(unsigned i=0;!r && i<KUI_NATIVE_HEAP_START_ROWS;i++)
            if(native_driver.image_bytes==kui_native_heap_start_rows[i].bytes &&
               !memcmp(native_driver.image_sha256,kui_native_heap_start_rows[i].sha256,32u))
                s=&kui_native_heap_start_rows[i];
#if KUI_NATIVE_HEAP_RESTART_CALL
        /* docs/cdda-f1-later-round-2-spec.md 3.5: a call row, for an image
         * with no routine row and no start row. */
        const struct kui_native_heap_call_row *c=NULL;
        for(unsigned i=0;!r && !s && i<KUI_NATIVE_HEAP_CALL_ROWS;i++)
            if(native_driver.image_bytes==kui_native_heap_call_rows[i].bytes &&
               !memcmp(native_driver.image_sha256,kui_native_heap_call_rows[i].sha256,32u))
                c=&kui_native_heap_call_rows[i];
#if KUI_NATIVE_HEAP_RESTART_DIRECT && !KUI_NATIVE_BURRRN && !KUI_NATIVE_PLASMA_E
        /* docs/cdda-f1-later-round-2b-spec.md 3.4: a direct row, last, for
         * an image with no UT row, routine row, start row or call row. */
        const struct kui_native_heap_direct_row *dr=NULL;
        for(unsigned i=0;!r && !s && !c && i<2u;i++)
            if(native_driver.image_bytes==kui_native_heap_direct_rows[i].bytes &&
               !memcmp(native_driver.image_sha256,kui_native_heap_direct_rows[i].sha256,32u))
                dr=&kui_native_heap_direct_rows[i];
        if(dr) {
            /* 0x5D: the direct row's proof. The startup slot, and the three
             * returns of the routine's callers. */
            if(!native_direct_ok(dr)) native_report(9u,0x5du);
            slot=dr->slot;pr=dr->pr[0];pr2=dr->pr[1];pr3=dr->pr[2];
        } else
#endif
        if(c) {
            /* 0x5C: the call row's proof. Both returns are the row's. */
            if(!native_call_ok(c)) native_report(9u,0x5cu);
            slot=c->slot;pr=pr2=c->pr;
        } else
#endif
        if(s) {
            /* 0x5B: the start row's proof. Both returns are the row's. */
            if(!native_start_ok(s)) native_report(9u,0x5bu);
            slot=s->startup_slot;pr=pr2=s->pr;
        } else
#endif
        {
        if(!r) return;
        /* 0x5A, so that the page tells the routine's proof from UT's. */
        if(!native_routine_ok(r)) native_report(9u,0x5au);
        slot=r->slot;pr=r->pr[0];pr2=r->pr[1];
#if KUI_NATIVE_HEAP_RESTART_CALLERS
        pr3=r->pr[2];pr4=r->pr[3];pr5=r->pr[4];
#endif
        }
#else
        return;
#endif
    }
    (void)pr2;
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
    k->slot=slot;k->pr=pr;
    k->begin_cell=native_heap.begin_cell;k->begin_copy_cell=native_heap.begin_copy_cell;
    k->resume=init+12u;k->allocate=native_heap.allocate;k->release=native_heap.release;
    k->count=0u;k->armed=0u;
#if KUI_NATIVE_HEAP_RESTART_ROUTINE
    k->pr2=pr2;
#endif
#if KUI_NATIVE_HEAP_RESTART_DIRECT
    /* The family word: the record's bytes cell for DIRECT32, else 0 (both
     * families' records carry one, so it is chosen by family). */
    k->bytes_cell=native_heap.family==KUI_VMU_NATIVE_HEAP_DIRECT32?native_heap.bytes_cell:0u;
    k->pr3=pr3?pr3:pr;
#endif
#if KUI_NATIVE_HEAP_RESTART_CALLERS
    k->pr4=pr4?pr4:pr;k->pr5=pr5?pr5:pr;
#endif
    native_restart_entry=d[2];native_restart_slot=slot;
}
/* After the release entry and the exits are patched: the handler's entry
 * into the second slot (for a routine row, the routine's word for the
 * initializer; for a start row, the startup slot, in place of the low heap
 * hook), as the release hook's entry is written; publish the line and read
 * it back through P2. */
static void __attribute__((noipa)) native_restart_install(void) {
    const uint32_t slot=native_restart_slot;
    if(!slot) return;
    *(volatile uint32_t *)NATIVE_RESTART_POINTER(slot)=native_restart_entry;
    native_publish(slot);
    if(native_word(slot|0x20000000u)!=native_restart_entry) native_report(9u,0x59u);
}
