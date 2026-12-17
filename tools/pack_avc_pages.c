/* SPDX-License-Identifier: GPL-3.0-only */
/* Host-only. Export the checked-in, independently testable packet tables
 * to the linker without copying host pointers or padding into the KAV. */
#include "avc_sources.h"
#include "avc_packets.h"
#include <stdio.h>
#include <string.h>

static int emit(const void *p, size_t size) {
    return !size || fwrite(p, 1, size, stdout) == size;
}

int main(void) {
    const uint32_t one = 1;
    if(*(const unsigned char *)&one != 1) return 1;
    for(unsigned i = 0; i < KUI_AVC_SOURCE_COUNT; ++i) {
        const struct kui_avc_clip *c = &kui_avc_clips[i];
        uint32_t url = strlen(kui_avc_urls[i]) + 1;
        uint32_t size = KUI_AVC_HEADER + c->avcc_bytes + c->asc_bytes +
                        c->video_bytes + c->audio_bytes + url;
        if(c->prefix_bytes != kui_avc_sources[i].prefix_bytes ||
           !emit(&size, 4) || !emit(c, KUI_AVC_FIELDS) || !emit(kui_avc_sources[i].sha256, 32) ||
           !emit(c->avcc, c->avcc_bytes) || !emit(c->asc, c->asc_bytes) ||
           !emit(c->video, c->video_bytes) || !emit(c->audio, c->audio_bytes) ||
           !emit(kui_avc_urls[i], url)) return 1;
    }
    return fflush(stdout) != 0;
}
