/* SPDX-License-Identifier: GPL-3.0-only */
OUTPUT_FORMAT("elf32-shl")
OUTPUT_ARCH(sh)
ENTRY(_qwt_entry)
SECTIONS {
    . = 0x8cfc1c00;
    .entry : { KEEP(*(.entry)) }
    .text : { *(.text .text.*) *(.rodata .rodata.*) }
    ASSERT(_qwt_entry == 0x8cfc1c00, "QWT3 misplaced entry")
    ASSERT(. <= 0x8cfc2800, "QWT3 overlaps QWT3 metadata")
    .forbidden : { *(.data .data.* .bss .bss.* COMMON .got .got.*) }
    ASSERT(SIZEOF(.forbidden)==0, "QWT3 cannot have mutable static data")
    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
