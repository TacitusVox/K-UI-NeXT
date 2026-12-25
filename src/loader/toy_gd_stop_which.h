/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_TOY_GD_STOP_WHICH_H
#define KUI_TOY_GD_STOP_WHICH_H
#include <stdint.h>
/* Diagnostic of 13 December (docs/cdda-early-sdk-cart-stop-page-spec.md
 * 3.2): which check stopped the game, for the worker's GD stop page.
 *
 * The dispatch's three stop checks (src/loader/retail_resident.c
 * 1797-1809), in its order. The first that holds is the one that
 * stopped: 0xA, 0xB, 0xC, or 0 when none holds. Error 1 is I/O,
 * function 0 is REQUEST, 10 is DATATYPE. */
static inline uint32_t kui_toy_gd_stop_which(uint32_t error,uint32_t movie_active,
    uint32_t function,uint32_t command,int32_t result) {
    if(error==1u && !movie_active) return 0xau;
    if(function==0u && !command && !result) return 0xbu;
    if(result<0 && (function>10u || function==5u || function==6u || function==7u)) return 0xcu;
    return 0u;
}
#endif
