/* SPDX-License-Identifier: GPL-3.0-only */
/* Isolated native allocator adapter and separately enabled worker probes. */
#if !KUI_VMU_NATIVE_HEAP_PROBE || KUI_VMU_READONLY_PROOF != 0
#error Native heap adapter requires its isolated native build
#endif
#include "kui/vmu_native_mode.h"
#include "kui/stage_live_limit.h"
#include "kui/vmu_native_background.h"
#include "kui/native_session.h"
#if KUI_SMASH_PHASE_DIAGNOSTIC
#include "kui/smash_phase_trace.h"
#include "kui/smash_phase_video.h"
#include "retail_display.h"
static void smash_phase_stage_display(struct retail_display_state *) __attribute__((noipa));
static void smash_phase_stage_begin(void) __attribute__((noipa));
#if KUI_SMASH_PHASE_TEXT
static void smash_phase_stage_text_write(void) __attribute__((noipa));
#else
static void smash_phase_stage_report(void) __attribute__((noipa,noreturn));
#endif
void kui_smash_phase_stage_mark(uint32_t);
static uint32_t smash_phase_io[6]; /* logical, single, runs, blocks, writes, syncs */
#endif
#if KUI_SMASH_NATIVE_MENU
#include "kui/smash_menu_return_loader.h"
#endif
#if KUI_NATIVE_SESSION_CONTROLS
#if !KUI_NATIVE_DUAL_READERS || !KUI_NATIVE_GENERAL_LEAN_LAYOUT || !KUI_NATIVE_READAHEAD || \
    !KUI_VMU_NATIVE_PERSISTENT_PROBE || KUI_NATIVE_BACKGROUND_COMPACT || KUI_NATIVE_PHYSICAL_DISC
#error "Session stage requires the dedicated General native background module"
#endif
/* The GUI patches exactly this fixed, pointer-free stage object. The worker
 * consumes it during arm and retains only owned decoded state. The ordinary
 * compact module does not contain a session descriptor. */
/* Assembly owns the bytes so the compiler cannot fold the GUI-patched
 * fields back to the blank initializer. */
__asm__(".section .rodata.native_session,\"a\"\n.balign 32\n"
    ".global __native_session_descriptor\n"
    ".type __native_session_descriptor,@object\n"
    "__native_session_descriptor:\n.ascii \"KUISES01\"\n.long 1,18432\n.zero 18416\n"
    ".size __native_session_descriptor,18432\n.previous\n");
extern const uint8_t kui_native_session_descriptor[KUI_NATIVE_SESSION_WIRE_BYTES]
    __asm__("__native_session_descriptor");
#endif
#if KUI_NATIVE_BACKGROUND_COMPACT && \
    (!KUI_NATIVE_READAHEAD || !KUI_NATIVE_SPLIT_CONTROLLER_ISOLATION || \
     !KUI_NATIVE_SPLIT_CONTROLLER_GENERAL || !KUI_VMU_NATIVE_CACHED_CODE || \
     !KUI_VMU_NATIVE_PERSISTENT_PROBE || !KUI_VMU_NATIVE_BACKGROUND)
#error "Compact Background stage requires its complete persistent General reader profile"
#endif
#include "kui/vmu_native_startup_stack.h"
#include "kui/vmu_native_toggle.h"
#if defined(KUI_TOY_EXP_LEASE) && KUI_TOY_EXP_LEASE
#if !KUI_TOY_CART_LEASE || !KUI_NATIVE_DIRECT_TAIL
#error "Expendable needs the small layout and direct tail proof"
#endif
#include "kui/native_exp_lease.h"
#elif KUI_TOY_CART_LEASE
#include "kui/native_cart_lease.h"
#endif
__asm__(".global __kui_native_owner_stack_ip_stage\n"
        ".set __kui_native_owner_stack_ip_stage,1\n");
_Static_assert(KUI_VMU_NATIVE_OWNER_STACK_LOW-52u>
    (KUI_RETAIL_LOW_HOOK_STACK&UINT32_C(0x1fffffff))+32u,
    "Native inherited owner frame must clear retained reader/private stack");
#if KUI_NATIVE_TOP_STACK
/* docs/cdda-unreal-stack.md: the CD music reader also admits a caller's
 * stack at the top of RAM (the SCI low reader's hook, both installers and
 * the put-back). */
#if !KUI_STAGE_HOOK_PUTBACK
#error "The top stack window belongs to the CD music reader's stage (TOY_HOOK_PUTBACK=1)"
#endif
#include "kui/native_top_stack.h"
__asm__(".global __kui_native_owner_stack_top_stage\n"
        ".set __kui_native_owner_stack_top_stage,1\n");
_Static_assert(KUI_VMU_NATIVE_TOP_STACK_LOW-52u>=(KUI_RETAIL_STAGE_STACK&UINT32_C(0x1fffffff)) &&
    KUI_RETAIL_STAGE_MEMORY_END<=KUI_RETAIL_STAGE_STACK &&
    KUI_NATIVE_TOP_STACK_POOL_END<=KUI_VMU_NATIVE_TOP_STACK_LOW-52u &&
    KUI_VMU_NATIVE_TOP_STACK_HIGH==(KUI_RETAIL_RAM_END&UINT32_C(0x1fffffff)),
    "The top window's save frame must stay above the relay stack, the stage and the pool");
#endif
#if KUI_VMU_NATIVE_CACHE_PROBE
__asm__(".section .rodata.native_runtime_mode,\"a\"\n.balign 4\n"
    ".global __native_runtime_mode_start\n"
    ".type __native_runtime_mode_start,@object\n"
    "__native_runtime_mode_start:\n.ascii \"KUINVM01\"\n.long 1,32,0\n.zero 12\n"
    ".size __native_runtime_mode_start,32\n"
    ".global __native_runtime_mode_end\n__native_runtime_mode_end:\n.previous\n");
extern const uint8_t native_runtime_mode_wire[] __asm__("__native_runtime_mode_start");
static uint32_t native_runtime_mode(void) __attribute__((noipa));
#else
static uint32_t native_runtime_mode(void) {return KUI_VMU_NATIVE_MODE_NORMAL;}
#endif
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
#include "retail_storage.h"
static enum kui_loader_sd_result native_persist_storage_init(struct kui_retail_storage *,uint32_t) __attribute__((noipa));
#define kui_retail_storage_init native_persist_storage_init
#endif
#if KUI_NATIVE_TOY_MOVIE_CAPTURE
static void toy_movie_scan(void);
#endif
#if defined(KUI_TOY_WIRE_SAVE) && KUI_TOY_WIRE_SAVE
/* The stage's stop screen asks this (toy_survey_stage.inc). */
static bool toy_survey_wrote;
#endif
#define kui_retail_stage_relay kui_native_heap_base_relay
#include "retail_stage.c"
#undef kui_retail_stage_relay
#if KUI_STAGE_VIVA_STACK && !(KUI_VMU_NATIVE_CACHE_PROBE && defined(KUI_NATIVE_VIVA_START) && KUI_NATIVE_VIVA_START)
#error "Viva's top stack needs the replayed record's check (docs/cdda-viva-stack-spec.md 4.1)"
#endif
#if KUI_NATIVE_TOY_MOVIE_CAPTURE
#include "toy_movie_iso_stage.inc"
#endif
#if KUI_TOY_SUITE_MODE && !KUI_TOY_WIRE_VMU
#if defined(KUI_TOY_WIRE_SAVE) && KUI_TOY_WIRE_SAVE
#include "toy_survey_stage.inc"
#endif
#include "toy_suite_report_stage.inc"
#endif
#if KUI_NATIVE_VMU_ONLY
__asm__(".global __kui_native_vmu_sci_rx_policy_stage\n"
        ".set __kui_native_vmu_sci_rx_policy_stage," KUI_NATIVE_VMU_SCI_RX_POLICY_TEXT "\n");
#endif
#if KUI_NATIVE_SPLIT_CONTROLLER_GENERAL && KUI_NATIVE_GENERAL_LEAN_LAYOUT
__asm__(".global __kui_native_general_lean_stage_layout\n"
        ".set __kui_native_general_lean_stage_layout,1\n");
#if KUI_NATIVE_READAHEAD
__asm__(".global __kui_native_vmu_toggle_stage\n"
        ".set __kui_native_vmu_toggle_stage,1\n");
const struct kui_vmu_native_toggle_capability kui_vmu_native_toggle_capability
    __attribute__((used,section(".rodata.vmu_native_toggle")))={
    KUI_VMU_NATIVE_TOGGLE_MAGIC0,KUI_VMU_NATIVE_TOGGLE_MAGIC1,1u,32u,7u,
    KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES,UINT32_C(0x30000),1u};
#endif
#endif
#if KUI_NATIVE_STANDARD_VMU_ISOLATION || KUI_NATIVE_READER_ONLY_ISOLATION || KUI_NATIVE_METADATA_CACHE_ISOLATION || KUI_NATIVE_SPLIT_CONTROLLER_ISOLATION
#if KUI_NATIVE_VMU_ONLY_FULL_SUBMIT
__asm__(".global __kui_native_vmu_only_full_submit_stage\n"
        ".set __kui_native_vmu_only_full_submit_stage,1\n");
#endif
#if KUI_NATIVE_VMU_LITE
__asm__(".global __kui_native_vmu_only_transport_stage\n"
        ".set __kui_native_vmu_only_transport_stage," KUI_VMU_ONLY_TRANSPORT_TEXT "\n");
_Static_assert(KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES==UINT32_C(0x12000),
    "VMU-lite allocation contains exactly its worker and stack");
__asm__(".global __kui_native_vmu_only_stage\n"
        ".set __kui_native_vmu_only_stage,1\n"
        ".global __kui_native_vmu_lite_stage\n"
        ".set __kui_native_vmu_lite_stage,1\n"
        ".global __kui_native_isolation_lease_bytes\n"
        ".set __kui_native_isolation_lease_bytes,0x12000\n");
#elif KUI_NATIVE_VMU_ONLY
__asm__(".global __kui_native_vmu_only_transport_stage\n"
        ".set __kui_native_vmu_only_transport_stage," KUI_VMU_ONLY_TRANSPORT_TEXT "\n");
_Static_assert(KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES==UINT32_C(0x1c000),
    "VMU-only allocation contains exactly its worker and stack");
__asm__(".global __kui_native_vmu_only_stage\n"
        ".set __kui_native_vmu_only_stage,1\n"
        ".global __kui_native_isolation_lease_bytes\n"
        ".set __kui_native_isolation_lease_bytes,0x1c000\n");
#elif KUI_NATIVE_BACKGROUND_COMPACT
#if KUI_NATIVE_LONG_MAP
#include "kui/vmu_native_passive.h"
_Static_assert(KUI_VMU_NATIVE_BACKGROUND_WORKER_BYTES==KUI_VMU_NATIVE_PASSIVE_SPAN &&
    KUI_VMU_NATIVE_PASSIVE_SPAN==0x10d00u && KUI_VMU_NATIVE_PASSIVE_STACK_BYTES==0x7c0u &&
    KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES==0x47000u,
    "The 224-slot map preserves the full stack and complete E1b lease");
#elif KUI_TOY_CDDA_PAGE
_Static_assert(KUI_VMU_NATIVE_BACKGROUND_WORKER_BYTES==UINT32_C(0x11000) &&
    KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES==(KUI_TOY_CART_LEASE?UINT32_C(0x37000):UINT32_C(0x47000)),
    "Test 103's compact Background stage and its complete reader lease");
#else
_Static_assert(KUI_VMU_NATIVE_BACKGROUND_WORKER_BYTES==UINT32_C(0x12000) &&
    KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES==UINT32_C(0x47000),
    "Compact Background stage and its complete reader lease");
#endif
#if defined(KUI_TOY_CART_LEASE) && KUI_TOY_CART_LEASE
__asm__(".global __kui_native_background_compact_stage\n"
        ".set __kui_native_background_compact_stage,1\n"
        ".global __kui_native_isolation_lease_bytes\n"
        ".set __kui_native_isolation_lease_bytes,0x37000\n");
