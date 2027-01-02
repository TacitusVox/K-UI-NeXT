/* SPDX-License-Identifier: GPL-3.0-only */
#include "kui/armada_ce_stream_transport.h"
#include "kui/armada_ce_stream_seed.h"
#include "kui/armada_ce_stream_model.h"
#if KUI_CE_REPORT_TICK
#include "kui/armada_ce_stream_report.h"
#endif
#include "kui/retail_cursor.h"
#include "retail_async.h"
#include <string.h>
#if KUI_ARMADA_CE_PLAY_TIMING
#include "kui/gd_service.h"
#endif
#if KUI_ARMADA_CE_VMU_WRITE_RUNTIME
#include "kui/retail_loader_layout.h"
#define VMU_LOW_DATA_END KUI_RETAIL_CE_ASYNC_LIMIT
#else
#define VMU_LOW_DATA_END 0x8c00d800u
#endif

#if KUI_ARMADA_CE_STREAM_RUNS
#if KUI_ARMADA_CE_CDDA_VMU
#error "The combined music and VMU module keeps its spill in the runs' bank"
#endif
#include "sci_stream_check.h"
/* docs/wince-music-runs.md. A run is one reception of a job's blocks into
 * the pool's work bank: the token, the 512 bytes and the CRC16 of each, and
 * the card's gaps between them. RUN_SPARE: the card's wait after CMD18 and
 * its gaps; a run that they outlast is continued by the next one. */
#define RUN_BANK KUI_ARMADA_CE_STREAM_WORK_BEGIN
#define RUN_BANK_BYTES (KUI_ARMADA_CE_STREAM_WORK_END-KUI_ARMADA_CE_STREAM_WORK_BEGIN)
#define RUN_SPARE 1024u
#define RUN_WIRE_BLOCK 515u
#define RUN_LEAST 4u /* fewer blocks: the blocks' own receptions */
#define RUN_PARTS 12u /* receptions of one run */
#define RUN_STILL 16u /* worker looks at a reception that stores nothing */
#ifndef KUI_ARMADA_CE_STREAM_TRANSPORT_TEST
#define run_byte(at) (((const uint8_t *)RUN_BANK)[at])
#define run_block(at) ((const uint8_t *)RUN_BANK+(at))
static void run_purge(uint32_t at,uint32_t bytes) {
    for(uint32_t end=at+bytes;at<end;at+=32u)
        __asm__ __volatile__("ocbp @%0" : : "r"(RUN_BANK+at) : "memory");
}
static uint32_t run_mask(void) {
    uint32_t sr;
    __asm__ __volatile__("stc sr,%0" : "=r"(sr));
    __asm__ __volatile__("ldc %0,sr" : : "r"(sr|0xf0u) : "memory");
    return sr;
}
static void run_unmask(uint32_t sr) { __asm__ __volatile__("ldc %0,sr" : : "r"(sr) : "memory"); }
#else
/* The host model owns the bank, its cache and the interrupts that arrive
 * wherever the worker has them enabled. */
extern uint8_t kui_armada_ce_run_test_byte(uint32_t at);
extern const uint8_t *kui_armada_ce_run_test_block(uint32_t at);
extern void kui_armada_ce_run_test_purge(uint32_t at,uint32_t bytes);
extern uint32_t kui_armada_ce_run_test_mask(void);
extern void kui_armada_ce_run_test_unmask(uint32_t);
#define run_byte kui_armada_ce_run_test_byte
#define run_block kui_armada_ce_run_test_block
#define run_purge kui_armada_ce_run_test_purge
#define run_mask kui_armada_ce_run_test_mask
#define run_unmask kui_armada_ce_run_test_unmask
#endif
#endif
#define DATA_QUANTUM 16u
#define AUDIO_QUANTUM 8u
/* A16-sector2352-byte source job can touch one unaligned partial block at
 * each end. Let its urgent grant finish before returning SCI to DATA. */
#define AUDIO_URGENT_QUANTUM ((KUI_ARMADA_CE_STREAM_BATCH_BYTES+1022u)/512u)
#define AUDIO_URGENT_ENTER_BYTES 176400u
#define AUDIO_URGENT_EXIT_BYTES 264600u
#if KUI_ARMADA_CE_STREAM_EMERGENCY_PIO
/* The source worker's programmed receptions are an emergency only: while
 * the music plays with at most half a second of fresh PCM, until it has a
 * second again. Urgency alone keeps its longer grants; the worker's visit
 * then restarts a stalled reception by DMA, as the IRQ and DATA pumps do. */
#define AUDIO_PIO_ENTER_BYTES 88200u
#define AUDIO_PIO_EXIT_BYTES 176400u
#endif
#define TOKEN_LIMIT 65536u
#if KUI_ARMADA_CE_STREAM_CHAIN
#if !KUI_CE_SCI_SLOW_AFTER_OVERRUN || !KUI_SCI_STREAM_TOKEN_SLICED
#error "The music chain reads the reader's slow window: build the controller with the reader's slow-after-overrun switch"
#endif
/* The music's card stream restarts inside the pump that needs it (an
 * interrupt, a GD call's idle visit or a data block's yield), not at the
 * worker's next visit: a restart's token search, which takes about 330
 * bytes after CMD18, continues for up to CHAIN_SLICES more 256-byte slices,
 * and an overrun at the fast clock is refetched by DMA at the slower clock
 * while its window is armed, as the game's reads are. An overrun at the
 * slow clock and a second failure keep the programmed refetch. */
