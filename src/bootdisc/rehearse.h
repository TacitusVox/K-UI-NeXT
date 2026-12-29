/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_BOOTDISC_REHEARSE_H
#define KUI_BOOTDISC_REHEARSE_H
#include <stdint.h>
#ifndef KUI_BOOT5_TOOLS
#define KUI_BOOT5_TOOLS 0
#endif
/* Disc version 4's hand-over. Never returns. */
void kui_boot_rehearse_exec(const void *image, uint32_t bytes) __attribute__((noreturn));
#endif
