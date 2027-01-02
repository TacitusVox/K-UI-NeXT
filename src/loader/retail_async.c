/* SPDX-License-Identifier: GPL-3.0-only
 * Original K-UI background game reader (see retail_async.h). The stream
 * sequence is the one the SCI async probe proved on the console. */
#include "kui/toy_test_build.h"
#include "kui/native_readahead.h"
#include "retail_async.h"
#include "kui/native_standalone_foreground.h"
#include "kui/native_sci_priority.h"
#include "kui/native_sdk_sci_runtime.h"
#include "kui/smash_menu_loader.h"
#ifdef KUI_RETAIL_CE
#include "kui/retail_ce_payload_copy.h"
#endif
#if KUI_SMASH_MENU_LOADER
#include "smash_menu_handoff_symbols.h"
#include "kui/smash_menu_music.h"
#endif
#if KUI_NATIVE_GD_VRAM_DMA
#include "kui/retail_vram_dma.h"
#include "retail_vram_copy.h"
#endif
#if KUI_NATIVE_GD_WAVE_DMA
#if !KUI_NATIVE_STANDALONE_FOREGROUND && !KUI_BG_RUN
#error "Wave-memory DMA needs the foreground or the run reader: delivery only inside masked GD calls"
#endif
#include "kui/retail_wave_dma.h"
__asm__(".global __kui_native_gd_wave_dma\n.set __kui_native_gd_wave_dma,1\n");
#endif
#if KUI_NATIVE_GD_MMU_BUFFERS && \
    (!KUI_NATIVE_STANDALONE_FOREGROUND || !KUI_NATIVE_OCRAM_BOOTSTRAP || \
     !KUI_NATIVE_REQUEST_TIMING || KUI_NATIVE_PACED_CHECK || defined(KUI_RETAIL_CE))
#error "MMU foreground counter elision requires its unpaced native OCRAM profile"
#endif
#if KUI_NATIVE_STANDALONE_FOREGROUND
__asm__(".global __kui_native_standalone_foreground_resident\n"
        ".set __kui_native_standalone_foreground_resident,1\n");
#endif
#if KUI_NATIVE_STANDALONE_READER
__asm__(".global __kui_native_standalone_reader_resident\n"
        ".set __kui_native_standalone_reader_resident,1\n");
#endif
#if KUI_NATIVE_READAHEAD && (!KUI_NATIVE_SDK_SCI_ROUTE || !KUI_VMU_NATIVE_BACKGROUND || defined(KUI_RETAIL_CE))
#error "Native read-ahead requires the separate SDK SCI route and retained native lease"
#endif
#if KUI_NATIVE_READAHEAD
__asm__(".global __kui_native_readahead_resident\n.set __kui_native_readahead_resident,1\n");
#endif
#if KUI_NATIVE_IRQ_REARM && ((!KUI_NATIVE_REQUEST_TIMING && !KUI_NATIVE_SESSION_CONTROLS) || !KUI_RETAIL_NATIVE_HYBRID || defined(KUI_RETAIL_CE))
#error "Native IRQ rearm diagnostics require the hybrid request-timing counter profile"
#endif
#if KUI_NATIVE_IRQ_REARM && (KUI_NATIVE_PACED_CHECK || KUI_NATIVE_TIMED_PUMP)
#error "IRQ rearm uses full CHECK supply and owns its two diagnostic words"
#endif
#if KUI_NATIVE_PACED_CHECK && (!KUI_NATIVE_REQUEST_TIMING || !KUI_RETAIL_NATIVE_HYBRID || defined(KUI_RETAIL_CE))
#error "Paced CHECK requires native hybrid request-timing counter ownership"
#endif
#if KUI_NATIVE_READER_DIAGNOSTIC
#if !KUI_RETAIL_NATIVE_HYBRID
#error "Reader timing requires the unused native hybrid scheduler counters"
#endif
__asm__(".global __kui_native_reader_stall_resident\n"
        ".set __kui_native_reader_stall_resident,1\n");
#if KUI_NATIVE_COOP_PUMP
__asm__(".global __kui_native_cooperative_resident\n.set __kui_native_cooperative_resident,1\n");
#if KUI_NATIVE_IRQ_REARM
__asm__(".global __kui_native_irq_rearm_resident\n.set __kui_native_irq_rearm_resident,1\n");
#endif
#if KUI_NATIVE_LOADER_TIMELINE
__asm__(".global __kui_native_loader_timeline_resident\n.set __kui_native_loader_timeline_resident,1\n");
#if KUI_NATIVE_SDK_SCI_ROUTE
__asm__(".global __kui_native_sdk_sci_route_resident\n.set __kui_native_sdk_sci_route_resident,1\n");
#if KUI_NATIVE_SDK_SCI_STRUCTURAL
__asm__(".global __kui_native_sdk_sci_structural_resident\n.set __kui_native_sdk_sci_structural_resident,1\n");
#endif
#endif
#if KUI_NATIVE_SCI_PRIORITY7
__asm__(".global __kui_native_sci_priority7_resident\n.set __kui_native_sci_priority7_resident,7\n");
#endif
#endif
#if KUI_NATIVE_PACED_CHECK
__asm__(".global __kui_native_paced_resident\n.set __kui_native_paced_resident,1\n");
#endif
#if KUI_NATIVE_TIMED_PUMP
__asm__(".global __kui_native_timed_resident\n.set __kui_native_timed_resident,1\n");
#endif
#endif
#endif
#include "kui/native_stop_step.h"
#include "sci_sd_bus.h"
#include "kui/retail_loader_layout.h"
#include <string.h>
#if KUI_NATIVE_GD_SOUND_READ
#if defined(KUI_RETAIL_CE) || KUI_NATIVE_GD_DMA_STREAM || KUI_NATIVE_GD_VRAM_DMA || KUI_NATIVE_GD_PIO_STREAM || KUI_NATIVE_SESSION_CONTROLS || KUI_NATIVE_GD_MMU_BUFFERS || !KUI_VMU_NATIVE_BACKGROUND
#error "The sound-memory read is the CD music reader's: the native background reader's plain RAM write_out and start"
#endif
#include "kui/native_gd_sound.h"
#endif
#if KUI_ARMADA_CE_STREAM
static void wake(void);
#if !defined(KUI_RETAIL_CE) || !defined(KUI_RETAIL_ASYNC)
#error "Armada streaming SCI hooks require the CE background reader"
#endif
#include "kui/armada_ce_stream_transport.h"
#include "kui/armada_ce_excerpt_entry.h"
static uintptr_t stream_event(uint32_t event,uintptr_t argument) {
    return (uintptr_t)kui_armada_ce_bind_probe(KUI_ARMADA_CE_STREAM_BUS_EVENT,
        event,0,(uint32_t)argument);
}
#endif

#define IPRB UINT32_C(0xffd00008)
/* IPRB bits 7..4 only. Level one normally; the separate timeline experiment
 * uses fixed level seven without changing the game's SR or other levels. */
#define SCI_FIELD 0x00f0u
#define SCI_LEVEL KUI_RETAIL_SCI_PRIORITY_FIELD
/* A fresh CMD18's token can take the card's whole access time. */
#define TOKEN_LIMIT 65536u
#if KUI_RETAIL_NATIVE_HYBRID && defined(KUI_RETAIL_CE)
#error Native DMA batch ceiling must not change the CE reader
#endif
/* Consecutive failures at one block before the read is reported failed;
 * from the POLLED-th on, the block is read by programmed transfers, which
 * cannot overrun however long the game holds the bus. */
#define RETRIES 8u
#define POLLED 2u
/* Blocks each EXEC or CHECK makes sure of since the previous one: X about
 * twice the ordinary reader's two-sector step (the pinned build's), Y a
 * quarter more. */
#define TARGET_X 20u
#define TARGET_Y 25u
#if KUI_BG_TAIL
#if defined(KUI_RETAIL_CE) || !KUI_RETAIL_NATIVE_HYBRID
#error The tail trial is for the native hybrid reader
#endif
/* The tail trial (docs/bgtail-test.md): sectors left at which an EXEC or
 * CHECK waits for the rest of the read. Four 2352-byte sectors span at most
 * 20 card blocks (TARGET_X), so the call's wait is no longer than a call's
 * wait can already be. */
#define TAIL_SECTORS 4u
#endif
#if KUI_BG_TAIL_WIDE
#if defined(KUI_RETAIL_CE) || !KUI_RETAIL_NATIVE_HYBRID || KUI_BG_TAIL || KUI_BG_RUN || KUI_NATIVE_GD_DMA_STREAM
#error The wide tail trial is for the native hybrid reader alone
#endif
/* The wide tail trial (docs/bgwide-test.md): blocks past its own wait an
 * EXEC or CHECK waits for to finish a read. The END split found the
 * interrupt taking a read's last 6.8 blocks on average after the game's last
 * call (docs/bgends-result.md); a call then waits at most 30 blocks (35 for
 * the eager launch), about 10 ms, where it waited at most 20. */
#define TAIL_EXTRA 10u
#endif
/* The GD caller's SR, published by the resident's hook entry. */
extern volatile uint32_t kui_retail_hook_sr;
#if KUI_TOY_SUITE_MOVIE_POLL
extern volatile uint32_t kui_toy_poll_frame;
#endif

#ifdef KUI_RETAIL_CE
/* Windows CE: its MMU control register, and the entries of its interrupt
 * handler table (at kui_retail_ce_kernel[3], indexed by INTEVT / 8) for the
 * SCI's receive error (ERI, INTEVT 0x4E0) and receive (RXI, 0x500). */
#define MMUCR UINT32_C(0xff000010)
#define ERI_ENTRY 0x9cu
#define RXI_ENTRY 0xa0u
extern volatile uint32_t kui_retail_ce_kernel[KUI_RETAIL_CE_KERNEL_WORDS];
extern void kui_retail_ce_isr(void);
#endif
#ifdef KUI_RETAIL_ASYNC_TEST
extern uint32_t kui_retail_async_test_vbr(void);
extern void kui_retail_async_test_set_vbr(uint32_t);
extern uint16_t kui_retail_async_test_read16(uint32_t);
extern void kui_retail_async_test_write16(uint32_t, uint16_t);
#define vbr_get kui_retail_async_test_vbr
#define vbr_set kui_retail_async_test_set_vbr
#define rd16 kui_retail_async_test_read16
#define wr16 kui_retail_async_test_write16
#if defined(KUI_RETAIL_CE) || KUI_NATIVE_READER_DIAGNOSTIC || KUI_NATIVE_GD_WAVE_DMA
extern uint32_t kui_retail_async_test_read32(uint32_t);
#if defined(KUI_RETAIL_CE) || KUI_NATIVE_GD_WAVE_DMA
extern void kui_retail_async_test_write32(uint32_t, uint32_t);
#endif
#define rd32 kui_retail_async_test_read32
#if defined(KUI_RETAIL_CE) || KUI_NATIVE_GD_WAVE_DMA
#define wr32 kui_retail_async_test_write32
#endif
#endif
#else
#if !defined(KUI_RETAIL_CE) && !KUI_NATIVE_STANDALONE_FOREGROUND
static uint32_t vbr_get(void) {
    uint32_t value;
    __asm__ __volatile__("stc vbr,%0" : "=r"(value));
    return value;
}
#if !KUI_NATIVE_SDK_SCI_ROUTE
static void vbr_set(uint32_t value) { __asm__ __volatile__("ldc %0,vbr" : : "r"(value) : "memory"); }
#endif
#endif
#if defined(KUI_RETAIL_CE) || (KUI_NATIVE_READER_DIAGNOSTIC && !KUI_NATIVE_STANDALONE_FOREGROUND) || KUI_NATIVE_GD_WAVE_DMA
static uint32_t rd32(uint32_t a) { return *(volatile uint32_t *)(uintptr_t)a; }
#endif
#if defined(KUI_RETAIL_CE) || KUI_NATIVE_GD_WAVE_DMA
static void wr32(uint32_t a, uint32_t v) { *(volatile uint32_t *)(uintptr_t)a = v; }
#endif
static uint16_t rd16(uint32_t a) { return *(volatile uint16_t *)(uintptr_t)a; }
static void wr16(uint32_t a, uint16_t v) { *(volatile uint16_t *)(uintptr_t)a = v; }
#endif

#if KUI_VMU_NATIVE_BACKGROUND
kui_retail_async_region_type *kui_retail_async_region_storage;
#elif KUI_NATIVE_STANDALONE_READER
#if KUI_NATIVE_GD_DMA_STREAM && !defined(KUI_RETAIL_ASYNC_TEST)
/* The linker reserves the complete typed region. Its first receive areas
 * initially hold cold adoption instructions; no I/O occurs before return. */
extern kui_retail_async_region_type standalone_reader_region;
__asm__(".global _standalone_reader_region\n.type _standalone_reader_region,@object\n"
        ".size _standalone_reader_region,0x640\n");
#elif KUI_BG_RUN && !defined(KUI_RETAIL_ASYNC_TEST)
/* The run reader (docs/background-run-spec.md 5): the linker places the
 * region, whose two receive areas hold the launch-only adoption code until
 * the first SCI reception (src/loader/retail_resident_bgrun.ld). */
extern kui_retail_async_region_type standalone_reader_region;
__asm__(".global __kui_bg_run_region\n.set __kui_bg_run_region,1\n");
#else
static kui_retail_async_region_type standalone_reader_region __attribute__((aligned(32)));
#endif
kui_retail_async_region_type *kui_retail_async_region_storage=&standalone_reader_region;
#else
struct kui_retail_async_region kui_retail_async_region __attribute__((aligned(32)));
#endif
#define R kui_retail_async_region
#define e kui_retail_async_region.engine
#if KUI_NATIVE_GD_PIO_STREAM
#define NATIVE_BYTE_STREAM(command) (((command)&~1u)==KUI_RETAIL_GD_DMAREAD_STREAM)
#else
#define NATIVE_BYTE_STREAM(command) ((command)==KUI_RETAIL_GD_DMAREAD_STREAM)
#endif
#if KUI_VMU_NATIVE_BACKGROUND
static bool native_loan_blocked(void) {
    return e.native_loan_state!=KUI_VMU_NATIVE_ASYNC_LOAN_IDLE;
}
#elif KUI_NATIVE_STANDALONE_READER
extern volatile uint32_t kui_retail_hook_active;
#if !KUI_NATIVE_STANDALONE_FOREGROUND
static bool native_loan_blocked(void) {return false;}
#endif
#endif
#ifdef KUI_RETAIL_CE
void kui_retail_async_init(const struct kui_retail_manifest *manifest) {
    e.manifest = manifest;
    e.target = manifest->reader == KUI_RETAIL_READER_ASYNC_EAGER ? TARGET_Y : TARGET_X;
}

/* Only the SCI's level changes, to the lowest, and only while CE's table
 * leads its events to the resident. Raised again if found dropped (by
 * kui_retail_ce_isr, should an interrupt reach it inside a GD call). */
