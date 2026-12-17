/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_SCI2_SESSION_H
#define KUI_SCI2_SESSION_H

#include <stdbool.h>
#include <stdint.h>

/* The GUI drains its store queues before returning this lock. */
void kui_sci2_transfer_begin(void);
void kui_sci2_transfer_end(void);

/* One filesystem worker. The previous bus owner must be disconnected and
 * FatFs unmounted before open. The identity is pinned by the capture gate.
 * Success installs media operations. Unmount before the matching close.
 * A failed close invalidates the job even when the bus was released. */
bool kui_sci2_open(bool writable, bool stream, uint64_t expected_blocks);
#if KUI_SCI2_FTP
bool kui_sci2_ftp_session(uint64_t expected_blocks);
#endif
#if KUI_SCI2_NETWORK_GUI || KUI_SCI2_FTP
/* Worker-only scope on the guarded network volume. End returns true
 * if any accepted block became ready after the ordinary poll limit. */
bool kui_sci2_preview_wait(bool enable);
#endif
bool kui_sci2_close(void);
bool kui_sci2_active(void);
enum kui_sci2_volume_mode {
    KUI_VOLUME_LOCAL, KUI_VOLUME_MEDIA, KUI_VOLUME_FTP, KUI_VOLUME_SCAN_REPORT, KUI_VOLUME_TEST_RESULT
};
/* Unlike storage_blocked(), this excludes a healthy held session. */
bool kui_sci2_storage_faulted(void);
#if KUI_SCI2_STORAGE_GUI
/* Consume a connected unmounted SCI card. A measured session must
 * close and hand back successfully before opening its result session. */
bool kui_sci2_local_open(bool writable,enum kui_sci2_volume_mode mode);
bool kui_sci2_local_finish(void);
struct kui_storage_errors;
struct kui_vmu_sd_identity;
bool kui_sci2_card_identity(struct kui_vmu_sd_identity *out);
bool kui_sci2_media_session(bool writable,uint64_t expected_blocks);
void kui_sci2_storage_errors(struct kui_storage_errors *out);
#endif
/* Synchronous worker only. Clear before the calling FatFs buffer expires. */
void kui_sci2_schedule(void (*step)(void *, uint32_t), void *arg);
/* A quarantined bus and DMA buffers stay reserved until hardware reset. */
bool kui_sci2_quarantined(void);

#endif
