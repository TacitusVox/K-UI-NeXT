/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_ARMADA_CE_STREAM_TRANSPORT_H
#define KUI_ARMADA_CE_STREAM_TRANSPORT_H
#include "kui/retail_image.h"
#include "sci_stream.h"
#include <stdbool.h>
#include <stdint.h>

#define KUI_ARMADA_CE_STREAM_BUS_EVENT UINT32_C(0xfffffffe)
#if KUI_ARMADA_CE_STREAM_RUNS
#define KUI_ARMADA_CE_STREAM_BUS_VERSION 2u /* with run and stored */
#else
#define KUI_ARMADA_CE_STREAM_BUS_VERSION 1u
#endif
/* These visits run masked, without CE APIs. A DATA fence waits for at most
 * the singleton's one in-flight card block, never an audio request. */
enum kui_armada_ce_stream_bus_event {
    KUI_ARMADA_CE_STREAM_BUS_ATTACH,
    KUI_ARMADA_CE_STREAM_BUS_DATA_ENTER,
    KUI_ARMADA_CE_STREAM_BUS_DATA_BLOCK,
    KUI_ARMADA_CE_STREAM_BUS_DATA_TAKE,
    KUI_ARMADA_CE_STREAM_BUS_IRQ,
    KUI_ARMADA_CE_STREAM_BUS_IDLE,
    KUI_ARMADA_CE_STREAM_BUS_DATA_PREFETCH,
#if KUI_ARMADA_CE_VMU_WRITE_RUNTIME
    KUI_ARMADA_CE_STREAM_BUS_STORAGE_CLAIM,
    KUI_ARMADA_CE_STREAM_BUS_STORAGE_RELEASE
#endif
};
struct kui_retail_async_region;
struct kui_armada_ce_stream_bus {
    uint32_t version, bytes;
    struct kui_retail_async_region *region;
    bool (*open)(void);
    void (*hook)(void), (*unhook)(void), (*wake)(void);
    bool (*busy)(void), (*ready)(uint32_t);
    enum kui_sci_stream_result (*poll)(bool), (*wait)(void);
    enum kui_sci_stream_result (*fetch)(uint32_t,uint32_t,bool);
    const uint8_t *(*take)(uint32_t,enum kui_sci_stream_result *);
    void (*discard)(void);
    void (*token_budget)(bool);
#if KUI_ARMADA_CE_STREAM_RUNS
    enum kui_sci_stream_result (*run)(uint32_t,uint32_t,uint32_t,bool);
    uint32_t (*stored)(void);
#endif
};
/* DATA_TAKE supplies a saved checked block to this short-lived low frame.
 * result is a SCI result; copied==0 leaves the ordinary take path intact.
 * The block remains valid until the caller feeds it and visits DATA_BLOCK. */
struct kui_armada_ce_stream_data_take {
    uint32_t lba, result, copied;
    const uint8_t *block;
};
enum kui_armada_ce_stream_transport_status {
    KUI_ARMADA_CE_STREAM_TRANSPORT_IDLE,
    KUI_ARMADA_CE_STREAM_TRANSPORT_PENDING,
    KUI_ARMADA_CE_STREAM_TRANSPORT_DONE,
    KUI_ARMADA_CE_STREAM_TRANSPORT_IO,
    KUI_ARMADA_CE_STREAM_TRANSPORT_CANCELLED,
    KUI_ARMADA_CE_STREAM_TRANSPORT_ARGUMENT,
    KUI_ARMADA_CE_STREAM_TRANSPORT_BUSY,
    KUI_ARMADA_CE_STREAM_TRANSPORT_STALE
};
struct kui_armada_ce_stream_transport_snapshot {
    uint32_t epoch,status,bytes,total,blocks,retries,data_blocks,audio_blocks;
    uint32_t holds,preemptions,owner,attached;
};
/* Configure once using the fully validated immutable complete map. Tests
 * may supply an ordinary host span; the console accepts only its private
 * source bank or reserved work bank. No storage acquisition occurs here. */
bool kui_armada_ce_stream_transport_init(const struct kui_retail_manifest *,
    uintptr_t source_begin,uintptr_t source_end);
uint32_t kui_armada_ce_stream_transport_event(uint32_t event,uintptr_t argument);
/* Read-only bootstrap gate. Attachment is authorized by the stage only
 * after the controller's code, zero state and source pool are verified. */
bool kui_armada_ce_stream_transport_attached(void);
#if KUI_ARMADA_CE_PROGRAM_CHANGE
/* Changes in the game's program (kui/armada_ce_program_change.h): places known,
 * blocks changed, blocks refused, files and KiB the stage searched. */
