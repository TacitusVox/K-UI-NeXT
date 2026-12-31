/* SPDX-License-Identifier: GPL-3.0-only */
/* Temporary Surfer US observation. One read-only sample per new movie
 * request. No writes to game memory, no system calls, no per-block work.
 * Like the host observer, decline unmapped or different CE layouts. */
struct sfd_window {uint32_t start,reads,span,seen,empty,late;};
static struct sfd_window clips[3];
static uint32_t live,matched;
#ifndef SFD_TEST_READ
#define SFD_TEST_READ(a) (*(volatile const uint32_t *)(uintptr_t)(a))
#endif
static uint32_t view_physical(uint32_t base,uint32_t off) {
    if(base<0x8c010000u || base>0x8cf8fffcu || off>0x8cf8fffcu-base || ((base|off)&3u))
        return 0;
    return SFD_TEST_READ(base+off);
}
static uint32_t view_player(uint32_t va) {
    if(va>=0x2000000u || (va&3u))return 0;
    uint32_t slots=view_physical(0x8c1e1800u,0xbcu);
    uint32_t group=view_physical(slots,(va>>16)*4);
    uint32_t desc=view_physical(group,12+((va>>12)&15u)*4);
    if((desc&0x1f000001u)!=0x0c000001u)return 0;
    return view_physical(0x8c000000u|(desc&0xfff000u),va&4095u);
}
static __attribute__((noinline)) void sfd_sample(uint32_t lba) {
    unsigned movie;
    if(lba-354042u<3284u)movie=0;
    else if(lba-319579u<2349u)movie=1;
    else if(lba-321928u<27135u)movie=2;
    else return;
    if(view_physical(0x8c010000u,0x74c8u)!=0x8c1e1800u ||
       view_physical(0x8c1e1800u,0x304u)!=4096u)return;
    uint32_t tick=view_physical(0x8c1e1800u,0x88u);
    struct sfd_window *w=clips+movie;
    if(!w->reads++)w->start=tick;
    w->span=tick-w->start;
    if(view_player(0x1ff868u+0x40u)!=4u)return;
    uint32_t driver=view_player(0x1ff868u+0x33f0u);
    if(!driver || driver>0x1ffff00u || view_player(driver+56u)!=60u)return;
    uint32_t sound=view_player(driver+12u);
    if(!sound || sound>0x1ffff00u || view_player(sound+48u)!=16384u ||
       view_player(sound+12u)!=(movie==2?22050u:44100u))return;
    uint32_t ready=view_player(sound+60u);
    if(ready>16384)return;
    w->seen++;
    if(!ready)w->empty++;
    if(view_player(0x1ff868u+0x2f2cu))w->late++;
    live++;
    if(view_player(0x1ff868u+0x92cu)==2 && view_player(driver+72u)==(movie==2?2240u:4416u))
        matched++;
}
/* Called on game return only, after the original report has been handled.
 * Keep the original save verdict, sound status and fault row. */
void kui_sfd_result(struct kui_armada_ce_excerpt_entry_snapshot *s) {
    const uint32_t slot=SFD_TEST_READ(0x8c008338u);
    const uint32_t st=SFD_TEST_READ(0x8cfbcc80u);
    const char *label="SFD NOT ARMED";
    if(slot && SFD_TEST_READ(0x8cfbc004u)==0x53464431u) {
        if(st==1)label=matched?"SFD LIVE":"SFD INSTALLED";
        else if(st==2)label="SFD DECLINED";
        else if(st==0)label="SFD NO LOAD";
        else label="SFD FAILED";
    }
    s->report_labels[0]=(uint32_t)(uintptr_t)label;
    s->binding[0]=slot;s->binding[1]=st;s->binding[2]=live;s->binding[3]=matched;
    s->binding[4]=SFD_TEST_READ(0x8cfbc004u);
    static const char titles[3][38]={
       "MATTEL REQ SPANMS SEEN EMPTY LATE",
       "KROME REQ SPANMS SEEN EMPTY LATE",
       "INTRO REQ SPANMS SEEN EMPTY LATE"};
    for(unsigned i=0;i<3;i++) {
        uint32_t *row=i==0?s->context:i==1?s->buffer:s->cursor;
        s->report_labels[i==0?2:i+3]=(uint32_t)(uintptr_t)titles[i];
        struct sfd_window *w=clips+i;
        row[0]=w->reads;row[1]=w->span;row[2]=w->seen;row[3]=w->empty;row[4]=w->late;
    }
}