static void hook(void) {
    if(!e.isr) return;
    uint16_t b = rd16(IPRB);
    if(!e.hooked) {e.release.sci = b & SCI_FIELD; e.hooked = 1; ++e.stats.hooks;}
    else if((b & SCI_FIELD) == SCI_LEVEL) return;
    wr16(IPRB, (uint16_t)((b & ~SCI_FIELD) | SCI_LEVEL));
}
static void unhook(void) {
    if(!e.hooked) return;
    uint16_t b = rd16(IPRB);
    if((b & SCI_FIELD) == SCI_LEVEL) wr16(IPRB, (uint16_t)((b & ~SCI_FIELD) | e.release.sci));
    e.hooked = 0; ++e.stats.releases;
}
/* CE dispatches every interrupt through its handler table. Once CE has set
 * it up (its MMU on, both entries handlers in P1: CE's own or already the
 * resident's), the SCI's two go to the resident (kui_retail_ce_isr); checked
 * at every GD call. Before then (the bootstrap loading CE) GD calls do all
 * the reading. */
static bool handler(uint32_t entry, uint32_t isr) {
    return entry == isr || (entry & 0xff000000u) == 0x8c000000u;
}
static void install(void) {
    uint32_t table = kui_retail_ce_kernel[3], isr = (uint32_t)(uintptr_t)kui_retail_ce_isr;
    e.isr = 0;
    if(table && (rd32(MMUCR) & 1u)) {
        uint32_t eri = rd32(table + ERI_ENTRY), rxi = rd32(table + RXI_ENTRY);
        if(handler(eri, isr) && handler(rxi, isr)) {
            if(eri != isr) wr32(table + ERI_ENTRY, isr);
            if(rxi != isr) wr32(table + RXI_ENTRY, isr);
            e.isr = 1;
        }
    }
    if(!e.isr) unhook();
}
#else
/* Assembly templates: a forwarding vector whose word 2 names its releasing
 * entry, and the interrupt vector (its targets are fixed). */
#if !KUI_NATIVE_SDK_SCI_ROUTE
extern const uint32_t kui_retail_vector_forward[3];
extern const uint32_t kui_retail_vector_interrupt[11];
#endif

#if !KUI_NATIVE_SDK_SCI_STRUCTURAL
static uint32_t our_vbr(void) { return (uint32_t)(uintptr_t)&R - 0x100u; }
#endif

/* Word by word: a constant-size copy here would pull in libgcc's block
 * moves, which the resident has no room for. */
#if !KUI_NATIVE_SDK_SCI_ROUTE
static void copy_words(volatile uint32_t *to, const uint32_t *from, unsigned words) {
    while(words--) *to++ = *from++;
}
#endif
void kui_retail_async_init(const struct kui_retail_manifest *manifest) {
    e.manifest = manifest;
    e.target = manifest->reader == KUI_RETAIL_READER_ASYNC_EAGER ? TARGET_Y : TARGET_X;
#if !KUI_NATIVE_SDK_SCI_ROUTE
    copy_words(R.vector100, kui_retail_vector_forward, 3);
    R.vector100[2] = (uint32_t)(uintptr_t)kui_retail_release_100;
    copy_words(R.vector400, kui_retail_vector_forward, 3);
    R.vector400[2] = (uint32_t)(uintptr_t)kui_retail_release_400;
    copy_words(R.vector600, kui_retail_vector_interrupt, 11);
#endif
}

#if KUI_NATIVE_SDK_SCI_ROUTE
/* Bootstrap reading remains foreground work until the stage has installed
 * the admitted RTS callbacks in the SDK's original, persistent vector table.
 * The callback route never changes VBR or needs an interrupt-return veneer. */
static bool sdk_sci_ready(void) {
#if KUI_NATIVE_STANDALONE_FOREGROUND
    return false;
#else
#if KUI_NATIVE_SDK_SCI_STRUCTURAL
    uint32_t owner=R.vector600[KUI_NATIVE_SDK_SCI_VBR_INDEX];
    if(R.vector600[KUI_NATIVE_SDK_SCI_COOKIE_INDEX]!=KUI_NATIVE_SDK_SCI_COOKIE ||
       vbr_get()!=owner)return false;
    if(!kui_native_sdk_sci_vbr_address(owner))return false;
    uint32_t callback=(uint32_t)(uintptr_t)kui_retail_sdk_sci_entry;
    uint32_t slots=owner+KUI_NATIVE_SDK_SCI_ERI_SLOT_OFFSET;
    /* Keep the admitted adjacent pair on one address register. This emits
     * no instruction and avoids two large offsets in the bounded resident. */
    __asm__("":"+r"(slots));
    return rd32(slots)==callback && rd32(slots+4u)==callback;
#else
    if(R.vector600[KUI_NATIVE_SDK_SCI_COOKIE_INDEX]!=KUI_NATIVE_SDK_SCI_COOKIE ||
       R.vector600[KUI_NATIVE_SDK_SCI_VBR_INDEX]!=KUI_NATIVE_SDK_SCI_OWNER_VBR ||
       vbr_get()!=KUI_NATIVE_SDK_SCI_OWNER_VBR) return false;
    uint32_t callback=(uint32_t)(uintptr_t)kui_retail_sdk_sci_entry;
    return rd32(KUI_NATIVE_SDK_SCI_OWNER_VBR+KUI_NATIVE_SDK_SCI_ERI_SLOT_OFFSET)==callback &&
        rd32(KUI_NATIVE_SDK_SCI_OWNER_VBR+KUI_NATIVE_SDK_SCI_RXI_SLOT_OFFSET)==callback;
#endif
#endif
}
static uint32_t sdk_sci_level(void) {
#if KUI_NATIVE_GD_WAVE_DMA && !KUI_NATIVE_STANDALONE_FOREGROUND
    /* wave_write's bus rules hold inside masked GD calls only: a read into
     * wave memory never asks for the interrupt (docs/pack-new-spec.md). */
    if((e.destination>>24)==0xa0u)return 0u;
#endif
    return sdk_sci_ready()?SCI_LEVEL:0u;
}
#if KUI_NATIVE_STANDALONE_READER
#include "native_standalone_reader.inc"
#endif
static void hook(void) {
    uint16_t b=rd16(IPRB);uint32_t level=sdk_sci_level();
    if(!e.hooked) {e.release.sci=b&SCI_FIELD;e.hooked=1u;}
    else if((b&SCI_FIELD)!=e.release.armed) {
        e.release.sci=b&SCI_FIELD;
#if !KUI_NATIVE_GD_MMU_BUFFERS && !KUI_TOY_SUITE_MOVIE_POLL
        ++e.stats.execs;
#endif
    }
    /* The raw return trampoline is absent. Reuse its armed word for the
     * exact selected reader field, so losing readiness cannot mistake our
     * previous SCI1 for a new game-owned level. */
    e.release.armed=level;
    if((b&SCI_FIELD)!=level)wr16(IPRB,(uint16_t)((b&~SCI_FIELD)|level));
}
static void unhook(void) {
    if(!e.hooked)return;
    uint16_t b=rd16(IPRB);
    if((b&SCI_FIELD)==e.release.armed)
        wr16(IPRB,(uint16_t)((b&~SCI_FIELD)|e.release.sci));
    e.release.armed=0u;
    e.hooked=0u;
}
#else
/* Put our vectors in front of the game's and select the reader's SCI level.
 * Nothing else changes: the game's DMAC and other levels stay as they are.
 * Games may keep the bootstrap's VBR for good (DOA2 does), so it is hooked
 * like any other. Found released (the game's VBR again while hooked), the
 * vectors are simply installed again. */
static void hook(void) {
    uint32_t vbr = vbr_get();
#if KUI_NATIVE_IRQ_REARM
    uint16_t b = rd16(IPRB);
    if(vbr == our_vbr()) {
        /* CE already rechecks this field while installed. A native SDK may
         * update IPRB independently of VBR: re-arm our selected SCI level and
         * preserve its new owner field for the eventual release. */
        if((b & SCI_FIELD) != SCI_LEVEL) {
            e.release.sci = b & SCI_FIELD;
            ++e.stats.execs;
            wr16(IPRB, (uint16_t)((b & ~SCI_FIELD) | SCI_LEVEL));
        }
        return;
    }
#else
    if(vbr == our_vbr()) return;
    uint16_t b = rd16(IPRB);
#endif
    if(e.hooked) {
#if !KUI_NATIVE_REQUEST_TIMING || KUI_NATIVE_LOADER_TIMELINE
        if(vbr != e.release.vbr) ++e.release.vbr_changes;
#endif
#if !KUI_NATIVE_REQUEST_TIMING
        else ++e.stats.releases;
#endif
    }
    /* The game's own field, unless ours is still there (a game that set its
     * VBR again itself). */
    if(!e.hooked || (b & SCI_FIELD) != SCI_LEVEL) e.release.sci = b & SCI_FIELD;
    e.release.vbr = vbr;
    vbr_set(our_vbr());
    wr16(IPRB, (uint16_t)((b & ~SCI_FIELD) | SCI_LEVEL));
    e.release.armed = 1;
    if(!e.hooked) {e.hooked = 1;
#if !KUI_NATIVE_REQUEST_TIMING
        ++e.stats.hooks;
#endif
    }
}
/* The game's vectors and SCI level again, unless it changed them meanwhile
 * (or a releasing entry already gave them back). Returns still pending
 * complete normally, without installing anything. */
static void unhook(void) {
    e.release.armed = 0;
    if(!e.hooked) return;
    if(vbr_get() == our_vbr()) vbr_set(e.release.vbr);
    uint16_t b = rd16(IPRB);
    if((b & SCI_FIELD) == SCI_LEVEL) wr16(IPRB, (uint16_t)((b & ~SCI_FIELD) | e.release.sci));
    e.hooked = 0;
}
#endif
#endif

/* The bus is claimed at the first read and kept: the card waits mid-stream
 * between requests, deselected. */
static bool open_bus(void) {
#if KUI_NATIVE_STANDALONE_FOREGROUND
    /* Acquisition resets the bus fault flag. A failed foreground teardown
     * must instead stay quarantined until this resident is initialized. */
    if(R.shared.port.fault)return false;
#endif
#if KUI_VMU_NATIVE_BACKGROUND
    if(native_loan_blocked()) return false;
#endif
#if KUI_ARMADA_CE_VMU_WRITE_RUNTIME
    if(e.vmu_loan_state!=KUI_ARMADA_CE_VMU_LOAN_IDLE) return false;
#endif
    e.opened = kui_sci_sd_acquire() == KUI_LOADER_SD_OK &&
        kui_sci_stream_open(&R.shared.card.device.sd, R.area0, R.area1, false) == KUI_SCI_STREAM_OK;
    return e.opened;
}
#if KUI_TOY_SUITE_MODE == 27 || KUI_TOY_SUITE_MODE == 28
/* Cold-only operations for an initially closed lease. The auxiliary must
 * finish CMD18 and prove its DMA stopped before requesting a release. */
static bool __attribute__((noipa)) cold_burst_bus(bool acquire) {
    if(e.active || e.in_irq || e.hooked || e.release.armed || e.release.depth ||
       e.native_loan_state || R.shared.service.pending || R.shared.service.executing ||
       R.shared.stream.state || R.shared.port.fault ||
       e.opened!=(uint32_t)R.shared.port.acquired || e.opened==(uint32_t)acquire)
        return false;
    if(acquire) return open_bus();
    kui_sci_sd_release();
    e.opened=0u;
    return !R.shared.port.acquired && !R.shared.port.fault;
}
#endif
#if KUI_ARMADA_CE_STREAM
extern void kui_retail_ce_stream_wake(void);
static void stream_wake(void) { wake();kui_retail_ce_stream_wake(); }
/* Published only through the immutable STREAM entry word. The stage sends
 * ATTACH after proving the high controller and its zero state survived boot. */
const struct kui_armada_ce_stream_bus kui_retail_ce_stream_bus={
    KUI_ARMADA_CE_STREAM_BUS_VERSION,sizeof(struct kui_armada_ce_stream_bus),&R,
    open_bus,hook,unhook,stream_wake,kui_sci_stream_busy,kui_sci_stream_ready,
    kui_sci_stream_poll,kui_sci_stream_wait,kui_sci_stream_fetch,kui_sci_stream_take,kui_sci_stream_discard,
    kui_sci_stream_token_budget
#if KUI_ARMADA_CE_STREAM_RUNS
    ,kui_sci_stream_run,kui_sci_stream_stored
#endif
};
#endif
#if KUI_NATIVE_STOP_STEP
/* Stop page only: the step that ended this read (docs/cdda-deep-fighter-diag-a-spec.md).
 * Runs only where a read ends with KUI_GD_ERROR_IO. */
static void __attribute__((noinline)) stop_step(uint32_t code) {
    code |= e.in_irq << 8 | (uint32_t)R.shared.port.fault << 12;
#ifndef KUI_RETAIL_ASYNC_TEST
    code |= (uint32_t)*(volatile uint8_t *)UINT32_C(0xffe00010) << 16;
#endif
    R.shared.service.diag.rejected = code;
}
#endif
/* CRC errors, overruns, token waits and a busy channel are retried at the
 * same block. A latched bus fault or an SCI that did not come back (RESET)
 * ends the read, as it does for the ordinary reader. */
static void failure(enum kui_sci_stream_result result) {
#ifdef KUI_RETAIL_CE
    /* An unrecovered overrun already failed this DMA block. Avoid
     * repeating that attempt before the existing polled
     * fallback. Repaired overruns return PENDING and do not reach here. */
    if(result == KUI_SCI_STREAM_OVERRUN
#if KUI_CE_SCI_SLOW_AFTER_OVERRUN
       /* A fast overrun is refetched by DMA at the slower clock first. */
       && !kui_sci_stream_slow_pending()
#endif
      ) e.early_polled = 1;
#endif
    if(++e.retries > RETRIES || result == KUI_SCI_STREAM_RESET) e.failed = KUI_GD_ERROR_IO;
#if KUI_SCI3 && KUI_CE_CDDA_COMPACT && KUI_ARMADA_CE_STREAM_RUNS
    /* SCI3 has no in-place repairs. Show the attempt and result in the
     * unused ahead word on the terminal page, no IRQ logging. */
    if(e.failed) R.shared.stream.stats.ahead = (e.retries << 8) | result;
#endif
#if KUI_NATIVE_STOP_STEP
    if(e.failed) stop_step(KUI_STOP_STEP_FAILURE | result);
#endif
}
#ifdef KUI_RETAIL_CE
static bool retry_polled(void) { return e.early_polled || e.retries >= POLLED; }
/* count more bytes of the current piece. P1 destinations are written
 * through P2 (the resident's map); a virtual one as it is, only in CE's own
 * GD calls (writable). */
