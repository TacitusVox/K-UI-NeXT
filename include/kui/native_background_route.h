/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_NATIVE_BACKGROUND_ROUTE_H
#define KUI_NATIVE_BACKGROUND_ROUTE_H
#include "kui/games_retail.h"
#include "kui/native_dual_reader.h"
#include "kui/native_session.h"

/* The CD music reader (Test 91): CD music On with Background New (X) and
 * Virtual VMU Off, for every game without its own CD music adapter. It is a
 * manual-copy module with no updater catalog entry; the combined module at
 * KUI_GAMES_RETAIL_NATIVE_DUAL_PACKAGE keeps CD music Off. */
#define KUI_GAMES_RETAIL_NATIVE_CDDA_PACKAGE "0:/KUI/apps/games/retail-native-cdda.kui"
/* The title route (docs/cdda-early-sdk-cart-lease-delivery.md): the same
 * setting, for CART Flag to Flag (U) and Super Speed Racing only
 * (kui/native_cart_lease.h), takes the CART lease reader. Its descriptor
 * carries the 0x37000 lease and the title flag, which K-UI reviews on this
 * route only. A manual copy, as the CD music reader is. */
#define KUI_GAMES_RETAIL_NATIVE_CDDA_CART_PACKAGE "0:/KUI/apps/games/retail-native-cdda-cart.kui"
/* Private A trial. Only the US and PAL Expendable programs can take this
 * copy. It shares CART's lease but requires the DIRECT32 suffix proof. */
#define KUI_GAMES_RETAIL_NATIVE_CDDA_EXP_PACKAGE "0:/KUI/apps/games/retail-native-cdda-exp.kui"
/* Both readers use the accepted compact dual module. Optional session
 * controls may be installed explicitly at that same path; merely leaving
 * a separate session file on the card must never change the default. */
static inline const char *kui_native_background_package(uint32_t reader,bool virtual_a1) {
    if(reader==KUI_RETAIL_READER_ASYNC || reader==KUI_RETAIL_READER_ASYNC_EAGER)
        return virtual_a1?KUI_GAMES_RETAIL_NATIVE_DUAL_A1_PACKAGE:KUI_GAMES_RETAIL_NATIVE_DUAL_PACKAGE;
    return NULL;
}
static inline bool kui_native_background_module_matches(uint32_t reader,const void *data,size_t bytes) {
    size_t at=0u;
    if(kui_native_dual_descriptor_find(data,bytes,&at)!=1)return false;
    const uint8_t *payload=data;
    uint32_t lease=kui_native_dual_u32(payload+at+24u);
    int session=kui_native_session_descriptor_find(data,bytes,NULL);
    if(session==0 && lease!=KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES)return false;
    if(session==1 && lease!=KUI_NATIVE_DUAL_GENERAL_LEASE_BYTES)return false;
    return reader==KUI_RETAIL_READER_ASYNC?session>=0:
           reader==KUI_RETAIL_READER_ASYNC_EAGER && session==0;
}
/* The title route's module: New (X), the title descriptor, no session
 * controls. */
static inline bool kui_native_cart_module_matches(uint32_t reader,const void *data,size_t bytes) {
    return reader==KUI_RETAIL_READER_ASYNC &&
        kui_native_dual_title_descriptor_find(data,bytes,NULL)==1 &&
        kui_native_session_descriptor_find(data,bytes,NULL)==0;
}
#endif
