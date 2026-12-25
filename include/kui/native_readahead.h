/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_NATIVE_READAHEAD_H
#define KUI_NATIVE_READAHEAD_H
#include "kui/toy_test_build.h"
#if KUI_TOY_TEST_BUILD
#include <stddef.h>
#endif
#include <stdint.h>
#include <stdbool.h>
#include "kui/retail_cursor.h"
#include "sci_stream.h"
#include "retail_async.h"
#include "kui/native_readahead_layout.h"
#if KUI_NATIVE_TOY_MOVIE_CAPTURE
#include "kui/toy_movie_trace.h"
#endif
#if KUI_TOY_SUITE_MOVIE_EXIT
#include "kui/toy_movie_exit.h"
#endif
#if KUI_TOY_FMV_COMPARE
#include "kui/toy_fmv_compare.h"
#endif
#if KUI_TOY_SUITE_ASYNC_DEMAND
#include "kui/toy_demand_trace.h"
#endif
enum kui_native_ra_event {
    KUI_NATIVE_RA_DELIVER=1u,
    KUI_NATIVE_RA_TICK=2u,
    KUI_NATIVE_RA_QUIESCE=3u,
    KUI_NATIVE_RA_RESUME=4u,
    KUI_NATIVE_RA_RESET=5u,
#if KUI_TOY_TEST_BUILD
    KUI_NATIVE_RA_CAPTURE_START=6u,
#else
    KUI_NATIVE_RA_CAPTURE_START=6u
#endif
#if KUI_NATIVE_TOY_MOVIE_CAPTURE
    KUI_NATIVE_RA_MOVIE_COMPLETE=7u,
#endif
#if KUI_TOY_SUITE_MODE == 27 || KUI_TOY_SUITE_MODE == 28
    KUI_NATIVE_RA_CALIBRATE=8u,
#endif
#if KUI_TOY_FMV_COMPARE
    KUI_NATIVE_RA_FMV_REQUEST=9u,
    KUI_NATIVE_RA_FMV_ACK=10u,
#endif
#if KUI_TOY_SUITE_ASYNC_DEMAND
    KUI_NATIVE_RA_DEMAND_GD_ENTER=11u,
    KUI_NATIVE_RA_DEMAND_GD_LEAVE=12u,
#endif
#if KUI_TOY_SUITE_MODE >= 62
    KUI_NATIVE_RA_MOVIE_AHEAD=13u,
#endif
#if KUI_TOY_WIRE_STREAM
    /* Test 68: the card stream's wait timer ran out. Sent by the auxiliary
     * itself, from its own SDK timer callback. */
    KUI_NATIVE_RA_WIRE_TIMER=14u,
#endif
};
/* TICK's argument limits optional work without changing the visit ABI or
 * stopping a partial block. Zero retains the historical two-block policy;
 * ONE permits at most one complete PIO/CRC block. Other TICK arguments refuse.
 * DELIVER keeps its separate wait argument; other events require zero. */
#define KUI_NATIVE_RA_TICK_DEFAULT 0u
#define KUI_NATIVE_RA_TICK_ONE_BLOCK 1u
struct kui_retail_cursor;
/* Every pointer is proved against the immutable low resident by the stage.
 * The auxiliary code invokes these standard C entries on its own stack. */
struct kui_native_ra_low_ops {
    uint32_t magic,version,bytes;
    kui_retail_async_region_type **region_storage;
    void (*deliver)(uint32_t wait);
    void (*hook)(void);
    void (*unhook)(void);
    enum kui_sci_stream_result (*fetch)(uint32_t lba,uint32_t token_limit,bool polled);
#if KUI_TOY_SUITE_MODE == 27 || KUI_TOY_SUITE_MODE == 28
    bool (*cold_bus)(bool acquire);
#else
    enum kui_sci_stream_result (*poll)(bool interrupt);
#endif
    const uint8_t *(*take)(uint32_t lba,enum kui_sci_stream_result *result);
    enum kui_sci_stream_result (*stop)(void);
    bool (*busy)(void);
    enum kui_game_result (*feed)(struct kui_retail_cursor *,const uint8_t block[512]);
};
typedef uint32_t (*kui_native_ra_visit)(uint32_t event,uint32_t arg,
    kui_retail_async_region_type *region,uint32_t reserved);
