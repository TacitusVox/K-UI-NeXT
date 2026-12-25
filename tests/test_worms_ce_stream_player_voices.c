/* SPDX-License-Identifier: GPL-3.0-only */
/* The player on a DSOUND build whose finished buffers keep their voices
 * (KUI_WORMS_CE_DSOUND_KEEPS_VOICES in kui/wince_cdda_worms_dlls.h): Worms
 * Armageddon's copy and Stop cases with that build, then the two decisions that
 * read a buffer's state word, the end of a stop and the voices free for a start. */
#define KUI_ARMADA_CE_STREAM 1
#define KUI_RETAIL_CE 1
#define KUI_WINCE_CDDA_WORMS_KERNEL KUI_WINCE_CDDA_WORMS_KERNEL_SEGA_RALLY_2_JPN
#define WORMS_COPY_MAIN fixture_cases
#include "test_worms_ce_stream_copy.c"
#if !KEEPS_VOICES
#error "This build gives the voices back"
#endif

#define OTHER UINT32_C(0x06120000)
#define PLAYING 4u
#define IDLE 1u
#define UNREADABLE UINT32_MAX
static uint32_t own_state=PLAYING,other_state[16];
/* The sweep in this many GetStatus calls ends the stop's buffer. */
static unsigned idle_after=UINT32_MAX;
bool kui_armada_ce_stream_player_test_state(uint32_t buffer,uint32_t *value) {
    if(buffer==BUFFER) *value=status_calls>=idle_after?IDLE:own_state;
    else {
        CHECK(buffer>=OTHER && buffer<OTHER+0x1000u && !(buffer&0xffu));
        *value=other_state[(buffer-OTHER)/0x100u];
    }
    return *value!=UNREADABLE;
}
/* Every entry belongs to another buffer with this state. */
static void others(uint32_t state) {
    for(unsigned i=0;i<16u;i++) {
        /* The table holds the game's own form of the pointer too. */
        stop_owners[i]=(OTHER+0x100u*i)&(i&1u?0x01ffffffu:UINT32_MAX);other_state[i]=state;
    }
}
static void playing(void) {
    memset(stop_owners,0,sizeof(stop_owners));stop_active=0u;status_calls=0u;
    status_clears_owners=false;own_state=PLAYING;idle_after=UINT32_MAX;
    reset(true,128u);prime();
    others(PLAYING);stop_owners[0]=BUFFER;stop_owners[3]=BUFFER&0x01ffffffu;
}
static void stop(void) {
    stop_active=9u;(void)kui_armada_ce_excerpt_queue(NULL,33u,0,0,0);CHECK(control());
    CHECK(stopped() && player.model.stop_needed && bus.stops==1u && !status_calls && player.stop_voice_mask==9u);
}
static void visits(unsigned count) {while(count--) {bus.now+=20u;visit();CHECK(!player.disabled);}}
static void play(void) {(void)kui_armada_ce_excerpt_queue(NULL,20u,1u,1u,15u);visits(40u);}
int main(void) {
    char program[]="voices";char *arguments[2]={program,NULL};
    CHECK(!fixture_cases(1,arguments));
    void *source=mmap((void *)(uintptr_t)KUI_ARMADA_CE_EXCERPT_POOL_BEGIN,512u*1024u,
        PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);
    void *host=mmap((void *)(uintptr_t)HOST,0x60000u,PROT_READ|PROT_WRITE,
        MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);
    CHECK(source!=MAP_FAILED && host!=MAP_FAILED);
    /* A stop ends when the callback has read its last and the sweep has made
     * the buffer idle; the entries stay the buffer's own. */
    playing();stop();idle_after=2u;
    CHECK(stopped() && player.model.stop_needed && !status_calls);
    stop_active=0u;
    CHECK(stopped() && player.model.stop_needed && status_calls==1u);
    CHECK(stopped() && !player.model.stop_needed && status_calls==2u && bus.stops==1u &&
        !player.stop_requested_epoch && !player.stop_voice_mask && !player.model.native_running);
    CHECK(stop_owners[0]==BUFFER);++cases;
    /* The next start has only those two voices, and they are enough. */
    play();
    CHECK(bus.plays==2u && player.stats.free_voices==2u &&
        player.model.state==KUI_ARMADA_CE_STREAM_PLAYING);++cases;
    /* An idle buffer whose last read the callback has not finished still waits. */
    playing();stop();idle_after=0u;stop_active=1u;
    CHECK(stopped() && player.model.stop_needed && !status_calls);
    stop_active=0u;CHECK(stopped() && !player.model.stop_needed);++cases;
    /* The game took the voices for its own sounds: one of them idle is not
     * enough, two are. A buffer that cannot be read is not free. */
    others(PLAYING);own_state=0u;idle_after=UINT32_MAX;
    uint32_t refused=player.stats.refused;
    other_state[5]=IDLE;other_state[6]=UNREADABLE;play();
    CHECK(bus.plays==1u && player.stats.free_voices==1u && player.stats.refused>refused);
    other_state[9]=IDLE;visits(1u);
    CHECK(bus.plays==2u && player.stats.free_voices==2u);++cases;
    /* The player's own state must be readable to end a stop. */
    playing();stop();stop_active=0u;own_state=UNREADABLE;
    CHECK(!stopped() && player.model.stop_needed && player.stats.status==KUI_ARMADA_CE_EXCERPT_COPY);++cases;
    CHECK(munmap(source,512u*1024u)==0 && munmap(host,0x60000u)==0);
    printf("PASS CD music player with kept voices: %u cases, %u checks\n",cases,checks);
    return 0;
}