static void place(const uint8_t *bytes, uint32_t count) {
    struct kui_retail_gd *s = &R.shared.service;
    uint8_t *out = e.piece_direct ? e.piece_direct + e.piece_filled :
        s->ops.map(s->ops.context, e.piece_destination + e.piece_filled, count, 1);
    if(!out) {e.failed = KUI_GD_ERROR_MEMORY; return;}
    kui_retail_ce_payload_copy(out,bytes,count);
    e.piece_filled += count;
}
#if KUI_ARMADA_CE_CDDA_VMU
_Static_assert(KUI_RETAIL_ASYNC_SPILL_BYTES==KUI_ARMADA_CE_CDDA_VMU_SPILL_BYTES,"combined spill size");
#define CE_DATA_SPILL ((uint8_t *)(uintptr_t)KUI_ARMADA_CE_CDDA_VMU_SPILL_P2)
#else
#define CE_DATA_SPILL (R.spill)
#endif
/* Drain oldest bytes first, and touch virtual destinations only while CE's
 * own call supplies their address space. A finished cursor may still have
 * a queued tail, so draining does not depend on e.active. */
static void drain(void) {
    if(!e.piece_set || (e.in_irq && !e.piece_physical)) return;
    while(e.spill_bytes && e.piece_filled < e.piece_bytes && !e.failed) {
        uint32_t n = e.piece_bytes - e.piece_filled;
        if(n > e.spill_bytes) n = e.spill_bytes;
        uint32_t contiguous = KUI_RETAIL_ASYNC_SPILL_BYTES - e.spill_from;
        if(n > contiguous) n = contiguous;
        place(CE_DATA_SPILL + e.spill_from, n);
        if(e.failed) return;
        e.spill_from = (e.spill_from + n) & (KUI_RETAIL_ASYNC_SPILL_BYTES - 1u);
        e.spill_bytes -= n;
    }
}
/* The cursor's output arrives in order: into the piece while it has room
 * and can be touched, otherwise into the bounded physical ring. Admission
 * reserves a whole card block, including when its output wraps the ring. */
static void write_out(void *unused, uint32_t offset, const uint8_t *bytes, uint32_t count) {
    (void)unused;
    if(offset != e.piece_begin + e.piece_filled + e.spill_bytes) {e.failed = KUI_GD_ERROR_IO; return;}
    if(e.piece_set && !e.spill_bytes && (!e.in_irq || e.piece_physical)) {
        uint32_t n = e.piece_bytes - e.piece_filled;
        if(n > count) n = count;
        if(n) place(bytes, n);
        if(e.failed) return;
        bytes += n; count -= n;
    }
    if(!count) return;
    if(count > KUI_RETAIL_ASYNC_SPILL_BYTES - e.spill_bytes) {e.failed = KUI_GD_ERROR_IO; return;}
    e.prefetched_bytes += count;
    while(count) {
        uint32_t at = (e.spill_from + e.spill_bytes) & (KUI_RETAIL_ASYNC_SPILL_BYTES - 1u);
        uint32_t n = KUI_RETAIL_ASYNC_SPILL_BYTES - at;
        if(n > count) n = count;
        memcpy(CE_DATA_SPILL + at, bytes, n);
        e.spill_bytes += n; bytes += n; count -= n;
    }
    if(e.spill_bytes > e.queue_highwater) e.queue_highwater = e.spill_bytes;
}
/* The next piece: output bytes [begin, begin + bytes), right after the
 * previous piece's (closed or full), to destination (P1 or CE's virtual
 * address) or direct. What the spill holds goes in first. */
static void piece(uint32_t begin, uint32_t bytes, uint32_t destination, uint8_t *direct, bool physical) {
    if(begin != e.piece_begin + e.piece_bytes || e.piece_filled != e.piece_bytes) {
        e.failed = KUI_GD_ERROR_IO;
        return;
    }
    e.piece_begin = begin; e.piece_bytes = bytes; e.piece_filled = 0;
    e.piece_destination = destination; e.piece_direct = direct;
    e.piece_physical = physical; e.piece_set = 1;
    drain();
}
/* No more of the piece is written here (read_part's buffer is the caller's
 * only during its call). */
static void close_piece(void) {
    e.piece_set = 0; e.piece_bytes = e.piece_filled; e.piece_direct = NULL;
}
/* A card block produces at most 512 output bytes. Reserve that much even
 * when the piece may take some directly; an interrupt can then prefetch
 * without knowing or touching a virtual destination. */
static bool writable(void) {
    if(e.spill_bytes <= KUI_RETAIL_ASYNC_SPILL_BYTES - 512u) return true;
    ++e.queue_blocked;
    return false;
}
/* Whether the interrupt fills the current read: its handlers installed and
 * its piece physical. */
static bool interrupt_fills(void) { return e.isr && e.piece_set && e.piece_physical; }
/* GD calls top up what the interrupt does not fill (EXEC, CHECK, and a DMA
 * stream's DMA_CHECK). */
static bool topping(uint32_t function) {
    return function == KUI_GD_EXEC || function == KUI_GD_CHECK || function == KUI_GD_DMA_CHECK;
}
static bool tops_up(uint32_t function) { return topping(function) && !interrupt_fills(); }
/* CE's driver waits for an interrupt: for an ordinary read the drive's, for
 * a DMA stream's transfer its DMA end. Wake it to call for what no
 * interrupt will deliver, as the standard reader does after each step: the
 * drive's interrupt, and for an unfinished transfer both. */
static void wake(void) {
    struct kui_retail_gd *s = &R.shared.service;
    if(!s->pending || e.token != s->token || e.failed) return;
    if(s->command == KUI_GD_PIOREAD || s->command == KUI_GD_DMAREAD ||
       s->command == KUI_RETAIL_GD_PIOREAD_STREAM)
        s->interrupts |= KUI_RETAIL_GD_IRQ_DRIVE;
    else if(s->command == KUI_RETAIL_GD_DMAREAD_STREAM && s->xfer_left)
        s->interrupts |= KUI_RETAIL_GD_IRQ_DMA_END | KUI_RETAIL_GD_IRQ_DRIVE;
}
#if KUI_RETAIL_CE_READAHEAD
/* Read-ahead (the generic module): while no request is active, the stream
 * goes on from where a sequential read stopped into the RAM pool the stage
 * reserved below CE's RAM end, and the next read takes what arrived from
 * there, then the stream's own block in flight. Only checked blocks are
 * stored and a card block never changes, so what the pool holds stays
 * valid; any failure only stops the read-ahead. The pool is written through
 * the cache and each line then purged, as the stream's areas are. */
struct kui_ce_ram_pool_record kui_retail_ce_pool;
static uint32_t ra_blocks(void) {
    const volatile struct kui_ce_ram_pool_record *pool = &kui_retail_ce_pool;
    return pool->magic == KUI_CE_RAM_POOL_MAGIC ? pool->bytes / 512u : 0u;
}
static bool ra_holds(uint32_t lba) { return lba - e.ra_first < e.ra_count; }
static const uint8_t *ra_block(uint32_t lba) {
    return (const uint8_t *)kui_retail_ce_pool.begin + (lba - e.ra_first) * 512u;
}
static void ra_store(const uint8_t *block) {
    uint8_t *to = (uint8_t *)kui_retail_ce_pool.begin + e.ra_count * 512u;
    memcpy(to, block, 512u);
#ifndef KUI_RETAIL_ASYNC_TEST
    for(unsigned i = 0; i < 512u; i += 32u) __asm__ __volatile__("ocbp @%0" : : "r"(to + i) : "memory");
#endif
    ++e.ra_count; ++e.ra_stored;
}
/* One step while idle; r: how the reception in flight ended (OK if none
 * was). The window's next block goes into the pool if it is here, and the
 * one after starts; one not yet here is fetched (a token still sought, a
 * reception an interrupt left to resume). Only by DMA: with channel 1 not
 * free, a fetch would receive with interrupts masked, so the read-ahead
 * stops there instead. */
static void ra_step(enum kui_sci_stream_result r) {
    if(r == KUI_SCI_STREAM_OK) {
        uint32_t lba = e.ra_first + e.ra_count;
        const uint8_t *block = kui_sci_stream_take(lba, &r);
        if(block) {
            ra_store(block);
            if(e.ra_count == e.ra_limit) {e.ra_fill = 0; return;}
            ++lba;
        }
        if(r <= KUI_SCI_STREAM_PENDING)
            r = kui_sci_stream_dma_free() ? kui_sci_stream_fetch(lba, TOKEN_LIMIT, false) : KUI_SCI_STREAM_BUSY;
    }
    if(r > KUI_SCI_STREAM_PENDING) e.ra_fill = 0;
}
/* A request completed. Where would the next sequential one begin? If this
 * one was sequential too, read ahead from there, to its extent's end or the
 * pool's: on in the window when that block is in it or next for it, else a
 * new window. The last block fed is the stream's kept block, so a next
 * sector beginning in it (a 2352-byte track) is stored from there. */
static void ra_arm(void) {
    const struct kui_retail_track *t = &e.manifest->slots[e.cursor.track].track;
    uint32_t next = e.cursor.lba + e.cursor.count, blocks = ra_blocks();
    bool seq = e.ra_seq;
    struct kui_retail_cursor c;
    e.ra_expect = 0;
    if(next >= t->end_lba || kui_retail_cursor_begin(&c, e.manifest, next, blocks / 4u + 1u,
           e.cursor.raw ? KUI_GAME_SECTOR_RAW : KUI_GAME_SECTOR_MODE1, NULL, NULL) != KUI_GAME_OK)
        return;
    e.ra_expect = c.block;
    if(!seq || !blocks) return;
    if(c.block - e.ra_first > e.ra_count) {
        uint32_t last = e.cursor.block;
        if(c.block - last > 1u) return;
        e.ra_first = c.block; e.ra_count = 0;
        e.ra_limit = c.run < blocks ? c.run : blocks;
        if(c.block == last) {
            enum kui_sci_stream_result r;
            const uint8_t *kept = kui_sci_stream_take(last, &r);
            if(!kept) return;
            ra_store(kept);
        }
    }
    e.ra_fill = e.ra_count < e.ra_limit;
    if(e.ra_fill && !kui_sci_stream_busy()) ra_step(KUI_SCI_STREAM_OK);
}
#endif
#else
#define retry_polled() (e.retries >= POLLED)
#if KUI_NATIVE_GD_VRAM_DMA
#if KUI_VC2_TEXTURE_PROBE
#include "kui/vc2_texture_probe.h"
__asm__(".global _kui_vc2_texture_probe_entry\n.set _kui_vc2_texture_probe_entry,0xacfce100\n");
#define TEXTURE_OFFSET(value) ,(value)
#else
#define TEXTURE_OFFSET(value)
#endif
static bool native_payload_write(uint32_t address,const uint8_t *bytes,uint32_t count
#if KUI_VC2_TEXTURE_PROBE
    ,uint32_t logical_offset
#endif
    ) {
    struct kui_retail_gd *s=&R.shared.service;
    const bool vram=(address&0xfe000000u)==0xa4000000u;
    /* CE's U0/P3 pointers may map VRAM. The mapper below excludes P4;
     * admitted P1/P2 RAM (top bits 10) keeps its existing fast copy. */
    const bool wide=vram || (s->cpu_mmu && (address>>30)!=2u);
    uint8_t *out=s->ops.map(s->ops.context,address,count,
        vram?KUI_RETAIL_MAP_DMA_WRITE:1);
#if KUI_VC2_TEXTURE_PROBE
    /* The uncached PRE entry retains the exact source without touching
     * destination cache lines or invoking cached metadata/translation code. */
    if(out && s->ops.context)
        kui_vc2_texture_probe_entry(bytes,(uint32_t)(uintptr_t)out,
            count|UINT32_C(0x80000000),logical_offset);
#endif
    if(out) {
        /* Use the original CPU virtual mapping, including CE's permissions
         * and cache policy, with a bus width supported by RAM and VRAM. */
        if(wide)native_vram_write(out,bytes,count);
        else memcpy(out,bytes,count);
#if KUI_SMASH_MENU_LOADER
        if(!vram && !((bool (*)(uint32_t,uint32_t))(uintptr_t)
            KUI_SMASH_MENU_LOADER_REDIRECT_P2)((uint32_t)(uintptr_t)out,count))return false;
#endif
    }
#if KUI_VC2_TEXTURE_PROBE
    /* No callback before the authenticated late helper owns the reservation.
     * Compare the selected copy policy, before progress/completion publication.
     * A failed map is terminally recorded with its original destination. */
    if(s->ops.context)
        kui_vc2_texture_probe_entry(out?bytes:NULL,
            out?(uint32_t)(uintptr_t)out:address,count,logical_offset);
#endif
    if(!out)return false;
    return true;
}
#endif
#if KUI_NATIVE_GD_WAVE_DMA
/* A DMA read into the sound chip's wave memory (docs/pack-sound-memory-dma-spec.md).
 * The bus rules are toy_pilot_bus.c's: 32-bit aligned stores only, never
 * beside an enabled or started G2 DMA channel, and the G2 FIFO empty before
 * each burst of at most eight stores and after the last. The foreground
 * reader delivers only inside GD calls, whose entry already set SR.BL and
 * IMASK15, so SR is left alone. A refusal fails the read with IO and puts
 * the first unstored word's address, with the reason in bits 0-1 (1: G2 DMA,
 * 2: FIFO), in the stop page's DEST. Bytes are shifted into one word across
 * pieces; a request starts word-aligned, so no reset is needed. */
static bool wave_idle(void) {
    for(uint32_t polls = 10000u; polls; --polls)
        if(!(rd32(UINT32_C(0xa05f688c)) & 0x31u)) return true;
    return false;
}
static void __attribute__((noinline)) wave_write(uint32_t address, const uint8_t *bytes, uint32_t count) {
    static uint32_t word;
    uint32_t reason = 1u;
    for(uint32_t r = UINT32_C(0xa05f7814); r != UINT32_C(0xa05f7894); r += 0x20u)
        if((rd32(r) | rd32(r + 4u)) & 1u) goto refuse;
    reason = 2u;
    for(uint32_t burst = 0; count; --count) {
        word = word >> 8 | (uint32_t)*bytes++ << 24;
        if(++address & 3u) continue;
        address -= 4u;
        if(!(burst++ & 7u) && !wave_idle()) goto refuse;
        wr32(address, word);
        address += 4u;
    }
    if(wave_idle()) return;
refuse:
    R.shared.service.diag.last_destination = (address & ~3u) | reason;
    e.failed = KUI_GD_ERROR_IO;
}
#endif
#if KUI_BG_RUN && !defined(KUI_RETAIL_CE)
/* The return page's counts first (spec 10): runs armed, runs ended short,
 * blocks taken from runs, requests no run could serve (not a plain read into
 * main memory). Then out: output bytes the request has delivered (the end of
 * the last write); resume: no run before this card block (the rate rule). */
