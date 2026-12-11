/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_RETAIL_LOADER_LAYOUT_H
#define KUI_RETAIL_LOADER_LAYOUT_H

/* Native-GD launch layout. A temporary high stage loads the owner's
 * IP and executable. The ordinary resident replaces the lower IP area before
 * entering owner bootstrap2 with explicitly initialized retail CPU state.
 * Firmware, IP metadata/TOC, upper bootstrap/VBR/stack and all normal game RAM
 * are outside that ordinary reservation; opt-in placement is described below.
 * This is not a universal SDK promise. */
#define KUI_RETAIL_PACKAGE_MAGIC "KUIRBT01"
#define KUI_RETAIL_PACKAGE_VERSION 1
#define KUI_RETAIL_HEADER_OFFSET 0x100
#define KUI_RETAIL_HEADER_BYTES 64
#define KUI_RETAIL_MAP_OFFSET 0x1000
#define KUI_RETAIL_MAP_BYTES 0x1000
#define KUI_RETAIL_STAGE_BLOB_OFFSET 0x2000
#define KUI_RETAIL_STAGE_ADDRESS 0x8ce00000
/* The Windows CE placement probe package: the same stage built with
 * KUI_RETAIL_CE and linked 64 KiB higher, leaving CE's 2 KiB boot prefix
 * destination (KUI_CE_LOAD_PREFIX_ADDRESS, 0x8ce01000) outside it. */
#define KUI_RETAIL_CE_PACKAGE_MAGIC "KUIRCE01"
#define KUI_RETAIL_CE_STAGE_ADDRESS 0x8ce10000
#define KUI_RETAIL_STAGE_MAX_BYTES 0x100000
#define KUI_RETAIL_STAGE_MEMORY_END 0x8cfe0000
#define KUI_RETAIL_STAGE_STACK 0x8cff0000
#define KUI_RETAIL_IP_ADDRESS 0x8c008000
#define KUI_RETAIL_IP_BYTES 0x8000
#define KUI_RETAIL_BOOT2_ADDRESS 0x8c00e000
#define KUI_RETAIL_BOOT_VBR 0x8c00f400
#define KUI_RETAIL_EXEC_ADDRESS 0x8c010000
/* Includes room for rounding the final sector without reaching the temporary
 * stage at 0x8ce00000. This bounds memory use, not a particular title's size. */
#define KUI_RETAIL_EXEC_MAX_BYTES 0xc00000
#define KUI_RETAIL_TRAMPOLINE_BYTES 128
/* Hardware-confirmed native firmware-area placement (normal retail build). Keep the complete code/data/stack
 * reservation below IP.BIN so ordinary owner startup frames can use the
 * lower IP area. The stage checks retained firmware vectors before copying.
 * Hardware confirmation covers the owner console and reported titles,
 * not every firmware or multidisc path. */
#ifndef KUI_RETAIL_LOW_RESIDENT
#define KUI_RETAIL_LOW_RESIDENT 0
#endif
#if KUI_RETAIL_LOW_RESIDENT != 0 && KUI_RETAIL_LOW_RESIDENT != 1
#error "KUI_RETAIL_LOW_RESIDENT must be 0 or 1"
#endif
#if KUI_RETAIL_LOW_RESIDENT && ((defined(KUI_RETAIL_SONIC_STACK_TEST) && KUI_RETAIL_SONIC_STACK_TEST) || (defined(KUI_RETAIL_STARTUP_TRACE) && KUI_RETAIL_STARTUP_TRACE))
#error "Low resident placement must run without owner RAM trace/stack patches"
#endif
#define KUI_RETAIL_LOW_RESIDENT_ADDRESS 0x8c004000
#define KUI_RETAIL_LOW_STANDARD_LIMIT 0x8c007800
#if KUI_TOY_SUITE_MODE == 41 || KUI_TOY_SUITE_MODE == 42 || KUI_TOY_SUITE_MODE == 43 || KUI_TOY_SUITE_MODE == 44 || KUI_TOY_SUITE_MODE == 45 || KUI_TOY_SUITE_MODE == 46 || KUI_TOY_SUITE_MODE == 47 || KUI_TOY_SUITE_MODE == 48 || KUI_TOY_SUITE_MODE == 49 || KUI_TOY_SUITE_MODE == 50 || KUI_TOY_SUITE_MODE == 51 || KUI_TOY_SUITE_MODE == 52 || KUI_TOY_SUITE_MODE == 53 || KUI_TOY_SUITE_MODE == 54 || KUI_TOY_SUITE_MODE == 55 || KUI_TOY_SUITE_MODE == 56 || KUI_TOY_SUITE_MODE == 57 || KUI_TOY_SUITE_MODE == 58 || KUI_TOY_SUITE_MODE == 59 || KUI_TOY_SUITE_MODE == 60 || KUI_TOY_SUITE_MODE == 61 || KUI_TOY_SUITE_MODE == 62 || KUI_TOY_SUITE_MODE == 64 || KUI_TOY_SUITE_MODE == 65 || KUI_TOY_SUITE_MODE == 66
/* The pipelined recovery code uses another 288 firmware-area bytes and
 * keeps the guarded service stack below IP.BIN. */
