/* SPDX-License-Identifier: GPL-3.0-only */
/* The player with the game's sound restart (KUI_CE_CDDA_SOUND_RESTART): the
 * existing player fixtures (Worms Armageddon's copy and Stop cases, or with
 * RESTART_WHOLE_FIXTURE every case of the common player), with the restart
 * unit's calls recorded, then a device it takes over and one it refuses. The
 * unit itself has tests/test_armada_ce_stream_restart.c. */
#define KUI_ARMADA_CE_STREAM 1
#define KUI_RETAIL_CE 1
#define KUI_ARMADA_CE_STREAM_RESTART 1
#if RESTART_WHOLE_FIXTURE
#define main fixture_cases
#include "test_armada_ce_stream_player.c"
#undef main
#else
#define WORMS_COPY_MAIN fixture_cases
#include "test_worms_ce_stream_copy.c"
#endif

#define TABLE_COPY (SLOT|UINT32_C(0x00200140)) /* In the worker's page. */
#define SNDCORE_BASE UINT32_C(0x03d50000)
static uint32_t table,device_word;
static unsigned installs,buffers,visits;
static bool refuse_device;
uint32_t kui_armada_ce_stream_sndcore_base(void) { return SNDCORE_BASE; }
bool kui_armada_ce_stream_restart_install(
    const struct kui_armada_ce_excerpt_binding *binding,uint32_t sndcore_base,
    struct kui_armada_ce_stream_native *native) {
    /* Between the player's own reference and its buffer, and once. */
    CHECK(binding==&player.binding && sndcore_base==SNDCORE_BASE && native==&player.native);
    CHECK(player.stats.device_reference==1u && !player.stats.buffer && !buffers);
    CHECK(!bus.consumer && !bus.control && !installs);++installs;
    if(refuse_device) return false;
    table=TABLE_COPY;return true;
}
void kui_armada_ce_stream_restart_buffer(uint32_t buffer) {
    CHECK(installs==1u && buffer==BUFFER && !bus.consumer && !bus.control);++buffers;
}
void kui_armada_ce_stream_restart_visit(void) {
    CHECK(!bus.consumer && !bus.control && !bus.lock_held);++visits;
}
uint32_t kui_armada_ce_stream_restart_table(void) { return table; }
uint32_t kui_armada_ce_stream_restart_original(void) { return table?DS+0x116cu:0u; }
void kui_armada_ce_stream_restart_counts(struct kui_armada_ce_stream_restart_counts *out) {
    CHECK(out);*out=(struct kui_armada_ce_stream_restart_counts){7u,28u,3u};
}
uint32_t kui_armada_ce_stream_player_test_device_word(uint32_t original) {
    return device_word?device_word:table?table:original;
}
void kui_armada_ce_stream_player_test_restart_reset(void) {
    table=device_word=0u;installs=buffers=visits=0u;
}
int main(int argc,char **argv) {
    char program[]="restart";char *arguments[2]={program,NULL};
    (void)argc;(void)argv;CHECK(!fixture_cases(1,arguments));
    void *source=mmap((void *)(uintptr_t)KUI_ARMADA_CE_EXCERPT_POOL_BEGIN,512u*1024u,
        PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED,-1,0);
    void *host=mmap((void *)(uintptr_t)HOST,0x60000u,PROT_READ|PROT_WRITE,
        MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED,-1,0);
    CHECK(source!=MAP_FAILED && host!=MAP_FAILED);
    for(unsigned refused=0;refused<2u;refused++) {
        refuse_device=refused!=0u;
        reset(true,128u);
        CHECK(guard() && !installs && !visits);
        prime();
        CHECK(installs==1u && buffers==1u && visits && table==(refused?0u:TABLE_COPY));
        unsigned before=visits;advance(4096u);CHECK(visits==before+1u && installs==1u && !player.disabled);
        /* The device's first word is exactly the copy, or exactly the
         * original where the copy was refused. */
        device_word=refused?TABLE_COPY:DS+0x116cu;
        CHECK(!guard() && player.fault[0]==STREAM_FAULT_DEVICE && player.fault[1]==DEVICE &&
            player.fault[2]==device_word && player.fault[3]==(refused?DS+0x116cu:TABLE_COPY));
        device_word=0u;CHECK(guard());++cases;
    }
    /* The report's third row: the restarts, and the pieces freed with the
     * lists that could not be followed above them. Nothing else changes. */
    struct kui_armada_ce_excerpt_snapshot shown,held;
    player.stats.caller_sr=0x40000000u;player.stats.caller_fpscr=0x40000u;
    copy_bytes(&held,&player.stats,sizeof(held));
    kui_armada_ce_excerpt_snapshot(&shown);
    CHECK(shown.caller_sr==7u && shown.caller_fpscr==(3u<<16|28u));
    shown.caller_sr=held.caller_sr;shown.caller_fpscr=held.caller_fpscr;
    CHECK(!memcmp(&shown,&held,sizeof(held)));
    kui_armada_ce_excerpt_snapshot(NULL);++cases;
    printf("PASS CD music player with the game's sound restart: %u cases, %u checks\n",cases,checks);
    return 0;
}
