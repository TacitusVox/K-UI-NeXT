/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_CAPTURE_RECEIPT_H
#define KUI_CAPTURE_RECEIPT_H
#include <stdbool.h>
#include <stdint.h>

/* Optional, RAM-only. The single capture worker binds this around one local
 * adapter call, clearing it even if setup fails before reaching the engine.
 * guarded requires an exact Verify. ready means a complete checkpoint was
 * admitted, not that the saved tracks have passed verification. */
struct kui_capture_receipt {
    uint8_t key[32];
    bool guarded,ready,cd; /* Actual disc profile, independent of the CD opt-in. */
};
void kui_capture_set_receipt(struct kui_capture_receipt *receipt);
#endif