#else
__asm__(".global __kui_native_background_compact_stage\n"
        ".set __kui_native_background_compact_stage,1\n"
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
#if KUI_NATIVE_STANDARD_VMU_ISOLATION
__asm__(".global __kui_native_standard_vmu_isolation_stage\n"
        ".set __kui_native_standard_vmu_isolation_stage,1\n");
#endif
#if KUI_NATIVE_READER_ONLY_ISOLATION
__asm__(".global __kui_native_reader_only_isolation_stage\n"
        ".set __kui_native_reader_only_isolation_stage,1\n");
#endif
#if KUI_NATIVE_RA_TICK_OFF_ISOLATION
__asm__(".global __kui_native_ra_tick_off_isolation_stage\n"
        ".set __kui_native_ra_tick_off_isolation_stage,1\n");
#endif
#if KUI_NATIVE_E1_WAIT_CAPTURE
__asm__(".global __kui_native_e1_wait_capture_stage\n"
        ".set __kui_native_e1_wait_capture_stage,1\n");
#endif
#if KUI_NATIVE_MAPLE_BYPASS_ISOLATION
__asm__(".global __kui_native_maple_bypass_isolation_stage\n"
        ".set __kui_native_maple_bypass_isolation_stage,1\n");
#endif
#if KUI_NATIVE_MAPLE_DELAY_ISOLATION
__asm__(".global __kui_native_maple_delay_isolation_stage\n"
        ".set __kui_native_maple_delay_isolation_stage,1\n");
#endif
#if KUI_NATIVE_MAPLE_DELAY_COMPLETE_ONLY_ISOLATION
__asm__(".global __kui_native_maple_delay_complete_only_isolation_stage\n"
        ".set __kui_native_maple_delay_complete_only_isolation_stage,1\n");
#endif
#if KUI_NATIVE_MAPLE_DELAY_SUBMIT_ONLY_ISOLATION
__asm__(".global __kui_native_maple_delay_submit_only_isolation_stage\n"
        ".set __kui_native_maple_delay_submit_only_isolation_stage,1\n");
#endif
#if KUI_NATIVE_MAPLE_DELAY_POST_START_ISOLATION
__asm__(".global __kui_native_maple_delay_post_start_isolation_stage\n"
        ".set __kui_native_maple_delay_post_start_isolation_stage,1\n");
#endif
#if KUI_NATIVE_METADATA_CACHE_ISOLATION
__asm__(".global __kui_native_metadata_cache_isolation_stage\n"
        ".set __kui_native_metadata_cache_isolation_stage,1\n");
#endif
#if KUI_NATIVE_SPLIT_CONTROLLER_ISOLATION
__asm__(".global __kui_native_split_controller_isolation_stage\n"
        ".set __kui_native_split_controller_isolation_stage,1\n");
#endif
#if KUI_NATIVE_SPLIT_CONTROLLER_GENERAL
__asm__(".global __kui_native_split_controller_general_stage\n"
        ".set __kui_native_split_controller_general_stage,1\n");
#endif
#if KUI_NATIVE_SPLIT_CONTROLLER_PREFETCH
__asm__(".global __kui_native_split_controller_prefetch_stage\n"
        ".set __kui_native_split_controller_prefetch_stage,1\n");
#endif
#if KUI_NATIVE_SPLIT_CONTROLLER_STREAM_GUARD
__asm__(".global __kui_native_split_controller_stream_guard_stage\n"
        ".set __kui_native_split_controller_stream_guard_stage,1\n");
#endif
#if KUI_NATIVE_CURRENT_BOTTOM_HEAP
#define KUI_NATIVE_COLD_PROGRESS_STAGE 1
__asm__(".global __kui_native_cold_progress_stage\n"
        ".set __kui_native_cold_progress_stage,1\n");
#else
#define KUI_NATIVE_COLD_PROGRESS_STAGE 0
#endif
#if KUI_VMU_NATIVE_CACHE_PROBE
static uint32_t native_runtime_mode(void) {
    int mode=kui_vmu_native_mode_decode(native_runtime_mode_wire,KUI_VMU_NATIVE_MODE_BYTES);
    if(mode<0) stopped("NATIVE VMU RUNTIME MODE REFUSED",(uint32_t)mode);
#if defined(KUI_TOY_WIRE_TITLES) && KUI_TOY_WIRE_TITLES && !KUI_TOY_WIRE_VMU
    /* Test 79: this module's worker has no virtual VMU, and a launch that
     * passes the owner's setting on can now reach it. With the setting on
     * the stage stops here, at its first look at the mode: before the card
     * is opened for the virtual card's files and before the game's memory
     * is asked for anything. */
    if(mode!=KUI_VMU_NATIVE_MODE_READER_ONLY)
        stopped("THIS TEST BUILD NEEDS VIRTUAL VMU OFF",(uint32_t)mode);
#endif
#if !KUI_NATIVE_SPLIT_CONTROLLER_GENERAL || !KUI_NATIVE_GENERAL_LEAN_LAYOUT || !KUI_NATIVE_READAHEAD
    if(mode==KUI_VMU_NATIVE_MODE_READER_ONLY)
        stopped("VMU OFF NEEDS MATCHING GENERAL READER",(uint32_t)mode);
#else
    /* Retain the capability in the linked module; the launcher checks this
     * exact record before it writes the immutable mode slot. */
    if(mode==KUI_VMU_NATIVE_MODE_READER_ONLY &&
       ((volatile const struct kui_vmu_native_toggle_capability *)&kui_vmu_native_toggle_capability)->off_mode!=7u)
        stopped("VMU OFF CAPABILITY REFUSED",(uint32_t)mode);
#endif
#if KUI_VMU_NATIVE_BACKGROUND
    /* The Background manifest moves into the live worker reservation.
     * These diagnostics either skip that allocation or permit its reclaim. */
    if(mode==KUI_VMU_NATIVE_MODE_CONTROL || mode==KUI_VMU_NATIVE_MODE_LEASE_ONLY)
        stopped("BACKGROUND VMU REQUIRES LIVE WORKER RESERVATION",(uint32_t)mode);
#endif
    return (uint32_t)mode;
}
#endif
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
#undef kui_retail_storage_init
#include "vmu_native_persist_stage.inc"
#if KUI_SMASH_PHASE_DIAGNOSTIC
#include "smash_phase_stage.inc"
#endif
#endif
#include "kui/vmu_native_discovery.h"
#include "kui/vmu_native_heap.h"
#if KUI_NATIVE_CURRENT_BOTTOM_HEAP
#include "kui/vmu_native_heap_budget.h"
#endif
#include "kui/vmu_native_program.h"
#include "kui/vmu_native_stage_placement.h"
#include "kui/vmu_maple_observe_boot.h"
#include "kui/retail_observe.h"
#include "kui/hash.h"
#include "vmu_maple_observe_symbols.h"
const uint32_t kui_vmu_maple_profile=1u;
extern uint32_t kui_vmu_native_heap_original;
static struct kui_vmu_native_discovery native_driver;
static struct kui_vmu_native_heap native_heap;
static struct kui_vmu_native_heap_call native_call;
static uint8_t native_heap_code_sha[32];
#if KUI_NATIVE_DUAL_READERS
/* An executable that links no SDK allocator: its reviewed arena is the whole
 * lease (KUI_VMU_NATIVE_HEAP_ARENA). No allocator code is called or hooked. */
static uint32_t native_arena;
#else
#define native_arena 0u
#endif
/* The relay's ordinary high stack is retired before the game calls its heap
 * initializer. Its post-initializer callback must use separately protected
 * stage memory: a legal tail allocation may contain the old relay stack. */
static uint8_t native_installer_stack[UINT32_C(0x10000)] __attribute__((aligned(32)));
extern const uint8_t __retail_stage_bss_end[] __asm__("__retail_stage_bss_end");
#if defined(KUI_RETAIL_STAGE_LIVE_LIMIT) && KUI_RETAIL_STAGE_LIVE_LIMIT
/* docs/cdda-sakatsuku-option-b.md, design B1: once the game's heap
 * initializer has run, the stage uses nothing at or above its live limit
 * (retail_stage.ld places the relay-only buffers there and checks the rest).
 * The bottom placement is the one that runs after it; the arena keeps the
 * whole BSS. */
#define NATIVE_BOTTOM_STAGE_END UINT32_C(KUI_RETAIL_STAGE_LIVE_LIMIT)
#else
#define NATIVE_BOTTOM_STAGE_END ((uint32_t)(uintptr_t)__retail_stage_bss_end)
#endif
#if KUI_NATIVE_PD107
/* The pool a proved call names (docs/cdda-early-sdk-pd107-spec.md 3.4):
 * syMalloc 1.01's begins 32 bytes above R4 (R4 is a 32-byte multiple);
 * every other family's at R4. */
#define NATIVE_CALL_POOL_BEGIN(r4) (KUI_VMU_NATIVE_HEAP_IS_V101(native_heap.family)?(r4)+32u:(r4))
#else
#define NATIVE_CALL_POOL_BEGIN(r4) (r4)
#endif
static bool __attribute__((noipa)) allocation_safe(uint32_t begin,uint32_t bytes) {
    if(native_arena) return kui_vmu_native_stage_arena_safe(exec_bytes,
        KUI_RETAIL_STAGE_ADDRESS,(uint32_t)(uintptr_t)__retail_stage_bss_end,begin,bytes);
#if KUI_NATIVE_CURRENT_BOTTOM_HEAP
    return kui_vmu_native_stage_bottom_allocation_safe(&native_heap,exec_bytes,
        KUI_RETAIL_STAGE_ADDRESS,NATIVE_BOTTOM_STAGE_END,begin,bytes);
#else
    return kui_vmu_native_stage_allocation_safe(&native_heap,exec_bytes,
        KUI_RETAIL_STAGE_ADDRESS,(uint32_t)(uintptr_t)__retail_stage_bss_end,begin,bytes);
#endif
}
static void native_report(uint32_t phase,uint32_t detail) __attribute__((noreturn));
#if KUI_NATIVE_DUAL_READERS
#include "vmu_maple_observe_legacy_symbols.h"
/* Each low reader is linked separately. Its entry addresses travel together
 * from that reader's typed ELF symbols; a valid X address is not a Y entry.
 * The tuple remains immutable temporary-stage data and never grants runtime
 * ownership or enlarges the retained worker reservation. */
struct native_low_bindings {
    uint32_t heap_hook,return_hook,control,heap_original,sd_lease,background_bind;
};
static const struct native_low_bindings native_low_bindings_table[2]={
    {KUI_VMU_OBSERVE_LOW_HEAP_HOOK,KUI_VMU_OBSERVE_LOW_RETURN_HOOK,
     KUI_VMU_OBSERVE_LOW_CONTROL,KUI_VMU_NATIVE_HEAP_ORIGINAL,
     KUI_VMU_OBSERVE_LOW_SD_LEASE,KUI_VMU_NATIVE_BACKGROUND_BIND},
    {LEGACY_KUI_VMU_OBSERVE_LOW_HEAP_HOOK,LEGACY_KUI_VMU_OBSERVE_LOW_RETURN_HOOK,
     LEGACY_KUI_VMU_OBSERVE_LOW_CONTROL,LEGACY_KUI_VMU_NATIVE_HEAP_ORIGINAL,
     LEGACY_KUI_VMU_OBSERVE_LOW_SD_LEASE,LEGACY_KUI_VMU_NATIVE_BACKGROUND_BIND}
};
static const char native_low_bindings_refused[]="DUAL LOW CALLBACK READER REFUSED";
__asm__(".global __kui_native_dual_low_callbacks_stage\n"
        ".set __kui_native_dual_low_callbacks_stage,1\n");
static const struct native_low_bindings * __attribute__((noipa)) native_low_bindings(void) {
    if(!kui_native_dual_reader_valid(manifest.reader,manifest.storage_transport))
        /* No selected control cell exists on this path. The detailed native
         * reporter reads that cell and must not be used recursively here. */
        stopped(native_low_bindings_refused,manifest.reader);
    return &native_low_bindings_table[kui_native_reader_uses_sdk(manifest.reader)?0u:1u];
}
#define NATIVE_LOW_HEAP_HOOK (native_low_bindings()->heap_hook)
#define NATIVE_LOW_RETURN_HOOK (native_low_bindings()->return_hook)
#define NATIVE_LOW_CONTROL (native_low_bindings()->control)
#define NATIVE_LOW_HEAP_ORIGINAL (native_low_bindings()->heap_original)
#define NATIVE_LOW_SD_LEASE (native_low_bindings()->sd_lease)
#define NATIVE_LOW_BACKGROUND_BIND (native_low_bindings()->background_bind)
#else
#define NATIVE_LOW_HEAP_HOOK KUI_VMU_OBSERVE_LOW_HEAP_HOOK
#define NATIVE_LOW_RETURN_HOOK KUI_VMU_OBSERVE_LOW_RETURN_HOOK
#define NATIVE_LOW_CONTROL KUI_VMU_OBSERVE_LOW_CONTROL
#define NATIVE_LOW_HEAP_ORIGINAL KUI_VMU_NATIVE_HEAP_ORIGINAL
#define NATIVE_LOW_SD_LEASE KUI_VMU_OBSERVE_LOW_SD_LEASE
#define NATIVE_LOW_BACKGROUND_BIND KUI_VMU_NATIVE_BACKGROUND_BIND
#endif
static volatile struct kui_vmu_observe_boot_control *control(void) {
    return (volatile struct kui_vmu_observe_boot_control *)(uintptr_t)
        (NATIVE_LOW_CONTROL+UINT32_C(0x20000000));
}
static uint32_t native_word(uint32_t address) {return *(volatile const uint32_t *)(uintptr_t)address;}
static void native_publish(uint32_t address) {
    __asm__ volatile("ocbp @%0"::"r"(address&~31u):"memory");
}
/* The allocator's code, unchanged from discovery through installation. An
 * arena lease has none: its digest covers the borrowed call site instead. */
static void code_sha(uint8_t out[32]) {
    struct kui_sha256 h;kui_sha256_init(&h);
    if(native_arena) kui_sha256_update(&h,(const void *)(uintptr_t)native_call.load,6u);
#if KUI_NATIVE_HEAP_V201
    /* syMalloc2.01: the whole module through release's literals (0x270). */
    else if(native_heap.family==KUI_VMU_NATIVE_HEAP_V201)
        kui_sha256_update(&h,(const void *)(uintptr_t)native_heap.initializer,0x270u);
#endif
#if KUI_NATIVE_PD107
    /* syMalloc 1.01: the whole module (0x268), as 1.35's. */
    else if(native_heap.family==KUI_VMU_NATIVE_HEAP_V101)
        kui_sha256_update(&h,(const void *)(uintptr_t)native_heap.initializer,0x268u);
#endif
    else kui_sha256_update(&h,(const void *)(uintptr_t)native_heap.initializer,
        native_heap.family==KUI_VMU_NATIVE_HEAP_DIRECT32?0x268u:0x1d0u);
    kui_sha256_digest(&h,out);
}
static bool native_read(void *context,uint32_t address,uint32_t *out) {
    (void)context;uint32_t area=address&0xe0000000u,p=address&0x1fffffffu;
    if((area!=0u && area!=0x80000000u && area!=0xa0000000u) ||
       (address&3u) || p<0x0c000000u || p>0x0cfffffcu) return false;
    *out=native_word(address);return true;
}
static void native_report(uint32_t phase,uint32_t detail) {
    volatile struct kui_vmu_observe_boot_control *c=control();
    c->error=detail;
    retail_display_restore(&display);
    retail_display_line("AUTOMATIC NATIVE ALLOCATOR PROBE");
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
    retail_display_line("PERSISTENT VMU PREPARATION STOPPED");
#else
    retail_display_line("NO VIRTUAL VMU / NO SAVE WRITES");
#endif
    retail_display_hex("PHASE",phase);retail_display_hex("DETAIL",detail);
    retail_display_hex("SDK SUBMIT",native_driver.submit);
    retail_display_hex("INITIALIZER",native_heap.initializer);
    retail_display_hex("INITIALIZER SLOT",native_heap.initializer_slot);
    retail_display_hex("ALLOCATE",native_heap.allocate);
    retail_display_hex(phase==2u?"SCANNED HEAP BEGIN":"ENTRY HEAP BEGIN",phase==2u?native_call.entry_begin:c->heap_begin);
    retail_display_hex(phase==2u?"SCANNED HEAP BYTES":"ENTRY HEAP BYTES",phase==2u?native_call.entry_bytes:c->heap_bytes);
    if(phase!=2u) {
        retail_display_hex("ALLOCATED PAYLOAD",c->lease);
        retail_display_hex("ORIGINAL RETURN",c->original_pr);
    }
    stopped(phase==7u?"ALLOCATION VERIFIED - PHOTO THEN POWER OFF":"PROBE REFUSED - PHOTO THEN POWER OFF",phase);
}
#if KUI_NATIVE_DUAL_READERS
/* A reviewed fixed arena (a kind 2 record) borrows one startup call that
 * returns after the SDK hardware init has installed its interrupt vector,
 * instead of an initializer pointer; the heap record then names the borrowed
 * literal as its initializer slot. The trampoline below runs once, on the
 * game's stack. It first gives the literal the low heap hook, as an armed
 * initializer slot holds it, so a second call through the literal stops at
 * the terminal and the worker witnesses the usual hook. It then makes the
 * borrowed call with the caller's arguments; the target takes none on the
 * stack. Last, keeping the call's R0/R1 results, it calls the low heap hook
 * with the arena as the initializer's arguments: the hook initializes the
 * game's own, otherwise unused allocator there and runs the installer, whose
 * SDK SCI route needs that vector. Then it returns to the caller. */
static struct kui_vmu_native_heap_fixed_hook native_fixed_hook;
static uint32_t native_fixed;
#if KUI_STAGE_HOOK_PUTBACK
/* docs/cdda-hook-putback.md: the trampoline's second call goes to the
 * put-back entry (call, offset 20); the literal still gets heap_hook. */
struct native_fixed_call {uint32_t heap_hook,begin,bytes,target,slot,call;};
#define NATIVE_FIXED_CALL_TARGET "mov.l @(20,r0),r1\n"
#else
struct native_fixed_call {uint32_t heap_hook,begin,bytes,target,slot;};
#define NATIVE_FIXED_CALL_TARGET "mov.l @r0,r1\n"
#endif
struct native_fixed_call native_fixed_call __attribute__((used));
extern const char kui_native_fixed_call_hook[] __asm__("_kui_native_fixed_call_hook");
extern const char kui_native_fixed_call_return[] __asm__("_kui_native_fixed_call_return");
/* An arena lease's initializer: the low heap hook calls it with the arena as
 * its arguments, and nothing is initialized. */
extern const char kui_native_fixed_call_noop[] __asm__("_kui_native_fixed_call_noop");
__asm__(".section .text.native_fixed_call,\"ax\"\n.align 2\n"
    ".global _kui_native_fixed_call_hook\n.type _kui_native_fixed_call_hook,@function\n"
    "_kui_native_fixed_call_hook:\n"
    "sts.l pr,@-r15\nmov.l 1f,r0\nmov.l @r0,r1\nmov.l @(16,r0),r2\nmov.l r1,@r2\nocbp @r2\n"
    "mov.l @(12,r0),r0\njsr @r0\nnop\n"
    "mov.l r0,@-r15\nmov.l r1,@-r15\nmov.l 1f,r0\n" NATIVE_FIXED_CALL_TARGET
    "mov.l @(4,r0),r4\nmov.l @(8,r0),r5\njsr @r1\nnop\n"
    ".global _kui_native_fixed_call_return\n_kui_native_fixed_call_return:\n"
    "mov.l @r15+,r1\nmov.l @r15+,r0\nlds.l @r15+,pr\nrts\nnop\n"
    ".align 2\n1: .long _native_fixed_call+0x20000000\n"
    ".size _kui_native_fixed_call_hook,.-_kui_native_fixed_call_hook\n"
    ".global _kui_native_fixed_call_noop\n.type _kui_native_fixed_call_noop,@function\n"
    "_kui_native_fixed_call_noop:\nrts\nnop\n"
    ".size _kui_native_fixed_call_noop,.-_kui_native_fixed_call_noop\n.previous\n");
#if KUI_STAGE_HOOK_PUTBACK
#if !KUI_VMU_NATIVE_PASSIVE_PROBE || !KUI_VMU_NATIVE_PERSISTENT_PROBE || !KUI_RETAIL_LOW_RESIDENT || \
    defined(KUI_RETAIL_CE) || KUI_NATIVE_PHYSICAL_DISC || KUI_STAGE_LOW_CHECK || !KUI_STAGE_LEFTOVER_CLEAR
#error "The hook put-back belongs to the native CD music reader's stage only"
#endif
#include "kui/stage_hook_putback.h"
#include "hook_putback_symbols.h"
/* The readers' guard is their hook stack's bottom, the low async limit. */
_Static_assert(KUI_RETAIL_LOW_ASYNC_LIMIT==KUI_PUTBACK_GUARD,"the guard ends the put-back's variables");
_Static_assert(KUI_RETAIL_LOW_RESIDENT_ADDRESS==KUI_PUTBACK_BASE,"the low reader starts the put-back");
/* docs/cdda-hook-putback.md. The block is stage memory, read and written
 * through P2 only. The entry stores game_sp and game_sr and reads stack and
 * heap_hook; the slot, stack and heap_hook are set at arming; the copy's
 * checksum, the layout and armed at the end of the relay; the rest by the
 * C part at the hook. */
#define HOOK_PUTBACK_ARMED UINT32_C(0x4b555042)
struct hook_putback_block {
    uint32_t game_sp,game_sr,stack,heap_hook,slot,crc,armed,outcome;
    struct kui_putback_layout layout;
    struct kui_putback_result result;
};
struct hook_putback_block hook_putback __attribute__((used,aligned(32)));
static uint32_t hook_putback_copy[KUI_PUTBACK_WORDS] __attribute__((aligned(32)));
void kui_native_hook_putback_run(void) __attribute__((used,noipa));
extern const char kui_native_hook_putback[] __asm__("_kui_native_hook_putback");
static volatile struct hook_putback_block *hook_putback_p2(void) {
    return (volatile struct hook_putback_block *)((uintptr_t)&hook_putback+UINT32_C(0x20000000));
}
static volatile uint32_t *hook_putback_copy_p2(void) {
    return (volatile uint32_t *)((uintptr_t)hook_putback_copy+UINT32_C(0x20000000));
}
/* Called as the game's heap initializer (or by the fixed-call trampoline):
 * r4/r5 the arena, PR the return, the caller's stack. Interrupts blocked
 * (the reader's hook's own mask) before any store; nothing is written on
 * the caller's stack. It returns into the reader's heap hook by jmp, with
 * r4-r15, PR, GBR, MACH, MACL and SR as the caller left them; the hook
 * writes r0-r3 before it reads them. */
__asm__(".section .text.native_fixed_call,\"ax\"\n.align 2\n"
    ".global _kui_native_hook_putback\n.type _kui_native_hook_putback,@function\n"
    "_kui_native_hook_putback:\n"
    "stc sr,r1\nmov.l 2f,r2\nor r1,r2\nldc r2,sr\n"
    "mov.l 1f,r0\nmov.l r15,@r0\nmov.l r1,@(4,r0)\nmov.l @(8,r0),r15\n"
    "mov.l r4,@-r15\nmov.l r5,@-r15\nmov.l r6,@-r15\nmov.l r7,@-r15\n"
    "mov.l r8,@-r15\nmov.l r9,@-r15\nmov.l r10,@-r15\nmov.l r11,@-r15\n"
    "mov.l r12,@-r15\nmov.l r13,@-r15\nmov.l r14,@-r15\n"
    "sts.l pr,@-r15\nstc.l gbr,@-r15\nsts.l mach,@-r15\nsts.l macl,@-r15\n"
    "mov.l 3f,r0\njsr @r0\nnop\n"
    "lds.l @r15+,macl\nlds.l @r15+,mach\nldc.l @r15+,gbr\nlds.l @r15+,pr\n"
    "mov.l @r15+,r14\nmov.l @r15+,r13\nmov.l @r15+,r12\nmov.l @r15+,r11\n"
    "mov.l @r15+,r10\nmov.l @r15+,r9\nmov.l @r15+,r8\nmov.l @r15+,r7\n"
    "mov.l @r15+,r6\nmov.l @r15+,r5\nmov.l @r15+,r4\n"
    "mov.l 1f,r0\nmov.l @r0,r15\nmov.l @(12,r0),r2\nmov.l @(4,r0),r1\n"
    "ldc r1,sr\njmp @r2\nnop\n"
    ".align 2\n1: .long _hook_putback+0x20000000\n2: .long 0x100000f0\n"
    "3: .long _kui_native_hook_putback_run\n"
    ".size _kui_native_hook_putback,.-_kui_native_hook_putback\n.previous\n");
/* At arming: the slot (or the fixed call) leads to the entry. */
static void __attribute__((noipa)) hook_putback_arm(const struct native_low_bindings *low,uint32_t slot) {
    volatile struct hook_putback_block *b=hook_putback_p2();
    b->game_sp=b->game_sr=b->crc=b->armed=b->outcome=0u;
    b->stack=(uint32_t)(uintptr_t)(native_installer_stack+sizeof(native_installer_stack)-32u);
    b->heap_hook=low->heap_hook;b->slot=slot;
}
#define NATIVE_ARMED_HEAP_HOOK ((uint32_t)(uintptr_t)kui_native_hook_putback)
#endif
/* Select the reviewed plan for this exact image; a replayed record must
 * name exactly the planned call and arena. */
static bool __attribute__((noipa)) native_fixed_plan_bind(bool replayed) {
    struct kui_vmu_native_heap_call planned;
    if(native_heap.initializer_slot || native_heap.initializer_target ||
       !kui_vmu_native_heap_fixed_plan((const void *)(uintptr_t)KUI_RETAIL_EXEC_ADDRESS,exec_bytes,
           native_driver.image_sha256,&native_heap,&planned,&native_fixed_hook) ||
       (replayed && memcmp(&planned,&native_call,sizeof(planned)))) return false;
    native_call=planned;
    native_heap.initializer_slot=native_fixed_hook.slot;
    native_heap.initializer_target=native_heap.initializer;
    native_fixed=1u;return true;
}
#if defined(KUI_NATIVE_B1_ARENA) && KUI_NATIVE_B1_ARENA
/* docs/cdda-b1-build-spec.md 4, commit 2: this reader's only arenas are its
 * own six programs', each of which does link an SDK allocator. */
#if !KUI_VMU_NATIVE_CACHE_PROBE || !KUI_NATIVE_GAME_STACK
#error "The B1 reader is built on the CD music reader's game-window stage (TOY_B1_ARENA=1)"
#endif
#define native_reviewed_arena_plan kui_vmu_native_heap_b1_arena_plan
#else
#define native_reviewed_arena_plan kui_vmu_native_heap_arena_plan
#endif
/* An exact executable without an SDK allocator: borrow the reviewed call as
 * for a fixed arena; the arena plan's owner names only the image and the
 * borrowed literal. A replayed record must name exactly the planned arena. */
static bool __attribute__((noipa)) native_arena_plan_bind(bool replayed) {
    struct kui_vmu_native_heap owner;struct kui_vmu_native_heap_call planned;
    if(!native_reviewed_arena_plan((const void *)(uintptr_t)KUI_RETAIL_EXEC_ADDRESS,exec_bytes,
           native_driver.image_sha256,KUI_RETAIL_EXEC_ADDRESS,&owner,&planned,&native_fixed_hook) ||
       (replayed && (memcmp(&owner,&native_heap,sizeof(owner)) ||
                     memcmp(&planned,&native_call,sizeof(planned))))) return false;
    native_heap=owner;native_call=planned;
    native_fixed=native_arena=1u;return true;
}
/* The low heap hook returns into the trampoline for a fixed arena. Inline at
 * each use, as the fixed-arena audit executes the arm without callees. */
static inline __attribute__((always_inline)) uint32_t native_hook_return(void) {
    return native_fixed?(uint32_t)(uintptr_t)kui_native_fixed_call_return&UINT32_C(0x1fffffff):
        native_call.return_pr&UINT32_C(0x1fffffff);
}
#else
/* Single-reader modules keep the initializer path only. */
#define native_hook_return() (native_call.return_pr&0x1fffffffu)
#endif
#if KUI_NATIVE_GAME_STACK
/* docs/cdda-magforce-stack-spec.md, section 2: the game window. A caller's
 * stack at the first heap call may also lie in this launch's own RAM, above
 * the loaded file and below the pool and the stage (MagForce Racing). For
 * that one call the put-back's C part sets the SCI low hook's two
 * second-window words to the window, after the put-back has shown the low
 * area as armed; the hook's own compare then admits the stack, and the pool
 * installer puts the linked values back. No bound comes from the game. */
#if !KUI_NATIVE_TOP_STACK || !KUI_STAGE_HOOK_PUTBACK || !KUI_STAGE_LEFTOVER_CLEAR || !KUI_NATIVE_DUAL_READERS
#error "The game window is built on the CD music reader's top-stack stage (TOY_TOP_STACK=1)"
#endif
#include "kui/native_game_stack.h"
#include "game_stack_symbols.h"
__asm__(".global __kui_native_owner_stack_game_stage\n"
        ".set __kui_native_owner_stack_game_stage,1\n");
/* tools/game_stack_symbols.py proved the pair in the linked SCI reader. */
_Static_assert(KUI_NATIVE_GAME_STACK_PAIR_LOW==KUI_VMU_NATIVE_TOP_STACK_LOW &&
    KUI_NATIVE_GAME_STACK_PAIR_HIGH==KUI_VMU_NATIVE_TOP_STACK_HIGH,
    "the hook's second-check words must hold the top window as linked");
_Static_assert(!(KUI_NATIVE_GAME_STACK_PAIR&3u) && KUI_NATIVE_GAME_STACK_PAIR>=KUI_PUTBACK_BASE &&
    KUI_NATIVE_GAME_STACK_PAIR+8u<=KUI_PUTBACK_SDK_VARIABLES,
    "the hook's second-check words must be code words of the SCI low reader");
/* The window's layout: it lies above the IP window, keeps the hook's 4-byte
 * SR push and 52-byte frame above the loaded file, and ends below the top
 * window, so it can pass the hook only through the two words as set here. */
_Static_assert((KUI_RETAIL_EXEC_ADDRESS&UINT32_C(0x1fffffff))>KUI_VMU_NATIVE_OWNER_STACK_HIGH &&
    KUI_NATIVE_GAME_STACK_MARGIN>=4u+52u &&
    (KUI_RETAIL_STAGE_ADDRESS&UINT32_C(0x1fffffff))<KUI_VMU_NATIVE_TOP_STACK_LOW,
    "the game window must lie apart from the IP and top windows");
#define NATIVE_GAME_PAIR_P2 (KUI_NATIVE_GAME_STACK_PAIR|UINT32_C(0x20000000))
/* The header's two ends out of line, register arguments only. */
static uint32_t __attribute__((noipa)) native_game_stack_low(uint32_t clear_begin,uint32_t clear_end) {
    return kui_native_game_stack_low(clear_begin,clear_end);
}
static uint32_t __attribute__((noipa)) native_game_stack_high(uint32_t clear_end,uint32_t pool,uint32_t bytes) {
    return kui_native_game_stack_high(clear_end,pool,bytes);
}
#if defined(KUI_NATIVE_B1_ARENA) && KUI_NATIVE_B1_ARENA
/* docs/cdda-b1-build-spec.md 4, commit 3: TrickStyle moves its stack into its
 * own heap before the borrowed call, so an arena launch gets the window, up
 * to its arena's start. A fixed plan's launch still gets none. */
#define NATIVE_GAME_WINDOW_PLAN (native_fixed && !native_arena)
#else
#define NATIVE_GAME_WINDOW_PLAN (native_fixed!=0u)
#endif
/* This launch's window from the stage's facts: the leftover clear's recorded
 * bounds and the record's pool (checked by the stage, then required by the
 * hook in R4/R5). None on the other low reader and for a launch bound to a
 * reviewed plan. */
static struct kui_native_stack_window __attribute__((noipa)) native_game_window(void) {
#if defined(KUI_NATIVE_F3_TAILS) && KUI_NATIVE_F3_TAILS
    struct kui_native_stack_window game=kui_native_game_stack_window(
        native_game_stack_low(leftover_clear_begin,leftover_clear_end),
        native_game_stack_high(leftover_clear_end,native_call.entry_begin,native_call.entry_bytes),
        kui_native_reader_uses_sdk(manifest.reader),NATIVE_GAME_WINDOW_PLAN);
    return kui_native_f3_window(game,&native_driver,&native_call,leftover_clear_begin,leftover_clear_end,
        kui_native_reader_uses_sdk(manifest.reader),NATIVE_GAME_WINDOW_PLAN);
#else
    return kui_native_game_stack_window(native_game_stack_low(leftover_clear_begin,leftover_clear_end),
        native_game_stack_high(leftover_clear_end,native_call.entry_begin,native_call.entry_bytes),
        kui_native_reader_uses_sdk(manifest.reader),NATIVE_GAME_WINDOW_PLAN);
#endif
}
/* The put-back's C part, for a caller's stack in the game window, after the
 * put-back: the low area as armed (INTACT or RESTORED), the two words as
 * linked in RAM and in the CPU's view, then the window written through the
 * cached address the hook reads them by, published and read back. */
static void __attribute__((noipa)) native_game_stack_set(uint32_t outcome,uint32_t low,uint32_t high) {
    volatile uint32_t *cpu=(volatile uint32_t *)(uintptr_t)KUI_NATIVE_GAME_STACK_PAIR;
    const volatile uint32_t *ram=(const volatile uint32_t *)(uintptr_t)NATIVE_GAME_PAIR_P2;
    if(outcome!=KUI_PUTBACK_INTACT && outcome!=KUI_PUTBACK_RESTORED)
        native_report(2u,UINT32_C(0x47530000)|outcome);
    if(ram[0]!=KUI_VMU_NATIVE_TOP_STACK_LOW || ram[1]!=KUI_VMU_NATIVE_TOP_STACK_HIGH ||
       cpu[0]!=KUI_VMU_NATIVE_TOP_STACK_LOW || cpu[1]!=KUI_VMU_NATIVE_TOP_STACK_HIGH)
        native_report(2u,UINT32_C(0x47530010));
    cpu[0]=low;cpu[1]=high;
    native_publish(KUI_NATIVE_GAME_STACK_PAIR);native_publish(KUI_NATIVE_GAME_STACK_PAIR+4u);
    if(ram[0]!=low || ram[1]!=high || cpu[0]!=low || cpu[1]!=high)
        native_report(2u,UINT32_C(0x47530011));
}
/* The pool installer, once it has checked a game-window stack: the two
 * words must hold the window; the linked values go back, published and read
 * back. */
static void __attribute__((noipa)) native_game_stack_unset(uint32_t low,uint32_t high) {
    volatile uint32_t *cpu=(volatile uint32_t *)(uintptr_t)KUI_NATIVE_GAME_STACK_PAIR;
    const volatile uint32_t *ram=(const volatile uint32_t *)(uintptr_t)NATIVE_GAME_PAIR_P2;
    if(ram[0]!=low || ram[1]!=high || cpu[0]!=low || cpu[1]!=high)
        native_report(2u,UINT32_C(0x47530012));
    cpu[0]=KUI_VMU_NATIVE_TOP_STACK_LOW;cpu[1]=KUI_VMU_NATIVE_TOP_STACK_HIGH;
    native_publish(KUI_NATIVE_GAME_STACK_PAIR);native_publish(KUI_NATIVE_GAME_STACK_PAIR+4u);
    if(ram[0]!=KUI_VMU_NATIVE_TOP_STACK_LOW || ram[1]!=KUI_VMU_NATIVE_TOP_STACK_HIGH ||
       cpu[0]!=KUI_VMU_NATIVE_TOP_STACK_LOW || cpu[1]!=KUI_VMU_NATIVE_TOP_STACK_HIGH)
        native_report(2u,UINT32_C(0x47530013));
}
#endif
#if KUI_VMU_NATIVE_WORKER_PROBE
#include "vmu_native_worker_stage.inc"
#elif KUI_VMU_NATIVE_PASSIVE_PROBE
#include "vmu_native_passive_stage.inc"
#endif
#if KUI_NATIVE_CURRENT_BOTTOM_HEAP
__asm__(".global __kui_native_dispatch_read_gate_stage\n"
        ".set __kui_native_dispatch_read_gate_stage,1\n");
__asm__(".global __kui_native_bottom_heap_stage\n"
        ".set __kui_native_bottom_heap_stage,1\n");
__asm__(".global __kui_native_private_pool_budget_stage\n"
        ".set __kui_native_private_pool_budget_stage,1\n");
static void __attribute__((noipa)) native_budget_prepare(
    const struct kui_vmu_native_heap_lease *lease,struct kui_vmu_native_heap_budget *budget) {
    /* This reviewed private-pool reservation plan uses the dispatch layout
     * and does not apply to Direct1.35. Leave this non-authoritative plan
     * empty; placement, first-return, owner and complete bottom-code proofs
     * still precede every original allocation/release call. */
    /* syMalloc2.01 (docs/cdda-e1-allocator-spec.md 3.5) takes the same empty
     * plan: the reviewed plan's parent shape is in none of its programs. */
    /* syMalloc 1.01 (docs/cdda-early-sdk-pd107-spec.md 3.4) too. */
    if(native_heap.family==KUI_VMU_NATIVE_HEAP_DIRECT32 ||
       KUI_VMU_NATIVE_HEAP_IS_V201(native_heap.family) ||
       KUI_VMU_NATIVE_HEAP_IS_V101(native_heap.family)) {
        if(!kui_vmu_native_heap_metadata_valid(&native_heap) || !native_heap.initializer_slot)
            native_report(6u,0x64u);
        memset(budget,0,sizeof(*budget));return;
    }
    if(lease->lease_bytes>UINT32_MAX-32u ||
       kui_vmu_native_heap_budget_prepare((const void *)(uintptr_t)KUI_RETAIL_EXEC_ADDRESS,
           exec_bytes,&native_heap,&native_call,native_read,NULL,
           lease->lease_bytes+32u,budget)<0)
        native_report(6u,0x64u);
}
static void __attribute__((noipa)) native_budget_publish(
    const struct kui_vmu_native_heap_lease *lease,const struct kui_vmu_native_heap_budget *budget) {
    if(!budget->reserve_address)return;
    if(native_word(native_heap.initializer_slot)!=NATIVE_LOW_HEAP_HOOK ||
       !kui_vmu_native_heap_lease_valid(lease,native_read,NULL,1u) ||
       native_word(budget->reserve_address)!=budget->reserve_before)
        native_report(6u,0x65u);
    *(volatile uint32_t *)(uintptr_t)budget->reserve_address=budget->reserve_after;
    native_publish(budget->reserve_address);
    if(native_word(budget->reserve_address|UINT32_C(0x20000000))!=budget->reserve_after)
        native_report(6u,0x66u);
}
static bool __attribute__((noipa)) native_allocator_unchanged(void) {
    uint32_t sr;uint8_t digest[32];
    __asm__ volatile("stc sr,%0":"=r"(sr)::"memory");
    code_sha(digest);
    return ((sr>>4)&15u)==15u && !memcmp(digest,native_heap_code_sha,sizeof(digest));
}
/* This transaction uses only the owner's original allocation/free entries.
 * The temporary upper allocation is never initialized. Its sole purpose is
 * to select the lower chunk while preserving the original upper free end. */
static void __attribute__((noipa)) native_allocate_bottom(
    struct kui_vmu_native_heap_lease *lease) {
    if(!kui_vmu_native_heap_bottom_code_valid(&native_heap,native_read,NULL))
        native_report(6u,0x63u);
    void *(*allocate)(uint32_t)=(void *(*)(uint32_t))(uintptr_t)native_heap.allocate;
    void (*release)(void *)=(void (*)(void *))(uintptr_t)native_heap.release;
    uint32_t temporary=(uint32_t)(uintptr_t)allocate(lease->heap_bytes-lease->lease_bytes-64u);
    if(!native_allocator_unchanged() ||
       !kui_vmu_native_heap_bottom_placeholder(lease,native_read,NULL,1u,temporary))
        native_report(6u,0x60u);
    uint32_t payload=(uint32_t)(uintptr_t)allocate(lease->lease_bytes),release_bytes=0u;
    if(!native_allocator_unchanged() ||
       !kui_vmu_native_heap_bottom_allocated(lease,native_read,NULL,1u,payload) ||
       !kui_vmu_native_heap_lease_valid_with_release(lease,native_read,NULL,1u,
           temporary,&release_bytes) || release_bytes!=lease->remaining*32u ||
       !kui_vmu_native_heap_bottom_code_valid(&native_heap,native_read,NULL))
        native_report(6u,0x61u);
    release((void *)(uintptr_t)temporary);
    if(!native_allocator_unchanged() ||
       !kui_vmu_native_heap_bottom_ready(lease,native_read,NULL,1u) ||
       !kui_vmu_native_heap_lease_valid(lease,native_read,NULL,1u))
        native_report(6u,0x62u);
    control()->lease=payload;
}
#if KUI_NATIVE_EXIT_J
#include "native_exit_j_memory.inc"
#endif
#endif
#if KUI_NATIVE_DUAL_READERS
/* An arena lease's installation. The low heap hook's call was the no-op, so
 * nothing was initialized or allocated: the hook's arguments must be exactly
 * the planned arena, entered from the trampoline on an owner stack, and the
 * arena itself becomes the lease. */
static void __attribute__((noipa)) native_arena_install(volatile struct kui_vmu_observe_boot_control *c) {
    struct kui_vmu_native_heap_lease lease;
    if(c->heap_begin!=native_call.entry_begin || c->heap_bytes!=native_call.entry_bytes ||
       !allocation_safe(c->heap_begin,c->heap_bytes) ||
       !kui_vmu_native_heap_arena_lease(&native_heap,c->heap_begin,c->heap_bytes,
           KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES,&lease))
        native_report(4u,c->heap_begin);
#if defined(KUI_NATIVE_B1_ARENA) && KUI_NATIVE_B1_ARENA
    /* docs/cdda-b1-build-spec.md 4, commit 3: as the pool installer. */
    struct kui_native_stack_window game=native_game_window();
    bool in_game=kui_native_stack_in(c->entry_sp,game.low,game.high);
    uint32_t pr=c->original_pr&0x1fffffffu;
    if((c->original_pr&1u) || pr!=native_hook_return() ||
       (!in_game && !kui_native_owner_stack_ok(c->entry_sp,c->heap_begin,c->heap_bytes)))
#elif KUI_NATIVE_TOP_STACK
    uint32_t pr=c->original_pr&0x1fffffffu;
    if((c->original_pr&1u) || pr!=native_hook_return() ||
       !kui_native_owner_stack_ok(c->entry_sp,c->heap_begin,c->heap_bytes))
#else
    uint32_t pr=c->original_pr&0x1fffffffu,sp=c->entry_sp&0x1fffffffu;
    if((c->original_pr&1u) || pr!=native_hook_return() ||
       (sp&3u) || sp<KUI_VMU_NATIVE_OWNER_STACK_LOW || sp>KUI_VMU_NATIVE_OWNER_STACK_HIGH)
#endif
        native_report(5u,c->entry_sp);
#if defined(KUI_NATIVE_B1_ARENA) && KUI_NATIVE_B1_ARENA
    if(in_game) native_game_stack_unset(game.low,game.high);
#endif
    c->lease=lease.payload;c->status=KUI_VMU_OBS_BOOT_LEASED;
#if KUI_VMU_NATIVE_PASSIVE_PROBE
    native_passive_run(&lease);
#else
    native_report(7u,lease.lease_bytes);
#endif
}
#endif
#if KUI_STAGE_LOW_CHECK
/* docs/cdda-kanon-monaco-diagnosis.md ("Monaco: the start-up stack reaches
 * the low reader"). At the heap hook, before anything of the hook uses the
 * low reader, compare it with the copy taken just before bootstrap 2:
 * through P1 (what the CPU sees) and P2 (what RAM holds, which an
 * instruction fetch gets). Monaco's step 5 is predicted to have written
 * its saved registers at 8C0073C0..8C0073DF; those two rows are shown. */
#define LOW_CHECK_WORDS_AT UINT32_C(0x8c0073c0)
static void low_check_page(const char *title,const struct kui_stage_low_result *cpu,
                           uint32_t memory,uint32_t sp) {
    retail_display_restore(&display);
    retail_display_line(title);
    retail_display_values("READER  LOW BYTES  SP AT HOOK",
        (const uint32_t[3]){manifest.reader,low_check_bytes,sp},3u);
    retail_display_values("CHANGED WORDS CPU  MEMORY",(const uint32_t[2]){cpu->changed,memory},2u);
    if(!cpu->changed)return;
    retail_display_values("RUNS  FIRST  LAST",(const uint32_t[3]){cpu->runs,cpu->first,cpu->last},3u);
    for(uint32_t i=0;i<cpu->runs && i<KUI_STAGE_LOW_RUNS;++i)
        retail_display_values("",(const uint32_t[3]){i+1u,cpu->run_begin[i],cpu->run_end[i]},3u);
    const volatile uint32_t *w=(const volatile uint32_t *)(uintptr_t)LOW_CHECK_WORDS_AT;
    retail_display_values("WORDS 8C0073C0",(const uint32_t[4]){w[0],w[1],w[2],w[3]},4u);
    retail_display_values("WORDS 8C0073D0",(const uint32_t[4]){w[4],w[5],w[6],w[7]},4u);
    retail_display_hex("GUARD",*(const volatile uint32_t *)(uintptr_t)KUI_RETAIL_HOOK_STACK_BOTTOM);
}
/* RAM first: the P1 pass reads the copy through the operand cache, whose
 * lines share slots with the low area and would write the game's dirty
 * lines back before a later P2 pass could see they were still cache-only. */
static void low_check_compare(struct kui_stage_low_result *cpu,uint32_t *memory) {
    struct kui_stage_low_result ram;
    kui_stage_low_compare((const volatile uint32_t *)(uintptr_t)
        (KUI_RETAIL_RESIDENT_ADDRESS|UINT32_C(0x20000000)),
        low_check_copy,low_check_bytes/4u,KUI_RETAIL_RESIDENT_ADDRESS,&ram);
    *memory=ram.changed;
    kui_stage_low_compare((const volatile uint32_t *)(uintptr_t)KUI_RETAIL_RESIDENT_ADDRESS,
        low_check_copy,low_check_bytes/4u,KUI_RETAIL_RESIDENT_ADDRESS,cpu);
}
#if KUI_STAGE_LOW_REPAIR
extern void kui_native_passive_publish(uint32_t,uint32_t);
static void low_check_repair(void) {
    volatile uint32_t *cached=(volatile uint32_t *)(uintptr_t)KUI_RETAIL_RESIDENT_ADDRESS;
    const volatile uint32_t *ram=(const volatile uint32_t *)(uintptr_t)
        (KUI_RETAIL_RESIDENT_ADDRESS|UINT32_C(0x20000000));
    for(uint32_t i=0;i<low_check_bytes/4u;++i)
        if(cached[i]!=low_check_copy[i] || ram[i]!=low_check_copy[i])cached[i]=low_check_copy[i];
    kui_native_passive_publish(KUI_RETAIL_RESIDENT_ADDRESS,KUI_RETAIL_RESIDENT_ADDRESS+low_check_bytes);
}
#endif
static void low_check_at_hook(uint32_t sp) {
    struct kui_stage_low_result cpu;uint32_t memory;
    if(!low_check_bytes || low_check_bytes>sizeof(low_check_copy))
        stopped("LOW CHECK HAS NO COPY",low_check_bytes);
    low_check_compare(&cpu,&memory);
    if(!cpu.changed && !memory) {
        retail_display_line("LOW AREA UNCHANGED AT HEAP HOOK");
        retail_display_hex("SP AT HOOK",sp);
        retail_display_pause(180u);
        return;
    }
    low_check_page("LOW AREA CHANGED BEFORE HEAP HOOK",&cpu,memory,sp);
#if KUI_STAGE_LOW_REPAIR
    /* The owner's request of 5 December: after the photo, put the low
     * reader's bytes back and go on. Monaco's step 5 has returned, so its
     * frames there are dead. Every word that differs in either view is
     * written through P1, then the span is written back to RAM and the
     * instruction cache reset from P2, keeping the owner's CCR. */
    retail_display_line("PHOTO NOW - READER PUT BACK IN 10 S");
    retail_display_pause(600u);
    low_check_repair();
    low_check_compare(&cpu,&memory);
    retail_display_values("PUT BACK - CHANGED NOW CPU  MEMORY",
        (const uint32_t[2]){cpu.changed,memory},2u);
    if(cpu.changed || memory)
        stopped("LOW AREA REPAIR FAILED - PHOTO THEN POWER OFF",cpu.changed+memory);
    retail_display_pause(120u);
#else
    stopped("LOW AREA CHANGED - PHOTO THEN POWER OFF",cpu.changed);
#endif
}
#endif
void kui_vmu_observe_stage_install(void) {
#if KUI_SMASH_PHASE_TEXT
    kui_smash_phase_stage_mark(KUI_SMASH_PHASE_INSTALL_BEGIN);
#endif
    volatile struct kui_vmu_observe_boot_control *c=control();uint8_t digest[32];
    uint32_t sr;__asm__ volatile("stc sr,%0":"=r"(sr));
    if(((sr>>4)&15u)!=15u || c->status!=KUI_VMU_OBS_BOOT_INITIALIZING)
        native_report(3u,sr);
#if KUI_STAGE_LOW_CHECK
    low_check_at_hook(c->entry_sp);
#endif
#if KUI_NATIVE_COLD_PROGRESS_STAGE
    retail_display_line("COLD 20 HEAP INITIALIZER RETURNED");
#endif
    code_sha(digest);
    if(memcmp(digest,native_heap_code_sha,sizeof(digest))) native_report(3u,native_heap.initializer);
#if KUI_NATIVE_DUAL_READERS
    if(native_arena) {native_arena_install(c);return;}
#endif
    /* The pool from the call: syMalloc 1.01's begins at R4+32 (pd 1.07
     * spec 3.4); every other family's as before. */
    uint32_t begin=KUI_VMU_NATIVE_HEAP_POOL_BEGIN(native_heap.family,c->heap_begin),bytes=c->heap_bytes&~31u;
    struct kui_vmu_native_heap_lease lease;
    if(c->heap_begin!=native_call.entry_begin || c->heap_bytes!=native_call.entry_bytes ||
       !allocation_safe(begin,bytes) ||
#if KUI_NATIVE_CURRENT_BOTTOM_HEAP
       !kui_vmu_native_heap_bottom_fresh(&native_heap,native_read,NULL,begin,bytes,1u,
#else
       !kui_vmu_native_heap_fresh(&native_heap,native_read,NULL,begin,bytes,1u,
#endif
           KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES,&lease))
        native_report(4u,begin);
#if KUI_NATIVE_GAME_STACK
    /* docs/cdda-magforce-stack-spec.md 2.4: the game window first, today's
     * check second; then the hook's two words go back as linked. */
    struct kui_native_stack_window game=native_game_window();
    bool in_game=kui_native_stack_in(c->entry_sp,game.low,game.high);
    uint32_t pr=c->original_pr&0x1fffffffu;
    if((c->original_pr&1u) || pr!=native_hook_return() ||
       (!in_game && !kui_native_owner_stack_ok(c->entry_sp,NATIVE_CALL_POOL_BEGIN(c->heap_begin),c->heap_bytes)
#if KUI_NATIVE_ZERO_TAIL
        /* docs/cdda-f1-later-round-1-spec.md 3.7: a zero-tail launch also
         * takes the top window with the game's own reserve. */
        && !(native_zero_tail && kui_native_top_stack_reserve_ok(c->entry_sp,
             NATIVE_CALL_POOL_BEGIN(c->heap_begin),c->heap_bytes))
#endif
       ) ||
       !kui_vmu_native_heap_preallocate(&lease,native_read,NULL,1u))
#elif KUI_NATIVE_TOP_STACK
    uint32_t pr=c->original_pr&0x1fffffffu;
    if((c->original_pr&1u) || pr!=native_hook_return() ||
       !kui_native_owner_stack_ok(c->entry_sp,NATIVE_CALL_POOL_BEGIN(c->heap_begin),c->heap_bytes) ||
       !kui_vmu_native_heap_preallocate(&lease,native_read,NULL,1u))
#else
    uint32_t pr=c->original_pr&0x1fffffffu,sp=c->entry_sp&0x1fffffffu;
    if((c->original_pr&1u) || pr!=native_hook_return() ||
       (sp&3u) || sp<KUI_VMU_NATIVE_OWNER_STACK_LOW || sp>KUI_VMU_NATIVE_OWNER_STACK_HIGH ||
       !kui_vmu_native_heap_preallocate(&lease,native_read,NULL,1u))
#endif
        native_report(5u,c->entry_sp);
#if KUI_NATIVE_GAME_STACK
    if(in_game) native_game_stack_unset(game.low,game.high);
#endif
#if KUI_NATIVE_COLD_PROGRESS_STAGE
    retail_display_line("COLD 21 HEAP ALLOCATION BEGIN");
#endif
#if KUI_NATIVE_CURRENT_BOTTOM_HEAP
    struct kui_vmu_native_heap_budget budget;
    native_budget_prepare(&lease,&budget);
    native_allocate_bottom(&lease);
    native_budget_publish(&lease,&budget);
#if KUI_NATIVE_EXIT_J
    native_uefa_prepare(&lease);
#endif
#else
    void *(*allocate)(uint32_t)=(void *(*)(uint32_t))(uintptr_t)native_heap.allocate;
    c->lease=(uint32_t)(uintptr_t)allocate(lease.lease_bytes);
    __asm__ volatile("stc sr,%0":"=r"(sr));
    code_sha(digest);
    if(((sr>>4)&15u)!=15u || memcmp(digest,native_heap_code_sha,sizeof(digest)) ||
       !kui_vmu_native_heap_postallocate(&lease,native_read,NULL,1u,c->lease) ||
       !kui_vmu_native_heap_lease_valid(&lease,native_read,NULL,1u))
        native_report(6u,c->lease);
#endif
    c->status=KUI_VMU_OBS_BOOT_LEASED;
#if KUI_NATIVE_COLD_PROGRESS_STAGE
    retail_display_line("COLD 22 HEAP ALLOCATION VERIFIED");
#endif
#if KUI_VMU_NATIVE_WORKER_PROBE
    native_worker_run(&lease);
#elif KUI_VMU_NATIVE_PASSIVE_PROBE
    native_passive_run(&lease);
#else
    native_report(7u,lease.lease_bytes);
#endif
}
#if KUI_STAGE_HOOK_PUTBACK
/* The last statement of the relay (operand cache off): the low area as
 * armed, its checksum and the selected reader's variables. */
static void __attribute__((noipa)) hook_putback_take(void) {
    const struct native_low_bindings *low=native_low_bindings();
    volatile struct hook_putback_block *b=hook_putback_p2();
    volatile uint32_t *copy=hook_putback_copy_p2();
    const volatile uint32_t *ram=(const volatile uint32_t *)(uintptr_t)(KUI_PUTBACK_BASE|UINT32_C(0x20000000));
    for(uint32_t i=0;i<KUI_PUTBACK_WORDS;++i)copy[i]=ram[i];
    b->layout.variables=kui_native_reader_uses_sdk(manifest.reader)?
        KUI_PUTBACK_SDK_VARIABLES:KUI_PUTBACK_LEGACY_VARIABLES;
    b->layout.control=low->control;b->layout.control_bytes=sizeof(struct kui_vmu_observe_boot_control);
    /* The heap original's first four words only: set at arming, read only
     * by the hook. Words 4-7 carry Time Stalkers' deferred clear, written
     * by native_preclear_hook before the hook. */
    b->layout.original=low->heap_original;b->layout.original_bytes=16u;
    struct kui_putback_layout layout={b->layout.variables,b->layout.control,b->layout.control_bytes,
        b->layout.original,b->layout.original_bytes};
    if(!kui_putback_layout_valid(&layout) || b->heap_hook!=low->heap_hook || !b->slot || !b->stack)
        native_report(2u,UINT32_C(0x50424b31));
    b->crc=kui_stage_crc32(0u,(const void *)(uintptr_t)copy,KUI_PUTBACK_BYTES);
    b->armed=HOOK_PUTBACK_ARMED;
}
static bool hook_putback_copy_ok(const volatile uint32_t *copy) {
    volatile struct hook_putback_block *b=hook_putback_p2();
    return b->armed==HOOK_PUTBACK_ARMED &&
        kui_stage_crc32(0u,(const void *)(uintptr_t)copy,KUI_PUTBACK_BYTES)==b->crc;
}
/* The entry's C part, on the installer stack with BL held. */
void kui_native_hook_putback_run(void) {
    volatile struct hook_putback_block *b=hook_putback_p2();
    bool again=b->outcome!=0u;
    if(!again) {
        /* From here the slot holds what today's build has at this moment. */
        uint32_t slot=b->slot,hook=b->heap_hook;
        *(volatile uint32_t *)(uintptr_t)slot=hook;
        native_publish(slot);
        if(native_word(slot|UINT32_C(0x20000000))!=hook) native_report(2u,slot);
    }
    struct kui_putback_layout layout={b->layout.variables,b->layout.control,b->layout.control_bytes,
        b->layout.original,b->layout.original_bytes};
    volatile uint32_t *cpu=(volatile uint32_t *)(uintptr_t)KUI_PUTBACK_BASE;
    const volatile uint32_t *ram=(const volatile uint32_t *)(uintptr_t)(KUI_PUTBACK_BASE|UINT32_C(0x20000000));
    const volatile uint32_t *copy=hook_putback_copy_p2();
    struct kui_putback_result r;
#if KUI_NATIVE_GAME_STACK
    /* docs/cdda-magforce-stack-spec.md 2.3: the game window when it holds the
     * caller's stack pointer, otherwise today's choice. */
    uint32_t game_sp=b->game_sp;
    struct kui_native_stack_window game=native_game_window();
    bool in_game=kui_native_stack_in(game_sp,game.low,game.high);
    struct kui_native_stack_window window=kui_native_game_putback_window(game_sp,game);
    kui_putback_run(cpu,ram,copy,&layout,game_sp,window.low,window.high,again,hook_putback_copy_ok,&r);
#elif KUI_NATIVE_TOP_STACK
    uint32_t game_sp=b->game_sp;
    struct kui_native_stack_window window=kui_native_putback_window(game_sp);
    kui_putback_run(cpu,ram,copy,&layout,game_sp,window.low,window.high,again,hook_putback_copy_ok,&r);
#else
    kui_putback_run(cpu,ram,copy,&layout,b->game_sp,KUI_VMU_NATIVE_OWNER_STACK_LOW,
        KUI_VMU_NATIVE_OWNER_STACK_HIGH,again,hook_putback_copy_ok,&r);
#endif
    b->outcome=r.outcome;b->result.outcome=r.outcome;b->result.words=r.words;
    b->result.variables=r.variables;b->result.armed=r.armed;b->result.first=r.first;b->result.last=r.last;
#if KUI_NATIVE_GAME_STACK
    if(r.outcome!=KUI_PUTBACK_RESTORED) {
        if(in_game) native_game_stack_set(r.outcome,game.low,game.high);
        return;
    }
#else
    if(r.outcome!=KUI_PUTBACK_RESTORED)return;
#endif
    kui_native_passive_publish(KUI_PUTBACK_BASE,KUI_PUTBACK_END);
    uint32_t left=kui_putback_left(cpu,ram,copy,&layout,r.armed!=0u);
    if(left) stopped("LOW AREA PUT BACK FAILED - PHOTO THEN POWER OFF",left);
    retail_display_line("LOW AREA PUT BACK BEFORE HEAP HOOK");
    retail_display_values("WORDS  FIRST  LAST  VARIABLES",
        (const uint32_t[4]){r.words,r.first,r.last,r.variables},4u);
    retail_display_pause(60u);
#if KUI_NATIVE_GAME_STACK
    if(in_game) native_game_stack_set(r.outcome,game.low,game.high);
#endif
}
#endif
#ifndef NATIVE_ARMED_HEAP_HOOK
#define NATIVE_ARMED_HEAP_HOOK NATIVE_LOW_HEAP_HOOK
#endif
#if KUI_STAGE_HOOK_PUTBACK
#define NATIVE_ARMED_HEAP_HOOK_OF(low) NATIVE_ARMED_HEAP_HOOK
#else
#define NATIVE_ARMED_HEAP_HOOK_OF(low) (low)->heap_hook
#endif
#if KUI_NATIVE_CURRENT_BOTTOM_HEAP && !KUI_NATIVE_PHYSICAL_DISC
#include "vmu_native_preclear_stage.inc"
#endif
#if KUI_NATIVE_DUAL_READERS
static void __attribute__((noipa)) native_arm_heap_hook(const uint32_t *frame) {
    const struct native_low_bindings *low=native_low_bindings();
    volatile struct kui_vmu_observe_boot_control *c=(void *)(uintptr_t)
        (low->control+UINT32_C(0x20000000));
    for(unsigned i=0;i<sizeof(*c)/4u;i++)
        if(((volatile uint32_t *)c)[i]) native_report(2u,low->control+4u*i);
    volatile uint32_t *original=(volatile uint32_t *)(uintptr_t)
        (low->heap_original+UINT32_C(0x20000000));
    for(unsigned i=0;i<8u;i++) if(original[i]) native_report(2u,low->heap_original+4u*i);
    if(native_word(native_heap.initializer_slot)!=native_heap.initializer_target) native_report(2u,native_heap.initializer_slot);
    *original=native_heap.initializer_target;
    original[1]=native_call.entry_begin;original[2]=native_call.entry_bytes;
    original[3]=native_call.return_pr&0x1fffffffu;
#if KUI_NATIVE_CURRENT_BOTTOM_HEAP && !KUI_NATIVE_PHYSICAL_DISC
    c->installer=native_preclear_installer();
#else
    c->installer=(uint32_t)(uintptr_t)kui_vmu_observe_stage_install;
#endif
    c->stage_stack=(uint32_t)(uintptr_t)(native_installer_stack+sizeof(native_installer_stack)-32u);
    c->status=KUI_VMU_OBS_BOOT_ARMED;
#if KUI_STAGE_HOOK_PUTBACK
    /* docs/cdda-hook-putback.md: the slot leads to the put-back entry,
     * which writes low->heap_hook back into it before entering the hook. */
    hook_putback_arm(low,native_heap.initializer_slot);
#endif
    *(volatile uint32_t *)(uintptr_t)native_heap.initializer_slot=NATIVE_ARMED_HEAP_HOOK_OF(low);
    native_publish(native_heap.initializer_slot);
    if(native_word(native_heap.initializer_slot|UINT32_C(0x20000000))!=NATIVE_ARMED_HEAP_HOOK_OF(low))
        native_report(2u,native_heap.initializer_slot);
    ((uint32_t *)(uintptr_t)frame)[5]=low->return_hook;
}
/* native_arm_heap_hook's counterpart for a fixed arena. The borrowed literal
 * holds the planned target; it receives the trampoline, and the low heap hook
 * returns into the trampoline rather than to the borrowed call's caller. */
static void __attribute__((noipa)) native_arm_fixed_call(const uint32_t *frame) {
    const struct native_low_bindings *low=native_low_bindings();
    volatile struct kui_vmu_observe_boot_control *c=(void *)(uintptr_t)
        (low->control+UINT32_C(0x20000000));
    for(unsigned i=0;i<sizeof(*c)/4u;i++)
        if(((volatile uint32_t *)c)[i]) native_report(2u,low->control+4u*i);
    volatile uint32_t *original=(volatile uint32_t *)(uintptr_t)
        (low->heap_original+UINT32_C(0x20000000));
    for(unsigned i=0;i<8u;i++) if(original[i]) native_report(2u,low->heap_original+4u*i);
    uint32_t slot=native_heap.initializer_slot,hook=(uint32_t)(uintptr_t)kui_native_fixed_call_hook;
    if(!native_fixed || native_word(slot)!=native_fixed_hook.target) native_report(2u,slot);
    retail_display_line(native_arena?"RAM ARENA LEASE FROM REVIEWED RAM MAP":
        "FIXED RAM ARENA FROM REVIEWED RAM MAP");
    *original=native_arena?(uint32_t)(uintptr_t)kui_native_fixed_call_noop:native_heap.initializer_target;
    original[1]=native_call.entry_begin;original[2]=native_call.entry_bytes;
    original[3]=native_hook_return();
#if KUI_STAGE_HOOK_PUTBACK
    /* The literal still gets the reader's hook; the trampoline's second
     * call goes to the put-back entry. */
    hook_putback_arm(low,slot);
    native_fixed_call=(struct native_fixed_call){low->heap_hook,native_call.entry_begin,
        native_call.entry_bytes,native_fixed_hook.target,slot,(uint32_t)(uintptr_t)kui_native_hook_putback};
#else
    native_fixed_call=(struct native_fixed_call){low->heap_hook,native_call.entry_begin,
        native_call.entry_bytes,native_fixed_hook.target,slot};
#endif
    c->installer=(uint32_t)(uintptr_t)kui_vmu_observe_stage_install;
    c->stage_stack=(uint32_t)(uintptr_t)(native_installer_stack+sizeof(native_installer_stack)-32u);
    c->status=KUI_VMU_OBS_BOOT_ARMED;
    *(volatile uint32_t *)(uintptr_t)slot=hook;
    native_publish(slot);
    if(native_word(slot|UINT32_C(0x20000000))!=hook) native_report(2u,slot);
    ((uint32_t *)(uintptr_t)frame)[5]=low->return_hook;
}
#endif
#if KUI_SMASH_NATIVE_CHILD
#include "smash_native_child_stage.inc"
#if KUI_SMASH_NATIVE_MENU
#include "smash_native_return_stage.inc"
#endif
#endif
#if KUI_NATIVE_CACHED_EXTENT && KUI_VMU_NATIVE_PASSIVE_PROBE
#include "native_cold_discovery.inc"
extern bool kui_native_stage_cached_discover_image(const void *,size_t,uint32_t,uint32_t *);
#endif
void kui_retail_stage_relay(const uint32_t *frame,uint32_t ccr) {
#if KUI_SMASH_PHASE_DIAGNOSTIC
    kui_smash_phase_stage_mark(KUI_SMASH_PHASE_RELAY_BEGIN);
#endif
#if KUI_VMU_NATIVE_WORKER_PROBE || KUI_VMU_NATIVE_PASSIVE_PROBE
    retail_display_restore(&display);
    retail_display_line("BOOTSTRAP 2 RETURNED");
    retail_display_line("VERIFYING EXECUTABLE AND RESIDENT");
#endif
#if KUI_NATIVE_COLD_PROGRESS_STAGE
    retail_display_line("COLD 01 BASE RELAY BEGIN");
#endif
    kui_native_heap_base_relay(frame,ccr);
#if KUI_SMASH_PHASE_DIAGNOSTIC
    kui_smash_phase_stage_mark(KUI_SMASH_PHASE_RELAY_VERIFIED);
#endif
#if KUI_SMASH_NATIVE_CHILD && !KUI_SMASH_NATIVE_GIN_ADOPT
    /* Base relay has verified the complete immutable original image first. */
    smash_native_stage_frame(frame);
#endif
#if KUI_NATIVE_COLD_PROGRESS_STAGE
    retail_display_line("COLD 02 BASE RELAY VERIFIED");
#endif
    /* The matched control uses the same reader, bootstrap verification and
     * owner CPU/cache restoration, but never arms a native hook or lease.
     * Storage preparation has independently taken its no-VMU branch. */
    if(native_runtime_mode()==KUI_VMU_NATIVE_MODE_CONTROL) {
        retail_display_line("NATIVE VMU CONTROL / NO VIRTUAL CARD");
#if KUI_SMASH_NATIVE_GIN_ADOPT
        smash_native_gin_restore_arguments();
#endif
        return;
    }
    if((manifest.storage_transport!=KUI_STORAGE_SCI
#if KUI_NATIVE_VMU_ONLY
        && manifest.storage_transport!=KUI_STORAGE_SCIF
#endif
       ) ||
#if KUI_VMU_NATIVE_BACKGROUND
       (manifest.reader!=KUI_RETAIL_READER_ASYNC && manifest.reader!=KUI_RETAIL_READER_ASYNC_EAGER) ||
#else
       manifest.reader!=KUI_RETAIL_READER_STANDARD ||
#endif
       (manifest.flags&(KUI_RETAIL_IMAGE_CD|KUI_RETAIL_IMAGE_SCRAMBLED)) ||
       !kui_retail_observe_native_ip((const uint8_t *)(uintptr_t)KUI_RETAIL_IP_ADDRESS))
        native_report(1u,manifest.storage_transport);
#if defined(KUI_TOY_EXP_LEASE) && KUI_TOY_EXP_LEASE
    /* Check the entire verified file before shrinking its live extent.
     * The direct tail path still verifies the suffix and prefix SHA-256. */
    if(!kui_native_exp_lease_program(exec_bytes,boot_crc)) {
        retail_display_restore(&display);
        retail_display_line("CD MUSIC FOR EXPENDABLE US AND EUROPE");
        retail_display_hex("PROGRAM CRC32",boot_crc);
        stopped("EXPENDABLE READER REFUSED THE PROGRAM",exec_bytes);
    }
#elif KUI_TOY_CART_LEASE
    /* The CART lease reader (kui/native_cart_lease.h) runs two programs
     * only: the whole loaded file, as the base relay has just verified it,
     * by its size and CRC-32. Any other stops here, before a hook or a
     * lease, on a page that says why. */
    if(!kui_native_cart_lease_program(exec_bytes,boot_crc)) {
        retail_display_restore(&display);
        retail_display_line("CD MUSIC READER FOR CART AND SPEED RACING");
        retail_display_line("THIS PROGRAM IS NEITHER OF THE TWO");
        retail_display_hex("PROGRAM CRC32",boot_crc);
        stopped("CART LEASE READER REFUSED THE PROGRAM",exec_bytes);
    }
#endif
/* The base relay has verified the entire loaded file, including any
     * appended bootstrap. Only a caller-proven reclaimed suffix may cease
     * being part of the live executable before immutable native discovery.
     * This changes neither the loaded bytes nor the source CRC contract. */
    size_t program_bytes;
#if KUI_NATIVE_STAGE_FAST_SCAN
    retail_display_line("VERIFYING EXECUTABLE LIFETIME EXTENT");
#endif
#if KUI_NATIVE_CACHED_EXTENT
    /* Stage-only wrapper: exact same pure proof, with operand caching only
     * during that proof. It publishes RAM before restoring the relay CCR. */
    extern bool kui_vmu_native_cached_extent(const void *,size_t,uint32_t,size_t *);
#define native_program_extent kui_vmu_native_cached_extent
#else
#define native_program_extent kui_vmu_native_program_extent
#endif
#if KUI_NATIVE_COLD_PROGRESS_STAGE
    retail_display_line("COLD 03 EXECUTABLE EXTENT BEGIN");
#endif
    if(!native_program_extent((const void *)(uintptr_t)KUI_RETAIL_EXEC_ADDRESS,
       exec_bytes,KUI_RETAIL_EXEC_ADDRESS,&program_bytes)) native_report(2u,13u);
#undef native_program_extent
#if KUI_NATIVE_COLD_PROGRESS_STAGE
    retail_display_line("COLD 04 EXECUTABLE EXTENT VERIFIED");
#endif
    if(program_bytes!=exec_bytes) retail_display_line("VERIFIED RECLAIMED EXECUTABLE SUFFIX");
#if KUI_NATIVE_ZERO_TAIL
    const uint32_t whole_bytes=program_bytes==exec_bytes?exec_bytes:0u;
#endif
    exec_bytes=(uint32_t)program_bytes;
#if KUI_VMU_NATIVE_CACHE_PROBE
#if KUI_NATIVE_STAGE_FAST_SCAN
    retail_display_line("VERIFYING NATIVE CACHE AND IMAGE SHA256");
#endif
#if KUI_NATIVE_COLD_PROGRESS_STAGE
    retail_display_line("COLD 05 NATIVE RESOLUTION BEGIN");
#endif
#if KUI_SMASH_PHASE_DIAGNOSTIC
    kui_smash_phase_stage_mark(KUI_SMASH_PHASE_RESOLVE_BEGIN);
#endif
#if KUI_NATIVE_ZERO_TAIL
    /* docs/cdda-f1-later-round-1-spec.md 3.6: a record over a zero tail's
     * prefix, only for the whole file and only where the tail is the
     * start-up stack's empty memory; any other record replays as today. */
    if(whole_bytes) native_zero_tail_select();
    bool mapping_cached=native_resolution_replay();
    if(!mapping_cached && native_zero_tail) {exec_bytes=whole_bytes;native_zero_tail=false;}
#if KUI_NATIVE_DIRECT_TAIL
    if(!mapping_cached && native_direct_tail) {exec_bytes=whole_bytes;native_direct_tail=NULL;}
#endif
#else
    bool mapping_cached=native_resolution_replay();
#endif
#if KUI_STAGE_VIVA_STACK
    /* docs/cdda-viva-stack-spec.md 4.1: the IP write and the memory-fit
     * row are for one program. The replayed record's SHA-256 is the last
     * key: with any other record, or none, the launch stops here. */
    if(viva_stack_ip_edited && (!mapping_cached || !kui_native_viva_start(&native_cached_resolution) ||
       !kui_native_viva_stack_image(native_cached_resolution.driver.image_sha256,
           native_cached_resolution.driver.image_bytes)))
        relay_stopped("VIVA STACK WITHOUT ITS RECORD",exec_bytes);
#endif
#if defined(KUI_NATIVE_B1_ARENA) && KUI_NATIVE_B1_ARENA
    /* docs/cdda-b1-build-spec.md 4, commit 2: K-UI always sends this reader
     * the record, and its replay proved the whole image and the exact row.
     * Any other launch stops here: nothing is scanned, no pool is used. */
    if(!mapping_cached || !native_arena) relay_stopped("B1 READER WITHOUT ITS RECORD",exec_bytes);
#endif
#if defined(KUI_NATIVE_VRALLY) && KUI_NATIVE_VRALLY
    /* docs/cdda-v-rally-study.md: these two places are the start of the
     * game's own heap. They are free only when the game's memory-fit row is
     * the one matched above and will still apply at the hand-over. */
    {
        const uint32_t place=native_call.entry_begin&UINT32_C(0x1fffffff);
        const struct kui_game_vga_edit *edits=place==UINT32_C(0x0c35fa80)?kui_memory_fit_vrally_us:
            place==UINT32_C(0x0c35f360)?kui_memory_fit_vrally2_eu:NULL;
        if(edits && (!native_memory_fit_profile || native_memory_fit_profile->edits!=edits ||
           !kui_game_memory_fit_expected(native_memory_fit_profile,
               (const uint8_t *)(uintptr_t)KUI_RETAIL_EXEC_ADDRESS,exec_bytes)))
            relay_stopped("HEAP START NOT MOVED",exec_bytes);
    }
#endif
#if defined(KUI_NATIVE_QUAKE3) && KUI_NATIVE_QUAKE3
    /* docs/pack-quake3-cdda-spec.md 5.3: this place is the start of the
     * game's own pool. It is free only when the game's memory-fit row is the
     * one matched above and will still apply at the hand-over. */
    if((native_call.entry_begin&UINT32_C(0x1fffffff))==UINT32_C(0x0c54b460) &&
       (!native_memory_fit_profile || native_memory_fit_profile->edits!=kui_memory_fit_quake3_us ||
        !kui_game_memory_fit_expected(native_memory_fit_profile,
            (const uint8_t *)(uintptr_t)KUI_RETAIL_EXEC_ADDRESS,exec_bytes)))
        relay_stopped("HEAP START NOT MOVED",exec_bytes);
#endif
    if(mapping_cached) retail_display_line("USING VERIFIED NATIVE MAPPING CACHE");
    else {
        retail_display_line("NO MATCHING NATIVE CACHE - SCANNING");
#endif
#if KUI_NATIVE_CACHED_EXTENT && KUI_VMU_NATIVE_PASSIVE_PROBE
    retail_display_line("RESOLVING MAPLE DRIVER AND BUFFER LAYOUT");
    /* A missed saved mapping still receives the shared immutable-proof
     * cache policy. Every recognition predicate and complete source hash
     * remains; private outputs become visible before live SDK checks. */
    uint32_t detail=0u;
    if(!kui_native_stage_cached_discover_image((const void *)(uintptr_t)KUI_RETAIL_EXEC_ADDRESS,
       exec_bytes,KUI_RETAIL_EXEC_ADDRESS,&detail))native_report(2u,detail);
    native_passive_prepare_finish();
#else
#if KUI_VMU_NATIVE_PASSIVE_PROBE
    retail_display_line("RESOLVING MAPLE DRIVER AND BUFFER LAYOUT");
    if(!kui_vmu_native_discover_layout((const void *)(uintptr_t)KUI_RETAIL_EXEC_ADDRESS,
       exec_bytes,KUI_RETAIL_EXEC_ADDRESS,&native_driver,&passive_layout)) native_report(2u,10u);
    int driver=KUI_VMU_NATIVE_RESOLVED;
#else
#if KUI_VMU_NATIVE_WORKER_PROBE
    retail_display_line("SCANNING MAPLE DRIVER AND IMAGE HASH");
#endif
    int driver=kui_vmu_native_discover((const void *)(uintptr_t)KUI_RETAIL_EXEC_ADDRESS,
        exec_bytes,KUI_RETAIL_EXEC_ADDRESS,&native_driver);
#endif
#if KUI_VMU_NATIVE_WORKER_PROBE || KUI_VMU_NATIVE_PASSIVE_PROBE
    retail_display_line("SCANNING ALLOCATOR FAMILY");
#endif
    int heap=kui_vmu_native_heap_discover((const void *)(uintptr_t)KUI_RETAIL_EXEC_ADDRESS,
        exec_bytes,KUI_RETAIL_EXEC_ADDRESS,&native_heap);
#if KUI_NATIVE_DUAL_READERS
    /* No SDK allocator at all: only a reviewed arena plan for this exact
     * executable can provide the lease. */
    if(driver==KUI_VMU_NATIVE_RESOLVED && heap==KUI_VMU_NATIVE_HEAP_NONE && native_arena_plan_bind(false))
        retail_display_line("NO SDK ALLOCATOR - REVIEWED RAM ARENA");
    else if(driver!=KUI_VMU_NATIVE_RESOLVED || heap!=KUI_VMU_NATIVE_HEAP_FOUND)
        native_report(2u,heap==KUI_VMU_NATIVE_HEAP_FOUND?0u:(uint32_t)heap);
    if(!(native_arena || (native_heap.initializer_slot?kui_vmu_native_heap_call_discover((const void *)(uintptr_t)KUI_RETAIL_EXEC_ADDRESS,
         exec_bytes,&native_heap,&native_call):native_fixed_plan_bind(false))) ||
       !allocation_safe(NATIVE_CALL_POOL_BEGIN(native_call.entry_begin),native_call.entry_bytes))
        native_report(2u,native_heap.initializer_slot);
#else
    if(driver!=KUI_VMU_NATIVE_RESOLVED || heap!=KUI_VMU_NATIVE_HEAP_FOUND ||
       !native_heap.initializer_slot) native_report(2u,heap==KUI_VMU_NATIVE_HEAP_FOUND?0u:(uint32_t)heap);
    if(!kui_vmu_native_heap_call_discover((const void *)(uintptr_t)KUI_RETAIL_EXEC_ADDRESS,
       exec_bytes,&native_heap,&native_call) || !allocation_safe(NATIVE_CALL_POOL_BEGIN(native_call.entry_begin),native_call.entry_bytes))
        native_report(2u,native_heap.initializer_slot);
#endif
#if KUI_VMU_NATIVE_PASSIVE_PROBE
    /* Layout already shares the driver's one fresh immutable-image pass. */
    retail_display_line("CHECKING DISPLACED INSTRUCTION WINDOW");
    native_passive_prepare();
#endif
#endif /* uncached original discovery or shared immutable cached discovery */
#if KUI_VMU_NATIVE_CACHE_PROBE
    }
#endif
#if KUI_SMASH_NATIVE_MENU
    /* Replay and discovery both just hashed their own immutable program.
     * This adapter requires that hash to cover the complete original MDE;
     * a reclaimed prefix never stands in for the whole executable owner.
     * Argument patches and every native hook/worker binding follow below. */
    if(!smash_native_complete_source_owner())
        native_report(2u,UINT32_C(0x534f5731));
#endif
#if KUI_NATIVE_CURRENT_BOTTOM_HEAP && !KUI_NATIVE_PHYSICAL_DISC
    native_preclear_prepare();
#endif
#if KUI_NATIVE_EXIT_J && KUI_NATIVE_CURRENT_BOTTOM_HEAP
    native_rush_prepare();
#endif
    code_sha(native_heap_code_sha);
#if KUI_SMASH_PHASE_DIAGNOSTIC
    kui_smash_phase_stage_mark(KUI_SMASH_PHASE_RESOLVE_DONE);
#endif
#if KUI_NATIVE_COLD_PROGRESS_STAGE
    retail_display_line("COLD 06 NATIVE RESOLUTION VERIFIED");
#endif
#if KUI_NATIVE_STAGE_FAST_SCAN
    retail_display_line("NATIVE DISCOVERY COMPLETE - ARMING HOOK");
#endif
#if KUI_NATIVE_DUAL_READERS
    if(native_fixed) native_arm_fixed_call(frame);
    else native_arm_heap_hook(frame);
#else
    volatile struct kui_vmu_observe_boot_control *c=control();
    for(unsigned i=0;i<sizeof(*c)/4u;i++)
        if(((volatile uint32_t *)c)[i]) native_report(2u,KUI_VMU_OBSERVE_LOW_CONTROL+4u*i);
    volatile uint32_t *original=(volatile uint32_t *)(uintptr_t)
        (KUI_VMU_NATIVE_HEAP_ORIGINAL+UINT32_C(0x20000000));
    for(unsigned i=0;i<8u;i++) if(original[i]) native_report(2u,KUI_VMU_NATIVE_HEAP_ORIGINAL+4u*i);
    if(native_word(native_heap.initializer_slot)!=native_heap.initializer_target) native_report(2u,native_heap.initializer_slot);
    *original=native_heap.initializer_target;
    original[1]=native_call.entry_begin;original[2]=native_call.entry_bytes;
    original[3]=native_call.return_pr&0x1fffffffu;
#if KUI_NATIVE_CURRENT_BOTTOM_HEAP && !KUI_NATIVE_PHYSICAL_DISC
    c->installer=native_preclear_installer();
#else
    c->installer=(uint32_t)(uintptr_t)kui_vmu_observe_stage_install;
#endif
    c->stage_stack=(uint32_t)(uintptr_t)(native_installer_stack+sizeof(native_installer_stack)-32u);
    c->status=KUI_VMU_OBS_BOOT_ARMED;
    *(volatile uint32_t *)(uintptr_t)native_heap.initializer_slot=KUI_VMU_OBSERVE_LOW_HEAP_HOOK;
    native_publish(native_heap.initializer_slot);
    if(native_word(native_heap.initializer_slot|UINT32_C(0x20000000))!=KUI_VMU_OBSERVE_LOW_HEAP_HOOK)
        native_report(2u,native_heap.initializer_slot);
    ((uint32_t *)(uintptr_t)frame)[5]=KUI_VMU_OBSERVE_LOW_RETURN_HOOK;
#endif
#if KUI_NATIVE_CURRENT_BOTTOM_HEAP && !KUI_NATIVE_PHYSICAL_DISC
    native_preclear_arm();
#endif
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
    /* The fourth entry is already terminal before resuming the initial
     * executable, including if that executable itself enters the extra CRT
     * path before reaching the allocator hook. */
    if(!native_crt_bootstrap_prearm()) native_report(2u,0x48u);
#endif
#if KUI_SMASH_NATIVE_CHILD
    /* Immutable SDK/heap/exit discovery and hook preparation are complete. */
#if KUI_SMASH_NATIVE_GIN_ADOPT
    smash_native_gin_restore_arguments();
    kui_smash_native_return_stage_publish();
#else
    smash_native_stage_arguments();
#endif
#endif
#if KUI_SMASH_PHASE_DIAGNOSTIC
    kui_smash_phase_stage_mark(KUI_SMASH_PHASE_NATIVE_READY);
#if !KUI_SMASH_PHASE_TEXT
    smash_phase_stage_report();
#endif
#endif
#if KUI_STAGE_HOOK_PUTBACK
    /* docs/cdda-hook-putback.md: the copy is the relay's last statement. */
    hook_putback_take();
#endif
}

#if KUI_SMASH_PHASE_TEXT
#include "kui/smash_phase_file.h"
#include "kui/smash_phase_text.h"
__asm__(".section .rodata.smash_phase_text,\"a\"\n.balign 4\n"
    ".global __smash_phase_text_capability\n__smash_phase_text_capability:\n"
    ".ascii \"KUISTXT1\"\n.long 1,16\n.previous\n");
static char smash_phase_text_buffer[KUI_SMASH_PHASE_TEXT_BYTES];
static void smash_phase_stage_text_write(void) {
    const struct kui_smash_phase_session_stats *session=NULL;
#if KUI_SMASH_CARD_SESSION
    struct kui_smash_phase_session_stats session_stats;
    smash_card_session_phase_stats(&session_stats);session=&session_stats;
#endif
    if(smash_phase_fault || !kui_smash_phase_text_format_session(smash_phase_text_buffer,
        &kui_smash_phase_stage_trace,KUI_BUILD_ID,kui_smash_native_menu_name(smash_menu_seed.selection),
        &native_persist_work.filesystem.stats,smash_phase_io,session))
        stopped("NATIVE TEXT TIMING INVALID",smash_phase_fault);
    const struct kui_smash_menu_loader_seed *p=&smash_return_seed.outer;
    const struct kui_smash_menu_capsule_runs outer={p->first_lba,p->first_blocks,p->second_lba,p->block_count};
    struct kui_smash_phase_file_stats stats;
    enum kui_smash_phase_file_result result=kui_smash_phase_file_write(&card,&manifest,
        &native_persist_profile,&outer,1u,KUI_BUILD_ID,smash_phase_text_buffer,&stats);
    if(result==KUI_SMASH_PHASE_FILE_CARD_FAULT)
        stopped("NATIVE TEXT REPORT CARD FAULT",stats.detail);
    /* Missing/refused report is best effort. It never grants a storage
     * recovery or suppresses the ordinary launch/card failure checks. */
}
#endif
