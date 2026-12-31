/* SPDX-License-Identifier: GPL-3.0-only */
/* Sno-Cross US T40207N v1.000. No dynamic code search, event fabrication,
 * register writes outside this wait, heap, logging calls, or external ABI. */
#include <stdint.h>
typedef uint32_t u32;
#define GET(a) (*(const volatile u32 *)(uintptr_t)(a))
#define D9 0x8cf90000u
#define PROC 0x8c15e9ecu
#define CURRENT 0x8c155894u
struct log {
    u32 magic, calls, movie, context, site, clock, queued, worker, frame, changed;
    u32 origin, last_pts, repeats, subtracted, last_budget, last_result, first_ms,last_ms;
};
#define LOG ((volatile struct log *)(D9+704))
_Static_assert(sizeof(struct log)<=192, "overlap");

/* Software walk of the current game's 32 MiB address slot only.
 * Verify the physical backing, then read the active process alias so dirty
 * user data is read with its own operand-cache color. Check all
 * subsequent word offsets, including the page extent, before use. */
static int valid(u32 p,u32 n) {
    return !(p&3u) && p>=0x8c010000u && p<=D9-n;
}
static u32 __attribute__((noinline)) view(u32 v,u32 bytes) {
    if((v&3u) || v<0x10000u || v>=0x02000000u || (v&4095u)>4096u-bytes) return 0;
    u32 slot=GET(0x8c1558b8u);
    if(!valid(slot,2048))return 0;
    u32 blk=GET(slot+4*(v>>16));
    if(!valid(blk,76) || !(GET(blk)&32u))return 0;
    u32 page=GET(blk+12+4*((v>>12)&15));
    u32 p=0x80000000u|(page&0x1ffff000u);
    if((page&0xfffffc00u)!=(p&0x1fffffffu) ||
       (page&1023u)!=(v==0x1c5e2bcu?0x359u:0x17du) || !valid(p,4096))return 0;
    return 0x0c000000u+v;
}
/* Resolve the object published by the decoder and follow its video pin.
 * AMStream moves the pending event from +92 to +96 at registration.
 * The first wake can precede the worker's own WaitForSingleObject. */
static u32 __attribute__((noinline)) worker_frame(u32 clock,u32 event) {
    u32 root=view(0x1c70bc0u,4);
    if(!root)return 0;
    u32 va=GET(root),o=view(va,0x25c);
    if(!o || GET(o)!=0x01bf5d68u || GET(o+4)!=va || GET(o+20)!=GET(clock+20))return 0;
    u32 pin=view(GET(o+0x70),32);
    if(!pin || GET(pin+28)!=0x73646976u)return 0;
    u32 stream=view(GET(pin+24),44);
    if(!stream)return 0;
    u32 m=view(GET(stream+40),100);
    if(!m || GET(m)!=0x01cb1584u || GET(m+76)!=GET(o+20) ||
       GET(m+80)!=GET(o+24) || GET(m+84) || GET(o+28))return 0;
    for(u32 i=92;i<=96;i+=4) {
        u32 e=view(GET(m+i),8);
        if(e && GET(e+4)==event)return o;
    }
    return 0;
}

u32 qvc_check(u32 sp,u32 req) {
    if(LOG->magic!=0x31435651u || GET(D9)!=0x4d454357u)return 0;
    ++LOG->calls;
    u32 i=GET(D9+60);
    if(!GET(D9+56) || i>=768 || GET(D9+0x3a000u+32*i+8)-521020u>=8836u)return 0;
    ++LOG->movie;
    u32 sr;
    __asm__ volatile("stc sr,%0":"=r"(sr));
    if((sr&0x10000000u) || !(GET(0xff000010u)&1u) || GET(0xff000008u)!=0x8c1558a0u || (GET(0xff000000u)&255u)!=5u ||
       GET(PROC+12)!=0x0c000000u)return 0;
    u32 t=GET(CURRENT);
    if(!valid(t,324) || GET(t+16)!=PROC || !(GET(t+20)&32u) || GET(t+36)!=sp+0x128u)return 0;
    u32 top=GET(t+24);
    if(!valid(top,8) || GET(top+4)!=0x01e3875au)return 0;
    ++LOG->context;
    /* These are the kernel caller's own live stack words. Use the same
     * virtual alias as the caller. All are on the active SP page. */
    if(GET(sp+84)!=4 || GET(sp+88)!=sp+180 || GET(sp+92)!=0 ||
       GET(sp+96)!=req || GET(sp+100)!=0x01c5e2c4u)return 0;
    u32 code=view(0x1c5e2bcu,8);
    if(!code || GET(code)!=0x67c3e600u || GET(code+4)!=0x35ec400bu)return 0;
    ++LOG->site;
    u32 c=view(GET(sp+116),68);
    if(!c || GET(c)!=GET(t+60) || GET(c+8)!=GET(sp+180) ||
       GET(c+16)!=GET(sp+184) || GET(c+64)!=GET(sp+188))return 0;
    ++LOG->clock;
    u32 now=GET(sp+148),due=GET(sp+156);
    if(GET(sp+152) || GET(sp+160) || due<=now || due-now<=250000u || due-now>500000u)return 0;
    u32 queue=view(GET(c+52),104);
    if(!queue || !GET(queue+76) || GET(queue+100)!=GET(sp+192))return 0;
    u32 head=view(GET(queue+8),32);
    if(!head || GET(head+8)!=due || GET(head+12) || GET(head+28))return 0;
    u32 event=GET(head+24);
    if(!event || event==0xffffffffu)return 0;
    ++LOG->queued;
    u32 o=worker_frame(c,event);
    if(!o)return 0;
    ++LOG->worker;
    u32 surf=view(0x1c9b348u,0x84);
    if(!surf || GET(o+0x258)!=333333u || GET(o+0x1bcu)>2 ||
       GET(o+0x1bc)!=GET(surf) || GET(o+0x1c0)!=GET(surf+0x78) ||
       !GET(surf+0x78) || GET(o+0x9c))return 0;
    ++LOG->frame;
    u32 pts=GET(o+0x98);
    if(pts>787000055u || due<=pts || due-pts!=GET(o+24) || (LOG->changed &&
        (LOG->origin!=due-pts || pts<LOG->last_pts)))return 0;
    u32 v=req>25?req-25:1;
    if(!LOG->changed) {
        LOG->origin=due-pts;
        LOG->first_ms=GET(0x8c155888);
    } else if(pts==LOG->last_pts)++LOG->repeats;
    LOG->last_pts=pts;
    LOG->last_ms=GET(0x8c155888);
    LOG->last_budget=req;
    LOG->last_result=v;
    LOG->subtracted+=req-v;
    ++LOG->changed;
    return v;
}