#if KUI_TOY_CDDA_HOOK
/* Test 84 (HOOK): the worker's CD-music player (src/loader/toy_cdda_player.c).
 * The auxiliary calls it after its guard on every visit it admits, with the
 * visit's event and argument, and once more with KUI_TOY_CDDA_VISIT_END at the end
 * of a delivery visit made from one of the game's GD calls. It runs on the
 * auxiliary's stack under its gate and calls no auxiliary code. */
#define KUI_TOY_CDDA_VISIT_END UINT32_C(0x101)
typedef uint32_t (*kui_toy_cdda_player)(uint32_t event,uint32_t arg,
    kui_retail_async_region_type *region,const struct kui_native_ra_low_ops *ops);
uint32_t kui_toy_cdda_player_visit(uint32_t event,uint32_t arg,
    kui_retail_async_region_type *region,const struct kui_native_ra_low_ops *ops);
#ifndef KUI_TOY_CDDA_RUN
#define KUI_TOY_CDDA_RUN 0
#endif
#if KUI_TOY_CDDA_RUN
/* docs/cdda-run-spec.md 7: runs. Two more calls of the player, both from a
 * delivery visit and both with a struct kui_toy_cdda_run_call of the
 * visit's own in arg: HARVEST before anything else of the visit may want
 * the card, BEGIN where the visit would hand the read to the low reader.
 * Not zero: the visit is done. */
#define KUI_TOY_CDDA_RUN_HARVEST UINT32_C(0x102)
#define KUI_TOY_CDDA_RUN_BEGIN UINT32_C(0x103)
/* A run's reception, the auxiliary's to read and write, kept where its
 * user says (the player's memory). base: the region, at the game's cached
 * address; lines: its length in cache lines; have: bytes of it that may be
 * read; parsed: bytes sorted out; lba: the card block the next token
 * opens; state: idle, live (the channel stores) or ended (blocks may be
 * left to take). */
struct kui_toy_cdda_run {
    uint32_t base, have, parsed, lba;
    uint16_t lines;
    uint8_t state, bad, still;
};
/* The auxiliary's receiver for a run (src/loader/toy_cdda_run_aux.inc):
 * the only functions of the auxiliary the player calls. arm: into bytes
 * (whole cache lines) at base, from the low reader's stream paused in
 * front of card block lba; more than zero: armed; zero: the stream is not
 * paused there, nothing was touched; less: the channel or the port
 * refused, nothing is armed. next: the next checked
 * block, in place, with its card block; NULL with PENDING (not all stored
 * yet, the reception still going), OVERRUN (the reception has ended and no
 * whole block is left) or CRC (a bad block or token: nothing past it is
 * used). stop: the reception ended where it stands and the run idle. */
struct kui_toy_cdda_run_port {
    int (*arm)(struct kui_toy_cdda_run *run,kui_retail_async_region_type *region,
        uint32_t base,uint32_t bytes,uint32_t lba);
    const uint8_t *(*next)(struct kui_toy_cdda_run *run,kui_retail_async_region_type *region,
        uint32_t *lba,enum kui_sci_stream_result *result);
    void (*stop)(struct kui_toy_cdda_run *run,kui_retail_async_region_type *region);
};
/* wait: the blocks the visit still waits for, in and out. */
struct kui_toy_cdda_run_call {
    uint32_t wait;
    struct kui_toy_cdda_run_port port;
};
/* The report's row: runs armed, runs that brought fewer than four blocks,
 * blocks taken from runs, runs that ended on a block that failed its check. */