#define CHAIN_SLICES 8u
#define SLOW_LEFT 0x7fu
#endif
#define RETRIES 8u
#define OWNER_NONE 0u
#define OWNER_DATA 1u
#define OWNER_AUDIO 2u
struct held_block { uint32_t used,lba,result; uint8_t bytes[512]; };
static struct {
    struct kui_armada_ce_stream_bus bus;
    const struct kui_retail_manifest *map;
    uintptr_t first,end,destination;
    struct kui_retail_cursor cursor;
    struct kui_armada_ce_stream_transport_snapshot stats;
    struct held_block held[2];
    uint32_t initialized,generation,data_token,data_credit,audio_credit,cancelled,early_polled,urgent;
#if KUI_ARMADA_CE_VMU_WRITE_RUNTIME
    uint32_t vmu_loan;
#endif
#if KUI_ARMADA_CE_PLAY_TIMING
    uint32_t play_grants; /* Diagnostic: music grants while a game read was active. */
#endif
#if KUI_ARMADA_CE_STREAM_EMERGENCY_PIO
    uint32_t pio; /* The source worker may receive by programmed transfers. */
#endif
#if KUI_ARMADA_CE_STREAM_RUNS
    /* A run is one or more receptions, its parts, one behind the other in
     * the bank: a lost byte or a game read ends a part, and whoever pumps
     * next, the interrupt first, starts another at the first block the bank
     * does not hold. No part waits for the worker.
     * live: the last part's reception holds the card. held: the bank is not
     * sorted out yet; the cursor then belongs to the worker alone. over: no
     * further part. single: the next block comes by its own reception.
     * first, blocks: what the run is to bring. got: the whole blocks of the
     * parts that have ended. part, parsed, sorted: the worker's place. */
    struct {
        uint32_t live,held,single,over,slow,still,stored;
        uint32_t first,blocks,got,part,parsed,sorted;
        uint32_t parts;
        struct {uint32_t at,end;} list[RUN_PARTS];
        uint32_t runs,extra,slow_parts,cuts,bad; /* totals */
    } run;
#endif
} t;
#ifdef KUI_ARMADA_CE_STREAM_TRANSPORT_TEST
void kui_armada_ce_stream_transport_test_reset(void) { memset(&t,0,sizeof(t)); }
#endif

void kui_armada_ce_stream_transport_priority(uint32_t fresh_bytes,bool active) {
    if(!active || fresh_bytes>=AUDIO_URGENT_EXIT_BYTES) t.urgent=0u;
    else if(fresh_bytes<=AUDIO_URGENT_ENTER_BYTES) t.urgent=1u;
}
bool kui_armada_ce_stream_transport_urgent(void) { return t.urgent!=0u; }
#if KUI_ARMADA_CE_STREAM_EMERGENCY_PIO
void kui_armada_ce_stream_transport_pio_floor(uint32_t fresh_bytes,bool playing) {
    if(!playing || fresh_bytes>=AUDIO_PIO_EXIT_BYTES) t.pio=0u;
    else if(fresh_bytes<=AUDIO_PIO_ENTER_BYTES) t.pio=1u;
}
bool kui_armada_ce_stream_transport_pio(void) { return t.pio!=0u; }
#define WORKER_PIO t.pio
#else
#define WORKER_PIO t.urgent
#endif
bool kui_armada_ce_stream_transport_worker_can_pump(void) {
#if KUI_ARMADA_CE_VMU_WRITE_RUNTIME
    if(t.vmu_loan) return false;
#endif
    return t.stats.attached && t.stats.status==KUI_ARMADA_CE_STREAM_TRANSPORT_PENDING &&
        t.stats.owner==OWNER_AUDIO && !t.cancelled && !t.bus.busy();
}

static bool span(uintptr_t address,uintptr_t first,uintptr_t end,size_t bytes) {
    return address>=first && address<end && bytes<=end-address;
}
#ifndef KUI_ARMADA_CE_STREAM_TRANSPORT_TEST
static bool low_code(uintptr_t address) {
    return !(address&1u) && address>=0x8c008300u && address<0x8c00d800u;
}
#endif
static bool __attribute__((noinline)) bus_valid(const struct kui_armada_ce_stream_bus *b) {
#ifndef KUI_ARMADA_CE_STREAM_TRANSPORT_TEST
    if(!b || ((uintptr_t)b&3u) ||
       !span((uintptr_t)b,0x8c008300u,0x8c00d800u,sizeof(*b))) return false;
#endif
    if(!b || b->version!=KUI_ARMADA_CE_STREAM_BUS_VERSION || b->bytes!=sizeof(*b) ||
       !b->region || !b->open || !b->hook || !b->unhook || !b->wake || !b->busy || !b->ready ||
       !b->poll || !b->wait || !b->fetch || !b->take || !b->discard || !b->token_budget) return false;
#if KUI_ARMADA_CE_STREAM_RUNS
    if(!b->run || !b->stored) return false;
#endif
#ifndef KUI_ARMADA_CE_STREAM_TRANSPORT_TEST
    if(((uintptr_t)b->region&3u) ||
       !span((uintptr_t)b->region,0x8c008300u,VMU_LOW_DATA_END,sizeof(*b->region))) return false;
    if(!low_code((uintptr_t)b->open) || !low_code((uintptr_t)b->hook) ||
       !low_code((uintptr_t)b->unhook) || !low_code((uintptr_t)b->wake) || !low_code((uintptr_t)b->busy) ||
       !low_code((uintptr_t)b->ready) || !low_code((uintptr_t)b->poll) ||
       !low_code((uintptr_t)b->wait) || !low_code((uintptr_t)b->fetch) ||
       !low_code((uintptr_t)b->take) || !low_code((uintptr_t)b->discard) ||
       !low_code((uintptr_t)b->token_budget)) return false;
#if KUI_ARMADA_CE_STREAM_RUNS
    if(!low_code((uintptr_t)b->run) || !low_code((uintptr_t)b->stored)) return false;
#endif
#endif
    return true;
}
static struct kui_retail_async *data(void) { return &t.bus.region->engine; }
static bool data_active(void) {
    struct kui_retail_async *e=data();
    return e->active && !e->failed && t.bus.region->shared.service.pending &&
        e->token==t.bus.region->shared.service.token;
}
static void discard_holds(void) {
    t.held[0].used=t.held[1].used=0;
    t.data_token=data()->token;
}
#if KUI_ARMADA_CE_PLAY_TIMING
static bool play_reading(uint32_t command) {
    return command==KUI_GD_PIOREAD || command==KUI_GD_DMAREAD ||
        command==KUI_RETAIL_GD_DMAREAD_STREAM || command==KUI_RETAIL_GD_PIOREAD_STREAM;
}
/* Diagnostic: the service's request as each attached bus event finds it,
 * read only. The pinned event function's first call is refresh_holds, so
 * this sees every event: a data block event follows the block's feed, and
 * the engine's cursor for the service's request is complete from the event
 * after its last card block until the next request starts. */
