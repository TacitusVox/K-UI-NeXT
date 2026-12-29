/* SPDX-License-Identifier: GPL-3.0-only */
#if defined(KUI_NATIVE_AIRFORCE) && KUI_NATIVE_AIRFORCE
#include "kui/native_airforce.h"
#endif
#include "kui/toy_test_build.h"
/* Passive one-pair proof, or a separately enabled bounded read-only bridge. */
#include "kui/vmu_native_passive.h"
#if KUI_TOY_POOL_WATCH
#include "kui/toy_pool_watch.h"
#endif
#include "kui/vmu_native_background.h"
#include "kui/native_session.h"
#if KUI_TOY_TEST_BUILD
#if KUI_NATIVE_SESSION_CONTROLS
#include "kui/native_return.h"
#include "kui/native_disc_set.h"
#include "kui/native_session_binding.h"
#include "kui/native_readahead.h"
#endif
#if KUI_NATIVE_SESSION_CONTROLS || KUI_TOY_SUITE_MODE
#include "native_return_hardware.h"
#endif
#else
#if KUI_NATIVE_SESSION_CONTROLS
#include "kui/native_return.h"
#include "kui/native_disc_set.h"
#include "kui/native_session_binding.h"
#include "kui/native_readahead.h"
#include "native_return_hardware.h"
#endif
#endif
#if KUI_NATIVE_BACKGROUND_COMPACT && \
    (!KUI_NATIVE_READAHEAD || !KUI_NATIVE_SPLIT_CONTROLLER_ISOLATION || \
     !KUI_NATIVE_SPLIT_CONTROLLER_GENERAL || !KUI_VMU_NATIVE_CACHED_CODE || \
     !KUI_VMU_NATIVE_PERSISTENT_PROBE)
#error "Compact Background worker requires its complete persistent General reader profile"
#endif
#if KUI_NATIVE_TOY_CACHE_CAPTURE && (!KUI_NATIVE_BACKGROUND_COMPACT || \
     !KUI_NATIVE_SPLIT_CONTROLLER_STREAM_GUARD || !KUI_NATIVE_REQUEST_TIMING)
#error "Toy cache capture requires the compact X stream guard and request timing"
#endif
#if KUI_NATIVE_DISC_CHECK_PASS && !KUI_VMU_NATIVE_PERSISTENT_PROBE
#error "KUI_NATIVE_DISC_CHECK_PASS drops exit witnesses of the persistent worker only"
#endif
#include "retail_display.h"
#include <string.h>
#if KUI_VMU_NATIVE_READONLY_PROBE || KUI_VMU_NATIVE_PERSISTENT_PROBE
#include "kui/vmu_readonly.h"
#include "kui/vmu_readonly_overlay.h"
#include "kui/vmu_native_lifetime.h"
#define READONLY_PAIR_LIMIT 3600u
extern uint32_t kui_vmu_native_readonly_release_resume;
#endif
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
#include "kui/vmu_durable.h"
#if KUI_SMASH_NATIVE_MENU
#include "kui/smash_native_return.h"
#endif
#include "kui/vmu_native_live.h"
#include "kui/vmu_native_terminal_dispatch.h"
#include "kui/vmu_native_patch.h"
#include "kui/vmu_native_profile.h"
#include "kui/vmu_volatile_chain.h"
#include "kui/vmu_native_trace.h"
#include "vmu_native_fault_capture.h"
#include "vmu_native_sdk_coherence.h"
#include "sd_reader.h"
#if KUI_TOY_CDDA_SURVEY
#include "kui/toy_cdda_survey.h"
#endif
#if KUI_TOY_CDDA_CARD
#include "kui/toy_cdda_player.h"
#endif
#if KUI_TOY_CDDA_OUTPUT
#include "kui/toy_cdda_output.h"
#endif
#if KUI_VMU_NATIVE_VIRTUAL_ADDRESS == 1u
__asm__(".global __kui_native_virtual_slot_worker\n.set __kui_native_virtual_slot_worker,1\n");
#else
__asm__(".global __kui_native_virtual_slot_worker\n.set __kui_native_virtual_slot_worker,2\n");
#endif
#if KUI_NATIVE_SESSION_CONTROLS
_Static_assert(KUI_VMU_READONLY_OVERLAY_STAGED_FRAMES==1u,
    "Session controls owns one virtual receive slot per bank");
__asm__(".global __kui_native_session_controls_worker\n"
        ".set __kui_native_session_controls_worker,1\n");
#if KUI_VMU_NATIVE_VIRTUAL_ADDRESS == 1u
__asm__(".global __kui_native_session_virtual_slot\n"
        ".set __kui_native_session_virtual_slot,1\n");
#else
__asm__(".global __kui_native_session_virtual_slot\n"
        ".set __kui_native_session_virtual_slot,2\n");
#endif
#endif
__asm__(".global __kui_native_controller_failure_witness_worker\n"
        ".set __kui_native_controller_failure_witness_worker,1\n");
__asm__(".global __kui_native_terminal_dispatch_worker\n"
        ".set __kui_native_terminal_dispatch_worker,1\n");
__asm__(".global __kui_native_owned_timer_callbacks_worker\n"
        ".set __kui_native_owned_timer_callbacks_worker,1\n");
#if KUI_NATIVE_CURRENT_BOTTOM_HEAP
__asm__(".global __kui_native_bottom_heap_worker\n"
        ".set __kui_native_bottom_heap_worker,1\n");
#endif
#if KUI_NATIVE_STANDARD_VMU_ISOLATION
__asm__(".global __kui_native_standard_vmu_isolation_worker\n"
        ".set __kui_native_standard_vmu_isolation_worker,1\n");
#endif
#if KUI_NATIVE_STANDARD_VMU_ISOLATION || KUI_NATIVE_READER_ONLY_ISOLATION || KUI_NATIVE_METADATA_CACHE_ISOLATION || KUI_NATIVE_SPLIT_CONTROLLER_ISOLATION
#if KUI_NATIVE_PHYSICAL_DISC
#if defined(KUI_VMU_VIRTUAL_A1) && KUI_VMU_VIRTUAL_A1
__asm__(".global __kui_native_physical_disc_virtual_slot\n"
        ".set __kui_native_physical_disc_virtual_slot,1\n");
#else
__asm__(".global __kui_native_physical_disc_virtual_slot\n"
        ".set __kui_native_physical_disc_virtual_slot,2\n");
#endif
_Static_assert(KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES==KUI_DISC_VMU_LEASE_BYTES &&
    KUI_VMU_NATIVE_BACKGROUND_WORKER_BYTES==KUI_DISC_VMU_WORKER_BYTES,
    "Physical disc owns its 72 KiB worker and independent serial support");
__asm__(".global __kui_native_physical_disc_worker\n"
        ".set __kui_native_physical_disc_worker,1\n"
        ".global __kui_native_isolation_lease_bytes\n"
        ".set __kui_native_isolation_lease_bytes,0x14000\n");
#elif KUI_NATIVE_VMU_LITE
_Static_assert(KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES==UINT32_C(0x12000),
    "VMU-lite allocation contains exactly its worker and stack");
__asm__(".global __kui_native_vmu_only_worker\n"
        ".set __kui_native_vmu_only_worker,1\n"
        ".global __kui_native_vmu_lite_worker\n"
        ".set __kui_native_vmu_lite_worker,1\n"
        ".global __kui_native_isolation_lease_bytes\n"
        ".set __kui_native_isolation_lease_bytes,0x12000\n");
#elif KUI_NATIVE_VMU_ONLY
_Static_assert(KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES==UINT32_C(0x1c000),
    "VMU-only allocation contains exactly its worker and stack");
__asm__(".global __kui_native_vmu_only_worker\n"
        ".set __kui_native_vmu_only_worker,1\n"
        ".global __kui_native_isolation_lease_bytes\n"
        ".set __kui_native_isolation_lease_bytes,0x1c000\n");
#elif KUI_NATIVE_BACKGROUND_COMPACT
#if KUI_NATIVE_LONG_MAP
_Static_assert(KUI_VMU_NATIVE_BACKGROUND_WORKER_BYTES==KUI_VMU_NATIVE_PASSIVE_SPAN &&
    KUI_VMU_NATIVE_PASSIVE_SPAN==0x10d00u && KUI_VMU_NATIVE_PASSIVE_STACK_BYTES==0x7c0u &&
    KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES==0x47000u,
    "The 224-slot map preserves the full stack and complete E1b lease");
#elif KUI_TOY_CDDA_PAGE
_Static_assert(KUI_VMU_NATIVE_BACKGROUND_WORKER_BYTES==UINT32_C(0x11000) &&
    KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES==(KUI_TOY_CART_LEASE?UINT32_C(0x37000):UINT32_C(0x47000)),
    "Test 103's compact Background worker and its complete reader lease");
#else
_Static_assert(KUI_VMU_NATIVE_BACKGROUND_WORKER_BYTES==UINT32_C(0x12000) &&
    KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES==UINT32_C(0x47000),
    "Compact Background worker and its complete reader lease");
#endif
#if defined(KUI_TOY_CART_LEASE) && KUI_TOY_CART_LEASE
__asm__(".global __kui_native_background_compact_worker\n"
        ".set __kui_native_background_compact_worker,1\n"
        ".global __kui_native_isolation_lease_bytes\n"
        ".set __kui_native_isolation_lease_bytes,0x37000\n");
#else
__asm__(".global __kui_native_background_compact_worker\n"
        ".set __kui_native_background_compact_worker,1\n"
        ".global __kui_native_isolation_lease_bytes\n"
        ".set __kui_native_isolation_lease_bytes,0x47000\n");
#endif
#elif KUI_NATIVE_GENERAL_LEAN_LAYOUT
_Static_assert(KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES==UINT32_C(0x51000),
    "General isolation owns its exact compact lease");
__asm__(".global __kui_native_isolation_lease_bytes\n"
        ".set __kui_native_isolation_lease_bytes,0x51000\n");
#else
_Static_assert(KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES==UINT32_C(0x55000),
    "Diagnostic isolation retains its exact complete lease");
__asm__(".global __kui_native_isolation_lease_bytes\n"
        ".set __kui_native_isolation_lease_bytes,0x55000\n");
#endif
#endif
#if KUI_NATIVE_READER_ONLY_ISOLATION
__asm__(".global __kui_native_reader_only_isolation_worker\n"
        ".set __kui_native_reader_only_isolation_worker,1\n");
#endif
#if KUI_NATIVE_RA_TICK_OFF_ISOLATION
__asm__(".global __kui_native_ra_tick_off_isolation_worker\n"
        ".set __kui_native_ra_tick_off_isolation_worker,1\n");
#endif
#if KUI_NATIVE_E1_WAIT_CAPTURE
__asm__(".global __kui_native_e1_wait_capture_worker\n"
        ".set __kui_native_e1_wait_capture_worker,1\n");
#endif
#if KUI_NATIVE_MAPLE_BYPASS_ISOLATION
__asm__(".global __kui_native_maple_bypass_isolation_worker\n"
        ".set __kui_native_maple_bypass_isolation_worker,1\n");
#endif
#if KUI_NATIVE_MAPLE_DELAY_ISOLATION
__asm__(".global __kui_native_maple_delay_isolation_worker\n"
        ".set __kui_native_maple_delay_isolation_worker,1\n");
#endif
#if KUI_NATIVE_MAPLE_DELAY_COMPLETE_ONLY_ISOLATION
__asm__(".global __kui_native_maple_delay_complete_only_isolation_worker\n"
        ".set __kui_native_maple_delay_complete_only_isolation_worker,1\n");
#endif
#if KUI_NATIVE_MAPLE_DELAY_SUBMIT_ONLY_ISOLATION
__asm__(".global __kui_native_maple_delay_submit_only_isolation_worker\n"
        ".set __kui_native_maple_delay_submit_only_isolation_worker,1\n");
#endif
#if KUI_NATIVE_MAPLE_DELAY_POST_START_ISOLATION
__asm__(".global __kui_native_maple_delay_post_start_isolation_worker\n"
        ".set __kui_native_maple_delay_post_start_isolation_worker,1\n");
#endif
#if KUI_NATIVE_SPLIT_CONTROLLER_ISOLATION
__asm__(".global __kui_native_split_controller_isolation_worker\n"
        ".set __kui_native_split_controller_isolation_worker,1\n");
#endif
#if KUI_NATIVE_SPLIT_CONTROLLER_GENERAL
__asm__(".global __kui_native_split_controller_general_worker\n"
        ".set __kui_native_split_controller_general_worker,1\n");
#if KUI_NATIVE_GENERAL_LEAN_LAYOUT && KUI_NATIVE_READAHEAD
__asm__(".global __kui_native_vmu_toggle_worker\n"
        ".set __kui_native_vmu_toggle_worker,1\n");
#endif
#endif
#if KUI_NATIVE_SPLIT_CONTROLLER_PREFETCH
__asm__(".global __kui_native_split_controller_prefetch_worker\n"
        ".set __kui_native_split_controller_prefetch_worker,1\n");
#endif
#if KUI_NATIVE_SPLIT_CONTROLLER_STREAM_GUARD
__asm__(".global __kui_native_split_controller_stream_guard_worker\n"
        ".set __kui_native_split_controller_stream_guard_worker,1\n");
#endif
#if KUI_NATIVE_METADATA_CACHE_ISOLATION
__asm__(".global __kui_native_metadata_cache_isolation_worker\n"
        ".set __kui_native_metadata_cache_isolation_worker,1\n");
#define NATIVE_METADATA_OBJECT(name) __attribute__((section(".bss.native_metadata." #name),aligned(32)))
#else
#define NATIVE_METADATA_OBJECT(name)
#endif
#define WORKER_SPAN KUI_VMU_NATIVE_BACKGROUND_WORKER_BYTES
_Static_assert(WORKER_SPAN==KUI_VMU_NATIVE_PASSIVE_SPAN,
    "Worker header, runtime and linker must select the same owned span");
#define PAIR_LIMIT 180000u
#if KUI_NATIVE_SPLIT_CONTROLLER_GENERAL
__asm__(".global __kui_native_general_unbounded_pairs_worker\n"
        ".set __kui_native_general_unbounded_pairs_worker,1\n");
#endif
/* This finite budget belongs to diagnostic experiments only. General uses
 * modulo-uint32 submitted/completed counts: pending and the exact one-pair
 * relation distinguish idle from in-flight even across UINT32_MAX -> 0. */
#else
#define WORKER_SPAN UINT32_C(0x10000)
#define PAIR_LIMIT READONLY_PAIR_LIMIT
#endif
#ifndef NATIVE_METADATA_OBJECT
#define NATIVE_METADATA_OBJECT(name)
#endif
#if KUI_NATIVE_METADATA_CACHE_ISOLATION
#define NATIVE_HOT_CONFIG (*cfg)
#define NATIVE_HOT_LIVE (*metadata)
#else
#define NATIVE_HOT_CONFIG config
#define NATIVE_HOT_LIVE live_plan
#endif
#define GUARD UINT32_C(0x4b535431)
#if KUI_NATIVE_VMU_LITE || KUI_NATIVE_BACKGROUND_COMPACT
/* The SDK bank stays 12 KiB; only this capture and the issued copy shrink.
 * chain() refuses a longer list, which stops the game instead of handling it. */
#define TX_WORDS (KUI_VMU_NATIVE_LITE_CHAIN_BYTES/4u)
#define ISSUED_CHAIN_BYTES KUI_VMU_NATIVE_LITE_CHAIN_BYTES
#else
#define TX_WORDS (KUI_VMU_NATIVE_TX_BANK_BYTES/4u)
#define ISSUED_CHAIN_BYTES KUI_VMU_VOLATILE_CHAIN_PASSTHROUGH_BYTES
#endif
extern const struct kui_vmu_native_passive_exports kui_vmu_native_worker_exports;
extern uint32_t kui_vmu_native_passive_resume,kui_vmu_native_passive_consumer;
#if KUI_NATIVE_EARLY_SDK
extern uint32_t kui_vmu_native_passive_submit_pd109;
#endif
extern uint32_t stack_bottom[] __asm__("__vmu_native_worker_stack_bottom");
extern uint32_t stack_top[] __asm__("__vmu_native_worker_stack_top");
static struct kui_vmu_native_passive_config config NATIVE_METADATA_OBJECT(config);
static struct {
    uint32_t armed,pending,submitted,completed,error,source,bytes,descriptors,nops;
    uint32_t submit_sr,complete_sr,rx_slots,hash,first_rx,first_response,last_response;
    uint32_t fault_at,fault_value,fault_expect,runtime_result;
#if KUI_VMU_NATIVE_READONLY_PROBE || KUI_VMU_NATIVE_PERSISTENT_PROBE
    uint32_t proof,overlay_result;
#endif
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
    uint32_t frame_address,frame_pr,frame_sr;
#endif
} state;
#if KUI_TOY_CDDA_SHARE
#if !KUI_TOY_CDDA_SLIM || !KUI_TOY_SUITE_MODE
#error "KUI_TOY_CDDA_SHARE needs the builds in which reader_only() is the constant true"
#endif
#else
static uint32_t captured[TX_WORDS];
#endif
static uint32_t receivers[48];
#if KUI_VMU_NATIVE_READONLY_PROBE || KUI_VMU_NATIVE_PERSISTENT_PROBE
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
#if KUI_TOY_CDDA_SLIM
/* Test 103 (SLIM): this reader never starts the saved card. Its worker
 * clears this state at arm, reads these five words and compares the state's
 * address; nothing writes it (docs/cdda-background-test-103.md). The stand-in
 * holds the words that are read, in the real structure's order. */
#if !KUI_TOY_SUITE_MODE
#error "KUI_TOY_CDDA_SLIM needs the builds in which reader_only() is the constant true"
#endif
static struct {
    uint32_t ready,faulted,handling,inflight,commits;
} durable_card;
#else
static struct kui_vmu_durable durable_card;
#endif
#if KUI_TOY_SUITE_MODE
static union {
    uint8_t bytes[ISSUED_CHAIN_BYTES];
    struct {
        uint8_t reserved[2048];
        struct kui_native_return_controller_workspace controller;
    } terminal;
#if KUI_TOY_CDDA_SHARE
    /* Room round 2 (SHARE): arm's ranges, then play's chain copy, then the
     * report's workspace. Their lives never overlap: arm runs before any
     * hook, chain() only under the hooks, and the report never returns
     * (docs/cdda-room-round-2-spec.md). */
    uint32_t chain_copy[TX_WORDS];
    struct kui_vmu_native_lifetime_range arm_ranges[KUI_VMU_NATIVE_LIFETIME_RANGES];
#endif
} issued_chain_storage;
#define issued_chain issued_chain_storage.bytes
_Static_assert(sizeof(issued_chain_storage)==ISSUED_CHAIN_BYTES,
    "Terminal Maple workspace fits the retired issued chain");
#if KUI_TOY_CDDA_SHARE
#define captured issued_chain_storage.chain_copy
#define protected_ranges issued_chain_storage.arm_ranges
_Static_assert(sizeof(captured)==ISSUED_CHAIN_BYTES &&
    sizeof(protected_ranges)<=ISSUED_CHAIN_BYTES &&
    offsetof(__typeof__(issued_chain_storage),terminal.controller)==2048u,
    "Room round 2: the three share the terminal's block as laid out today");
#endif
#else
#if KUI_TOY_CDDA_SHARE
#error "KUI_TOY_CDDA_SHARE needs the builds in which reader_only() is the constant true"
#endif
static _Alignas(32) uint8_t issued_chain[ISSUED_CHAIN_BYTES];
#endif
static struct kui_vmu_volatile_chain_frame chain_frames[KUI_VMU_VOLATILE_CHAIN_FRAMES];
static struct kui_vmu_volatile_chain_plan issued_plan;
static struct kui_vmu_native_passive_frame completion_frame;
static struct kui_vmu_native_live live_plan NATIVE_METADATA_OBJECT(live);
/* A controller/main-unit-query pair keeps the original SDK DMA chain. This private
 * snapshot grants only one parent-presence byte, never a virtual reply or
 * storage operation. A bounded miss uses the unchanged complete VMU path. */
#define CONTROLLER_WORDS 32u
#define CONTROLLER_FRAMES 4u
static struct {
    uint32_t pending,bank,source,words,count,nops,parent;
    uint32_t snapshot[CONTROLLER_WORDS];
    struct {uint32_t rx,header;} frames[CONTROLLER_FRAMES];
} controller_pair;
enum native_controller_pending {
    NATIVE_CONTROLLER_IDLE=0u,NATIVE_CONTROLLER_PREPARED=1u,NATIVE_CONTROLLER_CAPTURED=2u,
    NATIVE_CONTROLLER_STOPPED=3u
};
#if !KUI_TOY_CDDA_SHARE
static struct kui_vmu_native_lifetime_range protected_ranges[KUI_VMU_NATIVE_LIFETIME_RANGES];
#endif
static unsigned protected_count;
static struct kui_vmu_native_lifetime_plan lifetime_plan NATIVE_METADATA_OBJECT(lifetime);
#if KUI_SMASH_NATIVE_MENU
/* Exact MDE owner: three aligned SDK heads (9 words), two pointer cells,
 * three source-discovered exit heads (3+4+4 words), one coherence cell: 23.
 * Keep one spare; larger plans fail closed. Other profiles retain 32. */
_Static_assert(KUI_VMU_NATIVE_EXIT_ENTRIES==4u,"Menu hook witness capacity derivation");
#define HOOK_WITNESSES 24u
#else
#define HOOK_WITNESSES 32u
#endif
#if KUI_NATIVE_METADATA_CACHE_ISOLATION
struct native_hook_witness {uint32_t address,value,mask;};
static struct native_hook_witness hook_witness[HOOK_WITNESSES] NATIVE_METADATA_OBJECT(hooks);
#else
static struct {uint32_t address,value,mask;} hook_witness[HOOK_WITNESSES];
#endif
static unsigned hook_witness_count;
static uint32_t hook_witness_ready;
#if KUI_NATIVE_HEAP_RESTART
#include "kui/native_heap_restart.h"
extern struct kui_native_heap_restart_block kui_native_heap_restart_block;
extern const char kui_native_heap_restart_entry[];
#endif
#if KUI_NATIVE_DRIVER_RESTART
#if !KUI_TOY_SUITE_MODE || !KUI_NATIVE_SPLIT_CONTROLLER_ISOLATION || !KUI_NATIVE_HEAP_RESTART
#error "KUI_NATIVE_DRIVER_RESTART is the CD music reader's: suite mode, split isolation, heap restart"
#endif
/* docs/cdda-d1-spec-s-h1.md 2.4: retires of a capture whose driver restarted.
 * No longer drawn on the stop page (H1's room); the models read it. */
static uint32_t driver_restarts;
#endif
#include "vmu_native_metadata_cache.inc"
static struct {
    struct kui_vmu_native_profile timing;
    uint32_t clock_started,clock_first,clock_last,clock_samples,clock_invalid;
    uint32_t ccr_first,ccr_last,ice_off,gesture_count,active,capture_poll_start;
    uint32_t fast_submit,full_submit,fast_complete,full_complete;
} diagnostic;
#include "vmu_native_phase.inc"
static struct native_phase_state diagnostic_phase;
#if KUI_NATIVE_READER_DIAGNOSTIC
#include "vmu_native_reader_capture.inc"
#endif
#if KUI_NATIVE_LOADER_TIMELINE
#include "vmu_native_loader_timeline.inc"
#endif
static bool persistent_storage_guard(void);
static bool persistent_context_guard(void);
static bool installed_hooks_valid(void);
static bool reader_only(void) {
#if KUI_TOY_SUITE_MODE
    /* Suite admission forces the physical-controller-only path. Keep the
     * terminal services in this worker by removing unreachable VMU code. */
    return true;
#elif KUI_NATIVE_SPLIT_CONTROLLER_GENERAL && KUI_NATIVE_GENERAL_LEAN_LAYOUT && KUI_NATIVE_READAHEAD
    return config.diagnostics==KUI_VMU_NATIVE_DIAGNOSTICS_READER_ONLY;
#else
    return false;
#endif
}
#if KUI_NATIVE_SPLIT_CONTROLLER_ISOLATION
static bool split_controller_geometry(void);
#endif
#ifdef KUI_VMU_NATIVE_PASSIVE_HOST_TEST
static struct {unsigned heap,layout,runtime,chain,hooks,storage;} measured_work;
#define RECORD_WORK(field) (++measured_work.field)
#else
#define RECORD_WORK(field) ((void)0)
#endif
static int persistent_handler(void *context,const uint8_t *request,size_t request_bytes,
    uint8_t *response,size_t capacity,size_t *response_bytes) {
    if(reader_only()) return 0;
    return kui_vmu_durable_handle(context,request,request_bytes,response,capacity,response_bytes);
}
static int persistent_admit(void *context,uint32_t header,uint32_t payload0,uint32_t payload1) {
    if(reader_only()) return 0;
    return kui_vmu_durable_admit(context,header,payload0,payload1);
}
#else
static struct kui_vmu_readonly card;
static int readonly_handler(void *context,const uint8_t *request,size_t request_bytes,
    uint8_t *response,size_t capacity,size_t *response_bytes) {
    return kui_vmu_readonly_handle(context,request,request_bytes,response,capacity,response_bytes);
}
#endif
#if KUI_TOY_CDDA_SLIM
/* Test 103 (SLIM): the head of struct kui_vmu_readonly_overlay, the same
 * members in the same order up to target_count. This reader reads admitted
 * and pending and counts in stats; the frames and the staged reply behind
 * the head belong to functions that cannot run here and are not linked. */
#if !KUI_VMU_NATIVE_PERSISTENT_PROBE
#error "KUI_TOY_CDDA_SLIM stands in for the persistent worker's reply state"
#endif
static struct toy_cdda_slim_overlay {
    struct kui_vmu_readonly_overlay_stats stats;
    kui_vmu_readonly_overlay_handler handler;
    kui_vmu_readonly_overlay_admit admit;
    void *context;
    uint32_t magic, admitted, pending, address;
    uint32_t frame_count, parent_index, target_count;
} overlay;
_Static_assert(offsetof(struct toy_cdda_slim_overlay,stats)==offsetof(struct kui_vmu_readonly_overlay,stats) &&
    offsetof(struct toy_cdda_slim_overlay,handler)==offsetof(struct kui_vmu_readonly_overlay,handler) &&
    offsetof(struct toy_cdda_slim_overlay,admit)==offsetof(struct kui_vmu_readonly_overlay,admit) &&
    offsetof(struct toy_cdda_slim_overlay,context)==offsetof(struct kui_vmu_readonly_overlay,context) &&
    offsetof(struct toy_cdda_slim_overlay,magic)==offsetof(struct kui_vmu_readonly_overlay,magic) &&
    offsetof(struct toy_cdda_slim_overlay,admitted)==offsetof(struct kui_vmu_readonly_overlay,admitted) &&
    offsetof(struct toy_cdda_slim_overlay,pending)==offsetof(struct kui_vmu_readonly_overlay,pending) &&
    offsetof(struct toy_cdda_slim_overlay,address)==offsetof(struct kui_vmu_readonly_overlay,address) &&
    offsetof(struct toy_cdda_slim_overlay,target_count)==offsetof(struct kui_vmu_readonly_overlay,target_count),
    "The stand-in is the head of the reply state, member for member");
