/* SPDX-License-Identifier: GPL-3.0-only */
#include "kui/ui_rate.h"
#include <assert.h>
#include <stdio.h>

/* Simulate the UI loop: ~40 ms per iteration (33 ms sleep plus the loop's own
 * work), redraw when the predicate says so, and record when each draw happened
 * so a test can count draws inside any window of the run. */
static uint64_t draw_at[4096];
static unsigned n_draws;
static void run(unsigned seconds, bool busy, unsigned hz_at(uint64_t)) {
    uint64_t last = 0;
    bool was_busy = false;
    n_draws = 0;
    for(uint64_t t = 1000; t < 1000 + seconds * 1000ull; t += 40) {
        if(kui_ui_redraw_due(busy, was_busy, hz_at(t), t, last)) {
            assert(n_draws < 4096);
            draw_at[n_draws++] = t; last = t;
        }
        was_busy = busy;
    }
}
/* Draws in the [from_s, to_s) seconds of the run. */
static unsigned draws_in(unsigned from_s, unsigned to_s) {
    unsigned n = 0;
    for(unsigned i = 0; i < n_draws; ++i)
        if(draw_at[i] >= 1000 + from_s * 1000ull && draw_at[i] < 1000 + to_s * 1000ull) ++n;
    return n;
}
static unsigned four(uint64_t t) { (void)t; return 4; }
static unsigned zero(uint64_t t) { (void)t; return 0; }
static unsigned full(uint64_t t) { (void)t; return KUI_OPT_UI_FULL; }
/* The bench's sequence: full for 10 s, then 8, then 2, then 0, then full again. */
static unsigned bench_sweep(uint64_t t) {
    uint64_t s = (t - 1000) / 1000;
    return s < 10 ? KUI_OPT_UI_FULL : s < 20 ? 8 : s < 30 ? 2 : s < 40 ? 0 : KUI_OPT_UI_FULL;
}
static void games_idle_cadence(void) {
    assert(kui_ui_poll_delay(true,false)==8);
    assert(kui_ui_poll_delay(true,true)==33);
    assert(kui_ui_poll_delay(false,false)==33);
    assert(kui_ui_poll_delay(false,true)==33);
    assert(kui_ui_games_redraw_due(true,false,false,0,false,5000,0));
    assert(!kui_ui_games_redraw_due(true,false,false,0,false,5008,5000));
    assert(!kui_ui_games_redraw_due(true,false,false,0,false,5032,5000));
    assert(kui_ui_games_redraw_due(true,false,false,0,false,5033,5000));
    /* Input and a freshly published list/detail do not wait for the cadence. */
    assert(kui_ui_games_redraw_due(true,false,false,0,true,5008,5000));
    assert(kui_ui_games_redraw_due(true,false,true,0,false,5008,5000));
    /* Faster Games input never overrides busy caps, including a held button. */
    assert(!kui_ui_games_redraw_due(true,true,true,0,true,6000,5000));
    assert(!kui_ui_games_redraw_due(true,true,true,2,true,5499,5000));
    assert(kui_ui_games_redraw_due(true,true,true,2,true,5500,5000));
    assert(kui_ui_games_redraw_due(true,true,false,0,false,5008,5000));
    assert(kui_ui_games_redraw_due(false,false,false,0,false,5008,5000));
    uint64_t last=0;unsigned polls=0,draws=0;
    for(uint64_t t=1000;t<2000;t+=kui_ui_poll_delay(true,false)) {
        ++polls;
        if(kui_ui_games_redraw_due(true,false,false,0,false,t,last)) {
            if(last) assert(t-last>=33u);
            last=t;++draws;
        }
    }
    assert(polls==125 && draws==25); /* Controls poll independently of redraws. */
}

