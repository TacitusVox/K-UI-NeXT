/* SPDX-License-Identifier: GPL-3.0-only */
/* Virtua Cop 2's music, in the 32 KiB below the save helper's memory
 * (docs/smash-vc2-music-spec.md). Linked against that helper, whose hook,
 * loan and stack it uses. Code, constants and the bank by the cached
 * address; everything written besides, the stack included, by the uncached
 * one: what is set before Windows CE starts must not wait in a cache that it
 * throws away. */
OUTPUT_FORMAT("elf32-shl")
OUTPUT_ARCH(sh)
ENTRY(_kui_vc2_music_header)
PHDRS { image PT_LOAD FLAGS(7); work PT_LOAD FLAGS(6); }
SECTIONS {
    . = 0x8cfb8000;
    .header : { KEEP(*(.header)) } :image
    .boot : { KEEP(*(.boot)) } :image
    ASSERT(_kui_vc2_music_boot == 0x8cfb8020 && . <= 0x8cfb8200, "the boot must stand in the first block")
    .text : { *(.text .text.*) } :image
    .rodata : { *(.rodata .rodata.*) . = ALIGN(4); } :image
    .table : { KEEP(*(.table)) . = ALIGN(512); } :image
    __vc2_music_code_bytes = . - 0x8cfb8000;
    __vc2_music_table_offset = _kui_vc2_music_table - 0x8cfb8000;
    .unexpected_data : { *(.data .data.*) } :image
    ASSERT(SIZEOF(.unexpected_data) == 0, "the music has initialized mutable data")
    .cached (NOLOAD) : { . = ALIGN(32); *(.cached) . = ALIGN(32); } :work
    . += 0x20000000;
    .bss (NOLOAD) : {
        __vc2_music_bss = .;
        *(.bss .bss.* COMMON) . = ALIGN(4);
        __vc2_music_bss_end = .;
        . = ALIGN(8);
        . += 2048;
        __vc2_music_stack_top = .;
    } :work
    ASSERT(_kui_vc2_music_header == 0x8cfb8000, "the music's header must come first")
    ASSERT(__vc2_music_stack_top <= 0xacfc0000, "the music exceeds its 32 KiB")
    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
