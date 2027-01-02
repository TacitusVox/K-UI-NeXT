/* SPDX-License-Identifier: GPL-3.0-only */
/* K-UI SCI3 by Michael Goers.
 * A small read-only SD driver for the SD game readers: the SH-4 SCI as the
 * card's SPI port, the stream of the Background readers and the block reader
 * of the Standard readers. Specified in docs/sci3-spec.md; host-checked by
 * tests/run_sci3.sh. Not linked into any reader unless KUI_SCI3 is on.
 *
 * State: SCI3 keeps the delivered driver's two state structures exactly as
 * they are (struct kui_sci_sd_port, struct kui_sci_stream_state): the
 * scheduler, the launch stage, the save worker and the read-ahead helper read
 * and write them. No field is added, moved or resized.
 *
 * Profiles, chosen by the reader's own flags:
 *   KUI_RETAIL_ASYNC defined  port + stream  (Background readers)
 *   otherwise                 port + block   (Standard readers)
 *   KUI_VMU_NATIVE_PERSISTENT_PROBE  adds the loan table and the release check
 *   KUI_NATIVE_VMU_SCI_RX_PACED      the block capture waits for each byte to
 *                                    be stored (Standard, Virtual VMU On);
 *                                    otherwise it is the delivered unpaced one
 *   KUI_SCI4                         the block capture's speed step, for
 *                                    either of the two (docs/sci4-spec.md,
 *                                    docs/sci4-off-spec.md)
 *   KUI_RETAIL_CE with KUI_RETAIL_ASYNC  the Windows CE stream: the token
 *                    wait sliced through the stream's own fields, the slow
 *                    window after an overrun, the table check of a block and
 *                    CE's counters (KUI_CE_READER_FIXES=1), as the delivered CE engine has them
 *                    (docs/wince-sci3.md)
 * Options, all off by default:
 *   KUI_SCI3_SLICE   resumable card waits under a byte budget (stream). In
 *                    the CD music low reader (KUI_TOY_SUITE_ASYNC_DEMAND,
 *                    Toy suite mode 66) the waits take the delivered mode 66
 *                    engine's form instead: its fields, its API and its
 *                    rules (docs/cdda-sci3-port-spec.md 5.2)
 *   KUI_SCI3_REVIVE  bring a faulted port back, three tries (stream, no loan)
 *   KUI_SCI3_RETRY   reread a failed block in the Standard reader
 *   KUI_LATE_REREAD_FIX  a block that failed its check no longer counts as
 *                    waiting (stream; docs/late-reread-fix.md). Always so in
 *                    the Windows CE stream
 * SCI3_HOST routes every register access to the host model. The host checks
 * keep the port and stream state themselves; SCI3_HOST_REGION keeps them in
 * the scheduler's region instead, as a Background reader does, for the host
 * run of the scheduler on SCI3 (tests/run_sci3_demand.py).
 *
 * Every entry runs with interrupts masked (IMASK 15): the GD hook entry, the
 * reader's interrupt entry and the save lease. The stream never changes SR.
 * The block capture masks interrupts for as long as it borrows the DMA
 * channel and puts SR back, as the delivered capture does.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "sci_stream.h"
#include "sci_sd_bus.h"

#if KUI_SCI3 && !defined(SCI3_HOST)
/* The mark that gates and packaging read: this reader carries SCI3
 * (docs/sci3-spec.md 12.2). A reader without it has the old driver. */
__asm__(".global __kui_sci3_resident\n"
        ".set __kui_sci3_resident,1\n");
#endif
#ifndef KUI_SCI3_SLICE
#define KUI_SCI3_SLICE 0
#endif
#ifndef KUI_SCI3_REVIVE
#define KUI_SCI3_REVIVE 0
#endif
#ifndef KUI_SCI3_RETRY
#define KUI_SCI3_RETRY 0
#endif
#ifndef KUI_LATE_REREAD_FIX
#define KUI_LATE_REREAD_FIX 0
#endif
#ifndef KUI_SCI4
#define KUI_SCI4 0
#endif
#ifndef KUI_BG_RUN
#define KUI_BG_RUN 0
#endif
#ifndef KUI_VMU_NATIVE_PERSISTENT_PROBE
#define KUI_VMU_NATIVE_PERSISTENT_PROBE 0
#endif
#define LOAN KUI_VMU_NATIVE_PERSISTENT_PROBE
/* The byte table behind the port: a lending reader's save worker drives the
 * card through it, and so does the Windows CE data probe's end-of-game save
 * (KUI_WCE_PROBE), which lends nothing. */
#if LOAN || (defined(KUI_WCE_PROBE) && KUI_WCE_PROBE)
#define BYTE_TABLE 1
#else
#define BYTE_TABLE 0
#endif
#if defined(KUI_RETAIL_ASYNC) || defined(SCI3_HOST_STREAM)
#define STREAM 1
#else
#define STREAM 0
#endif
#if KUI_SCI3_REVIVE && LOAN
#error "SCI3 revival is not built into a reader that lends its port"
#endif
#if KUI_SCI3_SLICE && !STREAM
#error "SCI3 sliced waits belong to the stream"
#endif
#if KUI_SCI3_RETRY && STREAM
#error "SCI3 block retry belongs to the block reader"
#endif
#if KUI_BG_RUN && !STREAM
#error "runs belong to the stream"
#endif
#if KUI_BG_RUN && (KUI_SCI3_SLICE || KUI_SCI3_REVIVE || LOAN)
#error "runs are sketched for the stand-alone reader: no sliced waits, revival or loan"
#endif
#if KUI_SCI4 && STREAM
#error "SCI4 is the speed step of the block capture"
#endif
/* The CD music low reader (docs/cdda-sci3-port-spec.md 5.2 item 10). Its
 * auxiliary slices the card's waits through the stream's own fields
 * (toy_cdda_aux_card.inc), and its form is copied from Toy suite mode 66. */
#if KUI_TOY_SUITE_ASYNC_DEMAND && !KUI_SCI3_SLICE
#error "SCI3 in the CD music low reader needs KUI_SCI3_SLICE: its auxiliary slices the card's waits"
#endif
#if defined(KUI_TOY_SUITE_MODE) && KUI_TOY_SUITE_MODE != 0 && KUI_TOY_SUITE_MODE != 66
#error "SCI3's CD music form is copied from Toy suite mode 66 only"
#endif
#if KUI_SCI3_SLICE && KUI_TOY_SUITE_ASYNC_DEMAND
#define TOY_SLICE 1
#else
#define TOY_SLICE 0
#endif
/* The Windows CE stream (docs/wince-sci3.md). Its waits for an idle card are
 * whole, as the delivered CE engine's are: only the token wait is sliced. */
#if STREAM && defined(KUI_RETAIL_CE)
#define CE_FORM 1
#if KUI_SCI3_SLICE || KUI_SCI3_REVIVE || KUI_BG_RUN || LOAN
#error "SCI3's Windows CE form has its own sliced wait, and no revival, runs or loan"
#endif
#if KUI_RETAIL_CE_READAHEAD
#error "SCI3's Windows CE form does not carry the read-ahead trial"
#endif
#if !KUI_CE_SCI_SLOW_AFTER_OVERRUN || !KUI_CE_SCI_FAST_TAKE
#error "SCI3's Windows CE form is written for KUI_CE_READER_FIXES=1"
#endif
#if KUI_CE_FAST_CHECK
#include "sci_stream_fast.h"
#else
#include "sci_stream_check.h"
#endif
#else
#define CE_FORM 0
#endif
/* The faster block check (docs/wince-card-stream-spec.md): the receiver is
 * asked for a block's bytes as sent, and the check writes nothing. */
#ifndef KUI_CE_FAST_CHECK
#define KUI_CE_FAST_CHECK 0
#endif
#if KUI_CE_FAST_CHECK && (!CE_FORM || KUI_ARMADA_CE_STREAM)
#error "KUI_CE_FAST_CHECK belongs to SCI3's Windows CE form without the CD music"
#endif
/* The Windows CE music's runs (docs/wince-music-runs.md): one reception of
 * many blocks into the music controller's own buffer, which sorts them. */
#if KUI_ARMADA_CE_STREAM_RUNS
#if !CE_FORM
#error "KUI_ARMADA_CE_STREAM_RUNS belongs to SCI3's Windows CE form"
#endif
#define CE_RUN 1
#else
#define CE_RUN 0
#endif
#if KUI_SCI4 && !defined(SCI3_HOST)
/* The mark of the speed step (docs/sci4-spec.md 9.2): this reader's capture
 * is SCI4's. The paced capture's credit wait has the bound named here; the
 * unpaced capture has no such wait and no such mark. */
__asm__(".global __kui_sci4_resident\n"
        ".set __kui_sci4_resident,1\n");
#if KUI_NATIVE_VMU_SCI_RX_PACED
__asm__(".global __kui_sci4_credit_max_polls\n"
        ".set __kui_sci4_credit_max_polls,200000\n");
#endif
#endif
#if KUI_SCI4 && !KUI_NATIVE_VMU_SCI_RX_PACED
/* SCI4's unpaced feed makes its flag wait and its CRC step between two
 * clocks, where a call would add a call, a return and the saving of
 * registers to every byte. Both are always in line in that reader. */
#define BETWEEN_CLOCKS __attribute__((always_inline))
#else
#define BETWEEN_CLOCKS
#endif

#define SCI_SCR UINT32_C(0xffe00008)
#define RDR_PHYSICAL UINT32_C(0x1fe00014)
#define STBCR UINT32_C(0xffc00004)
#define PCTRA UINT32_C(0xff80002c)
#define DMAC_CH1 UINT32_C(0xffa00010)

enum {
    TDRE = 0x80, RDRF = 0x40, ORER = 0x20, ERRORS = 0x38, TEND = 0x04, IDLE = 0x84,
    DUPLEX = 0x30, RECEIVE = 0x50, CAPTURE = 0x70,
    CLEAR_TDRE = 0x7c, CLEAR_RDRF = 0xbc,
    MOSI_HIGH_EIO = 0x83, PIN_CONTROL = 0x8a, PIN_EXPECTED = 0x82,
    CS = 0x80, PA7_MODE = 0xc000, PA7_OUTPUT = 0x4000,
    RX_CHANNEL = 0x4911, DMA_BYTES = 513,
    WIRE_TOKEN = 0x7f, WIRE_R1_PENDING = 0x01, WIRE_R1_ILLEGAL = 0x20,
    CMD12 = 0x4c, CMD18 = 0x52,
    BYTE_POLLS = 16384, FLAG_POLLS = 10000, WAIT_POLLS = 200000,
    START_IDLE_BYTES = 50000, STOP_BUSY_BYTES = 200001,
    READY_BYTES = 781250, STREAM_BUDGET = 1000000, STREAM_MAX = 64,
    REVIVE_LIMIT = 3,
    SDIR = 0x08, TOKEN_SENT = 0xfe
};

/* SH-4 reaches a byte at base+0..15 and a long at base+0..60 in one two-byte
 * instruction; an absolute address costs a four-byte literal on top. Each
 * base is hidden from constant propagation so the compiler keeps it in a
 * register. */
struct sci_registers {      /* from SCR; SMR and BRR sit just below */
    volatile uint8_t scr, pad0[3], tdr, pad1[3], ssr, pad2[3], rdr, pad3[3], scmr, pad4[3], sptr;
};
struct dmac_registers {     /* channel 1, then DMAOR */
    volatile uint32_t sar, dar, tcr, chcr, pad[8], dmaor;
};
struct pin_registers {      /* from PCTRA */
    volatile uint32_t pctra;
    volatile uint16_t pdtra;
};

#ifdef SCI3_HOST
extern uint32_t sci3_host_read(uint32_t address, unsigned width);
extern void sci3_host_write(uint32_t address, uint32_t value, unsigned width);
extern void sci3_host_settle(unsigned count);
extern void sci3_host_fence(void);
extern uint32_t sci3_host_physical(const void *buffer); /* a receive area's */
extern uint32_t sci3_host_address(const void *buffer);  /* the console address the test gave it */
extern void sci3_host_purge(const void *buffer, unsigned bytes);
extern uint32_t sci3_host_mask(void);
extern void sci3_host_unmask(uint32_t before);
#define HIDDEN(type, name, address) \
    static inline type *name(void) { return (type *)0; }
