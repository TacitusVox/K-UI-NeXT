/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_NATIVE_EXIT_RULE_CAPABILITY_H
#define KUI_NATIVE_EXIT_RULE_CAPABILITY_H

/* Fixed in the package entry: which exit rule families (12 and higher) the
 * module's stage and worker accept in a record K-UI hands them. Sixteen
 * bytes at payload 0x150: the magic, version 1, and a word with one bit per
 * family, bit 0 for family 12. Another version is no record. The slot is the
 * one only the Windows CE Armada module uses ("KUIAVM01"); a regular-game
 * reader cannot be that module. The record at 0x1f0 stays as it is: K-UI
 * compares all sixteen of its bytes.
 * docs/cdda-group-b-exit-study.md, "Round 1's spec". */
#define KUI_NATIVE_EXIT_RULE_OFFSET 0x150
#define KUI_NATIVE_EXIT_RULE_MAGIC "KUIXRL01"
#define KUI_NATIVE_EXIT_RULE_VERSION 1
/* The families the CD music reader publishes, and the rules K-UI runs and
 * admits. K-UI withdraws a rule by dropping its bit here: fresh and stored
 * records of that family are then refused, with no new reader. */
/* Round 3 (docs/cdda-groups-b-d-after-e1-study.md): the reader also takes
 * records of families 18 to 20 (bits 6 to 8). */
#if defined(KUI_NATIVE_PD107) && KUI_NATIVE_PD107
/* docs/cdda-early-sdk-pd107-spec.md 3.5: a pd 1.07 reader also takes
 * records of family 21 (bit 9). */
#if (defined(KUI_NATIVE_EXIT_J) && KUI_NATIVE_EXIT_J) || KUI_NATIVE_BURRRN || (defined(KUI_NATIVE_V8J) && KUI_NATIVE_V8J)
#if defined(KUI_NATIVE_EXIT_J) && KUI_NATIVE_EXIT_J
/* Bit 10 publishes family 22. Bit 18 pairs it with the R14 literal
 * witness and the matching late route. Neither alone admits a record. */
#define KUI_NATIVE_EXIT_J_ROOT_BIT 0x00040000
#ifndef KUI_NATIVE_EXIT_J_ALLOWED
#define KUI_NATIVE_EXIT_J_ALLOWED 0
#endif
#define KUI_NATIVE_EXIT_J_READER_BITS (0x400|KUI_NATIVE_EXIT_J_ROOT_BIT)
#else
#define KUI_NATIVE_EXIT_J_READER_BITS 0
#endif
/* T36901M: family 24 and its second-call handler are inseparable. */
#define KUI_NATIVE_BURRRN_BIT 0x00008000
#ifndef KUI_NATIVE_BURRRN_ALLOWED
#define KUI_NATIVE_BURRRN_ALLOWED 0
#endif
#if KUI_NATIVE_BURRRN
#define KUI_NATIVE_BURRRN_READER_BITS (0x1000|KUI_NATIVE_BURRRN_BIT)
#else
#define KUI_NATIVE_BURRRN_READER_BITS 0
#endif
/* Vigilante 8 Second Battle (J): family 25, bit 13. */
#if defined(KUI_NATIVE_V8J) && KUI_NATIVE_V8J
#define KUI_NATIVE_V8J_READER_BITS 0x2000
#else
#define KUI_NATIVE_V8J_READER_BITS 0
#endif
#define KUI_NATIVE_EXIT_RULE_READER_BITS (0x3ff|KUI_NATIVE_EXIT_J_READER_BITS|KUI_NATIVE_BURRRN_READER_BITS|KUI_NATIVE_V8J_READER_BITS)
#else
#define KUI_NATIVE_EXIT_RULE_READER_BITS 0x3ff
#endif
#else
#define KUI_NATIVE_EXIT_RULE_READER_BITS 0x1ff
#endif
/* Round 3: rule g, family 18 (bit 6); rule h, family 19 (bit 7); rule i,
 * family 20 (bit 8). */
#ifndef KUI_NATIVE_EXIT_RULE_KUI_BITS
#if defined(KUI_NATIVE_PD107) && KUI_NATIVE_PD107
/* docs/cdda-early-sdk-pd107-spec.md 3.6: rule 21 (bit 9), offered only to a
 * module that publishes it; its records are admitted only where
 * kui_native_pd107_allowed() below. */
