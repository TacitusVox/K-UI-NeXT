/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_VMU_NATIVE_EXIT_H
#define KUI_VMU_NATIVE_EXIT_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "kui/vmu_native_patch.h"
#define KUI_VMU_NATIVE_EXIT_VERSION 2u
#define KUI_VMU_NATIVE_EXIT_FAMILY 1u
#define KUI_VMU_NATIVE_EXIT_PVR_CLEAR 2u
#define KUI_VMU_NATIVE_EXIT_PVR_COMPACT 3u
#define KUI_VMU_NATIVE_EXIT_PAIR_ONLY 4u
#define KUI_VMU_NATIVE_EXIT_TERMINAL_DISPATCH 5u
#define KUI_VMU_NATIVE_EXIT_CRT_BOOTSTRAP 6u
/* pd 1.46 (syBt 1.04): two adjacent exits sharing one BIOS-vector literal.
 * The first is only eight bytes long, so it takes an eight-byte head that
 * jumps through the second exit's standard veneer literal. */
#define KUI_VMU_NATIVE_EXIT_EARLY_PAIR 7u
/* The same early pair plus the complete compact executable loader and its
 * sole bootstrap thunk. Intercept the loader before file reads or cleanup. */
#define KUI_VMU_NATIVE_EXIT_EARLY_COMPACT 8u
#define KUI_VMU_NATIVE_EXIT_FIRMWARE_CHECK 9u
#define KUI_VMU_NATIVE_EXIT_EARLY_FIRMWARE_CHECK 10u
/* Same hooks as EARLY_FIRMWARE_CHECK, with a separately proved SDK literal pool. */
#define KUI_VMU_NATIVE_EXIT_EARLY_FIRMWARE_LITERAL_POOL 11u
/* Exit rules (docs/cdda-group-b-exit-study.md, "Round 1's spec"). K-UI's
 * second pass admits a program through exactly one rule and gives its record
 * the rule's own family. A rule is never changed under its number: a changed
 * rule takes the next free family and bit.
 * KUI_NATIVE_EXIT_RULE_FORMS: this build knows the record forms of families
 * 12 and higher (the rows, the window, record kind 6). Off by default, so
 * every module without it is preprocessed as before.
 * KUI_NATIVE_EXIT_RULES: this build also holds the rules' code and the second
 * pass. K-UI and host tests only; never a reader's recipe. */
#ifndef KUI_NATIVE_EXIT_RULE_FORMS
#define KUI_NATIVE_EXIT_RULE_FORMS 0
#endif
#ifndef KUI_NATIVE_EXIT_RULES
#define KUI_NATIVE_EXIT_RULES 0
#endif
#if KUI_NATIVE_EXIT_RULES && !KUI_NATIVE_EXIT_RULE_FORMS
#error "The exit rules need the record forms (KUI_NATIVE_EXIT_RULE_FORMS=1)"
#endif
/* Rule a: a PVR pair with no loader and no firmware check. */
#define KUI_VMU_NATIVE_EXIT_PVR_PAIR_ONLY 12u
/* Rule b: a PVR pair beside the ordinary loader. */
#define KUI_VMU_NATIVE_EXIT_PVR_PAIR_LOADER 13u
/* Rule c: the early pair beside the ordinary loader. */
#define KUI_VMU_NATIVE_EXIT_EARLY_LOADER 14u
/* Rule d: a PVR pair, the compact loader and the firmware check. */
#define KUI_VMU_NATIVE_EXIT_PVR_COMPACT_FIRMWARE 15u
/* Rule e: the ordinary pair and loader, the loader's unused halfword ffff. */
#define KUI_VMU_NATIVE_EXIT_FAMILY_FILL 16u
/* Rule f: a PVR pair and loader, one data word of the loader's own table. */
#define KUI_VMU_NATIVE_EXIT_PVR_CLEAR_POOL 17u
/* Round 3 (docs/cdda-groups-b-d-after-e1-study.md, "The spec"). Rule g: the
 * ordinary pair beside the compact loader. */
