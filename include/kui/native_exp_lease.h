/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_NATIVE_EXP_LEASE_H
#define KUI_NATIVE_EXP_LEASE_H
#include <stdbool.h>
#include <stdint.h>

/* Private CD music trial: the complete 1ST_READ.BIN, including the
 * six-byte suffix later checked by native_direct_tail.h. Japan's larger
 * graphics allocation does not fit even with this smaller lease. */
#define KUI_NATIVE_EXP_LEASE_US_BYTES UINT32_C(4936230)
#define KUI_NATIVE_EXP_LEASE_US_CRC32 UINT32_C(0x593bb9e7)
#define KUI_NATIVE_EXP_LEASE_PAL_BYTES UINT32_C(4936198)
#define KUI_NATIVE_EXP_LEASE_PAL_CRC32 UINT32_C(0xbe13080c)

static inline bool kui_native_exp_lease_size(uint32_t bytes) {
    return bytes==KUI_NATIVE_EXP_LEASE_US_BYTES || bytes==KUI_NATIVE_EXP_LEASE_PAL_BYTES;
}
static inline bool kui_native_exp_lease_program(uint32_t bytes,uint32_t crc32) {
    return (bytes==KUI_NATIVE_EXP_LEASE_US_BYTES && crc32==KUI_NATIVE_EXP_LEASE_US_CRC32) ||
           (bytes==KUI_NATIVE_EXP_LEASE_PAL_BYTES && crc32==KUI_NATIVE_EXP_LEASE_PAL_CRC32);
}
#endif