#define SCI_R(sci, f) ((void)(sci), (uint8_t)sci3_host_read(SCI_SCR + (uint32_t)offsetof(struct sci_registers, f), 1))
#define SCI_W(sci, f, v) ((void)(sci), sci3_host_write(SCI_SCR + (uint32_t)offsetof(struct sci_registers, f), (uint8_t)(v), 1))
#define SMR_R(sci) ((void)(sci), (uint8_t)sci3_host_read(SCI_SCR - 8u, 1))
#define SMR_W(sci, v) ((void)(sci), sci3_host_write(SCI_SCR - 8u, (uint8_t)(v), 1))
#define BRR_R(sci) ((void)(sci), (uint8_t)sci3_host_read(SCI_SCR - 4u, 1))
#define BRR_W(sci, v) ((void)(sci), sci3_host_write(SCI_SCR - 4u, (uint8_t)(v), 1))
#define DMA_R(dmac, f) ((void)(dmac), sci3_host_read(DMAC_CH1 + (uint32_t)offsetof(struct dmac_registers, f), 4))
#define DMA_W(dmac, f, v) ((void)(dmac), sci3_host_write(DMAC_CH1 + (uint32_t)offsetof(struct dmac_registers, f), (v), 4))
#define DMA_IR(dmac, i) ((void)(dmac), sci3_host_read(DMAC_CH1 + 4u * (i), 4))
#define DMA_IW(dmac, i, v) ((void)(dmac), sci3_host_write(DMAC_CH1 + 4u * (i), (v), 4))
#define PCTRA_R(pins) ((void)(pins), sci3_host_read(PCTRA, 4))
#define PCTRA_W(pins, v) ((void)(pins), sci3_host_write(PCTRA, (v), 4))
#define PDTRA_R(pins) ((void)(pins), (uint16_t)sci3_host_read(PCTRA + 4u, 2))
#define PDTRA_W(pins, v) ((void)(pins), sci3_host_write(PCTRA + 4u, (uint16_t)(v), 2))
#define STBCR_R() ((uint8_t)sci3_host_read(STBCR, 1))
#define STBCR_W(v) sci3_host_write(STBCR, (uint8_t)(v), 1)
#define settle(n) sci3_host_settle(n)
#define fence(area) sci3_host_fence()
#define physical(p) sci3_host_physical(p)
#define mask() sci3_host_mask()
#define unmask(before) sci3_host_unmask(before)
#else
#define HIDDEN(type, name, address) \
    static inline __attribute__((always_inline)) type *name(void) { \
        type *p = (type *)(uintptr_t)(address); \
        __asm__("" : "+r"(p)); \
        return p; \
    }
#define SCI_R(sci, f) ((sci)->f)
#define SCI_W(sci, f, v) ((sci)->f = (uint8_t)(v))
#define SMR_R(sci) (((volatile uint8_t *)(sci))[-8])
#define SMR_W(sci, v) (((volatile uint8_t *)(sci))[-8] = (uint8_t)(v))
#define BRR_R(sci) (((volatile uint8_t *)(sci))[-4])
#define BRR_W(sci, v) (((volatile uint8_t *)(sci))[-4] = (uint8_t)(v))
#define DMA_R(dmac, f) ((dmac)->f)
#define DMA_W(dmac, f, v) ((dmac)->f = (v))
#define DMA_IR(dmac, i) ((&(dmac)->sar)[i])
#define DMA_IW(dmac, i, v) ((&(dmac)->sar)[i] = (v))
#define PCTRA_R(pins) ((pins)->pctra)
#define PCTRA_W(pins, v) ((pins)->pctra = (v))
#define PDTRA_R(pins) ((pins)->pdtra)
#define PDTRA_W(pins, v) ((pins)->pdtra = (uint16_t)(v))
#define STBCR_R() (*(volatile uint8_t *)(uintptr_t)STBCR)
#define STBCR_W(v) (*(volatile uint8_t *)(uintptr_t)STBCR = (uint8_t)(v))
static void settle(unsigned n) {
    __asm__ __volatile__("1: dt %0\n\tbf 1b" : "+r"(n) : : "t", "memory");
}
#if STREAM
/* An uncached read of main memory waits for the external bus, where the DMAC
 * goes first: a transfer the channel had begun has landed when it returns. */
static void fence(const void *area) {
    (void)*(volatile uint32_t *)(((uintptr_t)area & UINT32_C(0x1fffffff)) | UINT32_C(0xa0000000));
}
#else
/* The block capture's own interrupt mask (IMASK 15) and its undoing. */
static inline uint32_t mask(void) {
    uint32_t before, masked;
    __asm__ __volatile__("stc sr,%0" : "=r"(before));
    masked = before | 0xf0u;
    __asm__ __volatile__("ldc %0,sr" : : "r"(masked) : "t", "memory");
    return before;
}
static inline void unmask(uint32_t before) {
    __asm__ __volatile__("ldc %0,sr" : : "r"(before) : "t", "memory");
}
#endif
#define physical(p) ((uint32_t)(uintptr_t)(p) & UINT32_C(0x1fffffff))
#endif
HIDDEN(struct sci_registers, sci_base, SCI_SCR)
HIDDEN(struct dmac_registers, dmac_base, DMAC_CH1)
HIDDEN(struct pin_registers, pin_base, PCTRA)

typedef uint32_t alias_word __attribute__((__may_alias__));

/* The port state is the delivered bus's own structure (sci_sd_bus.h): work,
 * mode, data, smr, brr, scr, ptr (the saved SCMR), standby, acquired, fault.
 * Its `slow` stays false: SCI3 has no slow rate. */
#if STREAM
/* The stream state is the delivered engine's own structure (sci_stream.h).
 * SCI3 uses card, area, state, position, fill, ready_lba, kept_lba, saved,
 * arrived, ready, rdr, kept and sptr with their delivered meaning and leaves
 * lost, wire, held, hold and unrepaired zero. Other programs read and write
 * this state: the scheduler and the lease (state, and the port's acquired
 * and fault), the launch stage's cold bind (it checks card and area[] and
 * rewrites them when it moves the region), and the read-ahead helper (state
 * and position; it sets state to 3; it copies fill, ready, kept, ready_lba,
 * kept_lba, arrived, lost and unrepaired into its failure record).
 *
 * The delivered numbering: 0 closed, 1 paused, 2 receiving, 3 lost. 4 was the
 * old engine's mid-block resume, which the read-ahead helper tests for, and
 * stays unused. The waits of KUI_SCI3_SLICE take the old sliced engine's
 * numbers. */
enum { CLOSED, PAUSED, DMA, LOST, TOKEN_WAIT = 5, STOP_WAIT, START_WAIT };
#if TOY_SLICE
/* The CD music form keeps the delivered mode 66 engine's own words, which
 * its auxiliary and scheduler write and read: token_bounded and
 * token_budget (the slice), position (the block a wait stands for, from
 * the start wait's entry), token_used (a wait's bytes, counted up from its
 * entry), token_polled and stop_failed. Nothing in saved[] or wire[]. */
#elif KUI_SCI3_SLICE
/* The sliced waits' own words, in fields the base leaves zero or dead: the
 * byte count left and the block waited for in saved[0] and saved[1], which
 * are live only while the channel runs; the entry's byte budget in the two
 * `lost` halfwords; three flags in wire[0]. */
enum { POLLED = 2, STOP_FAILED = 4, SLICED = 8 };
#define WAIT_LEFT(s) ((s)->saved[0])
#define WAIT_LBA(s) ((s)->saved[1])
#define BUDGET(s) (*(alias_word *)(void *)(s)->lost)
#define FLAGS(s) ((s)->wire[0])
_Static_assert(sizeof(((struct kui_sci_stream_state *)0)->lost) == 4 &&
    !(offsetof(struct kui_sci_stream_state, lost) & 3u), "the budget's word");
#endif
#if KUI_SCI3_REVIVE
/* Revivals since the last good block, in the byte the base leaves zero. */
#define REVIVED(s) ((s)->unrepaired)
#endif
#endif
#if defined(SCI3_HOST) && !defined(SCI3_HOST_REGION)
/* The host check keeps both structures itself. */
struct kui_sci_sd_port sci3_host_port;
#define port sci3_host_port
bool sci3_host_fault(void);
bool sci3_host_fault(void) { return sci3_host_port.fault; }
bool sci3_host_held(void);
bool sci3_host_held(void) { return sci3_host_port.acquired; }
void sci3_host_clear(void);
#if STREAM
struct kui_sci_stream_state sci3_host_stream;
static inline struct kui_sci_stream_state *state_base(void) { return &sci3_host_stream; }
uint32_t sci3_host_state(void);
uint32_t sci3_host_state(void) { return sci3_host_stream.state; }
uint32_t sci3_host_position(void);
uint32_t sci3_host_position(void) { return sci3_host_stream.position; }
void sci3_host_clear(void) {
    sci3_host_port = (struct kui_sci_sd_port){0};
    sci3_host_stream = (struct kui_sci_stream_state){0};
}
#else
void sci3_host_clear(void) { sci3_host_port = (struct kui_sci_sd_port){0}; }
#endif
#elif STREAM
/* The Background readers keep both between their interrupt vectors. */
#include "retail_async.h"
#define port (kui_retail_async_region.shared.port)
#ifdef SCI3_HOST
static inline struct kui_sci_stream_state *state_base(void) { return &kui_retail_async_region.shared.stream; }
#else
HIDDEN(struct kui_sci_stream_state, state_base, &kui_retail_async_region.shared.stream)
#endif
#else
static struct kui_sci_sd_port port;
#endif

static uint32_t reverse(uint32_t x) {
    /* Each byte's bits in reverse order, bytes in place: the SCI is LSB first. */
    uint32_t t = (x ^ (x >> 1)) & UINT32_C(0x55555555);
    x ^= t ^ (t << 1);
    t = (x ^ (x >> 2)) & UINT32_C(0x33333333);
    x ^= t ^ (t << 2);
    t = (x ^ (x >> 4)) & UINT32_C(0x0f0f0f0f);
    return x ^ t ^ (t << 4);
}
static inline BETWEEN_CLOCKS uint32_t crc16(uint32_t crc, uint32_t data) {
    uint32_t x = (crc >> 8) ^ data;
    x ^= x >> 4;
    return ((crc << 8) ^ (x << 12) ^ (x << 5) ^ x) & 0xffffu;
}

/* ---------------------------------------------------------------- port ---- */

static void select(bool selected) {
    if(!port.acquired) return;
    struct pin_registers *pins = pin_base();
    unsigned now = PDTRA_R(pins);
    PDTRA_W(pins, selected ? now & ~(unsigned)CS : now | CS);
}
/* The fast synchronous setting every programmed byte uses, then proof that
 * the port is idle in it. The idle read is also the TDRE witness for the
 * first byte sent afterwards. pins: the pin register value to put back
 * before the transmitter is turned on (the stream's hand-back after a
 * reception), or a negative value to leave the pin register alone (a claim). */
static bool configure(int pins) {
    struct sci_registers *sci = sci_base();
    SCI_W(sci, scr, 0); SCI_W(sci, scmr, 0); SMR_W(sci, 0x80u); BRR_W(sci, 0);
    settle(64); /* more than one bit time at 12.5 MHz */
#if STREAM
    if(pins >= 0) SCI_W(sci, sptr, pins);
#else
    (void)pins;
#endif
    SCI_W(sci, scr, DUPLEX);
    unsigned status = SCI_R(sci, ssr);
    return SCI_R(sci, scr) == DUPLEX && SMR_R(sci) == 0x80u && !BRR_R(sci) &&
        (status & 0xfcu) == IDLE;
}
#if STREAM
/* MSTP0 alone, confirmed by reading it back. */
static bool standby(unsigned stopped) {
    STBCR_W((STBCR_R() & ~1u) | stopped);
    for(unsigned n = 8u; n; --n)
        if((STBCR_R() & 1u) == stopped) return true;
    return false;
}
/* The only way to clear an overrun's halt for certain: stop and restart the
 * module's clock, which puts its registers at their reset values. */
static bool reset_module(void) {
    struct sci_registers *sci = sci_base();
    if((STBCR_R() & 1u) || SCI_R(sci, scr) || (SCI_R(sci, ssr) & (RDRF | ERRORS)) ||
       (SCI_R(sci, sptr) & PIN_CONTROL) != PIN_EXPECTED || !(PDTRA_R(pin_base()) & CS)) return false;
    bool stopped = standby(1u);
    settle(64);
    bool resumed = standby(0);
    if(!stopped || !resumed) return false;
    settle(64);
    if(SCI_R(sci, scr) || SMR_R(sci) || BRR_R(sci) != 0xffu || SCI_R(sci, scmr) ||
       (SCI_R(sci, ssr) & 0xfcu) != IDLE || (SCI_R(sci, sptr) & PIN_CONTROL) != PIN_EXPECTED) {
        SCI_W(sci, scr, 0);
        return false;
    }
    return true;
}
#endif
/* Take whatever the receiver holds and clear the flags that were read set. */
static unsigned drain(struct sci_registers *sci, unsigned *tail) {
    unsigned status = SCI_R(sci, ssr);
    if(status & RDRF) *tail = SCI_R(sci, rdr);
    SCI_W(sci, ssr, status & ~(unsigned)(RDRF | ERRORS));
    return status;
}
/* One byte each way, in wire order. The port is idle with TDRE seen set
 * whenever this is entered (configure, the previous byte, or the TEND that
 * ends a capture), so TDRE may be cleared at once. A latched fault does no
 * I/O. */
static unsigned raw(unsigned out) {
    if(port.acquired && !port.fault) {
        struct sci_registers *sci = sci_base();
        SCI_W(sci, tdr, out);
        SCI_W(sci, ssr, CLEAR_TDRE);
        for(unsigned n = BYTE_POLLS; n; --n) {
            unsigned status = SCI_R(sci, ssr);
            if(status & ERRORS) break;
            if((status & (TDRE | RDRF | TEND)) == (TDRE | RDRF | TEND)) {
                unsigned in = SCI_R(sci, rdr);
                SCI_W(sci, ssr, CLEAR_RDRF);
                return in;
            }
        }
        port.fault = true;
        SCI_W(sci, scr, 0);
    }
    return 0xffu;
}

/* The delivered release, step for step: port off, card deselected, receiver
 * emptied, the saved settings, PA7, the saved SCR, MSTP0 last. */