static void all_menu_input_latency(void) {
    assert(kui_ui_menu_poll_delay(false)==8u);
    assert(kui_ui_menu_poll_delay(true)==33u);
    assert(kui_ui_menu_wait_ms(false,false)==8u);
    assert(kui_ui_menu_wait_ms(false,true)==0u);
    assert(kui_ui_menu_wait_ms(true,false)==33u);
    assert(kui_ui_menu_wait_ms(true,true)==33u);
    /* The first press, a direction change, and a completed list all repaint
     * immediately, even one millisecond after the preceding frame. */
    assert(kui_ui_menu_redraw_due(false,false,0,true,5001,5000));
    assert(kui_ui_menu_redraw_due(false,false,2,true,5001,5000));
    assert(kui_ui_menu_redraw_due(false,true,0,false,5001,5000));
    assert(kui_ui_menu_redraw_due(false,false,0,false,5000,0));
    assert(!kui_ui_menu_redraw_due(false,false,0,false,5032,5000));
    assert(kui_ui_menu_redraw_due(false,false,0,false,5033,5000));
    /* Interactive polling is not permission to defeat a running benchmark's
     * quiet screen or a disc operation's capped redraw rate. */
    assert(!kui_ui_menu_redraw_due(true,true,0,true,6000,5000));
    assert(!kui_ui_menu_redraw_due(true,true,2,true,5499,5000));
    assert(kui_ui_menu_redraw_due(true,true,2,true,5500,5000));
    assert(kui_ui_menu_redraw_due(true,false,0,false,5001,5000));
    unsigned slowest_poll=0;
    /* Place a short new press at every possible millisecond in a polling
     * window. Its first observed edge must schedule a draw without waiting
     * for either the 33 ms idle cadence or the 400 ms hold-repeat deadline. */
    for(unsigned press_at=1;press_at<=1000u;press_at++) {
        unsigned next_poll=((press_at+7u)/8u)*8u;
        unsigned elapsed=next_poll-press_at;
        if(elapsed>slowest_poll) slowest_poll=elapsed;
        assert(elapsed<8u);
        assert(kui_ui_menu_redraw_due(false,false,2,true,5000u+next_poll,
            5000u+next_poll-1u));
    }
    assert(slowest_poll==7u);
    uint64_t last=0;unsigned polls=0,draws=0;
    for(uint64_t t=1000;t<2000;t+=kui_ui_menu_poll_delay(false)) {
        ++polls;
        if(kui_ui_menu_redraw_due(false,false,2,false,t,last)) {
            if(last) assert(t-last>=33u);
            last=t;++draws;
        }
    }
    assert(polls==125u && draws==25u);
    /* A slow repaint finishing after the 33 ms cadence still leaves input
     * polls before the next background repaint. Its completed timestamp is
     * authoritative; a fresh edge can always force the next frame sooner. */
    for(unsigned cost=1u;cost<=250u;cost++) {
        uint64_t start=5000u,completed=start+cost;
        assert(!kui_ui_menu_wait_ms(false,true));
        assert(!kui_ui_menu_redraw_due(false,false,2,false,completed,completed));
        assert(!kui_ui_menu_redraw_due(false,false,2,false,completed+32u,completed));
        assert(kui_ui_menu_redraw_due(false,false,2,false,completed+33u,completed));
        assert(kui_ui_menu_redraw_due(false,false,2,true,completed,completed));
    }
}

static void flow_animation_cadence(void) {
    /* Vblank/painting are part of a moving frame's16ms budget, not followed
     * by another33ms wait. Static pages retain the quieter old behavior. */
    for(unsigned cost=1u;cost<=80u;cost++) {
        uint64_t start=5000u,end=start+cost;
        uint64_t stamp=kui_ui_menu_frame_timestamp(false,true,start,end);
        assert(stamp==start);
        assert(kui_ui_menu_flow_redraw_due(true,false,false,0,false,end,stamp)==(cost>=16u));
        assert(kui_ui_menu_flow_redraw_due(true,false,false,2,false,start+16u,stamp));
        assert(!kui_ui_menu_flow_redraw_due(true,false,false,2,false,start+15u,stamp));
        assert(kui_ui_menu_frame_timestamp(false,false,start,end)==end);
        assert(!kui_ui_menu_flow_redraw_due(false,false,false,2,false,end,end));
        assert(kui_ui_menu_frame_timestamp(true,true,start,end)==start);
    }
    assert(kui_ui_menu_flow_redraw_due(true,false,false,0,true,5001u,5000u));
    assert(!kui_ui_menu_flow_redraw_due(true,true,true,0,true,6000u,5000u));
    assert(!kui_ui_menu_flow_redraw_due(true,true,true,2,true,5499u,5000u));
    assert(kui_ui_menu_flow_redraw_due(true,true,true,2,true,5500u,5000u));
    unsigned counts[2]={0};
    for(unsigned moving=0;moving<2u;moving++) {
        uint64_t last=0u,previous=0u;
        for(uint64_t now=1000u;now<2000u;) {
            if(kui_ui_menu_flow_redraw_due(moving,false,false,2,false,now,last)) {
                if(previous)assert(now-previous>=16u);
                previous=now;++counts[moving];
                last=kui_ui_menu_frame_timestamp(false,moving,now,now+16u);now+=16u;
            } else now+=kui_ui_menu_wait_ms(false,false);
        }
    }
    assert(counts[1]>=62u && counts[1]<=63u && counts[1]>counts[0]*2u);
}

