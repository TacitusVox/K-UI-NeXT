/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_VMU_NATIVE_RESOLUTION_CACHE_H
#define KUI_VMU_NATIVE_RESOLUTION_CACHE_H
#include "kui/vmu_native_layout.h"
#include "kui/vmu_native_heap.h"
#include "kui/vmu_native_exit.h"

#define KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES 1024u
#define KUI_VMU_NATIVE_RESOLUTION_CACHE_VERSION 1u
/* Bump whenever discovery/witness/uniqueness or patch-admission semantics
 * change. A compatible struct alone does not make an old proof current. */
#define KUI_VMU_NATIVE_RESOLUTION_DETECTOR_EPOCH 8u
struct kui_vmu_native_resolution {
    struct kui_vmu_native_discovery driver;
    struct kui_vmu_native_layout layout;
    struct kui_vmu_native_heap heap;
    struct kui_vmu_native_heap_call call;
    struct kui_vmu_native_exit exits;
};
/* Both bottom and tail leases require the whole pool to be outside the
 * live program. The GUI can disprove placement from these immutable fields
 * before handing control to the stage. Disjoint spans alone grant no lease. */
/* The pool's first byte, from the call: syMalloc 1.01 (heap family 7)
 * begins at (R4 + 32) & ~31 (docs/cdda-early-sdk-pd107-spec.md 3.4); every
 * other family at the R4 its call passes. The call record keeps R4 and R5. */
static inline uint32_t kui_vmu_native_pool_first(const struct kui_vmu_native_resolution *r) {
#if defined(KUI_NATIVE_PD107) && KUI_NATIVE_PD107
    if(KUI_VMU_NATIVE_HEAP_IS_V101(r->heap.family))
        return KUI_VMU_NATIVE_HEAP_POOL_BEGIN(r->heap.family,r->call.entry_begin);
#endif
    return r->call.entry_begin;
}
#if defined(KUI_NATIVE_VIVA_START) && KUI_NATIVE_VIVA_START
/* Its own cache kind makes a pre-Viva reader miss this long JSR. */
static inline bool kui_native_viva_start(const struct kui_vmu_native_resolution *r) {
    return r->driver.image_bytes==1581356u && r->call.load==0x8c0b1480u;
}
#endif
#if defined(KUI_NATIVE_PD107) && KUI_NATIVE_PD107
/* Whether the whole pool lies in main RAM. The call proof holds R4 + R5 in
 * RAM, so only family 7's pool, 32 bytes higher, can end past it. */
static inline bool kui_vmu_native_pool_in_ram(const struct kui_vmu_native_resolution *r) {
    const uint32_t first=kui_vmu_native_pool_first(r),pool=first&UINT32_C(0x1fffffff);
    const uint32_t alias=first&~UINT32_C(0x1fffffff);
    return (alias==0u || alias==UINT32_C(0x80000000) || alias==UINT32_C(0xa0000000)) &&
        pool>=UINT32_C(0x0c000000) && pool<UINT32_C(0x0d000000) &&
        r->call.entry_bytes<=UINT32_C(0x0d000000)-pool;
}
/* docs/cdda-early-sdk-pd107-round-3-spec.md 3.2, 3.4: family 7's pool that
 * ends exactly at 0D000020, its last 32-byte unit past main RAM (R4 + R5 =
 * 0D000000). The only end past RAM syMalloc 1.01 can be given. */