const uint32_t *kui_toy_cdda_run_counts(void);
#endif
#endif
#if KUI_TOY_CDDA_CARD
struct kui_toy_cdda_mail;
#endif
struct kui_native_ra_config {
    uint32_t version,bytes;
    kui_retail_async_region_type *region;
    const struct kui_native_ra_low_ops *ops;
    uint8_t *data;
    uint32_t data_bytes,lease,lease_bytes;
#if KUI_NATIVE_TOY_MOVIE_CAPTURE
    struct kui_toy_movie_range movie_ranges[4];
#endif
#if defined(KUI_TOY_SUITE_MODE)
    struct kui_toy_suite_seed suite_seed;
    uint32_t suite_source;
#endif
#if KUI_TOY_SUITE_MOVIE_POLL
    uint32_t toy_poll_owner;
#endif
#if KUI_TOY_CDDA_HOOK
    /* The player the cold stage proved in the worker's image, or none. */
    kui_toy_cdda_player cdda_player;
#endif
#if KUI_TOY_CDDA_CARD
    /* Test 85 (CARD): the block the worker's heartbeat and the auxiliary
     * share for the audio, proved by the cold stage in the worker's cleared
     * state, or none (include/kui/toy_cdda_mail.h). */
    struct kui_toy_cdda_mail *cdda_mail;
#endif
};
/* The relocation domain includes exports, context, code and private stack;
 * the separately owned data arena is passed by the cold stage, never relocated. */
struct kui_native_ra_exports {
    uint32_t magic,version,bytes;
    kui_native_ra_visit visit;
    int (*init)(const struct kui_native_ra_config *);
    void *context;
    uint32_t image_end,stack_bottom,stack_top,memory_end;
    uint32_t reserved[6];
};
struct kui_native_ra_stats {
    uint32_t hits,misses,hit_requests,producer_blocks,producer_visits;
    uint32_t crc_errors,token_errors,abandoned,seeks,quiesces,resumes;
    uint32_t full,extent_ends,heartbeat_visits,irq_visits,guard_faults;
    uint32_t max_visit_ticks,clock_bad;
};
/* Appended diagnostic prefix: the existing statistics and guard word keep
 * their original offsets. These observations never authorize recovery. */
enum kui_native_ra_failure_stage {
    KUI_NATIVE_RA_STAGE_NONE=0u,KUI_NATIVE_RA_STAGE_POLL,
    KUI_NATIVE_RA_STAGE_TAKE,KUI_NATIVE_RA_STAGE_APPEND,
    KUI_NATIVE_RA_STAGE_FETCH,KUI_NATIVE_RA_STAGE_RESUME,
    KUI_NATIVE_RA_STAGE_QUIESCE,KUI_NATIVE_RA_STAGE_COUNT
};
#define KUI_NATIVE_RA_RESULT_COUNT 8u
/* Under __kui_native_readahead_pio_auxiliary, the otherwise unused NONE
 * histogram row contains producer-only metrics. Failure rows1..6 retain
 * their original meaning; capture-start clears these metrics too. The
 * distinct pair profile rejects zero elapsed time for completed512B work
 * as an invalid per-attempt interval and never admits a second block then. */