static void menu_navigation_edges(void) {
    enum { UP=1u, DOWN=2u, ACTION=4u };
    unsigned held=0;
    uint64_t repeat_at=0;
    assert(kui_ui_navigation_repeat(DOWN,DOWN,&held,&repeat_at,1000)==DOWN);
    assert(held==DOWN && repeat_at==1250u);
    assert(!kui_ui_navigation_repeat(DOWN,0,&held,&repeat_at,1249));
    assert(kui_ui_navigation_repeat(DOWN,0,&held,&repeat_at,1250)==DOWN);
    assert(repeat_at==1330u);
    assert(!kui_ui_navigation_repeat(DOWN,0,&held,&repeat_at,1329));
    assert(kui_ui_navigation_repeat(DOWN,0,&held,&repeat_at,1330)==DOWN);
    /* Opposite direction takes effect on its first edge, without waiting for
     * the previous direction's repeat timer. */
    assert(kui_ui_navigation_repeat(UP,UP,&held,&repeat_at,1331)==UP);
    assert(repeat_at==1581u);
    assert(!kui_ui_navigation_repeat(0,0,&held,&repeat_at,1332));
    assert(kui_ui_navigation_repeat(UP,UP,&held,&repeat_at,1333)==UP);
    assert(repeat_at==1583u);
    /* An action can arrive during a held direction but never enters repeat. */
    assert(kui_ui_navigation_repeat(UP,ACTION,&held,&repeat_at,1334)==ACTION);
    assert(!kui_ui_navigation_repeat(UP,0,&held,&repeat_at,1582));
    assert(kui_ui_navigation_repeat(UP,0,&held,&repeat_at,1583)==UP);
    assert(kui_ui_navigation_repeat(UP,0,&held,&repeat_at,9000)==UP);
    assert(repeat_at==9080u); /* One step, no burst after a slow operation. */
    assert(!kui_ui_navigation_repeat(0,0,&held,&repeat_at,9001));
    assert(!kui_ui_navigation_repeat(0,0,&held,&repeat_at,9999));
}

/* Every position of the stick, each dead zone the Controls page offers, and
 * each direction it may have had before. */
static void stick_one_direction(void) {
    enum { LEFT=1u<<KUI_UI_STICK_LEFT, RIGHT=1u<<KUI_UI_STICK_RIGHT,
           UP=1u<<KUI_UI_STICK_UP, DOWN=1u<<KUI_UI_STICK_DOWN };
    static const int zones[]={32,48,64};
    for(unsigned z=0;z<3;z++)for(int x=-128;x<=127;x++)for(int y=-128;y<=127;y++) {
        int zone=zones[z],across=x<0?-x:x,along=y<0?-y:y;
        /* The rule before: each axis on its own. */
        unsigned both=0;
        if(x<-zone) both|=LEFT;
        if(x>zone) both|=RIGHT;
        if(y<-zone) both|=UP;
        if(y>zone) both|=DOWN;
        for(unsigned p=KUI_UI_STICK_NONE;p<=KUI_UI_STICK_DOWN;p++) {
            enum kui_ui_stick now=kui_ui_stick_direction((enum kui_ui_stick)p,x,y,zone);
            unsigned bit=now==KUI_UI_STICK_NONE?0u:1u<<now;
            /* Same dead zone as before, and always one of the old directions. */
            assert(!bit==!both && (bit&both)==bit);
            /* From rest the larger axis wins and a tie is up/down. */
            bool sideways=bit&(LEFT|RIGHT);
            if(bit && p==KUI_UI_STICK_NONE) assert(sideways==(across>along));
            /* Whatever came before, a clearly larger axis wins. */
            if(bit && across>along+KUI_UI_STICK_MARGIN) assert(sideways);
            if(bit && along>across+KUI_UI_STICK_MARGIN) assert(!sideways);
            /* Holding still never changes the answer. */
            assert(kui_ui_stick_direction(now,x,y,zone)==now);
        }
    }
}
/* A repeat step in the same poll as a new action is dropped. */
static void action_over_repeat(void) {
    enum { UP=1u, DOWN=2u, NAV=UP|DOWN, ACTION=4u, LATE=16u };
    assert(kui_ui_action_over_repeat(DOWN|ACTION,ACTION,NAV)==ACTION);
    assert(kui_ui_action_over_repeat(DOWN|ACTION,DOWN|ACTION,NAV)==(DOWN|ACTION));
    assert(kui_ui_action_over_repeat(DOWN|UP|ACTION,UP|ACTION,NAV)==(UP|ACTION));
    assert(kui_ui_action_over_repeat(DOWN,0,NAV)==DOWN);
    assert(kui_ui_action_over_repeat(DOWN|UP,UP,NAV)==(DOWN|UP));
    assert(kui_ui_action_over_repeat(ACTION|LATE,ACTION,NAV)==(ACTION|LATE));
    assert(!kui_ui_action_over_repeat(0,0,NAV));
}