static inline bool kui_vmu_native_pool_ram_end(const struct kui_vmu_native_resolution *r) {
    const uint32_t first=kui_vmu_native_pool_first(r),pool=first&UINT32_C(0x1fffffff);
    const uint32_t alias=first&~UINT32_C(0x1fffffff);
    return KUI_VMU_NATIVE_HEAP_IS_V101(r->heap.family) &&
        (alias==0u || alias==UINT32_C(0x80000000) || alias==UINT32_C(0xa0000000)) &&
        pool>=UINT32_C(0x0c000000) && pool<UINT32_C(0x0d000000) &&
        r->call.entry_bytes==UINT32_C(0x0d000020)-pool;
}
#endif
static inline bool kui_vmu_native_pool_overlaps_program(const struct kui_vmu_native_resolution *r) {
    const uint32_t physical=UINT32_C(0x1fffffff);
    const uint32_t first=kui_vmu_native_pool_first(r);
    uint32_t program=r->driver.load_address&physical,pool=first&physical;
    uint32_t alias=first&~physical,bytes=r->call.entry_bytes;
#if defined(KUI_NATIVE_PD107) && KUI_NATIVE_PD107
    /* Such a pool is evaluated with its span to the end of RAM (round 3
     * spec 3.4), so one that meets the program is an overlap. */
    if(kui_vmu_native_pool_ram_end(r))bytes-=32u;
#endif
    if((alias!=0u && alias!=UINT32_C(0x80000000) && alias!=UINT32_C(0xa0000000)) ||
       pool<UINT32_C(0x0c000000) || pool>=UINT32_C(0x0d000000) ||
       !bytes || bytes>UINT32_C(0x0d000000)-pool ||
       !r->driver.image_bytes)return false;
    return pool>=program?pool-program<r->driver.image_bytes:program-pool<bytes;
}
/* These two SDK variants require startup and exit witnesses that earlier
 * detached modules cannot replay. Keep their cache records distinguishable. */
static inline bool kui_vmu_native_extended_sdk_proof(const struct kui_vmu_native_resolution *r) {
    return r->exits.family==KUI_VMU_NATIVE_EXIT_EARLY_FIRMWARE_LITERAL_POOL ||
        kui_vmu_native_deferred_maple_startup(r->driver.family,r->call.call,r->layout.initializer_call);
}
/* Complete fresh immutable-image discovery, uniqueness and six-window proof.
 * For an executable without an SDK allocator, a reviewed arena plan for that
 * exact image replaces the allocator proof, and the submit window alone
 * guards its exits (kind 3).
 * Emits canonical little-endian metadata only: no live allocation, SD state,
 * manager snapshot, lease or authority to install anything is serialized.
 * Both output buffers must be disjoint from each other and the image. All
 * APIs leave their outputs untouched on failure. out may be NULL for build. */
bool kui_vmu_native_resolution_cache_build(const void *image,size_t image_bytes,
    uint32_t load,void *wire,size_t wire_bytes,struct kui_vmu_native_resolution *out);
/* GUI only. source must come from hashing the identical, exclusively owned
 * image allocation during this preparation. image_bytes is the independently
 * proven program extent, and may exclude a suffix. No write to the image or
 * checkpoint workspace is permitted between hashing and this call. All fresh
 * discovery checks still run, and ordinary stages hash their own images. */
bool kui_vmu_native_resolution_cache_build_prefixed(const void *image,size_t image_bytes,
    uint32_t load,void *wire,size_t wire_bytes,struct kui_vmu_native_resolution *out,
    const struct kui_sha256_prefix *source);
#if KUI_NATIVE_EXIT_RULES
/* K-UI's launch check only. The build above, and for a program with an SDK
 * allocator whose exit check fails a second pass of that check with the
 * exit rules of the given bits (kui_vmu_native_exit_discover_rules). A
 * result of the second pass is a record of family 12 to 20 and kind 6. A
 * program with the deferred controller start-up gets no second pass. With
 * no bit this is the build above. Nothing else is run twice or changed:
 * the reviewed programs without an SDK allocator keep today's check. */
bool kui_vmu_native_resolution_cache_build_rules(const void *image,size_t image_bytes,
    uint32_t load,void *wire,size_t wire_bytes,struct kui_vmu_native_resolution *out,
    const struct kui_sha256_prefix *source,uint32_t rules);
/* The data-word proof (docs/cdda-data-word-proof.md). With this bit beside
 * at least one rule bit, where both passes above refuse a program that has
 * an SDK allocator and not the deferred start-up, the builder runs the same
 * two checks once more with the literal island proof in every interior scan
 * (kui_vmu_native_exit_discover_proof): first with no rule, then with the
 * rules. *proof (if given) says whether the result came through it. Without
 * the bit this is the call above, and *proof is false. */