#define KUI_VMU_NATIVE_EXIT_PAIR_COMPACT 18u
/* Rule h: the ordinary pair and one restart routine, no loader. */
#define KUI_VMU_NATIVE_EXIT_PAIR_RESTART 19u
/* Rule i: rule h's arrangement with the firmware check. */
#define KUI_VMU_NATIVE_EXIT_PAIR_FIRMWARE_RESTART 20u
#define KUI_VMU_NATIVE_EXIT_RULE_FIRST KUI_VMU_NATIVE_EXIT_PVR_PAIR_ONLY
#if defined(KUI_NATIVE_PD107) && KUI_NATIVE_PD107
#if !KUI_NATIVE_EXIT_RULE_FORMS
#error "KUI_NATIVE_PD107 needs the exit rule forms (KUI_NATIVE_EXIT_RULE_FORMS=1)"
#endif
/* docs/cdda-early-sdk-pd107-spec.md 3.5, rule bit 9: syBt 1.01's exit pair
 * (the pd 1.07 programs). Two 18-byte exits, 18 bytes apart; no loader. */
#define KUI_VMU_NATIVE_EXIT_PD107_PAIR 21u
#if defined(KUI_NATIVE_PD202) && KUI_NATIVE_PD202
/* docs/cdda-cleopatra-study.md 1.4: Cleopatra Fortune's exit pair. The
 * second entry 58 bytes after the first; no loader. Bit 14 is a rule bit of
 * the record builder only: in a module's capability word that bit is Lake
 * Masters', so no module publishes this family. */
#define KUI_VMU_NATIVE_EXIT_PD202_PAIR 26u
#endif
#if (defined(KUI_NATIVE_EXIT_J) && KUI_NATIVE_EXIT_J) || KUI_NATIVE_BURRRN || (defined(KUI_NATIVE_V8J) && KUI_NATIVE_V8J) || \
    (defined(KUI_NATIVE_PD202) && KUI_NATIVE_PD202)
#if defined(KUI_NATIVE_EXIT_J) && KUI_NATIVE_EXIT_J
/* Rule j. Ordinary pair with the compact loader and firmware check. */
#define KUI_VMU_NATIVE_EXIT_PAIR_COMPACT_FIRMWARE 22u
#endif
#if KUI_NATIVE_BURRRN
#define KUI_VMU_NATIVE_EXIT_BURRRN 24u
#endif
#if defined(KUI_NATIVE_V8J) && KUI_NATIVE_V8J
/* Early pair and two post-initialization restart entries. Bit 13. */
#define KUI_VMU_NATIVE_EXIT_V8J 25u
#endif
#if defined(KUI_NATIVE_PD202) && KUI_NATIVE_PD202
#define KUI_VMU_NATIVE_EXIT_RULE_LAST KUI_VMU_NATIVE_EXIT_PD202_PAIR
#elif defined(KUI_NATIVE_V8J) && KUI_NATIVE_V8J
#define KUI_VMU_NATIVE_EXIT_RULE_LAST KUI_VMU_NATIVE_EXIT_V8J
#elif KUI_NATIVE_BURRRN
#define KUI_VMU_NATIVE_EXIT_RULE_LAST KUI_VMU_NATIVE_EXIT_BURRRN
#elif defined(KUI_NATIVE_EXIT_J) && KUI_NATIVE_EXIT_J
#define KUI_VMU_NATIVE_EXIT_RULE_LAST KUI_VMU_NATIVE_EXIT_PAIR_COMPACT_FIRMWARE
#endif
#else
#define KUI_VMU_NATIVE_EXIT_RULE_LAST KUI_VMU_NATIVE_EXIT_PD107_PAIR
#endif
#else
#define KUI_VMU_NATIVE_EXIT_RULE_LAST KUI_VMU_NATIVE_EXIT_PAIR_FIRMWARE_RESTART
#endif
/* A rule's bit, in the module's record and in K-UI's own set. */
#define KUI_VMU_NATIVE_EXIT_RULE_BIT(family) (UINT32_C(1)<<((family)-KUI_VMU_NATIVE_EXIT_RULE_FIRST))
#define KUI_VMU_NATIVE_EXIT_ENTRIES 4u
struct kui_vmu_native_exit {
    uint32_t version,bytes,family,load,image_bytes,count;
    /* Terminal entry patches: SDK exit, cleanup/exit, executable loader,
     * and (CRT_BOOTSTRAP only) a separately proved CRT bootstrap entry.
     * Every entry has a 12-byte safe window except the first early-pair
     * entry, which has an eight-byte head. PVR variants may have a
     * halfword-aligned cleanup/exit entry; installers must encode their
     * PC-relative terminal literal for that actual alignment. */
    uint32_t entries[KUI_VMU_NATIVE_EXIT_ENTRIES];
    uint32_t bios_vector_literal;
    /* The family tag selects the meaning of this wire-compatible word.
     * TERMINAL_DISPATCH has the two ordinary SDK exits plus a separately
     * proved fatal allocator handler in entries[2]. It has no exec thunk. */
    union {
        uint32_t exec_thunk;
        struct {uint32_t table;} terminal_dispatch;
    };
    uint32_t cleanup;
};
/* One canonical family/count contract shared by cache and runtime admission.
 * Unused entries must be zero; the fourth entry is never an inferred hook. */
