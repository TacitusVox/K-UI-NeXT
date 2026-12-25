/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_BOOTDISC_EXEC_H
#define KUI_BOOTDISC_EXEC_H
#include <stdint.h>

/* Replace this program with the checked image and start it at 0x8c010000.
 * Never returns. The caller has released all storage and has checked that
 * image is 4-byte aligned, above 0x8c010000, and that image, its end and
 * the destination's end lie at least 64 KiB below the stack. */
void kui_boot_exec(const void *image, uint32_t bytes) __attribute__((noreturn));
#endif
