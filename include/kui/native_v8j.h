/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_NATIVE_V8J_H
#define KUI_NATIVE_V8J_H
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
/* Second Battle (J, T36501M). SHA-256 of the complete executable prefix.
 * K-UI and the stage independently validate the zero tail and marker. */
#define V8J_PROGRAM_BYTES 3425280u
#define V8J_DIGEST {0x80,0x5f,0x04,0x3a,0xc3,0x4d,0x13,0xd8,0x97,0xf4,0x37,0x20,0xec,0x86,0x0a,0x8b, \
                    0x43,0x21,0x01,0xc7,0xfe,0x45,0xc9,0x1d,0xaa,0xc8,0x23,0xc5,0xcb,0xb5,0xa1,0x52}
static inline bool kui_native_v8j_owner(const uint8_t digest[32]) {
    static const uint8_t owner[32]=V8J_DIGEST;
    return !memcmp(digest,owner,32u);
}
#endif