#if (defined(KUI_NATIVE_EXIT_J) && KUI_NATIVE_EXIT_J) || KUI_NATIVE_BURRRN || (defined(KUI_NATIVE_V8J) && KUI_NATIVE_V8J)
/* Family 22 (bit 10) with exit J; family 24 (bit 12) with Burrrn;
 * family 25 (bit 13) with V8J. */
#if defined(KUI_NATIVE_EXIT_J) && KUI_NATIVE_EXIT_J
#define KUI_NATIVE_EXIT_J_KUI_BITS 0x400
#else
#define KUI_NATIVE_EXIT_J_KUI_BITS 0
#endif
#if KUI_NATIVE_BURRRN
#define KUI_NATIVE_BURRRN_KUI_BITS 0x1000
#else
#define KUI_NATIVE_BURRRN_KUI_BITS 0
#endif
#if defined(KUI_NATIVE_V8J) && KUI_NATIVE_V8J
#define KUI_NATIVE_V8J_KUI_BITS 0x2000
#else
#define KUI_NATIVE_V8J_KUI_BITS 0
#endif
#define KUI_NATIVE_EXIT_RULE_KUI_BITS (0x3ff|KUI_NATIVE_EXIT_J_KUI_BITS|KUI_NATIVE_BURRRN_KUI_BITS|KUI_NATIVE_V8J_KUI_BITS)
#else
#define KUI_NATIVE_EXIT_RULE_KUI_BITS 0x3ff
#endif
#else
#define KUI_NATIVE_EXIT_RULE_KUI_BITS 0x1ff
#endif
#endif
/* The data-word proof (docs/cdda-data-word-proof.md): K-UI runs it where the
 * rules above may run. 1 in K-UI's recipe; K-UI withdraws it by 0, with no
 * new reader: a K-UI without it never reads a record stored through it. */
#ifndef KUI_NATIVE_DATA_WORD_PROOF
#define KUI_NATIVE_DATA_WORD_PROOF 0
#endif
/* The reviewed start-up pool rows (docs/cdda-f1-pool-table.md, 7.4): K-UI
 * runs them where the data-word proof may run. 1 in K-UI's recipe; K-UI
 * withdraws them by 0, with no new reader: a K-UI without them never asks
 * for a row record's key. */
#ifndef KUI_NATIVE_START_ROWS
#define KUI_NATIVE_START_ROWS 0
#endif
/* syMalloc2.01 (docs/cdda-e1-allocator-spec.md 3.2): bit 31 of the same
 * word says the reader takes family-5 records. It is not an exit family:
 * kui_native_exit_rules_allowed masks it off with K-UI's bits above, and
 * K-UI reads it with its own mask below. K-UI withdraws the rule by
 * KUI_NATIVE_HEAP_V201_ALLOWED 0 (its default; 1 for games_retail.o only),
 * with no new reader. */
#define KUI_NATIVE_HEAP_V201_BIT 0x80000000
#ifndef KUI_NATIVE_HEAP_V201_ALLOWED
#define KUI_NATIVE_HEAP_V201_ALLOWED 0
#endif
/* Round 3 (docs/cdda-groups-b-d-after-e1-study.md, commit 7): bit 30 of the
 * same word says the reader binds layout records whose two raw buffers have
 * any alignment (layout rule D3). It is not an exit family either. */
#define KUI_NATIVE_LAYOUT_UNALIGNED_BIT 0x40000000
/* K-UI withdraws D3 and D4 (commits 8 and 9), which ride on this bit, by
 * KUI_NATIVE_LAYOUT_UNALIGNED_ALLOWED 0
 * (its default; 1 for games_retail.o only), with no new reader. */
#ifndef KUI_NATIVE_LAYOUT_UNALIGNED_ALLOWED
#define KUI_NATIVE_LAYOUT_UNALIGNED_ALLOWED 0
#endif
/* docs/cdda-early-sdk-spec.md 3.4: bit 29 of the same word says the reader
 * takes pd 1.09 records (driver family 4). It is not an exit family. */
#define KUI_NATIVE_EARLY_SDK_BIT 0x20000000
/* K-UI withdraws the pd 1.09 records by KUI_NATIVE_EARLY_SDK_ALLOWED 0 (its
 * default; 1 for games_retail.o only), with no new reader. */