void kui_sci_sd_release(void) {
    if(!port.acquired) return;
    struct sci_registers *sci = sci_base();
    struct pin_registers *pins = pin_base();
    unsigned unused;
    SCI_W(sci, scr, 0);
    select(false);
    (void)drain(sci, &unused);
    SMR_W(sci, port.smr); BRR_W(sci, port.brr); SCI_W(sci, scmr, port.ptr);
    PCTRA_W(pins, (PCTRA_R(pins) & ~(uint32_t)PA7_MODE) | port.mode);
    PDTRA_W(pins, (PDTRA_R(pins) & ~(unsigned)CS) | port.data);
    SCI_W(sci, scr, port.scr);
#if LOAN
    /* The lease reports a save as kept only after the port is seen restored.
     * Checked while the module still runs. */
    if(SMR_R(sci) != port.smr || BRR_R(sci) != port.brr || SCI_R(sci, scmr) != port.ptr ||
       SCI_R(sci, scr) != port.scr || (PCTRA_R(pins) & PA7_MODE) != port.mode ||
       (PDTRA_R(pins) & CS) != port.data) port.fault = true;
#endif
    STBCR_W((STBCR_R() & ~1u) | port.standby);
#if LOAN
    if((STBCR_R() & 1u) != port.standby) port.fault = true;
#endif
    port.acquired = false;
}
/* The delivered claim, step for step, up to its last step: the refusal test
 * before any write, the settings saved, a stopped module woken, the port off,
 * the card deselected, PA7 an output. Then the claim ends in the fast setting,
 * checked, where the delivered one ends in the slow rate that no game reader
 * clocks a byte at. */
enum kui_loader_sd_result kui_sci_sd_acquire(void) {
    if(port.acquired) return KUI_LOADER_SD_NOT_READY;
    struct sci_registers *sci = sci_base();
    struct pin_registers *pins = pin_base();
    unsigned scr = SCI_R(sci, scr);
    /* TIE, RIE, TE, RE, TEIE or unread or error state belong to another user. */
    if((scr & 0xf4u) || (SCI_R(sci, ssr) & (RDRF | ERRORS))) return KUI_LOADER_SD_UNSUPPORTED;
    port.scr = (uint8_t)scr; port.smr = SMR_R(sci); port.brr = BRR_R(sci);
    port.ptr = SCI_R(sci, scmr);
    port.standby = STBCR_R() & 1u;
    port.mode = PCTRA_R(pins) & PA7_MODE; port.data = PDTRA_R(pins) & CS;
    if(port.standby) {
        STBCR_W(STBCR_R() & ~1u);
        (void)STBCR_R(); /* the write is seen before the module is used */
    }
    SCI_W(sci, scr, 0);
    PDTRA_W(pins, PDTRA_R(pins) | CS); /* deselected before the pin turns output */
    PCTRA_W(pins, (PCTRA_R(pins) & ~(uint32_t)PA7_MODE) | PA7_OUTPUT);
    port.fault = false;
    port.acquired = true;
    /* A module that did not wake, or a port that does not take the setting,
     * fails this check: the claim is undone and the fault stays latched. */
    if(configure(-1)) return KUI_LOADER_SD_OK;
    port.fault = true;
    kui_sci_sd_release();
    return KUI_LOADER_SD_TIMEOUT;
}
bool kui_sci_sd_healthy(void) { return port.acquired && !port.fault; }

static bool channel_idle(struct dmac_registers *dmac) {
    return !(DMA_R(dmac, chcr) & 7u) && (DMA_R(dmac, dmaor) & 7u) == 1u;
}

#if !STREAM
/* ------------------------------------------------------------- capture ---- */

/* The physical address of a buffer the channel may fill: whole cache lines
 * of the console's 16 MiB RAM through P1 or P2. 0: programmed bytes instead. */
static uint32_t eligible(const uint8_t *buffer) {
#ifdef SCI3_HOST
    uint32_t p = sci3_host_address(buffer);
#else
    uint32_t p = (uint32_t)(uintptr_t)buffer;
#endif
    if((p & 31u) || ((p >> 24) != 0x8cu && (p >> 24) != 0xacu)) return 0;
    p &= UINT32_C(0x1fffffff);
    return p <= UINT32_C(0x0d000000) - 512u ? p : 0;
}
#if KUI_SCI4
/* Whether this console's receiver delivers bytes as sent when asked
 * (docs/sci4-spec.md 6.2). The delivered port structure's `slow` is free for
 * it: SCI3 has no slow rate and never writes the field. False until a data
 * token has said so. */
#define AS_SENT (port.slow)
/* The receiver's bit order (0 or SDIR), changed with the port stopped and
 * idle, and one bit interval before it is started again (the order the
 * manual gives for a change of format). A faulted port stays off. */
static void ask(unsigned bits) {
    if(port.fault) return;
    struct sci_registers *sci = sci_base();
    SCI_W(sci, scr, 0);
    SCI_W(sci, scmr, bits);
    settle(64); /* more than one bit time at 12.5 MHz */
    SCI_W(sci, scr, DUPLEX);
    (void)SCI_R(sci, ssr); /* TDRE read set for the next byte */
}
#else
/* Turn the bit order of one received block in place and return its CRC16. */
static uint32_t settle_block(uint8_t *area) {
    uint32_t crc = 0;
    for(unsigned w = 0; w < 128u; ++w) {
        uint32_t word = reverse(((alias_word *)area)[w]);
        ((alias_word *)area)[w] = word;
        for(unsigned b = 0; b < 4u; ++b) {
            crc = crc16(crc, word & 0xffu); word >>= 8;
        }
    }
    return crc;
}
#endif
#if KUI_NATIVE_VMU_SCI_RX_PACED
/* The paced capture's two waits are named functions that are not inlined,
 * each with its own base and bound, because the Standard reader's linked
 * audit (tools/check_native_vmu_only.py) reads their bodies. */
#ifndef SCI3_HOST
__asm__(".global __kui_native_vmu_sci_rx_paced_bus\n"
        ".set __kui_native_vmu_sci_rx_paced_bus,1\n"
        ".global __kui_native_vmu_sci_rx_paced_max_polls\n"
        ".set __kui_native_vmu_sci_rx_paced_max_polls,10000\n");
#endif
_Static_assert(FLAG_POLLS == 10000, "the paced capture's audited poll bound");
static bool __attribute__((noinline, noclone)) wait_flag(unsigned wanted) {
    struct sci_registers *sci = sci_base();
    for(unsigned n = FLAG_POLLS; n; --n) {
        unsigned status = SCI_R(sci, ssr);
        if(status & ERRORS) break;
        if(status & wanted) return true;
    }
    return false;
}
#define flag(sci, wanted) ((void)(sci), wait_flag(wanted))
#if KUI_SCI4
/* SCI4's paced feed (docs/sci4-spec.md 6.7). As in SCI3 a byte is clocked
 * only after the channel has stored the one before it, so a held bus cannot
 * cost a byte. What differs is what the CPU does while a byte is on the wire:
 * the receiver delivers the bytes as sent (capture() asks for that), so
 * nothing is turned round and nothing is written back, and the CRC16 is
 * taken here, one byte behind the channel, from bytes read past the cache
 * (the channel writes memory, not the cache), and TDRE is seen set before
 * the credit is waited for, so nothing stands between the credit and the
 * next clock but the write that clears it.
 * area: the block's physical address. The block's CRC16 with bit 16 set; 0
 * if a wait ran out or the port reported an error. */
static uint32_t __attribute__((noinline, noclone)) feed_read(uintptr_t area) {
    struct dmac_registers *dmac = dmac_base();
    struct sci_registers *sci = sci_base();
#ifdef SCI3_HOST
    const volatile uint8_t *bytes = (const volatile uint8_t *)area; /* the test's buffer */
#else
    /* An uncached read waits for the bus, where the channel goes first: a
     * byte the channel has counted has landed when the read returns (the
     * stream's fence). This function carries the alias so that the linked
     * audit, which reads its body, can see it. */
    const volatile uint8_t *bytes = (const volatile uint8_t *)(area | UINT32_C(0xa0000000));
#endif
    uint32_t crc = 0, expected = 512u;
    SCI_W(sci, tdr, 0xffu);
    (void)SCI_R(sci, ssr); /* TDRE, set since the port was stopped: read before the first clear */
    do {
        SCI_W(sci, ssr, CLEAR_TDRE); /* clocks exactly one byte */
        /* The byte before it has its credit. */
        if(expected != 512u) crc = crc16(crc, *bytes++);
        --expected;
        if(!wait_flag(TDRE)) return 0; /* seen set again, and no error */
        /* One credit: the channel has stored the byte just clocked. The
         * count alone is read; a channel that stopped for any reason stops
         * counting, and the capture checks DMAOR at its end. A read of one
         * register is quicker than today's poll of three, so the bound is
         * higher (docs/sci4-spec.md 7.8). */
        for(uint32_t polls = WAIT_POLLS;;) {
            uint32_t delta = DMA_R(dmac, tcr) - expected;
            if(!delta) break;
            if(delta != 1u || !--polls) return 0;
        }
    } while(expected);
    return crc16(crc, *bytes) | UINT32_C(0x10000);
}
#else
/* Paced (Standard, Virtual VMU On): a byte is clocked only after the channel
 * has stored the one before it, so a held bus cannot cost a byte. */
static bool __attribute__((noinline, noclone)) feed_read(void) {
    struct dmac_registers *dmac = dmac_base();
    struct sci_registers *sci = sci_base();
    SCI_W(sci, tdr, 0xffu);
    uint32_t expected = 512u;
    do {
        SCI_W(sci, ssr, CLEAR_TDRE); /* clocks exactly one byte */
        --expected;
        for(unsigned polls = FLAG_POLLS;;) {
            /* One credit: the channel has stored the byte just clocked. */
            uint32_t delta = DMA_R(dmac, tcr) - expected;
            if((SCI_R(sci, ssr) & ERRORS) || (DMA_R(dmac, dmaor) & 7u) != 1u || delta > 1u)
                return false;
            if(!delta) break;
            if(!--polls) return false;
        }
        if(!wait_flag(TDRE)) return false; /* seen set before the next clear */
    } while(expected);
    return true;
}
#endif
#else
static inline BETWEEN_CLOCKS bool flag(struct sci_registers *sci, unsigned wanted) {
    for(unsigned n = FLAG_POLLS; n; --n) {
        unsigned status = SCI_R(sci, ssr);
        if(status & ERRORS) break;
        if(status & wanted) return true;
    }
    return false;
}
#endif
/* 512 bytes into p by channel 1 while the CPU clocks them, with interrupts
 * masked from the look at the channel until it is given back.
 * -1: the channel is in use and nothing was touched (programmed bytes
 * instead). 0: failed, the fault is latched. 1: the block is in p (SCI4:
 * its CRC16 with bit 16 set). */
#if KUI_SCI4 && !KUI_NATIVE_VMU_SCI_RX_PACED
/* Kept as one function, so that the linked reader's check can read its body
 * for the uncached alias (tools/check_retail_loader_layout.py). */