/* B goes with a real new press, never with a repeat step alone. */
static void back_priority(void) {
    enum { DOWN=2u, ACTION=4u, B=8u };
    assert(kui_ui_back_priority(B,B,B,B)==B);
    assert(kui_ui_back_priority(ACTION,ACTION,ACTION|B,B)==(ACTION|B));
    assert(kui_ui_back_priority(DOWN,DOWN,DOWN|B,B)==(DOWN|B));
    assert(kui_ui_back_priority(DOWN|ACTION,ACTION,DOWN|ACTION|B,B)==(DOWN|ACTION|B));
    assert(kui_ui_back_priority(DOWN,0,DOWN|B,B)==DOWN);
    assert(kui_ui_back_priority(DOWN,DOWN,DOWN,B)==DOWN);
    assert(!kui_ui_back_priority(0,0,B,B));
}

/* Idle menus repaint only when what they show changes, plus a 1 s refresh. */
static void idle_repaint_skips(void) {
    struct kui_ui_fingerprint a,b;
    uint32_t words[4]={1,2,3,4},swapped[4]={2,1,3,4};
    kui_ui_fingerprint_init(&a);kui_ui_fingerprint_init(&b);
    kui_ui_fingerprint_words(&a,words,4);kui_ui_fingerprint_words(&b,words,4);
    assert(kui_ui_fingerprint_value(&a)==kui_ui_fingerprint_value(&b));
    kui_ui_fingerprint_init(&b);kui_ui_fingerprint_words(&b,swapped,4);
    assert(kui_ui_fingerprint_value(&a)!=kui_ui_fingerprint_value(&b));
    kui_ui_fingerprint_init(&a);kui_ui_fingerprint_init(&b);
    kui_ui_fingerprint_text(&a,NULL);kui_ui_fingerprint_text(&b,"");
    assert(kui_ui_fingerprint_value(&a)!=kui_ui_fingerprint_value(&b));
    kui_ui_fingerprint_init(&a);kui_ui_fingerprint_init(&b);
    kui_ui_fingerprint_text(&a,"ab");kui_ui_fingerprint_text(&a,"c");
    kui_ui_fingerprint_text(&b,"a");kui_ui_fingerprint_text(&b,"bc");
    assert(kui_ui_fingerprint_value(&a)!=kui_ui_fingerprint_value(&b));
    unsigned char bytes[64]={0};
    kui_ui_fingerprint_init(&a);kui_ui_fingerprint_bytes(&a,bytes,sizeof(bytes));
    for(unsigned i=0;i<sizeof(bytes);i++) {
        bytes[i]=1;kui_ui_fingerprint_init(&b);kui_ui_fingerprint_bytes(&b,bytes,sizeof(bytes));
        assert(kui_ui_fingerprint_value(&a)!=kui_ui_fingerprint_value(&b));bytes[i]=0;
    }
    /* One changed bit anywhere is seen, whatever its position in the word and
     * however many words follow it. (Folded into 32 bits the two sums let a
     * top bit an odd number of words from the end cancel.) */
    for(unsigned count=8;count<=9;count++) {
        uint32_t state[9];
        for(unsigned i=0;i<count;i++) state[i]=UINT32_C(0x9e3779b9)*(i+1u)^UINT32_C(0x00c0ffee)<<(i%8u);
        kui_ui_fingerprint_init(&a);kui_ui_fingerprint_words(&a,state,count);
        for(unsigned i=0;i<count;i++) for(unsigned bit=0;bit<32;bit++) {
            state[i]^=UINT32_C(1)<<bit;
            kui_ui_fingerprint_init(&b);kui_ui_fingerprint_words(&b,state,count);
            assert(kui_ui_fingerprint_value(&a)!=kui_ui_fingerprint_value(&b));
            state[i]^=UINT32_C(1)<<bit;
        }
    }
    /* A block is hashed as words where it is aligned and as bytes otherwise;
     * either way every byte of it counts, and nothing outside it. */
    _Alignas(uint32_t) unsigned char object[48];
    for(unsigned i=0;i<sizeof(object);i++) object[i]=(unsigned char)(i*37u+11u);
    for(unsigned start=0;start<4;start++) for(unsigned length=0;length<=11;length++) {
        kui_ui_fingerprint_init(&a);kui_ui_fingerprint_block(&a,object+start,length);
        for(unsigned i=0;i<sizeof(object);i++) {
            object[i]^=0x80u;
            kui_ui_fingerprint_init(&b);kui_ui_fingerprint_block(&b,object+start,length);
            bool inside=i>=start && i<start+length;
            assert((kui_ui_fingerprint_value(&a)!=kui_ui_fingerprint_value(&b))==inside);
            object[i]^=0x80u;
        }
    }
    /* Decision rule. */
    struct kui_ui_idle_cost idle={0};
    kui_ui_idle_observe(&idle,500,529,true);
    kui_ui_idle_observe(&idle,800,811,false);
    kui_ui_idle_observe(&idle,900,800,true);
    assert(idle.us==40 && idle.checks==2 && idle.skipped==1);
    idle.checks=UINT32_MAX;kui_ui_idle_observe(&idle,1000,1100,true);
    assert(idle.us==40 && idle.checks==UINT32_MAX && idle.skipped==1);
    /* Painted frames: count, total and worst of each half. */
    struct kui_ui_paint_cost paint={0},all={0};
    kui_ui_paint_observe(&paint,1000,26000,34000);
    kui_ui_paint_observe(&paint,40000,71000,78000);
    assert(paint.frames==2 && paint.draw_us==56000 && paint.draw_worst_us==31000);
    assert(paint.copy_us==15000 && paint.copy_worst_us==8000);
    kui_ui_paint_observe(&paint,5000,4000,6000);             /* clock went back */
    kui_ui_paint_observe(&paint,5000,6000,5500);
    assert(paint.frames==2 && paint.draw_us==56000 && paint.copy_us==15000);
    kui_ui_paint_add(&all,&paint);
    paint=(struct kui_ui_paint_cost){0};
    kui_ui_paint_observe(&paint,0,UINT64_C(0x200000000),UINT64_C(0x200000001));
    assert(paint.draw_us==UINT64_C(0x200000000) && paint.draw_worst_us==UINT32_MAX && paint.copy_worst_us==1);
    kui_ui_paint_add(&all,&paint);
    assert(all.frames==3 && all.draw_us==UINT64_C(0x200000000)+56000 && all.copy_us==15001);
    assert(all.draw_worst_us==UINT32_MAX && all.copy_worst_us==8000);
    assert(kui_ui_frame_unchanged(false,true,true,7,7,1500,1000));
    assert(!kui_ui_frame_unchanged(true,true,true,7,7,1500,1000));    /* input/result */
    assert(!kui_ui_frame_unchanged(false,false,true,7,7,1500,1000));  /* no cached frame */
    assert(!kui_ui_frame_unchanged(false,true,false,7,7,1500,1000));  /* first frame */
    assert(!kui_ui_frame_unchanged(false,true,true,7,8,1500,1000));   /* state changed */
    assert(!kui_ui_frame_unchanged(false,true,true,7,UINT64_C(0x100000007),1500,1000)); /* second sum only */
    assert(!kui_ui_frame_unchanged(false,true,true,7,7,2000,1000));   /* periodic refresh */
    assert(!kui_ui_frame_unchanged(false,true,true,7,7,999,1000));    /* clock went back */
    /* Ten idle seconds checked every 33 ms, state changing every 2 s: paint the
     * changes and the 1 s refreshes, not every check. */
    unsigned paints=0,checks=0;uint32_t shown=0;uint64_t drawn=0;bool have=false;
    for(uint64_t t=1000;t<11000;t+=33,++checks) {
        uint32_t state=(uint32_t)(t/2000);
        if(!kui_ui_frame_unchanged(false,true,have,shown,state,t,drawn)) {
            ++paints;shown=state;drawn=t;have=true;
        }
    }
    assert(checks>=300 && paints>=10 && paints<=16);
}

