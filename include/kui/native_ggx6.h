/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_NATIVE_GGX6_H
#define KUI_NATIVE_GGX6_H
#if defined(KUI_NATIVE_GGX6) && KUI_NATIVE_GGX6
#include "kui/vmu_native_discovery.h"
#include <string.h>

/* Guilty Gear X (Japan, T-2402M V2.000) registers six controller lists, not
 * twelve (docs/cdda-unknown-sound-driver-study.md 2.1). The constructor's
 * count sizes each TX bank, so the six are admitted only on this program.
 * KUI_NATIVE_GGX6 names the programs: 1 that one, 2 its sample disc (Japan,
 * 6107937 V1.001), which has the same six at its own addresses, 3 both. */
#define KUI_GGX6_BYTES 1480640u
#define KUI_GGX6_SHA256 {\
    0xbf,0xd8,0x00,0xe9,0x13,0xe3,0x94,0x0a,0x2d,0x82,0x78,0xd9,0xe6,0xe4,0x62,0x4a,\
    0x4f,0xb5,0x8e,0x4a,0x00,0x3a,0x7e,0xef,0x66,0x5e,0xe9,0xa2,0xa7,0xfc,0x8d,0xc5 }
#define KUI_GGX6_SAMPLE_BYTES 1419392u
#define KUI_GGX6_SAMPLE_SHA256 {\
    0xb9,0x12,0x6b,0x5f,0x9a,0x6e,0x90,0x6b,0x11,0xeb,0x1c,0x2e,0x64,0x4d,0x43,0x6c,\
    0x5b,0x44,0xc3,0x23,0x00,0x7b,0x75,0x8e,0x06,0x71,0x12,0x26,0x4b,0x8f,0xbb,0x70 }
/* The full game's fact or the sample's, for a program that is one of them. */
#if KUI_NATIVE_GGX6==1
#define KUI_GGX6_FACT(d,full,sample) (full)
#elif KUI_NATIVE_GGX6==2
#define KUI_GGX6_FACT(d,full,sample) (sample)
#else
#define KUI_GGX6_FACT(d,full,sample) ((d)->image_bytes==KUI_GGX6_BYTES?(full):(sample))
#endif
static inline bool kui_native_ggx6_image(const struct kui_vmu_native_discovery *d) {
#if KUI_NATIVE_GGX6!=2
    static const uint8_t sha[32]=KUI_GGX6_SHA256;
#endif
#if KUI_NATIVE_GGX6!=1
    static const uint8_t sample[32]=KUI_GGX6_SAMPLE_SHA256;
#endif
    return KUI_GGX6_FACT(d,d->image_bytes==KUI_GGX6_BYTES,d->image_bytes==KUI_GGX6_SAMPLE_BYTES) &&
        d->load_address==0x8c010000u && d->family==KUI_VMU_NATIVE_FAMILY_UNIFORM_V1 &&
        !memcmp(d->image_sha256,KUI_GGX6_FACT(d,sha,sample),32u);
}
#endif
#endif