#ifndef KUI_NATIVE_EARLY_SDK_ALLOWED
#define KUI_NATIVE_EARLY_SDK_ALLOWED 0
#endif
/* docs/cdda-early-sdk-pd107-spec.md 3.6: bit 28 of the same word says the
 * reader takes pd 1.07 records (driver family 5, heap family 7, exit family
 * 21). It is not an exit family. */
#define KUI_NATIVE_PD107_BIT 0x10000000
/* K-UI withdraws the pd 1.07 records by KUI_NATIVE_PD107_ALLOWED 0 (its
 * default; 1 for games_retail.o only), with no new reader. */
#ifndef KUI_NATIVE_PD107_ALLOWED
#define KUI_NATIVE_PD107_ALLOWED 0
#endif
/* docs/cdda-early-sdk-pd107-round-3-spec.md 3.3: bit 27 of the same word
 * says the reader checks a syMalloc 1.01 pool that ends exactly at 0D000020
 * (R4+R5 = 0D000000) up to the end of RAM: the RAM-end tolerance
 * (KUI_NATIVE_PD107_RAM_END). It is not an exit family. */
#define KUI_NATIVE_PD107_RAM_END_BIT 0x08000000
/* K-UI withdraws the tolerance by KUI_NATIVE_PD107_RAM_END_ALLOWED 0 (its
 * default; 1 for games_retail.o only), with no new reader. */
#ifndef KUI_NATIVE_PD107_RAM_END_ALLOWED
#define KUI_NATIVE_PD107_RAM_END_ALLOWED 0
#endif
/* docs/cdda-f1-later-round-1-spec.md 3.6: bit 26 of the same word says the
 * reader replays a record over a reviewed zero tail's prefix and, for that
 * launch only, takes the top window with the game's own reserve
 * (KUI_NATIVE_ZERO_TAIL). It is not an exit family. */
#define KUI_NATIVE_ZERO_TAIL_BIT 0x04000000
/* K-UI withdraws the zero-tail rows by KUI_NATIVE_ZERO_TAIL_ALLOWED 0 (its
 * default; 1 for games_retail.o only), with no new reader. */
#ifndef KUI_NATIVE_ZERO_TAIL_ALLOWED
#define KUI_NATIVE_ZERO_TAIL_ALLOWED 0
#endif
/* docs/cdda-f1-later-round-2-spec.md 3.6: bit 24 of the same word says the
 * reader follows a listed game's second heap call: its stage points the
 * game's second slot at the heap restart handler
 * (KUI_NATIVE_HEAP_RESTART_CALL). It is not an exit family. */
#define KUI_NATIVE_HEAP_RESTART_CALL_BIT 0x01000000
/* K-UI withdraws the call rows by KUI_NATIVE_HEAP_RESTART_CALL_ALLOWED 0 (its
 * default; 1 for games_retail.o only), with no new reader. */
#ifndef KUI_NATIVE_HEAP_RESTART_CALL_ALLOWED
#define KUI_NATIVE_HEAP_RESTART_CALL_ALLOWED 0
#endif
/* docs/cdda-f1-later-round-1b-spec.md 3.5: bit 23 of the same word says the
 * reader replays an EARLY_P2 record of the second start-up form
 * (KUI_NATIVE_EARLY_P2_FORM2). It is not an exit family. */
#define KUI_NATIVE_EARLY_P2_FORM2_BIT 0x00800000
/* K-UI withdraws the second form's records by
 * KUI_NATIVE_EARLY_P2_FORM2_ALLOWED 0 (its default; 1 for games_retail.o
 * only), with no new reader. */
#ifndef KUI_NATIVE_EARLY_P2_FORM2_ALLOWED
#define KUI_NATIVE_EARLY_P2_FORM2_ALLOWED 0
#endif
/* docs/cdda-f1-later-round-3-spec.md 3.6: bit 25 of the same word says the
 * reader leaves the serial route of a listed late program
 * (include/kui/native_sdk_sci_late.h) to a bind at a stream's take-over
 * (KUI_NATIVE_LATE_ROUTE). It is not an exit family. */
