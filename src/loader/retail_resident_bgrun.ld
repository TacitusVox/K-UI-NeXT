/* SPDX-License-Identifier: GPL-3.0-only */
/* The run reader's test resident (docs/background-run-spec.md 5): as
 * retail_resident_async_low.ld, with the reader's region placed right after
 * the data, and the launch-only adoption code in its two receive areas,
 * which nothing reads or writes before the first SCI reception:
 *   region+0x000  vector100      zero in the image (the stage publishes it)
 *   region+0x020  area0          .bgrun_cold_a, at most 0x220 bytes
 *   region+0x240  engine, vector400, shared, vector600: zero in the image
 *   region+0x540  area1          .bgrun_cold_b, at most 0x220 bytes
 * The image ends inside area1; the BSS begins there, so the rest of the
 * region and every other BSS object is cleared by _start as before. */
OUTPUT_FORMAT("elf32-shl")
OUTPUT_ARCH(sh)
ENTRY(_start)
PHDRS { resident PT_LOAD FLAGS(7); }
SECTIONS
{
    . = 0x8c004000;
    .entry : { KEEP(*(.entry)) } :resident
    .text : { *(.text .text.*) } :resident
    .rodata : { *(.rodata .rodata.*) . = ALIGN(4); } :resident
    .data : { *(.data .data.*) } :resident
    . = ALIGN(32);
    __bgrun_region_begin = .;
    _standalone_reader_region = ABSOLUTE(.);
    .bgrun_cold : {
        . = 0x20;
        __bgrun_cold_a = .;
        KEEP(*(.bgrun_cold_a))
        __bgrun_cold_a_end = .;
        . = 0x540;
        __bgrun_cold_b = .;
        KEEP(*(.bgrun_cold_b))
        . = ALIGN(4);
        __bgrun_cold_b_end = .;
    } :resident
    __retail_resident_binary_end = .;
    .bss (NOLOAD) : {
        __retail_resident_bss_begin = .;
        . += 0x760 - SIZEOF(.bgrun_cold);
        *(.bss .bss.* COMMON)
        . = ALIGN(4);
        __retail_resident_bss_end = .;
    } :resident
    /* tools/native_standalone_symbols.py reads the region's size here. */
    __bgrun_region_bytes = 0x760;
    __retail_hook_stack_bottom = (DEFINED(__kui_native_standalone_map_slots) || DEFINED(__kui_native_gd_wave_dma)) ? 0x8c007ea0 : 0x8c007ba0;
    __retail_hook_stack = __retail_hook_stack_bottom + 352;
    ASSERT(__retail_hook_stack <= 0x8c008000, "private stack overlaps IP.BIN")
    ASSERT(_start == 0x8c004000, "resident entry moved")
    ASSERT(__bgrun_cold_a_end - __bgrun_cold_a <= 0x220,
           "cold adoption, first half, overflows area0")
    ASSERT(__bgrun_cold_b_end - __bgrun_cold_b <= 0x220,
           "cold adoption, second half, overflows area1")
    ASSERT(__bgrun_cold_b - __bgrun_region_begin == 0x540, "area1 moved")
    ASSERT(__bgrun_cold_b_end > __bgrun_cold_b, "no second half: the image would end before area1")
    ASSERT(_kui_retail_resident_init >= __bgrun_cold_a &&
           _kui_retail_resident_init < __bgrun_cold_a_end,
           "cold adoption escaped area0")
    ASSERT(__retail_resident_bss_end <= __retail_hook_stack_bottom,
           "retail resident overlaps its guarded service stack")
    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