static inline bool kui_vmu_native_exit_shape_valid(const struct kui_vmu_native_exit *e) {
    if(!e || e->version!=KUI_VMU_NATIVE_EXIT_VERSION || e->bytes!=sizeof(*e)) return false;
#if defined(KUI_NATIVE_PD202) && KUI_NATIVE_PD202
    /* The table's word is 16 bits and every bit is in use: family 26 has its
     * own line. A pair, 58 bytes apart, and no other word. */
    if(e->family==KUI_VMU_NATIVE_EXIT_PD202_PAIR)
        return e->count==2u && e->entries[0] && e->entries[1]==e->entries[0]+58u &&
            !e->entries[2] && !e->entries[3] && !e->exec_thunk;
#endif
    /* This immutable policy table factors the repeated count/unused-word
     * checks. It is not a discovery table: every admitted code body, literal
     * consumer and patch window is still independently proved in the image.
     * Zero-field bits name entries[2], exec_thunk and entries[3], respectively.
     * Each row constrains only the bits in its mask; the other words retain
     * their family's existing meaning. Pair/compact flags add role relations. */
#if KUI_NATIVE_EXIT_RULE_FORMS
    /* The rule families fix more of the record than the rows before them:
     * the distance between the pair's two entries (PVRPAIR 54, PAIR48 48,
     * PAIRED 8) and between the loader and its thunk (THUNK106, THUNK112,
     * COMPACT 76). Each of the three pair flags wants a first entry. */
    enum { THIRD=1u,THUNK=2u,FOURTH=4u,PAIRED=512u,COMPACT=1024u,
        PVRPAIR=2048u,THUNK106=4096u,PAIR48=8192u,THUNK112=16384u
#if KUI_NATIVE_PD107
        /* pd 1.07 (family 21): the second entry 18 bytes after the first. */
        ,PAIR18=32768u
#endif
        };
#else
    enum { THIRD=1u,THUNK=2u,FOURTH=4u,PAIRED=512u,COMPACT=1024u };
#endif
#define KUI_EXIT_SHAPE_WORD(count,mask,zero,flags) \
    ((uint16_t)((count)|((mask)<<3)|((zero)<<6)|(flags)))
    static const uint16_t kui_vmu_native_exit_shape_words[]={
        KUI_EXIT_SHAPE_WORD(3u,FOURTH,FOURTH,0u), /* ordinary SDK loader */
        KUI_EXIT_SHAPE_WORD(3u,FOURTH,FOURTH,0u), /* PVR-clear loader */
        KUI_EXIT_SHAPE_WORD(3u,FOURTH,FOURTH,0u), /* compact PVR loader */
        KUI_EXIT_SHAPE_WORD(2u,THIRD|THUNK|FOURTH,THIRD|THUNK|FOURTH,0u),
        KUI_EXIT_SHAPE_WORD(3u,THIRD|THUNK|FOURTH,FOURTH,0u), /* terminal dispatch */
        KUI_EXIT_SHAPE_WORD(4u,FOURTH,0u,0u), /* additional CRT entry */
        KUI_EXIT_SHAPE_WORD(2u,THIRD|THUNK|FOURTH,THIRD|THUNK|FOURTH,PAIRED),
        KUI_EXIT_SHAPE_WORD(3u,THIRD|FOURTH,FOURTH,PAIRED|COMPACT),
        KUI_EXIT_SHAPE_WORD(3u,THIRD|THUNK|FOURTH,THUNK|FOURTH,0u),
        KUI_EXIT_SHAPE_WORD(3u,THIRD|THUNK|FOURTH,THUNK|FOURTH,PAIRED),
        KUI_EXIT_SHAPE_WORD(3u,THIRD|THUNK|FOURTH,THUNK|FOURTH,PAIRED)
#if KUI_NATIVE_EXIT_RULE_FORMS
        ,KUI_EXIT_SHAPE_WORD(2u,THIRD|THUNK|FOURTH,THIRD|THUNK|FOURTH,PVRPAIR), /* 12 */
        KUI_EXIT_SHAPE_WORD(3u,THIRD|THUNK|FOURTH,FOURTH,PVRPAIR|THUNK106),    /* 13 */
        KUI_EXIT_SHAPE_WORD(3u,THIRD|THUNK|FOURTH,FOURTH,PAIRED|THUNK106),     /* 14 */
        KUI_EXIT_SHAPE_WORD(4u,THIRD|THUNK|FOURTH,0u,PVRPAIR|COMPACT),         /* 15 */
        KUI_EXIT_SHAPE_WORD(3u,THIRD|THUNK|FOURTH,FOURTH,PAIR48|THUNK106),     /* 16 */
        KUI_EXIT_SHAPE_WORD(3u,THIRD|THUNK|FOURTH,FOURTH,PVRPAIR|THUNK112),    /* 17 */
        KUI_EXIT_SHAPE_WORD(3u,THIRD|THUNK|FOURTH,FOURTH,PAIR48|COMPACT),      /* 18 */
        KUI_EXIT_SHAPE_WORD(3u,THIRD|THUNK|FOURTH,THUNK|FOURTH,PAIR48),        /* 19 */
        KUI_EXIT_SHAPE_WORD(4u,THIRD|THUNK|FOURTH,THUNK,PAIR48)                /* 20 */
#if KUI_NATIVE_PD107
        ,KUI_EXIT_SHAPE_WORD(2u,THIRD|THUNK|FOURTH,THIRD|THUNK|FOURTH,PAIR18) /* 21 */
#if defined(KUI_NATIVE_EXIT_J) && KUI_NATIVE_EXIT_J
        ,KUI_EXIT_SHAPE_WORD(4u,THIRD|THUNK|FOURTH,0u,PAIR48|COMPACT)           /* 22 */
#elif KUI_NATIVE_BURRRN
        ,0u /* family 22 is not offered here */
#endif
#if KUI_NATIVE_BURRRN
        ,0u, /* family 23 is not offered here */
        KUI_EXIT_SHAPE_WORD(3u,THIRD|THUNK|FOURTH,FOURTH,PAIRED|THUNK106) /* 24 */
#endif
#if defined(KUI_NATIVE_V8J) && KUI_NATIVE_V8J
        ,[24]=KUI_EXIT_SHAPE_WORD(4u,THIRD|THUNK|FOURTH,THUNK,PAIRED)
#endif
#endif
#endif
    };
#undef KUI_EXIT_SHAPE_WORD
    uint32_t family=e->family-1u;
    if(family>=sizeof(kui_vmu_native_exit_shape_words)/sizeof(kui_vmu_native_exit_shape_words[0])) return false;
    uint32_t shape=kui_vmu_native_exit_shape_words[family];
#if KUI_NATIVE_BURRRN || (defined(KUI_NATIVE_V8J) && KUI_NATIVE_V8J)
    if(!shape) return false; /* the families not offered here */
#endif
    if(e->count!=(shape&7u)) return false;
    uint32_t zero=(!e->entries[2])|((!e->exec_thunk)<<1)|((!e->entries[3])<<2);
    if((zero&((shape>>3)&7u))!=((shape>>6)&7u)) return false;
    if((shape&PAIRED) && (!e->entries[0] || e->entries[1]!=e->entries[0]+8u)) return false;
#if KUI_NATIVE_EXIT_RULE_FORMS
    if((shape&PVRPAIR) && (!e->entries[0] || e->entries[1]!=e->entries[0]+54u)) return false;
    if((shape&PAIR48) && (!e->entries[0] || e->entries[1]!=e->entries[0]+48u)) return false;
    if((shape&THUNK106) && e->exec_thunk!=e->entries[2]+106u) return false;
    if((shape&THUNK112) && e->exec_thunk!=e->entries[2]+112u) return false;
#if KUI_NATIVE_PD107
    if((shape&PAIR18) && (!e->entries[0] || e->entries[1]!=e->entries[0]+18u)) return false;
#endif
#endif
    return !(shape&COMPACT) || e->exec_thunk==e->entries[2]+76u;
}
/* Bytes a hook replaces at entry i: twelve, except the early pair's first
 * entry, whose eight-byte head ends where the second entry's veneer begins. */