static __attribute__((noinline)) void play_observe(void) {
    const struct kui_retail_gd *s=&t.bus.region->shared.service;
    const struct kui_retail_async *e=data();
    kui_armada_ce_play_read(s->token,s->pending!=0u,play_reading(s->command),s->count,
        e->token==s->token && e->cursor.done==e->cursor.count,t.play_grants);
}
#endif
#if KUI_ARMADA_CE_STREAM_CHAIN
/* The reader's slow window (sci_stream.c): receptions still to run at
 * 6.25 MHz. Read only; the same field in every build of this layout. */
static bool slow_pending(void) {
    return (t.bus.region->shared.stream.slow & SLOW_LEFT)!=0u;
}
#endif
#if KUI_ARMADA_CE_PROGRAM_CHANGE
/* include/kui/armada_ce_program_change.h. The places the stage found, taken
 * over at the first visit, and how often each answer was given. */
#include "kui/armada_ce_program_change.h"
static struct {
    uint32_t begun,count,changed,refused,files,kib,card_lba[KUI_CE_PROGRAM_PLACES];
    uint16_t at[KUI_CE_PROGRAM_PLACES],change[KUI_CE_PROGRAM_PLACES];
} program;
#ifdef KUI_ARMADA_CE_STREAM_TRANSPORT_TEST
extern const struct kui_ce_program_seed *kui_ce_program_test_seed(void);
#define PROGRAM_SEED kui_ce_program_test_seed()
#else
#define PROGRAM_SEED ((const struct kui_ce_program_seed *)KUI_CE_PROGRAM_SEED_P2)
#endif
static void program_begin(void) {
    const struct kui_ce_program_seed *seed=PROGRAM_SEED;
    program.begun=1u;
    if(seed->magic[0]!=KUI_CE_PROGRAM_MAGIC0 || seed->magic[1]!=KUI_CE_PROGRAM_MAGIC1 ||
       kui_retail_crc32(0u,(const void *)seed,offsetof(struct kui_ce_program_seed,crc32))!=seed->crc32 ||
       seed->count>KUI_CE_PROGRAM_PLACES) return;
    for(unsigned i=0;i<seed->count;i++) {
        uint32_t at=seed->place[i].at,change=seed->place[i].change;
        if(change>=KUI_CE_PROGRAM_CHANGES || at+kui_ce_program_changes[change].changed*2u>512u) return;
        program.card_lba[i]=seed->place[i].card_lba;
        program.at[i]=(uint16_t)at;program.change[i]=(uint16_t)change;
    }
    program.files=seed->files;program.kib=seed->kib;program.count=seed->count;
}
/* The pinned event function's first call is refresh_holds: so the block that
 * the reader is about to take, once it is in and its checksum holds, is held
 * here first as park_data holds one for the music, and changed in that copy.
 * DATA_TAKE then hands it to the reader in place of its own take. */
