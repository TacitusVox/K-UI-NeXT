/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_SCI2_CHECK_H
#define KUI_SCI2_CHECK_H

#include <stdbool.h>
#include <stdint.h>

#define KUI_SCI2_CHECK_SECTORS 64u
struct kui_sci2_check {
    bool passed,stopped,halted,exfat,partitioned;
    uint32_t sectors,start,count,crc;
    const char *message;
};

#if KUI_SCI2_STORAGE_GUI
/* Pin a failed diagnostic comparison until power-off. */
void kui_sci2_halt(const char *reason);
#endif

/* Diagnostic only. No file writes or deferred authorization. The single
 * storage worker must release any existing session before calling. */
bool kui_sci2_check_card(struct kui_sci2_check *out);

#endif
