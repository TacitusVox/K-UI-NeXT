/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_NATIVE_GGX6_H
#define KUI_NATIVE_GGX6_H
#if defined(KUI_NATIVE_GGX6) && KUI_NATIVE_GGX6
#include "kui/vmu_native_discovery.h"
#include <string.h>

/* Guilty Gear X (Japan, T-2402M V2.000) registers six controller lists, not
 * twelve (docs/cdda-unknown-sound-driver-study.md 2.1). The constructor's
 * count sizes each TX bank, so the six are admitted only on this program. */
#define KUI_GGX6_BYTES 1480640u
#define KUI_GGX6_SHA256 {\
    0xbf,0xd8,0x00,0xe9,0x13,0xe3,0x94,0x0a,0x2d,0x82,0x78,0xd9,0xe6,0xe4,0x62,0x4a,\
    0x4f,0xb5,0x8e,0x4a,0x00,0x3a,0x7e,0xef,0x66,0x5e,0xe9,0xa2,0xa7,0xfc,0x8d,0xc5 }
static inline bool kui_native_ggx6_image(const struct kui_vmu_native_discovery *d) {
    static const uint8_t sha[32]=KUI_GGX6_SHA256;
    return d->image_bytes==KUI_GGX6_BYTES && d->load_address==0x8c010000u &&
        d->family==KUI_VMU_NATIVE_FAMILY_UNIFORM_V1 && !memcmp(d->image_sha256,sha,32u);
}
#endif
#endif