#define KUI_RETAIL_LOW_ASYNC_LIMIT 0x8c007e80
#define KUI_RETAIL_LOW_HOOK_STACK 0x8c007fe0
#elif KUI_TOY_SUITE_MODE == 40
/* The recovery window uses another 128 firmware-area bytes. The 352-byte
 * guarded stack still ends below IP.BIN at 0x8c008000. */
#define KUI_RETAIL_LOW_ASYNC_LIMIT 0x8c007d60
#define KUI_RETAIL_LOW_HOOK_STACK 0x8c007ec0
#elif KUI_TOY_SUITE_MODE == 37 || KUI_TOY_SUITE_MODE == 38 || KUI_TOY_SUITE_MODE == 39
/* Allow the checked retry code another 320 bytes in the existing firmware
 * area. Keep the 352-byte guarded stack and leave IP.BIN at 0x8c008000. */
#define KUI_RETAIL_LOW_ASYNC_LIMIT 0x8c007ce0
#define KUI_RETAIL_LOW_HOOK_STACK 0x8c007e40
#else
#define KUI_RETAIL_LOW_ASYNC_LIMIT 0x8c007ba0
#define KUI_RETAIL_LOW_HOOK_STACK 0x8c007d00
#endif
#if KUI_NATIVE_GD_PIO_STREAM
/* The native PIO bridge still reserves352 guarded stack bytes, entirely
 * below IP.BIN. Its extra code/state uses another640 bytes of the firmware
 * reservation; owner bootstrap, IP metadata and game RAM remain outside it. */
#undef KUI_RETAIL_LOW_ASYNC_LIMIT
#undef KUI_RETAIL_LOW_HOOK_STACK
#define KUI_RETAIL_LOW_ASYNC_LIMIT 0x8c007e20
#define KUI_RETAIL_LOW_HOOK_STACK 0x8c007f80
#endif
#if KUI_NATIVE_STANDALONE_MAP128
/* The no-lease demand reader fits its 128-slot map and its complete 352-byte
 * service stack below IP.BIN. The returned bootstrap frame is checked above
 * this interval. The game and the retained buffer each keep their own RAM. */
#undef KUI_RETAIL_LOW_ASYNC_LIMIT
#undef KUI_RETAIL_LOW_HOOK_STACK
#define KUI_RETAIL_LOW_ASYNC_LIMIT 0x8c007ea0
#define KUI_RETAIL_LOW_HOOK_STACK 0x8c008000
#endif
#if KUI_NATIVE_GD_VRAM_DMA
/* The bounded PVR payload path consumes the remaining128 firmware bytes.
 * The352-byte guarded stack ends at, and never includes, IP.BIN's start. */
#undef KUI_RETAIL_LOW_ASYNC_LIMIT
#undef KUI_RETAIL_LOW_HOOK_STACK
#define KUI_RETAIL_LOW_ASYNC_LIMIT 0x8c007ea0
#define KUI_RETAIL_LOW_HOOK_STACK 0x8c008000
#endif
#if defined(KUI_NATIVE_GD_WAVE_DMA) && KUI_NATIVE_GD_WAVE_DMA
/* The wave-memory writer does not fit the plain profile's 160 free bytes.
 * It takes the128-slot and VRAM profiles' placement: the352-byte guarded
 * stack ends at, and never includes, IP.BIN's start. */
