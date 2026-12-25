/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_NATIVE_LAKE13_H
#define KUI_NATIVE_LAKE13_H
#if defined(KUI_NATIVE_LAKE13) && KUI_NATIVE_LAKE13
#include "kui/vmu_native_discovery.h"
#include <string.h>

/* The constructor's count sizes each TX bank. Admit the thirteenth pair
 * only on this immutable program. The wire digest binds the entire layout,
 * heap, startup and exit record, independently of this identity check. */
#define KUI_LAKE13_BYTES 1113092u
#define KUI_LAKE13_SHA256 {\
    0xb5,0x0f,0x17,0x40,0xcb,0x9d,0xb3,0xc2,0xbf,0x6d,0xd8,0xaf,0xc3,0x7e,0x9e,0xe3,\
    0x8a,0x9e,0x06,0xf9,0xa4,0xd2,0x29,0x7e,0x36,0x51,0x92,0xaf,0x27,0x62,0x6e,0x46 }
static inline bool kui_native_lake13_image(const struct kui_vmu_native_discovery *d) {
    static const uint8_t sha[32]=KUI_LAKE13_SHA256;
    return d->image_bytes==KUI_LAKE13_BYTES && d->load_address==0x8c010000u &&
        d->family==KUI_VMU_NATIVE_FAMILY_UNIFORM_V1 && !memcmp(d->image_sha256,sha,32u);
}
#endif
#endif
