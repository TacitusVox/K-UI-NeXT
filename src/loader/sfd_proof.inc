/* SPDX-License-Identifier: GPL-3.0-only */
/* Temporary Surfer US observation. One read-only sample per new movie
 * request. No writes to game memory, no system calls, no per-block work.
 * Like the host observer, decline unmapped or different CE layouts. */
struct sfd_window {uint32_t start,reads,span,seen,empty,late,minpcm,ds_seen,minds,low;
    uint32_t base_over,base_slow,over,slow;
    uint32_t first_ms,last_ms,prev_short,max_jump;
};
static struct sfd_window clips[3];
static uint32_t live,matched,counts,at_exit;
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
/* The per-clip saturated event bytes survive gaps between disc requests.
 * Reject stale ordinals, decreasing counts and nonzero future fields.
 * Retain the previous good copy if CE has torn the mappings down. */
static void sfd_latch(unsigned exiting) {
    uint32_t value=view_player(0x204abcu);
    unsigned n=value&255u;
    if(!n || n>4 || n<(counts&255u) || (n==1 && (value>>16)) ||
       (n==2 && (value>>24)))return;
    if((value&0xff00u)<(counts&0xff00u) || (value&0xff0000u)<(counts&0xff0000u) ||
       (value>>24)<(counts>>24))return;
    counts=value;
    if(exiting)at_exit=n;
}
/* Mirror the admitted DirectSound buffer distance in sample pairs.
 * These cursor snapshots are cached. Equality means a full circular
 * span per the CE getter. They cannot prove a hardware underrun. */
static void sfd_ring(struct sfd_window *w,uint32_t sound,unsigned movie) {
    uint32_t wrapper=view_player(sound+64u);
    if(!wrapper || wrapper>0x1fffff8u)return;
    uint32_t ds=view_player(wrapper+4u);
    if(!ds || ds>0x1ffff00u || view_player(ds)!=0x1c21240u ||
       view_player(ds+56u)!=65536u ||
       view_player(ds+132u)!=(movie==2?88200u:176400u))return;
    uint32_t r=view_player(ds+80u);
    if(!r || r>0x1ffff00u || view_player(r+24u)!=6144u || !view_player(r+40u))return;
    uint32_t wr=view_player(r+4u),rd=view_player(r+8u);
    if(wr>=6144u || rd>=6144u || ((wr|rd)&1u))return;
    uint32_t pairs=(wr>rd?wr-rd:6144u+wr-rd)>>1;
    if(!w->ds_seen++ || pairs<w->minds)w->minds=pairs;
    if(pairs<=(movie==2?220u:441u))w->low++;
}
static __attribute__((noinline)) void sfd_sample(uint32_t lba, uint32_t over, uint32_t slow) {
    unsigned movie;
    if(lba-354042u<3284u)movie=0;
    else if(lba-319579u<2349u)movie=1;
    else if(lba-321928u<27135u)movie=2;
    else return;
    if(view_physical(0x8c010000u,0x74c8u)!=0x8c1e1800u ||
       view_physical(0x8c1e1800u,0x304u)!=4096u)return;
    uint32_t tick=view_physical(0x8c1e1800u,0x88u);
    struct sfd_window *w=clips+movie;
    if(!w->reads++) {
        w->start=tick;
        w->base_over=over;
        w->base_slow=slow;
    }
    w->over=over-w->base_over;
    w->slow=slow-w->base_slow;
    w->span=tick-w->start;
    if(view_player(0x1ff868u+0x40u)!=4u)return;
    uint32_t driver=view_player(0x1ff868u+0x33f0u);
    if(!driver || driver>0x1ffff00u || view_player(driver+56u)!=60u)return;
    uint32_t sound=view_player(driver+12u);
    if(!sound || sound>0x1ffff00u || view_player(sound+48u)!=16384u ||
       view_player(sound+12u)!=(movie==2?22050u:44100u))return;
    uint32_t ready=view_player(sound+60u);
    if(ready>16384)return;
    if(!w->seen++ || ready<w->minpcm)w->minpcm=ready;
    if(!ready)w->empty++;
    if(view_player(0x1ff868u+0x2f2cu))w->late++;
    live++;
    if(view_player(0x1ff868u+0x92cu)==2 && view_player(driver+72u)==(movie==2?2240u:4416u))
    {
        matched++;
        sfd_latch(0);
        sfd_ring(w,sound,movie);
        /* Time of detection at a movie request. A shortfall may have
         * happened anywhere since the previous valid observation. */
        if((counts&255u)==movie+1u) {
            unsigned n=(counts>>(8u*(movie+1u)))&255u;
            if(n>w->prev_short) {
                if(!w->prev_short)w->first_ms=w->span;
                w->last_ms=w->span;
                if(n-w->prev_short>w->max_jump)w->max_jump=n-w->prev_short;
                w->prev_short=n;
            }
        }
    }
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
    if(st==1 && matched && slot && SFD_TEST_READ(0x8cfbc004u)==0x53464431u)
        sfd_latch(1);
    s->binding[4]=counts;
    s->report_labels[3]=(uint32_t)(uintptr_t)"SHORT MAT KRO INTRO RUN EXIT";
    s->playback[3]=counts&255u;s->playback[4]=at_exit;
    static const char titles[3][39]={
       "MATTEL N MINPCM MINDS LOW10 LATE",
       "KROME N MINPCM MINDS LOW10 LATE",
       "INTRO N MINPCM MINDS LOW10 LATE"};
    for(unsigned i=0;i<3;i++) {
        uint32_t *row=i==0?s->context:i==1?s->buffer:s->cursor;
        s->report_labels[i==0?2:i+3]=(uint32_t)(uintptr_t)titles[i];
        struct sfd_window *w=clips+i;
        s->playback[i]=(counts&255u)>i?(counts>>(8*(i+1)))&255u:0xffffffffu;
        row[0]=w->seen;row[1]=w->seen?w->minpcm:0xffffffffu;
        row[2]=w->ds_seen?w->minds:0xffffffffu;
        row[3]=w->ds_seen?w->low:0xffffffffu;row[4]=w->late;
    }
}

/* Extra rows for the existing terminal save. No additional SD writes.
 * Keep original CD music rows and gate final latch exactly as on screen. */
void kui_sfd_export(unsigned i,uint32_t *v) {
    if(i==3u) {
        uint32_t slot=SFD_TEST_READ(0x8c008338u);
        uint32_t st=SFD_TEST_READ(0x8cfbcc80u);
        if(st==1 && matched && slot && SFD_TEST_READ(0x8cfbc004u)==0x53464431u)
            sfd_latch(1);
        v[0]=st; v[1]=live; v[2]=matched; v[3]=counts; v[4]=at_exit;
    } else if(i<3u) {
        const struct sfd_window *w=clips+i;
        v[0]=w->seen;
        v[1]=w->seen?w->minpcm:0xffffffffu;
        v[2]=w->ds_seen?w->minds:0xffffffffu;
        v[3]=w->ds_seen?w->low:0xffffffffu;
        v[4]=w->late;
        v[5]=w->span;
        v[6]=w->prev_short;
        v[7]=w->prev_short?w->first_ms:0xffffffffu;
        v[8]=w->prev_short?w->last_ms:0xffffffffu;
        v[9]=w->max_jump;
        v[10]=w->over;
        v[11]=w->slow;
    }
}
