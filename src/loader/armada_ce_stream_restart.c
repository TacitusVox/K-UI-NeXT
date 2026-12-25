/* SPDX-License-Identifier: GPL-3.0-only */
#include "kui/armada_ce_stream_restart.h"
#include "kui/armada_ce_stream_native.h"

#if !defined(KUI_ARMADA_CE_STREAM) || KUI_ARMADA_CE_STREAM != 1 || !defined(KUI_RETAIL_CE) || \
    KUI_ARMADA_CE_STREAM_RESTART != 1
#error "The sound restart belongs only to the CD music stream that asks for it"
#endif
#if defined(KUI_WINCE_CDDA_WORMS) && KUI_WINCE_CDDA_WORMS == 1
#include "kui/wince_cdda_worms_dlls.h"
/* DSOUND and SNDCORE of Worms Armageddon's group. SNDCORE's user count and
 * its sound memory object are words of its own data, whose places are the
 * selected kernel's build's; the object's method 4 frees one piece. DSOUND's
 * device keeps that object, its 16 voice buffers and the head of its buffers'
 * list. */
#define CORE_COUNT ((uint32_t)KUI_WORMS_CE_SNDCORE_USERS_RVA)
#define CORE_MEMORY ((uint32_t)KUI_WORMS_CE_SNDCORE_MEMORY_RVA)
#define CORE_MEMORY_TABLE ((uint32_t)KUI_WORMS_CE_SNDCORE_MEMORY_TABLE_RVA)
#define CORE_MEMORY_FREE ((uint32_t)KUI_WORMS_CE_SNDCORE_MEMORY_FREE_RVA)
#define DEVICE_BUFFERS 20u
#define DEVICE_VOICES 120u
#define DEVICE_MEMORY 212u
#else
#error "The sound restart needs the selected group's DSOUND and SNDCORE layout"
#endif
#define DEVICE_REFERENCES 8u
#define BUFFER_NEXT 8u
#define MEMORY_LOCK 8u
#define MEMORY_FIRST 28u
#define PIECE_NEXT 16u
#define METHODS 11u
#define VOICES 16u
/* More pieces than the 2 MiB of sound memory holds in any set seen (24):
 * a list that is longer is not followed further. */
#define PIECES_MAX 512u
#define PIECE_UNREADABLE 1u

#if !defined(KUI_ARMADA_CE_STREAM_RESTART_TEST)
#define KUI_ARMADA_CE_STREAM_RESTART_TEST 0
#endif

static struct {
    uint32_t slot,device,buffer,memory,count,references,original;
    uint32_t free_piece,add_ref,release,enter,leave;
    uint32_t voice[VOICES]; /* The device's own pieces, for its whole life. */
    uint32_t table; /* Where the game's threads find the copy. */
    uint32_t installed;
    struct kui_armada_ce_stream_restart_counts counts;
} restart;

static uint32_t word(uint32_t address) {
#if KUI_ARMADA_CE_STREAM_RESTART_TEST
    extern uint32_t kui_armada_ce_stream_restart_test_word(uint32_t);
    return kui_armada_ce_stream_restart_test_word(address);
#else
    return *(volatile const uint32_t *)(uintptr_t)address;
#endif
}
static void device_word(uint32_t value) {
#if KUI_ARMADA_CE_STREAM_RESTART_TEST
    extern void kui_armada_ce_stream_restart_test_store(uint32_t,uint32_t);
    kui_armada_ce_stream_restart_test_store(restart.device,value);
#else
    *(volatile uint32_t *)(uintptr_t)restart.device=value;
#endif
}
static uint32_t call(uint32_t target,uint32_t a0,uint32_t a1) {
    uint32_t args[8]={a0,a1,0,0,0,0,0,0};
    return kui_armada_ce_excerpt_ce_call(target,args);
}
static void publish(void) { __asm__ __volatile__("" : : : "memory"); }
/* The game's pointers name its current slot or its own; the second form is
 * the same memory for every thread of the process. */
static bool pointer(uint32_t *address) {
    uint32_t value=*address,slot=value&0xfe000000u;
    if(value<0x10000u || value>=0x80000000u || (value&3u) ||
       (slot && slot!=restart.slot)) return false;
    *address=value|restart.slot;return true;
}
static bool read_pointer(uint32_t address,uint32_t *out) {
    *out=word(address);return pointer(out);
}
static bool own_piece(uint32_t piece) {
    for(unsigned i=0;i<VOICES;i++) if(restart.voice[i]==piece) return true;
    return false;
}
/* The first used piece of sound memory that is not the device's own; zero
 * when there is none. */
static uint32_t abandoned_piece(void) {
    uint32_t piece=word(restart.memory+MEMORY_FIRST);
    for(unsigned n=0;piece;n++) {
        if(n==PIECES_MAX || !pointer(&piece)) return PIECE_UNREADABLE;
        if(!word(piece) && !own_piece(piece)) return piece;
        piece=word(piece+PIECE_NEXT);
    }
    return 0;
}
/* Nothing but the player keeps the device, and nothing but the device keeps
 * SNDCORE. A buffer of the game that is being released gives the device up
 * first and its sound memory after; it leaves the device's list last. */