#include "kui/target.h"
#ifdef KUI_SH_COMPILER
_Static_assert(sizeof(struct toy_cdda_slim_overlay)==96u &&
    offsetof(struct kui_vmu_readonly_overlay,frames)==96u && sizeof(durable_card)==20u,
    "The stand-ins are 96 and 20 bytes");
#endif
/* What kui_vmu_readonly_overlay_init_backend_address() stores for these
 * arguments. It can refuse only a missing handler or an address other than
 * 1 or 2, and both are fixed here. */
_Static_assert(KUI_VMU_NATIVE_VIRTUAL_ADDRESS==1u || KUI_VMU_NATIVE_VIRTUAL_ADDRESS==2u,
    "The reply state's address is A1 or A2");
static int toy_cdda_slim_overlay_init(void) {
    memset(&overlay,0,sizeof(overlay));
    overlay.magic=UINT32_C(0x56524f31);overlay.handler=persistent_handler;overlay.admit=persistent_admit;
    overlay.address=KUI_VMU_NATIVE_VIRTUAL_ADDRESS;overlay.context=&durable_card;overlay.admitted=1u;
    return KUI_VMU_OVERLAY_OK;
}
#else
static struct kui_vmu_readonly_overlay overlay;
#endif
static struct kui_vmu_readonly_overlay_frame overlay_frames[KUI_VMU_READONLY_OVERLAY_FRAMES];
#endif
#ifndef RECORD_WORK
#define RECORD_WORK(field) ((void)0)
#endif
#ifdef KUI_VMU_NATIVE_PASSIVE_HOST_TEST
extern bool kui_vmu_native_passive_test_read(uint32_t,unsigned,uint32_t *);
extern uint32_t kui_vmu_native_passive_test_sr(void);
extern uint32_t kui_vmu_native_passive_test_sp(void);
extern uint32_t kui_vmu_native_passive_test_guard(uint32_t,unsigned);
extern void kui_vmu_native_passive_test_terminal(uint32_t,uint32_t) __attribute__((noreturn));
#ifndef KUI_VMU_NATIVE_TEST_SELF_ADDRESS
#define KUI_VMU_NATIVE_TEST_SELF_ADDRESS UINT32_C(0xac700000)
#endif
#define SELF_ADDRESS KUI_VMU_NATIVE_TEST_SELF_ADDRESS
#define STACK_LOW (SELF_ADDRESS+WORKER_SPAN-KUI_VMU_NATIVE_PASSIVE_STACK_BYTES)
#define STACK_HIGH (SELF_ADDRESS+WORKER_SPAN)
static uint32_t current_sr(void) {return kui_vmu_native_passive_test_sr();}
static uint32_t current_sp(void) {return kui_vmu_native_passive_test_sp();}
#if KUI_VMU_NATIVE_READONLY_PROBE || KUI_VMU_NATIVE_PERSISTENT_PROBE
extern uint8_t *kui_vmu_native_passive_test_rx(uint32_t,unsigned);
#endif
#else
#define SELF_ADDRESS ((uint32_t)(uintptr_t)&kui_vmu_native_worker_exports)
#define STACK_LOW ((uint32_t)(uintptr_t)stack_bottom)
#define STACK_HIGH ((uint32_t)(uintptr_t)stack_top)
static uint32_t current_sr(void) {uint32_t r;__asm__ volatile("stc sr,%0":"=r"(r));return r;}
static uint32_t current_sp(void) {uint32_t r;__asm__ volatile("mov r15,%0":"=r"(r));return r;}
#endif
/* Cold arm runs on the stage-admitted P2 stack. After arm, every runtime
 * gateway uses its P1 alias; private C frames are dead before game code can
 * change cache mode. Persistent worker state and DMA buffers stay in P2. */
static uint32_t active_stack_low(void) {
#if KUI_VMU_NATIVE_CACHED_CODE
    return STACK_LOW-(state.armed?UINT32_C(0x20000000):0u);
#else
    return STACK_LOW;
#endif
}
#if KUI_TOY_CDDA_OUTPUT
/* Test 85 (OUTPUT): how much of the private stack lies below the caller, or
 * 0 on any other stack. stack_valid admits a completion with as little as
 * 256 bytes; the sound output goes deeper, asks, and runs only with
 * KUI_TOY_CDDA_OUTPUT_STACK (include/kui/toy_cdda_output.h). */
__attribute__((noinline)) uint32_t kui_vmu_native_passive_stack_room(void) {
    const uint32_t sp=current_sp(),low=active_stack_low();
    return sp>=low && sp<low+KUI_VMU_NATIVE_PASSIVE_STACK_BYTES?sp-low:0u;
}
#if defined(KUI_TOY_CDDA_RESERVE) && KUI_TOY_CDDA_RESERVE
/* Test 100: the first word of the launched program's verified SHA-256, for
 * the CD music's output (src/loader/toy_cdda_output.c, slots()). */
uint32_t kui_vmu_native_passive_image_word(void);
uint32_t kui_vmu_native_passive_image_word(void) {
    uint32_t word;
    memcpy(&word,config.driver.image_sha256,sizeof(word));
    return word;
}
#endif
#endif
/* Call only after admitting SP against its exact active-alias bounds. Canary
 * loads follow that same alias, so a dirty cached overflow cannot be hidden
 * by sampling the old P2 backing bytes. The bottom256B remain a guard border. */
static uint32_t guard(uint32_t sp,unsigned i) {
    uint32_t address=(STACK_LOW&UINT32_C(0x1fffffff))|(sp&UINT32_C(0xe0000000));
    address+=i*4u;
#ifdef KUI_VMU_NATIVE_PASSIVE_HOST_TEST
    return kui_vmu_native_passive_test_guard(address,i);
#else
    return *(const uint32_t *)(uintptr_t)address;
#endif
}
static uint32_t physical(uint32_t a) {return a&UINT32_C(0x1fffffff);}
static bool ram(uint32_t a,unsigned bytes,unsigned alignment) {
    uint32_t area=a&UINT32_C(0xe0000000),p=physical(a);
    return (area==0u || area==UINT32_C(0x80000000) || area==UINT32_C(0xa0000000)) &&
        !(p&(alignment-1u)) && bytes && p>=UINT32_C(0x0c000000) &&
        p<UINT32_C(0x0d000000) && bytes<=UINT32_C(0x0d000000)-p;
}
/* Preserve every address/width check while allowing the compiler to share
 * this leaf reader. The complete controller lifecycle checks then fit the
 * existing worker reservation without duplicating this admission gate. */
static bool read_value(void *unused,uint32_t a,unsigned width,uint32_t *v) {
    (void)unused;
    if(width!=1u && width!=2u && width!=4u) return false;
    if(!ram(a,width,width) && !(width==4u &&
       (a==UINT32_C(0xa05f6c04) || a==UINT32_C(0xa05f6c10) ||
        a==UINT32_C(0xa05f6c14) || a==UINT32_C(0xa05f6c18)))) return false;
#ifdef KUI_VMU_NATIVE_PASSIVE_HOST_TEST
    return kui_vmu_native_passive_test_read(a,width,v);
#else
    *v=width==1u?*(volatile const uint8_t *)(uintptr_t)a:
        width==2u?*(volatile const uint16_t *)(uintptr_t)a:*(volatile const uint32_t *)(uintptr_t)a;
    return true;
#endif
}
static bool read_heap_raw(void *unused,uint32_t a,uint32_t *v) {return read_value(unused,a,4u,v);}
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
/* Only heap-routing identity reads may recognize the typed terminal table.
 * Its four wrappers and installed fatal-handler patch are rechecked through
 * the raw reader, independently of the allocator/free-list proof. */
static void __attribute__((noipa)) normalize_heap_dispatch(uint32_t address,uint32_t *value) {
#if KUI_NATIVE_METADATA_CACHE_ISOLATION
    const struct kui_vmu_native_passive_config *const cfg=native_cached_config();
#endif
    (void)kui_vmu_native_terminal_dispatch_normalize(&NATIVE_HOT_CONFIG.exits,read_heap_raw,NULL,
        NATIVE_HOT_CONFIG.low_terminal,address,NATIVE_HOT_CONFIG.lease.owner.dispatch_cell,
        NATIVE_HOT_CONFIG.lease.owner.dispatch_table,value);
}
/* Only this exact routing word can change in the normalizer. Keep its full
 * live-table/terminal-hook proof on that path, but do not enter the outlined
 * proof for ordinary heap identities or installed-instruction witnesses.
 * One leaf gate keeps the rejection path free of a callee-save frame without
 * duplicating the gate at every inlined proved-reader callsite. */
__asm__(".global __kui_native_dispatch_read_gate_worker\n"
        ".set __kui_native_dispatch_read_gate_worker,1\n");
static void __attribute__((noipa)) normalize_heap_dispatch_if_routing(
    uint32_t address,uint32_t *value) {
#if KUI_NATIVE_METADATA_CACHE_ISOLATION
    const struct kui_vmu_native_passive_config *const cfg=native_cached_config();
#endif
    if(address==NATIVE_HOT_CONFIG.lease.owner.dispatch_cell &&
       NATIVE_HOT_CONFIG.exits.family==KUI_VMU_NATIVE_EXIT_TERMINAL_DISPATCH)
        normalize_heap_dispatch(address,value);
}
#endif
static bool read_heap(void *unused,uint32_t a,uint32_t *v) {
    if(!read_heap_raw(unused,a,v)) return false;
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
    normalize_heap_dispatch_if_routing(a,v);
#endif
    return true;
}
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
/* The prepared lifetime kernel proves every dynamic address before following
 * it; immutable hook addresses are admitted when their plan is constructed.
 * This reader is private to those paths. General runtime readers keep their
 * original independent span checks. */
static inline __attribute__((always_inline)) bool read_heap_proved(void *unused,uint32_t a,uint32_t *v) {
    (void)unused;
#ifdef KUI_VMU_NATIVE_PASSIVE_HOST_TEST
    if(!kui_vmu_native_passive_test_read(a,4u,v)) return false;
#else
    *v=*(volatile const uint32_t *)(uintptr_t)a;
#endif
    normalize_heap_dispatch_if_routing(a,v);return true;
}
#endif
static bool stack_valid(void) {
    uint32_t sp=current_sp(),low=active_stack_low();
    if(((current_sr()>>4)&15u)!=15u || sp<low+256u || sp>=low+KUI_VMU_NATIVE_PASSIVE_STACK_BYTES) return false;
    for(unsigned i=0;i<16u;i++) if(guard(sp,i)!=GUARD) return false;
    return true;
}
#if KUI_NATIVE_HEAP_RESTART
#include "kui/native_heap_restart.h"
extern struct kui_native_heap_restart_block kui_native_heap_restart_block;
static bool poll_lease_valid(void);
#endif
static bool lease_valid(void) {
    RECORD_WORK(heap);
#if KUI_NATIVE_HEAP_RESTART
    /* docs/cdda-unreal-round-3.md 2.3: once armed, UT's rows (the stage
     * filled the restart block's slot) check the lease as the maple polls
     * do, without walking the free list. Arming still walks it in full. */
    if(state.armed && kui_native_heap_restart_block.slot) return poll_lease_valid();
#endif
    return kui_vmu_native_heap_lease_valid(&config.lease,read_heap,NULL,1u);
}
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
/* Arm established complete free-list exclusion. Reviewed allocate only splits
 * or removes free chunks; release and initializer entry remain intercepted.
 * Both polling callers verify those installed hooks before this bounded
 * identity witness. Full ownership is still renewed by every release check
 * and on both sides of every external storage loan. This is not a replacement
 * for a full check when admitting a new lease or an unobserved allocator. */
/* Shared failure-only row writer; code families 0x200xx, 0x4iirr and
 * 0x5iirr identify transfer, controller and lease polling respectively. */
static bool __attribute__((noinline)) failure_witness(uint32_t code,
    uint32_t address,uint32_t value,uint32_t expected) {
    state.fault_at=address;state.fault_value=value;state.fault_expect=expected;
    state.runtime_result=code;return false;
}
static bool poll_lease_valid(void) {
    RECORD_WORK(heap);
    /* Same admitted static plan, predicate and first-failure read order as
     * lifetime_identity_prepared_inline; retain the actual failed witness. */
    const struct kui_vmu_native_lifetime_plan *p=&lifetime_plan;
    if(p->self!=(uintptr_t)p || p->ready!=KUI_VMU_NATIVE_LIFETIME_READY ||
       p->count>KUI_VMU_NATIVE_LIFETIME_RANGES) {
        uint32_t bad=(p->self!=(uintptr_t)p) | ((p->ready!=KUI_VMU_NATIVE_LIFETIME_READY)<<1) |
            ((p->count>KUI_VMU_NATIVE_LIFETIME_RANGES)<<2);
        return failure_witness(UINT32_C(0x50001),(uint32_t)(uintptr_t)p,bad,0u);
    }
#if KUI_NATIVE_METADATA_CACHE_ISOLATION
    const struct kui_vmu_native_lifetime_plan *const metadata=native_cached_lifetime();
#define NATIVE_LIFETIME_VIEW metadata
#else
#define NATIVE_LIFETIME_VIEW p
#endif
    for(unsigned i=0;i<8u;i++) {
        uint32_t value,address=NATIVE_LIFETIME_VIEW->identity[i].address,expected=NATIVE_LIFETIME_VIEW->identity[i].value;
        if(!read_heap_proved(NULL,address,&value))
            return failure_witness(UINT32_C(0x50002)|(i<<8),address,UINT32_MAX,expected);
        if(value!=expected)
            return failure_witness(UINT32_C(0x50003)|(i<<8),address,value,expected);
    }
    return true;
#undef NATIVE_LIFETIME_VIEW
}
#else
#define poll_lease_valid lease_valid
#endif
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
/* Read-only sampling of the game's timer. The profiler admits the exact
 * existing free-running TMU0 profile; it never starts or reconfigures a clock.
 * This path is opt-in and normal installations take only the flag branches. */
static void diagnostic_sample(struct kui_vmu_native_profile_sample *sample) {
    uint32_t ccr;
#ifdef KUI_VMU_NATIVE_PASSIVE_HOST_TEST
    extern void kui_vmu_native_persistent_test_clock(struct kui_vmu_native_profile_sample *,uint32_t *);
    kui_vmu_native_persistent_test_clock(sample,&ccr);
#else
    sample->frqcr=*(volatile const uint16_t *)(uintptr_t)UINT32_C(0xffc00000);
    sample->tcor=*(volatile const uint32_t *)(uintptr_t)UINT32_C(0xffd80008);
    sample->tcr=*(volatile const uint16_t *)(uintptr_t)UINT32_C(0xffd80010);
    sample->tstr=*(volatile const uint8_t *)(uintptr_t)UINT32_C(0xffd80004);
    sample->counter=*(volatile const uint32_t *)(uintptr_t)UINT32_C(0xffd8000c);
    ccr=*(volatile const uint32_t *)(uintptr_t)UINT32_C(0xff00001c);
#endif
    if(!diagnostic.clock_samples) diagnostic.ccr_first=ccr;
    diagnostic.ccr_last=ccr;
    if(!(ccr&UINT32_C(0x100)) && diagnostic.ice_off!=UINT32_MAX) ++diagnostic.ice_off;
    if(diagnostic.clock_samples!=UINT32_MAX) ++diagnostic.clock_samples;
    if(kui_vmu_native_profile_sample_valid(sample)) {
        if(!diagnostic.clock_started) {
            diagnostic.clock_first=sample->counter;diagnostic.clock_started=1u;
        }
        diagnostic.clock_last=sample->counter;
    } else if(diagnostic.clock_invalid!=UINT32_MAX) ++diagnostic.clock_invalid;
}
static void diagnostic_begin(struct kui_vmu_native_profile_span *span) {
    struct kui_vmu_native_profile_sample sample;
    diagnostic_sample(&sample);kui_vmu_native_profile_begin(span,&sample);
}
/* These reads are diagnostic observations, never additional authority for a
 * transfer or storage loan. Stack reads keep the inherited cache alias. */
static bool diagnostic_phase_read(void *unused,uint32_t address,unsigned width,uint32_t *value) {
    (void)unused;
    if(width!=4u || (!ram(address,4u,4u) && address!=UINT32_C(0xa05f80d8) &&
       address!=UINT32_C(0xa05f80cc) && address!=UINT32_C(0xa05f80d0) &&
       address!=UINT32_C(0xa05f810c) && address!=UINT32_C(0xff000028)
#if KUI_NATIVE_E1_WAIT_CAPTURE
       && address!=UINT32_C(0xffd8000c)
#endif
       )) return false;
#ifdef KUI_VMU_NATIVE_PASSIVE_HOST_TEST
#if KUI_NATIVE_E1_WAIT_CAPTURE
    extern bool kui_native_wait_capture_test_read(uint32_t,unsigned,uint32_t *);
    return kui_native_wait_capture_test_read(address,width,value);
#else
    return kui_vmu_native_passive_test_read(address,width,value);
#endif
#else
    *value=*(volatile const uint32_t *)(uintptr_t)address;return true;
#endif
}
static void diagnostic_pair_begin(struct kui_vmu_native_profile_span *span,
    const struct kui_vmu_native_passive_frame *frame,unsigned kind) {
    diagnostic_begin(span);
    native_phase_begin(&diagnostic_phase,kind,(uint32_t)(uintptr_t)frame,
        physical(config.lease.payload)-32u,config.lease.lease_bytes+32u,
        &span->begin,diagnostic_phase_read,NULL);
}
static void diagnostic_end(enum kui_vmu_native_profile_kind kind,
    const struct kui_vmu_native_profile_span *span) {
    struct kui_vmu_native_profile_sample sample;
    diagnostic_sample(&sample);kui_vmu_native_profile_end(&diagnostic.timing,kind,span,&sample);
#if KUI_NATIVE_READER_DIAGNOSTIC
    /* Completion reaches this only after the existing context/lease and
     * response/publication guards passed. Only that proved scope may reset
     * the two reader diagnostic counters in the owned lease tail. */
    if(diagnostic.active && kind==KUI_VMU_NATIVE_PROFILE_COMPLETE) {
        reader_capture_poll(&sample);
#if KUI_NATIVE_LOADER_TIMELINE
        native_loader_timeline_heartbeat(&sample);
#endif
    }
#endif
    if(kind==KUI_VMU_NATIVE_PROFILE_SUBMIT || kind==KUI_VMU_NATIVE_PROFILE_COMPLETE)
        native_phase_end(&diagnostic_phase,&sample,diagnostic_phase_read,NULL);
}
static void diagnostic_report(void) __attribute__((noreturn));
#ifndef KUI_VMU_NATIVE_PASSIVE_HOST_TEST
#if KUI_NATIVE_LOADER_TIMELINE
static void diagnostic_phase_row(const uint32_t values[5]) {
    native_loader_timeline_row(UINT32_MAX,0u,values,5u);
}
#else
static void diagnostic_phase_row(const uint32_t values[5]) {
    char line[46];
    for(unsigned i=0;i<5u;i++) {
        for(unsigned digit=0;digit<8u;digit++)
            line[i*9u+digit]="0123456789ABCDEF"[(values[i]>>(28u-digit*4u))&15u];
        line[i*9u+8u]=' ';
    }
    line[45]=0;retail_display_line(line);
}
#endif
#endif
static void diagnostic_report(void) {
    /* This is the intentional PROFILE terminal, before restoring any display
     * register. The current completion has passed its ordinary ownership and
     * response guards, and its inherited saved frame is still live. The exact
     * Evolution phase collector retains its existing history instead. */
    native_raw_owner_capture(&diagnostic_phase,
        (!KUI_NATIVE_E1_WAIT_CAPTURE && !KUI_NATIVE_METADATA_CACHE_ISOLATION && !KUI_NATIVE_SPLIT_CONTROLLER_ISOLATION && config.diagnostics==KUI_VMU_NATIVE_DIAGNOSTICS_PROFILE),
        state.frame_address,state.frame_pr,state.frame_sr,diagnostic.clock_last,
        physical(config.lease.payload)-32u,
        config.lease.lease_bytes<=UINT32_MAX-32u?config.lease.lease_bytes+32u:0u,
        diagnostic_phase_read,NULL);
#ifdef KUI_VMU_NATIVE_PASSIVE_HOST_TEST
    kui_vmu_native_passive_test_terminal(17u,0u);
#else
    struct retail_display_state display;memcpy(display.regs,config.display,sizeof(display.regs));
    for(;;) {
#if KUI_NATIVE_READER_DIAGNOSTIC
    reader_capture_report(&display);
#if KUI_NATIVE_READAHEAD
    reader_readahead_report(&display);
#endif
#if KUI_NATIVE_LOADER_TIMELINE
    native_loader_timeline_report(&display);
#endif
#endif
    retail_display_restore(&display);
    retail_display_line("VMU LATENCY");
#if KUI_NATIVE_COOP_PUMP
#else
    retail_display_line("STORE TIME IN COMPLETE");
#endif
    retail_display_line("N OK BAD SUM MAX");
    const char *const labels[4]={"SUB","END","FREE","STORE"};
    for(unsigned i=0;i<4u;i++) {
        const struct kui_vmu_native_profile_metric *m=&diagnostic.timing.metric[i];
        retail_display_values(labels[i],(uint32_t[5]){m->calls,m->valid,m->invalid,m->ticks_total,m->ticks_max},5u);
    }
    retail_display_values("WALL SAMPLES BAD FLAGS",(uint32_t[4]){
        diagnostic.clock_started?diagnostic.clock_first-diagnostic.clock_last:0u,
        diagnostic.clock_samples,diagnostic.clock_invalid,diagnostic.timing.flags},4u);
    retail_display_values("FAST/FULL SUB/END",(uint32_t[4]){
        diagnostic.fast_submit,diagnostic.full_submit,diagnostic.fast_complete,diagnostic.full_complete},4u);
    retail_display_line("PHOTO / POWER OFF");
    retail_display_pause(300u);
    retail_display_restore(&display);
    retail_display_line("CLOCK/VIDEO");
    retail_display_line("HEX / 781250HZ");
    retail_display_values("CCR0 CCR1 ICEOFF POLL COMMIT",(uint32_t[5]){
        diagnostic.ccr_first,diagnostic.ccr_last,diagnostic.ice_off,
        state.completed-diagnostic.capture_poll_start,durable_card.commits},5u);
    retail_display_values("MODE N VALID WAIT WRAP",(uint32_t[5]){
        diagnostic_phase.enabled,diagnostic_phase.sequence,diagnostic_phase.valid,
        diagnostic_phase.waits,diagnostic_phase.wraps},5u);
    retail_display_hex("FAULT VEC ARMED",kui_vmu_native_fault_capture_state[7]);
    retail_display_line("PHOTO / POWER OFF");
    retail_display_pause(300u);
    if(diagnostic_phase.enabled==NATIVE_RAW_OWNER_MODE) {
        const struct native_raw_owner *r=&diagnostic_phase.raw;
        retail_display_restore(&display);
        retail_display_line("RAW OWNER STACK");
        retail_display_line("FRAME N FLAGS TICK PR");
        diagnostic_phase_row(r->header);
        retail_display_line("SR LOAD VBL CTRL SCAN");
        diagnostic_phase_row(r->header+5u);
        retail_display_hex("INTEVT",r->event);
        retail_display_line("FLAGS: SPAN1 WORDS2 VIDEO4");
        retail_display_line("RAW / NOT FAULT PC");
        retail_display_pause(300u);
        for(unsigned first=0u;first<r->words;first+=48u) {
            retail_display_restore(&display);
            retail_display_line("RAW OWNER STACK");
            retail_display_line("ADDRESS / RAW WORDS");
            for(unsigned i=first;i<first+48u && i<r->words;i+=4u) {
                /* Four-word groups stay inside the192-word zeroed array;
                 * the recorded count distinguishes a partial final group. */
                uint32_t row[5];row[0]=r->frame+4u*i;
                memcpy(row+1u,r->data+i,4u*sizeof(uint32_t));
                diagnostic_phase_row(row);
            }
            retail_display_line("RAW / NOT FAULT PC");
            retail_display_pause(300u);
        }
    }
    for(unsigned first=0;first<diagnostic_phase.count;first+=4u) {
        retail_display_restore(&display);
        retail_display_line("PHASE HISTORY");
        retail_display_line("KIND+FLAGS IN OUT TICKS I");
        retail_display_line("PC PR SR EVT FR / LOAD VBL CTRL T0 T1");
        for(unsigned i=first;i<first+4u && i<diagnostic_phase.count;i++) {
            unsigned at=(diagnostic_phase.sequence-diagnostic_phase.count+i)&(NATIVE_PHASE_RECORDS-1u);
            const struct native_phase_record *r=&diagnostic_phase.ring[at];
            diagnostic_phase_row((uint32_t[5]){r->kind|(r->flags<<8),r->scan_begin,r->scan_end,
                r->tick_begin-r->tick_end,i});
            diagnostic_phase_row(r->words+8u);
            diagnostic_phase_row(r->words+3u);
        }
        retail_display_line("CLK1 RD2 VID4 FRM8 WAIT10 WRAP20");
        retail_display_pause(300u);
    }
    }
#endif
}
static bool diagnostic_gesture(uint32_t controls) {
    return !(controls&2u) && ((controls>>16)&255u)>=200u && (controls>>24)>=200u;
}
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
/* A deliberate request for this worker's failure page and counters, for a
 * game that stops responding while its controller is still polled: both
 * triggers fully pressed with A, B, X and Y (raw active-low bits 1, 2, 9 and
 * 10, not Start) in 180 consecutive completed transfers. Early drivers
 * also count controller-only fast completions; other drivers' fast
 * completions retain their existing reset of the count. */
