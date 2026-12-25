/* SPDX-License-Identifier: GPL-3.0-only */
/* The hand-over, step for step as arch_exec_at() of the pinned KallistiOS
 * makes it (kernel/arch/dreamcast/kernel/exec.c), with the trampoline of
 * exec_asm.S in the place of the library's. Four differences: the copy on
 * the stack is entered through its uncached address; every changed cache
 * line is written to memory before the image is copied; the caches are
 * switched off after the copy, not before it; and the write-back of the
 * whole image is left out, because the copy reads it through the cache.
 * tests/test_boot_exec.py runs this function as linked on a model of the
 * cache. */
#include "exec.h"
#include <arch/arch.h>
#include <kos/irq.h>

void arch_shutdown(void);
extern uint32_t kui_boot_exec_template[],kui_boot_exec_template_loop[],
    kui_boot_exec_template_tail[],kui_boot_exec_template_values[],
    kui_boot_exec_template_end[];
extern uint32_t _arch_old_sr,_arch_old_vbr,_arch_old_stack,_arch_old_fpscr;

void kui_boot_exec(const void *image,uint32_t bytes) {
    const uintptr_t start=(uintptr_t)kui_boot_exec_template;
    const size_t count=((uintptr_t)kui_boot_exec_template_end-start)/4u;
    uint32_t buffer[count];
    uint32_t *values=&buffer[((uintptr_t)kui_boot_exec_template_values-start)/4u];

    irq_disable();
    for(size_t i=0;i<count;i++) buffer[i]=kui_boot_exec_template[i];
    values[0]=(uintptr_t)image;
    values[1]=0xac010000u;
    values[2]=(bytes+3u)/4u;
    values[3]=_arch_old_stack;
    values[4]=(uintptr_t)buffer+((uintptr_t)kui_boot_exec_template_loop-start);
    values[5]=((uintptr_t)buffer+((uintptr_t)kui_boot_exec_template_tail-start))|0x20000000u;

    /* The copy itself must be in memory before it is run uncached: each of
     * its cache lines is written back here. The instruction cache needs no
     * call: the copy is entered uncached, and the trampoline empties that
     * cache before it runs its loop from a cached address. */
    for(uintptr_t line=(uintptr_t)buffer&~(uintptr_t)31u;line<(uintptr_t)&buffer[count];line+=32u)
        __asm__ __volatile__("ocbwb @%0" : : "r"(line) : "memory");

    arch_shutdown();

    __asm__ __volatile__("ldc   %0,sr\n" : : "z"(_arch_old_sr) : "memory");
    __asm__ __volatile__("ldc   %0,vbr\n" : : "z"(_arch_old_vbr) : "memory");
    __asm__ __volatile__("lds   %0,fpscr\n" : : "z"(_arch_old_fpscr) : "memory");

    ((void (*)(void))((uintptr_t)buffer|0x20000000u))();
    __builtin_unreachable();
}

/* Until the new loader is in, the shared loader's call comes here. */
void __wrap_arch_exec(const void *image,uint32_t bytes) {
    kui_boot_exec(image,bytes);
}
