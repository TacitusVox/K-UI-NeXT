/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_SCI2_GATE_H
#define KUI_SCI2_GATE_H

#include <stdbool.h>
#include <stdint.h>

/* Owned by the storage worker. Copy the result into the UI snapshot
 * before releasing that worker, including when logging to SD is unsafe. */
void kui_sci2_reset_failure(void);
void kui_sci2_note_failure(const char *reason);
const char *kui_sci2_failure(void);

struct kui_vmu_sd_identity;
const struct kui_vmu_sd_identity *kui_sci2_expected_card(void);
bool kui_sci2_legacy_open(uint64_t blocks);
bool kui_sci2_legacy_close(void);
bool kui_sci2_storage_blocked(void);
bool kui_sci2_capture_open(void);
/* Takes ownership of the connected original SCI device after unmount.
 * A failed handoff also releases it. Resume and Advanced CRC need writes. */
bool kui_sci2_saved_open(bool writable);
/* FTP consumes a connected, unmounted SCI device even on failure.
 * Successful sessions use the same close and restore as capture. */
bool kui_sci2_ftp_open(void);
bool kui_sci2_capture_close(void);

#endif