static bool player_alone(void) {
    if(word(restart.device+DEVICE_REFERENCES)!=restart.references ||
       word(restart.count)!=1u) return false;
    uint32_t buffer=word(restart.device+DEVICE_BUFFERS);
    if(!restart.buffer) return !buffer;
    return pointer(&buffer) && buffer==restart.buffer && !word(buffer+BUFFER_NEXT);
}
static void reclaim(void) {
    if(!restart.installed || !player_alone()) return;
    /* The memory's own lock, which its method takes again on this thread: a
     * user that opens meanwhile waits for its first piece until the last
     * abandoned one is free. */
    (void)call(restart.enter,restart.memory+MEMORY_LOCK,0);
    uint32_t freed=0,piece=0;
    if(player_alone()) {
        while(freed<PIECES_MAX && (piece=abandoned_piece())>PIECE_UNREADABLE) {
            (void)call(restart.free_piece,restart.memory,piece);
            ++freed;
        }
    }
    if(piece==PIECE_UNREADABLE) ++restart.counts.refused;
    if(freed) {++restart.counts.restarts;restart.counts.pieces+=freed;}
    (void)call(restart.leave,restart.memory+MEMORY_LOCK,0);
}
/* The game's threads come here through the device's table and its bridges, in
 * kernel mode on their own stacks (kui_armada_ce_stream_native_table). */
static uint32_t add_ref(uint32_t device) {
    reclaim();
    return call(restart.add_ref,device,0);
}
static uint32_t release(uint32_t device) {
    uint32_t references=call(restart.release,device,0);
    /* Zero cannot happen while the player holds the device; the object would
     * be gone. */
    if(references) reclaim();
    return references;
}
bool kui_armada_ce_stream_restart_install(
        const struct kui_armada_ce_excerpt_binding *binding,uint32_t sndcore_base,
        struct kui_armada_ce_stream_native *native) {
    if(restart.installed || !binding || !sndcore_base || !native) return false;
    uint32_t value,method[METHODS];
    restart.slot=binding->owner_slot;restart.device=binding->device;
    uint32_t core=restart.slot|(sndcore_base&0x01ffffffu);
    restart.count=core+CORE_COUNT;
    if(!read_pointer(restart.device+DEVICE_MEMORY,&restart.memory) ||
       !read_pointer(core+CORE_MEMORY,&value) || value!=restart.memory ||
       !read_pointer(restart.memory,&value) || value!=core+CORE_MEMORY_TABLE ||
       !read_pointer(value+16u,&restart.free_piece) || restart.free_piece!=core+CORE_MEMORY_FREE ||
       !word(restart.count) || word(restart.count)>0xffffu) return false;
    for(unsigned i=0;i<VOICES;i++)
        if(!read_pointer(restart.device+DEVICE_VOICES+4u*i,&value) ||
           !read_pointer(value,&restart.voice[i])) return false;
    unsigned found=0;
    uint32_t piece=word(restart.memory+MEMORY_FIRST);
    for(unsigned n=0;piece;n++) {
        if(n==PIECES_MAX || !pointer(&piece)) return false;
        if(!word(piece) && own_piece(piece)) ++found;
        piece=word(piece+PIECE_NEXT);
    }
    if(found!=VOICES) return false;
    for(unsigned i=0;i<METHODS;i++) method[i]=word(binding->device_vtable+4u*i);
    restart.add_ref=method[1];restart.release=method[2];
    restart.original=word(restart.device);value=restart.original;
    if(!pointer(&value) || value!=binding->device_vtable ||
       !pointer(&restart.add_ref) || restart.add_ref!=binding->add_ref ||
       !pointer(&restart.release) || restart.release!=binding->device_release) return false;
    restart.enter=binding->enter_cs;restart.leave=binding->leave_cs;
    method[1]=(uint32_t)(uintptr_t)add_ref;
    method[2]=(uint32_t)(uintptr_t)release;
    if(!kui_armada_ce_stream_native_table(native,NULL,method,METHODS,&restart.table)) return false;
    restart.references=1u;restart.buffer=0;
    publish();restart.installed=1u;publish();
    device_word(restart.table);
    return true;
}
void kui_armada_ce_stream_restart_buffer(uint32_t buffer) {
    if(!restart.installed || !pointer(&buffer)) return;
    /* Neither value alone matches the device while the other is old. */
    restart.buffer=buffer;publish();restart.references=2u;publish();
}
void kui_armada_ce_stream_restart_visit(void) { reclaim(); }
uint32_t kui_armada_ce_stream_restart_table(void) {
    return restart.installed?restart.table:0u;
}
uint32_t kui_armada_ce_stream_restart_original(void) {
    return restart.installed?restart.original:0u;
}
void kui_armada_ce_stream_restart_counts(struct kui_armada_ce_stream_restart_counts *out) {
    if(!out) return;
    out->restarts=restart.counts.restarts;out->pieces=restart.counts.pieces;
    out->refused=restart.counts.refused;
}