static struct {
    uint32_t arms, shorts, blocks, skipped, out, resume, taken;
    uint8_t short_row;
} run;
const uint32_t *kui_retail_run_counts(void);
const uint32_t *kui_retail_run_counts(void) { return &run.arms; }
#ifdef KUI_RETAIL_ASYNC_TEST
/* The host test's _start: the run counts are BSS too. */
void kui_retail_run_test_reset(void);
void kui_retail_run_test_reset(void) { memset(&run, 0, sizeof(run)); }
#endif
#endif
static void write_out(void *unused, uint32_t offset, const uint8_t *bytes, uint32_t count) {
    (void)unused;
    struct kui_retail_gd *s = &R.shared.service;
#if KUI_NATIVE_GD_DMA_STREAM
    if(NATIVE_BYTE_STREAM(s->command)) {
#if KUI_NATIVE_GD_STREAM_KEEP
        /* One cursor serves the whole request; only the current piece is
         * open. A block that ends one piece and begins the next is fed
         * again, from the reader's own copy. e.destination is where the
         * request's first byte would lie on this piece's page. */
        uint32_t from=s->completed_bytes,end=from+s->outputs[0];
        if(e.failed || offset+count<=from || offset>=end) return;
        if(offset<from) {
            uint32_t n=from-offset;bytes+=n;count-=n;offset=from;
        }
        if(count>end-offset) count=end-offset;
        if(!native_payload_write(e.destination+offset,bytes,count TEXTURE_OFFSET(offset)))e.failed=KUI_GD_ERROR_MEMORY;
        else kui_retail_gd_native_dma_progress(s,offset+count,0u);
#else
        /* Each physical scatter piece rereads its bounding sectors. The
         * cursor context retains the piece's original stream offset while
         * progress advances the live destination and byte remainder. */
        uint32_t begin=(uint32_t)(uintptr_t)unused;
        uint32_t skip=begin%s->sector_bytes;
        if(e.failed || offset+count<=skip) return;
        if(offset<skip) {
            uint32_t n=skip-offset;bytes+=n;count-=n;offset=skip;
        }
        offset-=skip;
        uint32_t end=s->completed_bytes+s->outputs[0]-begin;
        if(offset>=end) return;
        if(count>end-offset) count=end-offset;
#if KUI_NATIVE_GD_VRAM_DMA
        if(!native_payload_write(e.destination+offset,bytes,count TEXTURE_OFFSET(begin+offset)))e.failed=KUI_GD_ERROR_MEMORY;
        else
#else
        uint8_t *out=s->ops.map(s->ops.context,e.destination+offset,count,1);
        if(!out)e.failed=KUI_GD_ERROR_MEMORY;
        else
#endif
        {
#if !KUI_NATIVE_GD_VRAM_DMA
            memcpy(out,bytes,count);
#endif
            kui_retail_gd_native_dma_progress(s,begin+offset+count,0u);
        }
#endif
        return;
    }
#endif
#if KUI_BG_RUN
    if(offset + count > run.out) run.out = offset + count;
#endif
#if KUI_NATIVE_SESSION_CONTROLS
    /* Fence the actual guest write, not merely the later completion report.
     * Old-medium bytes may never reach a newly accepted request's output. */
    if(s->disc_lid!=KUI_RETAIL_DISC_READY || !s->pending ||
       e.disc_generation!=s->disc_generation || e.token!=s->token) {
        e.failed=KUI_GD_ERROR_UNAVAILABLE;e.active=0u;return;
    }
#endif
#if KUI_NATIVE_GD_VRAM_DMA
    if(!native_payload_write(e.destination+offset,bytes,count TEXTURE_OFFSET(offset)))e.failed=KUI_GD_ERROR_MEMORY;
#else
#if KUI_NATIVE_GD_WAVE_DMA
    if((e.destination & UINT32_C(0xffe00000)) == UINT32_C(0xa0800000)) {
        if(!e.failed) wave_write(e.destination + offset, bytes, count);
        return;
    }
#endif
#if KUI_NATIVE_GD_SOUND_READ
    /* docs/cdda-sound-memory-read-spec.md 4.1 (c): the map gets the piece's
     * source (the resident's map ignores its first argument). The sound map
     * writes sound memory itself and returns the source, so this copies the
     * source onto itself. */
    uint8_t *out = s->ops.map(KUI_NATIVE_GD_SOUND_PIECE(bytes, s->ops.context), e.destination + offset, count, 1);
#else
    uint8_t *out = s->ops.map(s->ops.context, e.destination + offset, count, 1);
#endif
    if(out) memcpy(out, bytes, count);
    else e.failed = KUI_GD_ERROR_MEMORY;
#endif
}
static bool topping(uint32_t function) { return function == KUI_GD_EXEC || function == KUI_GD_CHECK; }
static bool tops_up(uint32_t function) {
#if KUI_NATIVE_PACED_CHECK
    if(function==KUI_GD_EXEC) {e.stats.exec_int=0u;return true;}
    if(function!=KUI_GD_CHECK)return false;
    /* The Standard reader distinguishes one status poll from a game that
     * is spinning on CHECK. Keep the same sixteen-close-poll criterion,
     * using the two unused diagnostic words for scanline/count state. */
    uint32_t line=rd32(UINT32_C(0xa05f810c))&0x3ffu;
    uint32_t count=(line-e.stats.execs<=1u?e.stats.exec_int+1u:1u)&15u;
    e.stats.execs=line;e.stats.exec_int=count;
    return count==0u;
#else
    return topping(function);
#endif
}
#endif
#if KUI_TOY_SUITE_ASYNC_DEMAND
static bool movie_poll_can_yield(void) {
    /* The SDK SCI callback runs at level 1. Retain the synchronous path
     * if the original GD caller would prevent that interrupt. */
#if KUI_TOY_SUITE_MOVIE_POLL && !defined(KUI_RETAIL_ASYNC_TEST)
    const volatile uint32_t *frame=(const void *)(uintptr_t)kui_toy_poll_frame;
    const uint32_t caller_sr=frame[8];
#else
    const uint32_t caller_sr=kui_retail_hook_sr;
#endif
    return !(caller_sr&UINT32_C(0x100000f0));
}
#endif
#if KUI_BG_RUN && !defined(KUI_RETAIL_CE)
/* Runs (docs/background-run-spec.md 3.6): who serves them, when one is
 * armed, and when the reader takes the card back for single blocks. */
bool kui_sci_run_start(uint32_t lba, uint32_t from, uint32_t end);
const uint8_t *kui_sci_run_next(uint32_t *lba, enum kui_sci_stream_result *result);
bool kui_sci_run_held(void);
enum kui_sci_stream_result kui_sci_run_stop(void);
enum { RUN_CALL_BLOCKS = 64u, RUN_SHORT = 4u, RUN_BACKOFF = 64u,
       RUN_WIRE_BLOCK = 516u, RUN_CARD_WAIT = 4096u };
/* The run ends here: its reception stopped, the card left to the stream's
 * next fetch (spec 3.5), and the rate rule's count (spec 3.6). */
static enum kui_sci_stream_result run_end(void) {
    enum kui_sci_stream_result r = kui_sci_run_stop();
    if(run.taken < RUN_SHORT) {
        ++run.shorts;
        if(++run.short_row >= 2u) {run.short_row = 0; run.resume = e.cursor.block + RUN_BACKOFF;}
    } else run.short_row = 0;
    run.taken = 0;
    return r;
}
/* A plain read into main memory, at a block the stream does not already
 * hold, outside the rate rule's pause. */
static bool run_plain(void) {
    struct kui_retail_gd *s = &R.shared.service;
    return (s->command == KUI_GD_DMAREAD || s->command == KUI_GD_PIOREAD) && (e.destination >> 24) == 0x8cu;
}
static bool run_eligible(void) {
    return run_plain() && !kui_sci_stream_busy() &&
        !kui_sci_stream_ready(e.cursor.block) &&
        (int32_t)(e.cursor.block - run.resume) >= 0;
}
/* The block the read needs next, from the run (spec 3.6): a run is armed
 * when none holds the card and the read is eligible; a run that ended, failed
 * or moved off the read's blocks is ended. NULL with the run still held: its
 * block has not arrived. NULL without a run: the stream serves this block. */
static const uint8_t *run_take(uint32_t lba, enum kui_sci_stream_result *r) {
    for(;;) {
        if(kui_sci_run_held()) {
            uint32_t at;
            const uint8_t *block = kui_sci_run_next(&at, r);
            if(block && at == lba) {++run.blocks; ++run.taken; return block;}
            if(!block && *r == KUI_SCI_STREAM_PENDING) return NULL;
            (void)run_end();
            if(!block && *r != KUI_SCI_STREAM_OVERRUN) return NULL;
        }
        if(!run_eligible()) return NULL;
        uint32_t from = e.destination + run.out;
        uint32_t end = e.destination + e.cursor.count * (e.cursor.raw ? KUI_GAME_RAW_BYTES : KUI_GAME_DATA_BYTES);
        uint32_t room = e.cursor.run * RUN_WIRE_BLOCK + RUN_CARD_WAIT + 512u;
        if(end - from > room) end = from + room;
        if(!kui_sci_run_start(lba, from, end)) {
            run.resume = lba + RUN_BACKOFF;
            return NULL;
        }
        ++run.arms;
    }
}
#endif
/* Finish an arrived block, then deliver blocks in order: the next one of the
 * run is started before each block is checked and copied. Returns while a block is in
 * flight, after up to wait blocks have been waited for. Without an active
 * read, only a finished reception is ended (its interrupt cleared). */
