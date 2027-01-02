/* SPDX-License-Identifier: GPL-3.0-only */
/* The whole CD music worker of a game without DirectSound: the real player,
 * model and MANATEE output (docs/wince-cdda-manatee.md) between a model of a
 * card under load and the model of the sound chip, on Windows CE's 25 ms clock. */
#define _GNU_SOURCE 1
#define KUI_ARMADA_CE_STREAM 1
#define KUI_RETAIL_CE 1
#define KUI_ARMADA_CE_STREAM_PLAYER_TEST 1
#include <stdint.h>
static int disc_heard(uint64_t frame,unsigned side);
#define HEARD disc_heard
#define main aica_main
#define source aica_source
#define now aica_now
#define pcm aica_pcm
#define produced aica_produced
#define consumed aica_consumed
#define cursor aica_cursor
#define begin aica_begin
#include "test_armada_ce_stream_manatee.c"
#undef main
#undef source
#undef now
#undef pcm
#undef produced
#undef consumed
#undef cursor
#undef begin
#undef M
#undef R
#include <sys/mman.h>
#include "../src/loader/armada_ce_stream_player.c"
#define OWNER KUI_ARMADA_CE_LIVE_PROCESS_BASE
#define SLOT UINT32_C(0x02000000)
#define HANDLE UINT32_C(0x12345679)
#define CHECK(x) do {if(!(x)) {fprintf(stderr,"line %d at %u ms: %s\n",__LINE__,ms_now(),#x);abort();}} while(0)
static uint32_t ms_now(void) {return (uint32_t)(aica_now/10000u);}

/* The disc: every sector's sound differs a little, so that the ring's bytes
 * show a sector out of place, and the curve goes on from sector to sector. */
static int16_t disc(uint32_t lba,uint32_t frame,unsigned side) {
    unsigned leg=side?588u:294u,at=(unsigned)(((uint64_t)lba*588u+frame)%(2u*leg));
    return (int16_t)((int)(at<leg?at:2u*leg-at)*(side?50:100)-(int)leg*(side?25:50)+(int)((lba*7u+side*3u)%64u));
}
static int16_t at_play(uint64_t byte,unsigned side) {
    if(!player.model.infinite && byte>=player.model.finite_end) return 0;
    uint64_t span=(uint64_t)(player.model.end_lba-player.model.first_lba)*2352u,at=byte%span;
    return disc(player.model.first_lba+(uint32_t)(at/2352u),(uint32_t)(at%2352u)/4u,side);
}
static uint64_t heard_origin,heard_end;static bool after_end;
static int last_heard[2];static unsigned stale;
static int disc_heard(uint64_t frame,unsigned side) {
    uint64_t byte=heard_origin+4u*frame;
    /* Past the last frame the output took, only silence: nothing of the ring's
     * last round. */
    if(4u*frame+4u>kui_ce_manatee.taken) {
        if(abs(voice[side].signal-last_heard[side])>3000) ++stale;
        return voice[side].signal;
    }
    last_heard[side]=voice[side].signal;
    if(byte>heard_end) heard_end=byte;
    if(!player.model.infinite && byte+4u*64u>=player.model.finite_end) after_end=true;
    /* The coder needs a few frames for the step from the last sample to silence. */
    if(after_end) return voice[side].signal;
    return at_play(byte,side);
}
static struct {bool wrong_process,wrong_ticks;unsigned starts,ring_checks;} bus;
uint32_t kui_armada_ce_stream_player_test_word(uint32_t address) {
    if(address==CURRENT_PROCESS) return bus.wrong_process?OWNER+4u:OWNER;
    if(address==OWNER+12u) return SLOT;
    if(address==OWNER+8u) return HANDLE;
    abort();
}
void kui_armada_ce_stream_player_test_source_copied(void) {}
/* Every byte put into the ring, before it is counted. */
void kui_armada_ce_stream_player_test_ring_copied(void) {
    const struct kui_armada_ce_stream_refill *t=&player.model.refill;
    const int16_t *pcm=(const int16_t *)(uintptr_t)(RING_BEGIN+t->ring_offset);
    CHECK(t->ring_offset+t->bytes<=RING_BYTES && t->ring_offset==player.model.produced%RING_BYTES);
    for(uint32_t i=0;i<t->bytes/2u;i++)
        CHECK(pcm[i]==at_play(player.model.origin+player.model.produced+(i/2u)*4u,i&1u));
    if(player.model.native_running) {
        /* Nothing the output may still read again is written over. */
        uint32_t play=kui_ce_manatee_play_cursor(),take=kui_ce_manatee_take_cursor();
        for(uint32_t at=play;at!=take;at=(at+32u)%RING_BYTES)
            CHECK(at<t->ring_offset || at>=t->ring_offset+t->bytes);
    } else {heard_origin=player.model.origin;after_end=false;}
    ++bus.ring_checks;
}
uint32_t kui_armada_ce_excerpt_ce_call(uint32_t target,const uint32_t args[8]) {(void)target;(void)args;abort();}
int kui_armada_ce_stream_bind_deferred(struct kui_armada_ce_excerpt_binding *out) {(void)out;abort();}
int kui_armada_ce_stream_admit_owner(struct kui_armada_ce_excerpt_binding *out) {(void)out;abort();}
int kui_armada_ce_stream_bind_native(struct kui_armada_ce_live_stream_api *out) {(void)out;abort();}
int kui_armada_ce_stream_rebind_owner(const struct kui_armada_ce_excerpt_binding *binding,
    uint32_t handle,struct kui_armada_ce_live_stream_api *out) {
    CHECK(binding==&player.binding && handle==HANDLE);*out=player.native.api;return 1;
}
void kui_armada_ce_excerpt_owner_deferred(uint32_t unused) {(void)unused;kui_armada_ce_excerpt_attempt(SR_REQUIRED,0x40000u);}
bool kui_armada_ce_stream_native_start(struct kui_armada_ce_stream_native *s,const struct kui_armada_ce_live_stream_api *a,
    uint32_t w,uint32_t g,const struct kui_armada_ce_stream_native_ops *o) {(void)s;(void)a;(void)w;(void)g;(void)o;abort();}