enum kui_native_ra_pio_metric {
    KUI_NATIVE_RA_PIO_ATTEMPTS=0u,KUI_NATIVE_RA_PIO_MAX_TICKS,
    KUI_NATIVE_RA_PIO_CLOCK_BAD,KUI_NATIVE_RA_PIO_SECOND_ATTEMPTS,
    KUI_NATIVE_RA_PIO_SECOND_TIME_SKIPS,KUI_NATIVE_RA_PIO_MAX_SINGLE_TICKS,
    KUI_NATIVE_RA_PIO_WINDOW_OVERRUNS,
    /* Context of stats.max_visit_ticks, recorded only when that maximum
     * increases, using the same existing before/after samples. Bits0..7:
     * event; bits8..23: low16 bits of event argument; bits24..31: entry in_irq.
     * Equal/invalid intervals retain the previous context. This slot is
     * diagnostic only; it never grants work or changes the visit ABI. */
    KUI_NATIVE_RA_AUX_MAX_CONTEXT
};
#define KUI_NATIVE_RA_PIO_BLOCK_LIMIT 2u
#define KUI_NATIVE_RA_PIO_WINDOW_TICKS 2344u
#define KUI_NATIVE_RA_PIO_RESERVE_TICKS 1200u
#define KUI_NATIVE_RA_PIO_SECOND_LIMIT_TICKS \
    (KUI_NATIVE_RA_PIO_WINDOW_TICKS-KUI_NATIVE_RA_PIO_RESERVE_TICKS)
enum kui_native_ra_skip {
    KUI_NATIVE_RA_SKIP_QUIESCED=0u,KUI_NATIVE_RA_SKIP_ABANDONED,
    KUI_NATIVE_RA_SKIP_NO_SEED,KUI_NATIVE_RA_SKIP_LOAN,
    KUI_NATIVE_RA_SKIP_ACTIVE,KUI_NATIVE_RA_SKIP_PENDING,
    KUI_NATIVE_RA_SKIP_FAILED,KUI_NATIVE_RA_SKIP_NOT_OPENED,
    KUI_NATIVE_RA_SKIP_PORT_FAULT,KUI_NATIVE_RA_SKIP_BUSY,
    KUI_NATIVE_RA_SKIP_GUEST_DMA,KUI_NATIVE_RA_SKIP_STREAM_POSITION,
    KUI_NATIVE_RA_SKIP_DEFERRED,KUI_NATIVE_RA_SKIP_SPEC_OWNED,
    KUI_NATIVE_RA_SKIP_COUNT
};
enum kui_native_ra_snapshot_flag {
    KUI_NATIVE_RA_SNAP_ACTIVE=1u,KUI_NATIVE_RA_SNAP_PENDING=2u,
    KUI_NATIVE_RA_SNAP_EXECUTING=4u,KUI_NATIVE_RA_SNAP_FAILED=8u,
    KUI_NATIVE_RA_SNAP_SPEC_OWNED=16u,KUI_NATIVE_RA_SNAP_DEFERRED=32u,
    KUI_NATIVE_RA_SNAP_QUIESCED=64u,KUI_NATIVE_RA_SNAP_ABANDONED=128u,
    KUI_NATIVE_RA_SNAP_HAVE_SEED=256u,KUI_NATIVE_RA_SNAP_ACQUIRED=512u,
    KUI_NATIVE_RA_SNAP_PORT_FAULT=1024u,KUI_NATIVE_RA_SNAP_OPENED=2048u,
    KUI_NATIVE_RA_SNAP_IRQ=4096u
};
struct kui_native_ra_hw_snapshot {
    uint32_t sar,dar,tcr,chcr,dmaor;
    /* SMR | BRR<<8 | SCR<<16 | SSR<<24. No RDR read occurs. */
    uint32_t sci;
    /* SPTR | STBCR<<8 | PDTR<<16. */
    uint32_t pins,tmu;
};
struct kui_native_ra_failure_snapshot {
    uint32_t stage,result,event,flags,token,cursor_block;
    uint32_t stream_state,stream_position,cache_base,cache_count,cache_end;
    /* Physical block attempted by the recorded operation. FETCH records
     * its next LBA before that LBA becomes the owned speculative block. */
    uint32_t operation_lba;
    /* Native loan state in bits0..15; SCI stream.unrepaired in bits16..23.
     * This is the transport's existing failed single-byte repair count,
     * not the number of repairs attempted during this capture. */
    uint32_t loan_state;
    /* ready[0] | ready[1]<<8 | kept<<16 | fill<<24. */
    uint32_t rx_flags,ready_lba[2],kept_lba,arrived;
    /* lost[0] | lost[1]<<16; indexes remain meaningful if fill is invalid. */
    uint32_t lost;
    struct kui_native_ra_hw_snapshot pre,post;
    uint32_t post_stream_state,post_stream_position;
};
struct kui_native_ra_diagnostics {
    uint32_t failures;
    uint32_t stage_result[KUI_NATIVE_RA_STAGE_COUNT][KUI_NATIVE_RA_RESULT_COUNT];
    uint32_t skipped[KUI_NATIVE_RA_SKIP_COUNT];
    struct kui_native_ra_failure_snapshot first,last;
};
#if KUI_TOY_SUITE_MODE == 27 || KUI_TOY_SUITE_MODE == 28
struct kui_toy_burst_cut {
    uint32_t tcr,chcr2,c2dst,g2adst;
};
struct kui_toy_burst_metrics {
    /* Arms and byte totals refer to owned DMA starts and stable retires. */
    uint32_t arms,requested,received,dma_short,dma_full;
    uint32_t checked,parse_full_cut,bad_token,bad_crc,timeout,reset,usable,command_error;
    /* Stable receive remainder and concurrent register samples after retire.
     * The latter are observations only; they cannot establish bus ownership. */
    struct kui_toy_burst_cut first_short,last_short;
};
#endif
#if KUI_TOY_SUITE_MODE == 28
struct kui_toy_burst_rate {
    uint32_t arms, dma_full, checked;
};
#endif
#if KUI_TOY_SUITE_MOVIE_CHUNK
struct kui_toy_movie_chunk_trace {
    uint32_t ready, wait_gd, wait_no_gd, other;
};
#endif
#if KUI_TOY_SUITE_MOVIE_TIMING
struct kui_toy_movie_onset_trace {
    /* Frame cursor snapshots, plus one so zero means unobserved. */
    uint32_t wait_frame, wait_used, wait_missing, skip_frame, last_out_frame;
    uint32_t skip_used, skip_missing, last_out_count;
#if KUI_TOY_SUITE_DECODE_WINDOW
    uint32_t quiet_ctx, quiet_tick, quiet_defers, quiet_reason, quiet_end_frame;
#else
    uint32_t reserved[5];
#endif
};
_Static_assert(sizeof(struct kui_toy_movie_onset_trace)==sizeof(struct kui_toy_movie_stats),
    "Onset trace reuses the unused suite movie-statistics slot");