__attribute__((noinline, noclone))
#endif
static int capture(uint8_t *p, uint32_t address) {
    struct dmac_registers *dmac = dmac_base();
    struct sci_registers *sci = sci_base();
    uint32_t before = mask();
    int result = -1;
    if(channel_idle(dmac)) {
        uint32_t saved[4];
        for(unsigned j = 0; j < 4u; ++j) saved[j] = DMA_IR(dmac, j);
#ifdef SCI3_HOST
        sci3_host_purge(p, 512u);
#else
        (void)p;
        for(uintptr_t line = address | UINT32_C(0x80000000), end = line + 512u; line < end; line += 32u)
            __asm__ __volatile__("ocbp @%0" : : "r"(line) : "memory");
#endif
#if KUI_SCI4
        /* The receiver is asked for bytes as sent (SCSCMR1.SDIR), with the
         * port stopped, for these 512 bytes only. Every byte sent meanwhile
         * is 0xff, the same in either order. The channel's five registers
         * are written between the request and the start, as in the run that
         * showed this console honours it (Toy Commander Test 74). */
        SCI_W(sci, scr, 0);
        SCI_W(sci, scmr, SDIR);
#endif
        DMA_W(dmac, chcr, 0);
        DMA_W(dmac, sar, RDR_PHYSICAL);
        DMA_W(dmac, dar, address);
        DMA_W(dmac, tcr, 512u);
        DMA_W(dmac, chcr, RX_CHANNEL);
        SCI_W(sci, scr, CAPTURE);
        bool ok = true;
#if KUI_SCI4 && KUI_NATIVE_VMU_SCI_RX_PACED
#ifdef SCI3_HOST
        uint32_t fed = feed_read((uintptr_t)p);
#else
        uint32_t fed = feed_read(address);
#endif
        ok = fed != 0;
#elif KUI_SCI4
        /* SCI4's unpaced feed (Standard, Virtual VMU Off; docs/sci4-off-spec.md
         * 5). The bytes are clocked exactly as delivered: the next one is put
         * behind the one on the wire as soon as TDRE shows. What differs is
         * what the CPU does while a byte is on the wire. The receiver delivers
         * the bytes as sent (asked for above), so nothing is turned round
         * afterwards, and the CRC16 is taken here: one byte for every byte
         * clocked, from words the channel has counted, read past the cache
         * (an uncached read waits for the bus, where the channel goes first).
         * The check stays a few bytes behind the wire and the clocking never
         * waits for it; its last bytes are taken below, once the count is 0. */
#ifdef SCI3_HOST
        const volatile alias_word *words = (const volatile alias_word *)p; /* the test's buffer */
#else
        const volatile alias_word *words = (const volatile alias_word *)(address | UINT32_C(0xa0000000));
#endif
        uint32_t fed = 0, word = 0, taken = 0;
        ok = flag(sci, TDRE);
        if(ok) {
            SCI_W(sci, tdr, 0xffu);
            for(unsigned left = 512u;;) {
                SCI_W(sci, ssr, CLEAR_TDRE);
                /* A new word once the channel has counted its four bytes. */
                if((taken & 3u) || taken + 4u <= 512u - DMA_R(dmac, tcr)) {
                    if(!(taken & 3u)) word = words[taken >> 2];
                    fed = crc16(fed, word & 0xffu); word >>= 8; ++taken;
                }
                if(!--left) break;
                ok = flag(sci, TDRE);
                if(!ok) break;
            }
        }
#elif KUI_NATIVE_VMU_SCI_RX_PACED
        ok = feed_read();
#else
        /* Unpaced (Standard, Virtual VMU Off), as delivered: the next byte is
         * put behind the one on the wire as soon as TDRE shows. A channel
         * kept off the bus for longer than a byte ends the capture in an
         * overrun. */
        for(unsigned left = 512u; ok && left; --left) {
            ok = flag(sci, TDRE);
            if(ok) {
                if(left == 512u) SCI_W(sci, tdr, 0xffu);
                SCI_W(sci, ssr, CLEAR_TDRE);
            }
        }
#endif
        for(unsigned n = FLAG_POLLS; ok && !(DMA_R(dmac, chcr) & 2u);)
            if(!--n || (SCI_R(sci, ssr) & ERRORS) || (DMA_R(dmac, dmaor) & 7u) != 1u) ok = false;
        ok = ok && (DMA_R(dmac, dmaor) & 7u) == 1u && !DMA_R(dmac, tcr) && flag(sci, TEND);
#if KUI_SCI4 && !KUI_NATIVE_VMU_SCI_RX_PACED
        /* The count is 0: every byte has landed. The check's last bytes. */
        if(ok) {
            for(; taken < 512u; ++taken) {
                if(!(taken & 3u)) word = words[taken >> 2];
                fed = crc16(fed, word & 0xffu); word >>= 8;
            }
            fed |= UINT32_C(0x10000);
        }
#endif
        if(ok) settle(32); /* TEND can rise during the last bit: let its edge pass */
        SCI_W(sci, scr, 0);
#if KUI_SCI4
        SCI_W(sci, scmr, 0); /* the port's own order again, before any other byte */
#endif
        DMA_W(dmac, chcr, 0);
        (void)DMA_R(dmac, chcr); /* a request just finishing may have set TE */
        DMA_W(dmac, chcr, 0);
        for(unsigned j = 0; j < 4u; ++j) DMA_IW(dmac, j, saved[j]);
        if(ok) SCI_W(sci, scr, DUPLEX);
        else port.fault = true;
        /* TDRE read again in the setting the next byte is sent in: the TEND
         * read above was made before the transmitter was stopped, and the
         * delivered driver reads TDRE afresh before each byte it sends. */
        (void)SCI_R(sci, ssr);
#if KUI_SCI4
        result = ok ? (int)fed : 0;
#else
        result = ok;
#endif
    }
    unmask(before);
    return result;
}
/* One block's 512 data bytes in logical order and their CRC16. False: the
 * port fault is latched and the stream position is unknown. */
static bool block512(uint8_t *out, uint32_t *crc_out, bool programmed) {
#if KUI_SCI4
    /* The channel is used only where the receiver is known to deliver bytes
     * as sent; anywhere else the block comes by programmed bytes. */
    uint32_t address = programmed || !AS_SENT ? 0 : eligible(out), crc = 0;
    int captured = address ? capture(out, address) : -1;
    if(captured > 0) crc = (uint32_t)captured & 0xffffu;
#else
    uint32_t address = programmed ? 0 : eligible(out), crc = 0;
    int captured = address ? capture(out, address) : -1;
    if(captured > 0) crc = settle_block(out);
#endif
    else if(!captured) return false;
    else {
        for(unsigned i = 0; i < 512u; ++i) {
            uint32_t value = reverse(raw(0xffu));
            out[i] = (uint8_t)value;
            crc = crc16(crc, value);
        }
        if(port.fault) return false;
    }
    *crc_out = crc;
    return true;
}
#endif

/* ----------------------------------------------------------- loan face ---- */

#if BYTE_TABLE
/* A reader that carries the virtual VMU lends its port to the save worker,
 * which drives the card itself through this table (vmu_backing.c, its own
 * copy of sd_reader.c). begin and end stay empty: the lease forbids them. */
bool kui_sci_sd_faulted(void) { return port.fault; }
static void select_card(void *ctx, bool selected) { (void)ctx; select(selected); }
static uint8_t transfer(void *ctx, uint8_t data, bool slow) {
    (void)ctx;
    port.work += 8u; /* the worker's waits are counted in this byte work */
    if(slow) port.fault = true; /* SCI3 has no slow rate */
    return (uint8_t)reverse(raw(reverse(data)));
}
/* The delivered bus calls this loan_ticks in a Background reader and ticks
 * in a Standard one; the build gates find it by that name. */
#if STREAM
#define TICKS loan_ticks
#else
#define TICKS ticks
#endif
static uint32_t TICKS(void *ctx) { (void)ctx; return port.work; }
#if !STREAM
static bool transfer_block(void *ctx, const uint8_t *tx, uint8_t *rx, size_t count, bool slow,
                           uint16_t *crc_out) {
    (void)ctx;
    if(tx || !rx || !count || count > 512u || slow || !kui_sci_sd_healthy()) return false;
    port.work += (uint32_t)count * 8u;
    uint32_t crc = 0;
    if(count == 512u) {
        if(!block512(rx, &crc, false)) return false;
    } else {
        for(size_t i = 0; i < count; ++i) {
            uint32_t value = reverse(raw(0xffu));
            rx[i] = (uint8_t)value;
            crc = crc16(crc, value);
        }
        if(port.fault) return false;
    }
    if(crc_out) *crc_out = (uint16_t)crc;
    return true;
}
#define LOAN_BLOCK transfer_block
#else
#define LOAN_BLOCK NULL
#endif
static const struct kui_loader_sd_bus bus = {
    NULL, NULL, NULL, select_card, transfer, TICKS, LOAN_BLOCK
};
#else
/* Nothing calls through the table; the adopter only needs it to exist. */
static const struct kui_loader_sd_bus bus;
#endif
const struct kui_loader_sd_bus *kui_sci_sd_bus(void) { return &bus; }

/* ---------------------------------------------------------- card bytes ---- */

#if STREAM
#define RUN_PARAM
#define RUN_ARG
#define BYTE(out) raw(out)
#define BUDGET_LEFT 1
#else
#define RUN_PARAM struct kui_loader_sd *card, struct kui_loader_sd_stream *run,
#define RUN_ARG card, run,
#define BYTE(out) spend(run, out)
#define BUDGET_LEFT (run->budget)
/* Every byte of a run is charged to its budget, as the delivered reader does. */
static unsigned spend(struct kui_loader_sd_stream *run, unsigned out) {
    --run->budget;
    return raw(out);
}
#endif
/* One command: six bytes, the stuff byte after CMD12, then R1 within twenty
 * bytes. R1 in wire order; 0xff when none came. The block reader keeps the
 * card's last command and response as the delivered reader does: the
 * Standard reader's failure page shows them. */
static unsigned command(RUN_PARAM unsigned index, uint32_t argument) {
    unsigned crc = 0;
#if !STREAM
    card->last_command = (uint8_t)(index & 0x3fu);
    card->last_response = 0xffu;
#endif
    for(unsigned i = 0; i < 5u; ++i) {
        unsigned value = i ? (argument >> 24) & 0xffu : index;
        if(i) argument <<= 8;
        for(unsigned bit = 0x80u; bit; bit >>= 1) {
            crc <<= 1;
            if(!(value & bit) != !(crc & 0x80u)) crc ^= 9u;
        }
        (void)BYTE(reverse(value));
    }
    (void)BYTE(reverse(((crc << 1) | 1u) & 0xffu));
    if(index == CMD12) (void)BYTE(0xffu);
    unsigned r1 = 0xffu;
    for(unsigned i = 0; i < 20u && (r1 & WIRE_R1_PENDING) && BUDGET_LEFT; ++i) r1 = BYTE(0xffu);
#if !STREAM
    if(!(r1 & WIRE_R1_PENDING)) card->last_response = (uint8_t)reverse(r1);
#endif
    return r1;
}

#if STREAM
/* -------------------------------------------------------------- stream ---- */

/* Clock 0xff until the card's byte is 0xff (idle) or is not (!idle), for at
 * most the given number of bytes. The byte; -1 at the ceiling. */
#if !KUI_SCI3_SLICE
static int await(uint32_t left, bool idle) {
    for(; left; --left) {
        unsigned value = raw(0xffu);
        if((value == 0xffu) == idle) return (int)value;
        if(port.fault) break; /* nothing more will be clocked */
    }
    return -1;
}
#elif !TOY_SLICE
/* The sliced form keeps the bytes left in the state, so that a wait which
 * spent this entry's byte budget (-2) is resumed by a later entry. */
static int await(struct kui_sci_stream_state *s, bool idle) {
    while(WAIT_LEFT(s)) {
        if(FLAGS(s) & SLICED) {
            if(!BUDGET(s)) return -2;
            --BUDGET(s);
        }
        --WAIT_LEFT(s);
        unsigned value = raw(0xffu);
        if((value == 0xffu) == idle) return (int)value;
        if(port.fault) break; /* nothing more will be clocked */
    }
    return -1;
}
#endif
#if KUI_SCI3_SLICE
/* The budget is spent: no more clocks until the same wait is resumed. */
static enum kui_sci_stream_result yield(struct kui_sci_stream_state *s) {
    select(false);
    if(kui_sci_sd_healthy()) return KUI_SCI_STREAM_PENDING;
    s->state = LOST;
    return KUI_SCI_STREAM_RESET;
}
#endif
#if TOY_SLICE
/* The CD music form's wait for an idle card (the stop's busy time and the
 * start's idle wait), the delivered command_ready: each byte is counted in
 * token_used up to limit and, while bounded, spends one byte of
 * token_budget; the port's health is checked at every byte. PENDING: the
 * budget is spent before the limit; COMMAND: the limit, also when the
 * budget ends on the same byte. */
static enum kui_sci_stream_result ready_wait(struct kui_sci_stream_state *s, uint32_t limit) {
    while(s->token_used < limit && (!s->token_bounded || s->token_budget)) {
        unsigned value = raw(0xffu);
        ++s->token_used;
        if(s->token_bounded) --s->token_budget;
        if(!kui_sci_sd_healthy()) return KUI_SCI_STREAM_RESET;
        if(value == 0xffu) return KUI_SCI_STREAM_OK;
    }
    return s->token_used < limit ? KUI_SCI_STREAM_PENDING : KUI_SCI_STREAM_COMMAND;
}
/* The scheduler's slice, once a visit (retail_async.c): the auxiliary saves,
 * sets and restores the same two fields itself. */
void kui_sci_stream_token_budget(bool bounded) {
    struct kui_sci_stream_state *s = state_base();
    s->token_bounded = bounded;
    s->token_budget = KUI_SCI_STREAM_TOKEN_SLICE;
}
#elif KUI_SCI3_SLICE
void kui_sci3_budget(uint32_t bytes);
void kui_sci3_budget(uint32_t bytes) {
    struct kui_sci_stream_state *s = state_base();
    BUDGET(s) = bytes;
    FLAGS(s) = (uint8_t)(bytes ? FLAGS(s) | SLICED : FLAGS(s) & ~SLICED);
}
#endif
#if KUI_SCI3_REVIVE
/* A latched port fault: put the module through its reset and the fast
 * setting again, at most three times between two good blocks. The card's
 * state is unknown, so the next fetch stops it and starts afresh. */
static enum kui_sci_stream_result settled(struct kui_sci_stream_state *s, enum kui_sci_stream_result result) {
    if(!port.fault || !port.acquired) return result;
    s->state = LOST;
    /* A module left stopped cannot be revived, and is not touched. */
    if(REVIVED(s) < REVIVE_LIMIT && !(STBCR_R() & 1u)) {
        struct sci_registers *sci = sci_base();
        unsigned unused;
        ++REVIVED(s);
        select(false);
        SCI_W(sci, scr, 0);
        (void)drain(sci, &unused);
        SCI_W(sci, sptr, MOSI_HIGH_EIO);
        if(reset_module() && configure(s->sptr)) {
            port.fault = false;
            ++s->stats.repaired;
            return KUI_SCI_STREAM_OVERRUN;
        }
    }
    return KUI_SCI_STREAM_RESET;
}
#define SETTLED(s, result) settled(s, result)
/* Only a fault latched during this entry is SCI3's own to revive. One found
 * already latched was put there by another program on purpose (the
 * stand-alone reader's foreground path does), or by a revival that failed:
 * it uses the revivals up, so nothing clears it but a fresh claim. */
#define ENTER(s) do { if(port.fault) REVIVED(s) = REVIVE_LIMIT; } while(0)
#else
#define SETTLED(s, result) (result)
#define ENTER(s) ((void)0)
#endif
#if CE_FORM
/* The slow window, the delivered CE engine's rules and fields: slow holds
 * the receptions still to run at 6.25 MHz and, in bit 7, whether the one in
 * flight does; slow_adapt the window's size and the fast receptions since. */