#if !KUI_NATIVE_READAHEAD && !defined(KUI_RETAIL_CE) && (!KUI_NATIVE_READER_DIAGNOSTIC || KUI_NATIVE_REQUEST_TIMING)
#define deliver_work deliver
#endif
static void
#if KUI_NATIVE_READAHEAD
__attribute__((noipa))
#endif
deliver_work(uint32_t wait) {
    uint32_t delivered = 0;
#if KUI_BG_RUN && !defined(KUI_RETAIL_CE)
    uint32_t harvested = 0;
#endif
#if KUI_TOY_SUITE_ASYNC_DEMAND
    const bool bounded=R.shared.stream.toy_suite_active && (
#if KUI_TOY_SUITE_MOVIE_POLL
        R.shared.stream.toy_suite_poll ||
#endif
        (e.release.armed && (e.in_irq || R.shared.stream.toy_suite_kick || movie_poll_can_yield())));
    kui_sci_stream_token_budget(bounded);
    unsigned steps=0u;
    if(bounded) wait=0u;
#endif
#if KUI_TOY_SUITE_MODE == 4
    /* The auxiliary validates TMU0 before arming this foreground visit.
     * The guest cannot reconfigure it during this masked delivery call. */
    const bool timed = wait && R.shared.stream.toy_suite_active && !e.in_irq;
    const uint32_t started = timed ? rd32(UINT32_C(0xffd8000c)) : 0u;
#endif
#ifndef KUI_RETAIL_CE
    /* A native GD entry has at most one active delivery visit: REQUEST
     * rejects an owned command even if before-work just completed it;
     * after-work delivers only a newly accepted REQUEST. */
    uint32_t polled_entry=R.shared.stream.stats.polled;
#endif
#ifdef KUI_RETAIL_CE
    uint32_t irq_steps = 0;
#endif
    for(;;) {
#if KUI_TOY_SUITE_ASYNC_DEMAND
        /* At most one checked block plus its next receive, or one retry
         * opportunity after an error. Never spin on PENDING. */
        if(bounded && (delivered || steps++>=2u)) return;
#endif
#if KUI_RETAIL_NATIVE_HYBRID
        /* Retain the proved 20/25-block catch-up and full DMA wait. Only
         * stop the formerly unlimited run of already-completed blocks. */
#if KUI_BG_RUN && !defined(KUI_RETAIL_CE)
        /* Blocks a run brought cost a sort, not a wait: a call takes up to
         * 64 of them beside its own cap (spec 3.6). */
        if(harvested >= RUN_CALL_BLOCKS || delivered - harvested>=(
#else
        if(delivered>=(
#endif
#if KUI_NATIVE_COOP_PUMP && !KUI_NATIVE_PACED_CHECK && !KUI_NATIVE_IRQ_REARM
            e.in_irq==2u?KUI_RETAIL_NATIVE_PUMP_BATCH_LIMIT:
#endif
#if KUI_BG_TAIL_WIDE
            /* A call waiting for a read's tail may go past the target. */
            e.in_irq?KUI_RETAIL_NATIVE_IRQ_BATCH_LIMIT:wait > e.target ? wait : e.target)) return;
#else
            e.in_irq?KUI_RETAIL_NATIVE_IRQ_BATCH_LIMIT:e.target)) return;
#endif
#endif
#ifndef KUI_RETAIL_CE
        /* PIO fallback must not drain a whole request with interrupts
         * masked. Its ready block stays buffered for the next GD entry;
         * DMA-only work keeps the existing target and receive-ahead path. */
        if(R.shared.stream.stats.polled!=polled_entry) return;
#endif
#if KUI_TOY_SUITE_MODE == 4
        if(timed && e.active && !e.failed) {
            uint32_t elapsed = started - rd32(UINT32_C(0xffd8000c));
            if(elapsed >= 3125u && elapsed < UINT32_C(0x80000000)) {
                ++R.shared.stream.toy_suite_events;
                return;
            }
        }
#endif
#if KUI_ARMADA_CE_STREAM
        if(!stream_event(KUI_ARMADA_CE_STREAM_BUS_DATA_ENTER,delivered<wait)) return;
#endif
#ifdef KUI_RETAIL_CE
        if(kui_sci_stream_token_pending() && R.shared.stream.token_bounded &&
           !R.shared.stream.token_budget) return;
        /* A larger queue must not turn a polled fallback into a long ISR.
         * A paused active read is woken below; an in-flight block supplies
         * the next SCI interrupt. Count failed/retry iterations too. */
        if(e.in_irq && irq_steps++ >= 2u) return;
        drain();
        if(wait == UINT32_MAX && e.piece_set && e.piece_filled == e.piece_bytes) return;
#endif
        enum kui_sci_stream_result r = KUI_SCI_STREAM_OK;
        if(kui_sci_stream_busy()) {
            r = kui_sci_stream_poll(e.in_irq != 0);
            if(r == KUI_SCI_STREAM_PENDING) {
#if KUI_RETAIL_CE_READAHEAD
                /* What the pool holds does not wait for the stream. */
                if(e.active && !e.failed && ra_holds(e.cursor.block)) r = KUI_SCI_STREAM_OK;
                else {
#endif
#if KUI_NATIVE_GD_STREAM_KEEP
                /* A full piece: the block started ahead is waited for too,
                 * since nothing may receive between two pieces. */
                if((!e.active && wait != UINT32_MAX) || e.failed || delivered >= wait) return;
#else
                if(!e.active || e.failed || delivered >= wait) return;
#endif
#ifdef KUI_RETAIL_CE
                /* read_part waits for its requested bytes, never for a
                 * speculative refill after its destination is full. */
                if(e.piece_set && e.piece_filled == e.piece_bytes) return;
#endif
                r = kui_sci_stream_wait();
#if KUI_RETAIL_CE_READAHEAD
                }
#endif
            }
        }
#if KUI_RETAIL_CE_READAHEAD
        /* Idle: the read-ahead goes on (r: the reception just ended). */
        if(!e.active) {
            if(e.ra_fill) ra_step(r);
            return;
        }
#endif
        if(!e.active || e.failed) return;
        if(r != KUI_SCI_STREAM_OK) {failure(r); continue;}
        uint32_t lba = e.cursor.block;
#ifdef KUI_RETAIL_CE
        if(!writable()) {
#if KUI_RETAIL_CE_READAHEAD
            if(ra_holds(lba)) return;
#endif
            /* The queue is full: keep at most one more card block ready. */
            if(!kui_sci_stream_ready(lba)) {
                r = kui_sci_stream_fetch(lba, TOKEN_LIMIT, retry_polled());
                if(r > KUI_SCI_STREAM_BUSY) failure(r);
            }
            return;
        }
#endif
        /* The run's next block starts before this one is checked and
         * copied: the card streams while the CPU works. If it cannot start,
         * its own fetch later retries it and counts the failure. */
        if(e.cursor.run > 1u && kui_sci_stream_ready(lba)
#if KUI_ARMADA_CE_STREAM
           && stream_event(KUI_ARMADA_CE_STREAM_BUS_DATA_PREFETCH,0)
#endif
#if KUI_TOY_TEST_BUILD
          ) {
#if KUI_TOY_SUITE_MODE == 7
            if(R.shared.stream.toy_suite_active) ++R.shared.stream.toy_suite_events;
            else
#endif
            (void)kui_sci_stream_fetch(lba + 1u, TOKEN_LIMIT, false);
        }
#else
          )
            (void)kui_sci_stream_fetch(lba + 1u, TOKEN_LIMIT, false);
#endif
#if KUI_ARMADA_CE_STREAM
        struct kui_armada_ce_stream_data_take held={lba,KUI_SCI_STREAM_PENDING,0,NULL};
        (void)stream_event(KUI_ARMADA_CE_STREAM_BUS_DATA_TAKE,(uintptr_t)&held);
        const uint8_t *block;
        if(held.copied) {block=held.block;r=(enum kui_sci_stream_result)held.result;}
        else block=kui_sci_stream_take(lba,&r);
#else
#if KUI_RETAIL_CE_READAHEAD
        /* A block the read-ahead holds is fed from the pool. */
        const bool pooled = ra_holds(lba);
        const uint8_t *block = pooled ? ra_block(lba) : kui_sci_stream_take(lba, &r);
        if(pooled) ++e.ra_served;
#elif KUI_BG_RUN
        const uint8_t *block = run_take(lba, &r);
        if(block) ++harvested;
        else if(kui_sci_run_held()) {
            /* The run still brings this block and needs no one to wait for
             * it: a call returns here as the interrupt does (the run's end
             * calls the interrupt back). A run that stops moving is ended
             * by sci3.c's still guard (docs/background-call-spec.md 5.1,
             * 5.3). */
            return;
        } else block = kui_sci_stream_take(lba, &r);
#else
        const uint8_t *block = kui_sci_stream_take(lba, &r);
#endif
#endif
        if(block) {
            e.retries = 0;
#ifdef KUI_RETAIL_CE
            e.early_polled = 0;
#endif
#if KUI_NATIVE_STOP_STEP || (KUI_SCI3 && KUI_CE_CDDA_COMPACT && KUI_ARMADA_CE_STREAM_RUNS)
            {
                enum kui_game_result fed = kui_retail_cursor_feed(&e.cursor, block);
                if(fed != KUI_GAME_OK) {
                    e.failed = KUI_GD_ERROR_IO;
#if KUI_NATIVE_STOP_STEP
                    stop_step(KUI_STOP_STEP_FEED | (uint32_t)fed);
#else
                    R.shared.stream.stats.ahead = 0x1200u | (uint32_t)fed;
#endif
                }
            }
#else
#if KUI_NATIVE_GD_STREAM_KEEP
            const struct kui_retail_cursor before=e.cursor;
#endif
            if(kui_retail_cursor_feed(&e.cursor, block) != KUI_GAME_OK) e.failed = KUI_GD_ERROR_IO;
#if KUI_NATIVE_GD_STREAM_KEEP
            /* The piece is full. The next one may begin inside this block:
             * it is fed again then, from the copy the reader keeps. */
            if(NATIVE_BYTE_STREAM(R.shared.service.command) && !R.shared.service.outputs[0]) {
                e.active=0;
                e.cursor=before;
            }
#endif
#endif
            ++delivered;
            ++e.since;
            /* The MMU profile's terminal page shows assembly/service state.
             * Keep its scheduling and ABI without these unshown counters. */
#if !KUI_NATIVE_GD_MMU_BUFFERS
            if(e.in_irq) ++e.stats.irq_blocks;
            else ++e.stats.call_blocks;
#endif
            if(e.cursor.done == e.cursor.count) {
                e.active = 0;
#if KUI_RETAIL_CE_READAHEAD
                ra_arm();
#endif
#if KUI_NATIVE_REQUEST_TIMING && !KUI_NATIVE_STANDALONE_READER && KUI_TOY_SUITE_MODE != 34
                uint32_t elapsed=e.stats.hooks-rd32(UINT32_C(0xffd8000c));
                if(elapsed>e.stats.releases) {
                    e.stats.releases=elapsed;
                    e.native_max_lba=R.shared.service.lba;
                    e.native_max_count=R.shared.service.count;
                }
#endif
            }
#if KUI_ARMADA_CE_STREAM
            if(stream_event(KUI_ARMADA_CE_STREAM_BUS_DATA_BLOCK,0)) return;
#endif
            continue;
        }
        if(r == KUI_SCI_STREAM_CRC) {
            failure(r);
#ifdef KUI_RETAIL_CE
            if(e.failed) return;
#else
            /* Prefetch may already have spent this visit's PIO allowance.
             * Check it at the loop head before attempting the reread. */
            continue;
#endif
        }
        /* BUSY: the next block, started early, still arrives; this one is
         * fetched again after it (not a failure of its own). */
        r = kui_sci_stream_fetch(lba, TOKEN_LIMIT, retry_polled());
#if KUI_TOY_SUITE_ASYNC_DEMAND
        if(bounded && r==KUI_SCI_STREAM_PENDING) return;
#endif
        if(r > KUI_SCI_STREAM_BUSY) failure(r);
    }
}
#if KUI_NATIVE_READAHEAD
static uint32_t native_readahead_visit(uint32_t event,uint32_t arg) {
    kui_native_ra_visit visit=(kui_native_ra_visit)(uintptr_t)
        R.vector600[KUI_NATIVE_RA_ENTRY_INDEX];
    /* An unbound auxiliary has no speculative receiver to quiesce. */
#if KUI_TOY_TEST_BUILD
    uint32_t frame=0u;
#if KUI_TOY_SUITE_MOVIE_POLL
    if(event==KUI_NATIVE_RA_DEMAND_GD_ENTER)frame=kui_toy_poll_frame;
#endif
    return visit?visit(event,arg,&R,frame):event==KUI_NATIVE_RA_QUIESCE;
}
#if KUI_TOY_FMV_COMPARE
void kui_retail_fmv_compare(uint32_t function,uint32_t input,int32_t result) {
    const struct kui_retail_gd *service=&R.shared.service;
    if(function==KUI_GD_REQUEST && result>0 &&
       (input==KUI_GD_PIOREAD || input==KUI_GD_DMAREAD))
        (void)native_readahead_visit(KUI_NATIVE_RA_FMV_REQUEST,0u);
    else if(function==KUI_GD_CHECK && input && input==service->token && !service->command &&
            (result==KUI_GD_COMPLETED || result==KUI_GD_FAILED))
        (void)native_readahead_visit(KUI_NATIVE_RA_FMV_ACK,(uint32_t)result);
}
#endif
static void deliver(uint32_t wait) {
    if(native_readahead_visit(KUI_NATIVE_RA_DELIVER,wait))return;
#if (KUI_TOY_SUITE_MODE == 26 || KUI_TOY_SUITE_MODE == 27 || KUI_TOY_SUITE_MODE == 28)
    /* A missing auxiliary cannot retire its receiver or resume its token.
     * The stock BUSY retry assumes one of its own blocks can complete. */
    if(R.shared.stream.state>=KUI_TOY_SCI_BURST_TOKEN)return;
#endif
    deliver_work(wait);
#else
    return visit?visit(event,arg,&R,0u):event==KUI_NATIVE_RA_QUIESCE;
}
static void deliver(uint32_t wait) {
    if(!native_readahead_visit(KUI_NATIVE_RA_DELIVER,wait))deliver_work(wait);
#endif
}
/* The stage proves every complete entry and the retained region pointer
 * against this immutable, separately gated low-resident descriptor. */
const struct kui_native_ra_low_ops kui_native_ra_reader_ops
    __attribute__((section(".rodata.native_readahead")))={
    KUI_NATIVE_RA_OPS_MAGIC,KUI_NATIVE_RA_VERSION,sizeof(struct kui_native_ra_low_ops),
    &kui_retail_async_region_storage,deliver_work,hook,unhook,
#if KUI_TOY_TEST_BUILD
    kui_sci_stream_fetch,
#if KUI_TOY_SUITE_MODE == 27 || KUI_TOY_SUITE_MODE == 28
    cold_burst_bus,
#else
    kui_sci_stream_poll,
#endif
    kui_sci_stream_take,
#else
    kui_sci_stream_fetch,kui_sci_stream_poll,kui_sci_stream_take,
#endif
    kui_sci_stream_stop,kui_sci_stream_busy,kui_retail_cursor_feed
};
#elif defined(KUI_RETAIL_CE)
static void deliver(uint32_t wait) {
    uint32_t before = R.shared.stream.stats.polled;
    deliver_work(wait);
    uint32_t blocks = R.shared.stream.stats.polled - before;
    uint32_t *maximum = e.in_irq ? &e.polled_irq_max : &e.polled_call_max;
    if(blocks > *maximum) *maximum = blocks;
}
#elif KUI_NATIVE_READER_DIAGNOSTIC && !KUI_NATIVE_REQUEST_TIMING
/* Diagnostic build only. These two counters are unused by the hybrid
 * scheduler. The worker samples/reset them under IMASK15; clock admission
 * happens at both capture endpoints. Never configure a game timer here. */
