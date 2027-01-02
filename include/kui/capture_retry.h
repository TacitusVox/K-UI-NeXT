/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_CAPTURE_RETRY_H
#define KUI_CAPTURE_RETRY_H
#include <stdbool.h>

#define KUI_CAPTURE_RETRIES 10u
#define KUI_CAPTURE_RETRY_PAUSE_MS 250u
/* Extra attempts after the one drive restart an unreadable sector gets. */
#define KUI_CAPTURE_RESTART_RETRIES 3u

/* The index is the on-disk settings code. Zero means use the default.
 * Keep the order stable when adding choices. */
static const unsigned char kui_capture_retries[] = {0, 1, 5, 10, 20, 50};
#define KUI_CAPTURE_RETRY_COUNT (sizeof(kui_capture_retries) / sizeof(kui_capture_retries[0]))

static inline unsigned kui_capture_retry_code(unsigned limit) {
    for(unsigned i=0;i<KUI_CAPTURE_RETRY_COUNT;++i)
        if(kui_capture_retries[i]==limit) return i;
    return KUI_CAPTURE_RETRY_COUNT;
}
static inline bool kui_capture_retry_limit_valid(unsigned limit) {
    return kui_capture_retry_code(limit)<KUI_CAPTURE_RETRY_COUNT;
}
#endif
