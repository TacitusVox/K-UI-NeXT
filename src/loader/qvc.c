/* SPDX-License-Identifier: GPL-3.0-only */
/* QVC2, Sno-Cross US T40207N v1.000. Observations only. H[] is a
 * 64-word record in the reserved D9 header. Wait and clock callers
 * write disjoint fields. No allocation, I/O, signaling or timeout edits.
 *
 * 0 marker. 1/2 four-object calls at the site before/after SP filter
 * (session). 3 verified latest movie LBA. 4..8 request distribution
 * 1..25, 26..50, 51..99, 100, >100. The kernel bypasses this getter
 * for 0 and INFINITE. Each H[3] has one terminal bin in 9..22 or
 * 26..50, numbered at its return below. 26..50 replicate the full
 * QVC1 candidate class. 50 is a match, NOT a change. 51/52 count the
 * two event locations. 53/54 last matched media origin and PTS.
 * 56 clock stack, 57 clock and root pages. 59..63 are timing reads
 * >25 ms early, up to 25 ms early, on time to <333333 media units
 * late, [333333,800000) late and >=800000 late, respectively.
 * A timing read measures the decision point, not display scanout.
 */
#include <stdint.h>
typedef uint32_t u32;
#define GET(a) (*(const volatile u32 *)(uintptr_t)(a))
#define D9 0x8cf90000u
#define PROC 0x8c15e9ecu
#define CURRENT 0x8c155894u
#define H ((volatile u32 *)(D9+704))
/* Software walk of the current game's 32 MiB address slot only.
 * Verify the physical backing, then read the active process alias so dirty
 * user data is read with its own operand-cache color. Check all
 * subsequent word offsets, including the page extent, before use. */
static int valid(u32 p,u32 n) {
    return !(p&3u) && p-0x8c010000u<=D9-0x8c010000u-n;
}
static u32 __attribute__((noinline)) view(u32 v,u32 bytes) {
    if((v&3u) || v-0x10000u>=0x01ff0000u || (v&4095u)>4096u-bytes) return 0;
    u32 slot=GET(0x8c1558b8u);
    if(!valid(slot,2048))return 0;
    u32 blk=GET(slot+4*(v>>16));
    if(!valid(blk,76) || !(GET(blk)&32u))return 0;
    u32 page=GET(blk+12+4*((v>>12)&15));
    u32 p=0x80000000u|(page&0x1ffff000u);
    if(page!=((p&0x1fffffffu)|(v==0x1c5e2bcu?0x359u:0x17du)) ||
       p-0x8c010000u>D9-0x8c010000u-4096u)return 0;
    return 0x0c000000u+v;
}
/* Only the exact candidate class enters worker(). The return value is
 * a diagnostic bin, never the result of an API or a timeout. */
static u32 __attribute__((noinline)) worker(u32 clock,u32 event,u32 due) {
    u32 root=view(0x1c70bc0u,4);
    if(!root)return 26;
    u32 va=GET(root);
    if(!va)return 27;
    u32 o=view(va,0x25c);
    if(!o)return 28;
    if(GET(o)!=0x01bf5d68u)return 29;
    if(GET(o+4)!=va)return 30;
    if(GET(o+20)!=GET(clock+20))return 31;
    u32 pin=view(GET(o+0x70),32);
    if(!pin)return 32;
    if(GET(pin+28)!=0x73646976u)return 33;
    u32 stream=view(GET(pin+24),44);
    if(!stream)return 34;
    u32 m=view(GET(stream+40),100);
    if(!m)return 35;
    if(GET(m)!=0x01cb1584u)return 36;
    if(GET(m+76)!=GET(o+20))return 37;
    if(GET(m+80)!=GET(o+24))return 38;
    if(GET(m+84))return 39;
    if(GET(o+28))return 40;
    u32 a=view(GET(m+92),8),b=view(GET(m+96),8);
    if(a && GET(a+4)==event)++H[51];
    else if(b && GET(b+4)==event)++H[52];
    else if(!a && !b)return 41;
    else return 42;
    u32 surf=view(0x1c9b348u,0x84);
    if(!surf)return 43;
    if(GET(o+0x258)!=333333u)return 44;
    if(GET(o+0x1bcu)>2 || GET(o+0x1bc)!=GET(surf))return 45;
    if(GET(o+0x1c0)!=GET(surf+0x78) || !GET(surf+0x78))return 46;
    u32 pts=GET(o+0x98);
    if(GET(o+0x9c) || pts>787000055u)return 47;
    if(due<=pts || due-pts!=GET(o+24))return 48;
    if(H[50] && (H[53]!=due-pts || pts<H[54]))return 49;
    H[53]=due-pts;
    H[54]=pts;
    return 50;
}