#endif
#if KUI_TOY_SUITE_FRAME_TIMING
struct kui_toy_movie_present_trace {
    uint32_t submitted, on_time, first_gap, max_gap, max_gap_frame;
    uint32_t tail_gap, last_frame, last_tick, clock_lost;
#if KUI_TOY_SUITE_MODE >= 61
    uint32_t render_entries, scene_hits;
#endif
};
struct kui_toy_movie_wait_trace {
    uint32_t lba, sectors, verified, elapsed;
#if KUI_TOY_SUITE_MODE >= 61
    uint32_t age, to_complete;
#endif
};
#endif
struct kui_native_ra_public {
    uint32_t busy;
    struct kui_native_ra_stats stats;
    struct kui_native_ra_diagnostics diagnostics;
#if KUI_TOY_SUITE_MOVIE_EXIT
    struct kui_toy_movie_exit_witness movie_exit[2];
#endif
#if KUI_TOY_SUITE_MOVIE_CHUNK
    struct kui_toy_movie_chunk_trace movie_chunk[2];
#endif
#if KUI_NATIVE_TOY_MOVIE_CAPTURE
#if KUI_TOY_SUITE_MOVIE_TIMING
    struct kui_toy_movie_onset_trace onset[2];
#else
    struct kui_toy_movie_stats movies[2];
#endif
    uint32_t movie_mask;
#endif
#if KUI_NATIVE_TOY_PLAYBACK_CAPTURE
    struct kui_toy_playback_stats playback[2];
#endif
#if defined(KUI_TOY_SUITE_MODE)
    uint32_t suite[5], suite_source;
#endif
#if KUI_TOY_SUITE_ASYNC_DEMAND
    struct kui_toy_demand_trace demand;
#endif
#if KUI_TOY_SUITE_FRAME_TIMING
    struct kui_toy_movie_present_trace present[2];
    struct kui_toy_movie_wait_trace wait[2];
#endif
#if KUI_TOY_SUITE_MODE == 27 || KUI_TOY_SUITE_MODE == 28
    uint32_t burst_quiet_status,burst_quiet_lba,burst_quiet_end;
    uint32_t burst_quiet_late_lba,burst_quiet_late_end;
    struct kui_toy_burst_metrics burst_quiet,burst_live,burst_match;
#endif
#if KUI_TOY_SUITE_MODE == 28
    struct kui_toy_burst_rate burst_fast,burst_slow;
#endif
#if KUI_TOY_FMV_COMPARE
    struct kui_toy_fmv_trace fmv_trace;
#endif
};
_Static_assert(sizeof(struct kui_native_ra_hw_snapshot)==32u,"read-ahead hardware snapshot ABI");
_Static_assert(sizeof(struct kui_native_ra_failure_snapshot)==148u,"read-ahead failure snapshot ABI");
#if KUI_TOY_TEST_BUILD
_Static_assert(offsetof(struct kui_native_ra_public,diagnostics)==76u,"read-ahead diagnostic prefix ABI");
#if KUI_TOY_SUITE_MOVIE_EXIT
_Static_assert(offsetof(struct kui_native_ra_public,movie_exit)==KUI_TOY_MOVIE_EXIT_OFFSET,
    "Toy movie exit witness assembly offset");