bool kui_armada_ce_stream_native_ticks(struct kui_armada_ce_stream_native *s,
    const struct kui_armada_ce_stream_native_ops *o,uint32_t *out) {
    (void)o;
    if(bus.wrong_ticks) {s->status=KUI_ARMADA_CE_STREAM_NATIVE_CONTEXT;return false;}
    pass(5u);*out=ms_now()/25u*25u;return true;
}
bool kui_armada_ce_stream_native_write_begin(struct kui_armada_ce_stream_native *s,
    const struct kui_armada_ce_stream_native_ops *o,uint32_t d) {(void)s;(void)o;(void)d;abort();}
bool kui_armada_ce_stream_native_write_end(struct kui_armada_ce_stream_native *s,
    const struct kui_armada_ce_stream_native_ops *o) {(void)s;(void)o;abort();}

static unsigned long jobs,cut;
/* The card: a job of sixteen sectors takes 20 to 45 ms, and the game's own
 * reads come first now and then for up to 150 ms. */
static struct {uint32_t epoch,lba,sectors,bytes;bool pending,stall;uint64_t ready;unsigned jobs,cancels;} card;
bool kui_armada_ce_stream_transport_init(const struct kui_retail_manifest *map,uintptr_t begin,uintptr_t end) {
    (void)map;(void)begin;(void)end;return true;
}
void kui_armada_ce_stream_transport_run_visit(void) {pass(2000u);}
static void deliver(void) {
    if(!card.pending || card.stall || aica_now<card.ready) return;
    int16_t *to=(int16_t *)(uintptr_t)RAW_BEGIN;
    for(uint32_t i=0;i<card.sectors*1176u;i++) to[i]=disc(card.lba+i/1176u,i%1176u/2u,i&1u);
    card.bytes=card.sectors*2352u;card.pending=false;
}
enum kui_armada_ce_stream_transport_status kui_armada_ce_stream_transport_submit(
    uint32_t epoch,uint32_t lba,uint32_t sectors,uintptr_t to,uint32_t capacity) {
    CHECK(to==RAW_BEGIN && capacity==RAW_BYTES && sectors && sectors<=16u && epoch>card.epoch);
    card.epoch=epoch;card.lba=lba;card.sectors=sectors;card.bytes=0;card.pending=true;++card.jobs;
    card.ready=aica_now+10000u*(20u+rnd(26u)+(rnd(6u)?0u:rnd(150u)));
    /* The job comes as one long reception, from soon after it was asked for. */
    card_sends(sectors*2352u+1536u);++jobs;
    return KUI_ARMADA_CE_STREAM_TRANSPORT_PENDING;
}
enum kui_armada_ce_stream_transport_status kui_armada_ce_stream_transport_pump(void) {
    pass(20u);deliver();return card.pending?KUI_ARMADA_CE_STREAM_TRANSPORT_PENDING:KUI_ARMADA_CE_STREAM_TRANSPORT_DONE;
}
enum kui_armada_ce_stream_transport_status kui_armada_ce_stream_transport_pump_worker(void) {
    return kui_armada_ce_stream_transport_pump();
}
bool kui_armada_ce_stream_transport_worker_can_pump(void) {return false;}
enum kui_armada_ce_stream_transport_status kui_armada_ce_stream_transport_cancel(uint32_t epoch) {
    CHECK(epoch==card.epoch);card.pending=false;card.bytes=0;++card.cancels;
    return KUI_ARMADA_CE_STREAM_TRANSPORT_CANCELLED;
}
enum kui_armada_ce_stream_transport_status kui_armada_ce_stream_transport_snapshot(uint32_t epoch,
    struct kui_armada_ce_stream_transport_snapshot *out) {
    memset(out,0,sizeof(*out));
    if(epoch!=card.epoch) return KUI_ARMADA_CE_STREAM_TRANSPORT_STALE;
    out->bytes=card.bytes;out->total=card.sectors*2352u;
    return card.pending?KUI_ARMADA_CE_STREAM_TRANSPORT_PENDING:
        card.bytes?KUI_ARMADA_CE_STREAM_TRANSPORT_DONE:KUI_ARMADA_CE_STREAM_TRANSPORT_CANCELLED;
}
void kui_armada_ce_stream_transport_priority(uint32_t ready,bool active) {(void)ready;(void)active;}
bool kui_armada_ce_stream_transport_urgent(void) {return false;}