#define HELD_REPORT_FRAMES 180u
static uint32_t held_report;
#if KUI_NATIVE_SESSION_CONTROLS
static struct kui_native_disc_set session_discs;
static struct kui_native_return_plan session_return_plan;
static struct {uint32_t active,operation;const struct kui_retail_manifest *next;
    struct kui_loader_sd card;int result;} session_switch;
static struct {uint32_t configured,return_available,disc_hold,disc_latched,exit_pending;
    uint32_t active,result,attempted,return_prepared;} session;
static int native_session_return_transaction(struct kui_loader_sd *loan);
static int native_session_switch_transaction(struct kui_loader_sd *loan);
#endif
static bool held_report_gesture(uint32_t controls) {
    return !(controls&UINT32_C(0x0606)) && ((controls>>16)&255u)>=200u && (controls>>24)>=200u;
}
#endif
static bool diagnostic_fast_gesture(void) {
    for(unsigned i=0;i<controller_pair.count;i++) {
        uint32_t header=controller_pair.frames[i].header,controls;
        if(((header>>14)&3u)==0u && (header&255u)==9u &&
           read_value(NULL,(controller_pair.frames[i].rx+8u)|UINT32_C(0xa0000000),4u,&controls))
            return diagnostic_gesture(controls);
    }
    return false;
}
#if KUI_NATIVE_E1_WAIT_CAPTURE
#include "vmu_native_wait_report.inc"
#endif
static void diagnostic_complete(const struct kui_vmu_native_profile_span *span,bool gesture,bool fast) {
    diagnostic_end(KUI_VMU_NATIVE_PROFILE_COMPLETE,span);
    if(fast) ++diagnostic.fast_complete;else ++diagnostic.full_complete;
    if(!diagnostic.active) {
        diagnostic.gesture_count=gesture?diagnostic.gesture_count+1u:0u;
        if(diagnostic.gesture_count>=30u) {
            bool phase_enabled=diagnostic_phase.enabled!=0u;
            memset(&diagnostic,0,sizeof(diagnostic));diagnostic.active=1u;
            diagnostic.capture_poll_start=state.completed;
            native_phase_reset(&diagnostic_phase,phase_enabled);
#if KUI_NATIVE_READER_DIAGNOSTIC
            reader_capture_start();
#if KUI_NATIVE_LOADER_TIMELINE
            native_loader_timeline_start();
#endif
#endif
        }
    } else if((diagnostic.clock_started && !diagnostic.clock_invalid &&
               diagnostic.clock_first-diagnostic.clock_last>=20u*KUI_VMU_NATIVE_PROFILE_HZ) ||
              state.completed-diagnostic.capture_poll_start>=1200u) diagnostic_report();
}
static void write_mdstar(uint32_t source) {
#ifdef KUI_VMU_NATIVE_PASSIVE_HOST_TEST
    extern void kui_vmu_native_passive_test_write(uint32_t,unsigned,uint32_t);
    kui_vmu_native_passive_test_write(UINT32_C(0xa05f6c04),4u,source);
#else
    *(volatile uint32_t *)(uintptr_t)UINT32_C(0xa05f6c04)=source;
#endif
}
static uint32_t issued_physical(void) {
#ifdef KUI_VMU_NATIVE_PASSIVE_HOST_TEST
    extern uint32_t kui_vmu_native_persistent_test_chain(const void *,unsigned);
    uint32_t address=kui_vmu_native_persistent_test_chain(issued_chain,sizeof(issued_chain));
#else
    uint32_t pointer=(uint32_t)(uintptr_t)issued_chain;
    if((pointer&UINT32_C(0xe0000000))!=UINT32_C(0xa0000000)) return 0u;
    uint32_t address=physical(pointer);
#endif
    uint32_t begin=physical(config.lease.payload);
    return ram(address,sizeof(issued_chain),32u) && address>=begin &&
        address-begin<=WORKER_SPAN-sizeof(issued_chain)?address:0u;
}
#if KUI_TOY_SUITE_MODE && !defined(KUI_VMU_NATIVE_PASSIVE_HOST_TEST)
#include "toy_suite_report_write.inc"
#endif
int kui_vmu_native_persistent_sd_transaction(void *context,struct kui_loader_sd *loan) {
#if KUI_TOY_SUITE_MODE && !defined(KUI_VMU_NATIVE_PASSIVE_HOST_TEST)
    if(context==&config.toy_report)return toy_suite_report_write(loan);
#endif
#if KUI_NATIVE_SESSION_CONTROLS
    if(context==&session_switch && session_switch.active==UINT32_C(0x4b535754)) {
        return native_session_switch_transaction(loan);
    }
    if(context==&session && session.active==UINT32_C(0x4b52544e)) {
        return native_session_return_transaction(loan);
    }
#endif
    if(reader_only() || context!=&durable_card || !loan || !persistent_context_guard()) {
        if(loan) loan->ready=false;
        return -1;
    }
    int result=kui_vmu_durable_transaction(context,loan);
    if(!persistent_context_guard()) {loan->ready=false;return -1;}
    return result;
}
static int persistent_lease(kui_vmu_sd_transaction transaction,void *context) {
    if(reader_only()) return KUI_VMU_SD_LEASE_FAULT;
    if(config.diagnostics==KUI_VMU_NATIVE_DIAGNOSTICS_RAW_CHAIN) return KUI_VMU_SD_LEASE_FAULT;
    struct kui_vmu_native_profile_span span;
    if((!KUI_NATIVE_E1_WAIT_CAPTURE && !KUI_NATIVE_METADATA_CACHE_ISOLATION && !KUI_NATIVE_SPLIT_CONTROLLER_ISOLATION && config.diagnostics==KUI_VMU_NATIVE_DIAGNOSTICS_PROFILE)) diagnostic_begin(&span);
    if(transaction!=kui_vmu_native_persistent_sd_transaction || context!=&durable_card ||
       !persistent_storage_guard()) {
        if((!KUI_NATIVE_E1_WAIT_CAPTURE && !KUI_NATIVE_METADATA_CACHE_ISOLATION && !KUI_NATIVE_SPLIT_CONTROLLER_ISOLATION && config.diagnostics==KUI_VMU_NATIVE_DIAGNOSTICS_PROFILE)) diagnostic_end(KUI_VMU_NATIVE_PROFILE_STORAGE,&span);
        return KUI_VMU_SD_LEASE_FAULT;
    }
#ifdef KUI_VMU_NATIVE_PASSIVE_HOST_TEST
    extern int kui_vmu_native_persistent_test_lease(kui_vmu_sd_transaction,void *);
    int result=kui_vmu_native_persistent_test_lease(transaction,context);
#else
    int (*lease)(kui_vmu_sd_transaction,void *)=(void *)(uintptr_t)config.sd_lease;
    int result=lease(transaction,context);
#endif
    if(!persistent_storage_guard()) result=KUI_VMU_SD_LEASE_FAULT;
    if((!KUI_NATIVE_E1_WAIT_CAPTURE && !KUI_NATIVE_METADATA_CACHE_ISOLATION && !KUI_NATIVE_SPLIT_CONTROLLER_ISOLATION && config.diagnostics==KUI_VMU_NATIVE_DIAGNOSTICS_PROFILE)) diagnostic_end(KUI_VMU_NATIVE_PROFILE_STORAGE,&span);
    return result;
}
static bool protect_range(uint32_t begin,uint32_t bytes) {
    if(protected_count==KUI_VMU_NATIVE_LIFETIME_RANGES || !ram(begin,bytes,1u)) return false;
    protected_ranges[protected_count++]=(struct kui_vmu_native_lifetime_range){begin,bytes};
    return true;
}
static bool protect_sdk(void) {
    if(config.layout.inputs>KUI_VMU_NATIVE_LAYOUT_INPUTS || !config.layout.inputs) return false;
    protected_count=0u;
    if(!protect_range(config.driver.load_address,config.driver.image_bytes) ||
       !protect_range(config.tx_base,2u*KUI_NATIVE_TX_STRIDE(config.layout.inputs)) ||
       !protect_range(config.driver.manager_initial,0x1100u) ||
       !protect_range(config.driver.manager_cell,4u) || !protect_range(config.driver.lock_cell,5u) ||
       !protect_range(config.driver.completion_slot,4u) ||
       !protect_range(config.layout.rx_base,4u) ||
       !protect_range(config.layout.input_array,config.layout.inputs*4u) ||
#if defined(KUI_NATIVE_AIRFORCE) && KUI_NATIVE_AIRFORCE
       !protect_range(config.layout.index_array,
            config.layout.version==KUI_VMU_NATIVE_LAYOUT_COMPUTED_VERSION?0x3cu:config.layout.inputs*4u) ||
#else
       !protect_range(config.layout.index_array,config.layout.inputs*4u) ||
#endif
       (kui_vmu_native_has_gun(config.driver.family) && !protect_range(config.layout.gun_flag,4u)) ||
       !protect_range(config.layout.timer1_callback,4u) ||
       !protect_range(config.layout.timer2_callback,4u)) return false;
    for(unsigned i=0;i<KUI_VMU_NATIVE_RX_SLOTS;i++)
        if(config.layout.rx_slots[i] && !protect_range(config.layout.rx_slots[i],1024u)) return false;
    return kui_vmu_native_lifetime_prepare(&lifetime_plan,&config.lease,read_heap,NULL,1u,
        protected_ranges,protected_count);
}
static bool hook_word(uint32_t address,uint32_t value,uint32_t mask) {
    if(!mask || !ram(address,4u,4u) || hook_witness_count==HOOK_WITNESSES) return false;
    unsigned i=hook_witness_count++;
    hook_witness[i].address=physical(address)|UINT32_C(0xa0000000);
    hook_witness[i].value=value&mask;hook_witness[i].mask=mask;return true;
}
/* Witness a hook's exact bytes with aligned-word masks: twelve for a veneer
 * to target, or eight for the early exit pair's first entry, whose constant
 * head jumps through the next entry's veneer literal. */
