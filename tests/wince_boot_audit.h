/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef WINCE_BOOT_AUDIT_H
#define WINCE_BOOT_AUDIT_H
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
/* One run of the stage's admission code (tests/wince_boot_audit_stage.c). */
struct audit_stage {
    int (*read)(void *card, uint32_t lba, uint8_t out[512]);
    void *card;
    char stop[96];          /* the stop screen's text and detail */
    int standard_reader;    /* no handler table: the background reader is not used */
    uint32_t tracks, extents, exec_bytes, blocks_read, kernel[4];
    size_t map_bytes;       /* the decoded map's size here and in the audit must agree */
};
int audit_stage_run(const uint8_t *wire, struct audit_stage *stage);
#endif