#endif
#if !KUI_NATIVE_TOY_MOVIE_CAPTURE
_Static_assert(sizeof(struct kui_native_ra_public)==656u,"read-ahead diagnostic prefix size");
#endif
#if UINTPTR_MAX == UINT32_MAX
_Static_assert(sizeof(struct kui_native_ra_low_ops)==52u,"read-ahead low operations ABI");
_Static_assert(sizeof(struct kui_native_ra_exports)==64u,"read-ahead auxiliary exports ABI");
#if KUI_TOY_CDDA_CARD && KUI_TOY_CDDA_HOOK
_Static_assert(sizeof(struct kui_native_ra_config)==96u,"Test 85 audio configuration ABI");
#elif KUI_TOY_CDDA_HOOK
_Static_assert(sizeof(struct kui_native_ra_config)==92u,"Test 84 player configuration ABI");
#elif KUI_TOY_SUITE_MOVIE_POLL
_Static_assert(sizeof(struct kui_native_ra_config)==88u,"Toy movie poll configuration ABI");
#elif defined(KUI_TOY_SUITE_MODE)
_Static_assert(sizeof(struct kui_native_ra_config)==84u,"Toy suite configuration ABI");
#elif KUI_NATIVE_TOY_MOVIE_CAPTURE
_Static_assert(sizeof(struct kui_native_ra_config)==64u,"movie trace configuration ABI");
#else
_Static_assert(sizeof(struct kui_native_ra_config)==32u,"read-ahead configuration ABI");
#endif
#endif
#else
_Static_assert(sizeof(struct kui_native_ra_public)==656u,"read-ahead diagnostic prefix ABI");
#if UINTPTR_MAX == UINT32_MAX
_Static_assert(sizeof(struct kui_native_ra_low_ops)==52u,"read-ahead low operations ABI");
_Static_assert(sizeof(struct kui_native_ra_exports)==64u,"read-ahead auxiliary exports ABI");
_Static_assert(sizeof(struct kui_native_ra_config)==32u,"read-ahead configuration ABI");
#endif
#endif
#endif
