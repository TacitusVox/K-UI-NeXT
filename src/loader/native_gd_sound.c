/* SPDX-License-Identifier: GPL-3.0-only */
/* docs/cdda-sound-memory-read-spec.md 4.2: the CD music reader's sound map.
 *
 * The stage publishes this map in the GD service's map pointer, once, in
 * place of the resident's (4.3). It decides only what is sound memory's:
 * - a write (access 1) to sound memory (area 00, 80 or A0, physical
 *   00800000..009FFFFF), which only write_out makes, with the piece's
 *   source as the first argument (4.1 (c)): checked again, then written by
 *   the CPU over the G2 bus, by the CD music output's rules
 *   (src/loader/toy_cdda_output.c): the interrupt mask at 15 for the whole
 *   copy (BL as found: the GD service runs with it set, 3.2), nothing while
 *   a G2 DMA channel is enabled or running, the G2 FIFO empty before each
 *   burst of at most eight writes and once at the end, 32-bit stores only,
 *   through P2, every wait bounded. It returns the source, onto which
 *   write_out then copies the source;
 * - a destination outside main RAM from a VALIDATE caller (access 0x40 plus
 *   the alignment, 4.1 (a)): a DMA read's (0x60, 32-byte aligned) or a PIO
 *   read's (0x42, 4-byte aligned) span in sound memory, a whole number of
 *   words, clear of the reader's own rings (3.3), is admitted; GETSCD
 *   (0x41) and everything else is refused (NULL: the REQUEST returns 0 and
 *   the dispatch stops, as before).
 * Every other call (access below 0x40, not a write to sound memory) jumps to
 * the resident's map with its four arguments unchanged: no frame, so RAM
 * reads and writes behave as before.
 *
 * A write that fails its check again, or a bus wait that runs out, stops on
 * the resident's low failure (the 0x100 page) with R8 = 0x534D0000 | reason
 * ("SM": 1 the check, 2 a G2 DMA channel stayed busy, 3 the FIFO did not
 * drain) and R9 = the address. */
#include <stdbool.h>
#include <stdint.h>
#include "kui/native_gd_sound.h"

#if !KUI_NATIVE_GD_SOUND_READ
#error "The sound map is built under KUI_NATIVE_GD_SOUND_READ"
#endif

typedef uint8_t *(*sound_chain)(void *, uint32_t, uint32_t, int);

#ifdef KUI_NATIVE_GD_SOUND_HOST_TEST
extern uint32_t kui_native_gd_sound_test_read(uint32_t address);
extern void kui_native_gd_sound_test_write(uint32_t address, uint32_t value);
extern uint32_t kui_native_gd_sound_test_sr(void);
extern void kui_native_gd_sound_test_set_sr(uint32_t value);
extern uint8_t *kui_native_gd_sound_test_resident(void *context, uint32_t address, uint32_t bytes, int access);
extern void kui_native_gd_sound_test_stop(uint32_t marker, uint32_t address) __attribute__((noreturn));
#define read32 kui_native_gd_sound_test_read
#define write32 kui_native_gd_sound_test_write
#define sr_read kui_native_gd_sound_test_sr
#define sr_write kui_native_gd_sound_test_set_sr
#define RESIDENT_MAP kui_native_gd_sound_test_resident
#define sound_stop kui_native_gd_sound_test_stop
#else
/* The linked resident's native_background_map and kui_vmu_observe_low_failure
 * (tools/gd_sound_symbols.py). Fixed low addresses: no relocation. */
#include "gd_sound_symbols.h"
static inline __attribute__((always_inline)) uint32_t read32(uint32_t address) {
    return *(volatile const uint32_t *)(uintptr_t)address;
}
static inline __attribute__((always_inline)) void write32(uint32_t address, uint32_t value) {
    *(volatile uint32_t *)(uintptr_t)address = value;
}
static inline __attribute__((always_inline)) uint32_t sr_read(void) {
    uint32_t value;
    __asm__ __volatile__("stc sr,%0" : "=r"(value) : : "memory");
    return value;
}
static inline __attribute__((always_inline)) void sr_write(uint32_t value) {
    __asm__ __volatile__("ldc %0,sr" : : "r"(value) : "memory", "t");
}
#define RESIDENT_MAP ((sound_chain)(uintptr_t)KUI_GD_SOUND_RESIDENT_MAP)
/* The stop: R8 and R9 take the marker and the address, then a jump (not a
 * call) to the low failure, which saves R8 to R14 and PR (the return into
 * the caller here) and ends on the 0x100 page. */
void kui_native_gd_sound_stop(uint32_t marker, uint32_t address) __attribute__((noreturn));
#define KUI_GD_SOUND_TEXT(x) #x
#define KUI_GD_SOUND_WORD(x) KUI_GD_SOUND_TEXT(x)
__asm__(
    "    .section .text.kui_native_gd_sound_stop,\"ax\",@progbits\n"
    "    .align 2\n"
    "    .global _kui_native_gd_sound_stop\n"
    "    .type _kui_native_gd_sound_stop,@function\n"
    "_kui_native_gd_sound_stop:\n"
    "    mov r4,r8\n"
    "    mov.l 1f,r0\n"
    "    jmp @r0\n"
    "    mov r5,r9\n"
    "    .align 2\n"
    "1:  .long " KUI_GD_SOUND_WORD(KUI_GD_SOUND_LOW_FAILURE) "\n"
    "    .size _kui_native_gd_sound_stop,.-_kui_native_gd_sound_stop\n"
    "    .previous\n");