#undef KUI_RETAIL_LOW_ASYNC_LIMIT
#undef KUI_RETAIL_LOW_HOOK_STACK
#define KUI_RETAIL_LOW_ASYNC_LIMIT 0x8c007ea0
#define KUI_RETAIL_LOW_HOOK_STACK 0x8c008000
#endif
#if KUI_RETAIL_MDK2_CDDA
#include "kui/mdk2_cdda_layout.h"
#undef KUI_RETAIL_LOW_STANDARD_LIMIT
#undef KUI_RETAIL_LOW_HOOK_STACK
#define KUI_RETAIL_LOW_STANDARD_LIMIT KUI_MDK2_CDDA_LOW_LIMIT
#define KUI_RETAIL_LOW_HOOK_STACK KUI_MDK2_CDDA_HOOK_STACK
#endif
#define KUI_RETAIL_LEGACY_RESIDENT_ADDRESS 0x8c008300
#define KUI_RETAIL_LEGACY_STANDARD_LIMIT 0x8c00bb00
#define KUI_RETAIL_LEGACY_ASYNC_LIMIT 0x8c00bea0
#define KUI_RETAIL_LEGACY_HOOK_STACK 0x8c00c000
#define KUI_RETAIL_RESIDENT_ADDRESS 0x8c008300
/* DOA2 T3601N V1.100 fills C000..F3FF with its startup stack marker.
 * Both resident state and the guarded service stack must stay below C000.
 * The native build checks the linked end and conservative .su stack sum. */
#define KUI_RETAIL_STANDARD_LIMIT 0x8c00bb00
/* The background SCI reader's resident (built with KUI_RETAIL_ASYNC) has its
 * worst-case stack proven from the compiler's call graph
 * (tools/check_retail_stack.py) instead of summing every frame, so its
 * guarded stack is 352 bytes and its image may extend to here. */
#define KUI_RETAIL_ASYNC_LIMIT 0x8c00bea0
/* The Windows CE boot test's reader (built with KUI_RETAIL_CE). CE enters
 * through bootstrap 2 at KUI_RETAIL_BOOT2_ADDRESS and never returns to the
 * IP's lower bootstrap area, so this reader may fill everything below C800
 * and keep a 2 KiB guarded stack above it, all below bootstrap 2. */
#define KUI_RETAIL_CE_LIMIT 0x8c00c800
#define KUI_RETAIL_CE_HOOK_STACK 0x8c00d000
/* The Windows CE background reader (KUI_RETAIL_CE and KUI_RETAIL_ASYNC).
 * Once booted, CE uses nothing below its kernel image at 0x8c010000 (its RAM
 * lies above that), so this reader may fill everything below D800 and keep a
 * 2 KiB guarded stack above it, ending where bootstrap 2 begins. */
/* Virtua Cop 2's CD music background reader (KUI_ARMADA_CE_STREAM_SMALL_STACK,
 * below) only: checked ahead of the chain, whose earlier profiles would
 * otherwise take precedence silently. */
#if KUI_ARMADA_CE_STREAM_SMALL_STACK && (!defined(KUI_RETAIL_CE) || !defined(KUI_RETAIL_ASYNC) || \
    !KUI_ARMADA_CE_STREAM || KUI_ARMADA_CE_CDDA_VMU || KUI_ARMADA_CE_VMU_WRITE_RUNTIME || \
    KUI_WCE_PROBE || KUI_RETAIL_CE_READAHEAD)
#error "The small-stack layout is a CD music module's background reader"
#endif
#if KUI_RETAIL_CE_READAHEAD
/* The generic module's read-ahead reader keeps a 1 KiB guarded stack, as
 * the writable VMU reader does, against a call-graph worst case checked by
 * tools/check_retail_loader_layout.py; the code takes the rest. */
#if !defined(KUI_RETAIL_CE) || KUI_ARMADA_CE_VMU_WRITE_RUNTIME || KUI_WCE_PROBE || KUI_ARMADA_CE_STREAM
#error "CE read-ahead is the generic Windows CE module's background reader"
#endif
#define KUI_RETAIL_CE_ASYNC_LIMIT 0x8c00dc00
#elif KUI_ARMADA_CE_VMU_WRITE_RUNTIME
/* The isolated writable CE profile omits its periodic framebuffer meter.
 * Retain a separately audited 1 KiB guarded stack below bootstrap2. Its
 * top never moves into the owner's bootstrap or retained boot VBR. */
#define KUI_RETAIL_CE_ASYNC_LIMIT 0x8c00dc00
#elif KUI_WCE_PROBE
/* The WinCE data probe's test reader (include/kui/wce_probe.h) keeps a
 * 576-byte guarded stack, against a call-graph worst case checked by
 * tools/check_retail_loader_layout.py, and uses the rest for its counters
 * and end-of-game writer. */
