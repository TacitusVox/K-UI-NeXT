/* SPDX-License-Identifier: GPL-3.0-only */
OUTPUT_FORMAT("elf32-shl")
OUTPUT_ARCH(sh)
ENTRY(_qsk_entry)
SECTIONS {
    . = 0x8cfc1c00;
    .entry : { KEEP(*(.entry)) }
    .text : { *(.text .text.*) *(.rodata .rodata.*) }
    ASSERT(_qsk_entry == 0x8cfc1c00, "QVU4 misplaced entry")
    ASSERT(. <= 0x8cfc3c00, "QVU4 exceeds private code area")
    .forbidden : { *(.data .data.* .bss .bss.* COMMON .got .got.*) }
    ASSERT(SIZEOF(.forbidden)==0, "QVU4 cannot have mutable static data")
    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
