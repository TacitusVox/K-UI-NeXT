/* SPDX-License-Identifier: GPL-3.0-only */
/* Runs where the menu's module reads it to, in the emulator's file buffer. */
OUTPUT_FORMAT("elf32-shl")
OUTPUT_ARCH(sh)
ENTRY(_genesis_module)
PHDRS { image PT_LOAD FLAGS(7); }
SECTIONS {
    . = 0x8cc00000;
    .module : { KEEP(*(.module)) } :image
    ASSERT(. == 0x8cc02000, "the module's prefix has changed size")
    .text : { *(.text .text.*) } :image
    .rodata : { KEEP(*(.rodata.genesis_records)) *(.rodata .rodata.*) . = ALIGN(4); } :image
    .data : { *(.data .data.*) . = ALIGN(4); } :image
    __genesis_image_end = .;
    __genesis_blob_bytes = . - 0x8cc02000;
    .bss (NOLOAD) : {
        . = ALIGN(32); __genesis_bss = .;
        *(.bss .bss.* COMMON) . = ALIGN(4);
        __genesis_bss_end = .;
    } :image
    . = ALIGN(8);
    __genesis_module_stack = 0x8ce00000;
    ASSERT(__genesis_image_end <= 0x8cd00000, "the module exceeds 1 MiB")
    ASSERT(__genesis_bss_end <= 0x8cdf0000, "the module's memory reaches its stack")
    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