/* Sleep: until the clock step that covers it, and then a little later, as
 * other threads and interrupts allow. The scene ends at its time. */
static uint64_t scene_end;static unsigned late=20u,sleeps;static uint32_t longest_sleep;
bool kui_armada_ce_stream_native_sleep(struct kui_armada_ce_stream_native *s,
    const struct kui_armada_ce_stream_native_ops *o,uint32_t ms) {
    (void)s;(void)o;
    CHECK(!masked && ms && ms<=20u);++sleeps;
    uint64_t wake=((uint64_t)ms_now()/25u*25u+ms+24u)/25u*250000u;
    if(wake>aica_now) pass(wake-aica_now);
    pass(rnd(late*10000u+1u));
    if(player.model.native_running && ms>longest_sleep) longest_sleep=ms;
    return aica_now<scene_end;
}
static void play(unsigned ms) {
    scene_end=aica_now+10000u*(uint64_t)ms;
    CHECK(kui_armada_ce_stream_worker((uint32_t)(uintptr_t)&player)==UINT32_MAX);
}
static void command(uint32_t what,uint32_t first,uint32_t last,uint32_t repeat) {
    CHECK(kui_armada_ce_excerpt_queue(NULL,what,first,last,repeat)==0);
}
static const struct kui_armada_ce_stream_track track[4]={{1u,4u,0u,600u},{2u,0u,600u,900u},
    {3u,0u,900u,2400u},{4u,0u,2400u,2550u}};
static void open_game(unsigned which,uint32_t version) {
    reset(which,version);keyons=stale=0u;heard_end=0u;longest_sleep=0u;
    memset(&player,0,sizeof(player));memset(&bus,0,sizeof(bus));memset(&card,0,sizeof(card));
    player.binding=(struct kui_armada_ce_excerpt_binding){.owner_process=OWNER,.owner_slot=SLOT,
        .enter_cs=0x03d10000u,.leave_cs=0x03d10040u,.revalidate=0x8cfa8000u};
    player.native.api.owner_handle=HANDLE;
    CHECK(kui_armada_ce_stream_init(&player.model,track,4u)==KUI_ARMADA_CE_STREAM_OK);
    player.initialized=player.worker_started=1u;late=20u;
}
static bool quiet(void) {return !voice[0].on && !voice[1].on && !player.sounding && kui_ce_manatee.phase==KUI_CE_MANATEE_OFF;}
static bool quiet_voices(void) {return !voice[0].on && !voice[1].on;}
static bool sounds(void) {return voice[0].on && voice[1].on && kui_ce_manatee.phase==KUI_CE_MANATEE_RUN;}

