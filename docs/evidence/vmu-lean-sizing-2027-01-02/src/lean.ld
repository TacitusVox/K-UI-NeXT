/* SPDX-License-Identifier: GPL-3.0-only */
/* Sizing only. Linked at the start of the BIOS disc driver's unused body. */
OUTPUT_FORMAT("elf32-shl")
OUTPUT_ARCH(sh)
ENTRY(_lean_before)
SECTIONS {
    . = 0x8c0010fc;
    .text : { KEEP(*(.lean_exports)) *(.text .text.*) }
    .rodata : { *(.rodata .rodata.*) }
    .data : { *(.data .data.*) }
    .bss : { *(.bss .bss.* COMMON) . = ALIGN(4); }
    __lean_end = .;
    .stack (NOLOAD) : { . = ALIGN(8); . += DEFINED(__lean_stack) ? __lean_stack : 0; }
    __lean_stack_top = .;
    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