static int movie(void){
    if(H[0]!=0x32435651u || GET(D9)!=0x4d454357u)return 0;
    u32 i=GET(D9+60);
    return GET(D9+56) && i<768 && GET(D9+0x3a000u+32*i+8)-521020u<8836u;
}
static int context(void) {
    u32 sr;
    __asm__ volatile("stc sr,%0":"=r"(sr));
    return !(sr&0x10000000u) && (GET(0xff000010u)&1u) && GET(0xff000008u)==0x8c1558a0u &&
        (GET(0xff000000u)&255u)==5u && GET(PROC+12)==0x0c000000u;
}

static u32 __attribute__((noinline)) classify(u32 sp,u32 req) {
    if(!context())return 9;
    u32 t=GET(CURRENT);
    if(!valid(t,324) || GET(t+16)!=PROC || !(GET(t+20)&32u) || GET(t+36)!=sp+0x128u)return 10;
    u32 top=GET(t+24);
    if(!valid(top,8) || GET(top+4)!=0x01e3875au)return 10;
    if(GET(sp+84)!=4 || GET(sp+88)!=sp+180 || GET(sp+92)!=0 ||
       GET(sp+96)!=req || GET(sp+100)!=0x01c5e2c4u)return 11;
    u32 code=view(0x1c5e2bcu,8);
    if(!code || GET(code)!=0x67c3e600u || GET(code+4)!=0x35ec400bu)return 12;
    u32 c=view(GET(sp+116),68);
    if(!c || GET(c)!=GET(t+60) || GET(c+8)!=GET(sp+180) ||
       GET(c+16)!=GET(sp+184) || GET(c+64)!=GET(sp+188))return 13;
    u32 now=GET(sp+148),due=GET(sp+156);
    if(GET(sp+152) || GET(sp+160) || !due)return req>=100?14:15;
    u32 queue=view(GET(c+52),104);
    if(!queue || !GET(queue+76) || GET(queue+100)!=GET(sp+192))return 16;
    u32 head=view(GET(queue+8),32);
    if(!head || GET(head+8)!=due || GET(head+12) || GET(head+28))return 17;
    u32 event=GET(head+24);
    if(!event || event==0xffffffffu)return 18;
    if(due<=now)return 19;
    if(due-now<=250000u)return 20;
    if(due-now>500000u)return 21;
    if(req>=100u)return 22;
    return worker(c,event,due);
}
void qvc_check(u32 sp,u32 req) {
    if(!movie())return;
    ++H[3];
    ++H[req<=25 ? 4 : req<=50 ? 5 : req<100 ? 6 : req==100 ? 7 : 8];
    ++H[classify(sp,req)];
}

/* First reference-clock read after the video decoder returns. Mirror the
 * guest's clock+40 value and the delta from clock+48, in 100 ns units.
 * No state is written to the clock, frame or return value. */
void qvc_tick(u32 tick,u32 clock,u32 sp) {
    if(!movie() || !context())return;
    if(GET(sp+44)!=0x01c03a74u || GET(sp+100)!=0x01cba2a4u)return;
    ++H[56];
    u32 c=view(clock,52), root=view(0x1c70bc0u,4);
    if(!c || GET(c)!=0x01bf3c5cu || GET(c+44) || !root)return;

    ++H[57];
    u32 va=GET(root),o=view(va,0x25c);
    if(!o || GET(o)!=0x01bf5d68u || GET(o+4)!=va || GET(o+20)!=clock+12 ||
       GET(o+28) || GET(o+0x9c))return;

    u32 pts=GET(o+0x98),delta=tick-GET(c+48);
    if(pts>787000055u || delta>2000u)return;
    u32 now=GET(c+40)+delta*10000u, due=GET(o+24)+pts;
    ++H[due>now?(due-now>250000u ? 59:60):now-due<333333u?61:now-due<800000u?62:63];
}