#define KUI_NATIVE_LATE_ROUTE_BIT 0x02000000
/* Bit 20 admits the reviewed Viva Rock Vegas startup record. */
#define KUI_NATIVE_VIVA_START_BIT 0x00100000
#ifndef KUI_NATIVE_VIVA_START_ALLOWED
#define KUI_NATIVE_VIVA_START_ALLOWED 0
#endif
/* Bit 19 names the three reviewed DIRECT32 six-byte suffixes only. */
#define KUI_NATIVE_DIRECT_TAIL_BIT 0x00080000
#ifndef KUI_NATIVE_DIRECT_TAIL_ALLOWED
#define KUI_NATIVE_DIRECT_TAIL_ALLOWED 0
#endif
/* Bit 17 admits the two reviewed syMalloc2.01 pre-clear continuations. */
#define KUI_NATIVE_VPOINT_BIT 0x00020000
#ifndef KUI_NATIVE_VPOINT_ALLOWED
#define KUI_NATIVE_VPOINT_ALLOWED 0
#endif
/* Bit 11 adds Redline Racer to the late table. Bits 25 and 29 are still required. */
#define KUI_NATIVE_REDLINE_BIT 0x00000800
#ifndef KUI_NATIVE_REDLINE_ALLOWED
#define KUI_NATIVE_REDLINE_ALLOWED 0
#endif
/* Bit 21 admits reviewed split heap and controller startup calls. */
#define KUI_NATIVE_F3_BIT 0x00010000
#ifndef KUI_NATIVE_F3_ALLOWED
#define KUI_NATIVE_F3_ALLOWED 0
#endif
#define KUI_NATIVE_EARLY_P2_FORM3_BIT 0x00200000
/* Bit 14 advertises the reviewed 13-pair controller layout. */
#define KUI_NATIVE_LAKE13_BIT 0x00004000
#ifndef KUI_NATIVE_LAKE13_ALLOWED
#define KUI_NATIVE_LAKE13_ALLOWED 0
#endif
#ifndef KUI_NATIVE_EARLY_P2_FORM3_ALLOWED
#define KUI_NATIVE_EARLY_P2_FORM3_ALLOWED 0
#endif
/* docs/cdda-f1-later-round-2b-spec.md 3.6: bit 22 of the same word says the
 * reader's restart handler replays a DIRECT32 initializer and follows its
 * listed rows (KUI_NATIVE_HEAP_RESTART_DIRECT). It is not an exit family. */
#define KUI_NATIVE_HEAP_RESTART_DIRECT_BIT 0x00400000
/* K-UI withdraws the DIRECT32 restart rows by
 * KUI_NATIVE_HEAP_RESTART_DIRECT_ALLOWED 0 (its default; 1 for
 * games_retail.o only), with no new reader. */
#ifndef KUI_NATIVE_HEAP_RESTART_DIRECT_ALLOWED
#define KUI_NATIVE_HEAP_RESTART_DIRECT_ALLOWED 0
#endif
/* K-UI withdraws the late programs by KUI_NATIVE_LATE_ROUTE_ALLOWED 0 (its
 * default; 1 for games_retail.o only), with no new reader. */
#ifndef KUI_NATIVE_LATE_ROUTE_ALLOWED
#define KUI_NATIVE_LATE_ROUTE_ALLOWED 0
#endif

#ifndef __ASSEMBLER__
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "kui/vmu_native_exit.h"

/* The module's bits, or none without the record. Bits K-UI does not know
 * are the caller's to ignore. */
