/* SPDX-License-Identifier: GPL-3.0-only */
/* K-UI's package format: an executable at 8c010000. Nothing enters it there. */
OUTPUT_FORMAT("elf32-shl")
OUTPUT_ARCH(sh)
ENTRY(_start)
PHDRS { image PT_LOAD FLAGS(5); }
SECTIONS { .text 0x8c010000 : { *(.text) } :image /DISCARD/ : { *(*) } }
