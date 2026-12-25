/* SPDX-License-Identifier: GPL-3.0-only */
/* The CART lease reader's program check (kui/native_cart_lease.h), which its
 * stage runs on the loaded file, and the descriptor word that marks the
 * file: K-UI's descriptor check, as every route uses it today, refuses a
 * title-flagged descriptor and the 0x37000 lease. The forged size/CRC pairs
 * here are numbers only; no game byte is used. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "kui/native_cart_lease.h"
#include "kui/native_dual_reader.h"

static void put(uint8_t *p,uint32_t v) {
    for(unsigned i=0;i<4u;i++)p[i]=(uint8_t)(v>>(8u*i));
}
static void descriptor(uint8_t d[32],uint32_t lease,uint32_t flags) {
    const uint32_t w[8]={KUI_NATIVE_DUAL_MAGIC0,KUI_NATIVE_DUAL_MAGIC1,1u,KUI_NATIVE_DUAL_CAPABILITY_BYTES,
        KUI_RETAIL_READER_ASYNC,KUI_RETAIL_READER_ASYNC_EAGER,lease,flags};
    for(unsigned i=0;i<8u;i++)put(d+4u*i,w[i]);
}

int main(void) {
    /* Both programs, by size and CRC-32. */
    assert(kui_native_cart_lease_program(1219876u,0xfab286ddu));
    assert(kui_native_cart_lease_program(1219236u,0x0f4fd98fu));
    assert(kui_native_cart_lease_size(1219876u) && kui_native_cart_lease_size(1219236u));
    /* A one-bit CRC change, each bit, refuses. */
    for(unsigned bit=0;bit<32u;bit++) {
        assert(!kui_native_cart_lease_program(1219876u,0xfab286ddu^(1u<<bit)));
        assert(!kui_native_cart_lease_program(1219236u,0x0f4fd98fu^(1u<<bit)));
    }
    /* The right CRC with the wrong size, and each CRC with the other's size. */
    assert(!kui_native_cart_lease_program(1219877u,0xfab286ddu));
    assert(!kui_native_cart_lease_program(1219235u,0x0f4fd98fu));
    assert(!kui_native_cart_lease_program(1219236u,0xfab286ddu));
    assert(!kui_native_cart_lease_program(1219876u,0x0f4fd98fu));
    /* Other programs: the exact adapters' sizes, Wetrix+ (US), nothing. */
    assert(!kui_native_cart_lease_size(748444u) && !kui_native_cart_lease_size(750804u));
    assert(!kui_native_cart_lease_size(1475872u) && !kui_native_cart_lease_size(0u));
    assert(!kui_native_cart_lease_program(1475872u,0xbaf2c701u));
    assert(!kui_native_cart_lease_program(0u,0u));
    /* K-UI's descriptor check (no reader switch): today's compact lease
     * passes; the title flag, or the 0x37000 lease, refuses. */
    uint8_t d[32];
    descriptor(d,KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES,0u);
    assert(kui_native_dual_descriptor_valid(d,sizeof(d)));
    descriptor(d,KUI_NATIVE_DUAL_CART_LEASE_BYTES,KUI_NATIVE_DUAL_FLAG_CART_LEASE);
    assert(!kui_native_dual_descriptor_valid(d,sizeof(d)));
    descriptor(d,KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES,KUI_NATIVE_DUAL_FLAG_CART_LEASE);
    assert(!kui_native_dual_descriptor_valid(d,sizeof(d)));
    descriptor(d,KUI_NATIVE_DUAL_CART_LEASE_BYTES,0u);
    assert(!kui_native_dual_descriptor_valid(d,sizeof(d)));
    assert(KUI_NATIVE_DUAL_CART_LEASE_BYTES==0x37000u && KUI_NATIVE_DUAL_FLAG_CART_LEASE==1u);
    puts("PASS native CART lease: the two programs, 64 one-bit CRC changes, 4 size/CRC mismatches, "
         "6 other programs; K-UI's descriptor check refuses the flag and the 0x37000 lease");
    return 0;
}