static inline uint32_t kui_vmu_native_exit_window(const struct kui_vmu_native_exit *e,unsigned i) {
    return (e->family==KUI_VMU_NATIVE_EXIT_EARLY_PAIR ||
        e->family==KUI_VMU_NATIVE_EXIT_EARLY_COMPACT ||
        e->family==KUI_VMU_NATIVE_EXIT_EARLY_FIRMWARE_CHECK ||
        e->family==KUI_VMU_NATIVE_EXIT_EARLY_FIRMWARE_LITERAL_POOL
#if KUI_NATIVE_EXIT_RULE_FORMS
        || e->family==KUI_VMU_NATIVE_EXIT_EARLY_LOADER
#if KUI_NATIVE_BURRRN
        || e->family==KUI_VMU_NATIVE_EXIT_BURRRN
#endif
#if defined(KUI_NATIVE_V8J) && KUI_NATIVE_V8J
        || e->family==KUI_VMU_NATIVE_EXIT_V8J
#endif
#endif
        ) && !i?8u:12u;
}
#ifndef KUI_NATIVE_DISC_CHECK_PASS
#define KUI_NATIVE_DISC_CHECK_PASS 0
#endif
#if KUI_NATIVE_DISC_CHECK_PASS
/* docs/cdda-disc-check-a1-spec.md 3.2: whether a reader patches entry i.
 * The pair's second routine is the BIOS disc check (function 2), which the
 * low resident answers; the early pair's eight-byte head borrows its
 * veneer, and function 1 reaches the resident too. */