#define KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF UINT32_C(0x40000000)
/* Round 3 (docs/cdda-groups-b-d-after-e1-study.md, "The spec", commits 8
 * and 9): with this bit beside the layout rules' (below), the layout
 * proof's D3 and D4 passes as well, raw buffers of any alignment. K-UI passes it only for a
 * reader that publishes bit 30. It is not a rule bit. */
#define KUI_VMU_NATIVE_RESOLUTION_LAYOUT_UNALIGNED UINT32_C(0x20000000)
/* F-1 round 1 (docs/cdda-f1-pool-table.md, 7.3): with this flag, where the
 * data-word proof's bit stands beside at least one rule bit, the reviewed
 * start-up pool rows (kui_vmu_native_heap_start_row) where the ordinary call
 * proof finds no call. It is not a rule bit: the builder takes it off first.
 * K-UI passes it only where its rows are allowed. */
#define KUI_VMU_NATIVE_RESOLUTION_START_ROWS UINT32_C(0x10000000)
/* docs/cdda-early-sdk-spec.md 3.4: with this flag, where the layout proof
 * (with its rules) finds no driver and layout, the pd 1.09 driver's
 * (kui_vmu_native_discover_layout_pd109). It is not a rule bit: the builder
 * takes it off first. K-UI passes it only for a reader that publishes bit
 * 29, with Virtual VMU Off. */
#define KUI_VMU_NATIVE_RESOLUTION_EARLY_SDK UINT32_C(0x08000000)
/* docs/cdda-early-sdk-pd107-spec.md 3.6: with this flag, where the layout
 * proof and the pd 1.09 driver's find nothing, the pd 1.07 driver's
 * (kui_vmu_native_discover_layout_pd107); and where the plain and 2.01
 * scans find no allocator, syMalloc 1.01's (kui_vmu_native_heap_discover_v101).
 * It is not a rule bit: the builder takes it off first. K-UI passes it only
 * for a reader that publishes bit 28, with Virtual VMU Off. */
#define KUI_VMU_NATIVE_RESOLUTION_PD107 UINT32_C(0x04000000)
/* Round B1 (docs/cdda-b1-build-spec.md 4): with this flag, a program with a
 * row in kui_vmu_native_heap_b1_arena_plan's table gets that arena's record
 * and no allocator scan; any other program goes on as without it. It is not
 * a rule bit: the builder takes it off first. K-UI passes it only for the B1
 * reader's own trial rows, and only a build with KUI_NATIVE_B1_ARENA knows it. */
#define KUI_VMU_NATIVE_RESOLUTION_B1_ARENA UINT32_C(0x02000000)
/* The pd 2.02 driver of docs/cdda-cleopatra-study.md 4.4 (family 6): asked
 * only where the layout rules, pd 1.09 and pd 1.07 find nothing. No rule bit
 * either; K-UI asks for it on Cleopatra Fortune's route alone. */
#define KUI_VMU_NATIVE_RESOLUTION_PD202 UINT32_C(0x01000000)
bool kui_vmu_native_resolution_cache_build_proof(const void *image,size_t image_bytes,
    uint32_t load,void *wire,size_t wire_bytes,struct kui_vmu_native_resolution *out,
    const struct kui_sha256_prefix *source,uint32_t rules,bool *proof);
#if defined(KUI_NATIVE_LAYOUT_RULES) && KUI_NATIVE_LAYOUT_RULES
/* The layout rules (docs/cdda-groups-c-d-study.md, Round D-1): the call
 * above, and where the data-word proof's bit stands beside at least one rule
 * bit (where the reviewed second heap start may run), the layout proof's
 * rule passes as well (kui_vmu_native_discover_layout_rules). *layout_rule
 * (if given) names the rule that found the layout, or 0. A record with a
 * rule's layout has the ordinary layout forms: K-UI keeps it apart. */
bool kui_vmu_native_resolution_cache_build_layout(const void *image,size_t image_bytes,
    uint32_t load,void *wire,size_t wire_bytes,struct kui_vmu_native_resolution *out,
    const struct kui_sha256_prefix *source,uint32_t rules,bool *proof,uint32_t *layout_rule);
