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
#if KUI_SCI2_RIPPER
/* Ripper only, on its open writable session, until the close. An accepted
 * data block may keep the card busy for about 5 s, as artwork saves allow. */
bool kui_sci2_capture_wait(void);
#endif
bool kui_sci2_close(void);
bool kui_sci2_active(void);
/* The open or last session installed the writer. For host checks. */
bool kui_sci2_writable(void);
enum kui_sci2_volume_mode {
    KUI_VOLUME_LOCAL, KUI_VOLUME_MEDIA, KUI_VOLUME_FTP, KUI_VOLUME_SCAN_REPORT, KUI_VOLUME_TEST_RESULT,
    KUI_VOLUME_BENCHMARK, KUI_VOLUME_CHECK, KUI_VOLUME_CAPTURE, KUI_VOLUME_BOUNDED
};
/* Unlike storage_blocked(), this excludes a healthy held session. */
bool kui_sci2_storage_faulted(void);
#if KUI_SCI2_STORAGE_GUI
/* Only the SD runtime links the RAM music worker. Full-width reads and
 * KOS stream polling take turns. No masking across a filesystem request. */
bool kui_music_rx_begin(void);
void kui_music_rx_end(void);
void kui_music_capture_begin(void);
void kui_music_capture_end(bool halted);
/* Consume a connected unmounted SCI card. A measured session must
 * close and hand back successfully before opening its result session. */
bool kui_sci2_local_open(bool writable,enum kui_sci2_volume_mode mode);
bool kui_sci2_local_finish(void);
struct kui_storage_errors;
struct kui_vmu_sd_identity;
/* Worker-only read-only diagnostic. Caller has already released the bus
 * and unmounted any prior volume. Success publishes a fresh independent
 * identity and a protected block view until kui_sci2_close(). No gate pin
 * is consumed or granted. Failure leaves out untouched. */
bool kui_sci2_discover(struct kui_vmu_sd_identity *out);
bool kui_sci2_card_identity(struct kui_vmu_sd_identity *out);
#if KUI_SCI2_NATIVE_GUI
/* VMU Manager arms this before mounting a native writable session. */
void kui_sci2_guard_vmu_writes(void);
#endif
bool kui_sci2_media_session(bool writable,uint64_t expected_blocks);
void kui_sci2_storage_errors(struct kui_storage_errors *out);
#endif
/* Synchronous worker only. Clear before the calling FatFs buffer expires. */
void kui_sci2_schedule(void (*step)(void *, uint32_t), void *arg);
/* A quarantined bus and DMA buffers stay reserved until hardware reset. */
bool kui_sci2_quarantined(void);

#endif