#define SLOW_RX 0x80u
#define SLOW_LEFT 0x7fu
_Static_assert((KUI_SCI_STREAM_SLOW_BLOCKS << KUI_SCI_STREAM_SLOW_ADAPT) <= SLOW_LEFT,
    "slow window fits seven bits");
bool kui_sci_stream_slow_pending(void) { return (state_base()->slow & SLOW_LEFT) != 0; }
/* After a completed reception: one fewer still to run slowly. */
static void slow_done(struct kui_sci_stream_state *s) { if(s->slow & SLOW_LEFT) --s->slow; }
/* An overrun: at the slow clock it ends the window; at the fast clock it
 * starts one, twice the last if the bus was still held when that one ended
 * (fewer than QUICK fast receptions since), otherwise half. */
static void slow_overrun(struct kui_sci_stream_state *s) {
    if(s->slow & SLOW_RX) { ++s->stats.slow_overruns; s->slow = 0; return; }
#if KUI_SCI_STREAM_SLOW_ADAPT
    unsigned level = s->slow_adapt >> 4;
    if((s->slow_adapt & 0x0fu) < KUI_SCI_STREAM_SLOW_QUICK) {
        if(level < KUI_SCI_STREAM_SLOW_ADAPT) ++level;
    } else if(level) --level;
    s->slow_adapt = (uint8_t)(level << 4);
    s->slow = (uint8_t)(KUI_SCI_STREAM_SLOW_BLOCKS << level);
#else
    s->slow = KUI_SCI_STREAM_SLOW_BLOCKS;
#endif
}
#endif
static enum kui_sci_stream_result arrived(struct kui_sci_stream_state *s, uint32_t area, unsigned tail) {
    s->rdr[area] = (uint8_t)tail;
    s->ready[area] = 1;
    s->ready_lba[area] = s->position++;
    s->arrived = s->position;
    s->state = PAUSED;
#if KUI_SCI3_REVIVE
    REVIVED(s) = 0;
#endif
    return KUI_SCI_STREAM_OK;
}
#if KUI_CE_FAST_CHECK
/* The check's tables. The measuring module has no room for them: until Windows
 * CE runs and its pool is there (kui_sci_stream_fast_room), its blocks are
 * checked a byte at a time. */
#if KUI_WCE_PROBE
static const uint16_t *fast_table;
void kui_sci_stream_fast_room(uint16_t *room) {
    kui_sci_fast_fill(room);
    fast_table = room;
}
#else
static uint16_t fast_table[KUI_SCI_FAST_ENTRIES] __attribute__((aligned(32)));
#endif
static uint32_t fast_check(const uint8_t *area) {
#if KUI_WCE_PROBE
    if(!fast_table) {
        uint32_t crc = 0;
        for(unsigned i = 0; i < 512u; ++i) crc = kui_sci_fast_byte(crc, area[i]);
        return crc;
    }
#endif
    return kui_sci_fast_check((const kui_sci_fast_word *)(const void *)area, fast_table);
}
#endif
/* The data token after the card's wait. */
#if CE_FORM
/* Once per service entry, shared by its work (retail_async.c and the music's
 * controller). */
void kui_sci_stream_token_budget(bool bounded) {
    struct kui_sci_stream_state *s = state_base();
    s->token_bounded = bounded;
    s->token_budget = KUI_SCI_STREAM_TOKEN_SLICE;
}
bool kui_sci_stream_token_pending(void) { return state_base()->state == TOKEN_WAIT; }
static void token_count(struct kui_sci_stream_state *s) {
    uint32_t bytes = s->token_used;
    s->stats.token_bytes += bytes;
    if(bytes > s->stats.token_max) s->stats.token_max = bytes;
}
/* The Windows CE form: the delivered CE engine's token wait. Its limit is
 * the first call's; while bounded it clocks at most the bytes left in
 * token_budget, then deselects and yields. */
static enum kui_sci_stream_result token(struct kui_sci_stream_state *s, uint32_t limit) {
    if(s->state != TOKEN_WAIT) {
        s->token_limit = limit;
        s->token_used = 0;
        s->state = TOKEN_WAIT;
    }
    uint32_t remaining = s->token_limit - s->token_used, run = remaining, n = 0;
    if(s->token_bounded && run > s->token_budget) run = s->token_budget;
    unsigned value = 0xffu;
    while(n < run) {
        value = raw(0xffu);
        ++n;
        if(value != 0xffu) break;
    }
    s->token_used += n;
    if(s->token_bounded) s->token_budget -= n;
    if(value == WIRE_TOKEN) {
        token_count(s);
        return KUI_SCI_STREAM_OK;
    }
    if(value == 0xffu && n < remaining && kui_sci_sd_healthy()) {
        select(false); /* no more clocks until the same wait is resumed */
        if(n) ++s->stats.token_yields;
        return KUI_SCI_STREAM_PENDING;
    }
    token_count(s);
    s->state = LOST;
    ++s->stats.token_errors;
    return kui_sci_sd_healthy() ? KUI_SCI_STREAM_TOKEN : KUI_SCI_STREAM_RESET;
}
#elif TOY_SLICE
/* The CD music form: the delivered mode 66 token wait. A resumed wait is
 * measured against this call's limit; while bounded it clocks at most the
 * bytes left in token_budget. A wait that spent its budget with every byte
 * idle and the limit not reached yields; any other end without the token
 * is a token error, a wait whose limit and budget end on the same byte
 * included. On a latched fault raw clocks nothing, and the wait still
 * counts its bytes and spends its budget, as mode 66 does: what the next
 * call finds is the same. */
static enum kui_sci_stream_result token(struct kui_sci_stream_state *s, uint32_t limit) {
    if(s->state != TOKEN_WAIT) {
        s->token_used = 0;
        s->state = TOKEN_WAIT;
    }
    uint32_t remaining = s->token_used < limit ? limit - s->token_used : 0, run = remaining, n = 0;
    if(s->token_bounded && run > s->token_budget) run = s->token_budget;
    unsigned value = 0xffu;
    while(n < run) {
        value = raw(0xffu);
        ++n;
        if(value != 0xffu) break;
    }
    s->token_used += n;
    if(s->token_bounded) s->token_budget = (uint8_t)(s->token_budget - n);
    if(value == WIRE_TOKEN) return KUI_SCI_STREAM_OK;
    if(value == 0xffu && n < remaining && kui_sci_sd_healthy()) return yield(s);
    s->state = LOST;
    ++s->stats.token_errors;
    return kui_sci_sd_healthy() ? KUI_SCI_STREAM_TOKEN : KUI_SCI_STREAM_RESET;
}
#else
static enum kui_sci_stream_result token(struct kui_sci_stream_state *s, uint32_t limit) {
#if KUI_SCI3_SLICE
    if(s->state != TOKEN_WAIT) {
        s->state = TOKEN_WAIT;
        WAIT_LEFT(s) = limit;
    }
    int value = await(s, false);
#else
    int value = await(limit, false);
#endif
    if(value == WIRE_TOKEN) return KUI_SCI_STREAM_OK;
#if KUI_SCI3_SLICE
    if(value == -2) return yield(s);
    s->state = LOST;
#endif
    ++s->stats.token_errors;
    return kui_sci_sd_healthy() ? KUI_SCI_STREAM_TOKEN : KUI_SCI_STREAM_RESET;
}
#endif
/* CMD12 into the stream, its busy time, deselection and an idle byte. An
 * idle card answers "illegal command": it is stopped all the same. */
#if TOY_SLICE
/* The CD music form: the delivered mode 66 stop. A start wait sent nothing
 * and is dropped. CMD12 is sent once; its failure is kept in stop_failed
 * while the busy wait is carried by later visits. A spent budget deselects
 * and yields without the idle byte. */
static enum kui_sci_stream_result stop_card(struct kui_sci_stream_state *s) {
    if(s->state == START_WAIT) {
        s->state = CLOSED;
        return KUI_SCI_STREAM_OK;
    }
    select(true);
    if(s->state != STOP_WAIT) {
        s->stop_failed = (command(CMD12, 0) & ~(unsigned)WIRE_R1_ILLEGAL) != 0;
        s->state = STOP_WAIT;
        s->token_used = 0;
    }
    enum kui_sci_stream_result result = ready_wait(s, STOP_BUSY_BYTES);
    select(false);
    if(result == KUI_SCI_STREAM_PENDING) return result;
    (void)raw(0xffu);
    if(result == KUI_SCI_STREAM_OK && s->stop_failed) result = KUI_SCI_STREAM_COMMAND;
    s->state = result == KUI_SCI_STREAM_OK ? CLOSED : LOST;
    return kui_sci_sd_healthy() ? result : KUI_SCI_STREAM_RESET;
}
/* The CD music form: the delivered mode 66 start. position names the block
 * from the start wait's entry. A failed wait deselects and closes the
 * stream (COMMAND at the limit, RESET on an unhealthy port); a spent budget
 * deselects and yields. */
static enum kui_sci_stream_result start(struct kui_sci_stream_state *s, uint32_t lba, uint32_t limit) {
    select(true);
    if(s->state != START_WAIT) {
        s->state = START_WAIT;
        s->position = lba;
        s->token_used = 0;
    }
    enum kui_sci_stream_result ready = ready_wait(s, START_IDLE_BYTES);
    if(ready != KUI_SCI_STREAM_OK) {
        select(false);
        if(ready != KUI_SCI_STREAM_PENDING) s->state = CLOSED;
        return ready;
    }
    s->state = LOST; /* CMD18 may be running from here on */
    ++s->stats.starts;
    uint32_t address = s->card->high_capacity ? lba : lba << 9;
    unsigned r1 = command(CMD18, address);
    if(!kui_sci_sd_healthy()) return KUI_SCI_STREAM_RESET;
    return r1 ? KUI_SCI_STREAM_COMMAND : token(s, limit);
}
#else
static enum kui_sci_stream_result stop_card(struct kui_sci_stream_state *s) {
    enum kui_sci_stream_result result = KUI_SCI_STREAM_OK;
#if KUI_SCI3_SLICE
    if(s->state == START_WAIT) { /* nothing was sent yet */
        s->state = CLOSED;
        return result;
    }
    select(true);
    if(s->state != STOP_WAIT) {
        FLAGS(s) &= (uint8_t)~STOP_FAILED;
        if(command(CMD12, 0) & ~(unsigned)WIRE_R1_ILLEGAL) FLAGS(s) |= STOP_FAILED;
        s->state = STOP_WAIT;
        WAIT_LEFT(s) = STOP_BUSY_BYTES;
    }
    int idle = await(s, true);
    if(idle == -2) return yield(s);
    if(idle < 0 || (FLAGS(s) & STOP_FAILED)) result = KUI_SCI_STREAM_COMMAND;
#else
#if CE_FORM
    if(s->state == TOKEN_WAIT) token_count(s); /* a wait given up */
    ++s->stats.stops;
#endif
    select(true);
    if(command(CMD12, 0) & ~(unsigned)WIRE_R1_ILLEGAL) result = KUI_SCI_STREAM_COMMAND;
    if(await(STOP_BUSY_BYTES, true) < 0) result = KUI_SCI_STREAM_COMMAND;
#endif
    select(false);
    (void)raw(0xffu);
    s->state = result == KUI_SCI_STREAM_OK ? CLOSED : LOST;
    return kui_sci_sd_healthy() ? result : KUI_SCI_STREAM_RESET;
}
/* The card's idle wait, CMD18 at lba, and the first block's token. */
static enum kui_sci_stream_result start(struct kui_sci_stream_state *s, uint32_t lba, uint32_t limit) {
    select(true);
#if KUI_SCI3_SLICE
    if(s->state != START_WAIT) {
        s->state = START_WAIT;
        WAIT_LEFT(s) = START_IDLE_BYTES;
    }
    int idle = await(s, true);
    if(idle == -2) return yield(s);
    if(idle < 0) {
        s->state = CLOSED; /* as it was on entry; still selected, as without slices */
        return KUI_SCI_STREAM_COMMAND;
    }
#else
    if(await(START_IDLE_BYTES, true) < 0) return KUI_SCI_STREAM_COMMAND;
#endif
    s->state = LOST; /* from here on, CMD18 may be running */
    ++s->stats.starts;
    unsigned r1 = command(CMD18, s->card->high_capacity ? lba : lba << 9);
    if(!kui_sci_sd_healthy()) return KUI_SCI_STREAM_RESET;
#if CE_FORM
    s->position = lba; /* the block a sliced token wait stands for */
#endif
#if KUI_BG_RUN || CE_RUN
    /* limit 0: a run takes the card's wait and its token itself. */
    return r1 ? KUI_SCI_STREAM_COMMAND : limit ? token(s, limit) : KUI_SCI_STREAM_OK;
#else
    return r1 ? KUI_SCI_STREAM_COMMAND : token(s, limit);
#endif
}
#endif
#if CE_RUN
/* The run in flight: its physical region (bytes 0: the reception in flight,
 * if any, is a block's), and the bytes the last run stored once it ended. */
static struct { uint32_t base, bytes, have; } music_run;
#define ARM_SLOW 0x100u /* with the bit order: 6.25 MHz */
#endif
#if KUI_BG_RUN || CE_RUN
/* Arm channel 1 for a reception of bytes into physical memory at base: TxD
 * latched high as a pin first, the channel's owner's registers saved in the
 * stream state, the receiver's bit order (0, or SDIR for a run), then the
 * receiver clocks the card. False: the pin did not take, nothing armed. */
