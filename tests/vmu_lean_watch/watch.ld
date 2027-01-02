/* SPDX-License-Identifier: GPL-3.0-only */
/* In the BIOS disc driver's unused body. Data is linked uncached. */
OUTPUT_FORMAT("elf32-shl")
OUTPUT_ARCH(sh)
ENTRY(_watch_header)
SECTIONS {
    . = 0x8c002000;
    .text : { KEEP(*(.head)) *(.text .text.*) *(.rodata .rodata.*) . = ALIGN(4); }
    __watch_code_end = .;
    . = . + 0x20000000;
    .data : AT(ADDR(.data)-0x20000000) { *(.data .data.*) . = ALIGN(4); }
    .bss (NOLOAD) : { *(.bss .bss.* COMMON) . = ALIGN(8);
        __watch_stack_bottom = .; . += 0x300; __watch_stack_top = .; }
    __watch_end = .;
    ASSERT(. <= 0xac003b80,"the watch does not fit in the unused BIOS area")
    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