static void deliver(uint32_t wait) {
    uint32_t before=rd32(UINT32_C(0xffd8000c));
    deliver_work(wait);
    uint32_t elapsed=before-rd32(UINT32_C(0xffd8000c));
    uint32_t *maximum=e.in_irq?&e.stats.exec_int:&e.stats.execs;
    if(elapsed>*maximum) *maximum=elapsed;
}
#endif
static void report(void) {
    struct kui_retail_gd *s = &R.shared.service;
    if(!s->pending || e.token != s->token) return;
#if KUI_NATIVE_GD_DMA_STREAM
    if(NATIVE_BYTE_STREAM(s->command)) {
        if(e.failed) kui_retail_gd_native_dma_progress(s,s->completed_bytes,e.failed);
        return;
    }
#endif
#ifdef KUI_RETAIL_CE
    /* A DMA stream: the bytes written of its transfers. A PIO stream's
     * pieces are reported by the service (read_part). */
    if(s->command == KUI_RETAIL_GD_DMAREAD_STREAM) {
#if KUI_CE_QUARTZ
        /* After final placement, before exposing DMA_END. The stream
         * destination cursor may have moved since the piece began. */
        extern volatile uint32_t kui_ce_quartz_lba;
        if(s->count==248u && s->sector_bytes==2048u &&
           s->lba>=45000u && s->lba==kui_ce_quartz_lba &&
           e.piece_set && e.piece_physical && !e.failed && s->xfer_left &&
           e.piece_filled==e.piece_bytes &&
           e.piece_begin+e.piece_bytes==s->completed_bytes+s->xfer_left) {
            extern int qsk_entry(uint32_t,uint32_t,uint32_t,uint32_t);
            if(qsk_entry(e.piece_destination,e.piece_begin,e.piece_bytes,s->lba))
                e.failed=KUI_GD_ERROR_IO;
        }
#endif
        if(e.piece_set || e.failed)
            kui_retail_gd_stream_progress(s, e.piece_begin + e.piece_filled, e.failed);
        return;
    }
    if(s->command == KUI_RETAIL_GD_PIOREAD_STREAM) {
        /* Prefetch can fail before the next PIO_TRANSFER is submitted.
         * Wake the driver's request/error path now; do not invent a
         * transfer callback. Successful progress still belongs to its
         * synchronous read_part caller. */
        if(e.failed) {
            s->error = e.failed; s->status = KUI_GD_FAILED; s->pending = 0;
            s->diag.last_error = e.failed;
            s->interrupts |= KUI_RETAIL_GD_IRQ_DRIVE;
        }
        return;
    }
    /* Prefetch can finish the cursor before its final bytes reach CE.
     * Ordinary reads complete only at the destination, never in the queue.
     * PIO stream progress remains owned by read_part's service caller. */
    kui_retail_gd_progress(s, e.piece_filled / s->sector_bytes, e.failed);
#else
#if KUI_NATIVE_SESSION_CONTROLS
    kui_retail_gd_progress_epoch(s,e.disc_generation,e.token,e.cursor.done,e.failed);
#else
    kui_retail_gd_progress(s, e.cursor.done, e.failed);
#endif
#endif
#if KUI_NATIVE_TOY_MOVIE_CAPTURE && KUI_NATIVE_READAHEAD
    if(!s->pending) (void)native_readahead_visit(KUI_NATIVE_RA_MOVIE_COMPLETE,0u);
#endif
}
static bool reads(uint32_t command) {
#if KUI_NATIVE_GD_DMA_STREAM
    if(NATIVE_BYTE_STREAM(command)) return true;
#endif
#if KUI_NATIVE_GD_LEGACY_STREAM
    if(command == KUI_RETAIL_GD_DMAREAD_LEGACY_STREAM) return true;
#endif
#ifdef KUI_RETAIL_CE
    if(command == KUI_RETAIL_GD_DMAREAD_STREAM || command == KUI_RETAIL_GD_PIOREAD_STREAM) return true;
#endif
    return command == KUI_GD_PIOREAD || command == KUI_GD_DMAREAD;
}
static void start(void) {
    struct kui_retail_gd *s = &R.shared.service;
#if KUI_BG_RUN && !defined(KUI_RETAIL_CE)
    if(kui_sci_run_held()) (void)run_end();
    run.out = 0; run.resume = 0; run.short_row = 0;
#endif
    e.token = s->token;
#if KUI_NATIVE_SESSION_CONTROLS
    e.disc_generation=s->disc_generation;
#endif
#if KUI_NATIVE_REQUEST_TIMING && !KUI_NATIVE_STANDALONE_READER
    e.stats.hooks=rd32(UINT32_C(0xffd8000c));
#endif
    e.failed = 0; e.retries = 0; e.active = 0;
#if KUI_NATIVE_STOP_STEP
    R.shared.service.diag.rejected = 0;
#endif
#if KUI_TOY_SUITE_MODE == 34
    /* The old command's recovery cannot carry into a new request. */
    R.shared.stream.toy_suite_pio_retry=0u;
#elif KUI_TOY_SUITE_SLOW_RETRY
    R.shared.stream.toy_suite_slow_pending=0u;
#endif
#if KUI_NATIVE_PACED_CHECK
    e.stats.exec_int=0u;
#endif
#if KUI_NATIVE_GD_STREAM_KEEP
    /* A later piece of the same request: the cursor stands before the block
     * that filled the piece before it. Every other start, a request's or a
     * command 28 transfer's, comes with no byte completed. */
    const uint32_t behind=s->completed_bytes;
    if(!behind)
#endif
    e.cursor.done = 0; /* a read that fails here delivered nothing */
    uint32_t lba=s->lba,count=s->count;
    void *context=NULL;
#if KUI_NATIVE_GD_DMA_STREAM && !KUI_NATIVE_GD_STREAM_KEEP
    if(NATIVE_BYTE_STREAM(s->command)) {
        context=(void *)(uintptr_t)s->completed_bytes;
        lba+=s->completed_bytes/s->sector_bytes;
        count=(s->completed_bytes%s->sector_bytes+s->outputs[0]+s->sector_bytes-1u)/s->sector_bytes;
    }
#endif
#ifdef KUI_RETAIL_CE
    e.piece_set = 0; e.piece_begin = e.piece_bytes = e.piece_filled = 0;
    e.spill_from = e.spill_bytes = 0;
    e.early_polled = 0;
#if KUI_RETAIL_CE_READAHEAD
    e.ra_fill = 0; /* the request's own stream from here, or the pool */
#endif
#else
    e.destination = s->destination;
#if KUI_NATIVE_GD_VRAM_DMA
    /* dma_guest already validated the entire physical piece. Preserve its
     * admitted PVR view rather than rebasing it into same-offset main RAM. */
    uint32_t area=s->destination&0x1f000000u;
    if((area==0x04000000u || area==0x05000000u) && (s->command==KUI_GD_DMAREAD ||
       s->command==KUI_RETAIL_GD_DMAREAD_STREAM ||
       s->command==KUI_RETAIL_GD_DMAREAD_LEGACY_STREAM))
        e.destination=(s->destination&0x1fffffffu)|0xa0000000u;
    else
#endif
#if KUI_NATIVE_GD_PIO_STREAM
    /* PIO is a CPU copy in the caller's active address space. Its numeric
     * 0c addresses may be virtual process slots, whereas DMA stays physical. */
    if(!(s->cpu_mmu && (s->command==KUI_GD_PIOREAD ||
                        s->command==KUI_RETAIL_GD_PIOREAD_STREAM)))
#endif
#if KUI_NATIVE_GD_WAVE_DMA
    /* Request admission already bounded the span to wave memory. Keep that
     * view (uncached P2) rather than rebasing it into same-offset main RAM. */
    if(s->command == KUI_GD_DMAREAD &&
       (s->destination & UINT32_C(0x1fe00000)) == UINT32_C(0x00800000))
        e.destination = (s->destination & UINT32_C(0x1fffffff)) | UINT32_C(0xa0000000);
    else
#endif
#if KUI_NATIVE_GD_SOUND_READ
        /* docs/cdda-sound-memory-read-spec.md 4.1 (b): the physical address
         * kept, so a read into sound memory is not rebased into main RAM. */
        e.destination = KUI_NATIVE_GD_SOUND_REBASE(s->destination);
#else
        e.destination = (s->destination & 0x00ffffffu) | 0x8c000000u;
#endif
#if KUI_NATIVE_GD_STREAM_KEEP
    e.destination-=behind;
#endif
#endif
    if(
#if KUI_NATIVE_STANDALONE_FOREGROUND
       R.shared.port.fault ||
#endif
       (!e.opened && !open_bus()) ||
#if KUI_NATIVE_GD_STREAM_KEEP
       (!behind &&
#else
       (
#endif
       kui_retail_cursor_begin(&e.cursor, e.manifest, lba, count,
           s->sector_bytes == KUI_GAME_RAW_BYTES ? KUI_GAME_SECTOR_RAW : KUI_GAME_SECTOR_MODE1,
           write_out, context) != KUI_GAME_OK)) {
        e.failed = KUI_GD_ERROR_IO;
#if KUI_NATIVE_STOP_STEP
        stop_step(e.opened ? KUI_STOP_STEP_LOCATE | KUI_GAME_RANGE : KUI_STOP_STEP_OPEN);
#elif KUI_SCI3 && KUI_CE_CDDA_COMPACT && KUI_ARMADA_CE_STREAM_RUNS
        R.shared.stream.stats.ahead = e.opened ? 0x1100u : 0x1000u;
#endif
        return;
    }
    e.active = 1;
#if KUI_BG_RUN && !defined(KUI_RETAIL_CE)
    if(!run_plain()) ++run.skipped;
#endif
#if KUI_RETAIL_CE_READAHEAD
    e.ra_seq = e.cursor.block == e.ra_expect || ra_holds(e.cursor.block);
#endif
#ifdef KUI_RETAIL_CE
    /* An ordinary read's piece is its whole destination: physical when P1
     * or P2 (or, for a DMA, a physical address), else CE's virtual one.
     * Streams' pieces come with their transfers. */
    if(s->command == KUI_GD_PIOREAD || s->command == KUI_GD_DMAREAD) {
        uint32_t d = s->destination, area = d & 0xff000000u;
#if KUI_RETAIL_CE_VRAM_READ
        /* Every admitted DMA destination is physical: RAM or PVR memory. */
        bool physical = area == 0x8c000000u || area == 0xac000000u || s->command == KUI_GD_DMAREAD;
#else
        bool physical = area == 0x8c000000u || area == 0xac000000u ||
            (area == 0x0c000000u && s->command == KUI_GD_DMAREAD);
#endif
        piece(0, s->request_bytes, physical ? (d & 0x1fffffffu) | 0x80000000u : d, NULL, physical);
    }
#endif
}
#if KUI_VMU_NATIVE_BACKGROUND
extern volatile uint32_t kui_retail_hook_active,kui_retail_hook_fault;
#ifdef KUI_RETAIL_ASYNC_TEST
extern uint32_t kui_retail_async_vmu_test_sr(void);
#define native_loan_sr kui_retail_async_vmu_test_sr
#else
static uint32_t native_loan_sr(void) {
    uint32_t sr;
    __asm__ __volatile__("stc sr,%0":"=r"(sr)::"memory");
    return sr;
}
#endif
static void native_loan_fault(void) {
    e.native_loan_state=KUI_VMU_NATIVE_ASYNC_LOAN_QUARANTINED;
    R.shared.card.device.sd.ready=false;
    e.failed=KUI_GD_ERROR_IO;
    kui_retail_hook_fault=1u;
}
#if KUI_NATIVE_SDK_SCI_STRUCTURAL
/* This profile never installs the raw-vector VBR. Its writer may borrow SCI
 * only while the original admitted SDK still owns the interrupt context. */
static bool native_loan_vector_lost(void) {
    return vbr_get()!=R.vector600[KUI_NATIVE_SDK_SCI_VBR_INDEX];
}
#endif
enum kui_vmu_native_async_loan_result kui_retail_native_async_loan_begin(
    struct kui_loader_sd *copied_card) {
    if((native_loan_sr()&UINT32_C(0xf0))!=UINT32_C(0xf0))
        return KUI_VMU_NATIVE_ASYNC_LOAN_CONTEXT;
    if(!copied_card || e.native_loan_state==KUI_VMU_NATIVE_ASYNC_LOAN_QUARANTINED)
        return KUI_VMU_NATIVE_ASYNC_LOAN_FAULT;
    if(native_loan_blocked() || kui_retail_hook_active)
        return KUI_VMU_NATIVE_ASYNC_LOAN_BUSY;
    kui_retail_hook_active=1u;
    const struct kui_retail_gd *s=&R.shared.service;
    /* A completed command may still await CHECK. Its terminal result does
     * not own SCI; a pending command, receiver or released handler does. */
    if(!s->initialized || s->pending || s->executing || e.active || e.in_irq ||
       e.release.depth ||
#if KUI_NATIVE_READAHEAD
       !native_readahead_visit(KUI_NATIVE_RA_QUIESCE,0u) ||
#endif
       kui_sci_stream_busy()) {
        kui_retail_hook_active=0u;return KUI_VMU_NATIVE_ASYNC_LOAN_BUSY;
    }
    if(R.shared.card.transport!=KUI_STORAGE_SCI || !R.shared.card.device.sd.ready ||
       R.shared.card.device.sd.slow || !R.shared.card.device.sd.blocks ||
       R.shared.card.stream.active || R.shared.port.fault ||
       e.opened!=(uint32_t)R.shared.port.acquired) goto fault;
    e.native_loan_state=KUI_VMU_NATIVE_ASYNC_LOAN_STOPPING;
    unhook();
    if((e.opened && kui_sci_stream_stop()!=KUI_SCI_STREAM_OK) ||
       kui_sci_stream_busy() || R.shared.stream.state || R.shared.port.fault ||
       e.opened!=(uint32_t)R.shared.port.acquired || e.release.armed ||
       e.release.depth || e.hooked ||
#if KUI_NATIVE_SDK_SCI_STRUCTURAL
       native_loan_vector_lost()
#else
       vbr_get()==our_vbr()
#endif
       ) goto fault;
    kui_sci_stream_discard();
    if(e.opened) kui_sci_sd_release();
    if(R.shared.port.acquired || R.shared.port.fault) goto fault;
    e.opened=0u;
    *copied_card=R.shared.card.device.sd;
    e.native_loan_state=KUI_VMU_NATIVE_ASYNC_LOAN_WRITER;
    return KUI_VMU_NATIVE_ASYNC_LOAN_OK;
fault:
    native_loan_fault();kui_retail_hook_active=0u;
    return KUI_VMU_NATIVE_ASYNC_LOAN_FAULT;
}
enum kui_vmu_native_async_loan_result kui_retail_native_async_loan_end(bool healthy) {
    if((native_loan_sr()&UINT32_C(0xf0))!=UINT32_C(0xf0))
        return KUI_VMU_NATIVE_ASYNC_LOAN_CONTEXT;
    const struct kui_retail_gd *s=&R.shared.service;
    if(e.native_loan_state!=KUI_VMU_NATIVE_ASYNC_LOAN_WRITER ||
       kui_retail_hook_active!=1u || !healthy || R.shared.port.acquired ||
       R.shared.port.fault || e.opened || kui_sci_stream_busy() || R.shared.stream.state ||
       !R.shared.card.device.sd.ready || e.active || e.in_irq || e.release.depth ||
       e.release.armed || e.hooked ||
#if KUI_NATIVE_SDK_SCI_STRUCTURAL
       native_loan_vector_lost() ||
#else
       vbr_get()==our_vbr() ||
#endif
       !s->initialized || s->pending || s->executing) {
        native_loan_fault();
        if(kui_retail_hook_active==1u) kui_retail_hook_active=0u;
        return KUI_VMU_NATIVE_ASYNC_LOAN_FAULT;
    }
    /* Preserve the completed handle and cursor; a future read starts its
     * own cursor and reacquires the bus through open_bus, never here. */
    e.native_loan_state=KUI_VMU_NATIVE_ASYNC_LOAN_IDLE;
    kui_retail_hook_active=0u;
    /* The later read-ahead TICK observes IDLE on the auxiliary stack.
     * Do not restart storage from this still-unwinding loan callback. */
    return KUI_VMU_NATIVE_ASYNC_LOAN_OK;
}
#if KUI_NATIVE_SESSION_CONTROLS
int kui_retail_async_session_begin(struct kui_loader_sd *loan) {
    if((native_loan_sr()&UINT32_C(0xf0))!=UINT32_C(0xf0) || !loan)return -1;
    if(e.native_loan_state==KUI_VMU_NATIVE_ASYNC_LOAN_QUARANTINED)return -1;
    if(native_loan_blocked() || kui_retail_hook_active)return 0;
    const struct kui_retail_gd *s=&R.shared.service;
    if(!s->initialized || s->pending || s->executing || e.active || e.in_irq || e.release.depth)return 0;
    if(R.shared.card.transport!=KUI_STORAGE_SCI || !R.shared.card.device.sd.ready ||
       R.shared.card.device.sd.slow || !R.shared.card.device.sd.blocks ||
       R.shared.card.stream.active || R.shared.port.fault ||
       e.opened!=(uint32_t)R.shared.port.acquired) {
        native_loan_fault();return -1;
    }
#if KUI_NATIVE_READAHEAD
    /* RESET must reach the auxiliary before loan_begin changes IDLE. A
     * WRITER/STOPPING visit deliberately refuses cache policy mutations. */
    if(!native_readahead_visit(KUI_NATIVE_RA_RESET,0u))return 0;
#endif
    enum kui_vmu_native_async_loan_result result=kui_retail_native_async_loan_begin(loan);
    return result==KUI_VMU_NATIVE_ASYNC_LOAN_OK?1:
        result==KUI_VMU_NATIVE_ASYNC_LOAN_BUSY?0:-1;
}
void kui_retail_async_session_rebind(const struct kui_retail_manifest *next) {
    const struct kui_retail_gd *s=&R.shared.service;
    if((native_loan_sr()&UINT32_C(0xf0))!=UINT32_C(0xf0) || !next ||
       e.native_loan_state!=KUI_VMU_NATIVE_ASYNC_LOAN_WRITER || kui_retail_hook_active!=1u ||
       e.active || e.in_irq || e.opened || e.hooked || e.release.armed || e.release.depth ||
       R.shared.port.acquired || R.shared.port.fault || kui_sci_stream_busy() || R.shared.stream.state ||
       !s->initialized || s->pending || s->executing || s->disc_lid!=KUI_RETAIL_DISC_READY ||
       s->tracks!=next->slots || s->track_count!=next->track_count) {
        native_loan_fault();return;
    }
    e.manifest=next;memset(&e.cursor,0,sizeof(e.cursor));
    e.token=e.destination=e.since=e.failed=e.retries=0u;
    e.disc_generation=s->disc_generation;
    e.target=next->reader==KUI_RETAIL_READER_ASYNC_EAGER?TARGET_Y:TARGET_X;
}
#endif
#endif
#if KUI_ARMADA_CE_VMU_WRITE_RUNTIME
#if !defined(KUI_RETAIL_CE) || !defined(KUI_RETAIL_ASYNC)
#error "CE VMU storage loans require the CE asynchronous reader"
#endif
extern volatile uint32_t kui_retail_hook_active,kui_retail_hook_fault;
extern volatile uint32_t kui_retail_ce_deferred[2];
extern void kui_retail_ce_vmu_loan_wake(void);
#ifdef KUI_RETAIL_ASYNC_TEST
extern uint32_t kui_retail_async_vmu_test_sr(void);
extern void kui_retail_async_vmu_test_set_sr(uint32_t);
#define loan_sr kui_retail_async_vmu_test_sr
#define loan_set_sr kui_retail_async_vmu_test_set_sr
#else
static uint32_t loan_sr(void) {
    uint32_t sr;
    __asm__ __volatile__("stc sr,%0":"=r"(sr)::"memory");
    return sr;
}
static void loan_set_sr(uint32_t sr) {
    __asm__ __volatile__("ldc %0,sr"::"r"(sr):"memory");
}
#endif
static bool loan_blocked(void) {
    return e.vmu_loan_state!=KUI_ARMADA_CE_VMU_LOAN_IDLE;
}
static void loan_fault(void) {
    struct kui_retail_gd *s=&R.shared.service;
    e.vmu_loan_state=KUI_ARMADA_CE_VMU_LOAN_QUARANTINED;
    s->storage_deferred=1u;
    R.shared.card.device.sd.ready=false;
    e.failed=KUI_GD_ERROR_IO;kui_retail_hook_fault=1u;
    if(s->pending && reads(s->command)) {
        s->error=KUI_GD_ERROR_IO;s->diag.last_error=s->error;
        s->status=KUI_GD_FAILED;s->pending=0u;s->xfer_left=0u;
        s->interrupts|=KUI_RETAIL_GD_IRQ_DRIVE|KUI_RETAIL_GD_IRQ_DMA_END;
    }
}
enum kui_armada_ce_vmu_loan_result kui_retail_async_vmu_loan_begin(
    struct kui_loader_sd *copied_card) {
    uint32_t sr=loan_sr();
    if(sr&UINT32_C(0x100000f0)) return KUI_ARMADA_CE_VMU_LOAN_CONTEXT;
    if(!copied_card) return KUI_ARMADA_CE_VMU_LOAN_FAULT;
    loan_set_sr(sr|0xf0u);
    struct kui_retail_gd *s=&R.shared.service;
    if(e.vmu_loan_state==KUI_ARMADA_CE_VMU_LOAN_QUARANTINED) {
        loan_set_sr(sr);return KUI_ARMADA_CE_VMU_LOAN_FAULT;
    }
    if(loan_blocked() || kui_retail_hook_active) {
        loan_set_sr(sr);return KUI_ARMADA_CE_VMU_LOAN_BUSY;
    }
    kui_retail_hook_active=1u;
    /* A terminal GD handle remains owned until CHECK consumes it. Its token,
     * result and completed output do not require SCI ownership. In particular
     * the CE caller may be waiting for this VMU reply before that CHECK.
     * Keep every pending command and any live/unfilled output excluded. */
    if(!s->initialized || s->pending || s->executing ||
       s->callback_due || kui_retail_ce_deferred[0] || e.active || e.spill_bytes ||
       (e.piece_set && (!e.piece_bytes || e.piece_filled!=e.piece_bytes)) ||
       e.piece_direct || e.in_irq || kui_sci_stream_busy()) {
        kui_retail_hook_active=0u;loan_set_sr(sr);return KUI_ARMADA_CE_VMU_LOAN_BUSY;
    }
    if(R.shared.card.transport!=KUI_STORAGE_SCI || !R.shared.card.device.sd.ready ||
       R.shared.port.fault || e.opened!=(uint32_t)R.shared.port.acquired ||
       e.vmu_loan_generation==UINT32_MAX) {
        loan_fault();kui_retail_hook_active=0u;loan_set_sr(sr);
        return KUI_ARMADA_CE_VMU_LOAN_FAULT;
    }
#if KUI_ARMADA_CE_STREAM
    if(!stream_event(KUI_ARMADA_CE_STREAM_BUS_STORAGE_CLAIM,0)) {
        kui_retail_hook_active=0u;loan_set_sr(sr);return KUI_ARMADA_CE_VMU_LOAN_BUSY;
    }
#endif
    ++e.vmu_loan_generation;
    e.vmu_loan_state=KUI_ARMADA_CE_VMU_LOAN_STOPPING;s->storage_deferred=1u;
    unhook();
    uint32_t opened=e.opened;
    kui_retail_hook_active=0u;
    loan_set_sr(sr);
    /* No receiver was in flight at claim. CMD12's bounded card busy wait
     * runs with interrupts restored. GD calls/SCI IRQ/audio workers observe
     * the loan independently of the now-free GD entry lock. */
    enum kui_sci_stream_result stopped=opened?kui_sci_stream_stop():KUI_SCI_STREAM_OK;
    loan_set_sr(sr|0xf0u);
    if(kui_retail_hook_active) {
        loan_fault();loan_set_sr(sr);return KUI_ARMADA_CE_VMU_LOAN_FAULT;
    }
    kui_retail_hook_active=1u;
    if(e.vmu_loan_state!=KUI_ARMADA_CE_VMU_LOAN_STOPPING ||
       stopped!=KUI_SCI_STREAM_OK || kui_sci_stream_busy() || R.shared.stream.state ||
       R.shared.port.fault || e.opened!=opened ||
       (opened && !R.shared.port.acquired)) {
        loan_fault();kui_retail_hook_active=0u;loan_set_sr(sr);
        return KUI_ARMADA_CE_VMU_LOAN_FAULT;
    }
    kui_sci_stream_discard();
    if(opened) kui_sci_sd_release();
    if(R.shared.port.acquired || R.shared.port.fault) {
        loan_fault();kui_retail_hook_active=0u;loan_set_sr(sr);
        return KUI_ARMADA_CE_VMU_LOAN_FAULT;
    }
    e.opened=0u;
    *copied_card=R.shared.card.device.sd;
    e.vmu_loan_state=KUI_ARMADA_CE_VMU_LOAN_WRITER;
    kui_retail_hook_active=0u;loan_set_sr(sr);
    return KUI_ARMADA_CE_VMU_LOAN_OK;
}
enum kui_armada_ce_vmu_loan_result kui_retail_async_vmu_loan_end(bool healthy) {
    uint32_t sr=loan_sr();
    if(sr&UINT32_C(0x100000f0)) return KUI_ARMADA_CE_VMU_LOAN_CONTEXT;
    loan_set_sr(sr|0xf0u);
    if(e.vmu_loan_state!=KUI_ARMADA_CE_VMU_LOAN_WRITER ||
       kui_retail_hook_active || !healthy || R.shared.port.acquired ||
       R.shared.port.fault || e.opened || kui_sci_stream_busy() || R.shared.stream.state ||
       !R.shared.service.storage_deferred || !e.vmu_loan_generation) {
        loan_fault();kui_retail_ce_vmu_loan_wake();loan_set_sr(sr);
        return KUI_ARMADA_CE_VMU_LOAN_FAULT;
    }
    kui_retail_hook_active=1u;
#if KUI_ARMADA_CE_STREAM
    if(!stream_event(KUI_ARMADA_CE_STREAM_BUS_STORAGE_RELEASE,0)) {
        loan_fault();kui_retail_hook_active=0u;kui_retail_ce_vmu_loan_wake();loan_set_sr(sr);
        return KUI_ARMADA_CE_VMU_LOAN_FAULT;
    }
#endif
    e.vmu_loan_state=KUI_ARMADA_CE_VMU_LOAN_IDLE;
    struct kui_retail_gd *s=&R.shared.service;
    s->storage_deferred=0u;
    /* A request accepted during the loan already owns its real token and
     * copied parameters. Wake its driver; the next GD call starts its cursor
     * in CE's own address space, never on this storage worker's stack. */
    if(s->pending && reads(s->command)) {
        s->interrupts|=KUI_RETAIL_GD_IRQ_DRIVE;
        if(s->command==KUI_RETAIL_GD_DMAREAD_STREAM && s->xfer_left)
            s->interrupts|=KUI_RETAIL_GD_IRQ_DMA_END;
    }
    kui_retail_hook_active=0u;kui_retail_ce_vmu_loan_wake();loan_set_sr(sr);
    return KUI_ARMADA_CE_VMU_LOAN_OK;
}
#endif
void kui_retail_async_call(uint32_t function) {
#if KUI_NATIVE_STANDALONE_READER
    kui_native_standalone_bind();
#endif
#if KUI_VMU_NATIVE_BACKGROUND
    if(native_loan_blocked()) return;
#endif
    uint32_t wait = 0;
#if KUI_BG_RUN && !defined(KUI_RETAIL_CE)
    if(kui_sci_run_held() && function != KUI_GD_EXEC && function != KUI_GD_CHECK && function != KUI_GD_DRIVE)
        (void)run_end();
#endif
#if KUI_ARMADA_CE_VMU_WRITE_RUNTIME
    if(loan_blocked()) return;
    struct kui_retail_gd *s=&R.shared.service;
    if(s->pending && reads(s->command) && e.token!=s->token) {
        start();
        if(s->command==KUI_RETAIL_GD_DMAREAD_STREAM && s->xfer_left)
            piece(s->completed_bytes,s->xfer_left,
                (s->xfer_destination&0x1fffffffu)|0x80000000u,NULL,true);
    }
#endif
#ifdef KUI_RETAIL_CE
    install();
    kui_sci_stream_token_budget(e.isr && function != KUI_GD_PIO_TRANSFER);
#endif
#if KUI_TOY_SUITE_ASYNC_DEMAND
    if(function!=KUI_GD_EXEC) R.shared.stream.toy_suite_kick=0u;
    if(function==KUI_GD_CHECK && (
#if KUI_TOY_SUITE_MOVIE_POLL
       R.shared.stream.toy_suite_poll ||
#endif
       (e.active && R.shared.stream.toy_suite_active && movie_poll_can_yield() && sdk_sci_ready()))) {
        report();return;
    }
#endif
    if(e.active) {
        hook();
#if !KUI_RETAIL_NATIVE_HYBRID
        if(function == KUI_GD_EXEC) {
            ++e.stats.execs;
            if(kui_retail_hook_sr & 0xf0u) ++e.stats.exec_int; /* IMASK: a handler */
        }
#endif
        /* An EXEC or CHECK waits for the blocks nothing delivered since the
         * previous one, up to the target: the data a game waits for keeps
         * coming while the interrupt is held off. */
#if KUI_BG_TAIL
        /* The read's tail: the interrupt delivers blocks but only a GD call
         * reports a read done, so a read the interrupt finishes stays
         * pending until the game's next call. A call that finds the read in
         * its last sectors waits for all of them instead (up to the target),
         * and the read is reported done before the call returns. Otherwise
         * the call waits as below. (The waits counter is not kept: no row of
         * this reader's page shows it, and the module has no bytes to spare.) */
        if(tops_up(function)) {
            if(e.cursor.count - e.cursor.done <= TAIL_SECTORS) wait = e.target;
            else if(e.since < e.target) wait = e.target - e.since;
        }
#else
#if KUI_TOY_TEST_BUILD
        if(
#if KUI_TOY_SUITE_MOVIE_POLL
           !R.shared.stream.toy_suite_poll &&
#endif
           tops_up(function) && e.since < e.target) {
#else
        if(tops_up(function) && e.since < e.target) {
#endif
            wait = e.target - e.since;
            /* (The wide tail trial does not keep the waits counter: no row
             * of its page shows it, and the module has no bytes to spare.) */
#if !KUI_NATIVE_GD_MMU_BUFFERS && !KUI_TOY_SUITE_MOVIE_POLL && !KUI_BG_TAIL_WIDE
            ++e.stats.waits;
#endif
        }
#if KUI_BG_TAIL_WIDE
        /* The read's tail: the interrupt delivers blocks but only a GD call
         * reports a read done, so a read the interrupt finishes stays
         * pending until the game's next call. When the blocks this extent
         * still needs (all the read's, unless it spans extents) are more
         * than this call would wait for but at most TAIL_EXTRA more, the
         * call waits for all of them. */
        if(tops_up(function) && e.cursor.run - wait - 1u < TAIL_EXTRA) wait = e.cursor.run;
#endif
#endif
    }
    deliver(wait);
#if KUI_TOY_SUITE_ASYNC_DEMAND
    R.shared.stream.toy_suite_kick=0u;
#endif
    report();
}
#if KUI_TOY_SUITE_ASYNC_DEMAND
bool kui_retail_native_demand_wake(void) {
    if(kui_retail_hook_active || native_loan_blocked() || !e.active || e.failed || e.in_irq ||
       !e.opened || !R.shared.stream.toy_suite_active || !R.shared.service.pending ||
       R.shared.service.token!=e.token || !sdk_sci_ready()) return false;
    if(kui_sci_stream_busy()) {
        /* The SDK may rewrite IPRB without moving its vector table. */
        hook();
        return false;
    }
    e.in_irq=2u;
    hook();deliver(0);e.in_irq=0u;
    report();
    if(!kui_sci_stream_busy()) unhook();
    return true;
}
#endif
#if KUI_NATIVE_LOADER_TIMELINE && !KUI_NATIVE_STANDALONE_READER
/* Installed only after retained-region binding from the typed immutable
 * worker descriptor. Bootstrap workspace and normal mode keep this zero. */
void __attribute__((noipa)) kui_retail_async_trace(uint32_t exit,uint32_t function) {
#if KUI_TOY_SUITE_ASYNC_DEMAND
#if KUI_TOY_SUITE_MOVIE_POLL
    uint32_t poll=0u;
    if(R.shared.stream.toy_suite_active && topping(function))
        poll=native_readahead_visit(exit?KUI_NATIVE_RA_DEMAND_GD_LEAVE:
            KUI_NATIVE_RA_DEMAND_GD_ENTER,function);
#if KUI_TOY_SUITE_REFILL_SLICE
    /* Keep the exact scheduled and one-pass callers distinguishable for
     * the auxiliary. Both still use status-only CHECK. */
    R.shared.stream.toy_suite_poll=poll-2u<2u?poll-1u:0u;
#else
    R.shared.stream.toy_suite_poll=poll-2u<2u;
#endif
#else
    if(R.shared.stream.toy_suite_active && topping(function))
        (void)native_readahead_visit(exit?KUI_NATIVE_RA_DEMAND_GD_LEAVE:
            KUI_NATIVE_RA_DEMAND_GD_ENTER,function);
#endif
#else
    void (*visit)(uint32_t,uint32_t,uint32_t,void *)=
        (void (*)(uint32_t,uint32_t,uint32_t,void *))(uintptr_t)R.vector600[11];
    if(visit)visit(exit,function,kui_retail_hook_sr,&R);
#endif
}
#endif
#if KUI_NATIVE_STANDALONE_FOREGROUND
#include "native_standalone_foreground.inc"
#endif
#if KUI_VC2_VMU_LATE || KUI_SMASH_MENU_LOADER
#if !KUI_NATIVE_STANDALONE_FOREGROUND || defined(KUI_RETAIL_CE)
#error "VC2 helper hydration requires the native foreground reader"
#endif
uint32_t __attribute__((noinline,noclone,externally_visible,section(".vc2_late_raw")))
kui_vc2_ce_vmu_read_card(uint32_t card_lba,uint8_t out[512]
#if KUI_SMASH_MENU_LOADER
    ,uint32_t asked
#endif
    ) {
#if KUI_SMASH_MENU_LOADER
    /* The menu's music reads through here too, beside the menu's own work
     * (docs/smash-menu-music-spec.md). */
    const uint32_t count=asked&~(KUI_SMASH_MENU_MUSIC_SOFT|KUI_SMASH_MENU_MUSIC_PROGRAMMED|KUI_SMASH_MENU_PROBE);
#else
    const uint32_t count=1u;
#endif
    const struct kui_retail_manifest *m=e.manifest;
    const struct kui_retail_gd *s=&R.shared.service;
    if(R.shared.port.fault)return KUI_SCI_STREAM_RESET;
    /* The launch map pins both image and helper extents to this same card.
     * Refuse before bus acquisition or output writes if the serialized
     * foreground reader has not relinquished its completed GD piece. Stage
     * validation pins 0<=start<end<=card_sectors<=2^32; an inclusive span
     * ceiling keeps both LBA bounds in 32-bit arithmetic, including end 2^32. */
    if(!out || !m ||
#if KUI_SMASH_MENU_LOADER
       !count || count>4096u ||
       (uintptr_t)out>UINTPTR_MAX-count*512u ||
#endif
       (uint32_t)(card_lba-(uint32_t)m->partition_start)>
           (uint32_t)(m->partition_end-m->partition_start-1u) ||
#if KUI_SMASH_MENU_LOADER
       count-1u>(uint32_t)(m->partition_end-m->partition_start-1u)-
           (uint32_t)(card_lba-(uint32_t)m->partition_start) ||
       (uint64_t)card_lba+count>m->card_sectors ||
#else
       card_lba>=m->card_sectors ||
#endif
       !s->initialized || s->pending || s->executing ||
       e.active || e.in_irq || e.hooked || e.opened ||
       e.release.armed || e.release.depth || R.shared.port.acquired ||
       R.shared.stream.state)
        return KUI_SCI_STREAM_BUSY;
    enum kui_sci_stream_result result=KUI_SCI_STREAM_RESET;
#if KUI_SMASH_MENU_LOADER
    /* Nothing is read: whether the card is free for its other user. */
    if(asked&KUI_SMASH_MENU_PROBE)return KUI_SCI_STREAM_OK;
    bool dma_failed=false;
#endif
    if(open_bus()) for(uint32_t i=0u;i<count;i++) {
#if KUI_SMASH_MENU_LOADER
        result=kui_sci_stream_fetch(card_lba+i,TOKEN_LIMIT,(asked&KUI_SMASH_MENU_MUSIC_PROGRAMMED)!=0u);
#else
        /* The accepted CE helper hydration is a masked one-block read.
         * Retain its programmed receive policy; outer capsule runs keep
         * their independent batched DMA path below. */
        result=kui_sci_stream_fetch(card_lba+i,TOKEN_LIMIT,true);
#endif
        if(result==KUI_SCI_STREAM_OK) {
#if KUI_SMASH_MENU_LOADER
            /* Hydration owns a quiescent reader, so an idle channel can use
             * the existing bounded DMA receiver. A busy channel may choose
             * PIO before starting. After DMA starts, deferred finish either
             * completes this block or ends the operation: never resume it or
             * retry it through PIO at an uncertain card position. */
            for(uint32_t poll=0u;kui_sci_stream_busy() && poll<200000u;poll++) {
                result=kui_sci_stream_poll(true);
                if(result!=KUI_SCI_STREAM_OK && result!=KUI_SCI_STREAM_PENDING)break;
            }
            if(kui_sci_stream_busy() || result==KUI_SCI_STREAM_PENDING)result=KUI_SCI_STREAM_OVERRUN;
            if(result!=KUI_SCI_STREAM_OK) {dma_failed=true;break;}
#endif
            const uint8_t *block=kui_sci_stream_take(card_lba+i,&result);
            if(block)memcpy(out+i*512u,block,512u);
            else if(result==KUI_SCI_STREAM_OK)result=KUI_SCI_STREAM_RESET;
        }
        if(result!=KUI_SCI_STREAM_OK)break;
    }
    /* Includes failed acquisition/open, token/CRC failure and success.
     * An uncertain stop is deliberately not released or reacquired; the
     * existing foreground teardown latches the fault until reinitialization. */
    native_foreground_complete();
#if KUI_SMASH_MENU_LOADER
    /* A block of music that the menu's traffic cut short is asked for again.
     * The teardown above has latched any card it could not stop. */
    if(dma_failed && !(asked&KUI_SMASH_MENU_MUSIC_SOFT))R.shared.port.fault=true;
#endif
    return R.shared.port.fault?KUI_SCI_STREAM_RESET:(uint32_t)result;
}
#endif
void kui_retail_async_after(uint32_t function, int32_t result) {
#if KUI_VMU_NATIVE_BACKGROUND
    if(native_loan_blocked()) return;
#endif
#if KUI_ARMADA_CE_VMU_WRITE_RUNTIME
    if(loan_blocked()) {
        if(e.vmu_loan_state==KUI_ARMADA_CE_VMU_LOAN_QUARANTINED) loan_fault();
        return;
    }
#endif
    struct kui_retail_gd *s = &R.shared.service;
#if KUI_NATIVE_TOY_MOVIE_CAPTURE && KUI_NATIVE_READAHEAD
#if KUI_TOY_SUITE_MODE >= 62
    if(!result && (function==KUI_GD_ABORT || function==KUI_GD_INIT || function==KUI_GD_RESET))
#else
    if(function==KUI_GD_ABORT && !result)
#endif
        (void)native_readahead_visit(KUI_NATIVE_RA_MOVIE_COMPLETE,0u);
#endif
    if(((function == KUI_GD_REQUEST && result > 0)
#if KUI_NATIVE_GD_LEGACY_STREAM
        || (function == KUI_GD_DMA_TRANSFER && !result)
#if KUI_NATIVE_GD_PIO_STREAM
        || (function == KUI_GD_PIO_TRANSFER && !result)
#endif
#endif
       ) && s->pending && reads(s->command)
#if KUI_NATIVE_GD_DMA_STREAM
       && (!NATIVE_BYTE_STREAM(s->command) ||
           ((function==KUI_GD_DMA_TRANSFER
#if KUI_NATIVE_GD_PIO_STREAM
             || function==KUI_GD_PIO_TRANSFER
#endif
            ) && s->outputs[0]))
#endif
       ) {
#if KUI_TOY_SUITE_ASYNC_DEMAND
        R.shared.stream.toy_suite_active=0u;
        /* Katana submits REQUEST and its first EXEC with IMASK15, then
         * restores the caller's mask. Bound that kick as well as REQUEST.
         * Any subsequent masked poll retains synchronous progress. */
        R.shared.stream.toy_suite_kick=1u;
#endif
        start();
        if(e.active) {hook(); deliver(0);}
#if KUI_NATIVE_GD_DMA_STREAM
        /* This foreground bridge has no CE SCI ISR. Finish exactly this
         * physical piece before publishing its DMA-end event; otherwise
         * CE's DMA thread would sleep with no receiver to wake it. Existing
         * SCI token/CRC/retry limits still govern each delivery visit. */
        if(NATIVE_BYTE_STREAM(s->command)) {
#if KUI_NATIVE_GD_STREAM_KEEP
            while((e.active || kui_sci_stream_busy()) && !e.failed) deliver(UINT32_MAX);
#else
            while(e.active && !e.failed) deliver(UINT32_MAX);
#endif
            if(e.failed) e.active=0u;
        }
#endif
        report();
#ifdef KUI_RETAIL_CE
    } else if(function == KUI_GD_DMA_TRANSFER && !result && s->pending && e.token == s->token &&
              s->xfer_left) {
        /* A DMA stream's transfer: its next piece, at a physical address. */
        piece(s->completed_bytes, s->xfer_left, (s->xfer_destination & 0x1fffffffu) | 0x80000000u,
              NULL, true);
        if(e.active) {hook(); deliver(e.isr ? 0 : e.target);}
        report();
#endif
    } else if(!s->pending || e.token != s->token) {
        e.active = 0; /* aborted or reset: nothing more is written */
#if KUI_BG_RUN && !defined(KUI_RETAIL_CE)
        if(kui_sci_run_held()) (void)run_end();
#endif
#if KUI_TOY_SUITE_SLOW_RETRY
        R.shared.stream.toy_suite_slow_pending=0u;
#endif
#ifdef KUI_RETAIL_CE
        e.piece_set = 0; e.spill_from = e.spill_bytes = 0; e.piece_direct = NULL;
        e.early_polled = 0;
#endif
    }
#ifdef KUI_RETAIL_CE
    if(kui_sci_stream_busy()) hook(); /* a block in flight ends by interrupt */
    else unhook();
#elif KUI_BG_RUN
    if(!kui_sci_stream_busy() && !kui_sci_run_held()) unhook();
#else
    if(!kui_sci_stream_busy()) unhook();
#endif
    if(topping(function)) e.since = 0;
#ifdef KUI_RETAIL_CE
    /* What the interrupt does not fill, CE's driver calls for again at once. */
    if(kui_sci_stream_token_pending() ||
       (!interrupt_fills() && (topping(function) || function == KUI_GD_DMA_TRANSFER))) wake();
#if KUI_ARMADA_CE_STREAM
    (void)stream_event(KUI_ARMADA_CE_STREAM_BUS_IDLE,0);
#endif
#endif
#if KUI_NATIVE_STANDALONE_FOREGROUND
    native_foreground_complete();
#endif
}
uint32_t kui_retail_async_irq(void) {
#if KUI_NATIVE_IRQ_REARM && !KUI_NATIVE_GD_MMU_BUFFERS && !KUI_TOY_SUITE_MOVIE_POLL
    ++e.stats.exec_int;
#endif
#if KUI_VMU_NATIVE_BACKGROUND
    if(native_loan_blocked()) return 1u;
#endif
#if KUI_ARMADA_CE_VMU_WRITE_RUNTIME
    if(loan_blocked()) return 1u;
#endif
#if KUI_ARMADA_CE_STREAM
    if(stream_event(KUI_ARMADA_CE_STREAM_BUS_IRQ,0)) return 0;
#endif
    /* An SCI event without a reception: not ours, passed on as any other
     * (under CE: its level is dropped). */
    if(!kui_sci_stream_busy()
#if KUI_BG_RUN && !defined(KUI_RETAIL_CE)
       && !kui_sci_run_held()
#endif
#if KUI_NATIVE_COOP_PUMP && !KUI_NATIVE_PACED_CHECK && !KUI_NATIVE_IRQ_REARM
       && e.in_irq!=2u /* A cooperative visit also restarts an idle run. */
#endif
      ) {
#ifdef KUI_RETAIL_CE
        unhook();
#endif
        return 1;
    }
#ifdef KUI_RETAIL_CE
    kui_sci_stream_token_budget(e.isr != 0);
#endif
#if KUI_NATIVE_COOP_PUMP && !KUI_NATIVE_PACED_CHECK && !KUI_NATIVE_IRQ_REARM
    if(e.in_irq==2u) hook();
#endif
#if KUI_NATIVE_COOP_PUMP && !KUI_NATIVE_PACED_CHECK && !KUI_NATIVE_IRQ_REARM
    if(!e.in_irq) e.in_irq = 1;
#else
    e.in_irq = 1;
#endif
    deliver(0);
    e.in_irq = 0;
#if KUI_TOY_SUITE_ASYNC_DEMAND
    if((!e.active || e.failed) && R.shared.stream.toy_suite_active) report();
#endif
#ifdef KUI_RETAIL_CE
    report();
    /* The stream stopped short of the read (a block for a virtual piece, or
     * one to resume later): CE's driver calls for the rest. */
    if((e.active || e.spill_bytes) && !kui_sci_stream_busy()) wake();
#endif
#if KUI_BG_RUN && !defined(KUI_RETAIL_CE)
    if(!kui_sci_stream_busy() && !kui_sci_run_held()) unhook();
#else
    if(!kui_sci_stream_busy()) unhook();
#endif
    return 0;
}
#if KUI_NATIVE_SDK_SCI_ROUTE
/* Called only by the RTS-style SDK callback on the protected low stack.
 * Zero means handled; a nonzero value is the independently admitted original
 * default callback, for the assembly tail-forward path with original R4. */
uint32_t __attribute__((noipa)) kui_retail_sdk_sci_dispatch(uint32_t event) {
#if KUI_NATIVE_STANDALONE_FOREGROUND
    (void)event;return 0u;
#else
    uint32_t original=R.vector600[KUI_NATIVE_SDK_SCI_DEFAULT_INDEX];
    if((event!=0x4e0u && event!=0x500u) || kui_retail_hook_active || native_loan_blocked())
        return original;
    if(!sdk_sci_ready()) {
        if(e.hooked)hook(); /* A lost route must not keep our SCI enabled. */
        return original;
    }
    return kui_retail_async_irq()?original:0u;
#endif
}
#endif
#ifdef KUI_RETAIL_CE
int kui_retail_async_read_part(void *unused, uint32_t lba, uint32_t sector_bytes,
                               uint32_t skip, uint32_t bytes, void *output) {
#if KUI_ARMADA_CE_VMU_WRITE_RUNTIME
    if(loan_blocked()) return -1;
#endif
    (void)unused; (void)lba; (void)sector_bytes;
    struct kui_retail_gd *s = &R.shared.service;
    if(e.token != s->token) return -1;
    ++e.pio_calls;
    e.pio_bytes += bytes;
    uint8_t bounded = R.shared.stream.token_bounded;
    R.shared.stream.token_bounded = 0; /* synchronous PIO must fill its piece */
    piece(skip, bytes, 0, output, false);
    if(!e.failed && e.piece_filled < bytes) deliver(UINT32_MAX);
    R.shared.stream.token_bounded = bounded;
    bool done = !e.failed && e.piece_filled == bytes;
    close_piece();
    return done ? 0 : -1;
}
#endif
#if KUI_WCE_PROBE && defined(KUI_RETAIL_CE)
/* The Windows CE data probe (test ce-boot.kui only). */
#include "wce_probe_reader.inc"
#endif