#define KUI_RETAIL_CE_ASYNC_LIMIT 0x8c00ddc0
#elif KUI_ARMADA_CE_STREAM_SMALL_STACK
/* A CD music module's background reader whose data needs more than D800
 * (Virtua Cop 2's, which also takes stream pieces into video memory) keeps
 * the 1 KiB guarded stack of the accepted Armada CD music and VMU reader
 * (retail_resident_ce_async_vmu_write.ld), against the call-graph worst case
 * checked by tools/check_retail_loader_layout.py. Its code and read-only data
 * still end below D800, where the stream controller checks the reader's entry
 * points and bus (armada_ce_stream_transport.c); the stage keeps D800 as the
 * bound of the image it installs. */
#define KUI_RETAIL_CE_ASYNC_LIMIT 0x8c00dc00
#else
#define KUI_RETAIL_CE_ASYNC_LIMIT 0x8c00d800
#endif
#define KUI_RETAIL_CE_ASYNC_HOOK_STACK 0x8c00e000
/* Four words in the CE readers' entry section the stage fills in: the
 * addresses of CE's pending-interrupt mask, interrupt ring head, reschedule
 * flag and interrupt handler table (retail_resident.S, kui_retail_ce_kernel). */
#define KUI_RETAIL_CE_KERNEL 0x8c008324
#define KUI_RETAIL_CE_KERNEL_WORDS 4
/* STREAM only: immutable entry word naming the checked SCI bus descriptor.
 * The stage attaches it after bootstrap/controller/pool checks pass. */
#define KUI_RETAIL_CE_STREAM_BUS 0x8c008334
/* The WinCE data probe's resident (never a STREAM build) has, in the same
 * place, the address of its seed (include/kui/wce_probe.h). */
#define KUI_RETAIL_CE_PROBE_SEED_ENTRY 0x8c008334
/* The read-ahead reader (never a probe or STREAM build): in the same place,
 * the address of its pool record (include/kui/ce_ram_pool.h). */
#define KUI_RETAIL_CE_POOL_ENTRY 0x8c008334
#if KUI_ARMADA_CE_CDDA_VMU
#define KUI_ARMADA_CE_CDDA_VMU_SPILL_P1 0x8cfc0000
#define KUI_ARMADA_CE_CDDA_VMU_SPILL_P2 0xacfc0000
#define KUI_ARMADA_CE_CDDA_VMU_SPILL_BYTES 2048
#endif
#if KUI_RETAIL_LOW_RESIDENT && !defined(KUI_RETAIL_CE)
#undef KUI_RETAIL_RESIDENT_ADDRESS
#undef KUI_RETAIL_STANDARD_LIMIT
#undef KUI_RETAIL_ASYNC_LIMIT
#define KUI_RETAIL_RESIDENT_ADDRESS KUI_RETAIL_LOW_RESIDENT_ADDRESS
#define KUI_RETAIL_STANDARD_LIMIT KUI_RETAIL_LOW_STANDARD_LIMIT
#define KUI_RETAIL_ASYNC_LIMIT KUI_RETAIL_LOW_ASYNC_LIMIT
#endif
#if defined(KUI_RETAIL_ASYNC) && defined(KUI_RETAIL_CE)
#define KUI_RETAIL_RESIDENT_LIMIT KUI_RETAIL_CE_ASYNC_LIMIT
#elif defined(KUI_RETAIL_ASYNC)
#define KUI_RETAIL_RESIDENT_LIMIT KUI_RETAIL_ASYNC_LIMIT
#elif defined(KUI_RETAIL_CE)
#define KUI_RETAIL_RESIDENT_LIMIT KUI_RETAIL_CE_LIMIT
#else
#define KUI_RETAIL_RESIDENT_LIMIT KUI_RETAIL_STANDARD_LIMIT
#endif
#define KUI_RETAIL_HOOK_STACK_BOTTOM KUI_RETAIL_RESIDENT_LIMIT
#ifndef KUI_RETAIL_CE
#if KUI_RETAIL_LOW_RESIDENT
#define KUI_RETAIL_HOOK_STACK KUI_RETAIL_LOW_HOOK_STACK
#else
#define KUI_RETAIL_HOOK_STACK 0x8c00c000
#endif
#elif defined(KUI_RETAIL_ASYNC)
#define KUI_RETAIL_HOOK_STACK KUI_RETAIL_CE_ASYNC_HOOK_STACK
#else
#define KUI_RETAIL_HOOK_STACK KUI_RETAIL_CE_HOOK_STACK
#endif
#define KUI_RETAIL_RAM_END 0x8d000000

#endif