static bool arm(struct kui_sci_stream_state *s, uint32_t base, uint32_t bytes, unsigned order) {
    struct dmac_registers *dmac = dmac_base();
    struct sci_registers *sci = sci_base();
    SCI_W(sci, sptr, MOSI_HIGH_EIO);
    if((SCI_R(sci, sptr) & PIN_CONTROL) != PIN_EXPECTED) return false;
    for(unsigned j = 0; j < 4u; ++j) s->saved[j] = DMA_IR(dmac, j);
    SCI_W(sci, scr, 0);
    if(order) SCI_W(sci, scmr, order);
#if CE_RUN
    if(order & ARM_SLOW) {
        BRR_W(sci, 1u);
        settle(64); /* more than one bit time before the receiver starts */
    }
#endif
    DMA_W(dmac, chcr, 0);
    DMA_W(dmac, sar, RDR_PHYSICAL);
    DMA_W(dmac, dar, base);
    DMA_W(dmac, tcr, bytes);
    DMA_W(dmac, chcr, RX_CHANNEL);
    SCI_W(sci, scr, RECEIVE); /* the receiver clocks the card from here */
    return true;
}
#endif
/* The block whose token was just read, into the area that does not hold the
 * last block taken, unless the last block received still awaits taking: then
 * into the other area, the kept block giving way. By channel 1 when it is
 * idle and polled is false, otherwise by programmed bytes (514 of them, so
 * the card's gap byte is left for the next token search). The area holds
 * wire-order bytes either way (with KUI_CE_FAST_CHECK: bytes as sent). */
static enum kui_sci_stream_result receive(struct kui_sci_stream_state *s, bool polled) {
    struct dmac_registers *dmac = dmac_base();
    uint32_t area = s->fill ^ 1u;
    if(s->kept == area + 1u) {
        if(s->arrived) s->kept = 0;
        else area ^= 1u;
    }
    uint8_t *p = s->area[area];
    s->fill = area;
    s->arrived = 0;
    s->ready[area] = 0;
    settle(64); /* the token byte's last edge */
    if(polled || !channel_idle(dmac)) {
        for(unsigned i = 0; i < DMA_BYTES; ++i) p[i] = (uint8_t)raw(0xffu);
        unsigned tail = raw(0xffu);
        select(false);
        if(!kui_sci_sd_healthy()) return KUI_SCI_STREAM_RESET;
        ++s->stats.polled;
#if KUI_CE_FAST_CHECK
        /* Read by program the bytes are in wire order; take knows one order. */
        for(unsigned w = 0; w < 128u; ++w) ((alias_word *)p)[w] = reverse(((alias_word *)p)[w]);
        p[512] = (uint8_t)reverse(p[512]);
        tail = reverse(tail);
#endif
#if CE_FORM
        slow_done(s);
#endif
        return arrived(s, area, tail);
    }
#ifdef SCI3_HOST
    sci3_host_purge(p, KUI_SCI_STREAM_AREA_BYTES);
#else
    for(unsigned line = 0; line < KUI_SCI_STREAM_AREA_BYTES; line += 32u)
        __asm__ __volatile__("ocbp @%0" : : "r"(p + line) : "memory");
#endif
#if KUI_BG_RUN
    if(!arm(s, physical(p), DMA_BYTES, 0)) return KUI_SCI_STREAM_RESET;
#elif CE_RUN
    /* 6.25 MHz for this reception only: configure restores 12.5 MHz. */
    s->slow &= SLOW_LEFT;
    if(!arm(s, physical(p), DMA_BYTES, s->slow ? ARM_SLOW : 0)) return KUI_SCI_STREAM_RESET;
    if(s->slow) s->slow |= SLOW_RX;
#else
    struct sci_registers *sci = sci_base();
    /* TxD latched high as a pin before the transmitter is turned off. */
    SCI_W(sci, sptr, MOSI_HIGH_EIO);
    if((SCI_R(sci, sptr) & PIN_CONTROL) != PIN_EXPECTED) return KUI_SCI_STREAM_RESET;
    for(unsigned j = 0; j < 4u; ++j) s->saved[j] = DMA_IR(dmac, j);
    SCI_W(sci, scr, 0);
#if KUI_CE_FAST_CHECK
    SCI_W(sci, scmr, SDIR); /* bytes as sent, for this reception: configure clears it */
#endif
#if CE_FORM
    /* 6.25 MHz for this reception only: configure restores 12.5 MHz. */
    s->slow &= SLOW_LEFT;
    if(s->slow) {
        s->slow |= SLOW_RX;
        BRR_W(sci, 1u);
        settle(64); /* more than one bit time before the receiver starts */
    }
#endif
    DMA_W(dmac, chcr, 0);
    DMA_W(dmac, sar, RDR_PHYSICAL);
    DMA_W(dmac, dar, physical(p));
    DMA_W(dmac, tcr, DMA_BYTES);
    DMA_W(dmac, chcr, RX_CHANNEL);
    SCI_W(sci, scr, RECEIVE); /* the receiver clocks the card from here */
#endif
    s->state = DMA;
    return KUI_SCI_STREAM_OK;
}
#if TOY_SLICE
/* The CD music form: the delivered mode 66 fetch. A token wait is resumed
 * only for its block, with the first call's polled flag; a start wait only
 * for its block, with no stop before it and this call's flag. A stop wait
 * is resumed by the next fetch whatever its block. Revival
 * (KUI_SCI3_REVIVE) is not part of this form: mode 66's layout has no byte
 * for its count. */
