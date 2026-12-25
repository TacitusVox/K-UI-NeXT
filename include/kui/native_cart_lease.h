/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_NATIVE_CART_LEASE_H
#define KUI_NATIVE_CART_LEASE_H
#include <stdbool.h>
#include <stdint.h>

/* The two programs of the CART lease reader
 * (docs/cdda-early-sdk-cart-sound-buffer-study.md, "Spec: a 0x37000 lease
 * for CART and Super Speed Racing"): 1ST_READ.BIN's size and its standard
 * CRC-32, the value K-UI computes for the exact adapters' programs and the
 * stage for the loaded file. Full SHA-256 values are in
 * docs/evidence/cdda-early-sdk-cart-sound-buffer-2026-12-13/inputs.txt. */
#define KUI_NATIVE_CART_LEASE_CART_BYTES UINT32_C(1219876)
#define KUI_NATIVE_CART_LEASE_CART_CRC32 UINT32_C(0xfab286dd)
#define KUI_NATIVE_CART_LEASE_SSR_BYTES UINT32_C(1219236)
#define KUI_NATIVE_CART_LEASE_SSR_CRC32 UINT32_C(0x0f4fd98f)

/* A size that can be one of the two: only then is the CRC worth reading. */
static inline bool kui_native_cart_lease_size(uint32_t bytes) {
    return bytes==KUI_NATIVE_CART_LEASE_CART_BYTES || bytes==KUI_NATIVE_CART_LEASE_SSR_BYTES;
}
/* CART Flag to Flag (U, MK-51007) or Super Speed Racing (HDR-0013). */
static inline bool kui_native_cart_lease_program(uint32_t bytes,uint32_t crc32) {
    return (bytes==KUI_NATIVE_CART_LEASE_CART_BYTES && crc32==KUI_NATIVE_CART_LEASE_CART_CRC32) ||
           (bytes==KUI_NATIVE_CART_LEASE_SSR_BYTES && crc32==KUI_NATIVE_CART_LEASE_SSR_CRC32);
}
#endif
