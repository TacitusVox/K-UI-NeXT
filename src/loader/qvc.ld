/* SPDX-License-Identifier: GPL-3.0-only */
OUTPUT_FORMAT("elf32-shl")
OUTPUT_ARCH(sh)
ENTRY(_qvc_entry)
SECTIONS {
    . = 0x8cf903c0;
    .entry : { KEEP(*(.entry)) }
    .text : { *(.text .text.*) *(.rodata .rodata.*) }
    ASSERT(. <= 0x8cf90c00, "QVC2 overlaps SCI3 check tables")
    .forbidden : { *(.data .data.* .bss .bss.* COMMON .got .got.*) }
    ASSERT(SIZEOF(.forbidden)==0, "QVC2 cannot have mutable static data")
    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
