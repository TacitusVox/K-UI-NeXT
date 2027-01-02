/* SPDX-License-Identifier: GPL-3.0-only */
/* The menu's music, in the last 16 KiB of memory (docs/smash-menu-music-spec.md).
 * The stage clears all of it, then copies the image. */
OUTPUT_FORMAT("elf32-shl")
OUTPUT_ARCH(sh)
ENTRY(_kui_smash_menu_music)
PHDRS { image PT_LOAD FLAGS(7); }
SECTIONS {
    . = 0x8cffc000;
    .config : { KEEP(*(.config)) } :image
    .text : { *(.text .text.*) } :image
    .rodata : { *(.rodata .rodata.*) . = ALIGN(4); } :image
    .data : { *(.data .data.*) . = ALIGN(4); } :image
    __smash_menu_music_end = .;
    .bss (NOLOAD) : { *(.bss .bss.* COMMON) . = ALIGN(4); } :image
    __smash_menu_music_bss_end = .;
    ASSERT(_kui_smash_menu_music == 0x8cffc000, "the music's record must come first")
    ASSERT(__smash_menu_music_bss_end <= 0x8d000000, "the music exceeds its 16 KiB")
    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
