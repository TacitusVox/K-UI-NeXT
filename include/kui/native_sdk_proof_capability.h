/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_NATIVE_SDK_PROOF_CAPABILITY_H
#define KUI_NATIVE_SDK_PROOF_CAPABILITY_H

/* Fixed in the package entry. The compact survey stage alone provides
 * these witnesses and its physical-controller reporting worker. */
#define KUI_NATIVE_SDK_PROOF_OFFSET 0x1f0
#define KUI_NATIVE_SDK_PROOF_MAGIC "KUISDP01"
#define KUI_NATIVE_SDK_PROOF_VERSION 1
#define KUI_NATIVE_SDK_PROOF_EXTENDED 1

#ifndef __ASSEMBLER__
#if defined(KUI_NATIVE_AIRFORCE) && KUI_NATIVE_AIRFORCE
#include "kui/native_extension_capability.h"
#ifndef KUI_NATIVE_AIRFORCE_ALLOWED
#define KUI_NATIVE_AIRFORCE_ALLOWED 0
#endif
#endif
#include "kui/native_heap_capability.h"
#include "kui/native_exit_rule_capability.h"
#include "kui/vmu_native_resolution_cache.h"
#if defined(KUI_NATIVE_VPOINT) && KUI_NATIVE_VPOINT
#include "kui/native_vpoint.h"
#endif
#include "kui/native_lake13.h"
#if defined(KUI_NATIVE_REDLINE) && KUI_NATIVE_REDLINE
#include "kui/native_sdk_sci_late.h"
#endif