enum {LEFT_TRIGGER=1u<<30,RIGHT_TRIGGER=1u<<29,Y_KEY=4,BACK=8,ACCEPT=16,DOWN=32};
#define SHOULDERS (LEFT_TRIGGER|RIGHT_TRIGGER)
#define CAPTURE (SHOULDERS|Y_KEY)
static void screenshot_sequences(void) {
    /* Simultaneous, any one-poll split and all six staggered orders. */
    static const unsigned key[]={LEFT_TRIGGER,RIGHT_TRIGGER,Y_KEY};
    unsigned cases=0,old_spills=0;
    for(unsigned i=0;i<3;i++)for(unsigned j=0;j<3;j++)for(unsigned k=0;k<3;k++) {
        /* An empty poll between a single key and a chord is
         * indistinguishable from a normal standalone press. */
        if((i==0||j==0||k==0) && (i==2||j==2||k==2) && i!=1 && j!=1 && k!=1)continue;
        unsigned when[]={i,j,k},buttons=0,captures=0;
        bool previously_sent=false;
        struct kui_ui_screenshot chord={0};
        for(unsigned poll=0;poll<5;poll++) {
            unsigned before=buttons,held=0;
            for(unsigned bit=0;bit<3;bit++)if(when[bit]==poll)buttons|=key[bit];
            unsigned edge=buttons&~before;
            /* The old poll suppressed input only once both triggers were down. */
            if(edge && (buttons&SHOULDERS)!=SHOULDERS)previously_sent=true;
            bool capture=kui_ui_screenshot_poll(&chord,buttons,&edge,&held,SHOULDERS,Y_KEY,BACK,1,false);
            if(capture) {assert(buttons==CAPTURE);++captures;}
            assert(!edge && !held);
        }
        assert(captures==1u);
        old_spills+=previously_sent;
        ++cases;
    }
    assert(cases==21u && old_spills==16u);
    /* Every individual key works once, held or tapped between two polls.
     * Delaying by one sample costs 8 ms in the idle no-draw simulation. */
    for(unsigned i=0;i<3;i++)for(unsigned hold=0;hold<=1;hold++) {
        struct kui_ui_screenshot chord={0};
        for(unsigned poll=0;poll<6;poll++) {
            unsigned buttons=!poll || hold?key[i]:0,edge=poll?0:key[i],held=0;
            assert(!kui_ui_screenshot_poll(&chord,buttons,&edge,&held,SHOULDERS,Y_KEY,BACK,1,false));
            assert(edge==(poll==1?key[i]:0));
        }
    }
    /* A new B edge wins over a pending shoulder and a full chord. A
     * held B must not re-trigger capture when Y arrives. Once Y releases
     * a fresh edge can take another screenshot without lifting L and R. */
    struct kui_ui_screenshot chord={0};
    unsigned held=0,edge=LEFT_TRIGGER;
    assert(!kui_ui_screenshot_poll(&chord,edge,&edge,&held,SHOULDERS,Y_KEY,BACK,1,false) && !edge);
    edge=RIGHT_TRIGGER|Y_KEY|BACK;held=DOWN;
    assert(!kui_ui_screenshot_poll(&chord,CAPTURE|BACK|DOWN,&edge,&held,SHOULDERS,Y_KEY,BACK,1,false));
    assert(edge==BACK && !held && !chord.pending);
    for(unsigned i=0;i<2;i++) {
        edge=0;
        assert(!kui_ui_screenshot_poll(&chord,SHOULDERS,&edge,&held,SHOULDERS,Y_KEY,BACK,1,false));
        edge=Y_KEY;
        assert(kui_ui_screenshot_poll(&chord,CAPTURE,&edge,&held,SHOULDERS,Y_KEY,BACK,1,false) && !edge);
    }
    /* A deferred command cannot reach another screen or outlive its job. */
    for(unsigned i=0;i<3;i++) {
        chord=(struct kui_ui_screenshot){0};edge=RIGHT_TRIGGER;
        assert(!kui_ui_screenshot_poll(&chord,edge,&edge,&held,SHOULDERS,Y_KEY,BACK,1,false) && !edge);
        edge=i==2?ACCEPT:0;
        assert(!kui_ui_screenshot_poll(&chord,edge,&edge,&held,SHOULDERS,Y_KEY,BACK,i==0?2:1,i==1));
        assert(edge==(i==2?ACCEPT:0));
    }
    printf("PASS shell screenshot controls: %u/%u sequences with prior side effects, now zero, solo taps one poll, Back priority and stale edges\n",old_spills,cases);
}
/* The quiet time of a Games page turn. How the loop uses it is checked by
 * tests/test_games_quiet_turn.py. */