static __attribute__((noinline)) void program_visit(void) {
    if(!program.begun) program_begin();
    uint32_t lba=data()->cursor.block;
    for(unsigned i=0;i<program.count;i++) {
        const struct kui_ce_program_change *c=&kui_ce_program_changes[program.change[i]];
        bool held=false;
        struct held_block *room=NULL;
        for(unsigned h=0;h<2u;h++) {
            struct held_block *b=&t.held[h];
            if(!b->used) {room=b;continue;}
            if(b->lba!=program.card_lba[i]) continue;
            held=true;
            uint8_t *code=b->bytes+program.at[i];
            uint32_t bytes=c->changed*2u;
            if(b->result!=KUI_SCI_STREAM_OK || !memcmp(code,c->now,bytes)) continue;
            if(!memcmp(code,c->code+c->first,bytes)) {memcpy(code,c->now,bytes);++program.changed;}
            else ++program.refused;
        }
        if(held || !room || lba!=program.card_lba[i] || !data_active()) continue;
        enum kui_sci_stream_result result=KUI_SCI_STREAM_PENDING;
        const uint8_t *block=t.bus.take(lba,&result);
        if(!block && result==KUI_SCI_STREAM_PENDING) continue; /* not in yet */
        if(!block && result==KUI_SCI_STREAM_OK) result=KUI_SCI_STREAM_RESET;
        room->lba=lba;room->result=result;room->used=1u;
        if(block) {memcpy(room->bytes,block,512u);i--;} /* and change it */
    }
}
void kui_armada_ce_stream_transport_program(uint32_t out[5]) {
    out[0]=program.count;out[1]=program.changed;out[2]=program.refused;out[3]=program.files;out[4]=program.kib;
}
#endif
static void refresh_holds(void) {
    if(t.data_token!=data()->token) discard_holds();
#if KUI_ARMADA_CE_PROGRAM_CHANGE
    program_visit();
#endif
#if KUI_CE_REPORT_TICK
    kui_ce_report_attend();
#endif
#if KUI_ARMADA_CE_PLAY_TIMING
    play_observe();
#endif
}
static void audio_failure(uint32_t result) {
    if(result==KUI_SCI_STREAM_OVERRUN) t.early_polled=1u;
    ++t.stats.retries;
    if(t.stats.retries>RETRIES || result==KUI_SCI_STREAM_RESET || result==KUI_SCI_STREAM_BUSY)
        t.stats.status=KUI_ARMADA_CE_STREAM_TRANSPORT_IO;
}
static void write_audio(void *unused,uint32_t offset,const uint8_t *bytes,uint32_t count) {
    (void)unused;
    if(t.cancelled || offset!=t.stats.bytes || count>t.stats.total-t.stats.bytes) {
        t.stats.status=KUI_ARMADA_CE_STREAM_TRANSPORT_IO;return;
    }
    memcpy((void *)(t.destination+offset),bytes,count);t.stats.bytes+=count;
}
bool kui_armada_ce_stream_transport_init(const struct kui_retail_manifest *map,
    uintptr_t first,uintptr_t end) {
    if(t.initialized || !map || first>=end || (first&3u) ||
       kui_retail_manifest_validate(map)!=KUI_GAME_OK) return false;
#ifndef KUI_ARMADA_CE_STREAM_TRANSPORT_TEST
    if(!((first==KUI_ARMADA_CE_STREAM_SOURCE_BEGIN &&
          end==KUI_ARMADA_CE_STREAM_SOURCE_BEGIN+KUI_ARMADA_CE_STREAM_SOURCE_BYTES)
#if !KUI_ARMADA_CE_CDDA_VMU
         || (first==KUI_ARMADA_CE_STREAM_WORK_BEGIN && end==KUI_ARMADA_CE_STREAM_WORK_END)
#endif
        )) return false;
#endif
    t.map=map;t.first=first;t.end=end;t.initialized=1u;return true;
}
enum kui_armada_ce_stream_transport_status kui_armada_ce_stream_transport_submit(
    uint32_t epoch,uint32_t lba,uint32_t sectors,uintptr_t destination,uint32_t capacity) {
    if(!t.initialized || !t.stats.attached || !epoch || !sectors || sectors>64u ||
       sectors>UINT32_MAX/2352u || (destination&3u) || capacity<sectors*2352u ||
       !span(destination,t.first,t.end,sectors*2352u)) return KUI_ARMADA_CE_STREAM_TRANSPORT_ARGUMENT;
    if(epoch<=t.generation) return KUI_ARMADA_CE_STREAM_TRANSPORT_STALE;
#if KUI_ARMADA_CE_VMU_WRITE_RUNTIME
    if(t.vmu_loan) return KUI_ARMADA_CE_STREAM_TRANSPORT_BUSY;
#endif
    if(t.stats.status==KUI_ARMADA_CE_STREAM_TRANSPORT_PENDING || t.stats.owner==OWNER_AUDIO)
        return KUI_ARMADA_CE_STREAM_TRANSPORT_BUSY;
    if(kui_retail_image_check_validated(t.map,lba,sectors,KUI_GAME_SECTOR_RAW)!=KUI_GAME_OK)
        return KUI_ARMADA_CE_STREAM_TRANSPORT_ARGUMENT;
    /* RAW accepts data too; this transport is restricted to backed audio. */
    for(uint32_t n=0;n<sectors;n++) {
        bool found=false;
        for(uint32_t i=0;i<t.map->track_count;i++) {
            const struct kui_retail_track *track=&t.map->slots[i].track;
            if(lba+n>=track->start_lba && lba+n<track->end_lba) {
                if(kui_retail_track_control(track) || !track->extent_count)
                    return KUI_ARMADA_CE_STREAM_TRANSPORT_ARGUMENT;
                found=true;break;
            }
        }
        if(!found) return KUI_ARMADA_CE_STREAM_TRANSPORT_ARGUMENT;
    }
    if(kui_retail_cursor_begin(&t.cursor,t.map,lba,sectors,KUI_GAME_SECTOR_RAW,write_audio,NULL)!=KUI_GAME_OK)
        return KUI_ARMADA_CE_STREAM_TRANSPORT_ARGUMENT;
    t.destination=destination;t.generation=epoch;t.cancelled=t.early_polled=0;
    t.stats.epoch=epoch;t.stats.bytes=0;t.stats.total=sectors*2352u;
#if KUI_ARMADA_CE_STREAM_RUNS
    t.run.held=t.run.single=0; /* no reception is in flight: the owner is not AUDIO */
#endif
    t.stats.retries=0;t.stats.status=KUI_ARMADA_CE_STREAM_TRANSPORT_PENDING;
    return KUI_ARMADA_CE_STREAM_TRANSPORT_PENDING;
}
/* End at most one reception. The synchronous DATA fence may wait for that
 * block only. The worker and IRQ never call wait. */
static uint32_t finish(bool wait) {
    if(!t.bus.busy()) return KUI_SCI_STREAM_OK;
    uint32_t result=t.bus.poll(true);
    if(t.bus.busy() && result==KUI_SCI_STREAM_PENDING && wait) result=t.bus.wait();
    return result;
}
static void park_data(uint32_t poll_result) {
    refresh_holds();
    if(!data_active()) return;
    uint32_t lba=data()->cursor.block;
    for(unsigned n=0;n<2u;n++) {
        if(n && data()->cursor.run<2u) break;
        bool exists=false;
        for(unsigned h=0;h<2u;h++) if(t.held[h].used && t.held[h].lba==lba+n) exists=true;
        if(exists) continue;
        enum kui_sci_stream_result result=KUI_SCI_STREAM_PENDING;
        const uint8_t *block=t.bus.take(lba+n,&result);
        if(!n && poll_result>KUI_SCI_STREAM_BUSY && !block) result=(enum kui_sci_stream_result)poll_result;
        if(!block && result==KUI_SCI_STREAM_OK) result=KUI_SCI_STREAM_RESET;
        if(!block && result==KUI_SCI_STREAM_PENDING) continue;
        for(unsigned h=0;h<2u;h++) if(!t.held[h].used) {
            t.held[h].lba=lba+n;t.held[h].result=result;t.held[h].used=1u;
            if(block) memcpy(t.held[h].bytes,block,512u);
            ++t.stats.holds;break;
        }
    }
}
static bool audio_grant(void) {
    if(t.stats.owner==OWNER_AUDIO) return true;
    if(data_active() && data()->spill_bytes<=KUI_RETAIL_ASYNC_SPILL_BYTES-512u &&
       t.data_credit<DATA_QUANTUM) return false;
    enum kui_sci_stream_result result=(enum kui_sci_stream_result)finish(false);
    if(t.bus.busy()) return false;
    park_data(result);t.bus.discard();
    t.stats.owner=OWNER_AUDIO;
    t.audio_credit=t.urgent?AUDIO_URGENT_QUANTUM:AUDIO_QUANTUM;t.data_credit=0;
#if KUI_ARMADA_CE_PLAY_TIMING
    if(data_active()) ++t.play_grants;
#endif
    return true;
}
static void release_audio(void) {
    t.bus.discard();t.stats.owner=OWNER_NONE;t.audio_credit=0;
    if(!t.bus.busy()) t.bus.unhook();
    if(data_active()) t.bus.wake();
}
#if KUI_ARMADA_CE_STREAM_RUNS
/* Runs are for a card the game is not reading from: against a read of the
 * game's the music keeps its block receptions and their quotas, and so it
 * does in an emergency, when the worker may receive by itself. */
