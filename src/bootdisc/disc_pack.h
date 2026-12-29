/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_BOOTDISC_DISC_PACK_H
#define KUI_BOOTDISC_DISC_PACK_H
/* The boot disc in the drive: its K-UI folder (KUIPAD1.BIN and KUIPAD2.BIN,
 * docs/boot-disc-plan.md 2.9) and its three program copies. Nothing about a
 * particular disc is built in: everything is asked of the disc. */
#include "pack.h"
#include "kui/probe.h"

struct kui_disc_place {
    uint32_t track;             /* the data track's first frame */
    uint32_t fad[2], bytes;     /* of the two folders */
};
/* Waits up to 10 s for the disc and finds its data track. NULL, or why not.
 * A drive still at work from an earlier call is stopped first. */
const char *kui_boot_disc_ready(struct kui_disc_place *place, kui_cancel_fn cancelled);
/* The end of the work that began with kui_boot_disc_ready(). */
void kui_boot_disc_stop(void);
/* After kui_boot_disc_ready(): the folder's list. The pack keeps `place`. */
const char *kui_boot_disc_pack(struct kui_disc_place *place, struct kui_pack *pack);
/* After kui_boot_disc_ready(): the three program copies against the table in
 * the disc's starter, with a log line each. The number of bad ones, or
 * UINT32_MAX when the table was not found. */
uint32_t kui_boot_disc_copies(const struct kui_disc_place *place, kui_log_fn log, kui_cancel_fn cancelled);
#endif
