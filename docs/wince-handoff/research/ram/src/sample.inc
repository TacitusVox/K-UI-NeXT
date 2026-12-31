// SPDX-License-Identifier: GPL-3.0-or-later
// Passive RAM snapshots in Flycast fca27f0. No writes to emulated memory.
#include "hw/sh4/sh4_mem.h"
#include "hw/gdrom/gdromv3.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
namespace {
u32 readCeWord(u32 offs) {
    u32 v;
    std::memcpy(&v,&mem_b[offs],4);
    return v;
}
static void ceMeter() {
    static FILE* out=nullptr;
    static u64 next=0,prev=0;
    static u32 previousFree=~0u,previousState=~0u;
    static u32 const kd=std::strtoul(std::getenv("RAM_KD")?std::getenv("RAM_KD"):"0",nullptr,0);
    if(kd!=0x1b1800 && kd!=0x1c5800)return;
    u64 now=sh4_sched_now64();
    // Update on every observed change in page count or audio status, and
    // periodically during steady intervals. Gate on an initialized CE kernel.
    if(readCeWord(kd+0x304)!=4096 || readCeWord(kd+0x300)!=kd+0x8c008ee0 ||
       readCeWord(kd+0x334)!=kd+0x8c000000 || readCeWord(0x174c8)!=kd+0x8c000000)return;
    const u32 f=readCeWord(kd+0x310), total=readCeWord(kd+0x32c);
    if(total<2500 || total>4096 || f>total) return;
    u32 audio=cdda.status;
    if(now<next && f==previousFree && audio==previousState)return;
    if(!out) {
        out=std::fopen("meter.csv","w");
        if(!out)std::abort();
        std::fprintf(out,"cycles,tick,total,free,kmin,top,ramfree,thread,proc,cd,cd_fad,cd_first,cd_end\n");
    }
    const u32 hdr=readCeWord(kd+0x330)&0xffffff;
    if(hdr<0x10000 || hdr>=0x300000)return;
    std::fprintf(out,"%llu,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",
        (unsigned long long)now,readCeWord(kd+0x88),total,f,readCeWord(kd+0x364),
        readCeWord(hdr+28),readCeWord(hdr+24),readCeWord(kd+8),readCeWord(kd+0x90),
        audio,cdda.CurrAddr.FAD,cdda.StartAddr.FAD,cdda.EndAddr.FAD);
    if(now>=prev+100000000){ std::fflush(out);prev=now; }
    previousFree=f;previousState=audio;next=now+1000000;
}
}