static bool run_may(void) {
#if KUI_ARMADA_CE_STREAM_EMERGENCY_PIO
    if(t.pio) return false;
#endif
    return !data_active();
}
static bool run_wanted(void) {
    return !t.run.single && t.cursor.run>=RUN_LEAST && run_may();
}
/* From at, the bank's next whole block below end: the place of its 512
 * bytes. 0: none (at is never a block's own place). *junk: something else
 * stands where its token should. */
static uint32_t run_next(uint32_t at,uint32_t end,bool *junk) {
    while(at<end && run_byte(at)==0xffu) ++at;
    if(at>=end) return 0;
    if(run_byte(at)!=0xfeu) {*junk=true;return 0;}
    return end-at>=515u ? at+1u : 0u;
}
/* Masked. The part's reception has ended: the card is free. Its whole
 * blocks are counted by their tokens; their checks are the worker's. */
static void run_over(uint32_t result,bool cut) {
    uint32_t n=t.run.parts-1u,at=t.run.list[n].at,had=t.run.got;
    bool junk=false;
    t.run.live=0;
    uint32_t end=at+t.bus.stored();
    t.run.list[n].end=end;
    while(t.run.got<t.run.blocks && (at=run_next(at,end,&junk))!=0u) {at+=514u;++t.run.got;}
    if(cut) ++t.run.cuts;
    /* Lost bytes come in clusters: the rest of the run at 6.25 MHz. A part
     * without a block that neither explains is the block's own to find out. */
    if(result==KUI_SCI_STREAM_OVERRUN && !t.run.slow) t.run.slow=1u;
    else if(!cut && t.run.got==had) t.run.over=1u;
    if(t.run.got>=t.run.blocks || t.run.parts>=RUN_PARTS || junk) t.run.over=1u;
    if(t.cancelled) t.run.held=0;
    release_audio();
}
/* Masked. The next part, if the run may have one and the card is free. */
static void run_part(void) {
    uint32_t n=t.run.parts,at=n?(t.run.list[n-1u].end+31u)&~31u:0u;
    uint32_t left=t.run.blocks-t.run.got,bytes=left*RUN_WIRE_BLOCK+RUN_SPARE;
    if(bytes>RUN_BANK_BYTES-at) bytes=RUN_BANK_BYTES-at;
    bytes&=~31u;
    if(bytes<RUN_WIRE_BLOCK+RUN_SPARE) {t.run.over=1u;return;}
    if(!data()->opened && !t.bus.open()) {t.stats.status=KUI_ARMADA_CE_STREAM_TRANSPORT_IO;return;}
    if(!audio_grant()) return;
    run_purge(at,bytes); /* never read since the last purge; its owner is this part */
    (void)t.bus.run(t.run.first+t.run.got,(uint32_t)RUN_BANK+at,bytes,t.run.slow!=0u);
    if(!t.bus.busy()) {
        t.run.over=1u;release_audio();
        if(!n) {t.run.held=0;t.run.single=1u;} /* nothing for the worker to sort */
        return;
    }
    t.run.list[n].at=t.run.list[n].end=at;t.run.parts=n+1u;
    t.run.live=1u;t.run.still=t.run.stored=0;
    if(n) ++t.run.extra;
    if(t.run.slow) ++t.run.slow_parts;
    t.bus.hook();
}
/* Masked, in any context: true while the music's next blocks are a run's. */
static bool run_pump(void) {
    if(t.run.live) {
        bool stop=t.cancelled || t.stats.status!=KUI_ARMADA_CE_STREAM_TRANSPORT_PENDING;
        uint32_t ended=stop?t.bus.wait():t.bus.poll(true);
        if(t.bus.busy()) return true;
        run_over(ended,false);
    }
    if(t.cancelled || t.stats.status!=KUI_ARMADA_CE_STREAM_TRANSPORT_PENDING) return t.run.held!=0u;
    if(!t.run.held) {
        if(t.stats.owner==OWNER_AUDIO || !run_wanted()) return false;
        t.run.held=1u;t.run.first=t.cursor.block;t.run.blocks=t.cursor.run;
        t.run.over=t.run.slow=t.run.got=t.run.part=t.run.parsed=t.run.sorted=t.run.parts=0;
        ++t.run.runs;
    }
    if(!t.run.over && run_may()) run_part();
    return t.run.held!=0u;
}
#endif
static enum kui_armada_ce_stream_transport_status pump(bool worker) {
#if KUI_ARMADA_CE_VMU_WRITE_RUNTIME
    /* A source worker bypasses the low GD entry guard. Its independent
     * storage gate must therefore precede every bus callback, not just DMA. */
    if(t.vmu_loan) return KUI_ARMADA_CE_STREAM_TRANSPORT_BUSY;
#endif
    if(!t.stats.attached) return KUI_ARMADA_CE_STREAM_TRANSPORT_ARGUMENT;
    t.bus.token_budget(true);
#if KUI_ARMADA_CE_STREAM_RUNS
    if(run_pump()) return (enum kui_armada_ce_stream_transport_status)t.stats.status;
#endif
    if(t.stats.owner==OWNER_AUDIO && (t.cancelled || t.stats.status!=KUI_ARMADA_CE_STREAM_TRANSPORT_PENDING)) {
        (void)finish(false);
        if(t.bus.busy()) return KUI_ARMADA_CE_STREAM_TRANSPORT_BUSY;
        release_audio();return (enum kui_armada_ce_stream_transport_status)t.stats.status;
    }
    if(t.stats.status!=KUI_ARMADA_CE_STREAM_TRANSPORT_PENDING)
        return (enum kui_armada_ce_stream_transport_status)t.stats.status;
    if(!data()->opened && !t.bus.open()) {t.stats.status=KUI_ARMADA_CE_STREAM_TRANSPORT_IO;return KUI_ARMADA_CE_STREAM_TRANSPORT_IO;}
    if(!audio_grant()) return KUI_ARMADA_CE_STREAM_TRANSPORT_PENDING;
    enum kui_sci_stream_result result=(enum kui_sci_stream_result)finish(false);
    if(t.bus.busy()) return KUI_ARMADA_CE_STREAM_TRANSPORT_PENDING;
    if(result>KUI_SCI_STREAM_BUSY) audio_failure(result);
    if(t.stats.status!=KUI_ARMADA_CE_STREAM_TRANSPORT_PENDING) {release_audio();return KUI_ARMADA_CE_STREAM_TRANSPORT_IO;}
    uint32_t lba=t.cursor.block;
    const uint8_t *block=t.bus.take(lba,&result);
    if(block) {
        t.stats.retries=0;t.early_polled=0;
        if(kui_retail_cursor_feed(&t.cursor,block)!=KUI_GAME_OK) t.stats.status=KUI_ARMADA_CE_STREAM_TRANSPORT_IO;
        ++t.stats.blocks;++t.stats.audio_blocks;
        if(t.audio_credit) --t.audio_credit;
#if KUI_ARMADA_CE_STREAM_RUNS
        t.run.single=0;
#endif
        if(t.cursor.done==t.cursor.count && t.stats.status==KUI_ARMADA_CE_STREAM_TRANSPORT_PENDING)
            t.stats.status=KUI_ARMADA_CE_STREAM_TRANSPORT_DONE;
#if KUI_ARMADA_CE_STREAM_RUNS
        if(t.stats.status==KUI_ARMADA_CE_STREAM_TRANSPORT_PENDING && run_wanted()) {
            release_audio();(void)run_pump();
            return (enum kui_armada_ce_stream_transport_status)t.stats.status;
        }
#endif
        if(t.stats.status!=KUI_ARMADA_CE_STREAM_TRANSPORT_PENDING ||
           (!t.audio_credit && data_active())) {
            release_audio();return (enum kui_armada_ce_stream_transport_status)t.stats.status;
        }
        lba=t.cursor.block;
    } else if(result==KUI_SCI_STREAM_CRC) audio_failure(result);
    if(t.stats.status!=KUI_ARMADA_CE_STREAM_TRANSPORT_PENDING) {release_audio();return KUI_ARMADA_CE_STREAM_TRANSPORT_IO;}
#if KUI_ARMADA_CE_STREAM_CHAIN
    bool polled=(worker && WORKER_PIO) || (t.early_polled && !slow_pending()) || t.stats.retries>=2u;
    result=t.bus.fetch(lba,TOKEN_LIMIT,polled);
    /* The worker continues a sliced search through its own visit loop. */
    for(unsigned slice=0;!worker && result==KUI_SCI_STREAM_PENDING && !t.bus.busy() &&
        slice<CHAIN_SLICES;slice++) {
        t.bus.token_budget(true);
        result=t.bus.fetch(lba,TOKEN_LIMIT,polled);
    }
#else
    result=t.bus.fetch(lba,TOKEN_LIMIT,(worker && WORKER_PIO) || t.early_polled || t.stats.retries>=2u);
#endif
    if(result>KUI_SCI_STREAM_BUSY) audio_failure(result);
    if(t.bus.busy()) t.bus.hook();
    else t.bus.unhook();
    return (enum kui_armada_ce_stream_transport_status)t.stats.status;
}
enum kui_armada_ce_stream_transport_status kui_armada_ce_stream_transport_pump(void) {
    return pump(false);
}
enum kui_armada_ce_stream_transport_status kui_armada_ce_stream_transport_pump_worker(void) {
    /* An IRQ can finish DMA then leave the next block ready by PIO, without
     * a future completion IRQ. Sleep(1) may then cost a scheduler quantum.
     * At low reserve the source worker keeps its current job moving by PIO;
     * it restores IRQs after each 512-byte reception and bounds its visits.
     * IRQ/DATA pumps retain DMA. Actual PIO timing and game pacing still
     * require console measurement. */
    return pump(true);
}
#if KUI_ARMADA_CE_STREAM_RUNS
/* The worker's: every whole block the bank holds, checked and copied with
 * interrupts enabled, those of a part still coming in too. Once no further
 * part is to come the cursor goes back to the pumps. */
