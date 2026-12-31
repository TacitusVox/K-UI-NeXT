/* SPDX-License-Identifier: GPL-3.0-only */
OUTPUT_FORMAT("elf32-shl")
OUTPUT_ARCH(sh)
ENTRY(_qsk_entry)
SECTIONS {
    __qsk_base = DEFINED(_kui_quartz_music) ? 0x8cfba000 : 0x8cfc0000;
    . = __qsk_base;
    .entry : { KEEP(*(.entry)) }
    .text : { *(.text .text.*) *(.rodata .rodata.*) }
    ASSERT(_qsk_entry == __qsk_base, "Quartz misplaced entry")
    ASSERT(. <= __qsk_base + 0x2000, "Quartz exceeds private code area")
    .forbidden : { *(.data .data.* .bss .bss.* COMMON .got .got.*) }
    ASSERT(SIZEOF(.forbidden)==0, "Quartz cannot have mutable static data")
    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
