/* SPDX-License-Identifier: GPL-3.0-only */
/* The 32 KiB that the emulator's heap is asked to leave, just below its
 * file buffer (include/kui/smash_genesis.h). */
OUTPUT_FORMAT("elf32-shl")
OUTPUT_ARCH(sh)
ENTRY(_genesis_header)
PHDRS { image PT_LOAD FLAGS(7); }
SECTIONS {
    . = 0x8cbf8000;
    .header : { KEEP(*(.header)) } :image
    .text : { *(.text .text.*) } :image
    .rodata : { *(.rodata .rodata.*) . = ALIGN(4); } :image
    .data : { *(.data .data.*) . = ALIGN(4); } :image
    .bss (NOLOAD) : {
        . = ALIGN(32); *(.bss .bss.* COMMON) . = ALIGN(8);
        . += 1024;
        __genesis_stack = .;
    } :image
    ASSERT(_genesis_header == 0x8cbf8000, "the companion's header must come first")
    ASSERT(__genesis_stack <= 0x8cc00000, "the companion exceeds its 32 KiB")
    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
