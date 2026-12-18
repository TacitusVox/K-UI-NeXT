/* SPDX-License-Identifier: GPL-3.0-only */
/* Appended by commands.py after the drive and sound test glue.
 * Real retail GD command service, virtual drive, card consumer and audio output.
 * The auxiliary card service and clock are synthetic. */
#include "kui/toy_cdda_mail.h"
#define M kui_toy_cdda_mail
static unsigned total_beats, aggregate_mode, streams, count, reads, pauses, plays, plays2;
static uint64_t due;
uint32_t kui_toy_cdda_card_window(void) { return KUI_TOY_CDDA_CARD_WINDOW_TICKS; }
uint32_t kui_toy_cdda_card_test_sr(void) { return sr; }
void kui_toy_cdda_card_tick(void) {
    now += 200u;
    if(!M.want_generation) {
        M.have_generation = M.sink_offset = M.sink_bytes = M.card = 0u;
        return;
    }
    CHECK(M.want_track >= 4u && M.want_track <= 16u);
    const struct kui_retail_track *t=&tracks[M.want_track-1u].track;
    CHECK(t->start_lba<=M.want_lba && M.want_lba<M.want_end && M.want_end<=t->end_lba);
    if(M.have_generation != M.want_generation) {
        M.have_generation=M.want_generation;
        M.sink_offset=M.sink_bytes=0u;
    }
    const uint32_t length=(M.want_end-M.want_lba)*2352u;
    CHECK(M.sink_offset<=length && !M.sink_bytes);
    const uint32_t left=length-M.sink_offset;
    uint32_t n=M.want_blocks*512u;
    if(n>left)n=left;
    CHECK(n<=sizeof(M.sink));
    for(uint32_t i=0u;i<n;++i)M.sink[i]=(uint8_t)(((M.sink_offset+i)*37u)>>3);
    M.sink_bytes=n;
    M.card=n<left?KUI_TOY_CDDA_CARD_STREAMING:KUI_TOY_CDDA_CARD_DONE;
}
static void beats(unsigned n) {
    while(n--) {
        ++total_beats;
        due+=13021u;
        if(now<due)now=due;
        kui_toy_cdda_consumer_heartbeat();
        CHECK(sr==REST);
        CHECK(!O.faults && !O.timeouts && !O.takes && !O.underruns && !O.clock_faults);
        if(!streams)CHECK(!key_ons && !ring_stores);
    }
}
static void running(unsigned t) {
    ++count;
    CHECK(drive()==3u && D.state==KUI_TOY_CDDA_PLAYING);
    uint32_t current, status;
    const uint32_t a=req_stat(&status,&current);
    CHECK(current==t && status==3u);
    CHECK(a==subcode_fad(NULL,NULL));
    if(!aggregate_mode)CHECK(a==raw_q_fad());
    if(streams) {
        CHECK(O.phase==KUI_TOY_CDDA_OUT_RUN && !O.why && keyed[0] && keyed[1]);
        CHECK(O.channel[0]==62u && O.channel[1]==63u && O.ring==0x16000u);
    } else CHECK(O.phase==KUI_TOY_CDDA_OUT_SILENT && O.why==4u && O.why_detail==1u);
}
static void stopped(void) {
    beats(3u);
    CHECK(!keyed[0] && !keyed[1]);
}
static void pause_game(void) {
    ++pauses;
    finish(request(KUI_RETAIL_GD_PAUSE,0,0,0,0));
}
static void start_track(unsigned t,unsigned offset) {
    if(offset) {
        ++plays2;
        finish(request(KUI_RETAIL_GD_PLAY2,tracks[t-1].track.start_lba+150u+offset,
                       tracks[t-1].track.end_lba+150u,15u,0u));
    } else {
        ++plays;
        finish(request(KUI_RETAIL_GD_PLAY,t,t,15u,0u));
    }
    beats(120u);
    running(t);
}
/* Aggregate counts from two captures. Intermediate tracks and exact order are test inputs. */
static void aggregate(unsigned final,unsigned nplay,unsigned nplay2,unsigned npauses,unsigned nreads) {
    aggregate_mode=1u;
    for(unsigned i=0;i<nplay+nplay2-1u;++i) {
        start_track(4u+(i%13u), i<nplay2?75u+i:0u);
        if(i<nreads) {
            data_read(45123u,4u);
            ++reads;
            CHECK(D.state==KUI_TOY_CDDA_IDLE);
            stopped();
        }
        pause_game();
        stopped();
    }
    while(pauses<npauses)pause_game();
    start_track(final,0u);
    const unsigned target=final==9u?2449u:3484u;
    CHECK(total_beats<target);
    beats(target-total_beats);
    running(final);
    CHECK(D.plays==nplay && D.play2s==nplay2 && D.reads_in_play==nreads && D.pauses==npauses);
    CHECK(D.projections==(final==9u?22u:38u) && D.generation==(final==9u?12u:23u));
    CHECK(D.track==final && D.repeat==15u && !D.laps && !D.ends && !D.releases && !D.lost && !D.refused);
    CHECK(plays==nplay && plays2==nplay2 && reads==nreads && pauses==npauses);
}
static void controls(void) {
    for(unsigned t=4u;t<=16u;++t) {
        start_track(t,0u);
        pause_game();
        const uint32_t saved=req_stat(NULL,NULL);
        stopped();
        CHECK(req_stat(NULL,NULL)==saved);
        finish(request(KUI_RETAIL_GD_RELEASE,0,0,0,0));
        beats(60u);
        running(t);
        CHECK(req_stat(NULL,NULL)>saved);
        pause_game();
        start_track(t,80u); /* resume the same track before the next heartbeat */
        finish(request(KUI_RETAIL_GD_SEEK,45123u+150u,0,0,0));
        stopped();
        CHECK(D.state==KUI_TOY_CDDA_IDLE && R.shared.service.position_lba==45123u);
        start_track(t,5u);
        CHECK(call(KUI_GD_RESET,0,0)==0);
        movie_complete();
        stopped();
        CHECK(D.state==KUI_TOY_CDDA_IDLE);
    }
}
static void repeats(void) {
    for(unsigned t=6u;t<=9u;t+=3u) {
        const uint32_t laps=D.laps, fad=tracks[t-1].track.start_lba+150u;
        ++plays2;
        finish(request(KUI_RETAIL_GD_PLAY2,fad,fad+225u,15u,0u));
        /* Skip four heartbeat visits at a time, well below a full ring. */
        for(unsigned i=0u;i<10u;i++) {
            beats(60u);
            running(t);
            due+=4u*13021u;
        }
        CHECK(D.laps==laps+3u);
        finish(request(KUI_GD_STOP,0,0,0,0));
        stopped();
        CHECK(D.state==KUI_TOY_CDDA_IDLE);
    }
}
int main(int argc,char **argv) {
    CHECK(argc==3);
    streams=(unsigned)atoi(argv[1]);
    const int slot=atoi(argv[2]);
    count_at=0x12418u; slow=false; spare=0x16000u; pair[0]=62u; pair[1]=63u;
    memset(ram,0x5a,sizeof ram);
    CHECK(fread(ram,1,KEPT,stdin)==KEPT);
    memcpy(&count_base,ram+count_at,4);
    fresh();
    twin_on=false;
    if(slot==7)aggregate(9u,7u,3u,10u,2u);
    else if(slot==10)aggregate(6u,14u,4u,20u,5u);
    else if(slot==1)repeats();
    else controls();
    CHECK(!O.restarts && !O.takes && !O.underruns);
    CHECK(key_ons==(streams?(slot==7?20u:slot==10?36u:slot==1?4u:104u):0u));
    printf("PASS streams=%u schedule=%d play=%u play2=%u pause=%u reads=%u beats=%u projections=%u laps=%u playback_checks=%u key_ons=%lu underruns=%u faults=%u restarts=%u\n",
           streams,slot,plays,plays2,pauses,reads,total_beats,D.projections,D.laps,count,key_ons,O.underruns,O.faults,O.restarts);
    return 0;
}
