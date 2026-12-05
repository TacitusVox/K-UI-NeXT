/* SPDX-License-Identifier: GPL-3.0-only */
/* Test 103 (PAGE): src/loader/native_readahead_aux.ld with one page for code
 * in front of the header, in a segment of its own. Every other line is that
 * script's, and tests/test_toy_cdda_page_layout.py holds this one to it. It
 * is a script of its own because a named segment is written even with
 * nothing in it, and the fix-up tool refuses an empty load: the other
 * readers' script and the tool stay as they are. */
OUTPUT_FORMAT("elf32-shl")
OUTPUT_ARCH(sh)
ENTRY(_kui_native_readahead_aux_visit)
PHDRS {
    front PT_LOAD FLAGS(5);
    exports PT_LOAD FLAGS(4);
    context PT_LOAD FLAGS(6);
    code PT_LOAD FLAGS(7);
}
SECTIONS {
    PROVIDE(__native_ra_extra_code = 0);
    PROVIDE(__native_ra_stack_bytes = 0x1000);
    ASSERT(__native_ra_extra_code == 0 || __native_ra_extra_code == 0x1000 ||
           __native_ra_extra_code == 0x3000 ||
           (__native_ra_extra_code == 0x3900 && __native_ra_stack_bytes == 0x700),
           "Read-ahead auxiliary code extension must be one page, or three for the Toy wire stream")
    ASSERT(__native_ra_stack_bytes == 0x1000 ||
           (__native_ra_stack_bytes == 0x700 && __native_ra_extra_code == 0x3900),
           "The private stack is 4 KiB, or 1,792 bytes below Test 84's code at the same top")
    __native_ra_front_bytes = 0x1000;
    ASSERT(__native_ra_extra_code == 0x3900 && __native_ra_stack_bytes == 0x700,
           "The front page lies in front of Test 84's layout only")
    . = 0x8c421000 - __native_ra_front_bytes;
    .front : { KEEP(*(.native_ra_front)) *(.native_ra_front_code) } :front
    ASSERT(SIZEOF(.front) > 0 && . <= 0x8c421000,
           "The front page holds its code and ends before the header")
    ASSERT(_kui_toy_cdda_page_probe == ADDR(.front),
           "The probe is the front page's first code")
    . = 0x8c421000;
    .exports : { KEEP(*(.native_ra_exports)) } :exports
    ASSERT(SIZEOF(.exports)==64,"Read-ahead exports must be64bytes")
    . = 0xac421040;
    .context : AT(ADDR(.context)-0x20000000) {
        KEEP(*(.data.native_ra_context))
        *(.data .data.*)
    } :context
    .bss (NOLOAD) : AT(ADDR(.bss)-0x20000000) {
        *(.bss .bss.* COMMON)
    } :context
    ASSERT(.<=0xac422000,"Read-ahead context exceeds its owned page")
    . = 0x8c422000;
    .text : { *(.text .text.*) } :code
    .rodata : { *(.rodata .rodata.*) } :code
    .image_align : { BYTE(0) . = ALIGN(32); } :code
    __native_ra_image_end = .;
    ASSERT(.<=0x8c424000+__native_ra_extra_code,"Read-ahead code exceeds its owned span")
    . = 0x8c424000+__native_ra_extra_code;
    .stack (NOLOAD) : {
        __native_ra_stack_bottom = .+0x20000000;
        . += __native_ra_stack_bytes;
        __native_ra_stack_top = .+0x20000000;
    } :code
    __native_ra_memory_end = .+0x20000000;
    ASSERT(__native_ra_memory_end==0xac424000+__native_ra_extra_code+__native_ra_stack_bytes,"Read-ahead auxiliary span changed")
    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
