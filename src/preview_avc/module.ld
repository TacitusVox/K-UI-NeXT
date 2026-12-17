/* SPDX-License-Identifier: GPL-3.0-only */
OUTPUT_FORMAT("elf32-shl")
OUTPUT_ARCH(sh)
ENTRY(_kui_avc_run)
SECTIONS {
    . = base;
    .text : { KEEP(*(.text.entry)) *(.text .text.*) }
    .rodata : { *(.rodata .rodata.*) }
    .data : { *(.data .data.* .sdata .sdata.*) . = ALIGN(32); }
    end_data = .;
    .bss (NOLOAD) : { *(.bss .bss.* .sbss .sbss.* COMMON) . = ALIGN(32); }
    end_module = .;
    /DISCARD/ : { *(.comment .note* .debug* .eh_frame .eh_frame.*) }
}