#if defined(KUI_NATIVE_HEAP_V201) && KUI_NATIVE_HEAP_V201
/* Rule E1 (docs/cdda-e1-allocator-spec.md 3.4): the call above, and with
 * heap_v201, where neither the plain scan nor the reviewed second start
 * finds an allocator, the syMalloc2.01 scan as well (family 5, layout 3).
 * K-UI passes heap_v201 only for a reader that publishes bit 31, with
 * Virtual VMU Off. */
bool kui_vmu_native_resolution_cache_build_heap(const void *image,size_t image_bytes,
    uint32_t load,void *wire,size_t wire_bytes,struct kui_vmu_native_resolution *out,
    const struct kui_sha256_prefix *source,uint32_t rules,bool *proof,uint32_t *layout_rule,bool heap_v201);
#endif
#endif
#endif
/* Encode already completely discovered metadata. This only checks schema;
 * it does NOT certify that discovery took place. A caller that pins this
 * record must independently establish the same complete fresh proof. */
bool kui_vmu_native_resolution_cache_encode(const struct kui_vmu_native_resolution *,
    void *wire,size_t wire_bytes);
/* Verify canonical encoding, schema, epoch and the record's integrity hash.
 * The returned digest is not an authentication certificate. In particular,
 * computing it from an untrusted file does not satisfy replay's trust rule. */
bool kui_vmu_native_resolution_cache_record_digest(const void *wire,size_t wire_bytes,
    uint8_t digest[32]);
/* GUI configuration inspection only: validate canonical encoding, integrity
 * and the current detector epoch, then copy immutable metadata. This does
 * not check any executable bytes, certify discovery, or grant live ownership.
 * It may select a hint for a detached stage, which must still hash its own
 * loaded image and perform all ordinary admission checks. Output is unchanged
 * on failure and must not overlap the wire. */
bool kui_vmu_native_resolution_cache_inspect_config(const void *wire,size_t wire_bytes,
    struct kui_vmu_native_resolution *out);
/* Fast replay requires an INDEPENDENTLY TRUSTED expected digest of a record
 * produced by build (or an equally complete fresh proof). The digest must
 * never be taken from the same untrusted cache file; its storage must not
 * overlap wire, image or out. It may be pinned in the immutable personalized
 * module, or supplied under the launcher's explicit ordinary-config trust.
 * Fresh image SHA256+bytes+load and detector epoch must match exactly. These
 * equalities replay the original complete immutable proof, including every
 * uniqueness check, without rescanning target addresses. Live binding,
 * memory ownership, lifetime and installation guards remain mandatory.
 * A false return is a cache miss: caller may run full discovery normally. */
bool kui_vmu_native_resolution_cache_replay(const void *image,size_t image_bytes,
    uint32_t load,const void *wire,size_t wire_bytes,const uint8_t expected_digest[32],
    struct kui_vmu_native_resolution *out);
/* GUI-only invocation-local variant: fresh_image_digest must have just been
 * computed from these exact immutable image bytes in the same exclusively
 * owned preparation. It must never come from a cache record or another
 * launch. No image write is allowed between hashing and replay. The digest
 * must be disjoint from image, wire, expected_digest and out. All record,
 * schema, epoch and SDK call checks are identical to replay above. Detached
 * stages keep using replay, which hashes their own freshly loaded image. */
bool kui_vmu_native_resolution_cache_replay_hashed(const void *image,size_t image_bytes,
    uint32_t load,const void *wire,size_t wire_bytes,const uint8_t expected_digest[32],
    const uint8_t fresh_image_digest[32],struct kui_vmu_native_resolution *out);
/* Strict path for an untrusted record with no independent digest. Rebuilds
 * the entire proof and compares canonical bytes; intentionally not fast. */
bool kui_vmu_native_resolution_cache_validate_untrusted(const void *image,size_t image_bytes,
    uint32_t load,const void *wire,size_t wire_bytes,struct kui_vmu_native_resolution *out);
#endif