#define sound_stop kui_native_gd_sound_stop
#endif

/* Area 00, 80 or A0, physical address in sound memory. */
static inline __attribute__((always_inline)) bool sound_form(uint32_t address) {
    const uint32_t top = address >> 29, physical = address & UINT32_C(0x1fffffff);
    return (top == 0u || top == 4u || top == 5u) &&
        physical - KUI_NATIVE_GD_SOUND_BEGIN < KUI_NATIVE_GD_SOUND_END - KUI_NATIVE_GD_SOUND_BEGIN;
}
/* [physical, physical + bytes) for a physical address in sound memory: not
 * empty, inside sound memory, and meeting neither refused span (3.3). */
static inline __attribute__((always_inline)) bool sound_span(uint32_t physical, uint32_t bytes) {
    if(!bytes || bytes > KUI_NATIVE_GD_SOUND_END - physical) return false;
    const uint32_t offset = physical - KUI_NATIVE_GD_SOUND_BEGIN, end = offset + bytes;
    return !(offset < KUI_NATIVE_GD_SOUND_REFUSED_A_END && KUI_NATIVE_GD_SOUND_REFUSED_A_BEGIN < end) &&
        !(offset < KUI_NATIVE_GD_SOUND_REFUSED_B_END && KUI_NATIVE_GD_SOUND_REFUSED_B_BEGIN < end);
}
/* No G2 DMA channel enabled (+0x14 bit 0) or running (+0x18 bit 0). */
static inline __attribute__((always_inline)) bool g2_dma_idle(void) {
    for(uint32_t channel = 0; channel < 4u; ++channel) {
        const uint32_t base = KUI_NATIVE_GD_SOUND_G2_DMA + 0x20u * channel;
        if((read32(base + 0x14u) | read32(base + 0x18u)) & 1u) return false;
    }
    return true;
}
/* The G2 FIFO empty within the output's poll limit. */
static inline __attribute__((always_inline)) bool fifo_empty(void) {
    for(uint32_t polls = 0; polls < KUI_NATIVE_GD_SOUND_POLL_LIMIT; ++polls)
        if(!(read32(KUI_NATIVE_GD_SOUND_FIFO) & KUI_NATIVE_GD_SOUND_FIFO_MASK)) return true;
    return false;
}

static uint8_t *__attribute__((noinline)) sound_validate(uint32_t address, uint32_t bytes, int access) {
    const uint32_t physical = address & UINT32_C(0x1fffffff);
    uint32_t align;
    if(!sound_form(address)) return 0;
    if(access == (int)KUI_NATIVE_GD_SOUND_DMA) align = 32u;
    else if(access == (int)KUI_NATIVE_GD_SOUND_PIO) align = 4u;
    else return 0; /* GETSCD, and any other code */
    if((bytes & 3u) || (physical & (align - 1u)) || !sound_span(physical, bytes)) return 0;
    /* Non-NULL: the service only tests it. */
    return (uint8_t *)(uintptr_t)(physical | UINT32_C(0xa0000000));
}

static uint8_t *__attribute__((noinline)) sound_write(void *context, uint32_t address, uint32_t bytes) {
    typedef uint32_t word __attribute__((__may_alias__));
    const uint8_t *source = context;
    const uint32_t physical = address & UINT32_C(0x1fffffff);
    if(!source || bytes < 4u || bytes > KUI_NATIVE_GD_SOUND_PIECE_MAX || (bytes & 3u) ||
       (address & 3u) || !sound_span(physical, bytes))
        sound_stop(KUI_NATIVE_GD_SOUND_STOP | KUI_NATIVE_GD_SOUND_RECHECK, address);
    const uint32_t sr = sr_read();
    sr_write(sr | 0xf0u);
    for(uint32_t polls = 0; !g2_dma_idle();)
        if(++polls >= KUI_NATIVE_GD_SOUND_POLL_LIMIT)
            sound_stop(KUI_NATIVE_GD_SOUND_STOP | KUI_NATIVE_GD_SOUND_DMA_BUSY, address);
    const uint32_t to = physical | UINT32_C(0xa0000000);
    for(uint32_t at = 0; at < bytes; at += 4u) {
        if(!(at & (KUI_NATIVE_GD_SOUND_BURST * 4u - 1u)) && !fifo_empty())
            sound_stop(KUI_NATIVE_GD_SOUND_STOP | KUI_NATIVE_GD_SOUND_FIFO_BUSY, address);
        uint32_t value;
        if((uintptr_t)source & 3u)
            value = (uint32_t)source[at] | (uint32_t)source[at + 1u] << 8 |
                (uint32_t)source[at + 2u] << 16 | (uint32_t)source[at + 3u] << 24;
        else
            value = *(const word *)(const void *)(source + at);
        write32(to + at, value);
    }
    if(!fifo_empty())
        sound_stop(KUI_NATIVE_GD_SOUND_STOP | KUI_NATIVE_GD_SOUND_FIFO_BUSY, address);
    sr_write(sr);
    return (uint8_t *)context;
}

uint8_t *kui_native_gd_sound_map(void *context, uint32_t address, uint32_t bytes, int access) {
    if(access < (int)KUI_RETAIL_MAP_SOUND_VALIDATE) {
        if(access != 1 || !sound_form(address)) return RESIDENT_MAP(context, address, bytes, access);
        return sound_write(context, address, bytes);
    }
    return sound_validate(address, bytes, access);
}