int main(void) {
    unsigned long frames=0,asked=0;unsigned scenes=0;
    void *pool=mmap((void *)(uintptr_t)(KUI_ARMADA_CE_EXCERPT_POOL_BEGIN),0x80000u,PROT_READ|PROT_WRITE,
        MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);
    CHECK(pool==(void *)(uintptr_t)KUI_ARMADA_CE_EXCERPT_POOL_BEGIN);
    for(unsigned b=0;b<4u;b++) for(unsigned round=0;round<4u;round++) {
        open_game(build[b].family,build[b].version);
        /* A track that repeats without end, several times round. */
        command(20u,2u,2u,15u);play(1500u);
        CHECK(sounds() && keyons==1u);
        card_lost=0u;jobs=0u;play(15000u);
        CHECK(sounds() && keyons==1u && !bad && !kui_ce_manatee.dry && player.model.repeats==15u &&
            heard_end>3u*300u*2352u && player.stats.status==KUI_ARMADA_CE_EXCERPT_PLAYING);
        /* The output leaves the music's own runs alone. */
        CHECK(jobs>60u);cut+=card_lost;asked+=jobs;
        CHECK(player.stats.play_ok==1u && longest_sleep<=10u);sane();++scenes;
        /* Later and later visits, still inside the ring. */
        late=build[b].ring_ms-85u;play(8000u);CHECK(!bad && keyons==1u && !kui_ce_manatee.dry);late=20u;++scenes;
        /* Another track: from its first frame, soon. */
        heard_end=0;command(20u,3u,3u,0u);play(1600u);
        CHECK(sounds() && player.model.first_lba==900u && !player.model.origin && heard_end && !bad);
        /* Pause, and on from the frame that was at the speaker. */
        play(2000u);command(22u,0,0,0);play(300u);CHECK(quiet());
        uint64_t held=player.model.audible;unsigned before=stores;
        play(2000u);CHECK(quiet() && stores==before && player.model.audible==held &&
            player.stats.status==KUI_ARMADA_CE_EXCERPT_PAUSED);
        command(23u,0,0,0);play(1600u);
        CHECK(sounds() && player.model.origin==held && !bad && heard_origin==held);++scenes;
        /* The game loads its driver again. */
        arm_reset=1u;voice[0].on=voice[1].on=false;play(200u);load(build[b].family,build[b].version);
        play(1200u);CHECK(sounds() && !bad);sane();
        /* The card gives nothing for three seconds: silence, no old sound, and
         * the music goes on where it stood. */
        card.stall=true;play(3000u);
        CHECK(!bad && !stale && quiet_voices() && player.model.produced-player.model.consumed<1024u);
        uint64_t stood=player.model.audible;
        card.stall=false;play(1500u);CHECK(sounds() && !bad && player.model.audible>stood &&
            player.model.audible<stood+176400u*3u/2u);++scenes;
        /* Stop. */
        command(33u,0,0,0);play(200u);CHECK(quiet());before=stores;play(1000u);
        CHECK(quiet() && stores==before && !player.model.selection);
        command(23u,0,0,0);play(500u);CHECK(quiet());++scenes;
        /* A short track once: heard to its last frame, then off by itself. */
        heard_end=0;command(20u,4u,4u,0u);play(3600u);
        CHECK(quiet() && !bad && player.model.state==KUI_ARMADA_CE_STREAM_ENDED && after_end &&
            player.model.audible==150u*2352u && player.stats.status==KUI_ARMADA_CE_EXCERPT_STOPPED);++scenes;
        /* Commands in quick succession: the last one counts. */
        for(unsigned i=0;i<40u;i++) {
            static const uint32_t what[4]={20u,22u,23u,33u};
            uint32_t c=what[rnd(4u)],t=2u+rnd(3u);
            command(c,c==20u?t:0u,c==20u?t:0u,c==20u?15u:0u);play(1u+rnd(400u));
        }
        CHECK(!bad && !stale);sane();
        command(20u,3u,3u,15u);play(2000u);CHECK(sounds() && !bad && player.model.first_lba==900u);++scenes;
        /* The bus is taken when the game stops the music: the ring keeps being
         * filled, and it stops at the next chance. */
        dma_on=1u;command(33u,0,0,0);play(100u);CHECK(player.sounding && player.model.stop_needed);
        dma_on=0u;play(200u);CHECK(quiet() && !bad && !dma_stores);++scenes;
        /* A fault ends the worker, and never leaves the ring sounding. */
        command(20u,2u,2u,15u);play(2000u);CHECK(sounds());
        frames+=heard;
        /* The game's end while its music plays: the report shows what was, and
         * nothing sounds under it. A sound DMA in its way ends first; one that
         * was only set up is none. */
        if(round&2u) {
            struct kui_armada_ce_excerpt_snapshot shown;
            dma_on=1u;dma_set_only=(round&1u)!=0u;
            kui_armada_ce_excerpt_snapshot(&shown);
            CHECK(shown.caps_flags>>28==KUI_CE_MANATEE_RUN && quiet_voices()==dma_set_only);
            dma_on=0u;dma_set_only=false;
            kui_armada_ce_excerpt_snapshot(&shown);CHECK(quiet_voices());sane_end();
            kui_armada_ce_excerpt_snapshot(NULL);++scenes;continue;
        }
        dma_on=1u;
        if(round&1u) bus.wrong_ticks=true; else bus.wrong_process=true;
        play(100u);CHECK(player.disabled && player.sounding);
        dma_on=0u;play(100u);CHECK(player.disabled && quiet());sane();++scenes;
    }
    printf("PASS CD music through MANATEE, whole worker: %u scenes, %lu frames heard in place, %u kernel builds' drivers, "
        "%lu of %lu runs cut\n",scenes,frames,4u,cut,asked);
    return 0;
}
