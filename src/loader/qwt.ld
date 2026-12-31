/* SPDX-License-Identifier: GPL-3.0-only */
OUTPUT_FORMAT("elf32-shl")
OUTPUT_ARCH(sh)
ENTRY(_qwt_entry)
SECTIONS {
    . = 0x8cf90400;
    .entry : { KEEP(*(.entry)) }
    .text : { *(.text .text.*) *(.rodata .rodata.*) }
    ASSERT(_qwt_entry == 0x8cf90400, "QWT2 misplaced entry")
    ASSERT(. <= 0x8cf90c00, "QWT2 overlaps SCI3 check tables")
    .forbidden : { *(.data .data.* .bss .bss.* COMMON .got .got.*) }
    ASSERT(SIZEOF(.forbidden)==0, "QWT2 cannot have mutable static data")
    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
