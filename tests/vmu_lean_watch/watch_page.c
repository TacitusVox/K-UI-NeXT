/* SPDX-License-Identifier: GPL-3.0-only */
/* The one page to photograph. Counts and addresses only: no game data, no
 * ROM byte. */
#include "retail_display.c"
#include "watch.h"
#define R32(a) (*(volatile uint32_t *)UINT32_C(a))
static uint8_t shown;
static void three(const char *names,uint32_t a,uint32_t b,uint32_t c) {
    char out[48],*to=out;
    uint32_t value[3]={a,b,c};
    for(unsigned i=0u;i<3u;i++) {
        for(unsigned j=0u;j<6u;j++) *to++=*names++;
        *to++=' ';
        for(unsigned shift=32u;shift;) {
            shift-=4u;
            unsigned digit=value[i]>>shift&15u;
            *to++=(char)(digit<10u?'0'+digit:'A'-10+digit);
        }
        *to++=' ';
    }
    to[-1]=0;
    retail_display_line(out);
}
static uint32_t used,used_at;
static void pattern(uint32_t from,uint32_t to) {
    for(;from<to;from+=4u)
        if(*(volatile uint32_t *)UNCACHED(from)!=WATCH_PATTERN(from)) {
            if(!used++) used_at=from;
        }
}
extern const uint8_t _watch_code_end[] __asm__("__watch_code_end"),_watch_end[] __asm__("__watch_end");
extern uint32_t watch_stack_bottom[] __asm__("__watch_stack_bottom");
void watch_page(uint32_t from_rom) {
    if(shown) { /* the page's own jump was caught */
        row=438u;
        retail_display_line("LEFT BY WATCH");
        retail_display_pause(600u);
        watch_to_rom();
    }
    shown=1u;
    /* A stop at the ROM has switched both off and is itself the proof. */
    uint32_t kept=from_rom || (*(volatile uint16_t *)UINT32_C(0xff200008)==0x2cu &&
        R32(0xff200000)==UINT32_C(0xa05f6c00) && *(volatile uint16_t *)UINT32_C(0xff200014)==0x14u);
    watch_data_off();
    const struct watch_launch *l=&watch_launch;
    const struct watch_counts *w=&watch;
    uint32_t sum=0u,trigger=R32(0xa05f6c10),scan=R32(0xa05f80d8),seconds=watch_seconds()-watch_since;
    for(uint32_t at=WATCH_HOME;at<(uint32_t)(uintptr_t)_watch_code_end;at+=4u)
        sum=(sum<<1|sum>>31)+*(volatile uint32_t *)UNCACHED(at);
    pattern(WATCH_HOME-0xff4u,UINT32_C(0x8c0010f0));
    pattern(WATCH_DEAD_START,WATCH_HOME);
    pattern((uint32_t)(uintptr_t)_watch_end&~UINT32_C(0x20000000),l->lowest);
    unsigned free=0u;
    while(watch_stack_bottom[free]==UINT32_C(0xa5c35a3c)) free++;
    retail_display_restore(&l->display);
    row=86u;
    three("GAMECRSECONDSTOPS ",l->game_crc,seconds,w->stops);
    three("START HAND  LOST  ",w->starts,w->handed,w->lost);
    three("NOADDRLATE  UNSURE",w->no_address,w->late,w->unsure);
    three("MASK  AGAIN MOVED ",w->masked,w->again,w->moved);
    three("ODDLISLISTCHMOST  ",w->odd,w->changed,w->most);
    three("EMPTY ANNOUNNOBODY",w->empty,w->announced,w->nobody);
    three("ASKED CHANGEBACK  ",w->asked,w->readdressed,w->back);
    three("TIME1 TIME2 TIME3 ",(uint32_t)w->time[0][0]<<16|w->time[0][1],
        (uint32_t)w->time[1][0]<<16|w->time[1][1],(uint32_t)w->time[2][0]<<16|w->time[2][1]);
    /* KEPT: the unit still ours, code whole, no flood, unit was free: 1111 */
    three("REAL  WRITE KEPT  ",w->real,w->writes,
        kept<<12|(uint32_t)(sum==l->code_sum)<<8|(uint32_t)!w->flood<<4|(uint32_t)!w->in_use);
    three("ROMDIFUSED  USEDAT",l->rom_differs,used,used_at);
    three("LOWESTREFS  COPY  ",l->lowest,l->references,l->copy);
    three("MENU  TRIG  SCAN  ",(uint32_t)w->menu[0]<<24|(uint32_t)w->menu[1]<<16|
        (uint32_t)w->menu[2]<<8|w->menu[3],trigger,scan);
    three("ADDRATSTARATDONEAT",w->stop_at[0],w->stop_at[1],w->stop_at[2]);
    const uint32_t *o=(const uint32_t *)(const void *)w->order;
#define PAIR(i) (o[i]<<16|o[i]>>16)
    three("FIRST       SPARE ",PAIR(0),PAIR(1),free*4u);
    three("NEXT              ",PAIR(2),PAIR(3),PAIR(4));
    retail_display_line(from_rom?"WENT TO ROM - TAKE THE PHOTO NOW":"TAKE THE PHOTO NOW - 60 SECONDS");
    retail_display_pause(3600u);
    if(from_rom) {row=438u;retail_display_line("LEFT BY WATCH");retail_display_pause(600u);}
    watch_to_rom();
}