void kui_armada_ce_stream_transport_run_visit(void) {
    uint32_t sr=run_mask();
    if(t.stats.attached && t.stats.status==KUI_ARMADA_CE_STREAM_TRANSPORT_PENDING) (void)run_pump();
    while(t.run.held && !t.cancelled && t.stats.status==KUI_ARMADA_CE_STREAM_TRANSPORT_PENDING) {
        uint32_t part=t.run.part,last=t.run.parts-1u;
        if(part>=t.run.parts) { /* the card was not free yet */
            if(!run_may()) t.run.held=0;
            break;
        }
        bool live=t.run.live && part==last;
        if(live) {
            uint32_t have=t.bus.stored();
            t.run.still=have==t.run.stored?t.run.still+1u:0u;t.run.stored=have;
            t.run.list[part].end=t.run.list[part].at+have;
            if(t.run.still>=RUN_STILL) {run_over(t.bus.wait(),false);continue;}
        }
        uint32_t end=t.run.list[part].end,lba=t.cursor.block;
        uint32_t at=t.run.parsed>t.run.list[part].at?t.run.parsed:t.run.list[part].at;
        run_unmask(sr);
        bool junk=false,bad=false;
        while(t.run.sorted<t.run.blocks && (at=run_next(at,end,&junk))!=0u) {
            const uint8_t *block=run_block(at);
            uint32_t crc=0;
            for(unsigned i=0;i<512u;i++) crc=kui_sci_check_step(crc,block[i],kui_sci_check_table,0x1021u);
            bad=(crc&0xffffu)!=((uint32_t)block[512]<<8|block[513]);
            if(bad) break;
            if(t.cursor.block!=lba || kui_retail_cursor_feed(&t.cursor,block)!=KUI_GAME_OK ||
               t.stats.status!=KUI_ARMADA_CE_STREAM_TRANSPORT_PENDING) {
                t.stats.status=KUI_ARMADA_CE_STREAM_TRANSPORT_IO;break;
            }
            ++lba;at+=514u;t.run.parsed=at;
            ++t.run.sorted;++t.stats.blocks;++t.stats.audio_blocks;
            t.stats.retries=0;t.early_polled=0;
        }
        sr=run_mask();
        if(t.stats.status!=KUI_ARMADA_CE_STREAM_TRANSPORT_PENDING) break;
        bool all=t.run.sorted>=t.run.blocks;
        /* This part has no more: on to the next one, if it has come. */
        if(!all && !bad && (t.run.live && part==t.run.parts-1u)) break;
        if(!all && !bad && live) continue; /* it ended meanwhile: its last blocks */
        if(!all && !bad && part+1u<t.run.parts) {++t.run.part;continue;}
        if(!all && !bad && !t.run.over && run_may()) break; /* the next part starts with the next pump */
        /* The run's end: all sorted, a block that failed its check, no
         * further part, or the game reads now and the blocks go on by
         * themselves. What the bank holds behind it is not used. */
        if(t.run.live) run_over(t.bus.wait(),false);
        t.run.held=0;
        if(bad) ++t.run.bad;
        /* The block nothing was heard of, or that failed its check, comes by
         * its own reception, whose retries are counted and bounded. */
        if(bad || (!all && t.run.over)) t.run.single=1u;
        if(t.cursor.done==t.cursor.count) t.stats.status=KUI_ARMADA_CE_STREAM_TRANSPORT_DONE;
        else (void)run_pump(); /* the rest of the job at once */
    }
    run_unmask(sr);
}
#endif
enum kui_armada_ce_stream_transport_status kui_armada_ce_stream_transport_snapshot(
    uint32_t epoch,struct kui_armada_ce_stream_transport_snapshot *out) {
    if(!out) return KUI_ARMADA_CE_STREAM_TRANSPORT_ARGUMENT;
    if(!epoch || epoch!=t.stats.epoch) return KUI_ARMADA_CE_STREAM_TRANSPORT_STALE;
    *out=t.stats;return (enum kui_armada_ce_stream_transport_status)t.stats.status;
}
enum kui_armada_ce_stream_transport_status kui_armada_ce_stream_transport_cancel(uint32_t epoch) {
    if(!epoch || epoch!=t.stats.epoch) return KUI_ARMADA_CE_STREAM_TRANSPORT_STALE;
    t.cancelled=1u;t.stats.status=KUI_ARMADA_CE_STREAM_TRANSPORT_CANCELLED;
    return KUI_ARMADA_CE_STREAM_TRANSPORT_CANCELLED;
}
bool kui_armada_ce_stream_transport_attached(void) { return t.stats.attached==1u; }
#if KUI_ARMADA_CE_STREAM_REPORT
const struct kui_retail_async_region *kui_armada_ce_stream_transport_region(void) {
    return t.stats.attached==1u ? t.bus.region : NULL;
}
#endif
#if KUI_ARMADA_CE_MOVIE_TIMING_HIGH
const struct kui_retail_gd *kui_armada_ce_stream_transport_service(void) {
    return t.stats.attached==1u ? &t.bus.region->shared.service : NULL;
}
const volatile uint32_t *kui_armada_ce_stream_transport_movie_timing(void) {
    return t.stats.attached==1u ? t.bus.region->movie_timing : NULL;
}
const volatile struct kui_sci_stream_stats *kui_armada_ce_stream_transport_stream_stats(void) {
    return t.stats.attached==1u ? &t.bus.region->shared.stream.stats : NULL;
}
#endif
#if KUI_ARMADA_CE_PLAY_TIMING
void kui_armada_ce_stream_transport_play_counts(uint32_t out[4]) {
    out[0]=t.stats.audio_blocks;out[1]=t.stats.data_blocks;
    out[2]=t.play_grants;out[3]=t.stats.preemptions;
}
#endif
uint32_t kui_armada_ce_stream_transport_event(uint32_t event,uintptr_t argument) {
#if KUI_ARMADA_CE_VMU_WRITE_RUNTIME
    if(event==KUI_ARMADA_CE_STREAM_BUS_STORAGE_CLAIM) {
        if(argument || t.vmu_loan || t.stats.owner==OWNER_AUDIO ||
           t.stats.status==KUI_ARMADA_CE_STREAM_TRANSPORT_PENDING) return 0;
        if(t.stats.attached) {
            if(data_active() || t.bus.busy()) return 0;
            discard_holds();
        }
        t.vmu_loan=1u;return 1u;
    }
    if(event==KUI_ARMADA_CE_STREAM_BUS_STORAGE_RELEASE) {
        if(argument || !t.vmu_loan || t.stats.owner==OWNER_AUDIO ||
           t.stats.status==KUI_ARMADA_CE_STREAM_TRANSPORT_PENDING) return 0;
        t.vmu_loan=0u;return 1u;
    }
    if(t.vmu_loan) {
        /* Return no DATA grant. IRQ/IDLE report exclusive ownership without
         * polling, finishing or reopening the card. ATTACH also waits. */
        return event==KUI_ARMADA_CE_STREAM_BUS_IRQ ||
               event==KUI_ARMADA_CE_STREAM_BUS_IDLE;
    }
#endif
    if(event==KUI_ARMADA_CE_STREAM_BUS_ATTACH) {
        const struct kui_armada_ce_stream_bus *b=(const struct kui_armada_ce_stream_bus *)argument;
        if(!bus_valid(b)) return 0;
        if(t.stats.attached) return !memcmp(&t.bus,b,sizeof(*b));
        t.bus=*b;t.stats.attached=1u;t.data_token=data()->token;return 1u;
    }
    if(!t.stats.attached)
        return event==KUI_ARMADA_CE_STREAM_BUS_DATA_ENTER ||
               event==KUI_ARMADA_CE_STREAM_BUS_DATA_PREFETCH;
    refresh_holds();
    if(event==KUI_ARMADA_CE_STREAM_BUS_DATA_TAKE) {
        struct kui_armada_ce_stream_data_take *request=(struct kui_armada_ce_stream_data_take *)argument;
#ifndef KUI_ARMADA_CE_STREAM_TRANSPORT_TEST
        if(!span(argument,0x8c008300u,0x8c00e000u,sizeof(*request))) return 0;
#endif
        if(!request) return 0;
        request->copied=0;request->block=NULL;
        for(unsigned h=0;h<2u;h++) if(t.held[h].used && t.held[h].lba==request->lba) {
            request->result=t.held[h].result;request->copied=1;
            if(request->result==KUI_SCI_STREAM_OK) request->block=t.held[h].bytes;
            t.held[h].used=0;return 1u;
        }
        return 0;
    }
    if(event==KUI_ARMADA_CE_STREAM_BUS_DATA_ENTER) {
#if KUI_ARMADA_CE_STREAM_RUNS
        if(t.run.live) {
            /* A read of the game's ends the part at once; the blocks it
             * brought stay in the bank for the worker. */
            bool reading=data_active();
            uint32_t ended=reading || argument?t.bus.wait():t.bus.poll(true);
            if(t.bus.busy()) return 0;
            run_over(ended,reading);
            if(reading) ++t.stats.preemptions;
        }
#endif
        if(t.stats.owner==OWNER_AUDIO) {
            enum kui_sci_stream_result result=(enum kui_sci_stream_result)finish(argument!=0);
            if(t.bus.busy()) return 0;
            /* Preserve completed audio before DATA reuses the areas. */
            if(!t.cancelled && t.stats.status==KUI_ARMADA_CE_STREAM_TRANSPORT_PENDING) {
                const uint8_t *block=t.bus.take(t.cursor.block,&result);
                if(block) {
                    t.stats.retries=0;t.early_polled=0;
                    if(kui_retail_cursor_feed(&t.cursor,block)!=KUI_GAME_OK)
                        t.stats.status=KUI_ARMADA_CE_STREAM_TRANSPORT_IO;
                    ++t.stats.blocks;++t.stats.audio_blocks;
                    if(t.cursor.done==t.cursor.count && t.stats.status==KUI_ARMADA_CE_STREAM_TRANSPORT_PENDING)
                        t.stats.status=KUI_ARMADA_CE_STREAM_TRANSPORT_DONE;
                } else if(result>KUI_SCI_STREAM_BUSY) audio_failure(result);
            }
            release_audio();++t.stats.preemptions;
        }
        t.stats.owner=OWNER_DATA;return 1u;
    }
    if(event==KUI_ARMADA_CE_STREAM_BUS_DATA_BLOCK) {
        ++t.stats.data_blocks;if(t.data_credit<DATA_QUANTUM) ++t.data_credit;
        /* An IRQ may yield after this checked DATA block. Foreground data
         * keeps its existing top-up quantum; it never waits for an audio chunk. */
        if(data()->in_irq && t.stats.status==KUI_ARMADA_CE_STREAM_TRANSPORT_PENDING &&
           t.data_credit>=DATA_QUANTUM) {
            (void)kui_armada_ce_stream_transport_pump();
            return t.stats.owner==OWNER_AUDIO;
        }
        return 0;
    }
    if(event==KUI_ARMADA_CE_STREAM_BUS_DATA_PREFETCH)
    {
#if KUI_ARMADA_CE_STREAM_RUNS
        /* The bank waits for the worker: the music does not take the card. */
        if(t.run.held) return 1u;
#endif
        return t.stats.status!=KUI_ARMADA_CE_STREAM_TRANSPORT_PENDING || t.data_credit<DATA_QUANTUM;
    }
    if(event==KUI_ARMADA_CE_STREAM_BUS_IRQ) {
        if(t.stats.owner!=OWNER_AUDIO) return 0;
        t.bus.token_budget(true);(void)kui_armada_ce_stream_transport_pump();
        if(!t.bus.busy()) t.bus.unhook();
        return 1u;
    }
    if(event==KUI_ARMADA_CE_STREAM_BUS_IDLE) {
        if(t.stats.status==KUI_ARMADA_CE_STREAM_TRANSPORT_PENDING &&
           (!data_active() || data()->spill_bytes>KUI_RETAIL_ASYNC_SPILL_BYTES-512u))
            (void)kui_armada_ce_stream_transport_pump();
        return t.stats.owner==OWNER_AUDIO;
    }
    return 0;
}