static inline uint32_t kui_native_exit_rules_published(const void *module,size_t bytes) {
    static const uint8_t head[12]={ 'K','U','I','X','R','L','0','1',
        KUI_NATIVE_EXIT_RULE_VERSION,0,0,0 };
    if(!module || bytes<KUI_NATIVE_EXIT_RULE_OFFSET+16u ||
       memcmp((const uint8_t *)module+KUI_NATIVE_EXIT_RULE_OFFSET,head,sizeof(head)))return 0u;
    const uint8_t *p=(const uint8_t *)module+KUI_NATIVE_EXIT_RULE_OFFSET+12u;
    return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
/* The rule bits K-UI's second pass may use for this module: the module's
 * and K-UI's own, and none unless the module is the combined reader. */
static inline uint32_t kui_native_exit_rules_allowed(const void *module,size_t bytes,bool dual) {
    uint32_t bits=dual?kui_native_exit_rules_published(module,bytes):0u;
#if defined(KUI_NATIVE_EXIT_J) && KUI_NATIVE_EXIT_J
    if(!KUI_NATIVE_EXIT_J_ALLOWED || !(bits&KUI_NATIVE_EXIT_J_ROOT_BIT))bits&=~UINT32_C(0x400);
#endif
#if KUI_NATIVE_BURRRN
    if(!KUI_NATIVE_BURRRN_ALLOWED || !KUI_NATIVE_HEAP_RESTART_CALL_ALLOWED ||
       !(bits&KUI_NATIVE_BURRRN_BIT) || !(bits&KUI_NATIVE_HEAP_RESTART_CALL_BIT) ||
       (bits&KUI_NATIVE_HEAP_RESTART_DIRECT_BIT))
        bits&=~KUI_VMU_NATIVE_EXIT_RULE_BIT(KUI_VMU_NATIVE_EXIT_BURRRN);
#endif
#if defined(KUI_NATIVE_V8J) && KUI_NATIVE_V8J && (!defined(KUI_NATIVE_V8J_ALLOWED) || !KUI_NATIVE_V8J_ALLOWED)
    bits&=~UINT32_C(0x2000);
#endif
    return bits&(uint32_t)(KUI_NATIVE_EXIT_RULE_KUI_BITS);
}
/* Whether K-UI may build and admit syMalloc2.01 records for this module:
 * the combined reader only, where it publishes bit 31. */
static inline bool kui_native_heap_v201_allowed(const void *module,size_t bytes,bool dual) {
    return KUI_NATIVE_HEAP_V201_ALLOWED && dual &&
        (kui_native_exit_rules_published(module,bytes)&(uint32_t)KUI_NATIVE_HEAP_V201_BIT)!=0u;
}
/* Whether K-UI may build and admit records whose uniform raw buffers have
 * any alignment (layout rule D3): the combined reader only, where it
 * publishes bit 30. */
static inline bool kui_native_layout_unaligned_allowed(const void *module,size_t bytes,bool dual) {
    return KUI_NATIVE_LAYOUT_UNALIGNED_ALLOWED && dual &&
        (kui_native_exit_rules_published(module,bytes)&(uint32_t)KUI_NATIVE_LAYOUT_UNALIGNED_BIT)!=0u;
}
/* Whether K-UI may build and admit pd 1.09 records (driver family 4): the
 * combined reader only, where it publishes bit 29. */
static inline bool kui_native_early_sdk_allowed(const void *module,size_t bytes,bool dual) {
    return KUI_NATIVE_EARLY_SDK_ALLOWED && dual &&
        (kui_native_exit_rules_published(module,bytes)&(uint32_t)KUI_NATIVE_EARLY_SDK_BIT)!=0u;
}
/* Whether K-UI may build and admit pd 1.07 records (driver family 5, heap
 * family 7, exit family 21): the combined reader only, where it publishes
 * bit 28. */
static inline bool kui_native_pd107_allowed(const void *module,size_t bytes,bool dual) {
    return KUI_NATIVE_PD107_ALLOWED && dual &&
        (kui_native_exit_rules_published(module,bytes)&(uint32_t)KUI_NATIVE_PD107_BIT)!=0u;
}
/* Whether K-UI may admit a syMalloc 1.01 pool that ends exactly at 0D000020
 * (docs/cdda-early-sdk-pd107-round-3-spec.md 3.3): the combined reader only,
 * where it publishes bit 27. */
static inline bool kui_native_pd107_ram_end_allowed(const void *module,size_t bytes,bool dual) {
    return KUI_NATIVE_PD107_RAM_END_ALLOWED && dual &&
        (kui_native_exit_rules_published(module,bytes)&(uint32_t)KUI_NATIVE_PD107_RAM_END_BIT)!=0u;
}
static inline bool kui_native_direct_tail_allowed(const void *module,size_t bytes,bool dual) {
    return KUI_NATIVE_DIRECT_TAIL_ALLOWED && dual &&
        (kui_native_exit_rules_published(module,bytes)&(uint32_t)KUI_NATIVE_DIRECT_TAIL_BIT)!=0u;
}
/* Whether K-UI may take a reviewed zero-tail row's prefix as the executable
 * (docs/cdda-f1-later-round-1-spec.md 3.5): the combined reader only, where
 * it publishes bit 26. */
static inline bool kui_native_zero_tail_allowed(const void *module,size_t bytes,bool dual) {
    return KUI_NATIVE_ZERO_TAIL_ALLOWED && dual &&
        (kui_native_exit_rules_published(module,bytes)&(uint32_t)KUI_NATIVE_ZERO_TAIL_BIT)!=0u;
}
#if defined(KUI_NATIVE_HEAP_RESTART_CALL) && KUI_NATIVE_HEAP_RESTART_CALL
/* Whether K-UI may admit a listed second heap call
 * (docs/cdda-f1-later-round-2-spec.md 3.4): the combined reader only, where
 * it publishes bit 24. Under the call switch only, so that every object
 * built without it reads as before. */
static inline bool kui_native_heap_restart_call_allowed(const void *module,size_t bytes,bool dual) {
    return KUI_NATIVE_HEAP_RESTART_CALL_ALLOWED && dual &&
        (kui_native_exit_rules_published(module,bytes)&(uint32_t)KUI_NATIVE_HEAP_RESTART_CALL_BIT)!=0u;
}
#endif
#if defined(KUI_NATIVE_EARLY_P2_FORM2) && KUI_NATIVE_EARLY_P2_FORM2
/* Whether K-UI may admit an EARLY_P2 record of the second start-up form
 * (docs/cdda-f1-later-round-1b-spec.md 3.5): the combined reader only, where
 * it publishes bit 23. Under the form switch only, so that every object
 * built without it reads as before. */
static inline bool kui_native_early_p2_form2_allowed(const void *module,size_t bytes,bool dual) {
    return KUI_NATIVE_EARLY_P2_FORM2_ALLOWED && dual &&
        (kui_native_exit_rules_published(module,bytes)&(uint32_t)KUI_NATIVE_EARLY_P2_FORM2_BIT)!=0u;
}
#endif
#if defined(KUI_NATIVE_HEAP_RESTART_DIRECT) && KUI_NATIVE_HEAP_RESTART_DIRECT
/* Whether K-UI may admit a listed DIRECT32 restart row
 * (docs/cdda-f1-later-round-2b-spec.md 3.6): the combined reader only, where
 * it publishes bit 22. Under the switch only. */
static inline bool kui_native_heap_restart_direct_allowed(const void *module,size_t bytes,bool dual) {
    return KUI_NATIVE_HEAP_RESTART_DIRECT_ALLOWED && dual &&
        (kui_native_exit_rules_published(module,bytes)&(uint32_t)KUI_NATIVE_HEAP_RESTART_DIRECT_BIT)!=0u;
}
#endif
#if defined(KUI_NATIVE_LATE_ROUTE) && KUI_NATIVE_LATE_ROUTE
/* Whether K-UI may admit a listed late program
 * (docs/cdda-f1-later-round-3-spec.md 3.3): the combined reader only, where
 * it publishes bit 25. Under the late switch only, so that every object
 * built without it reads as before. */
static inline bool kui_native_late_route_allowed(const void *module,size_t bytes,bool dual) {
    return KUI_NATIVE_LATE_ROUTE_ALLOWED && dual &&
        (kui_native_exit_rules_published(module,bytes)&(uint32_t)KUI_NATIVE_LATE_ROUTE_BIT)!=0u;
}
#endif
#if defined(KUI_NATIVE_PD202) && KUI_NATIVE_PD202 && !defined(KUI_NATIVE_PD202_ROUTE)
#define KUI_NATIVE_PD202_ROUTE false
#endif
/* A record of family 12 or higher is for the combined reader only, where the
 * module publishes that family's bit and K-UI knows the rule. Records of the
 * families before them are not this function's to judge. */
static inline bool kui_native_exit_rule_admitted(const void *module,size_t bytes,bool dual,
    uint32_t family) {
    if(family<KUI_VMU_NATIVE_EXIT_RULE_FIRST)return true;
#if defined(KUI_NATIVE_PD202) && KUI_NATIVE_PD202
    /* Rule 26 (docs/cdda-cleopatra-study.md 4.4) has no capability bit: its
     * own is Lake Masters' in a module. Only the launch of a program listed
     * for the pd 2.02 reader's own file admits it. */
    if(family==KUI_VMU_NATIVE_EXIT_PD202_PAIR)return KUI_NATIVE_PD202_ROUTE && dual;
#endif
    return family<=KUI_VMU_NATIVE_EXIT_RULE_LAST &&
        (kui_native_exit_rules_allowed(module,bytes,dual)&KUI_VMU_NATIVE_EXIT_RULE_BIT(family))!=0u;
}
#endif
#endif
