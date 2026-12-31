/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_QVU_APPLY_H
#define KUI_QVU_APPLY_H
#include <stdint.h>

/* Caller owns two disjoint buffers until the result is handled.
 * Entry requires independently verified original DLL identity and layout.
 * Use file offsets in original PE bytes, before relocation or publication.
 * Only QVU_APPLIED permits publishing the modified image. */
struct qvu_binding;
struct qvu_backup { uint8_t data[3072]; };
enum qvu_result {
    QVU_REJECTED = 0,    /* No writes to window. No assertion about its contents. */
    QVU_APPLIED = 1,     /* Verified patched bytes and all postimage guards. */
    QVU_RESTORED = 2,    /* Restored snapshot and verified original guards. */
    QVU_DISCARD = 3      /* Restore failed verification. Invalidate transfer. */
};
enum qvu_result qvu_apply(volatile uint8_t *window, uint32_t file_offset,
                          uint32_t bytes, volatile struct qvu_backup *undo, volatile const struct qvu_binding *plan);
#endif