static void quiet_job(void) {
    assert(!kui_ui_quiet_job(false,5000,5000));
    assert(!kui_ui_quiet_job(true,0,0) && !kui_ui_quiet_job(true,0,60));
    assert(kui_ui_quiet_job(true,5000,5000) && kui_ui_quiet_job(true,5000,5119));
    assert(!kui_ui_quiet_job(true,5000,5120) && !kui_ui_quiet_job(true,5000,4999));
    puts("PASS ui rate: a page turn is quiet for its first 120 ms and no other job is");
}
int main(void) {
    quiet_job();
    screenshot_sequences();
    idle_repaint_skips();
    games_idle_cadence();
    all_menu_input_latency();
    flow_animation_cadence();
    menu_navigation_edges();
    stick_one_direction();
    action_over_repeat();
    back_priority();
    /* Idle always redraws, whatever the cap says. */
    assert(kui_ui_redraw_due(false, false, 0, 5000, 5000));
    assert(kui_ui_redraw_due(false, false, 4, 5001, 5000));
    /* Unthrottled busy is today's loop: every iteration. */
    assert(kui_ui_redraw_due(true, true, KUI_OPT_UI_FULL, 5001, 5000));
    /* An operation starting or ending redraws once even at hz=0, so the screen
     * is never stale about what state it is in. */
    assert(kui_ui_redraw_due(true, false, 0, 5001, 5000));
    assert(kui_ui_redraw_due(false, true, 0, 5001, 5000));
    /* hz=0 while steadily busy never redraws. */
    assert(!kui_ui_redraw_due(true, true, 0, 5000 + 3600000ull, 5000));
    /* A finite rate waits for its period: 4 Hz is 250 ms. */
    assert(!kui_ui_redraw_due(true, true, 4, 5249, 5000));
    assert(kui_ui_redraw_due(true, true, 4, 5250, 5000));

    /* THE regression: a cap that changes mid-operation applies at once. Going
     * from unthrottled to 8 Hz (125 ms) must redraw within 125 ms of the last
     * draw, not wait for a deadline the old setting computed. */
    assert(!kui_ui_redraw_due(true, true, 8, 5100, 5000));
    assert(kui_ui_redraw_due(true, true, 8, 5125, 5000));
    /* From 0 to 2 Hz after a long silence: due immediately. */
    assert(kui_ui_redraw_due(true, true, 2, 60000, 5000));

    /* Steady rates over 10 s of ~40 ms iterations. */
    run(10, true, four);
    assert(n_draws >= 30 && n_draws <= 41);          /* ~4 per second */
    run(10, true, zero);
    assert(n_draws == 1);                            /* only the start-of-operation redraw */
    run(10, true, full);
    assert(n_draws == 250);                          /* every iteration, as today */
    run(10, false, zero);
    assert(n_draws == 250);                          /* idle ignores the cap */

    /* The bench's sweep: full, 8, 2, 0, full, 10 s each. Every pass must be
     * drawn at ITS OWN rate. This is the assertion that fails if a cap change
     * mid-operation is not applied at once: the 8 Hz and 2 Hz passes would be
     * frozen while the final 'full' pass hid it in a total. */
    run(50, true, bench_sweep);
    assert(draws_in(0, 10) == 250);
    assert(draws_in(10, 20) >= 55 && draws_in(10, 20) <= 70);   /* 125 ms period, 40 ms steps */
    assert(draws_in(20, 30) >= 17 && draws_in(20, 30) <= 21);   /* 500 ms period */
    assert(draws_in(30, 40) == 0);                              /* 0 Hz: silent, by design */
    assert(draws_in(40, 50) == 250);                            /* restored to full */

    puts("PASS ui rate: idle repaint only on change or 1 s refresh, modeled all-menu input scheduling <8ms, Games input/redraw cadence, busy caps, idle/full/edges/zero, period, mid-operation rate change, bench sweep");
    return 0;
}
