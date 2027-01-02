/* SPDX-License-Identifier: GPL-3.0-only */
/* The game's Maple request list, used in place. Before the chip starts, each
 * request for the virtual card gets a slot number no device has. After it has
 * finished, the numbers are put back and the card's answers are written over
 * the chip's "no answer" marks; a real card in that slot is never asked, and
 * not seen. Every pass checks the whole list first; a list
 * that is not understood is left alone. */
#include "lean.h"
#define LAST UINT32_C(0x80000000)
#define NO_ANSWER UINT32_MAX
#define PARITY UINT32_C(0xffffff00)
#define CONTROLLER UINT32_C(0x20)
#define DECOY UINT32_C(0x10)        /* a fifth slot; controllers have two */
#define MAX_BYTES 0x3000u
#ifdef LEAN_HOST_TEST
extern uint8_t lean_host_ram[];
extern uint32_t lean_host_mdst;
#define RAM(p) ((volatile uint32_t *)(void *)(lean_host_ram+((p)-UINT32_C(0x0c000000))))
#define MDST lean_host_mdst
#define DROP_LINE(p) ((void)(p))
#else
#define RAM(p) ((volatile uint32_t *)((p)|UINT32_C(0xa0000000)))
#define MDST (*(volatile uint32_t *)UINT32_C(0xa05f6c18))
#define DROP_LINE(p) __asm__ volatile("ocbi @%0"::"r"((p)|UINT32_C(0x80000000)):"memory")
#endif
struct lean_list lean_list;
enum pass {CHECK,SEND,FINISH};

static bool ram(uint32_t p,uint32_t bytes) {
    return !(p&3u) && p>=UINT32_C(0x0c000000) && p<=UINT32_C(0x0d000000)-bytes;
}
/* CHECK and SEND return the number of requests for the card. */
static int walk(uint32_t start,enum pass pass,uint32_t slot,bool *controller) {
    uint32_t at=start;int count=0;
    for(;;) {
        if(at-start>=MAX_BYTES || !ram(at,140u+8u)) return -1;
        uint32_t control=*RAM(at);at+=4u;
        if((control&UINT32_C(0x700))==UINT32_C(0x700)) { /* NOP: one word */
            if(control&LAST) break;
            continue;
        }
        uint32_t words=control&255u,rx=*RAM(at),header_at=at+4u,header=*RAM(header_at);
        if((control&UINT32_C(0x700)) || header>>24!=words || (rx&31u) || !ram(rx,1024u) ||
           !ram(header_at,4u+words*4u)) return -1;
        uint32_t to=(header>>8)&255u;
        if(!((control>>16)&3u)) {
            if(to==CONTROLLER) {
                uint32_t reply=*RAM(rx);
                if(pass==FINISH && reply!=NO_ANSWER && reply!=PARITY) *controller=true;
            } else if(to==slot) {
                count++;
                if(pass==SEND) *RAM(header_at)=header^((slot^DECOY)<<8);
            } else if(pass==CHECK && to==DECOY) return -1;
        }
        at=header_at+4u+words*4u;
        if(control&LAST) break;
    }
    if(pass==CHECK) lean_list.bytes=at-start;
    return count;
}
int lean_before(uint32_t start) {
    lean_list.start=0u;
    int count=walk(start,CHECK,lean_card.protocol.address,NULL);
    if(count<0) return -1;
    if(count) (void)walk(start,SEND,lean_card.protocol.address,NULL);
    lean_list.start=start;lean_list.count=(uint32_t)count;
    return 0;
}
static void answer(uint32_t header_at,uint32_t rx,bool controller) {
    volatile uint32_t *reply=RAM(rx);
    if(!controller) return; /* an unplugged controller takes its card along */
    size_t bytes=0;
    const uint8_t *request=(const uint8_t *)(uintptr_t)RAM(header_at);
    if(lean_card.faulted) { /* as today: after a card fault every request fails */
        reply[1]=UINT32_C(0x08000000);
        reply[0]=UINT32_C(0x010000fb)|(uint32_t)lean_card.protocol.address<<16;
        bytes=8u;
    } else if(kui_vmu_emulation_handle(&lean_card.protocol,request,4u+4u*request[3],
        (uint8_t *)(uintptr_t)reply,1024u,&bytes)!=1) return;
    for(uint32_t i=0;i<bytes;i+=32u) DROP_LINE(rx+i);
}
int lean_after(void) {
    uint32_t start=lean_list.start,card=lean_card.protocol.address;
    if(!start || (MDST&1u)) return -1;
    lean_list.start=0u;
    bool controller=false;
    /* Nobody else may have changed the list while the chip worked on it. */
    if(walk(start,FINISH,DECOY,&controller)!=(int)lean_list.count) {
        lean_card.faulted=1u;return -1;
    }
    for(uint32_t at=start;at-start<lean_list.bytes;) {
        uint32_t control=*RAM(at);at+=4u;
        if(control&UINT32_C(0x700)) continue;
        uint32_t rx=*RAM(at),header_at=at+4u,header=*RAM(header_at),to=(header>>8)&255u;
        at=header_at+4u+(control&255u)*4u;
        if((control>>16)&3u) continue;
        if(to==DECOY) {
            *RAM(header_at)=header^((DECOY^card)<<8);
            answer(header_at,rx,controller);
        } else if(to==CONTROLLER) {
            uint32_t reply=*RAM(rx);
            if(reply!=NO_ANSWER && reply!=PARITY) {
                *RAM(rx)=reply|card<<16;DROP_LINE(rx);
            }
        }
    }
    return 0;
}