static inline bool kui_native_reader_admits_sdk_proof(const void *module,size_t bytes,bool dual,
    const struct kui_vmu_native_resolution *r) {
#if defined(KUI_NATIVE_VPOINT) && KUI_NATIVE_VPOINT
    if(kui_native_vpoint_image(r->driver.image_bytes,r->driver.image_sha256) &&
       (!dual || !KUI_NATIVE_VPOINT_ALLOWED ||
        !(kui_native_exit_rules_published(module,bytes)&KUI_NATIVE_VPOINT_BIT)))return false;
#endif
    if(kui_vmu_native_heap_call_is_tail(&r->heap,&r->call) &&
       (!dual || !kui_native_heap_tail_supported(module,bytes)))return false;
    /* A record of an exit rule (family 12 or higher), fresh or stored, before
     * the acceptance of every ordinary record below. */
    if(!kui_native_exit_rule_admitted(module,bytes,dual,r->exits.family))return false;
#if defined(KUI_NATIVE_REDLINE) && KUI_NATIVE_REDLINE
    /* Fresh or repeated, the reviewed pool is useful only with this
     * exact image in the reader's late table. Earlier readers have bit
     * 25 and the pd 1.09 proof but would stop before the first drive call. */
    if(kui_native_redline_row(r->driver.image_sha256,r->driver.image_bytes) &&
       (!KUI_NATIVE_REDLINE_ALLOWED || r->driver.family!=KUI_VMU_NATIVE_FAMILY_PD109_V1 ||
        !kui_native_late_route_allowed(module,bytes,dual) ||
        !(kui_native_exit_rules_published(module,bytes)&KUI_NATIVE_REDLINE_BIT)))return false;
#endif
#if defined(KUI_NATIVE_HEAP_V201) && KUI_NATIVE_HEAP_V201
    /* A syMalloc2.01 record (docs/cdda-e1-allocator-spec.md 3.2), fresh or
     * stored, only where K-UI allows the rule for this module. */
    if(r->heap.family==KUI_VMU_NATIVE_HEAP_V201 &&
       !kui_native_heap_v201_allowed(module,bytes,dual))return false;
#endif
#if defined(KUI_NATIVE_EARLY_SDK) && KUI_NATIVE_EARLY_SDK
    /* A pd 1.09 record (docs/cdda-early-sdk-spec.md 3.4), fresh or stored,
     * only where K-UI allows it for this module. */
    if(r->driver.family==KUI_VMU_NATIVE_FAMILY_PD109_V1 &&
       !kui_native_early_sdk_allowed(module,bytes,dual))return false;
#endif
#if defined(KUI_NATIVE_PD107) && KUI_NATIVE_PD107
    /* A pd 1.07 record (docs/cdda-early-sdk-pd107-spec.md 3.6): driver
     * family 5, heap family 7 or exit family 21, fresh or stored, only where
     * K-UI allows it for this module. */
    if((r->driver.family==KUI_VMU_NATIVE_FAMILY_PD107_V1 ||
        r->heap.family==KUI_VMU_NATIVE_HEAP_V101 ||
        r->exits.family==KUI_VMU_NATIVE_EXIT_PD107_PAIR) &&
       !kui_native_pd107_allowed(module,bytes,dual))return false;
#endif
#if defined(KUI_NATIVE_PD202) && KUI_NATIVE_PD202
    /* A pd 2.02 record (docs/cdda-cleopatra-study.md 4.4): driver family 6
     * and exit family 26 come together, and that exit was admitted above on
     * the reader's own route alone. */
    if((r->driver.family==KUI_VMU_NATIVE_FAMILY_PD202_V1)!=
       (r->exits.family==KUI_VMU_NATIVE_EXIT_PD202_PAIR))return false;
#endif
    /* A uniform record whose raw buffers are not both 4-aligned (layout rule
     * D3, docs/cdda-groups-b-d-after-e1-study.md), fresh or stored, only
     * where K-UI allows the rule for this module. */
    if(r->layout.rx_layout==KUI_VMU_NATIVE_RX_UNIFORM48 &&
       ((r->layout.input_values[0]|r->layout.indices[0])&3u) &&
       !kui_native_layout_unaligned_allowed(module,bytes,dual))return false;
#if defined(KUI_NATIVE_EARLY_P2_FORM2) && KUI_NATIVE_EARLY_P2_FORM2
    /* An EARLY_P2 record of the second start-up form (its heap call's load
     * 2 bytes before the JSR; docs/cdda-f1-later-round-1b-spec.md 3.5),
     * fresh or stored, only where K-UI allows it for this module. A K-UI
     * without the switch never builds one, and its schema refuses one. */
    if(r->driver.family==KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1 && r->call.load==r->call.call-2u &&
       !kui_native_early_p2_form2_allowed(module,bytes,dual))return false;
#endif
#if defined(KUI_NATIVE_EARLY_P2_FORM3) && KUI_NATIVE_EARLY_P2_FORM3
    if(r->driver.family==KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1 && r->call.load==r->call.call-8u &&
       (!dual || !KUI_NATIVE_EARLY_P2_FORM3_ALLOWED ||
        !(kui_native_exit_rules_published(module,bytes)&KUI_NATIVE_EARLY_P2_FORM3_BIT))) return false;
#endif
#if defined(KUI_NATIVE_VIVA_START) && KUI_NATIVE_VIVA_START
    if(kui_native_viva_start(r) && (!dual || !KUI_NATIVE_VIVA_START_ALLOWED ||
       !(kui_native_exit_rules_published(module,bytes)&KUI_NATIVE_VIVA_START_BIT))) return false;
#endif
#if defined(KUI_NATIVE_F3_TAILS) && KUI_NATIVE_F3_TAILS
    if(kui_native_f3_start(&r->driver) &&
       (!dual || !KUI_NATIVE_F3_ALLOWED || !kui_native_zero_tail_allowed(module,bytes,dual) ||
        !(kui_native_exit_rules_published(module,bytes)&KUI_NATIVE_F3_BIT))) return false;
#endif
#if defined(KUI_NATIVE_LAKE13) && KUI_NATIVE_LAKE13
    if(r->layout.inputs==13u &&
       (!kui_native_lake13_image(&r->driver) || !dual || !KUI_NATIVE_LAKE13_ALLOWED ||
        !(kui_native_exit_rules_published(module,bytes)&KUI_NATIVE_LAKE13_BIT))) return false;
#endif
#if defined(KUI_NATIVE_AIRFORCE) && KUI_NATIVE_AIRFORCE
    /* A computed pd 1.09 record requires both the ordinary controller
     * and start-row permissions and its own independent capability. */
    if(r->layout.version==KUI_VMU_NATIVE_LAYOUT_COMPUTED_VERSION &&
       (!KUI_NATIVE_AIRFORCE_ALLOWED || !KUI_NATIVE_START_ROWS || !KUI_NATIVE_DATA_WORD_PROOF ||
        r->driver.family!=KUI_VMU_NATIVE_FAMILY_PD109_V1 ||
        !kui_native_exit_rules_allowed(module,bytes,dual) ||
        !kui_native_early_sdk_allowed(module,bytes,dual) ||
        !(kui_native_extensions_published(module,bytes,dual)&KUI_NATIVE_AIRFORCE_BIT)))return false;
#endif
    if(!kui_vmu_native_extended_sdk_proof(r))return true;
    static const uint8_t cap[16]={ 'K','U','I','S','D','P','0','1',
        KUI_NATIVE_SDK_PROOF_VERSION,0,0,0,KUI_NATIVE_SDK_PROOF_EXTENDED,0,0,0 };
    return dual && module && bytes>=KUI_NATIVE_SDK_PROOF_OFFSET+sizeof(cap) &&
        !memcmp((const uint8_t *)module+KUI_NATIVE_SDK_PROOF_OFFSET,cap,sizeof(cap));
}
#endif
#endif