static inline bool kui_vmu_native_exit_hooked(const struct kui_vmu_native_exit *e,unsigned i) {
    return i>=2u || (i==0u && kui_vmu_native_exit_window(e,0u)!=8u);
}
#endif
/* Fresh immutable-image discovery for three strict SDK exit/exec shapes or
 * an exact legacy pair with no additional encoded firmware consumers and no
 * reviewed loader prologue. PAIR_ONLY returns count=2, entries[2]=0 and
 * exec_thunk=0. TERMINAL_DISPATCH returns count=3 with a separately proved
 * fatal allocator handler and a tagged alternate dispatch table; it cannot
 * authorize that table before the fatal handler is terminally intercepted.
 * CRT_BOOTSTRAP returns count=4: the three ordinary SDK entries and the
 * complete extra bootstrap entry, before its stack/FPSCR/BSS changes.
 * EARLY_COMPACT returns count=3, retaining the early pair's eight-byte first
 * head and a separately proved compact loader entry. Its complete body/pool
 * has no encoded outside entry except the entry and its proved tail thunk;
 * malformed loaders cannot fall back to the early pair-only contract.
 * Other families return count=3. The complete admitted
 * exit/cleanup/loader shapes and decoded platform literals must agree;
 * additional encoded PC-relative BIOS-vector/bootstrap consumers are refused.
 * Every returned entry window passes the conservative interior-target guard.
 * Does not install hooks or prove arbitrary synthesized/indirect control flow.
 * Caller must terminally intercept all returned entries before gameplay. Out
 * clears on failure except overlapping image/output, which is untouched. */
#if defined(KUI_NATIVE_CRT_ZERO_BSS) && KUI_NATIVE_CRT_ZERO_BSS
/* E2: whether a family 19 or 20 record's restart routine clears from inside the image. */
bool kui_vmu_native_exit_crt_zero_bss(const void *image,size_t bytes,const struct kui_vmu_native_exit *);
#endif
bool kui_vmu_native_exit_discover(const void *image,size_t bytes,uint32_t load,
    struct kui_vmu_native_exit *out);
/* Rebind the early SDK's terminal heads and bounded literal-pool witnesses
 * against an exact image on trusted cache replay. Full discovery additionally
 * checks the complete image for other terminals and incoming references. */
