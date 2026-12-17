/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_STORAGE_SESSION_H
#define KUI_STORAGE_SESSION_H

#include <stdbool.h>
#include <string.h>

/* Sole GUI filesystem worker. Zero initialize, set the normal transport
 * parameters before open, then mount normally. No mount or open files may
 * outlive close. Storage selection remains a physical transport, never a
 * driver number. Returned messages are borrowed until the next operation. */
struct kui_storage_session {
    bool connected, sci2, resume_music;
};

static inline bool kui_storage_session_stopped(const char *problem) {
    return problem && !strcmp(problem,"Stopped");
}

#if KUI_SCI2_STORAGE_GUI
#include "platform.h"
#include "sci2_session.h"
bool kui_storage_session_owned(void);
/* Never consume the launch reader's card or cached identity. */
static inline bool kui_storage_session_identity(struct kui_vmu_sd_identity *out) {
    return kui_sci2_active()?kui_sci2_card_identity(out):kui_sd_card_identity(out);
}
/* Keep sound running. Use bounded G2-safe receive windows from the very
 * first sector, including while menu music or preview audio is active. */
const char *kui_storage_session_open_media(struct kui_storage_session *s, bool writable);
/* Final scan log only. Stop ends downloads but retains completed findings. */
const char *kui_storage_session_open_report(struct kui_storage_session *s);
const char *kui_storage_session_open(struct kui_storage_session *s, bool writable);
#if KUI_SCI2_SPECIAL_GUI
/* Diagnostic comparison, protected throughout. On success the caller owns
 * a live session until close. CRC is published only for matching samples. */
const char *kui_storage_session_check(struct kui_storage_session *s,uint32_t *crc);
/* Only the current native owner may change phases. Close every file first.
 * A failed transition consumes the session. No caller may retry a write. */
const char *kui_storage_session_reopen(struct kui_storage_session *s,bool writable);
const char *kui_storage_session_reopen_bounded(struct kui_storage_session *s);
const char *kui_storage_session_reopen_report(struct kui_storage_session *s);
const char *kui_storage_session_retry_read(struct kui_storage_session *s,uint64_t before);
#endif
/* Benchmarks alone own a temporary pause, released with their card. */
const char *kui_storage_session_open_benchmark(struct kui_storage_session *s);
/* Finish measured I/O before recording a pass. Reopen SCI2 against
 * the same pinned card for the result and history, outside timing. */
const char *kui_storage_session_finish_test(struct kui_storage_session *s);
/* Also safe after failed open, mount failure, or a previous close. */
const char *kui_storage_session_close(struct kui_storage_session *s);

#else
#define kui_storage_session_identity kui_sd_vmu_profile_identity
/* Driver-free host fixtures and comparison builds keep the old connection.
 * Include after the platform adapter (or the fixture's equivalent). */
static inline const char *kui_storage_session_open(struct kui_storage_session *s, bool writable) {
    (void)writable;
    if(!kui_sd_connect()) return "SD card unavailable";
    s->connected=true;
    return NULL;
}
static inline const char *kui_storage_session_open_media(struct kui_storage_session *s, bool writable) {
    return kui_storage_session_open(s,writable);
}
static inline const char *kui_storage_session_finish_test(struct kui_storage_session *s) {
    (void)s;
    return NULL;
}
static inline const char *kui_storage_session_close(struct kui_storage_session *s) {
    if(!s->connected) return NULL;
    bool ok=f_mount(NULL,"0:",0)==FR_OK;
    kui_sd_disconnect();
    s->connected=false;
    return ok?NULL:"Cannot release SD filesystem";
}
#endif
#endif