enum kui_sci_stream_result kui_sci_stream_fetch(uint32_t lba, uint32_t token_limit, bool polled) {
    struct kui_sci_stream_state *s = state_base();
    enum kui_sci_stream_result result;
    if(s->state == DMA) return KUI_SCI_STREAM_BUSY;
    bool pending = s->state == TOKEN_WAIT && s->position == lba;
    if(!pending) s->token_polled = polled;
    else polled = s->token_polled;
    if(pending || (s->state == PAUSED && s->position == lba)) {
        select(true);
        result = token(s, token_limit);
        if(result != KUI_SCI_STREAM_OK) {
            if(result != KUI_SCI_STREAM_PENDING) s->state = LOST;
            return result;
        }
    } else {
        if(s->state != CLOSED && !(s->state == START_WAIT && s->position == lba) &&
           (result = stop_card(s)) != KUI_SCI_STREAM_OK) return result;
        result = start(s, lba, token_limit);
        if(result != KUI_SCI_STREAM_OK) return result;
    }
    s->position = lba;
    result = receive(s, polled);
    if(result != KUI_SCI_STREAM_OK) s->state = LOST;
    return result;
}
#else
enum kui_sci_stream_result kui_sci_stream_fetch(uint32_t lba, uint32_t token_limit, bool polled) {
    struct kui_sci_stream_state *s = state_base();
    enum kui_sci_stream_result result;
    if(s->state == DMA) return KUI_SCI_STREAM_BUSY;
    ENTER(s);
#if KUI_SCI3_SLICE
    /* A wait a spent budget left unfinished is resumed only for its block. */
    bool waiting = (s->state == TOKEN_WAIT || s->state == START_WAIT) && WAIT_LBA(s) == lba;
    if(waiting) polled = (FLAGS(s) & POLLED) != 0;
    else FLAGS(s) = (uint8_t)(polled ? FLAGS(s) | POLLED : FLAGS(s) & ~POLLED);
    WAIT_LBA(s) = lba;
    if((s->state == PAUSED && s->position == lba) || (waiting && s->state == TOKEN_WAIT)) {
#elif CE_FORM
    /* A token wait left unfinished is resumed only for its block, with the
     * first call's polled. */
    bool waiting = s->state == TOKEN_WAIT && s->position == lba;
    if(waiting) polled = s->token_polled;
    else s->token_polled = polled;
    if(waiting || (s->state == PAUSED && s->position == lba)) {
#else
    if(s->state == PAUSED && s->position == lba) {
#endif
        select(true);
        result = token(s, token_limit);
        if(result != KUI_SCI_STREAM_OK) {
#if KUI_SCI3_SLICE || CE_FORM
            if(result != KUI_SCI_STREAM_PENDING)
#endif
                s->state = LOST;
            return SETTLED(s, result);
        }
    } else {
#if KUI_SCI3_SLICE
        if(s->state != CLOSED && !(waiting && s->state == START_WAIT) &&
#else
        if(s->state != CLOSED &&
#endif
           (result = stop_card(s)) != KUI_SCI_STREAM_OK) return SETTLED(s, result);
        result = start(s, lba, token_limit);
        if(result != KUI_SCI_STREAM_OK) return SETTLED(s, result);
    }
    s->position = lba;
    result = receive(s, polled);
    if(result != KUI_SCI_STREAM_OK) s->state = LOST;
    return SETTLED(s, result);
}
#endif
/* End a reception. The receiver has taken the second CRC byte into RDR and
 * stopped on the next byte's overrun, or stopped earlier on a lost byte.
 * Stop the SCI and the channel, give the channel back, keep the RDR byte and
 * put the SCI back into the fast setting. A channel someone else reprogrammed
 * is left alone; the SCI is handed back in every case. */
#if KUI_BG_RUN
/* The end of a reception into [base, base + bytes) of physical memory:
 * receiver and channel stopped, the channel checked to be still ours, its
 * owner's registers put back, the receiver's byte kept in *tail, the module
 * reset after an overrun, the fast setting. 1: ours, with the channel's
 * control and count left; 0: someone else reprogrammed the channel, left
 * alone; -1: the port faulted (latched). The SCI is handed back in every
 * case. */
static int end_dma(struct kui_sci_stream_state *s, uint32_t base, uint32_t bytes,
                   uint32_t *control, uint32_t *count, unsigned *status, unsigned *tail) {
    struct dmac_registers *dmac = dmac_base();
    struct sci_registers *sci = sci_base();
    const void *line = (const void *)(uintptr_t)base;
    (void)line;
    *control = 0; *count = 1;
    if(DMA_R(dmac, chcr) & 2u)
        for(unsigned n = 512u; n && !(SCI_R(sci, ssr) & ORER); --n) {}
    SCI_W(sci, scr, 0);
    fence(line);
    bool ours = DMA_R(dmac, sar) == RDR_PHYSICAL && DMA_R(dmac, dar) - base <= bytes;
    if(ours) {
        DMA_W(dmac, chcr, DMA_R(dmac, chcr) & ~UINT32_C(5));
        (void)DMA_R(dmac, chcr);
        fence(line);
        *control = DMA_R(dmac, chcr); *count = DMA_R(dmac, tcr);
        ours = DMA_R(dmac, dar) == base + bytes - *count;
        if(ours) {
            DMA_W(dmac, chcr, 0);
            for(unsigned j = 0; j < 4u; ++j) DMA_IW(dmac, j, s->saved[j]);
        }
    }
    *status = drain(sci, tail);
    select(false);
    if(!kui_sci_sd_healthy() || !(PDTRA_R(pin_base()) & CS) ||
       ((*status & ORER) && !reset_module()) || !configure(s->sptr)) {
        port.fault = true;
        return -1;
    }
    return ours;
}
static enum kui_sci_stream_result finish(struct kui_sci_stream_state *s) {
    uint32_t area = s->fill, control, count;
    unsigned tail = 0, status;
    s->state = LOST;
    int ours = end_dma(s, physical(s->area[area]), DMA_BYTES, &control, &count, &status, &tail);
    if(ours < 0) return SETTLED(s, KUI_SCI_STREAM_RESET);
    if(!ours) {
        ++s->stats.foreign;
        return KUI_SCI_STREAM_BUSY;
    }
    /* All 513 taken, and a 514th delivered behind them: no byte was lost. */
    if(count || !(control & 2u) || !(status & RDRF)) {
        ++s->stats.overruns;
        return KUI_SCI_STREAM_OVERRUN;
    }
    ++s->stats.blocks;
    return arrived(s, area, tail);
}
#else
static enum kui_sci_stream_result finish(struct kui_sci_stream_state *s) {
    struct dmac_registers *dmac = dmac_base();
    struct sci_registers *sci = sci_base();
    uint32_t area = s->fill, control = 0, count = 1;
    uint8_t *p = s->area[area];
#if CE_RUN
    /* A run ends as a block does, over its own region. */
    const bool running = music_run.bytes != 0;
    const uint32_t bytes = running ? music_run.bytes : DMA_BYTES;
    uint32_t base = running ? music_run.base : physical(p);
    music_run.bytes = music_run.have = 0;
#else
    enum { bytes = DMA_BYTES };
    uint32_t base = physical(p);
#endif
    s->state = LOST;
    if(DMA_R(dmac, chcr) & 2u)
        for(unsigned n = 512u; n && !(SCI_R(sci, ssr) & ORER); --n) {}
    SCI_W(sci, scr, 0);
    fence(p);
    bool ours = DMA_R(dmac, sar) == RDR_PHYSICAL && DMA_R(dmac, dar) - base <= bytes;
    if(ours) {
        DMA_W(dmac, chcr, DMA_R(dmac, chcr) & ~UINT32_C(5));
        (void)DMA_R(dmac, chcr);
        fence(p);
        control = DMA_R(dmac, chcr); count = DMA_R(dmac, tcr);
        ours = DMA_R(dmac, dar) == base + bytes - count;
        if(ours) {
            DMA_W(dmac, chcr, 0);
            for(unsigned j = 0; j < 4u; ++j) DMA_IW(dmac, j, s->saved[j]);
        }
    }
    unsigned tail = 0, status = drain(sci, &tail);
    select(false);
    if(!kui_sci_sd_healthy() || !(PDTRA_R(pin_base()) & CS) ||
       ((status & ORER) && !reset_module()) || !configure(s->sptr)) {
#if CE_RUN && KUI_CE_CDDA_COMPACT
        /* One more reset only at a failed hand-back of our own block,
         * with channel 1 already restored. Never resume a stopped module,
         * clear a latched fault or retry the music bank here. Discard the
         * reception even on success. LOST forces CMD12/CMD18 and the
         * ordinary reader's bounded CRC-checked polled reread. */
        if(ours && !running && kui_sci_sd_healthy() &&
           !(STBCR_R() & 1u) && (PDTRA_R(pin_base()) & CS)) {
            SCI_W(sci, scr, 0);
            (void)drain(sci, &tail);
            SCI_W(sci, sptr, MOSI_HIGH_EIO);
            if(reset_module() && configure(s->sptr)) {
                ++s->stats.repaired;
                s->slow = 0;
                return KUI_SCI_STREAM_OVERRUN;
            }
        }
#endif
        port.fault = true;
        return SETTLED(s, KUI_SCI_STREAM_RESET);
    }
    if(!ours) {
        ++s->stats.foreign;
        return KUI_SCI_STREAM_BUSY;
    }
#if CE_RUN
    if(running) {
        /* The card is somewhere past what was stored: the state stays LOST.
         * Its overruns do not touch the blocks' slow window. */
        music_run.have = bytes - count;
        if(!count || !(status & ORER)) return KUI_SCI_STREAM_OK;
        ++s->stats.overruns;
        return KUI_SCI_STREAM_OVERRUN;
    }
#endif
    /* All 513 taken, and a 514th delivered behind them: no byte was lost. */
    if(count || !(control & 2u) || !(status & RDRF)) {
#if CE_FORM
        ++s->stats.incomplete[!count ? 0u : count <= 128u ? 1u : count <= 384u ? 2u : 3u];
        if(status & ORER) slow_overrun(s);
#endif
        ++s->stats.overruns;
        return KUI_SCI_STREAM_OVERRUN;
    }
    ++s->stats.blocks;
#if CE_FORM
    if(s->slow & SLOW_RX) ++s->stats.slow_blocks;
#if KUI_SCI_STREAM_SLOW_ADAPT
    else if((s->slow_adapt & 0x0fu) < KUI_SCI_STREAM_SLOW_QUICK) ++s->slow_adapt;
#endif
    slow_done(s);
#endif
    return arrived(s, area, tail);
}
#endif
enum kui_sci_stream_result kui_sci_stream_poll(bool interrupt) {
    (void)interrupt;
    struct kui_sci_stream_state *s = state_base();
    if(s->state != DMA) return KUI_SCI_STREAM_OK;
    ENTER(s);
    struct dmac_registers *dmac = dmac_base();
    uint32_t control = DMA_R(dmac, chcr);
    /* Still receiving, unless the channel stopped or the receiver overran. */
    if(!(control & 2u) && (control & 1u) && !(SCI_R(sci_base(), ssr) & ORER) &&
       (DMA_R(dmac, dmaor) & 7u) == 1u) return KUI_SCI_STREAM_PENDING;
    return finish(s);
}
enum kui_sci_stream_result kui_sci_stream_wait(void) {
#if CE_RUN
    /* No one waits for a run: it ends here and keeps what it stored. */
    if(music_run.bytes && state_base()->state == DMA) return finish(state_base());
#endif
    for(uint32_t n = 0; n < WAIT_POLLS; ++n) {
        enum kui_sci_stream_result result = kui_sci_stream_poll(false);
        if(result != KUI_SCI_STREAM_PENDING) return result;
    }
    return finish(state_base()); /* a stalled receiver ends as an overrun */
}
const uint8_t *kui_sci_stream_take(uint32_t lba, enum kui_sci_stream_result *result) {
    struct kui_sci_stream_state *s = state_base();
    for(unsigned i = 0; i < 2u; ++i) {
        if(!s->ready[i] || s->ready_lba[i] != lba) continue;
        s->ready[i] = 0;
        uint8_t *area = s->area[i];
#if KUI_CE_FAST_CHECK
        uint32_t crc = fast_check(area);
#elif CE_FORM
        uint32_t crc = kui_sci_check_words((kui_sci_check_word *)(void *)area, true);
#else
        uint32_t crc = 0;
        for(unsigned w = 0; w < 128u; ++w) {
            uint32_t word = reverse(((alias_word *)area)[w]);
            ((alias_word *)area)[w] = word;
            for(unsigned b = 0; b < 4u; ++b) {
                crc = crc16(crc, word & 0xffu); word >>= 8;
            }
        }
#endif
#if KUI_CE_FAST_CHECK
        if(crc != ((uint32_t)s->rdr[i] << 8 | area[512])) {
#else
        if(crc != reverse((uint32_t)area[512] << 8 | s->rdr[i])) {
#endif
            ++s->stats.crc_errors;
#if CE_FORM || KUI_LATE_REREAD_FIX
            /* The block is gone. Its reader must not take it for one that
             * waits here and ask for the block after it first: where a visit
             * may wait for a slice only, that would use up the visit's wait
             * for the token of this block's own reread, at every visit, for
             * as long as the card answers late. */
            if(s->arrived == lba + 1u) s->arrived = 0;
#endif
            *result = KUI_SCI_STREAM_CRC;
            return NULL;
        }
        s->kept = (uint8_t)(i + 1u);
        s->kept_lba = lba;
        *result = KUI_SCI_STREAM_OK;
        return area;
    }
    if(s->kept && s->kept_lba == lba) {
        ++s->stats.kept;
        *result = KUI_SCI_STREAM_OK;
        return s->area[s->kept - 1u];
    }
    *result = KUI_SCI_STREAM_PENDING;
    return NULL;
}
#if CE_RUN
/* sci_stream.h. The region's lines are not in the cache: its owner purged
 * them. The receiver takes the card's bytes MSB first (SCMR.SDIR), so the
 * bytes lie as sent: gaps 0xff, token 0xfe, 512 bytes, CRC16. */
enum kui_sci_stream_result kui_sci_stream_run(uint32_t lba, uint32_t base, uint32_t bytes, bool slow) {
    struct kui_sci_stream_state *s = state_base();
    if(s->state == DMA || !bytes || !channel_idle(dmac_base())) return KUI_SCI_STREAM_BUSY;
    enum kui_sci_stream_result result = KUI_SCI_STREAM_OK;
    s->arrived = 0;
    if(s->state == PAUSED && s->position == lba) select(true); /* the open stream goes on */
    else {
        if(s->state != CLOSED) result = stop_card(s);
        if(result == KUI_SCI_STREAM_OK) result = start(s, lba, 0);
    }
    if(result == KUI_SCI_STREAM_OK) {
        s->state = LOST;
        base &= UINT32_C(0x1fffffff);
        settle(64); /* the last byte's edge */
        if(arm(s, base, bytes, slow ? SDIR | ARM_SLOW : SDIR)) {
            music_run.base = base; music_run.bytes = bytes; music_run.have = 0;
            s->state = DMA;
            return result;
        }
        result = KUI_SCI_STREAM_RESET;
    }
    select(false);
    return result;
}
uint32_t kui_sci_stream_stored(void) {
    if(state_base()->state != DMA || !music_run.bytes) return music_run.have;
    struct dmac_registers *dmac = dmac_base();
    fence((const void *)(uintptr_t)music_run.base);
    uint32_t at = DMA_R(dmac, dar) - music_run.base;
    return at >= 64u && at <= music_run.bytes ? (at & ~31u) - 32u : 0;
}
#endif
void kui_sci_stream_discard(void) {
    struct kui_sci_stream_state *s = state_base();
    s->ready[0] = s->ready[1] = 0; s->kept = 0; s->arrived = 0;
}
enum kui_sci_stream_result kui_sci_stream_open(const struct kui_loader_sd *card,
    uint8_t *area0, uint8_t *area1, bool unknown) {
    struct kui_sci_stream_state *s = state_base();
    struct sci_registers *sci = sci_base();
    s->card = card;
    s->area[0] = area0; s->area[1] = area1;
    s->state = unknown ? LOST : CLOSED;
#if CE_RUN
    music_run.bytes = music_run.have = 0;
#endif
    kui_sci_stream_discard();
#if KUI_CE_FAST_CHECK && !KUI_WCE_PROBE
    kui_sci_fast_fill(fast_table);
#endif
#if KUI_SCI3_SLICE && !TOY_SLICE
    FLAGS(s) = 0;
#endif
#if KUI_SCI3_REVIVE
    REVIVED(s) = 0;
#endif
#if CE_FORM
    s->slow = 0;
#if KUI_SCI_STREAM_SLOW_ADAPT
    s->slow_adapt = KUI_SCI_STREAM_SLOW_QUICK; /* a first overrun starts the shortest window */
#endif
#endif
    s->sptr = SCI_R(sci, sptr);
    /* A deselected idle byte: the card sees whole bytes from the start. */
    select(false);
    (void)raw(0xffu);
    if(!kui_sci_sd_healthy() || (s->sptr & 0x0au) || SCI_R(sci, scr) != DUPLEX || BRR_R(sci))
        return KUI_SCI_STREAM_RESET;
    return KUI_SCI_STREAM_OK;
}
bool kui_sci_stream_busy(void) { return state_base()->state == DMA; }
bool kui_sci_stream_ready(uint32_t lba) { return state_base()->arrived == lba + 1u; }
const struct kui_sci_stream_stats *kui_sci_stream_stats(void) { return &state_base()->stats; }
enum kui_sci_stream_result kui_sci_stream_stop(void) {
    struct kui_sci_stream_state *s = state_base();
    enum kui_sci_stream_result result = KUI_SCI_STREAM_OK;
#if TOY_SLICE
    /* A stop finishes its card work in one visit, and ends the auxiliary's
     * staged delivery (its two bits), as the delivered mode 66 stop does. */
    s->token_bounded = 0;
    s->toy_suite_active &= (uint8_t)~(KUI_TOY_SUITE_RESUME_ACTIVE | KUI_TOY_SUITE_RESUME_FOREGROUND);
#elif KUI_SCI3_SLICE
    FLAGS(s) &= (uint8_t)~SLICED; /* a stop finishes its card work in one visit */
#endif
    ENTER(s);
    if(s->state == DMA) result = kui_sci_stream_wait();
    if(result == KUI_SCI_STREAM_BUSY || result == KUI_SCI_STREAM_RESET) return result;
    kui_sci_stream_discard();
    return s->state == CLOSED ? KUI_SCI_STREAM_OK : SETTLED(s, stop_card(s));
}

#if KUI_BG_RUN
/* ----------------------------------------------------------------- runs ---- */
/* docs/background-run-spec.md 3: one reception of many blocks, written by
 * channel 1 into the part of the game's destination the read has not reached
 * yet, and sorted out afterwards from where it lies. The receiver takes the
 * card's bytes MSB first (SCMR.SDIR), so a block needs no reversal: the token
 * is 0xfe and the CRC16 runs over the bytes as stored. The run state is the
 * run's own; the stream's state is only told that the card moved (LOST). */
enum { RUN_IDLE, RUN_LIVE, RUN_ENDED, RUN_MIN = 4096, RUN_MAX = 65536, RUN_LINE = 32 };
/* base, count: the region (the game's cached addresses); have: bytes that
 * may be read; parsed: bytes sorted out; lba: the card block the next token
 * opens. The game's channel registers are kept in the stream's saved[],
 * free while a run holds the card. */
struct kui_sci_run {
    uint32_t base, count, have, parsed, lba;
    uint8_t state, data, bad, cut;
    uint8_t still; /* looks in a row at the same stored count (spec 5.3) */
};
#ifdef SCI3_HOST
/* The host test places the destination and checks every byte the run reads
 * against what its channel has stored and what the cache holds. */
struct kui_sci_run sci3_host_run;
#define run_state sci3_host_run
extern uint8_t sci3_host_run_byte(uint32_t address);
extern const uint8_t *sci3_host_run_block(uint32_t address);
extern void sci3_host_run_purge(uint32_t address, uint32_t bytes);
#define RUN_BYTE(r, i) sci3_host_run_byte((r)->base + (i))
#define RUN_BLOCK(r, i) sci3_host_run_block((r)->base + (i))
#else
static struct kui_sci_run run_state;
#define RUN_BYTE(r, i) (((const uint8_t *)(uintptr_t)(r)->base)[i])
#define RUN_BLOCK(r, i) ((const uint8_t *)(uintptr_t)(r)->base + (i))
#endif
#define RUN_PHYSICAL(a) ((a) & UINT32_C(0x1fffffff))
/* Arm a run at card block lba into [from, end) of the game's cached
 * addresses: CMD12 if the card streams, CMD18, and the channel at once; the
 * run takes the card's wait and its token itself (spec 3.3). False: nothing
 * armed, the stream state LOST if the card was touched. */
bool kui_sci_run_start(uint32_t lba, uint32_t from, uint32_t end) {
    struct kui_sci_stream_state *s = state_base();
    struct kui_sci_run *r = &run_state;
    uint32_t base = (from + 512u + RUN_LINE - 1u) & ~(uint32_t)(RUN_LINE - 1u);
    end &= ~(uint32_t)(RUN_LINE - 1u);
    if(r->state != RUN_IDLE || s->state == DMA || end <= base || end - base < RUN_MIN ||
       !channel_idle(dmac_base()) || !kui_sci_sd_healthy()) return false;
    uint32_t count = end - base;
    if(count > RUN_MAX) count = RUN_MAX;
    s->arrived = 0;
    if((s->state != CLOSED && stop_card(s) != KUI_SCI_STREAM_OK) || start(s, lba, 0) != KUI_SCI_STREAM_OK) {
        select(false);
        return false;
    }
#ifdef SCI3_HOST
    sci3_host_run_purge(base, count);
#else
    for(uint32_t line = 0; line < count; line += RUN_LINE)
        __asm__ __volatile__("ocbp @%0" : : "r"(base + line) : "memory");
#endif
    if(!arm(s, RUN_PHYSICAL(base), count, SDIR)) {
        select(false);
        return false;
    }
    r->base = base; r->count = count; r->have = 0; r->parsed = 0; r->lba = lba;
    r->data = 0; r->bad = 0; r->cut = 0; r->still = 0;
    r->state = RUN_LIVE;
    return true;
}
/* Whole lines the channel has stored: everything below DAR once it has
 * stopped; while it runs, only lines wholly below DAR less one line
 * (spec 3.2, rule 2). ~0: the channel is no longer ours. */
static uint32_t run_stored(struct kui_sci_run *r, struct dmac_registers *dmac) {
    fence((const void *)(uintptr_t)r->base);
    uint32_t at = DMA_R(dmac, dar) - RUN_PHYSICAL(r->base);
    if(DMA_R(dmac, sar) != RDR_PHYSICAL || at > r->count) return ~UINT32_C(0);
    return at >= 2u * RUN_LINE ? (at & ~(uint32_t)(RUN_LINE - 1u)) - RUN_LINE : 0;
}
/* End the run's reception (spec 3.5) through the stream's own end of a
 * reception. Everything the channel stored stays readable. False: the port
 * faulted. */
static bool run_finish(struct kui_sci_stream_state *s, struct kui_sci_run *r) {
    uint32_t control, left;
    unsigned tail = 0, status;
    r->state = RUN_ENDED;
    int ours = end_dma(s, RUN_PHYSICAL(r->base), r->count, &control, &left, &status, &tail);
    if(ours > 0) {
        r->have = r->count - left;
        r->cut = left != 0;
        if(left) ++s->stats.overruns;
    } else if(!ours) {
        ++s->stats.foreign;
        r->bad = 1; /* nothing past what was sorted is trusted */
    }
    return ours >= 0;
}
/* Is the reception still taking bytes? */
static bool run_running(struct dmac_registers *dmac) {
    uint32_t control = DMA_R(dmac, chcr);
    return !(control & 2u) && (control & 1u) && !(SCI_R(sci_base(), ssr) & ORER) &&
        (DMA_R(dmac, dmaor) & 7u) == 1u;
}
/* The next checked block of the run, in place, and its card block in *lba;
 * NULL with *result: PENDING (not wholly stored yet, the run still going),
 * OVERRUN (the run has ended and holds no more whole blocks), CRC or TOKEN
 * (a bad block: the run is over and nothing past it is used), RESET (the port
 * faulted). Spec 3.4. */
const uint8_t *kui_sci_run_next(uint32_t *lba, enum kui_sci_stream_result *result) {
    struct kui_sci_stream_state *s = state_base();
    struct kui_sci_run *r = &run_state;
    struct dmac_registers *dmac = dmac_base();
    if(r->state == RUN_IDLE) { *result = KUI_SCI_STREAM_OVERRUN; return NULL; }
    if(r->state == RUN_LIVE) {
        uint32_t have = run_running(dmac) ? run_stored(r, dmac) : ~UINT32_C(0);
        /* A reception that takes bytes stores a line every 20 us. One that
         * shows the same count at 256 looks in a row (the byte wraps) has
         * stopped without saying so, and is ended like any other
         * (docs/background-call-spec.md 5.3). */
        if(have != r->have) r->still = 0;
        else if(!++r->still) have = ~UINT32_C(0);
        if(have != ~UINT32_C(0)) r->have = have;
        else if(!run_finish(s, r)) { *result = KUI_SCI_STREAM_RESET; return NULL; }
    }
    uint32_t at = r->parsed, have = r->have;
    if(!r->bad && !r->data) {
        while(at < have && RUN_BYTE(r, at) == 0xffu) ++at;
        r->parsed = at;
        if(at < have) {
            if(RUN_BYTE(r, at) != TOKEN_SENT) {
                r->bad = 1;
                ++s->stats.token_errors;
                *result = KUI_SCI_STREAM_TOKEN;
                return NULL;
            }
            r->parsed = ++at;
            r->data = 1;
        }
    }
    /* 512 data bytes and the CRC, wholly stored. */
    if(r->bad || !r->data || have - at < 514u) {
        *result = r->bad ? KUI_SCI_STREAM_TOKEN :
            r->state == RUN_LIVE ? KUI_SCI_STREAM_PENDING : KUI_SCI_STREAM_OVERRUN;
        return NULL;
    }
    uint32_t crc = 0;
    for(unsigned i = 0; i < 512u; ++i) crc = crc16(crc, RUN_BYTE(r, at + i));
    if(crc != ((uint32_t)RUN_BYTE(r, at + 512u) << 8 | RUN_BYTE(r, at + 513u))) {
        r->bad = 1;
        ++s->stats.crc_errors;
        *result = KUI_SCI_STREAM_CRC;
        return NULL;
    }
    r->parsed = at + 514u;
    r->data = 0;
    *lba = r->lba++;
    ++s->stats.blocks;
    *result = KUI_SCI_STREAM_OK;
    return RUN_BLOCK(r, at);
}
/* Whether a run holds the card (armed, or ended and not yet stopped). */
bool kui_sci_run_held(void) { return run_state.state != RUN_IDLE; }
/* Whether the run's reception still takes bytes. */
bool kui_sci_run_live(void) { return run_state.state == RUN_LIVE; }
/* Stop the run wherever it is: its reception ended, the card stopped by the
 * next fetch (the stream is LOST). Unsorted bytes are dropped. */
enum kui_sci_stream_result kui_sci_run_stop(void) {
    struct kui_sci_run *r = &run_state;
    bool healthy = r->state != RUN_LIVE || run_finish(state_base(), r);
    r->state = RUN_IDLE;
    return healthy ? KUI_SCI_STREAM_OK : KUI_SCI_STREAM_RESET;
}
#endif
#else
/* -------------------------------------------------------- block reader ---- */

/* Clock 0xff until the card's byte is 0xff (idle) or is not (!idle): at most
 * the delivered reader's half second of bytes, and within the run's budget.
 * The byte, or -1. */
static int await(struct kui_loader_sd_stream *run, bool idle) {
    for(uint32_t n = READY_BYTES; n && run->budget; --n) {
        unsigned value = spend(run, 0xffu);
        if((value == 0xffu) == idle) return (int)value;
        if(port.fault) break; /* nothing more will be clocked */
    }
    return -1;
}
/* CMD12 into the stream and its busy time, within half a second of bytes
 * counted from the command's first byte, whatever the run had left. Only an
 * accepted stop followed by idle proves the card is ready for the next run. */
static enum kui_loader_sd_result stop(struct kui_loader_sd *card, struct kui_loader_sd_stream *run) {
    run->budget = READY_BYTES;
    unsigned r1 = command(card, run, CMD12, 0);
    if(r1 & WIRE_R1_PENDING) return KUI_LOADER_SD_TIMEOUT;
    int idle = await(run, true);
    return r1 ? KUI_LOADER_SD_COMMAND : idle < 0 ? KUI_LOADER_SD_TIMEOUT : KUI_LOADER_SD_OK;
}
/* Every issued CMD18 gets its CMD12 before the card is deselected. After a
 * failure the card keeps the command and response that failed, not the
 * stop's. */
static enum kui_loader_sd_result finish(struct kui_loader_sd *card,
    struct kui_loader_sd_stream *run, enum kui_loader_sd_result result) {
    unsigned failed_command = card->last_command, failed_response = card->last_response;
    enum kui_loader_sd_result stopped = stop(card, run);
    run->active = false;
    run->remaining = 0;
    if(stopped != KUI_LOADER_SD_OK) card->ready = false;
    if(result != KUI_LOADER_SD_OK) {
        card->last_command = (uint8_t)failed_command;
        card->last_response = (uint8_t)failed_response;
    } else result = stopped;
    select(false);
    (void)raw(0xffu);
    return result;
}
static enum kui_loader_sd_result start(struct kui_loader_sd *card,
    struct kui_loader_sd_stream *run, uint32_t lba, uint32_t count) {
    if(!card->ready) return KUI_LOADER_SD_NOT_READY;
    if((uint64_t)lba + count > card->blocks ||
       (!card->high_capacity && (uint64_t)lba + count > (UINT64_C(1) << 23)))
        return KUI_LOADER_SD_RANGE;
    run->budget = STREAM_BUDGET;
    run->remaining = count;
    run->next_lba = lba;
    card->last_command = 18u;
    card->last_response = 0xffu;
    select(true);
    if(await(run, true) < 0 || run->budget < 6u) {
        card->ready = false; /* no command sent, but idle is not established */
        run->remaining = 0;
        select(false);
        (void)raw(0xffu);
        return KUI_LOADER_SD_TIMEOUT;
    }
    run->active = true;
    unsigned r1 = command(card, run, CMD18, card->high_capacity ? lba : lba << 9);
    if(!r1) return KUI_LOADER_SD_OK;
    return finish(card, run, r1 & WIRE_R1_PENDING ? KUI_LOADER_SD_TIMEOUT : KUI_LOADER_SD_COMMAND);
}
/* The next block of the run: its token, 512 bytes and both CRC bytes. */
static enum kui_loader_sd_result data(struct kui_loader_sd *card,
    struct kui_loader_sd_stream *run, uint8_t *out, bool programmed) {
#if KUI_SCI4
    /* Until a token has said that this console's receiver delivers bytes as
     * sent, each token is waited for with the receiver asked to: 0xfe says
     * it does, 0x7f that it ignores the request. Every byte sent meanwhile
     * is 0xff (docs/sci4-spec.md 6.4, 7.4). */
    bool asking = !AS_SENT;
    if(asking) ask(SDIR);
    int value = await(run, false);
    if(asking) {
        ask(0);
        if(value == TOKEN_SENT) {
            AS_SENT = true;
            value = WIRE_TOKEN;
        }
    }
#else
    int value = await(run, false);
#endif
    if(value < 0) return KUI_LOADER_SD_TIMEOUT;
    if(value != WIRE_TOKEN) return KUI_LOADER_SD_TOKEN;
    if(run->budget < 514u) return KUI_LOADER_SD_TIMEOUT;
    run->budget -= 514u;
    uint32_t crc;
    if(!block512(out, &crc, programmed)) {
        card->ready = false;
        return KUI_LOADER_SD_TIMEOUT;
    }
    uint32_t sent = reverse(raw(0xffu)) << 8;
    sent |= reverse(raw(0xffu));
#if KUI_SCI4
    /* A failed check withdraws the answer: the next token is asked again. */
    if(crc != sent) AS_SENT = false;
#endif
    if(crc != sent) return KUI_LOADER_SD_CRC;
    return run->budget ? KUI_LOADER_SD_OK : KUI_LOADER_SD_TIMEOUT;
}
enum kui_loader_sd_result kui_loader_sd_stream_stop(struct kui_loader_sd *card,
    struct kui_loader_sd_stream *run) {
    if(!card || !run) return KUI_LOADER_SD_ARGUMENT;
    return run->active ? finish(card, run, KUI_LOADER_SD_OK) : KUI_LOADER_SD_OK;
}
/* One physical block for the image layer. Every run is one CMD18 stream of
 * up to 64 blocks, selected from its CMD18 to its CMD12, and stopped at its
 * last block, at a change of address, at an error or at the end of the
 * game's call. */
enum kui_loader_sd_result kui_retail_sd_read_run(struct kui_loader_sd *card,
    struct kui_loader_sd_stream *run, uint32_t lba, uint32_t available, uint8_t out[512]) {
    if(!card || !run || !out || !available) return KUI_LOADER_SD_ARGUMENT;
    enum kui_loader_sd_result result;
#if KUI_SCI3_RETRY
    for(unsigned attempt = 0;; ++attempt) {
#else
    {
#endif
        if(run->active && (run->next_lba != lba || available < run->remaining)) {
            result = kui_loader_sd_stream_stop(card, run);
            if(result != KUI_LOADER_SD_OK) return result;
        }
        if(!run->active) {
            result = start(card, run, lba, available > STREAM_MAX ? STREAM_MAX : available);
            if(result != KUI_LOADER_SD_OK) return result;
        }
        result = !card->ready ? KUI_LOADER_SD_NOT_READY :
#if KUI_SCI3_RETRY
            data(card, run, out, attempt >= 2u);
#else
            data(card, run, out, false);
#endif
        if(result == KUI_LOADER_SD_OK) {
            ++run->next_lba;
            if(--run->remaining) return result;
        }
        result = finish(card, run, result);
#if KUI_SCI3_RETRY
        /* A block that failed its check or its token is read again from a
         * fresh CMD18, at most three more times: once by capture, then twice
         * by programmed bytes. A card that is no longer ready ends the read
         * as before. */
        if((result != KUI_LOADER_SD_CRC && result != KUI_LOADER_SD_TOKEN) || !card->ready ||
           attempt >= 3u) return result;
#else
        return result;
#endif
    }
}
#endif