void kui_armada_ce_stream_transport_program(uint32_t out[5]);
#endif
#if KUI_ARMADA_CE_STREAM_REPORT
/* The low reader's region, read only, for the saved report; NULL until attached. */
const struct kui_retail_async_region *kui_armada_ce_stream_transport_region(void);
#endif
#if KUI_ARMADA_CE_MOVIE_TIMING_HIGH
/* Diagnostic: read-only views of the low service, the low reader's four
 * timing words and its stream counters, NULL until attached. */
struct kui_retail_gd;
struct kui_sci_stream_stats;
const struct kui_retail_gd *kui_armada_ce_stream_transport_service(void);
const volatile uint32_t *kui_armada_ce_stream_transport_movie_timing(void);
const volatile struct kui_sci_stream_stats *kui_armada_ce_stream_transport_stream_stats(void);
#endif
#if KUI_ARMADA_CE_PLAY_TIMING
/* Diagnostic: the transport's music and game block totals, its music grants
 * while a game read was active and its preemptions (in that order); and the
 * controller's read observer, which the transport calls with the service's
 * request at each attached bus event (GD calls, data blocks, interrupts). */
void kui_armada_ce_stream_transport_play_counts(uint32_t out[4]);
void kui_armada_ce_play_read(uint32_t token,bool pending,bool reading,uint32_t sectors,
    bool produced,uint32_t grants);
/* The worker's step, timed by the controller: mark before it, then its fresh
 * PCM (UINT32_MAX unless the music is playing) and urgency after it. */
void kui_armada_ce_play_step_begin(uint32_t mark[3]);
void kui_armada_ce_play_step_end(const uint32_t mark[3],uint32_t reserve_bytes,bool urgent);
#endif
/* Masked authored-state update only. Enter urgency at one second of fresh
 * PCM, leave at1.5 seconds, and clear when inactive. A changed priority
 * applies at the next AUDIO grant; DATA's16-block allowance and its
 * synchronous one-reception preemption remain unchanged. */
void kui_armada_ce_stream_transport_priority(uint32_t fresh_bytes,bool active);
bool kui_armada_ce_stream_transport_urgent(void);
#if KUI_ARMADA_CE_STREAM_EMERGENCY_PIO
/* Masked authored-state update only. The source worker receives by
 * programmed transfers only while the music plays with at most half a
 * second of fresh PCM, until it has one second again; otherwise by DMA,
 * urgent or not, prefill included. Without this build switch the worker
 * receives by programmed transfers whenever the music is urgent. */
void kui_armada_ce_stream_transport_pio_floor(uint32_t fresh_bytes,bool playing);
bool kui_armada_ce_stream_transport_pio(void);
#endif
/* Masked state query for bounded worker visits: a pending AUDIO lease has
 * no reception in flight. The next pump can consume a ready block or
 * continue a sliced token search. Does not poll, fetch, copy or wait. */
bool kui_armada_ce_stream_transport_worker_can_pump(void);
enum kui_armada_ce_stream_transport_status kui_armada_ce_stream_transport_submit(
    uint32_t epoch,uint32_t raw_lba,uint32_t sectors,uintptr_t destination,uint32_t capacity);
/* At most one received block is copied and one reception started per pump.
 * The caller supplies its short IRQ-masked integer-only bridge. */
enum kui_armada_ce_stream_transport_status kui_armada_ce_stream_transport_pump(void);
/* Source-worker bridge only: urgent reception uses PIO, still at most one
 * block per call. The worker restores IRQs between calls and bounds the
 * visit to its current source job. An in-flight DMA is only polled. */
enum kui_armada_ce_stream_transport_status kui_armada_ce_stream_transport_pump_worker(void);
#if KUI_ARMADA_CE_STREAM_RUNS
/* The source worker's visit to its current job's runs
 * (docs/wince-music-runs.md), entered with interrupts enabled: it masks them
 * itself to start or end a run, and checks and copies up to 32 of the run's
 * blocks with them enabled. Call before the job's pumps, never from an
 * interrupt or a game call. */
void kui_armada_ce_stream_transport_run_visit(void);
#endif
enum kui_armada_ce_stream_transport_status kui_armada_ce_stream_transport_snapshot(
    uint32_t epoch,struct kui_armada_ce_stream_transport_snapshot *);
enum kui_armada_ce_stream_transport_status kui_armada_ce_stream_transport_cancel(uint32_t epoch);
#ifdef KUI_ARMADA_CE_STREAM_TRANSPORT_TEST
void kui_armada_ce_stream_transport_test_reset(void);
#endif
#endif