static bool prepare_hook_entry(uint32_t address,uint32_t target,unsigned bytes) {
    uint16_t patch[6];
    if(!ram(address,bytes,2u) || !kui_vmu_native_patch_encode(address,target,patch)) return false;
    /* KUI_VMU_NATIVE_PATCH_HEAD: the veneer's first four halfwords with the
     * load displacement three and, at a halfword-aligned entry, a NOP where
     * the veneer's literal begins. */
    if(bytes==8u) {patch[0]=UINT16_C(0xd003);patch[3]=9u;}
    uint32_t word=physical(address)&~3u,value=0u,mask=0u;
    for(unsigned i=0;i<bytes/2u;i++) {
        uint32_t at=physical(address)+2u*i;
        if((at&~3u)!=word) {
            if(!hook_word(word,value,mask)) return false;
            word=at&~3u;value=mask=0u;
        }
        unsigned shift=(at&2u)*8u;
        value|=(uint32_t)patch[i]<<shift;mask|=UINT32_C(0xffff)<<shift;
    }
    return hook_word(word,value,mask);
}
#ifndef KUI_VMU_NATIVE_PASSIVE_HOST_TEST
static bool prepare_sdk_coherence_hook(void) {
    extern const uint32_t kui_vmu_native_trace_exports[10];
    /* No coherence gate is installed for a pd 1.46 or pd 1.09 driver. */
    if(kui_vmu_native_cached_lock(config.driver.family)) return true;
    const uint32_t *table=kui_vmu_native_trace_exports;
    unsigned kind=config.layout.rx_layout==KUI_VMU_NATIVE_RX_UNIFORM48?0u:1u;
#if KUI_NATIVE_PD202
    /* docs/cdda-cleopatra-study.md 4.3: this file has pd 2.02's gate in the
     * variable gate's place, and its wrapper loads the call at +0x32. */
    if(kind) return false;
    kind=kui_vmu_native_pd202(config.driver.family)?1u:0u;
    uint32_t pc=config.layout.initializer_wrapper+(kind?50u:
        config.driver.family==KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1?34u:42u),op,word;
#else
    uint32_t pc=config.layout.initializer_wrapper+(kind?46u:
        config.driver.family==KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1?34u:42u),op,word;
#endif
    uint32_t begin=physical(config.driver.load_address),bytes=config.driver.image_bytes;
    if(table[0]!=UINT32_C(0x4b545231) || table[1]!=2u || table[2]!=40u ||
       !ram(pc,10u,2u) || physical(pc)<begin || bytes<10u ||
       physical(pc)-begin>bytes-10u || !read_value(NULL,pc,2u,&op) || (op&0xff00u)!=0xd300u)
        return false;
    const uint16_t uniform[4]={0x66f2u,0x6573u,0x430bu,0x54f1u};
#if KUI_NATIVE_PD202
    const uint16_t variable[3]={0x430bu,0x0009u,0x1f01u};
    for(unsigned i=0;i<(kind?3u:4u);i++)
#else
    const uint16_t variable[4]={0x67f2u,0x56f1u,0x430bu,0x54f3u};
    for(unsigned i=0;i<4u;i++)
#endif
        if(!read_value(NULL,pc+2u+2u*i,2u,&word) || word!=(kind?variable[i]:uniform[i]))
            return false;
    uint32_t slot=((pc+4u)&~3u)+4u*(op&255u);
    if(!ram(slot,4u,4u) || physical(slot)<begin || physical(slot)-begin>bytes-4u ||
       !read_value(NULL,slot,4u,&word) || !ram(word,12u,2u) ||
       physical(word)!=physical(config.layout.initializer)) return false;
    return hook_word(slot,table[7u+kind],UINT32_MAX);
}
#endif
static bool prepare_installed_hooks(void) {
    hook_witness_ready=0u;hook_witness_count=0u;
    /* An arena lease has no allocator, hence no release or initializer entry
     * to hook; its borrowed literal still holds the low heap hook. In reader
     * R (KUI_NATIVE_ROGUE_SPEAR, docs/cdda-rogue-spear-study.md 6.2) the stage
     * gives the literal its own target back after arm, so an arena's literal
     * is not witnessed there. */
    bool allocator=config.lease.owner.family!=KUI_VMU_NATIVE_HEAP_ARENA;
#if KUI_NATIVE_EARLY_SDK
    /* docs/cdda-early-sdk-spec.md 3.7: pd 1.09's submit sits at 2 mod 4. */
#if KUI_NATIVE_PD107
    /* docs/cdda-early-sdk-pd107-spec.md 3.8: syMalloc 1.01's release sits
     * at 2 mod 4. */
    if((config.driver.submit&3u)!=kui_vmu_native_submit_phase(config.driver.family) ||
       (config.lease.owner.initializer&3u) ||
       (config.lease.owner.release&3u)!=KUI_VMU_NATIVE_HEAP_RELEASE_PHASE(config.lease.owner.family) ||
#else
    if((config.driver.submit&3u)!=kui_vmu_native_submit_phase(config.driver.family) ||
       (config.lease.owner.release|config.lease.owner.initializer)&3u ||
#endif
#else
    if((config.driver.submit|config.lease.owner.release|config.lease.owner.initializer)&3u ||
#endif
       !prepare_hook_entry(config.driver.submit,kui_vmu_native_worker_exports.submit_hook,12u) ||
       (allocator &&
        (!prepare_hook_entry(config.lease.owner.release,kui_vmu_native_worker_exports.release_hook,12u) ||
         !prepare_hook_entry(config.lease.owner.initializer,config.low_terminal,12u))) ||
#if KUI_NATIVE_HEAP_RESTART_START
       /* docs/cdda-h2-spec.md 5.5 (fix H2-A): where the restart block's
        * slot is the startup slot, the stage writes the handler there after
        * arm; that word is witnessed below, not the low heap hook. */
       (
#if KUI_NATIVE_ROGUE_SPEAR
        allocator &&
#endif
        kui_native_heap_restart_block.slot!=config.lease.owner.initializer_slot &&
        !hook_word(config.lease.owner.initializer_slot,config.low_heap_hook,UINT32_MAX)) ||
#elif KUI_NATIVE_ROGUE_SPEAR
       (allocator && !hook_word(config.lease.owner.initializer_slot,config.low_heap_hook,UINT32_MAX)) ||
#else
       !hook_word(config.lease.owner.initializer_slot,config.low_heap_hook,UINT32_MAX) ||
#endif
       !hook_word(config.driver.completion_slot,kui_vmu_native_worker_exports.complete_hook,UINT32_MAX)) return false;
    for(unsigned i=0;i<config.exits.count;i++)
#if KUI_NATIVE_DISC_CHECK_PASS
        /* docs/cdda-disc-check-a1-spec.md 3.4: the stage leaves these
         * windows to the game, so no word of theirs is witnessed. */
        if(kui_vmu_native_exit_hooked(&config.exits,i))
#endif
        if(!prepare_hook_entry(config.exits.entries[i],config.low_terminal,
                               kui_vmu_native_exit_window(&config.exits,i))) return false;
#if KUI_TOY_POOL_WATCH
    /* The stage writes the pool-watch veneer at allocate+0x94 for a tail32
     * allocator only; any other stops the install with its own page. */
    if(config.lease.owner.family==KUI_VMU_NATIVE_HEAP_TAIL32 &&
       !prepare_hook_entry(config.lease.owner.allocate+KUI_TOY_POOL_WATCH_TAIL,
           kui_vmu_native_worker_exports.allocation_failure_hook,12u)) return false;
#endif
#ifndef KUI_VMU_NATIVE_PASSIVE_HOST_TEST
    /* Witness the original initializer call-target word, independently
     * decoded from its exact wrapper, alongside the ordinary DMA hooks. */
    if(!prepare_sdk_coherence_hook()) return false;
#endif
#if KUI_NATIVE_HEAP_RESTART
    /* docs/cdda-unreal-round-2.md 5.4: the second slot holds the handler
     * (filled only for the reviewed rows; the stage writes it after arm). */
    if(kui_native_heap_restart_block.slot &&
       !hook_word(kui_native_heap_restart_block.slot,
           (uint32_t)(uintptr_t)kui_native_heap_restart_entry,UINT32_MAX)) return false;
#endif
    hook_witness_ready=UINT32_C(0x4e485031);return true;
}
static bool installed_hooks_valid(void) {
#if KUI_NATIVE_METADATA_CACHE_ISOLATION
    RECORD_WORK(hooks);
    if(hook_witness_ready!=UINT32_C(0x4e485031)) return false;
    /* Count/ready remain authoritative P2 reads. No external/game caller or
     * metadata writer can intervene in this masked, immutable-plan scope. */
    const unsigned count=hook_witness_count;
    if(!count || count>HOOK_WITNESSES) return false;
    const struct native_hook_witness *const expected=native_cached_hooks();
    for(unsigned i=0;i<count;i++) {
        uint32_t value;
        if(!read_heap_proved(NULL,expected[i].address,&value) ||
           (value&expected[i].mask)!=expected[i].value) return false;
    }
    return true;
#else
    RECORD_WORK(hooks);
    if(hook_witness_ready!=UINT32_C(0x4e485031) || !hook_witness_count ||
       hook_witness_count>HOOK_WITNESSES) return false;
    for(unsigned i=0;i<hook_witness_count;i++) {
        uint32_t value;
        if(!read_heap_proved(NULL,hook_witness[i].address,&value) ||
           (value&hook_witness[i].mask)!=hook_witness[i].value) return false;
    }
    return true;
#endif
}
#endif
#if KUI_VMU_NATIVE_READONLY_PROBE || KUI_VMU_NATIVE_PERSISTENT_PROBE
static uint8_t *readonly_rx(uint32_t address,unsigned bytes) {
    if(!ram(address,bytes,32u)) return NULL;
#ifdef KUI_VMU_NATIVE_PASSIVE_HOST_TEST
    return kui_vmu_native_passive_test_rx(address,bytes);
#else
    return (uint8_t *)(uintptr_t)(address|UINT32_C(0xa0000000));
#endif
}
#endif
static void report(void) __attribute__((noreturn));
static void fail(uint32_t code) __attribute__((noreturn));
#if KUI_TOY_SUITE_MODE
#if KUI_TOY_FREEZE_ROWS
/* docs/cdda-nine-mb-programs-study.md: where the game's main program was when
 * the report was asked for, for a game that stands still. A completion that
 * ran with interrupts masked came from the controller DMA's interrupt. The
 * SDK's interrupt entry stores SSR, SPC, PR, GBR and VBR, in that order, on
 * the interrupted stack, so the first word above this worker's frame that
 * holds VBR, with an address in RAM (8C or AC: a disc call's way back is the
 * reader's own code) three words above it and an SR with IMASK 0 four words
 * above it, is the main program's. The stack ends at VBR's own address in
 * these four programs. Any other completion ran from the main program
 * itself, and this worker's own frame gives PC, SR and SP. */
struct toy_freeze_at { uint32_t pc,pr,sr,sp,reads,lba; };
static struct toy_freeze_at toy_freeze_first;
static const uint32_t *toy_freeze_word(uint32_t address) {
    return (const uint32_t *)(uintptr_t)((address&UINT32_C(0x1ffffffc))|UINT32_C(0x80000000));
}
static uint32_t toy_freeze_vbr(void) {
    uint32_t vbr;
    __asm__ volatile("stc vbr,%0":"=r"(vbr));
    return vbr;
}
static void __attribute__((noinline)) toy_freeze_take(struct toy_freeze_at *f) {
    const uint32_t vbr=toy_freeze_vbr();
    f->pc=state.frame_pr;f->pr=0u;f->sr=state.frame_sr;f->sp=state.frame_address+80u;
    const uint32_t *p=toy_freeze_word(f->sp),*const end=toy_freeze_word(vbr);
    if(f->sr&0xf0u) for(unsigned i=0u;i<8192u && p<end;i++,p++)
        if(p[0]==vbr && !((p[3]^UINT32_C(0x8c000000))&UINT32_C(0xdf000001)) &&
           (p[4]&UINT32_C(0xffff7cfc))==UINT32_C(0x40000000)) {
            f->pc=p[3];f->pr=p[2];f->sr=p[4];f->sp=(uint32_t)(uintptr_t)(p+5);
            break;
        }
    const kui_retail_async_region_type *r=reader_capture_region();
    if(r) { f->reads=r->shared.service.diag.requests;f->lba=r->shared.service.diag.last_lba; }
}
#endif
static void toy_suite_finish_gesture(bool held) {
#if KUI_TOY_FREEZE_ROWS
    if(held && !held_report) toy_freeze_take(&toy_freeze_first);
#endif
    if(held_report<HELD_REPORT_FRAMES) {
        held_report=held?held_report+1u:0u;
        if(held_report<HELD_REPORT_FRAMES)return;
    }
    /* Give the foreground game a bounded opportunity to finish its active
     * command before entering the terminal SD loan. Keep the screen report
     * reachable even if the command never retires. */
    const kui_retail_async_region_type *r=reader_capture_region();
#if defined(KUI_TOY_WIRE_TITLES) && KUI_TOY_WIRE_TITLES
    /* Test 79: a launch that brought no report file waits the same way.
     * Its report asks for the same loan, which is what ends a card stream
     * still running (toy_suite_save_report). */
    if(!r ||
#else
    if(!config.toy_report.test || !r ||
#endif
       (!r->shared.service.pending && !r->shared.service.executing && !r->engine.active) ||
       ++held_report>=HELD_REPORT_FRAMES+60u)fail(0x4fu);
}
#endif
#if KUI_SMASH_NATIVE_CHILD
#include "smash_native_vmu_probe.inc"
#endif
#if KUI_NATIVE_SESSION_CONTROLS
#include "native_session_worker.inc"
#endif
#if KUI_NATIVE_TOY_PLAYBACK_CAPTURE && (!defined(KUI_VMU_NATIVE_PASSIVE_HOST_TEST) || defined(KUI_VMU_NATIVE_REPORT_HOST_RENDER))
#if KUI_TOY_SUITE_MODE
#define KUI_TOY_TEST_LABEL_(n) #n
#define KUI_TOY_TEST_LABEL(n) KUI_TOY_TEST_LABEL_(n)
#if KUI_TOY_FMV_COMPARE
#define KUI_TOY_TEST_TITLE "TOY TEST 29"
#elif defined(KUI_TOY_WIRE_STREAM) && KUI_TOY_WIRE_STREAM
/* Card Tools starts this reader from its Test 66 entry. */
#if defined(KUI_TOY_WIRE_TICK) && KUI_TOY_WIRE_TICK
#define KUI_TOY_TEST_TITLE "TOY TEST 69"
#elif defined(KUI_TOY_WIRE_TIMER) && KUI_TOY_WIRE_TIMER
#define KUI_TOY_TEST_TITLE "TOY TEST 81"
#elif defined(KUI_TOY_WIRE_QUERY) && KUI_TOY_WIRE_QUERY
#define KUI_TOY_TEST_TITLE "TOY TEST 80"
#elif defined(KUI_TOY_WIRE_TITLES) && KUI_TOY_WIRE_TITLES
#define KUI_TOY_TEST_TITLE "TOY TEST 79"
#elif defined(KUI_TOY_WIRE_ANY) && KUI_TOY_WIRE_ANY
#define KUI_TOY_TEST_TITLE "TOY TEST 78"
#elif defined(KUI_TOY_WIRE_SEQ) && KUI_TOY_WIRE_SEQ
/* (Tests 75 and 76 share the title below: Test 76's worker was delivered
 * so, and is left as delivered.) */
#define KUI_TOY_TEST_TITLE "TOY TEST 77"
#elif defined(KUI_TOY_WIRE_STEADY) && KUI_TOY_WIRE_STEADY
#define KUI_TOY_TEST_TITLE "TOY TEST 75"
#elif defined(KUI_TOY_WIRE_LEAN) && KUI_TOY_WIRE_LEAN
#define KUI_TOY_TEST_TITLE "TOY TEST 74"
#elif defined(KUI_TOY_WIRE_IDLE) && KUI_TOY_WIRE_IDLE
#define KUI_TOY_TEST_TITLE "TOY TEST 73"
#elif defined(KUI_TOY_WIRE_PACE) && KUI_TOY_WIRE_PACE
#define KUI_TOY_TEST_TITLE "TOY TEST 72"
#elif defined(KUI_TOY_WIRE_WORDS) && KUI_TOY_WIRE_WORDS
#define KUI_TOY_TEST_TITLE "TOY TEST 71"
#elif defined(KUI_TOY_WIRE_CACHED) && KUI_TOY_WIRE_CACHED
#define KUI_TOY_TEST_TITLE "TOY TEST 70"
#else
#define KUI_TOY_TEST_TITLE "TOY TEST 68"
#endif
#else
#define KUI_TOY_TEST_TITLE "TOY TEST " KUI_TOY_TEST_LABEL(KUI_TOY_SUITE_MODE)
#endif
#endif
static void toy_playback_page(const struct kui_native_ra_public *ra) {
#if KUI_TOY_SUITE_MODE
#if KUI_TOY_SUITE_MODE == 1
    if(ra->suite_source==2u)retail_display_line("TOY TEST 5 1/2 PLAYBACK / 781250 HZ");
    else
#endif
    retail_display_line(KUI_TOY_TEST_TITLE " 1/2 PLAYBACK / 781250 HZ");
#elif KUI_NATIVE_TOY_HEADER_REPLAY
    retail_display_line("TOY 1/2 PLAYBACK / HEX / 781250 HZ");
#else
    retail_display_line("TOY PLAYBACK / HEX");
#endif
#if KUI_TOY_SUITE_FRAME_TIMING
    for(unsigned i=0;i<2u;i++) {
        const struct kui_toy_movie_present_trace *present=&ra->present[i];
        const struct kui_toy_movie_exit_witness *w=&ra->movie_exit[i];
        retail_display_values(i?"I SUBMIT CADENCE MAX AT TAIL":"B SUBMIT CADENCE MAX AT TAIL",
            (uint32_t[]){present->submitted,present->on_time,present->max_gap,
                present->max_gap_frame,present->tail_gap},5u);
#if KUI_TOY_SUITE_MODE >= 61
        retail_display_values(i?"I FIRST LAST CLK OUT SKIP":"B FIRST LAST CLK OUT SKIP",
            (uint32_t[]){present->first_gap,present->last_frame,present->clock_lost,
                w->output_frames,w->skipped_frames},5u);
        retail_display_values(i?"I ENTER SCENE EXIT FRAME":"B ENTER SCENE EXIT FRAME",
            (uint32_t[]){present->render_entries,present->scene_hits,w->status,w->frame},4u);
#else
        retail_display_values(i?"I FIRST LAST CLOCK LOST":"B FIRST LAST CLOCK LOST",
            (uint32_t[]){present->first_gap,present->last_frame,present->clock_lost},3u);
        retail_display_values(i?"I EXIT FRAME LAG LIMIT":"B EXIT FRAME LAG LIMIT",
            (uint32_t[]){w->status,w->frame,w->lag,w->limit},4u);
#endif
    }
#else
    retail_display_hex("MAPPED / SEEN",ra->movie_mask);
    for(unsigned i=0;i<2u;i++) {
        const struct kui_toy_playback_stats *p=&ra->playback[i];
        retail_display_values(i?"INTRO SECT SPAN END FAIL CLK":"BUMPER SECT SPAN END FAIL CLK",
            p->progress,5u);
#if KUI_TOY_SUITE_ASYNC_DEMAND
        retail_display_values("GD WAIT ARG SCI WAKE MAX GD MAX BG",p->costs,5u);
        retail_display_values("GAP LBA GD BLKS BG BLKS MAX REQ",p->reads,5u);
#else
        retail_display_values("GD WAIT SCI MAX-GD MAX-SCI",p->costs,5u);
#if KUI_NATIVE_TOY_HEADER_REPLAY
        retail_display_values("GAP LBA GD SCI REPLAY",p->reads,5u);
#else
        retail_display_values("GAP LBA GD BLKS SCI BLKS MAX REQ",p->reads,5u);
#endif
#endif
    }
#endif
}
#if KUI_TOY_SUITE_MODE
#if KUI_TOY_SUITE_MODE == 65
static uint32_t toy_ahead_stage_errors(const struct kui_native_ra_public *ra,unsigned stage) {
    uint32_t errors=0u;
    for(unsigned i=0;i<KUI_NATIVE_RA_RESULT_COUNT;++i)
        errors+=ra->diagnostics.stage_result[stage][i];
    return errors;
}

static void toy_ahead_recovery_report(const struct kui_native_ra_public *ra,
    uint32_t recovery[4],uint32_t first[4]) {
    const uint32_t *ahead=ra->diagnostics.stage_result[KUI_NATIVE_RA_STAGE_NONE];
    const struct kui_native_ra_failure_snapshot *fault=&ra->diagnostics.first;
    recovery[0]=ahead[3];
    recovery[1]=toy_ahead_stage_errors(ra,KUI_NATIVE_RA_STAGE_POLL);
    recovery[2]=toy_ahead_stage_errors(ra,KUI_NATIVE_RA_STAGE_TAKE);
    recovery[3]=toy_ahead_stage_errors(ra,KUI_NATIVE_RA_STAGE_FETCH);
    first[0]=fault->operation_lba;
    first[1]=(fault->stage<<8)|fault->result;
    first[2]=toy_ahead_stage_errors(ra,KUI_NATIVE_RA_STAGE_APPEND);
    first[3]=ahead[4];
}
#endif
static void toy_storage_page(const struct kui_native_ra_public *ra,
    const kui_retail_async_region_type *region) {
#if KUI_TOY_SUITE_MOVIE_POLL
    (void)region;
#else
    const struct kui_sci_stream_stats *sd=&region->shared.stream.stats;
#endif
#if KUI_TOY_SUITE_MODE == 1
    if(ra->suite_source==2u)retail_display_line("TOY TEST 5 2/2 EVIDENCE / HEX");
    else
#endif
#if KUI_TOY_SUITE_MOVIE_POLL
    retail_display_line(ra->demand.owner_verified?KUI_TOY_TEST_TITLE " 2/2 / ID1 HEX":
        KUI_TOY_TEST_TITLE " 2/2 / ID0 HEX");
#else
    retail_display_line(KUI_TOY_TEST_TITLE " 2/2 EVIDENCE / HEX");
#endif
#if KUI_TOY_SUITE_MODE == 1
    retail_display_values("LOADED CHECKED BAD LBA BYTE DATA",ra->suite,5u);
#elif KUI_TOY_SUITE_MODE == 2 || KUI_TOY_SUITE_MODE == 6
    retail_display_values("RAM BLOCKS HITS FIRST LAST MISS",ra->suite,5u);
#elif KUI_TOY_SUITE_MODE == 3
    retail_display_values("GUARDED PIO BUMPER INTRO",ra->suite,2u);
#elif KUI_TOY_SUITE_MODE == 4
    retail_display_values("BUDGET YIELDS BUMPER INTRO",ra->suite,2u);
#elif KUI_TOY_SUITE_MODE == 7
    retail_display_values("SERIAL BLOCKS BUMPER INTRO",ra->suite,2u);
#elif KUI_TOY_SUITE_MODE == 31
    retail_display_values("SLOW BLOCK RETRIES BUMPER INTRO",ra->suite,2u);
#elif KUI_TOY_SUITE_FRAME_TIMING
#if KUI_TOY_SUITE_MODE == 65
    uint32_t recovery[4],first[4];
    toy_ahead_recovery_report(ra,recovery,first);
    retail_display_values("FIX POLL TAKE FETCH",recovery,4u);
    retail_display_values("FIRST CARD WHY RAW SERVED",first,4u);
#elif KUI_TOY_SUITE_MODE == 66
    const struct kui_sci_stream_stats *sd=&region->shared.stream.stats;
    retail_display_values("SD BLOCKS PIO OVR CRC",
        (uint32_t[]){sd->blocks,sd->polled,sd->overruns,sd->crc_errors},4u);
#else
    retail_display_values("INTRO DEFER WHY FIRST END",
        (uint32_t[]){ra->onset[1].quiet_defers,ra->onset[1].quiet_reason,
            ra->suite[4],ra->onset[1].quiet_end_frame},4u);
#endif
#if KUI_TOY_SUITE_MODE >= 62
    const uint32_t *ahead=ra->diagnostics.stage_result[KUI_NATIVE_RA_STAGE_NONE];
    retail_display_values("AHEAD B I REQS VERIFIED FALLBACK",
        (uint32_t[]){ahead[0],ahead[1],ra->stats.hit_requests,
            ra->stats.producer_blocks,ra->stats.abandoned},5u);
#if KUI_TOY_SUITE_MODE == 64 || KUI_TOY_SUITE_MODE == 66
#if KUI_TOY_SUITE_MODE == 66
    retail_display_values("PIPE B I CALLS IRQ FAIL",
#else
    retail_display_values("OPEN B I KICK WAIT FAIL",
#endif
        (uint32_t[]){ahead[2],ahead[3],ahead[4],ahead[5],
            ra->playback[0].failed+ra->playback[1].failed},5u);
#endif
#elif KUI_TOY_SUITE_MODE == 61
    retail_display_values("B CAP FIRST LAST SECT",
        (uint32_t[]){ra->onset[0].quiet_defers,ra->onset[0].quiet_tick,
            ra->onset[0].quiet_end_frame,ra->onset[0].quiet_reason},4u);
#endif
    for(unsigned i=0;i<2u;i++) {
        const struct kui_toy_movie_onset_trace *onset=&ra->onset[i];
        const struct kui_toy_movie_wait_trace *wait=&ra->wait[i];
        retail_display_values(i?"I WAIT USED NEED SKIP LBA":"B WAIT USED NEED SKIP LBA",
            (uint32_t[]){onset->wait_frame,onset->wait_used,onset->wait_missing,
                onset->skip_frame,wait->lba},5u);
#if KUI_TOY_SUITE_MODE >= 61
        retail_display_values(i?"I READ N VERIFIED TICK AGE DONE":"B READ N VERIFIED TICK AGE DONE",
            (uint32_t[]){wait->sectors,wait->verified,wait->elapsed,wait->age,wait->to_complete},5u);
#else
        retail_display_values(i?"I READ N VERIFIED TICK":"B READ N VERIFIED TICK",
            (uint32_t[]){wait->sectors,wait->verified,wait->elapsed},3u);
#endif
    }
#elif KUI_TOY_SUITE_MOVIE_POLL
    for(unsigned i=0;i<2u;i++) {
#if !KUI_TOY_SUITE_MOVIE_CHUNK || (KUI_TOY_SUITE_SEQUENTIAL_PIO && !KUI_TOY_SUITE_DMA_ROUND_ROBIN)
        const struct kui_toy_demand_movie_trace *m=&ra->demand.movie[i];
#endif
#if !KUI_TOY_SUITE_MOVIE_EXIT
        retail_display_values(i?"INTRO POLL OTHER 900 MOVIE BLOCK":"BMP POLL OTHER 900 MOVIE BLOCK",
            m->polls,4u);
        retail_display_values(i?"INTRO EXEC SUM MAX CHECK SUM MAX":"BMP EXEC SUM MAX CHECK SUM MAX",
            (uint32_t[4]){m->exec.ticks,m->exec.max,m->check.ticks,m->check.max},4u);
#endif
#if KUI_TOY_SUITE_MODE == 34
        retail_display_values(i?"INTRO OVR START PIO WAKE ARM":"BMP OVR START PIO WAKE ARM",
            (uint32_t[5]){m->overruns,m->starts,m->polled,m->wakes,m->wake_arms},5u);
#elif KUI_TOY_SUITE_MODE == 36
        retail_display_values(i?"INTRO DMA PR0 PR1 PR2 PR3 CUT":"BMP DMA PR0 PR1 PR2 PR3 CUT",
            (uint32_t[5]){m->dma_priority[0],m->dma_priority[1],m->dma_priority[2],
                m->dma_priority[3],m->overruns},5u);
#elif KUI_TOY_SUITE_REFILL_SLICE
#if KUI_TOY_SUITE_MOVIE_CHUNK
#if KUI_TOY_SUITE_MOVIE_TIMING
        const struct kui_toy_movie_onset_trace *onset=&ra->onset[i];
#if KUI_TOY_SUITE_DECODE_WINDOW
        if(!i)retail_display_values("INTRO DEFER WHY FIRST END",
            (uint32_t[4]){ra->onset[1].quiet_defers,ra->onset[1].quiet_reason,
                ra->suite[4],ra->onset[1].quiet_end_frame},4u);
        else
#endif
        retail_display_values(i?"INTRO WAIT USED NEED SKIP LAST":"BMP WAIT USED NEED SKIP LAST",
            (uint32_t[5]){onset->wait_frame,onset->wait_used,onset->wait_missing,
                onset->skip_frame,onset->last_out_frame},5u);
#else
        const struct kui_toy_movie_chunk_trace *chunk=&ra->movie_chunk[i];
#if KUI_TOY_SUITE_RESUME_WAKE
        retail_display_values(i?"INTRO WK WGD RSM RET EXT":"BMP WK WGD RSM RET EXT",
            (uint32_t[5]){ra->demand.movie[i].wake_resumes,chunk->wait_gd,ra->suite[i],
                ra->suite[2u+i],ra->demand.movie[i].slice_blocks},5u);
#elif KUI_TOY_SUITE_RESUME_SLICE
        retail_display_values(i?"INTRO RDY WGD RSM RET EXT":"BMP RDY WGD RSM RET EXT",
            (uint32_t[5]){chunk->ready,chunk->wait_gd,ra->suite[i],ra->suite[2u+i],
                ra->demand.movie[i].slice_blocks},5u);
#elif KUI_TOY_SUITE_VERIFIED_RESUME
        retail_display_values(i?"INTRO RDY WGD NOGD RSM RET":"BMP RDY WGD NOGD RSM RET",
            (uint32_t[5]){chunk->ready,chunk->wait_gd,chunk->wait_no_gd,ra->suite[i],ra->suite[2u+i]},5u);
#elif KUI_TOY_SUITE_DMA_ROUND_ROBIN
        retail_display_values(i?"INTRO RDY WGD NOGD DMA RR":"BMP RDY WGD NOGD DMA RR",
            (uint32_t[5]){chunk->ready,chunk->wait_gd,chunk->wait_no_gd,ra->suite[2u*i],ra->suite[2u*i+1u]},5u);
#elif KUI_TOY_SUITE_FIRST_CUT_PIO
        retail_display_values(i?"INTRO RDY WGD NOGD PIO OK":"BMP RDY WGD NOGD PIO OK",
            (uint32_t[5]){chunk->ready,chunk->wait_gd,chunk->wait_no_gd,m->window_pio,m->window_ok},5u);
#elif KUI_TOY_SUITE_SEQUENTIAL_PIO
        retail_display_values(i?"INTRO RDY WGD NOGD ARM OK":"BMP RDY WGD NOGD ARM OK",
            (uint32_t[5]){chunk->ready,chunk->wait_gd,chunk->wait_no_gd,ra->suite[i],m->window_ok},5u);
#elif KUI_TOY_SUITE_BOUNDED_DMA
        retail_display_values(i?"INTRO RDY WGD NOGD RUN BLK":"BMP RDY WGD NOGD RUN BLK",
            (uint32_t[5]){chunk->ready,chunk->wait_gd,chunk->wait_no_gd,ra->suite[2u*i],ra->suite[2u*i+1u]},5u);
#else
        retail_display_values(i?"INTRO CHUNK READY WAITGD NOGD OTHER":"BMP CHUNK READY WAITGD NOGD OTHER",
            (uint32_t[4]){chunk->ready,chunk->wait_gd,chunk->wait_no_gd,chunk->other},4u);
#endif
#endif
#elif KUI_TOY_SUITE_PIO_WINDOW
        retail_display_values(i?"INTRO CUT PIO OK SLICES BLKS":"BMP CUT PIO OK SLICES BLKS",
            (uint32_t[5]){m->overruns,m->window_pio,m->window_ok,m->slice_visits,m->slice_blocks},5u);
#else
        retail_display_values(i?"INTRO CUT SLOW OK SLICES BLKS":"BMP CUT SLOW OK SLICES BLKS",
            (uint32_t[5]){m->overruns,m->retry_slow,m->retry_ok,m->slice_visits,m->slice_blocks},5u);
#endif
#if KUI_TOY_SUITE_MOVIE_EXIT
        const struct kui_toy_movie_exit_witness *w=&ra->movie_exit[i];
#if KUI_TOY_SUITE_MODE == 49 || KUI_TOY_SUITE_MODE == 50 || KUI_TOY_SUITE_MODE == 51 || KUI_TOY_SUITE_MODE == 52 || KUI_TOY_SUITE_MODE == 53 || KUI_TOY_SUITE_MODE == 54 || KUI_TOY_SUITE_MODE == 55 || KUI_TOY_SUITE_MODE == 56 || KUI_TOY_SUITE_MODE == 57 || KUI_TOY_SUITE_MODE == 58 || KUI_TOY_SUITE_MODE == 59 || KUI_TOY_SUITE_MODE == 60 || KUI_TOY_SUITE_MODE == 61 || KUI_TOY_SUITE_MODE == 62 || KUI_TOY_SUITE_MODE == 64 || KUI_TOY_SUITE_MODE == 65 || KUI_TOY_SUITE_MODE == 66
        retail_display_values(i?"INTRO FLG START OUT SKIP":"BMP FLG START OUT SKIP",
            (uint32_t[4]){w->flags,w->start_status,w->output_frames,w->skipped_frames},4u);
#else
        retail_display_values(i?"INTRO START FLG CODE FRAME SAMP":"BMP START FLG CODE FRAME SAMP",
            (uint32_t[4]){w->flags,w->start_status,w->start_frame,w->start_samples},4u);
#endif
        retail_display_values(i?"INTRO EXIT CODE FRAME SAMP LAG LIM":"BMP EXIT CODE FRAME SAMP LAG LIM",
            (uint32_t[5]){w->status,w->frame,w->samples,w->lag,w->limit},5u);
#endif
#elif KUI_TOY_SUITE_MODE == 37
        retail_display_values(i?"INTRO CUT ORER SLOW OK IDLEMAX":"BMP CUT ORER SLOW OK IDLEMAX",
            (uint32_t[5]){m->overruns,m->retry_orer,m->retry_slow,m->retry_ok,m->no_arm.max},5u);
#elif KUI_TOY_SUITE_MODE != 35
        retail_display_values(i?"INTRO NOARM N SUM MAX WAKE N ARM":"BMP NOARM N SUM MAX WAKE N ARM",
            (uint32_t[5]){m->no_arm.count,m->no_arm.ticks,m->no_arm.max,m->wakes,m->wake_arms},5u);
#endif
    }
#if KUI_TOY_SUITE_MOVIE_TIMING
    retail_display_values("INTRO SKIP USED NEED",
        (uint32_t[2]){ra->onset[1].skip_used,ra->onset[1].skip_missing},2u);
#endif
#if KUI_TOY_SUITE_MODE == 35
    const struct kui_toy_window_trace *window=&ra->demand.window;
    retail_display_values("RAM REQ SECT FIRST END MAXREQ",(uint32_t[5]){
        window->requests,window->sectors,window->first_lba,window->end_lba,window->max_request_ticks},5u);
    retail_display_values("TARGET 69263 SEED RAM REQ GAP",(uint32_t[4]){
        window->seeded_blocks,window->target_ram,window->target_request_ticks,window->target_gap_ticks},4u);
#endif
#elif KUI_TOY_SUITE_ASYNC_DEMAND
    const struct kui_toy_demand_movie_trace *bumper=&ra->demand.movie[0],*intro=&ra->demand.movie[1];
    retail_display_values("BMP EXEC SUM MAX CHECK SUM MAX",(uint32_t[4]){
        bumper->exec.ticks,bumper->exec.max,bumper->check.ticks,bumper->check.max},4u);
    retail_display_values("BMP NOARM N SUM MAX WAKE N ARM",(uint32_t[5]){
        bumper->no_arm.count,bumper->no_arm.ticks,bumper->no_arm.max,bumper->wakes,bumper->wake_arms},5u);
    retail_display_values("INTRO EXEC N SUM MAX",(uint32_t[3]){
        intro->exec.count,intro->exec.ticks,intro->exec.max},3u);
    retail_display_values("INTRO CHECK N SUM MAX",(uint32_t[3]){
        intro->check.count,intro->check.ticks,intro->check.max},3u);
    retail_display_values("INTRO NOARM N SUM MAX WAKE N ARM",(uint32_t[5]){
        intro->no_arm.count,intro->no_arm.ticks,intro->no_arm.max,intro->wakes,intro->wake_arms},5u);
#elif KUI_TOY_SUITE_MODE == 26
    retail_display_values("BURST ARM CHECKED CUT FALLBACK READY",ra->suite,5u);
    const uint32_t *burst=ra->diagnostics.stage_result[KUI_NATIVE_RA_STAGE_NONE];
    retail_display_values("BURST REQUEST FIRST LEAD WIRE",burst,4u);
    retail_display_values("BURST TICK SUM MAX",burst+4u,2u);
#elif KUI_TOY_SUITE_MODE == 27 || KUI_TOY_SUITE_MODE == 28
    const struct kui_toy_burst_metrics *q=&ra->burst_quiet;
#if KUI_TOY_SUITE_MODE == 27
    const struct kui_toy_burst_metrics *m=&ra->burst_match;
#endif
    const struct kui_toy_burst_metrics *l=&ra->burst_live;
    retail_display_values("QUIET STATUS START END",(uint32_t[]){ra->burst_quiet_status,
        ra->burst_quiet_lba,ra->burst_quiet_end},3u);
    retail_display_values("LATE START END",(uint32_t[]){ra->burst_quiet_late_lba,
        ra->burst_quiet_late_end},2u);
    retail_display_values("QUIET ARM SHORT FULL OK PCUT",(uint32_t[]){q->arms,
        q->dma_short,q->dma_full,q->checked,q->parse_full_cut},5u);
#if KUI_TOY_SUITE_MODE == 27
    retail_display_values("MATCH ARM SHORT FULL OK PCUT",(uint32_t[]){m->arms,
        m->dma_short,m->dma_full,m->checked,m->parse_full_cut},5u);
#else
    retail_display_values("FAST ARM FULL CHECKED",(uint32_t[]){ra->burst_fast.arms,
        ra->burst_fast.dma_full,ra->burst_fast.checked},3u);
    retail_display_values("SLOW ARM FULL CHECKED",(uint32_t[]){ra->burst_slow.arms,
        ra->burst_slow.dma_full,ra->burst_slow.checked},3u);
#endif
    retail_display_values("LIVE ARM SHORT FULL OK PCUT",(uint32_t[]){l->arms,
        l->dma_short,l->dma_full,l->checked,l->parse_full_cut},5u);
#endif
#if !KUI_TOY_SUITE_MOVIE_POLL
    retail_display_values("SD BLOCKS PIO START OVR CRC",(uint32_t[5]){
        sd->blocks,sd->polled,sd->starts,sd->overruns,sd->crc_errors},5u);
#endif
#if !KUI_TOY_SUITE_ASYNC_DEMAND
    retail_display_values("SOURCE TOKEN REPAIR AHEAD DEFER",(uint32_t[5]){
        ra->suite_source,sd->token_errors,sd->repaired,sd->ahead,sd->deferred},5u);
#endif
}
#if !defined(KUI_VMU_NATIVE_PASSIVE_HOST_TEST)
static void toy_report_pause(unsigned frames,bool *start_released,bool *reboot_refused) {
    while(frames--) {
        retail_display_pause(1u);
        uint32_t buttons;
        if(kui_native_return_controller_in(&issued_chain_storage.terminal.controller,&buttons)!=1)continue;
        if(!(buttons&8u)) {*start_released=true;continue;}
        if(!*start_released)continue;
        *start_released=false;
        if(kui_native_return_quiesce()) {
            /* The ordinary retail return and KOS arch_reboot use this same
             * boot-ROM entry with interrupts masked. The CD boots K-UI. */
            ((void (*)(void))(uintptr_t)UINT32_C(0xa0000000))();
            for(;;) __asm__ volatile("nop");
        }
        *reboot_refused=true;
    }
}
#include "toy_suite_report_save.inc"
#endif
#elif KUI_NATIVE_TOY_HEADER_REPLAY
static void toy_storage_page(const struct kui_native_ra_public *ra,
    const kui_retail_async_region_type *region) {
    const struct kui_native_ra_stats *cache=&ra->stats;
    const struct kui_sci_stream_stats *sd=&region->shared.stream.stats;
    const struct kui_native_ra_failure_snapshot *first=&ra->diagnostics.first;
    uint32_t row[5];
    retail_display_line("TOY 2/2 STORAGE / HEX / RUN TOTALS");
    memcpy(row,cache,sizeof(row));
    retail_display_values("CACHE HIT MISS REQ FILL VISITS",row,5u);
    memcpy(row,sd,sizeof(row));
    retail_display_values("SD BLOCKS POLLED START KEEP OVERRUN",row,5u);
    retail_display_values("CRC TOKEN FAIL STAGE RESULT",(uint32_t[5]){
        sd->crc_errors,sd->token_errors,ra->diagnostics.failures,first->stage,first->result},5u);
}
#endif
#endif
#if KUI_TOY_EXIT_STACK
/* Diagnostic: the terminal hook writes the exit's PR and the game's SP here
 * (vmu_native_passive_hooks.S). For a caught exit (0x100) the page shows
 * them and 256 bytes of the game's memory, 128 on each of two pages. The
 * bytes are read through the address the game used: its newest stack words
 * may still be in the write-back data cache. */
uint32_t kui_toy_exit_witness[2];
/* A hooked game exit reaches the low resident's failure routine on the
 * resident's own uncached hook stack. Its prologue (r8 to r14, PR, then 8
 * bytes) keeps the game's PR and r14 down to r8 at SP+8 to SP+36. */
static const uint32_t *toy_exit_saved(void) {
    uint32_t sp=kui_toy_exit_witness[1],physical=sp&UINT32_C(0x1fffffff);
    if(state.error!=UINT32_C(0x100) || (sp&3u) || physical<UINT32_C(0x0c007f00) ||
       physical>UINT32_C(0x0c007fe0)-40u) return NULL;
    return (const uint32_t *)(uintptr_t)(physical|UINT32_C(0xa0000000));
}
/* 128 bytes in memory order, 20 to a row. */
static void toy_exit_byte_rows(const uint8_t *bytes) {
    for(unsigned i=0u;i<128u;i+=20u) {
        char line[48],*out=line;
        for(unsigned k=i;k<i+20u && k<128u;k++) {
            *out++="0123456789ABCDEF"[bytes[k]>>4];
            *out++="0123456789ABCDEF"[bytes[k]&15u];
            if((k&3u)==3u) *out++=' ';
        }
        out[-1]=0;
        retail_display_line(line);
    }
}
#if KUI_TOY_GD_STOP_PAGE
#if !KUI_TOY_EXIT_STACK || !KUI_NATIVE_READER_DIAGNOSTIC || \
    !KUI_VMU_NATIVE_PERSISTENT_PROBE || !KUI_TOY_SUITE_MODE
#error "KUI_TOY_GD_STOP_PAGE needs the exit stack page, the reader diagnostic and the toy suite"
#endif
#include "toy_gd_stop_which.h"
/* Diagnostic of 13 December (docs/cdda-early-sdk-cart-stop-page-spec.md):
 * when the low resident's GD dispatch stops the game, the page prints the
 * GD service's words in place of the stale register rows. The worker sees
 * the region through its own flags: every offset read here must equal the
 * resident's linked layout
 * (docs/evidence/cdda-early-sdk-cart-disc-stop-2026-12-13/region_offsets.txt). */
_Static_assert(__builtin_offsetof(kui_retail_async_region_type, engine.cursor.lba) == 0x28C, "engine.cursor.lba");
_Static_assert(__builtin_offsetof(kui_retail_async_region_type, engine.cursor.done) == 0x298, "engine.cursor.done");
_Static_assert(__builtin_offsetof(kui_retail_async_region_type, engine.cursor.offset) == 0x29C, "engine.cursor.offset");
_Static_assert(__builtin_offsetof(kui_retail_async_region_type, engine.cursor.track) == 0x2A0, "engine.cursor.track");
_Static_assert(__builtin_offsetof(kui_retail_async_region_type, engine.cursor.block) == 0x2A4, "engine.cursor.block");
_Static_assert(__builtin_offsetof(kui_retail_async_region_type, engine.active) == 0x2BC, "engine.active");
_Static_assert(__builtin_offsetof(kui_retail_async_region_type, engine.failed) == 0x2C0, "engine.failed");
_Static_assert(__builtin_offsetof(kui_retail_async_region_type, engine.opened) == 0x2C4, "engine.opened");
_Static_assert(__builtin_offsetof(kui_retail_async_region_type, engine.retries) == 0x2C8, "engine.retries");
_Static_assert(__builtin_offsetof(kui_retail_async_region_type, engine.native_loan_state) == 0x2F4, "engine.native_loan_state");
_Static_assert(__builtin_offsetof(kui_retail_async_region_type, shared.service.command) == 0x350, "shared.service.command");
_Static_assert(__builtin_offsetof(kui_retail_async_region_type, shared.service.error) == 0x36C, "shared.service.error");
_Static_assert(__builtin_offsetof(kui_retail_async_region_type, shared.service.pending) == 0x370, "shared.service.pending");
_Static_assert(__builtin_offsetof(kui_retail_async_region_type, shared.service.executing) == 0x374, "shared.service.executing");
_Static_assert(__builtin_offsetof(kui_retail_async_region_type, shared.service.outputs) == 0x394, "shared.service.outputs");
_Static_assert(__builtin_offsetof(kui_retail_async_region_type, shared.service.status) == 0x3A8, "shared.service.status");
_Static_assert(__builtin_offsetof(kui_retail_async_region_type, shared.service.diag.calls) == 0x3B0, "shared.service.diag.calls");
_Static_assert(__builtin_offsetof(kui_retail_async_region_type, shared.service.diag.requests) == 0x3B4, "shared.service.diag.requests");
_Static_assert(__builtin_offsetof(kui_retail_async_region_type, shared.service.diag.rejected) == 0x3C4, "shared.service.diag.rejected");
_Static_assert(__builtin_offsetof(kui_retail_async_region_type, shared.service.diag.last_function) == 0x3C8, "shared.service.diag.last_function");
_Static_assert(__builtin_offsetof(kui_retail_async_region_type, shared.service.diag.last_command) == 0x3CC, "shared.service.diag.last_command");
_Static_assert(__builtin_offsetof(kui_retail_async_region_type, shared.service.diag.last_lba) == 0x3D0, "shared.service.diag.last_lba");
_Static_assert(__builtin_offsetof(kui_retail_async_region_type, shared.service.diag.last_count) == 0x3D4, "shared.service.diag.last_count");
_Static_assert(__builtin_offsetof(kui_retail_async_region_type, shared.service.diag.last_destination) == 0x3D8, "shared.service.diag.last_destination");
_Static_assert(__builtin_offsetof(kui_retail_async_region_type, shared.service.diag.last_result) == 0x3E0, "shared.service.diag.last_result");
_Static_assert(__builtin_offsetof(kui_retail_async_region_type, shared.stream.state) == 0x470, "shared.stream.state");
_Static_assert(__builtin_offsetof(kui_retail_async_region_type, shared.stream.toy_suite_active) == 0x4AD, "shared.stream.toy_suite_active");
_Static_assert(__builtin_offsetof(kui_retail_async_region_type, shared.stream.stats.blocks) == 0x4B0, "shared.stream.stats.blocks");
_Static_assert(__builtin_offsetof(kui_retail_async_region_type, shared.stream.stats.overruns) == 0x4C0, "shared.stream.stats.overruns");
_Static_assert(__builtin_offsetof(kui_retail_async_region_type, shared.stream.stats.crc_errors) == 0x4C4, "shared.stream.stats.crc_errors");
_Static_assert(__builtin_offsetof(kui_retail_async_region_type, shared.stream.stats.token_errors) == 0x4C8, "shared.stream.stats.token_errors");
_Static_assert(__builtin_offsetof(kui_retail_async_region_type, shared.port.acquired) == 0x4EB, "shared.port.acquired");
_Static_assert(__builtin_offsetof(kui_retail_async_region_type, shared.port.fault) == 0x4EC, "shared.port.fault");
/* Words in memory order, five to a line, through the cached alias. */
static void toy_gd_word_rows(uint32_t address,unsigned count) {
    const uint32_t *words=(const uint32_t *)(uintptr_t)
        ((address&UINT32_C(0x1fffffff))|UINT32_C(0x80000000));
    for(unsigned i=0u;i<count;i+=5u) {
        char line[48],*out=line;
        for(unsigned k=i;k<i+5u && k<count;k++) {
            uint32_t value=words[k];
            for(unsigned d=0u;d<8u;d++) *out++="0123456789ABCDEF"[(value>>(28u-4u*d))&15u];
            *out++=' ';
        }
        out[-1]=0;
        retail_display_line(line);
    }
}
/* Only the dispatch's stop: a caught 0x100 on the low hook stack (saved)
 * with SP in the cached alias (8C007F7C), not a hooked game exit on the
 * return hook's uncached stack (AC007FB8). 12 lines on each page. */
static bool toy_gd_stop_rows(unsigned page,uint32_t sp) {
    const kui_retail_async_region_type *r=reader_capture_region();
    if(!r || (sp&UINT32_C(0xe0000000))!=UINT32_C(0x80000000) || !toy_exit_saved())
        return false;
    const struct kui_retail_gd *s=&r->shared.service;
    const struct kui_retail_async *e=&r->engine;
    const struct kui_sci_stream_state *st=&r->shared.stream;
    if(!page) {
        retail_display_values("WHICH FN CMD RESULT ERROR",(uint32_t[5]){
            kui_toy_gd_stop_which(s->error,r->shared.stream.toy_suite_active,s->diag.last_function,
                s->command,(int32_t)s->diag.last_result),
            s->diag.last_function,s->diag.last_command,(uint32_t)s->diag.last_result,s->error},5u);
        retail_display_values("LBA COUNT DEST OWNED BUSY",(uint32_t[5]){
            s->diag.last_lba,s->diag.last_count,s->diag.last_destination,s->command,
            s->pending|s->executing<<8},5u);
        retail_display_values("OUT0 OUT1 OUT2 OUT3 STATUS",(uint32_t[5]){
            s->outputs[0],s->outputs[1],s->outputs[2],s->outputs[3],(uint32_t)s->status},5u);
        retail_display_values("FAILED TRIES OPEN ACTIVE LOAN",(uint32_t[5]){
            e->failed,e->retries,e->opened,e->active,e->native_loan_state},5u);
        retail_display_values("CURSOR DONE OFFSET TRACK BLOCK",(uint32_t[5]){
            e->cursor.lba,e->cursor.done,e->cursor.offset,e->cursor.track,e->cursor.block},5u);
        retail_display_values("STATE PORT CRC TOKEN OVERRUN",(uint32_t[5]){
            st->state,(uint32_t)r->shared.port.acquired|(uint32_t)r->shared.port.fault<<8|
            (uint32_t)st->toy_suite_active<<16,
            st->stats.crc_errors,st->stats.token_errors,st->stats.overruns},5u);
        return true;
    }
    retail_display_values("CALLS REQS REJECTED BLOCKS SP",(uint32_t[5]){
        s->diag.calls,s->diag.requests,s->diag.rejected,st->stats.blocks,kui_toy_exit_witness[1]},5u);
    retail_display_line("HOOK STACK FROM SP");
    toy_gd_word_rows(sp,25u);
    /* The hook's pushes: SP+80 holds the game frame F. */
    uint32_t frame=*(const uint32_t *)(uintptr_t)(((sp&UINT32_C(0x1fffffff))|UINT32_C(0x80000000))+80u);
    uint32_t physical=frame&UINT32_C(0x1fffffff);
    if(!(frame&3u) && physical>=UINT32_C(0x0c008000) && physical<=UINT32_C(0x0cffffc4)) {
        retail_display_line("GAME FRAME THEN GAME STACK");
        toy_gd_word_rows(frame,15u);
    } else retail_display_values("FRAME NOT IN RAM",(uint32_t[1]){frame},1u);
    return true;
}
#endif
static bool toy_exit_stack_rows(unsigned page) {
    uint32_t sp=kui_toy_exit_witness[1];
    if(state.error!=UINT32_C(0x100) || !sp) return false;
#if KUI_TOY_GD_STOP_PAGE
    if(toy_gd_stop_rows(page,sp)) return true;
#endif
    const uint32_t *saved=toy_exit_saved();
    if(saved) {
        /* Kanon only (docs/cdda-kanon-monaco-diagnosis.md, the third page).
         * Page 1: its error and layout frames, 128 bytes from r12+0x410.
         * Page 2: the text line it names at r12+0x42C, 128 bytes from its
         * heap block header (line-32). Both are read through the cached
         * alias: the stack may still be in the data cache. FROM is the
         * address of the bytes shown. */
        uint32_t from=saved[5]+UINT32_C(0x410),physical=from&UINT32_C(0x1fffffff);
        bool frame=!(from&3u) && physical>=UINT32_C(0x0c000000) &&
            physical<=UINT32_C(0x0d000000)-128u;
        if(page && frame) {
            from=*(const uint32_t *)(uintptr_t)((physical|UINT32_C(0x80000000))+0x1cu)-32u;
            physical=from&UINT32_C(0x1fffffff);
        }
        retail_display_values("GAME PR R14 R13 R12 R11",saved+2,5u);
        retail_display_values("R10 R9 R8 SP FROM",(uint32_t[5]){
            saved[7],saved[8],saved[9],sp,from},5u);
        if(!frame) retail_display_line("R12 NOT IN RAM");
        else if((from&3u) || physical<UINT32_C(0x0c000000) || physical>UINT32_C(0x0d000000)-128u)
            retail_display_values("LINE NOT IN RAM",(uint32_t[1]){from+32u},1u);
        else toy_exit_byte_rows((const uint8_t *)(uintptr_t)(physical|UINT32_C(0x80000000)));
        return true;
    }
    retail_display_values("EXIT PR SP BYTES FROM",(uint32_t[3]){
        kui_toy_exit_witness[0],sp,page*128u},3u);
    if((sp&3u) || sp<UINT32_C(0x8c000000) || sp>UINT32_C(0x8d000000)-256u) {
        retail_display_line("EXIT SP OUT OF RAM");
        return true;
    }
    const uint32_t *words=(const uint32_t *)(uintptr_t)(sp+page*128u);
    for(unsigned i=0u;i<32u;i+=5u) {
        char line[48],*out=line;
        for(unsigned k=i;k<i+5u && k<32u;k++) {
            uint32_t value=words[k];
            for(unsigned d=0u;d<8u;d++) *out++="0123456789ABCDEF"[(value>>(28u-4u*d))&15u];
            *out++=' ';
        }
        out[-1]=0;
        retail_display_line(line);
    }
    return true;
}
#endif
static void report(void) {
#if KUI_TOY_CDDA_OUTPUT
    /* Test 85 (OUTPUT): nothing of the CD music sounds on behind the
     * report, its pages or its loan of the card. */
    kui_toy_cdda_output_terminal();
#endif
#if KUI_SMASH_NATIVE_CHILD
    smash_vmu_probe_report();
#else
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
    if(kui_vmu_native_trace_enabled()) {
        const struct kui_vmu_native_trace_failure failure={
            state.runtime_result,state.fault_at,state.fault_value,state.fault_expect,
            state.source,state.bytes,issued_physical(),sizeof(issued_chain),
            state.descriptors,state.nops,chain_frames};
        kui_vmu_native_trace_failure(&failure);
        kui_vmu_native_trace_report(state.error,state.runtime_result,state.fault_at,state.fault_value);
    }
#endif
#if defined(KUI_VMU_NATIVE_PASSIVE_HOST_TEST) && !defined(KUI_VMU_NATIVE_REPORT_HOST_RENDER)
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
    kui_vmu_native_passive_test_terminal(state.proof?15u:16u,state.error);
#elif KUI_VMU_NATIVE_READONLY_PROBE
    kui_vmu_native_passive_test_terminal(state.proof?13u:14u,state.error);
#else
    kui_vmu_native_passive_test_terminal(state.completed?11u:12u,state.error);
#endif
#else
    struct retail_display_state display;memcpy(display.regs,config.display,sizeof(display.regs));
    retail_display_restore(&display);
#if KUI_NATIVE_TOY_MOVIE_CAPTURE
    const kui_retail_async_region_type *movie_region=state.error==0x4fu?reader_capture_region():NULL;
    const struct kui_native_ra_exports *movie_aux=movie_region?reader_readahead_exports(movie_region):NULL;
    if(movie_aux) {
        const struct kui_native_ra_public *ra=movie_aux->context;
#if KUI_NATIVE_TOY_PLAYBACK_CAPTURE
#if KUI_NATIVE_TOY_HEADER_REPLAY || KUI_TOY_SUITE_MODE
        /* The captured SPG_LOAD uses 624 for PAL or 524 for NTSC/VGA.
         * The scanline counter keeps running with game interrupts masked. */
        unsigned frames=(display.regs[8]>>16)>=600u?250u:300u;
#if KUI_TOY_SUITE_MODE && !defined(KUI_VMU_NATIVE_PASSIVE_HOST_TEST)
        bool saved=toy_suite_save_report(ra,movie_region);
        bool start_released=false,reboot_refused=false;
#if defined(KUI_TOY_WIRE_TITLES) && KUI_TOY_WIRE_TITLES
        if(!saved) {
            /* Test 79: not saved, for want of a report file or because
             * the card could not be had. The same text on the screen. */
            toy_report_format((char *)issued_chain,ra,&movie_region->shared.stream.stats,KUI_TOY_SUITE_MODE);
            toy_report_pages((const char *)issued_chain,&display,frames);
        }
#endif
#endif
        for(unsigned page=0u;;page^=1u) {
            if(page)toy_storage_page(ra,movie_region);
            else toy_playback_page(ra);
#if KUI_TOY_SUITE_MODE && !defined(KUI_VMU_NATIVE_PASSIVE_HOST_TEST)
            retail_display_line(saved?"REPORT SAVED TO SD":"SAVE FAILED / FILM BOTH PAGES");
#if KUI_TOY_SUITE_MODE >= 64
            if(!page)
#endif
            retail_display_line(reboot_refused?"RESTART BUSY / TRY START AGAIN":"START / REBOOT TO K-UI CD");
            toy_report_pause(frames,&start_released,&reboot_refused);
#else
            retail_display_line("FILM BOTH PAGES / POWER OFF");
            retail_display_pause(frames);
#endif
            retail_display_restore(&display);
        }
#else
        toy_playback_page(ra);
        retail_display_line("PHOTO / POWER OFF");
#endif
#else
        retail_display_line("TOY MOVIE READS / HEX / 781250HZ");
        retail_display_hex("MAPPED AND SEEN",ra->movie_mask);
        if(!(ra->movie_mask&15u))retail_display_line("MOVIE FILES UNMAPPED");
        for(unsigned i=0;i<2u;i++) {
            const struct kui_toy_movie_stats *m=&ra->movies[i];
            retail_display_values(i?"INTRO OK SECTORS FAIL CLOCK":"BUMPER OK SECTORS FAIL CLOCK",
                m->totals,4u);
            retail_display_values("MAX TICKS LBA N / GAP TICKS LBA",m->timing,5u);
            retail_display_values("FIRST ERROR LBA N BYTES",m->error,4u);
        }
        retail_display_line("PHOTOGRAPH THIS PAGE / POWER OFF");
#endif
        for(;;) __asm__ volatile("nop");
    }
#endif
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
#if KUI_TOY_EXIT_STACK
    for(unsigned exit_page=0u;;exit_page^=1u) {
#endif
#if KUI_NATIVE_TOY_HEADER_REPLAY || KUI_TOY_SUITE_MODE
    retail_display_values("FAULT CODE AT VALUE EXPECT RESULT",(uint32_t[5]){
        state.error,state.fault_at,state.fault_value,state.fault_expect,state.runtime_result},5u);
#if KUI_NATIVE_HEAP_RESTART
    retail_display_hex("HEAP RESTARTS",kui_native_heap_restart_block.count);
#endif
/* The DRIVER RESTARTS row was dropped for H1's room (the owner, 8 December
 * 2026; docs/cdda-h2-spec.md section 1). The count stays for the models. */
#else
#if KUI_NATIVE_MAPLE_DELAY_ISOLATION
    if(state.error==0x4du) retail_display_line("MAPLE DELAY CLOCK REFUSED");
#endif
    retail_display_line("VMU / " KUI_VMU_NATIVE_VIRTUAL_NAME);
    retail_display_line("SCI JOURNAL");
    retail_display_hex("PHASE",state.proof?15u:16u);
    retail_display_hex("DETAIL",state.error);
    retail_display_values("SUB END RD PHASE SAVE",(uint32_t[5]){
        state.submitted,state.completed,durable_card.reads,durable_card.write_phases,durable_card.commits},5u);
    retail_display_values("SD BUSY ERR LOAN BLOCK",(uint32_t[5]){
        durable_card.sd_reads,durable_card.sd_busy,durable_card.sd_faults,
        (uint32_t)durable_card.last_lease_result,durable_card.last_block},5u);
    retail_display_values("REQ REPLY RX OVL FLAGS",(uint32_t[5]){
        overlay.stats.last_request,overlay.stats.last_reply,overlay.stats.last_rx,state.overlay_result,overlay.stats.flags},5u);
#if KUI_NATIVE_READAHEAD && KUI_NATIVE_READER_DIAGNOSTIC
    /* The deliberate report has no failed instruction to diagnose.
     * Show existing read-ahead observations in that fault row instead. This
     * terminal-only lookup adds no polling work or clock sample. */
    const struct kui_native_ra_exports *held_aux=state.error==0x4fu?
        reader_readahead_exports(reader_capture_region()):NULL;
    if(held_aux) {
        const struct kui_native_ra_public *ra=held_aux->context;
#if KUI_NATIVE_TOY_CACHE_CAPTURE
        const struct kui_native_ra_stats *s=&ra->stats;
        retail_display_values("X HIT MISS FILL REQ GUARD",(uint32_t[5]){
            s->hits,s->misses,s->producer_blocks,s->hit_requests,reader_stream.suppressed},5u);
        retail_display_values("LAST CMD LBA N BYTES ERR",reader_stream.read,5u);
        const struct kui_retail_async *e=&reader_capture_region()->engine;
        retail_display_values("GUARD HITS MAX TICKS LBA N",(uint32_t[4]){
            reader_stream.guard_hits+(reader_stream.guard_active?s->hits:0u),
            e->stats.releases,e->native_max_lba,e->native_max_count},4u);
#else
        const uint32_t *pio=ra->diagnostics.stage_result[KUI_NATIVE_RA_STAGE_NONE];
        retail_display_values("PIO N EVT ONE OVER AUX",(uint32_t[5]){
            pio[KUI_NATIVE_RA_PIO_ATTEMPTS],pio[KUI_NATIVE_RA_AUX_MAX_CONTEXT],
            pio[KUI_NATIVE_RA_PIO_MAX_SINGLE_TICKS],pio[KUI_NATIVE_RA_PIO_WINDOW_OVERRUNS],
            ra->stats.max_visit_ticks},5u);
#endif
    } else
#endif
    {
        retail_display_values("AT VALUE EXPECT CHECK LEASE",(uint32_t[5]){
            state.fault_at,state.fault_value,state.fault_expect,state.runtime_result,config.lease.payload},5u);
    }
#endif
#if KUI_TOY_EXIT_STACK
    if(!toy_exit_saved())
#endif
    retail_display_values("FRAME PR SR COPY PR SR",(uint32_t[5]){
        state.frame_address,state.frame_pr,state.frame_sr,completion_frame.pr,completion_frame.sr},5u);
#if KUI_TOY_EXIT_STACK
    if(!toy_exit_stack_rows(exit_page)) break;
    retail_display_line(exit_page?"PAGE 2 OF 2 / PHOTO BOTH / POWER OFF":"PAGE 1 OF 2 / PHOTO BOTH / POWER OFF");
    retail_display_pause(360u);
    retail_display_restore(&display);
    }
#endif
    retail_display_line("PHOTO / POWER OFF");
#elif KUI_VMU_NATIVE_READONLY_PROBE
    retail_display_line("AUTOMATIC NATIVE READ-ONLY VMU TEST");
    retail_display_line("VIRTUAL " KUI_VMU_NATIVE_VIRTUAL_NAME " / NO SAVE OR STORAGE WRITES");
    retail_display_hex("PHASE",state.proof?13u:14u);
    retail_display_hex("DETAIL",state.error);
    retail_display_values("SUBMITTED COMPLETED RX SLOTS ADVERTISE REPLIES",(uint32_t[5]){
        state.submitted,state.completed,state.rx_slots,overlay.stats.advertisements,overlay.stats.replies},5u);
    retail_display_values("INFO ALLINFO MEDIA READS REFUSED",(uint32_t[5]){
        overlay.stats.devinfo,overlay.stats.allinfo,overlay.stats.media,overlay.stats.reads,card.refused},5u);
    retail_display_values("REQ REPLY RX OVL FLAGS",(uint32_t[5]){
        overlay.stats.last_request,overlay.stats.last_reply,overlay.stats.last_rx,state.overlay_result,overlay.stats.flags},5u);
    retail_display_values("AT VALUE EXPECT CHECK LEASE",(uint32_t[5]){
        state.fault_at,state.fault_value,state.fault_expect,state.runtime_result,config.lease.payload},5u);
    retail_display_line(state.proof?"READ ONLY VMU READ VERIFIED - PHOTO THEN OFF":"READ ONLY VMU REFUSED - PHOTO THEN OFF");
#else
    retail_display_line("AUTOMATIC NATIVE PASSIVE MAPLE TEST");
    retail_display_line("ONE PHYSICAL TRANSFER / NO VIRTUAL REPLIES");
    retail_display_hex("PHASE",state.completed?11u:12u);
    retail_display_hex("DETAIL",state.error);
    retail_display_values("SUBMITTED COMPLETED RX SLOTS DESCRIPTORS NOPS",(uint32_t[5]){
        state.submitted,state.completed,state.rx_slots,state.descriptors,state.nops},5u);
    retail_display_values("SOURCE BYTES FINGERPRINT SUBMIT SR COMPLETE SR",(uint32_t[5]){
        state.source,state.bytes,state.hash,state.submit_sr,state.complete_sr},5u);
    retail_display_values("FIRST RX FIRST RESPONSE LAST RESPONSE",(uint32_t[3]){
        state.first_rx,state.first_response,state.last_response},3u);
    retail_display_values("AT VALUE EXPECT CHECK LEASE",(uint32_t[5]){
        state.fault_at,state.fault_value,state.fault_expect,state.runtime_result,config.lease.payload},5u);
    retail_display_line(state.completed?"PASSIVE PAIR VERIFIED - PHOTO THEN POWER OFF":"PASSIVE PROBE REFUSED - PHOTO THEN POWER OFF");
#endif
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
    retail_display_line("IMAGE/JOURNAL ONLY");
#else
    retail_display_line("STORAGE WAS READ ONLY");
#endif
#if KUI_NATIVE_SESSION_CONTROLS
    if(state.error==UINT32_C(0x4f))native_session_return_menu();
#endif
    for(;;) __asm__ volatile("nop");
#endif

#endif
}
static void fail(uint32_t code) __attribute__((noreturn));

#if KUI_NATIVE_MAPLE_DELAY_ISOLATION
#include "vmu_native_maple_delay.inc"
#endif
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
/* These are terminal failure witnesses, never an alternate admission path.
 * The assembly gateway has already excluded IRQs and retired the owner SP.
 * Reporting does not borrow storage, publish RX data, or modify owner RAM. */
void kui_vmu_native_runtime_fault(uint32_t kind,uint32_t value,uint32_t context1,uint32_t context2) {
    if(kui_vmu_native_trace_enabled()) kui_vmu_native_trace_report(kind,value,context1,context2);
#ifdef KUI_VMU_NATIVE_PASSIVE_HOST_TEST
    (void)value;(void)context1;(void)context2;
    kui_vmu_native_passive_test_terminal(18u,kind);
#else
    struct retail_display_state display;memcpy(display.regs,config.display,sizeof(display.regs));
    retail_display_restore(&display);
    retail_display_line("VMU FAILURE");
    bool exception=(kind&UINT32_C(0xffff0000))==UINT32_C(0x00010000);
    bool coherence=(kind&UINT32_C(0xffff0000))==UINT32_C(0x00020000);
    retail_display_line(exception?"EXCEPTION":
        coherence?"CACHE REFUSED":
        kind==1u?"ALLOCATION FAILED":"UNKNOWN");
    retail_display_hex("PHASE",18u);retail_display_hex("DETAIL",kind);
    retail_display_values(exception?"EXPEVT SPC SSR TEA":coherence?"CHECK AT VALUE EXPECT":
        "KIND VALUE CTX1 CTX2",(uint32_t[4]){
        (exception || coherence)?(kind&UINT32_C(0xffff)):kind,value,context1,context2},4u);
    retail_display_values("LEASE N HEAP N",(uint32_t[4]){
        config.lease.payload,config.lease.lease_bytes,config.lease.begin,config.lease.heap_bytes},4u);
    retail_display_line(exception?"NO SAVE":
        coherence?"NO TRANSFER":
        "REQUEST / SP");
    retail_display_line("PHOTO / POWER OFF");
    for(;;) __asm__ volatile("nop");
#endif
}
#endif
#if KUI_TOY_POOL_WATCH
/* The pool-watch test (docs/cdda-sakatsuku-pool-watch.md): the game's
 * allocator found no block. The gateway has kept IMASK 15 and moved to the
 * worker's stack; nothing returns to the game. Silence the CD music, then
 * walk the free list once (it only reads) and show what it holds. */
void kui_toy_pool_watch_fault(uint32_t units,uint32_t caller,uint32_t sp) {
#if KUI_TOY_CDDA_OUTPUT
    kui_toy_cdda_output_terminal();
#endif
    const struct kui_vmu_native_heap_lease *l=&config.lease;
    const struct kui_toy_pool_watch_free f=kui_toy_pool_watch_walk(l->owner.sentinel,
        l->begin,l->heap_bytes,l->header+l->units*32u);
    struct retail_display_state display;memcpy(display.regs,config.display,sizeof(display.regs));
    retail_display_restore(&display);
    retail_display_line("POOL WATCH / ALLOCATION FAILED");
    /* The units as asked, never times 32: a request near 2^32 bytes gives
     * 2^27 units, and that product would wrap to 0. Bytes: units*32,
     * the 32-byte header included. */
    retail_display_values("UNITS LARGEST FREE CALLER",(uint32_t[4]){
        units,f.largest,f.total,caller},4u);
    retail_display_values("AFTER BLOCKS STATUS SP",(uint32_t[4]){f.after,f.blocks,f.status,sp},4u);
    retail_display_values("LEASE N HEAP N",(uint32_t[4]){
        l->payload,l->lease_bytes,l->begin,l->heap_bytes},4u);
    retail_display_line("PHOTO / POWER OFF");
    for(;;) __asm__ volatile("nop");
}
#endif
static void fail(uint32_t code) {state.error=code;
#if KUI_VMU_NATIVE_READONLY_PROBE || KUI_VMU_NATIVE_PERSISTENT_PROBE
    state.proof=0u;
#endif
    report();}
#if KUI_NATIVE_MAPLE_DELAY_POST_START_ISOLATION
void __attribute__((noreturn)) kui_vmu_native_maple_post_start_refused(
    const struct kui_vmu_native_passive_frame *f) {
    state.runtime_result=f->sr;fail(0x4eu);__builtin_unreachable();
}
#endif
void kui_vmu_native_passive_report(void) {if(!state.error) state.error=UINT32_C(0x100);
#if KUI_VMU_NATIVE_READONLY_PROBE || KUI_VMU_NATIVE_PERSISTENT_PROBE
    state.proof=0u;
#else
    state.completed=0u;
#endif
    report();}
int kui_vmu_native_passive_arm(const struct kui_vmu_native_passive_config *c,void *unused) {
    (void)unused;
    /* Heap identity and valid-free checks retain the allocator's raw arena
     * alias. Only worker location, DMA and protected bus spans use physical
     * addresses; a physically equal but mixed-alias lease still fails the
     * subsequent complete heap ownership proof. */
    if(!c || c->version!=1u || c->bytes!=sizeof(*c) || state.armed || state.pending ||
       c->driver.version!=1u || c->driver.bytes!=sizeof(c->driver) ||
       !kui_vmu_native_family_valid(c->driver.family) || c->driver.requirements!=KUI_VMU_NATIVE_REQUIREMENTS ||
       (c->layout.version!=KUI_VMU_NATIVE_LAYOUT_VERSION &&
        c->layout.version!=KUI_VMU_NATIVE_LAYOUT_INFILE_VERSION
#if defined(KUI_NATIVE_AIRFORCE) && KUI_NATIVE_AIRFORCE
        && !kui_native_airforce_pair(&c->layout,&c->driver)
#endif
       ) || c->layout.bytes!=sizeof(c->layout) ||
       c->layout.tx_base!=c->tx_base || c->layout.rx_layout>KUI_VMU_NATIVE_RX_EXPLICIT48 ||
       c->lease.lease_bytes!=KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES ||
       !ram(c->lease.payload,c->lease.lease_bytes,32u) ||
       SELF_ADDRESS!=(physical(c->lease.payload)|UINT32_C(0xa0000000)) ||
       STACK_LOW!=SELF_ADDRESS+WORKER_SPAN-KUI_VMU_NATIVE_PASSIVE_STACK_BYTES || STACK_HIGH!=SELF_ADDRESS+WORKER_SPAN ||
       !stack_valid() || c->runtime.version!=1u || c->runtime.bytes!=sizeof(c->runtime) ||
       !ram(c->runtime.lease_address,c->runtime.lease_bytes,32u) ||
       physical(c->runtime.lease_address)!=physical(c->lease.payload) || c->runtime.lease_bytes!=c->lease.lease_bytes ||
       c->runtime.lease_header_bytes!=32u || c->runtime.required_lease_bytes<WORKER_SPAN ||
       c->runtime.required_lease_bytes>c->runtime.lease_bytes ||
       c->runtime.rx_layout>KUI_VMU_NATIVE_RX_EXPLICIT48 ||
       !ram(c->tx_base,2u*KUI_NATIVE_TX_STRIDE(c->layout.inputs),32u) || (c->tx_base&UINT32_C(0xe0000000))!=UINT32_C(0xa0000000) ||
       kui_vmu_native_passive_resume!=c->driver.resume || kui_vmu_native_passive_consumer!=c->driver.consumer)
        return -1;
    /* The stage-owned input object is copied, not retained. */
#if KUI_NATIVE_METADATA_CACHE_ISOLATION
    native_metadata_ready=0u;
#endif

    memcpy(&config,c,sizeof(config));
#if KUI_NATIVE_EARLY_SDK
    /* docs/cdda-early-sdk-spec.md 3.7: the submit hook's tail. */
#if KUI_NATIVE_PD202
    /* docs/cdda-cleopatra-study.md 4.3: any other word is pd 2.02's manager
     * cell, which its window loads and its tail replays. */
    if(kui_vmu_native_pd202(c->driver.family)) kui_vmu_native_passive_submit_pd109=c->driver.manager_cell;
    else
#endif
    kui_vmu_native_passive_submit_pd109=kui_vmu_native_pd109(c->driver.family)?1u:0u;
#endif

#if KUI_VMU_NATIVE_PERSISTENT_PROBE
    memset(&live_plan,0,sizeof(live_plan));
    memset(&controller_pair,0,sizeof(controller_pair));
#if !KUI_NATIVE_SPLIT_CONTROLLER_GENERAL
    memset(&diagnostic,0,sizeof(diagnostic));
#endif
    memset(&lifetime_plan,0,sizeof(lifetime_plan));
    hook_witness_ready=0u;hook_witness_count=0u;
    if(config.diagnostics>KUI_VMU_NATIVE_DIAGNOSTICS_READER_ONLY) {memset(&config,0,sizeof(config));return -2;}
#if KUI_TOY_SUITE_MODE
    if(config.diagnostics!=KUI_VMU_NATIVE_DIAGNOSTICS_READER_ONLY) {
        memset(&config,0,sizeof(config));return -2;
    }
#elif KUI_NATIVE_SPLIT_CONTROLLER_GENERAL
    if(config.diagnostics!=KUI_VMU_NATIVE_DIAGNOSTICS_NORMAL && !reader_only()) {
        memset(&config,0,sizeof(config));return -2;
    }
#elif KUI_NATIVE_E1_WAIT_CAPTURE || KUI_NATIVE_METADATA_CACHE_ISOLATION || KUI_NATIVE_MAPLE_DELAY_COMPLETE_ONLY_ISOLATION || KUI_NATIVE_MAPLE_DELAY_SUBMIT_ONLY_ISOLATION || KUI_NATIVE_SPLIT_CONTROLLER_ISOLATION
    if(config.diagnostics!=KUI_VMU_NATIVE_DIAGNOSTICS_NORMAL ||
       !native_phase_image(config.driver.image_bytes,config.driver.load_address,config.driver.image_sha256)) {
        memset(&config,0,sizeof(config));return -2;
    }
#endif
    if(config.diagnostics==KUI_VMU_NATIVE_DIAGNOSTICS_READER_ONLY && !reader_only()) {
        memset(&config,0,sizeof(config));return -2;
    }
#endif
    if(!lease_valid()) {memset(&config,0,sizeof(config));return -2;}
#if KUI_NATIVE_SESSION_CONTROLS
    if(!native_session_worker_prepare()) {memset(&config,0,sizeof(config));return -2;}
#endif
#if KUI_VMU_NATIVE_READONLY_PROBE || KUI_VMU_NATIVE_PERSISTENT_PROBE
    if(kui_vmu_native_readonly_release_resume!=config.lease.owner.release+20u) {
        memset(&config,0,sizeof(config));return -3;
    }
    /* Initialize callbacks only after relocation, at their final P2 addresses. */
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
#if KUI_NATIVE_EARLY_SDK
#if KUI_NATIVE_PD107
    if((config.driver.submit&3u)!=kui_vmu_native_submit_phase(config.driver.family) ||
       (config.lease.owner.initializer&3u) ||
       (config.lease.owner.release&3u)!=KUI_VMU_NATIVE_HEAP_RELEASE_PHASE(config.lease.owner.family) ||
#else
    if((config.driver.submit&3u)!=kui_vmu_native_submit_phase(config.driver.family) ||
       ((config.lease.owner.release|config.lease.owner.initializer)&3u) ||
#endif
#else
    if(((config.driver.submit|config.lease.owner.release|config.lease.owner.initializer)&3u) ||
#endif
#if KUI_NATIVE_PHYSICAL_DISC
       !kui_disc_vmu_support_entry_owned(config.lease.payload,config.sd_lease) ||
       !kui_disc_vmu_support_entry_owned(config.lease.payload,config.low_terminal) ||
       !kui_disc_vmu_support_entry_owned(config.lease.payload,config.low_heap_hook) ||
#else
       (config.sd_lease&1u) || config.sd_lease<UINT32_C(0x8c004000) ||
       config.sd_lease>=UINT32_C(0x8c007800) ||
       (config.low_terminal&1u) || config.low_terminal<UINT32_C(0x8c004000) ||
       config.low_terminal>=UINT32_C(0x8c007800) ||
       (config.low_heap_hook&1u) || config.low_heap_hook<UINT32_C(0x8c004000) ||
       config.low_heap_hook>=UINT32_C(0x8c007800) ||
#endif
       !kui_vmu_native_exit_shape_valid(&config.exits) ||
       (config.exits.family==KUI_VMU_NATIVE_EXIT_TERMINAL_DISPATCH &&
        !kui_vmu_native_terminal_dispatch_tagged(&config.exits)) ||
       config.exits.load!=config.driver.load_address || config.exits.image_bytes!=config.driver.image_bytes ||
       config.exits.image_bytes<12u || !ram(config.exits.load,config.exits.image_bytes,4u) ||
       !protect_sdk() ||
#if KUI_TOY_CDDA_SLIM
       /* The saved card is never started here: reader_only() is true, so
        * its lease function is named and never called. */
       ((void)persistent_lease,toy_cdda_slim_overlay_init())) {
#else
       (!reader_only() && kui_vmu_durable_init_address(&durable_card,KUI_VMU_NATIVE_VIRTUAL_ADDRESS,&config.durable,persistent_lease,kui_vmu_native_persistent_sd_transaction)) ||
       kui_vmu_readonly_overlay_init_backend_address(&overlay,KUI_VMU_NATIVE_VIRTUAL_ADDRESS,persistent_handler,persistent_admit,&durable_card)) {
#endif
        memset(&config,0,sizeof(config));return -3;
    }
    if(reader_only()) {
        /* Off retains reader ownership only. Reject a handoff rather than
         * carrying dormant card-sector authority into this runtime. */
        const uint8_t *p=(const uint8_t *)(const void *)&config.durable;
        unsigned any=0u;for(size_t i=0u;i<sizeof(config.durable);i++) any|=p[i];
        if(any) {memset(&config,0,sizeof(config));return -3;}
        memset(&durable_card,0,sizeof(durable_card));
    }
    for(unsigned i=0;i<config.exits.count;i++) {
        uint32_t entry=config.exits.entries[i];
        if(!ram(entry,12u,2u) || physical(entry)<physical(config.exits.load) ||
           physical(entry)-physical(config.exits.load)>config.exits.image_bytes-12u) {
            memset(&config,0,sizeof(config));return -3;
        }
    }
#ifndef KUI_VMU_NATIVE_PASSIVE_HOST_TEST
    if(!kui_vmu_native_sdk_coherence_prepare(&config)) {memset(&config,0,sizeof(config));return -3;}
#endif
    if(!prepare_installed_hooks()) {memset(&config,0,sizeof(config));return -3;}
#if KUI_NATIVE_SPLIT_CONTROLLER_ISOLATION
    if(!split_controller_geometry()) {memset(&config,0,sizeof(config));return -3;}
#endif
#else
    if(kui_vmu_readonly_init_address(&card,KUI_VMU_NATIVE_VIRTUAL_ADDRESS) ||
       kui_vmu_readonly_overlay_init_address(&overlay,KUI_VMU_NATIVE_VIRTUAL_ADDRESS,readonly_handler,&card)) {
        memset(&config,0,sizeof(config));return -3;
    }
#endif
#endif
#if KUI_VMU_NATIVE_PERSISTENT_PROBE && !defined(KUI_VMU_NATIVE_PASSIVE_HOST_TEST) && !KUI_NATIVE_SPLIT_CONTROLLER_GENERAL
    /* Optional diagnosis only. NORMAL returns before any hardware access;
     * unsupported live exception ownership leaves the original vector alone.
     * All ordinary admission has completed; cold arm still owns its P2 stack. */
    (void)kui_vmu_native_fault_capture_install(
        (!KUI_NATIVE_E1_WAIT_CAPTURE && !KUI_NATIVE_METADATA_CACHE_ISOLATION && !KUI_NATIVE_SPLIT_CONTROLLER_ISOLATION && config.diagnostics==KUI_VMU_NATIVE_DIAGNOSTICS_PROFILE),&config.driver);
#endif
    state.armed=1u;
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
#if !KUI_NATIVE_SPLIT_CONTROLLER_GENERAL
    native_phase_reset(&diagnostic_phase,(!KUI_NATIVE_E1_WAIT_CAPTURE && !KUI_NATIVE_METADATA_CACHE_ISOLATION && !KUI_NATIVE_SPLIT_CONTROLLER_ISOLATION && config.diagnostics==KUI_VMU_NATIVE_DIAGNOSTICS_PROFILE) &&
        native_phase_image(config.driver.image_bytes,config.driver.load_address,config.driver.image_sha256));
#endif
    kui_vmu_native_trace_init(&config);
#endif
    return 0;
}
#if KUI_NATIVE_HEAP_RESTART
#if !KUI_VMU_NATIVE_PERSISTENT_PROBE || !KUI_VMU_NATIVE_READONLY_PROBE
#error The heap restart handler is the CD music reader's, on UT's stack
#endif
#include "native_heap_restart_worker.inc"
#endif
#if KUI_VMU_NATIVE_READONLY_PROBE || KUI_VMU_NATIVE_PERSISTENT_PROBE
void kui_vmu_native_readonly_release_check(const struct kui_vmu_native_passive_frame *f) {
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
    kui_vmu_native_trace_point(0x30u,f,state.submitted,state.completed);
    struct kui_vmu_native_profile_span span;
    if((!KUI_NATIVE_E1_WAIT_CAPTURE && !KUI_NATIVE_METADATA_CACHE_ISOLATION && !KUI_NATIVE_SPLIT_CONTROLLER_ISOLATION && config.diagnostics==KUI_VMU_NATIVE_DIAGNOSTICS_PROFILE)) diagnostic_begin(&span);
#endif
    state.fault_at=f?f->r4:0u;state.fault_value=state.fault_at;
    state.fault_expect=config.lease.payload;
    /* Normal game frees can occur while Maple DMA is pending. They may
     * proceed only if their exact allocated chunk cannot touch this lease.
     * An arena lease never hooks a release, so none can reach this. */
#if KUI_NATIVE_HEAP_RESTART
    /* docs/cdda-unreal-round-2.md 5.6: while armed, the exception instead;
     * otherwise docs/cdda-unreal-round-3.md 2.2 (native_heap_restart_worker.inc). */
    if((!f || !heap_restart_release(f)) && !heap_restart_free_admitted(f)) fail(0x30u);
#else
    if(!state.armed || !f || !stack_valid() ||
       config.lease.owner.family==KUI_VMU_NATIVE_HEAP_ARENA ||
       kui_vmu_native_readonly_release_resume!=config.lease.owner.release+20u ||
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
       !installed_hooks_valid() ||
       !kui_vmu_native_lifetime_release_prepared_inline(&lifetime_plan,read_heap_proved,NULL,1u,f->r4)) fail(0x30u);
#else
       !kui_vmu_native_lifetime_release_safe(&config.lease,read_heap,NULL,1u,f->r4)) fail(0x30u);
#endif
#endif
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
    if((!KUI_NATIVE_E1_WAIT_CAPTURE && !KUI_NATIVE_METADATA_CACHE_ISOLATION && !KUI_NATIVE_SPLIT_CONTROLLER_ISOLATION && config.diagnostics==KUI_VMU_NATIVE_DIAGNOSTICS_PROFILE)) diagnostic_end(KUI_VMU_NATIVE_PROFILE_FREE,&span);
    kui_vmu_native_trace_point(0x31u,f,state.submitted,state.completed);
#endif
}
#endif
static unsigned unit_index(uint32_t destination) {
    switch(destination&63u) {case 32:return 0u;case 1:return 1u;case 2:return 2u;
        case 4:return 3u;case 8:return 4u;case 16:return 5u;default:return 6u;}
}
static bool boundary_read(void *context,uint32_t address,unsigned width,uint32_t *value) {
    bool ok=read_value(context,address,width,value);
    /* A runtime state failure can precede chain parsing. Retain its last
     * sampled word rather than an all-zero diagnostic. This validator does
     * not expose the expected value: UINT32_MAX explicitly marks it unknown. */
    state.fault_at=address;state.fault_value=ok?*value:UINT32_MAX;
    state.fault_expect=UINT32_MAX;return ok;
}
static bool boundary(const struct kui_vmu_native_passive_frame *f,unsigned phase,unsigned bytes,
    struct kui_vmu_native_runtime_snapshot *snapshot) {
    RECORD_WORK(runtime);
    struct kui_vmu_native_runtime_boundary b={phase,current_sr(),f->sr,f->pr,state.source,state.source,bytes};
    int r=kui_vmu_native_runtime_check(&config.driver,&config.runtime,&b,boundary_read,NULL,snapshot);
    state.runtime_result=(uint32_t)r;
    return r==KUI_VMU_NATIVE_RUNTIME_VALID && snapshot->tx_base==config.tx_base;
}
static bool bind_runtime(struct kui_vmu_native_runtime_config *runtime) {
    RECORD_WORK(layout);
    struct kui_vmu_native_layout_diagnostic diagnostic;
    if(kui_vmu_native_layout_bind_checked(&config.layout,&config.driver,read_value,NULL,
       runtime,&diagnostic)) return true;
    state.fault_at=diagnostic.address;state.fault_value=diagnostic.value;
    state.fault_expect=diagnostic.expected;state.runtime_result=0x10000u|diagnostic.code;
    return false;
}
/* Parse the exact software-trigger chain, retaining all descriptor and payload
 * words. No RX address is followed until its exact slot has been established. */
static bool chain(unsigned bank,bool compare) {
    RECORD_WORK(chain);
    unsigned at=0u,count=0u,nops=0u;uint32_t hash=UINT32_C(2166136261);
    for(unsigned entry=0;entry<256u && at<TX_WORDS;entry++) {
        uint32_t control;
        if(!read_value(NULL,(state.source+at*4u)|UINT32_C(0xa0000000),4u,&control)) return false;
        unsigned words=control==UINT32_C(0x700)?1u:3u+(control&255u);
        state.fault_at=state.source+at*4u;state.fault_value=control;
        if(words>TX_WORDS-at || (control!=UINT32_C(0x700) && (control&~UINT32_C(0x800300ff)))) return false;
        for(unsigned i=0;i<words;i++) {
            uint32_t value;
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
            /* IMASK15 and idle DMA cover this complete capture/compare.
             * The already sampled descriptor control is word zero. */
            if(!i) value=control;
            else
#endif
            if(!read_value(NULL,(state.source+(at+i)*4u)|UINT32_C(0xa0000000),4u,&value)) return false;
            if(compare) {if(value!=captured[at+i]) return false;} else captured[at+i]=value;
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
            if(!compare)
#endif
            hash=(hash^value)*UINT32_C(16777619);
        }
        if(control==UINT32_C(0x700)) {++nops;at+=words;continue;}
#if KUI_VMU_NATIVE_READONLY_PROBE || KUI_VMU_NATIVE_PERSISTENT_PROBE
        if(count==KUI_VMU_READONLY_OVERLAY_FRAMES) return false;
#else
        if(count==48u) return false;
#endif
        uint32_t rx=captured[at+1u],header=captured[at+2u];
        unsigned destination=(header>>8)&255u,sender=(header>>16)&255u;
        unsigned port=(control>>16)&3u,unit=unit_index(destination);
        uint32_t expected=unit<6u?config.runtime.rx_slots[bank*24u+port*6u+unit]:0u;
        if((header>>24)!=(control&255u) || (destination>>6)!=port || sender!=port*64u ||
           !expected || rx!=physical(expected) || !ram(rx,1024u,32u)) return false;
        uint32_t begin=physical(config.lease.payload)-32u,end=physical(config.lease.payload)+config.lease.lease_bytes;
        if(rx<end && begin<rx+1024u) return false;
        for(unsigned i=0;i<count;i++) if(receivers[i]==rx) return false;
        if(compare) {if(receivers[count]!=rx) return false;} else receivers[count]=rx;
#if KUI_VMU_NATIVE_READONLY_PROBE || KUI_VMU_NATIVE_PERSISTENT_PROBE
        if(!compare) {
            uint8_t *mapped=readonly_rx(rx,1024u);if(!mapped) return false;
            overlay_frames[count]=(struct kui_vmu_readonly_overlay_frame){
                .header=header,.payload0=words>3u?captured[at+3u]:0u,
                .payload1=words>4u?captured[at+4u]:0u,.rx_physical=rx,
                .rx_capacity=1024u,.rx_bytes=mapped,.write_payload=NULL};
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
            chain_frames[count]=(struct kui_vmu_volatile_chain_frame){.control=control,.rx=rx,.header=header,
                .payload0=words>3u?captured[at+3u]:0u,
                .payload=(const uint8_t *)(const void *)(captured+at+3u)};
            if(destination==KUI_VMU_NATIVE_VIRTUAL_ADDRESS && (header&255u)==12u && words==37u) {
                /* prepare() copies this immutable pre-DMA capture into its
                 * private WRITE staging and retains no payload pointer. The
                 * complete captured chain remains owned and unchanged through
                 * every storage guard and the completion publication. */
                overlay_frames[count].write_payload=(const uint8_t *)(const void *)(captured+at+5u);
            }
#endif
        }
#endif
        ++count;at+=words;
        if(control&UINT32_C(0x80000000)) {
            if(compare) return at*4u==state.bytes && count==state.descriptors && nops==state.nops
#if !KUI_VMU_NATIVE_PERSISTENT_PROBE
                && hash==state.hash
#endif
                ;
            state.bytes=at*4u;state.descriptors=count;state.nops=nops;state.hash=hash;
            state.first_rx=receivers[0];return true;
        }
    }
    return false;
}
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
static bool live_boundary(const struct kui_vmu_native_passive_frame *f,unsigned phase,
    uint32_t dma,unsigned bytes,struct kui_vmu_native_runtime_snapshot *snapshot) {
    RECORD_WORK(runtime);
    struct kui_vmu_native_runtime_boundary b={phase,current_sr(),f->sr,f->pr,
        state.source,dma,bytes};
    int r;
    if(!live_plan.ready) {
        struct kui_vmu_native_layout_diagnostic diagnostic={0};
        RECORD_WORK(layout);
        r=kui_vmu_native_live_prepare(&live_plan,&config.layout,&config.driver,&config.runtime,
            &b,boundary_read,NULL,snapshot,&diagnostic);
        /* live_prepare has committed both live_plan and config.runtime.
         * No P1 metadata view was used before this complete successful proof. */
#if KUI_NATIVE_METADATA_CACHE_ISOLATION
        if(r==KUI_VMU_NATIVE_RUNTIME_VALID) native_metadata_publish();
#endif
        if(r==KUI_VMU_NATIVE_RUNTIME_INVALID && diagnostic.code) {
            state.fault_at=diagnostic.address;state.fault_value=diagnostic.value;
            state.fault_expect=diagnostic.expected;state.runtime_result=0x10000u|diagnostic.code;
            return false;
        }
    } else r=kui_vmu_native_live_check(&live_plan,&config.driver,&b,boundary_read,NULL,snapshot);
    state.runtime_result=(uint32_t)r;
    return r==KUI_VMU_NATIVE_RUNTIME_VALID && snapshot->tx_base==config.tx_base;
}
static bool filtered_boundary(const struct kui_vmu_native_passive_frame *f,
    struct kui_vmu_native_runtime_snapshot *snapshot) {
    return live_boundary(f,1u,issued_plan.output_physical,issued_plan.output_bytes,snapshot);
}
static bool physical_response_valid(unsigned i,uint32_t response) {
    uint32_t header=chain_frames[i].header;
    unsigned destination=(header>>8)&255u,port=destination&192u,cmd=header&255u;
    if(destination==KUI_VMU_NATIVE_VIRTUAL_ADDRESS) return true; /* No virtual-card packet reached hardware. */
    if(response==UINT32_MAX) return destination!=32u;
    if((destination&63u)!=32u) {
        unsigned code=response&255u,words=response>>24;
        if(((response>>8)&255u)!=port || ((response>>16)&255u)!=destination) return false;
        /* These exact query errors are legal physical responses, and are
         * passed through unchanged. They never authorize a virtual reply. */
        if(code==0xfcu || code==0xfdu || code==0xfeu) return !words;
        uint32_t function;
        if(cmd==1u || cmd==2u) {
            if(code!=(cmd==1u?5u:6u) || words!=(cmd==1u?28u:48u)) return false;
            return read_value(NULL,(receivers[i]+4u)|UINT32_C(0xa0000000),4u,&function) && function;
        }
        if(destination==KUI_VMU_NATIVE_PHYSICAL_ADDRESS && cmd==3u) return code==7u && !words;
        if(destination==KUI_VMU_NATIVE_PHYSICAL_ADDRESS &&
           (cmd==10u || cmd==11u || cmd==12u || cmd==13u || cmd==14u)) {
            /* The other slot remains a real VMU. Its exact wire reply stays
             * owned by hardware, including memory-card errors and LCD
             * acknowledgments. Only a typed response from that same endpoint
             * can precede the virtual card's publication; a malformed
             * physical packet aborts the batch. */
            if(code==0xfbu) {
                return words==1u &&
                    read_value(NULL,(receivers[i]+4u)|UINT32_C(0xa0000000),4u,&function) &&
                    function && !(function&UINT32_C(0xc0ffffff));
            }
            if(cmd==12u || cmd==13u || cmd==14u) return code==7u && !words;
            if(code!=8u || words!=(cmd==10u?7u:130u) ||
               !read_value(NULL,(receivers[i]+4u)|UINT32_C(0xa0000000),4u,&function) ||
               function!=UINT32_C(0x02000000)) return false;
            return cmd==10u ||
                (read_value(NULL,(receivers[i]+8u)|UINT32_C(0xa0000000),4u,&function) &&
                 function==overlay_frames[i].payload1);
        }
        return cmd==9u && code==8u && words>=1u && words<=255u &&
            read_value(NULL,(receivers[i]+4u)|UINT32_C(0xa0000000),4u,&function) &&
            function==chain_frames[i].payload0;
    }
    unsigned expected=cmd==1u?5u:cmd==2u?6u:8u,words=cmd==1u?28u:cmd==2u?48u:3u;
    uint32_t function;
    return (response&255u)==expected && ((response>>8)&255u)==port &&
        ((response>>16)&224u)==(port|32u) && (response>>24)==words &&
        read_value(NULL,(receivers[i]+4u)|UINT32_C(0xa0000000),4u,&function) &&
        (cmd==9u?function==UINT32_C(0x01000000):!!(function&UINT32_C(0x01000000)));
}
static bool persistent_storage_guard(void) {
    RECORD_WORK(storage);
    struct kui_vmu_native_runtime_config rebound=config.runtime;
    struct kui_vmu_native_runtime_snapshot snapshot;
    return state.armed && state.pending && state.submitted==state.completed+1u &&
        lease_valid() && stack_valid() && installed_hooks_valid() &&
        kui_vmu_native_passive_consumer==config.driver.consumer &&
        bind_runtime(&rebound) && !memcmp(&rebound,&config.runtime,sizeof(rebound)) &&
        boundary(&completion_frame,1u,state.bytes,&snapshot) && chain(snapshot.bank,true) &&
        issued_plan.output_physical==issued_physical() &&
        !kui_vmu_volatile_chain_verify(&issued_plan,issued_chain,sizeof(issued_chain));
}
/* The full ownership proof is renewed at each scoped storage boundary. Between it
 * and MDST/RX publication only reviewed private RAM work runs under IMASK15.
 * Repeat the live MMIO/context witness here, not the complete geometry and
 * free-list walks that were just proved without an intervening game caller. */
static bool context_reject(unsigned code,uint32_t address,uint32_t value,uint32_t expected) {
    /* Failure-only witnesses: retain the existing refusal and the exact failed
     * comparison instead of leaving a stale successful chain read on screen. */
    return failure_witness(UINT32_C(0x20000)|code,address,value,expected);
}
/* The submit frame's manager cell: R14, or the record's for pd 2.02. */
#define MANAGER_REGISTER(f) kui_vmu_native_manager_register(f,NATIVE_HOT_CONFIG.driver)
static bool transfer_frame_valid(const struct kui_vmu_native_passive_frame *f,
    unsigned bank,unsigned phase) {
#if KUI_NATIVE_METADATA_CACHE_ISOLATION
    const struct kui_vmu_native_passive_config *const cfg=native_cached_config();
#endif
    unsigned mask=(f->sr>>4)&15u;
    if(!stack_valid()) {
        uint32_t sr=current_sr(),sp=current_sp(),low=active_stack_low();
        if(((sr>>4)&15u)!=15u) return context_reject(1u,0u,sr,0xf0u);
        if(sp<low+256u) return context_reject(2u,sp,sp,low+256u);
        if(sp>=low+KUI_VMU_NATIVE_PASSIVE_STACK_BYTES)
            return context_reject(3u,sp,sp,low+KUI_VMU_NATIVE_PASSIVE_STACK_BYTES);
        for(unsigned i=0;i<16u;i++) {
            uint32_t value=guard(sp,i);
            if(value!=GUARD) return context_reject(4u,low+i*4u,value,GUARD);
        }
        return context_reject(5u,sp,sr,0xf0u);
    }
    if(bank>1u) return context_reject(6u,0u,bank,1u);
    if(phase>1u) return context_reject(7u,0u,phase,1u);
    /* An early server runs at its caller's level, holding the TAS lock
     * witnessed below instead. */
    if(mask!=6u && mask!=15u && !kui_vmu_native_caller_level_server(NATIVE_HOT_CONFIG.driver.family))
        return context_reject(8u,0u,f->sr,0xf0u);
    uint32_t source=physical(NATIVE_HOT_CONFIG.tx_base)+bank*KUI_NATIVE_TX_STRIDE(NATIVE_HOT_CONFIG.layout.inputs);
    if(state.source!=source) return context_reject(9u,0u,state.source,source);
    if(!phase) {
        if(kui_vmu_native_start_value(f,NATIVE_HOT_CONFIG.driver.family)!=1u)
            return context_reject(10u,0u,kui_vmu_native_start_value(f,NATIVE_HOT_CONFIG.driver.family),1u);
        if(!ram(MANAGER_REGISTER(f),4u,4u) || physical(MANAGER_REGISTER(f))!=physical(NATIVE_HOT_CONFIG.driver.manager_cell))
            return context_reject(11u,0u,MANAGER_REGISTER(f),NATIVE_HOT_CONFIG.driver.manager_cell);
    } else if(!ram(f->pr,2u,2u) || physical(f->pr)!=physical(NATIVE_HOT_CONFIG.driver.completion_call)+4u)
        return context_reject(12u,0u,f->pr,NATIVE_HOT_CONFIG.driver.completion_call+4u);
    if(kui_vmu_native_passive_resume!=NATIVE_HOT_CONFIG.driver.resume)
        return context_reject(13u,0u,kui_vmu_native_passive_resume,NATIVE_HOT_CONFIG.driver.resume);
    if(kui_vmu_native_passive_consumer!=NATIVE_HOT_CONFIG.driver.consumer)
        return context_reject(14u,0u,kui_vmu_native_passive_consumer,NATIVE_HOT_CONFIG.driver.consumer);
    return true;
}
static bool transfer_sdk_context_valid(unsigned bank,unsigned phase) {
#if KUI_NATIVE_METADATA_CACHE_ISOLATION
    const struct kui_vmu_native_passive_config *const cfg=native_cached_config();
#endif
    /* Recheck live selectors and the lock around an MDSTAR change or scoped
     * storage call. The full geometry proof belongs to this same IMASK15
     * scope; these operations cannot resume game code between witnesses. */
    const uint32_t shift=kui_vmu_native_manager_shift(NATIVE_HOT_CONFIG.driver.family);
    const uint32_t offsets[6]={0xfc0u-shift,0x10b0u-shift,0x10b4u-shift,0x10b8u-shift,0x10c4u-shift,0x10f4u-shift};
    const uint32_t values[6]={phase?0u:1u,state.source|UINT32_C(0xa0000000),
        bank^phase,bank^phase,0u,UINT32_C(0xa05f6c00)};
    uint32_t manager,lock,value;
    if(!read_value(NULL,NATIVE_HOT_CONFIG.driver.manager_cell,4u,&manager))
        return context_reject(0xb0u,NATIVE_HOT_CONFIG.driver.manager_cell,UINT32_MAX,NATIVE_HOT_CONFIG.driver.manager_initial);
    if(physical(manager)!=physical(NATIVE_HOT_CONFIG.driver.manager_initial))
        return context_reject(0x30u,NATIVE_HOT_CONFIG.driver.manager_cell,manager,NATIVE_HOT_CONFIG.driver.manager_initial);
    uint32_t expected_lock=kui_vmu_native_lock_pointer(&NATIVE_HOT_CONFIG.driver);
    if(!read_value(NULL,NATIVE_HOT_CONFIG.driver.lock_cell,4u,&lock))
        return context_reject(0xb1u,NATIVE_HOT_CONFIG.driver.lock_cell,UINT32_MAX,expected_lock);
    if(lock!=expected_lock) return context_reject(0x31u,NATIVE_HOT_CONFIG.driver.lock_cell,lock,expected_lock);
    if(!read_value(NULL,lock,1u,&value)) return context_reject(0xb2u,lock,UINT32_MAX,0x80u);
    if(value!=0x80u) return context_reject(0x32u,lock,value,0x80u);
    for(unsigned i=0;i<6u;i++) {
        if(!read_value(NULL,manager+offsets[i],4u,&value))
            return context_reject(0xc0u+i,manager+offsets[i],UINT32_MAX,values[i]);
        if(value!=values[i]) return context_reject(0x40u+i,manager+offsets[i],value,values[i]);
    }
    return true;
}
static bool transfer_context_valid(const struct kui_vmu_native_passive_frame *f,
    unsigned bank,unsigned phase,uint32_t dma) {
    const uint32_t address[4]={UINT32_C(0xa05f6c04),UINT32_C(0xa05f6c10),
        UINT32_C(0xa05f6c14),UINT32_C(0xa05f6c18)};
    const uint32_t expected[4]={dma,0u,1u,0u};
    if(!transfer_frame_valid(f,bank,phase)) return false;
    for(unsigned i=0;i<4u;i++) {
        uint32_t value;
        if(!read_value(NULL,address[i],4u,&value))
            return context_reject(0xa0u+i,address[i],UINT32_MAX,expected[i]);
        if(value!=expected[i]) return context_reject(0x20u+i,address[i],value,expected[i]);
    }
    return transfer_sdk_context_valid(bank,phase);
}
static bool persistent_context_guard(void) {
    unsigned bank=state.source==physical(config.tx_base)?0u:1u;
    if(!state.armed) return context_reject(0x50u,0u,state.armed,1u);
    if(!state.pending) return context_reject(0x51u,0u,state.pending,1u);
    if(state.submitted!=state.completed+1u)
        return context_reject(0x52u,0u,state.submitted,state.completed+1u);
    return transfer_context_valid(&completion_frame,bank,1u,state.source);
}
/* The full launch-local layout proof has already established every span and
 * free-hook exclusion. This narrower authority uses the same live SDK/IRQ
 * context, all initializer-input witnesses and only the RX entries actually
 * named by this main-unit query batch. Unused slots cannot authorize its
 * single parent-header store. No external call or game code runs between this
 * witness and publication. Full VMU/storage paths retain all48-slot checks. */
/* Diagnostic-only witnesses reuse the existing terminal row. The low byte is
 * the reason, the next byte the descriptor/source-word/context-field index.
 * No success-path store or second read is needed to identify a refusal. */
#define controller_reject(reason,index,address,value,expected) \
    failure_witness(UINT32_C(0x40000)|((index)<<8)|(reason),(address),(value),(expected))
#define CONTROLLER_FAIL(reason,index,address,value,expected) do { \
    (void)controller_reject((reason),(index),(address),(value),(expected));fail(0x47u); \
} while(0)
static bool controller_pair_valid(void) {
    if(live_plan.self!=(uintptr_t)&live_plan || live_plan.ready!=UINT32_C(0x4e4c5031) ||
       live_plan.input_count>24u || controller_pair.bank>1u ||
       (controller_pair.pending!=NATIVE_CONTROLLER_STOPPED && (!controller_pair.count ||
        controller_pair.count>CONTROLLER_FRAMES || controller_pair.parent>=controller_pair.count))) {
        uint32_t bad=(live_plan.self!=(uintptr_t)&live_plan) |
            ((live_plan.ready!=UINT32_C(0x4e4c5031))<<1) | ((live_plan.input_count>24u)<<2) |
            ((controller_pair.bank>1u)<<3) |
            ((controller_pair.pending!=NATIVE_CONTROLLER_STOPPED)*
             (((!controller_pair.count)<<4) | ((controller_pair.count>CONTROLLER_FRAMES)<<5) |
              ((controller_pair.parent>=controller_pair.count)<<6)));
        return controller_reject(0x20u,0u,(uint32_t)(uintptr_t)&live_plan,bad,0u);
    }
    return true;
}
static bool controller_layout_valid(void) {
#if KUI_NATIVE_METADATA_CACHE_ISOLATION
    const struct kui_vmu_native_passive_config *const cfg=native_cached_config();
    const struct kui_vmu_native_live *const metadata=native_cached_live();
#endif
    uint32_t value,manager;
    if(!read_value(NULL,NATIVE_HOT_CONFIG.driver.manager_cell,4u,&manager))
        return controller_reject(0x21u,0u,NATIVE_HOT_CONFIG.driver.manager_cell,UINT32_MAX,NATIVE_HOT_CONFIG.driver.manager_initial);
    if(!ram(manager,0x1100u,4u))
        return controller_reject(0x22u,0u,NATIVE_HOT_CONFIG.driver.manager_cell,manager,NATIVE_HOT_CONFIG.driver.manager_initial);
    if(physical(manager)!=physical(NATIVE_HOT_CONFIG.driver.manager_initial))
        return controller_reject(0x23u,0u,NATIVE_HOT_CONFIG.driver.manager_cell,manager,NATIVE_HOT_CONFIG.driver.manager_initial);
#define CONTROLLER_EXPECT(index,address,expected) do { \
    if(!read_value(NULL,(address),4u,&value)) \
        return controller_reject(0x24u,(index),(address),UINT32_MAX,(expected)); \
    if(value!=(expected)) return controller_reject(0x25u,(index),(address),value,(expected)); \
} while(0)
    const uint32_t shift=kui_vmu_native_manager_shift(NATIVE_HOT_CONFIG.driver.family);
    CONTROLLER_EXPECT(0u,manager+0xfc4u-shift,NATIVE_HOT_LIVE.tx);
    CONTROLLER_EXPECT(1u,manager+0xfc8u-shift,NATIVE_HOT_LIVE.rx);
    CONTROLLER_EXPECT(2u,manager+0x10a8u-shift,NATIVE_HOT_LIVE.tx);
    CONTROLLER_EXPECT(3u,manager+0x10acu-shift,NATIVE_HOT_LIVE.tx+KUI_NATIVE_TX_STRIDE(NATIVE_HOT_LIVE.input_count));
    if(kui_vmu_native_has_gun(NATIVE_HOT_CONFIG.driver.family))
        CONTROLLER_EXPECT(4u,NATIVE_HOT_LIVE.gun,0u);
    for(unsigned i=0;i<2u;i++) {
        uint32_t address=i?NATIVE_HOT_LIVE.timer2:NATIVE_HOT_LIVE.timer1;
        if(!read_value(NULL,address,4u,&value))
            return controller_reject(0x24u,5u+i,address,UINT32_MAX,NATIVE_HOT_CONFIG.driver.load_address);
        if(!kui_vmu_native_timer_callback_owned(&NATIVE_HOT_CONFIG.driver,value))
            return controller_reject(0x26u,5u+i,address,value,NATIVE_HOT_CONFIG.driver.load_address);
    }
    for(unsigned i=0;i<live_plan.input_count;i++)
        CONTROLLER_EXPECT(8u+i,NATIVE_HOT_LIVE.input_address[i],NATIVE_HOT_LIVE.input_value[i]);
    unsigned stopped=controller_pair.pending==NATIVE_CONTROLLER_STOPPED;
    unsigned count=stopped?KUI_VMU_NATIVE_RX_SLOTS:controller_pair.count;
    for(unsigned i=0;i<count;i++) {
        unsigned slot=i;
        if(!stopped) slot=controller_pair.bank*24u+((controller_pair.frames[i].header>>14)&3u)*6u;
        CONTROLLER_EXPECT(32u+slot,manager+0xfe8u-shift+slot*4u,NATIVE_HOT_CONFIG.runtime.rx_slots[slot]);
    }
#undef CONTROLLER_EXPECT
    return true;
}
static bool controller_context_valid(const struct kui_vmu_native_passive_frame *f,unsigned phase) {
    return controller_pair_valid() &&
        transfer_context_valid(f,controller_pair.bank,phase,controller_pair.source) &&
        controller_layout_valid();
}
static bool controller_prepare(const struct kui_vmu_native_passive_frame *f) {
#if KUI_NATIVE_METADATA_CACHE_ISOLATION
    const struct kui_vmu_native_passive_config *const cfg=native_cached_config();
#endif
    if((NATIVE_HOT_CONFIG.diagnostics!=KUI_VMU_NATIVE_DIAGNOSTICS_NORMAL &&
        NATIVE_HOT_CONFIG.diagnostics!=KUI_VMU_NATIVE_DIAGNOSTICS_PROFILE && !reader_only()) || !live_plan.ready ||
       overlay.pending || !overlay.admitted || controller_pair.pending) return false;
    controller_pair.count=controller_pair.nops=controller_pair.words=0u;
    controller_pair.source=state.source;controller_pair.parent=CONTROLLER_FRAMES;
    if(state.source==physical(NATIVE_HOT_CONFIG.tx_base)) controller_pair.bank=0u;
    else if(state.source==physical(NATIVE_HOT_CONFIG.tx_base)+KUI_NATIVE_TX_STRIDE(NATIVE_HOT_CONFIG.layout.inputs)) controller_pair.bank=1u;
    else return false;
    unsigned at=0u,ports=0u;
    while(at<CONTROLLER_WORDS) {
        uint32_t control;
        if(!read_value(NULL,(state.source+at*4u)|UINT32_C(0xa0000000),4u,&control)) fail(0x46u);
        controller_pair.snapshot[at]=control;
        if(control==UINT32_C(0x700)) {++controller_pair.nops;++at;continue;}
        unsigned words=control&255u,width=3u+words;
        if((control&~UINT32_C(0x800300ff)) || words>1u ||
           width>CONTROLLER_WORDS-at || controller_pair.count==CONTROLLER_FRAMES) return false;
        for(unsigned j=1u;j<width;j++)
            if(!read_value(NULL,(state.source+(at+j)*4u)|UINT32_C(0xa0000000),4u,
                &controller_pair.snapshot[at+j])) fail(0x46u);
        uint32_t rx=controller_pair.snapshot[at+1u],header=controller_pair.snapshot[at+2u];
        unsigned port=(control>>16)&3u,command=header&255u;
        uint32_t endpoint=UINT32_C(0x00002000)|(port<<14)|(port<<22);
        bool condition=words==1u && header==(endpoint|UINT32_C(0x01000009)) &&
            controller_pair.snapshot[at+3u]==UINT32_C(0x01000000);
        /* Empty ports are repeatedly queried by the original SDK. Retain
         * their exact INFO/ALLINFO DMA and natural attachment responses;
         * only the A controller GETCOND can authorize the virtual card's
         * presence. */
        bool query=port && !words && (command==1u || command==2u) && header==(endpoint|command);
        if((!condition && !query) || (ports&(1u<<port))) return false;
        unsigned slot=controller_pair.bank*24u+port*6u;
        uint32_t expected=NATIVE_HOT_CONFIG.runtime.rx_slots[slot];
        if(!expected || rx!=physical(expected) || !ram(rx,1024u,32u)) return false;
        controller_pair.frames[controller_pair.count].rx=rx;
        controller_pair.frames[controller_pair.count].header=header;
        if(!port) controller_pair.parent=controller_pair.count;
        ++controller_pair.count;ports|=1u<<port;at+=width;
        if(control&UINT32_C(0x80000000)) {
            if(!(ports&1u)) return false;
            controller_pair.words=at;
            if(!controller_context_valid(f,0u)) fail(0x46u);
            state.bytes=at*4u;state.descriptors=controller_pair.count;state.nops=controller_pair.nops;
            state.first_rx=controller_pair.frames[0].rx;state.rx_slots=live_plan.nonzero;
            controller_pair.pending=1u;state.pending=1u;++state.submitted;
            ++overlay.stats.prepared;return true;
        }
    }
    return false;
}
#include "vmu_native_controller_shutdown.inc"
#include "vmu_native_split_controller.inc"
static bool controller_complete(const struct kui_vmu_native_passive_frame *f) {
#if KUI_NATIVE_SPLIT_CONTROLLER_ISOLATION
    if(controller_pair.pending!=NATIVE_CONTROLLER_PREPARED)
        CONTROLLER_FAIL(1u,0u,(uint32_t)(uintptr_t)&controller_pair.pending,
            controller_pair.pending,NATIVE_CONTROLLER_PREPARED);
#endif
    if(!controller_pair.pending || controller_pair.source!=state.source ||
       !controller_pair.words || controller_pair.words>CONTROLLER_WORDS ||
       !controller_pair.count || controller_pair.count>CONTROLLER_FRAMES ||
       controller_pair.parent>=controller_pair.count ||
       controller_pair.words*4u!=state.bytes || controller_pair.count!=state.descriptors ||
       overlay.pending || !overlay.admitted || (!reader_only() && !durable_card.ready) || durable_card.faulted) {
        uint32_t bad=(!controller_pair.pending) | ((controller_pair.source!=state.source)<<1) |
            ((!controller_pair.words)<<2) | ((controller_pair.words>CONTROLLER_WORDS)<<3) |
            ((!controller_pair.count)<<4) | ((controller_pair.count>CONTROLLER_FRAMES)<<5) |
            ((controller_pair.parent>=controller_pair.count)<<6) |
            ((controller_pair.words*4u!=state.bytes)<<7) | ((controller_pair.count!=state.descriptors)<<8) |
            ((!!overlay.pending)<<9) | ((!overlay.admitted)<<10) | ((!durable_card.ready)<<11) |
            ((!!durable_card.faulted)<<12);
        CONTROLLER_FAIL(1u,0u,(uint32_t)(uintptr_t)&controller_pair,bad,0u);
    }
    /* Validate the entire immutable source and every physical response before
     * touching even the parent header. A failed fast completion is terminal;
     * it cannot enter a partly prepared full-overlay transaction. */
    for(unsigned i=0;i<controller_pair.words;i++) {
        uint32_t value,address=(state.source+i*4u)|UINT32_C(0xa0000000);
        if(!read_value(NULL,address,4u,&value))
            CONTROLLER_FAIL(2u,i,address,UINT32_MAX,controller_pair.snapshot[i]);
        if(value!=controller_pair.snapshot[i])
            CONTROLLER_FAIL(3u,i,address,value,controller_pair.snapshot[i]);
    }
    uint32_t parent_response=0u;
    bool held=false;
#if KUI_NATIVE_SESSION_CONTROLS
    uint32_t session_controls=UINT32_MAX;
#endif
    for(unsigned i=0;i<controller_pair.count;i++) {
        uint32_t response,function;uint32_t rx=controller_pair.frames[i].rx;
        unsigned port=(controller_pair.frames[i].header>>14)&3u;
        unsigned command=controller_pair.frames[i].header&255u;
        unsigned code=command==1u?5u:command==2u?6u:8u;
        unsigned words=command==1u?28u:command==2u?48u:3u;
        uint32_t address=rx|UINT32_C(0xa0000000);
        if(!read_value(NULL,address,4u,&response))
            CONTROLLER_FAIL(4u,i,address,UINT32_MAX,0u);
        if(response!=UINT32_MAX) {
            unsigned actual=response&255u;
            if(port && command!=9u && (actual==0xfcu || actual==0xfdu || actual==0xfeu)) {
                /* The same exact zero-word query errors accepted by the
                 * generic physical accessory validator carry no function.
                 * They remain untouched and cannot authorize A's overlay. */
                uint32_t expected=UINT32_C(0x00200000)|(port<<14)|(port<<22)|actual;
                if(response!=expected) CONTROLLER_FAIL(5u,i,address,response,expected);
            } else {
                uint32_t expected=(words<<24)|UINT32_C(0x00200000)|(port<<14)|(port<<22)|code;
                if((response&UINT32_C(0xffe0ffff))!=expected)
                    CONTROLLER_FAIL(6u,i,address,response,expected);
                if(!read_value(NULL,address+4u,4u,&function))
                    CONTROLLER_FAIL(7u,i,address+4u,UINT32_MAX,command==9u?UINT32_C(0x01000000):1u);
#if KUI_NATIVE_SPLIT_CONTROLLER_ISOLATION
                if(command==9u?function!=UINT32_C(0x01000000):
                   (!function || (!port && !(function&UINT32_C(0x01000000)))))
#else
                if(command==9u?function!=UINT32_C(0x01000000):!function)
#endif
                    CONTROLLER_FAIL(8u,i,address+4u,function,command==9u?UINT32_C(0x01000000):1u);
            }
        } else if(!port) CONTROLLER_FAIL(9u,i,address,response,0u);
        if(i==controller_pair.parent) {
            /* A physical device in the virtual card's slot blocks the card. */
            const uint32_t occupied=(uint32_t)KUI_VMU_NATIVE_VIRTUAL_ADDRESS<<16;
            if(!reader_only() && (response&occupied))
                CONTROLLER_FAIL(10u,i,address,response,response&~occupied);
            parent_response=response;
#if KUI_NATIVE_SESSION_CONTROLS
            if(command==9u) {
#else
#if KUI_TOY_TEST_BUILD
            if((kui_vmu_native_caller_level_server(NATIVE_HOT_CONFIG.driver.family)
#if KUI_NATIVE_TOY_CACHE_CAPTURE || KUI_NATIVE_TOY_MOVIE_CAPTURE
                || reader_only()
#endif
               ) && command==9u) {
#else
            if(kui_vmu_native_caller_level_server(NATIVE_HOT_CONFIG.driver.family) && command==9u) {
#endif
#endif
                uint32_t controls;
                if(!read_value(NULL,address+8u,4u,&controls))
                    CONTROLLER_FAIL(12u,i,address+8u,UINT32_MAX,0u);
                held=held_report_gesture(controls);
#if KUI_NATIVE_SESSION_CONTROLS
                session_controls=controls;
#endif
            }
        }
        if(!i) state.first_response=response;
        state.last_response=response;
    }
    if(!controller_context_valid(f,1u)) {
        if(!controller_shutdown_valid(f)) fail(0x47u);
        /* The stopped SDK owns no publishable DMA. Retire only our capture;
         * the unchanged assembly still forwards its original consumer. */
        controller_pair.pending=NATIVE_CONTROLLER_STOPPED;state.pending=0u;++state.completed;
        return false;
    }
#if !KUI_TOY_SUITE_MODE
    held_report=held?held_report+1u:0u;
    if(held_report>=HELD_REPORT_FRAMES) {
#if KUI_NATIVE_SESSION_CONTROLS
        session.exit_pending=1u;
#else
        fail(0x4fu);
#endif
    }
#endif
    uint8_t *parent=readonly_rx(controller_pair.frames[controller_pair.parent].rx,1024u);
    if(!parent) CONTROLLER_FAIL(11u,controller_pair.parent,
        controller_pair.frames[controller_pair.parent].rx,0u,1024u);
#if !KUI_NATIVE_READER_ONLY_ISOLATION
    if(!reader_only()) {
        ((volatile uint8_t *)parent)[2]=(uint8_t)((parent_response>>16)|KUI_VMU_NATIVE_VIRTUAL_ADDRESS);
        ++overlay.stats.advertisements;
    }
#else
    /* Keep the proved controller completion and its reader TICK, while the
     * physical response retains its original attachment byte. */
    (void)parent_response;
#endif
    ++overlay.stats.completed;
    controller_pair.pending=0u;state.pending=0u;++state.completed;state.error=0u;
#if KUI_TOY_SUITE_MODE
    toy_suite_finish_gesture(held);
#endif
#if KUI_SMASH_NATIVE_CHILD && !KUI_SMASH_NATIVE_MENU
    smash_vmu_probe_complete();
#endif
    state.proof=durable_card.commits!=0u;
#if KUI_NATIVE_SESSION_CONTROLS
    native_session_controller_complete(session_controls);
#endif
    return true;
}
#undef CONTROLLER_FAIL
#undef controller_reject
#endif
void kui_vmu_native_passive_submit(const struct kui_vmu_native_passive_frame *f) {
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
    if(controller_pair.pending==NATIVE_CONTROLLER_STOPPED && controller_suspended(f,0u)) return;
#endif
#if KUI_NATIVE_METADATA_CACHE_ISOLATION
    const struct kui_vmu_native_passive_config *const cfg=native_cached_config();
#endif
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
    kui_vmu_native_trace_point(0x10u,f,state.submitted,state.completed);
    struct kui_vmu_native_profile_span span;
    if((!KUI_NATIVE_E1_WAIT_CAPTURE && !KUI_NATIVE_METADATA_CACHE_ISOLATION && !KUI_NATIVE_SPLIT_CONTROLLER_ISOLATION && NATIVE_HOT_CONFIG.diagnostics==KUI_VMU_NATIVE_DIAGNOSTICS_PROFILE))
        diagnostic_pair_begin(&span,f,KUI_VMU_NATIVE_PROFILE_SUBMIT);
#endif
#if KUI_VMU_NATIVE_READONLY_PROBE || KUI_VMU_NATIVE_PERSISTENT_PROBE
    if(!state.armed || state.pending || state.submitted!=state.completed || !f || !stack_valid()) fail(1u);
#if !KUI_NATIVE_SPLIT_CONTROLLER_GENERAL
    if(state.submitted>=PAIR_LIMIT) fail(20u);
#endif
#else
    if(!state.armed || state.pending || state.submitted || !f || !stack_valid()) fail(1u);
#endif
    state.submit_sr=f->sr;
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
    if(!installed_hooks_valid()) fail(0x45u);
#endif
    if(!ram(MANAGER_REGISTER(f),4u,4u) || physical(MANAGER_REGISTER(f))!=physical(NATIVE_HOT_CONFIG.driver.manager_cell) ||
       kui_vmu_native_start_value(f,NATIVE_HOT_CONFIG.driver.family)!=1u) fail(2u);
    if(!poll_lease_valid()) fail(3u);
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
    if(kui_vmu_native_passive_resume!=NATIVE_HOT_CONFIG.driver.resume) {
        (void)failure_witness(UINT32_C(0x50004),(uint32_t)(uintptr_t)&kui_vmu_native_passive_resume,
            kui_vmu_native_passive_resume,NATIVE_HOT_CONFIG.driver.resume);fail(3u);
    }
    if(kui_vmu_native_passive_consumer!=NATIVE_HOT_CONFIG.driver.consumer) {
        (void)failure_witness(UINT32_C(0x50005),(uint32_t)(uintptr_t)&kui_vmu_native_passive_consumer,
            kui_vmu_native_passive_consumer,NATIVE_HOT_CONFIG.driver.consumer);fail(3u);
    }
#else
    if(kui_vmu_native_passive_resume!=NATIVE_HOT_CONFIG.driver.resume ||
       kui_vmu_native_passive_consumer!=NATIVE_HOT_CONFIG.driver.consumer) fail(3u);
#endif
#if !KUI_VMU_NATIVE_PERSISTENT_PROBE
    if(!bind_runtime(&config.runtime)) fail(14u);
#endif
    uint32_t source;
    if(!read_value(NULL,UINT32_C(0xa05f6c04),4u,&source) || source!=physical(source) ||
       !ram(source,KUI_NATIVE_TX_STRIDE(config.layout.inputs),32u)) fail(4u);
    state.source=source;
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
    /* Finish may land between completed transfers, so no canceled capture
     * exists to mark the paused lifecycle. Only this warm slow fallback can
     * nominate it; all stopped-owner proofs precede any overlay or storage. */
    if(live_plan.ready && controller_pair.pending==NATIVE_CONTROLLER_IDLE &&
       !overlay.pending && state.submitted==state.completed) {
        uint32_t enabled;
        if(!controller_shutdown_mmio_read(1u,&enabled)) fail(0x46u);
        if(!enabled) {
            controller_pair.pending=NATIVE_CONTROLLER_STOPPED;
            if(controller_suspended(f,0u)) return;
        }
    }
    if(controller_prepare(f)) {
        if((!KUI_NATIVE_E1_WAIT_CAPTURE && !KUI_NATIVE_METADATA_CACHE_ISOLATION && !KUI_NATIVE_SPLIT_CONTROLLER_ISOLATION && NATIVE_HOT_CONFIG.diagnostics==KUI_VMU_NATIVE_DIAGNOSTICS_PROFILE)) {
            ++diagnostic.fast_submit;diagnostic_end(KUI_VMU_NATIVE_PROFILE_SUBMIT,&span);
        }
        kui_vmu_native_trace_point(0x1fu,f,state.submitted,state.completed);
        return;
    }
#endif
    struct kui_vmu_native_runtime_snapshot snapshot;
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
    if(!live_boundary(f,0u,state.source,12u,&snapshot)) fail(5u);
    kui_vmu_native_trace_point(0x11u,f,state.submitted,state.completed);
#else
    if(!boundary(f,0u,12u,&snapshot)) fail(5u);
#endif
    if(!chain(snapshot.bank,false)) fail(6u);
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
    if(reader_only()) {
        /* Hardware receives the exact original SDK list, including a real
         * A2 if present. No overlay preparation, filtered list or RX store. */
        if(!transfer_context_valid(f,snapshot.bank,0u,state.source)) fail(0x40u);
        state.rx_slots=snapshot.rx_slots_nonzero;state.pending=1u;++state.submitted;
        return;
    }
#endif
#if KUI_VMU_NATIVE_READONLY_PROBE || KUI_VMU_NATIVE_PERSISTENT_PROBE
#if KUI_TOY_CDDA_SLIM
    /* Not reached: reader_only() returned above. The refusal's own value. */
    int prepared=KUI_VMU_OVERLAY_STATE;
#else
    int prepared=kui_vmu_readonly_overlay_prepare(&overlay,overlay_frames,state.descriptors,
        state.source,state.bytes,physical(NATIVE_HOT_CONFIG.lease.payload)-32u,NATIVE_HOT_CONFIG.lease.lease_bytes+32u);
#endif
    state.overlay_result=(uint32_t)prepared;if(prepared) fail(21u);
#endif
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
    /* Both builders touch private RAM only; the admission callback is the
     * reviewed durable metadata whitelist. No game/SD call intervenes between
     * the full submission proof above and the final MDST-context witness. */
    uint32_t target=issued_physical();
    if(!target) {
        state.runtime_result=UINT32_C(0x30001);
        state.fault_at=(uint32_t)(uintptr_t)issued_chain;state.fault_value=0u;
        state.fault_expect=NATIVE_HOT_CONFIG.lease.payload;fail(0x40u);
    }
    int built=kui_vmu_volatile_chain_build_address(&issued_plan,chain_frames,state.descriptors,
        state.source,state.bytes,issued_chain,sizeof(issued_chain),target,KUI_VMU_NATIVE_VIRTUAL_ADDRESS);
    if(built) {
        state.runtime_result=UINT32_C(0x30002);state.fault_at=state.source;
        state.fault_value=(uint32_t)built;state.fault_expect=0u;fail(0x40u);
    }
    int verified=kui_vmu_volatile_chain_verify(&issued_plan,issued_chain,sizeof(issued_chain));
    if(verified) {
        state.runtime_result=UINT32_C(0x30003);state.fault_at=target;
        state.fault_value=(uint32_t)verified;state.fault_expect=0u;fail(0x40u);
    }
    if(!transfer_context_valid(f,snapshot.bank,0u,state.source)) fail(0x40u);
    kui_vmu_native_trace_point(0x12u,f,state.submitted,state.completed);
    if(NATIVE_HOT_CONFIG.diagnostics!=KUI_VMU_NATIVE_DIAGNOSTICS_RAW_CHAIN) write_mdstar(target);
    if(!transfer_context_valid(f,snapshot.bank,0u,
       NATIVE_HOT_CONFIG.diagnostics==KUI_VMU_NATIVE_DIAGNOSTICS_RAW_CHAIN?state.source:target)) fail(0x41u);
#else
    if(!boundary(f,0u,state.bytes,&snapshot) || !lease_valid() || !stack_valid()) fail(7u);
#endif
    state.rx_slots=snapshot.rx_slots_nonzero;state.pending=1u;
#if KUI_VMU_NATIVE_READONLY_PROBE || KUI_VMU_NATIVE_PERSISTENT_PROBE
    ++state.submitted;
#else
    state.submitted=1u;
#endif
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
    if((!KUI_NATIVE_E1_WAIT_CAPTURE && !KUI_NATIVE_METADATA_CACHE_ISOLATION && !KUI_NATIVE_SPLIT_CONTROLLER_ISOLATION && NATIVE_HOT_CONFIG.diagnostics==KUI_VMU_NATIVE_DIAGNOSTICS_PROFILE)) {
        ++diagnostic.full_submit;diagnostic_end(KUI_VMU_NATIVE_PROFILE_SUBMIT,&span);
    }
    kui_vmu_native_trace_point(0x1fu,f,state.submitted,state.completed);
#endif
}
void kui_vmu_native_passive_complete(const struct kui_vmu_native_passive_frame *f) {
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
    if(controller_pair.pending==NATIVE_CONTROLLER_STOPPED && controller_suspended(f,1u)) return;
#endif
#if KUI_NATIVE_METADATA_CACHE_ISOLATION
    const struct kui_vmu_native_passive_config *const cfg=native_cached_config();
#endif
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
    kui_vmu_native_trace_point(0x20u,f,state.submitted,state.completed);
    struct kui_vmu_native_profile_span span;
    if((!KUI_NATIVE_E1_WAIT_CAPTURE && !KUI_NATIVE_METADATA_CACHE_ISOLATION && !KUI_NATIVE_SPLIT_CONTROLLER_ISOLATION && NATIVE_HOT_CONFIG.diagnostics==KUI_VMU_NATIVE_DIAGNOSTICS_PROFILE))
        diagnostic_pair_begin(&span,f,KUI_VMU_NATIVE_PROFILE_COMPLETE);
#endif
#if KUI_VMU_NATIVE_READONLY_PROBE || KUI_VMU_NATIVE_PERSISTENT_PROBE
    if(!state.armed || !state.pending || state.submitted!=state.completed+1u || !f || !stack_valid()) fail(8u);
#else
    if(!state.armed || !state.pending || state.submitted!=1u || state.completed || !f || !stack_valid()) fail(8u);
#endif
    state.complete_sr=f->sr;
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
    state.frame_address=(uint32_t)(uintptr_t)f;state.frame_pr=f->pr;state.frame_sr=f->sr;
    if(!installed_hooks_valid()) fail(0x45u);
#endif
    if(!poll_lease_valid()) fail(9u);
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
#if KUI_NATIVE_SPLIT_CONTROLLER_ISOLATION
    if(controller_pair.pending==NATIVE_CONTROLLER_CAPTURED) split_controller_prepare_complete(f);
    else if(controller_pair.pending!=NATIVE_CONTROLLER_IDLE &&
            controller_pair.pending!=NATIVE_CONTROLLER_PREPARED) fail(0x47u);
#endif
    if(controller_pair.pending) {
        if(!controller_complete(f)) return;
#if KUI_NATIVE_COOP_PUMP
        /* Early main-unit INFO/ALLINFO previously took full overlay completion,
         * which never runs a prefetch TICK. Their new split eligibility must
         * not add optional masked PIO/CRC windows during discovery/polling.
         * Keep the early GETCOND opportunities and other drivers' established
         * scheduling. The private parent/header survives completion intact. */
        if(!kui_vmu_native_caller_level_server(NATIVE_HOT_CONFIG.driver.family) ||
           (controller_pair.frames[controller_pair.parent].header&255u)==9u)
            reader_cooperative_service();
#endif
#if KUI_TOY_CDDA_SURVEY
        /* Test 84 (SURVEY): the sound chip's survey after the reader's
         * service, under the same rule for the early SDK's drivers. */
        if(!kui_vmu_native_caller_level_server(NATIVE_HOT_CONFIG.driver.family) ||
           (controller_pair.frames[controller_pair.parent].header&255u)==9u)
            kui_toy_cdda_survey_heartbeat();
#endif
#if KUI_TOY_CDDA_CARD
        /* Test 85 (CARD): then the audio's consumer, under the same rule: it
         * asks the auxiliary for the play's sectors (src/loader/toy_cdda_card.c). */
        if(!kui_vmu_native_caller_level_server(NATIVE_HOT_CONFIG.driver.family) ||
           (controller_pair.frames[controller_pair.parent].header&255u)==9u)
            kui_toy_cdda_consumer_heartbeat();
#endif
#if KUI_NATIVE_E1_WAIT_CAPTURE
        native_wait_capture_observe(f);
#endif
        if((!KUI_NATIVE_E1_WAIT_CAPTURE && !KUI_NATIVE_METADATA_CACHE_ISOLATION && !KUI_NATIVE_SPLIT_CONTROLLER_ISOLATION && NATIVE_HOT_CONFIG.diagnostics==KUI_VMU_NATIVE_DIAGNOSTICS_PROFILE))
            diagnostic_complete(&span,diagnostic_fast_gesture(),true);
        kui_vmu_native_trace_point(0x2fu,f,state.submitted,state.completed);
        return;
    }
#endif
#if !KUI_VMU_NATIVE_PERSISTENT_PROBE
    struct kui_vmu_native_runtime_config rebound=NATIVE_HOT_CONFIG.runtime;
    if(!bind_runtime(&rebound) ||
       memcmp(&rebound,&NATIVE_HOT_CONFIG.runtime,sizeof(rebound))) fail(15u);
#endif
    struct kui_vmu_native_runtime_snapshot snapshot;
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
    if(reader_only()) {
        if(!live_boundary(f,1u,state.source,state.bytes,&snapshot) ||
           !chain(snapshot.bank,true) || !stack_valid() ||
           kui_vmu_native_passive_consumer!=NATIVE_HOT_CONFIG.driver.consumer) fail(0x42u);
        completion_frame=*f;
        if(!persistent_context_guard()) fail(0x43u);
#if defined(KUI_TOY_SURVEY_MIXED_PAD) && KUI_TOY_SURVEY_MIXED_PAD
        int pad_sample=-1;
#endif
        for(unsigned i=0u;i<state.descriptors;i++) {
            uint32_t response;
            /* Original hardware and the SDK own these opaque responses.
             * The complete request/RX-slot proof above limits our reads;
             * no reply content grants a virtual store, backend call or TICK. */
            if(!read_value(NULL,receivers[i]|UINT32_C(0xa0000000),4u,&response)) fail(0x44u);
#if defined(KUI_TOY_SURVEY_MIXED_PAD) && KUI_TOY_SURVEY_MIXED_PAD
            /* chain() already proved exact RX slots, unique per batch, and
             * compared the entire chain with its pre-DMA capture. Observe
             * only the port A controller condition in a mixed physical batch.
             * Missing/invalid pad replies break the hold; accessory-only
             * traffic is not a pad sample. All RX buffers stay game-owned. */
            if(chain_frames[i].header==UINT32_C(0x01002009) &&
               chain_frames[i].payload0==UINT32_C(0x01000000)) {
                uint32_t function,controls;
                uint32_t address=receivers[i]|UINT32_C(0xa0000000);
                pad_sample=(response&UINT32_C(0xffe0ffff))==UINT32_C(0x03200008) &&
                    read_value(NULL,address+4u,4u,&function) && function==UINT32_C(0x01000000) &&
                    read_value(NULL,address+8u,4u,&controls) && held_report_gesture(controls);
            }
#endif
            if(!i) state.first_response=response;
            state.last_response=response;
        }
        if(!persistent_context_guard()) fail(0x43u);
        state.pending=0u;++state.completed;state.error=state.proof=0u;
#if defined(KUI_TOY_SURVEY_MIXED_PAD) && KUI_TOY_SURVEY_MIXED_PAD
        if(pad_sample>=0) toy_suite_finish_gesture(pad_sample!=0);
#if KUI_TOY_CDDA_SURVEY
        /* Test 84 (SURVEY): after the gesture's sample of a batch with the
         * controller, the sound chip's survey. */
        if(pad_sample>=0) kui_toy_cdda_survey_heartbeat();
#endif
#if KUI_TOY_CDDA_CARD
        /* Test 85 (CARD): and the audio's consumer behind it. */
        if(pad_sample>=0) kui_toy_cdda_consumer_heartbeat();
#endif
#endif
        return;
    }
    if(issued_plan.source_physical!=state.source || issued_plan.source_bytes!=state.bytes ||
       issued_plan.frame_count!=state.descriptors || issued_plan.output_physical!=issued_physical() ||
       kui_vmu_volatile_chain_verify(&issued_plan,issued_chain,sizeof(issued_chain)) ||
       !(NATIVE_HOT_CONFIG.diagnostics==KUI_VMU_NATIVE_DIAGNOSTICS_RAW_CHAIN?
          live_boundary(f,1u,state.source,state.bytes,&snapshot):filtered_boundary(f,&snapshot)) ||
       !chain(snapshot.bank,true) ||
       !stack_valid() ||
       kui_vmu_native_passive_consumer!=NATIVE_HOT_CONFIG.driver.consumer) fail(0x42u);
    /* Hardware is idle, software-triggered and owns exactly our immutable
     * physical-only chain. Restore MDSTAR before any SD callback or RX store. */
    kui_vmu_native_trace_point(0x21u,f,state.submitted,state.completed);
    if(NATIVE_HOT_CONFIG.diagnostics!=KUI_VMU_NATIVE_DIAGNOSTICS_RAW_CHAIN) write_mdstar(state.source);
    completion_frame=*f;
    if(!persistent_context_guard()) fail(0x43u);
    kui_vmu_native_trace_point(0x22u,f,state.submitted,state.completed);
#else
    if(!boundary(f,1u,state.bytes,&snapshot)) fail(10u);
    if(!chain(snapshot.bank,true) || !lease_valid() || !stack_valid()) fail(11u);
#endif
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
    bool capture_gesture=false,held=false;
#if KUI_NATIVE_SESSION_CONTROLS
    uint32_t session_controls=UINT32_MAX;
#endif
#endif
    for(unsigned i=0;i<state.descriptors;i++) {
        uint32_t response;
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
        if(((chain_frames[i].header>>8)&255u)==KUI_VMU_NATIVE_VIRTUAL_ADDRESS) continue;
#endif
        if(!read_value(NULL,receivers[i]|UINT32_C(0xa0000000),4u,&response)) fail(12u);
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
        if(!physical_response_valid(i,response)) fail(0x44u);
        if(((chain_frames[i].header>>8)&255u)==32u && (chain_frames[i].header&255u)==9u &&
           (response&255u)==8u) {
            /* Like every completion read, mandatory and before publication. */
            uint32_t controls;
            if(!read_value(NULL,(receivers[i]+8u)|UINT32_C(0xa0000000),4u,&controls)) fail(12u);
            held=held_report_gesture(controls);
#if KUI_NATIVE_SESSION_CONTROLS
            session_controls=controls;
#endif
        }
        if((!KUI_NATIVE_E1_WAIT_CAPTURE && !KUI_NATIVE_METADATA_CACHE_ISOLATION && !KUI_NATIVE_SPLIT_CONTROLLER_ISOLATION && NATIVE_HOT_CONFIG.diagnostics==KUI_VMU_NATIVE_DIAGNOSTICS_PROFILE) && ((chain_frames[i].header>>8)&255u)==32u &&
           (chain_frames[i].header&255u)==9u) {
            uint32_t controls;
            if(!read_value(NULL,(receivers[i]+8u)|UINT32_C(0xa0000000),4u,&controls)) fail(12u);
            /* KOS Maple raw condition: active-low buttons then right/left
             * trigger bytes. B is bit1; no cooked host-stub masks. This
             * gesture avoids pausing the game or requesting its reset. */
            capture_gesture=diagnostic_gesture(controls);
        }
#endif
        if(!i) state.first_response=response;
        state.last_response=response;
    }
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
    held_report=held?held_report+1u:0u;
    if(held_report>=HELD_REPORT_FRAMES) {
#if KUI_NATIVE_SESSION_CONTROLS
        session.exit_pending=1u;
#else
        fail(0x4fu);
#endif
    }
#endif
#if !KUI_VMU_NATIVE_PERSISTENT_PROBE
    if(!boundary(f,1u,state.bytes,&snapshot)) fail(13u);
#endif
#if KUI_VMU_NATIVE_READONLY_PROBE || KUI_VMU_NATIVE_PERSISTENT_PROBE
    /* No consumer can run until this function returns. Revalidate immediately
     * before the overlay's all-or-nothing publication to the proved P2 slots. */
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
    if(!persistent_context_guard()) fail(0x43u);
#else
    if(!lease_valid() || !stack_valid() ||
       kui_vmu_native_passive_consumer!=NATIVE_HOT_CONFIG.driver.consumer) fail(22u);
#endif
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
    kui_vmu_native_trace_point(0x23u,f,state.submitted,state.completed);
#if KUI_TOY_CDDA_SLIM
    /* Not reached: reader_only() returned above. The refusal's own value. */
    int published=KUI_VMU_OVERLAY_STATE;
#else
    int published=(KUI_NATIVE_READER_ONLY_ISOLATION ||
                  NATIVE_HOT_CONFIG.diagnostics==KUI_VMU_NATIVE_DIAGNOSTICS_HOOKS_ONLY ||
                  NATIVE_HOT_CONFIG.diagnostics==KUI_VMU_NATIVE_DIAGNOSTICS_RAW_CHAIN)?
        kui_vmu_readonly_overlay_complete_absent(&overlay):kui_vmu_readonly_overlay_complete(&overlay);
#endif
#else
    int published=kui_vmu_readonly_overlay_complete(&overlay);
#endif
    state.overlay_result=(uint32_t)published;if(published) fail(23u);
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
    if(durable_card.faulted || !persistent_context_guard()) fail(24u);
#else
    if(card.faulted || card.commit_attempts || !lease_valid() || !stack_valid() ||
       kui_vmu_native_passive_consumer!=NATIVE_HOT_CONFIG.driver.consumer ||
       !boundary(f,1u,state.bytes,&snapshot)) fail(24u);
#endif
    state.pending=0u;++state.completed;state.error=0u;
#if KUI_SMASH_NATIVE_CHILD && !KUI_SMASH_NATIVE_MENU
    smash_vmu_probe_complete();
#endif
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
    /* A durable commit remains visible to the game. Power-off/reboot readback
     * is a hardware test, never inferred from this in-session counter. */
    state.proof=durable_card.commits!=0u;
#if KUI_NATIVE_SESSION_CONTROLS
    native_session_controller_complete(session_controls);
#endif
    kui_vmu_native_trace_point(0x2fu,f,state.submitted,state.completed);
    if((!KUI_NATIVE_E1_WAIT_CAPTURE && !KUI_NATIVE_METADATA_CACHE_ISOLATION && !KUI_NATIVE_SPLIT_CONTROLLER_ISOLATION && NATIVE_HOT_CONFIG.diagnostics==KUI_VMU_NATIVE_DIAGNOSTICS_PROFILE))
        diagnostic_complete(&span,capture_gesture,false);
#else
    if((overlay.stats.devinfo || overlay.stats.allinfo) && overlay.stats.media && overlay.stats.reads) {
        state.proof=1u;report();
    }
#endif
    return;
#else
    state.pending=0u;state.completed=1u;state.error=0u;report();
#endif
}

#if KUI_SMASH_NATIVE_MENU
/* A menu return grants no additional VMU/SDK ownership. The pre-GIN caller
 * enters through the worker's private-stack gateway and never resumes the
 * old image after success. Completed SYNC replies are already durable; an
 * accepted but unfinished write must remain live for its original sender.
 * There is deliberately no store checkpoint, I/O, reset or free here. */
int kui_smash_native_return_preflight(void) {
    if((current_sr()&UINT32_C(0x100000f0))!=UINT32_C(0x100000f0) ||
       !state.armed || state.error || !overlay.admitted ||
       !durable_card.ready || durable_card.self!=&durable_card || durable_card.faulted)
        return -1;
    if((state.pending | controller_pair.pending | overlay.pending | durable_card.handling |
        durable_card.inflight | durable_card.protocol.active) || state.submitted!=state.completed)
        return 0;
    return 1;
}
int kui_smash_native_return_retire(void) {
    int ready=kui_smash_native_return_preflight();
    if(ready!=1)return ready;
    uint32_t dma;
    if(durable_card.store.io.context ||
       !read_value(NULL,UINT32_C(0xa05f6c18),4u,&dma))return -1;
    if(dma&1u)return 0;
    if(!lease_valid() || !stack_valid() || !installed_hooks_valid() ||
       kui_vmu_native_passive_consumer!=config.driver.consumer ||
       !read_value(NULL,UINT32_C(0xa05f6c18),4u,&dma))return -1;
    if(dma&1u)return 0;
    /* Disable both entry authority and reply publication. Keep the backend
     * and its current CRCs untouched: only a fresh cold stage may recover,
     * checkpoint and bind the next independent worker to the shared card. */
    state.armed=0u;overlay.admitted=0u;
    __asm__ volatile("":::"memory");
    return 1;
}
#endif
