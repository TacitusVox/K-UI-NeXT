/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_AVC_MODULE_H
#define KUI_AVC_MODULE_H
#include "api.h"

/* Instantiated once per clip. No references survive the call. */
struct kui_avc_host {
    struct kui_avc_io io;
    struct kui_avc_clip clip;
    void *(*allocate)(uint32_t bytes);
    void (*release)(void *ptr);
    uint32_t limit, peak, exhausted;
};
typedef int (*kui_avc_entry)(struct kui_avc_host *host, unsigned index);
#endif