bool kui_vmu_native_exit_literal_pool_valid(const void *,size_t,const struct kui_vmu_native_exit *);
/* The same complete discovery, with up to five additional disjoint patch
 * windows checked in the exit windows' immutable-image pass. No checks are
 * omitted: every returned exit and every caller window passes one combined
 * interior-target guard. Additional-window/output overlap is refused without
 * writes, like image/output overlap. */
bool kui_vmu_native_exit_discover_guarded(const void *image,size_t bytes,uint32_t load,
    const struct kui_vmu_native_patch_window *additional,size_t count,
    struct kui_vmu_native_exit *out);
#if KUI_NATIVE_EXIT_RULES
/* K-UI's second pass, for a program the function above refused. The same
 * complete check with the rules of the given bits allowed. It succeeds only
 * where the result came through exactly one of them, and returns that rule's
 * family (12 to 20). With no bit it refuses. Everything a rule does not name
 * is checked as above; out and overlap behave as above. */
bool kui_vmu_native_exit_discover_rules(const void *image,size_t bytes,uint32_t load,
    const struct kui_vmu_native_patch_window *additional,size_t count,uint32_t rules,
    struct kui_vmu_native_exit *out);
/* The data-word proof pass (docs/cdda-data-word-proof.md), for a program
 * both calls above refused: the same complete check with every interior scan
 * using the literal island proof. With no rule bit it is the first call's
 * check (an ordinary family); with bits it is the second call's (exactly one
 * rule, its family). Out and overlap behave as above. */
#if KUI_NATIVE_ISLAND_PAIR
bool kui_vmu_native_exit_pair_image(const uint8_t sha256[32],size_t bytes);
bool kui_vmu_native_exit_discover_pair(const void *,size_t,uint32_t load,
    const struct kui_vmu_native_patch_window *,size_t count,uint32_t rules,
    const uint8_t sha256[32],struct kui_vmu_native_exit *out);
#endif
bool kui_vmu_native_exit_discover_proof(const void *image,size_t bytes,uint32_t load,
    const struct kui_vmu_native_patch_window *additional,size_t count,uint32_t rules,
    struct kui_vmu_native_exit *out);
#if defined(KUI_NATIVE_B2_ARENA) && KUI_NATIVE_B2_ARENA
/* Round B2 (docs/cdda-b2-build.md): today's check for South Park Rally (US)
 * alone, with the one load of the boot entry in its own start-up passed by.
 * The result is the ordinary early pair's. */
bool kui_vmu_native_exit_discover_rally(const void *image,size_t bytes,uint32_t load,
    const struct kui_vmu_native_patch_window *additional,size_t count,
    const uint8_t sha256[32],struct kui_vmu_native_exit *out);
#if defined(KUI_NATIVE_MK_GOLD) && KUI_NATIVE_MK_GOLD
/* The same for Mortal Kombat Gold (US), either version
 * (docs/cdda-mk-gold-study.md). The result is the ordinary early pair's. */
bool kui_vmu_native_exit_discover_mk_gold(const void *image,size_t bytes,uint32_t load,
    const struct kui_vmu_native_patch_window *additional,size_t count,
    const uint8_t sha256[32],struct kui_vmu_native_exit *out);
#endif
#if defined(KUI_NATIVE_EXIT_LEFTOVER) && KUI_NATIVE_EXIT_LEFTOVER
/* Sydney 2000 (docs/stragglers-for-3.0-study.md, 3): today's check, with the
 * one load of the boot entry passed by that lies in a second start-up
 * routine which nothing leads to. The result is the ordinary early pair's. */
bool kui_vmu_native_exit_discover_leftover(const void *image,size_t bytes,uint32_t load,
    const struct kui_vmu_native_patch_window *additional,size_t count,struct kui_vmu_native_exit *out);
#endif
/* The rules' check for Virtual-On (US) alone, under rule g's bit and family:
 * the data pool that refuses it is proved beside the earlier pool that one
 * apparent load of it comes from. */
bool kui_vmu_native_exit_discover_half(const void *image,size_t bytes,uint32_t load,
    const struct kui_vmu_native_patch_window *additional,size_t count,uint32_t rules,
    const uint8_t sha256[32],struct kui_vmu_native_exit *out);
#endif
#endif
#endif
