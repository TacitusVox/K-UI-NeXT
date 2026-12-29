/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_VMU_NATIVE_DISCOVERY_H
#define KUI_VMU_NATIVE_DISCOVERY_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define KUI_VMU_NATIVE_DISCOVERY_VERSION 1u
#define KUI_VMU_NATIVE_FAMILY_UNIFORM_V1 1u
/* pd 1.46 (Shinobi 1.41-1.43): the same submit, consumer, gate and ready code.
 * Its Maple server does not mask interrupts: it takes the driver lock with
 * TAS.B and sets a busy word, and the API wrappers may run it at their own
 * interrupt level. The lock pointer stays the image's cached one, and the
 * server entry is completion_call-0x3a instead of -0x4a. Discovery selects it only from
 * the exact server entry and lock helper; every other image is UNIFORM_V1. */
#define KUI_VMU_NATIVE_FAMILY_EARLY_V1 2u
/* The same early server, with a separately proved startup normalizer that
 * stores the lock byte's P2 pointer before its unique heap-init call. The
 * cold SDK gate must retire both idle aliases before the first TAS. */
#define KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1 3u
#ifndef KUI_NATIVE_EARLY_SDK
#define KUI_NATIVE_EARLY_SDK 0
#endif
/* docs/cdda-early-sdk-spec.md 3.2: pd 1.09 (the early SDK). Its submit
 * window sits at 2 mod 4, the server runs at the caller's level, the
 * manager's offsets are 8 lower, the start value is R13 and it has no
 * light-gun flag. Its lock cell holds the lock cell + 4, as family 2.
 * Only K-UI with KUI_NATIVE_EARLY_SDK_DISCOVERY builds such a record; a
 * reader without KUI_NATIVE_EARLY_SDK refuses it at schema(). */
#define KUI_VMU_NATIVE_FAMILY_PD109_V1 4u
#ifndef KUI_NATIVE_PD107
#define KUI_NATIVE_PD107 0
#endif
/* docs/cdda-early-sdk-pd107-spec.md 3.2: pd 1.07 (the PenPen discs). The
 * pd 1.09 driver with its window's MOV.W loads one word apart: every
 * family-4 helper is the same for it, and it arms family 4's tail. Only
 * K-UI with KUI_NATIVE_PD107_DISCOVERY builds such a record; a reader
 * without KUI_NATIVE_PD107 refuses it at schema(). */
#define KUI_VMU_NATIVE_FAMILY_PD107_V1 5u
#if KUI_NATIVE_PD107 && (!KUI_NATIVE_EARLY_SDK || !defined(KUI_NATIVE_HEAP_V201) || !KUI_NATIVE_HEAP_V201 || \
    !defined(KUI_NATIVE_EXIT_RULE_FORMS) || !KUI_NATIVE_EXIT_RULE_FORMS)
#error "KUI_NATIVE_PD107 needs KUI_NATIVE_EARLY_SDK, KUI_NATIVE_HEAP_V201 and KUI_NATIVE_EXIT_RULE_FORMS"
#endif
#ifndef KUI_NATIVE_PD202
#define KUI_NATIVE_PD202 0
#endif
/* docs/cdda-cleopatra-study.md 4.2: pd 2.02 (Cleopatra Fortune). Full
 * manager offsets, an uncached lock pointer, a light-gun flag and a server
 * at level 15. Its submit window sits at 2 mod 4 and makes its own values:
 * no R12 or R14 fact. Its gate loads the MMIO base in R3. Only K-UI with
 * KUI_NATIVE_PD202_DISCOVERY builds such a record; a reader without
 * KUI_NATIVE_PD202 refuses it at schema(). */
#define KUI_VMU_NATIVE_FAMILY_PD202_V1 6u
#if KUI_NATIVE_PD202 && !KUI_NATIVE_PD107
#error "KUI_NATIVE_PD202 needs KUI_NATIVE_PD107 and what that needs"
#endif
static inline bool kui_vmu_native_early_server(uint32_t family) {
    return family-KUI_VMU_NATIVE_FAMILY_EARLY_V1<2u;
}
static inline bool kui_vmu_native_family_valid(uint32_t family) {
#if KUI_NATIVE_PD202
    return family-KUI_VMU_NATIVE_FAMILY_UNIFORM_V1<6u;
#elif KUI_NATIVE_PD107
    return family-KUI_VMU_NATIVE_FAMILY_UNIFORM_V1<5u;
#elif KUI_NATIVE_EARLY_SDK
    return family-KUI_VMU_NATIVE_FAMILY_UNIFORM_V1<4u;
#else
    return family-KUI_VMU_NATIVE_FAMILY_UNIFORM_V1<3u;
#endif
}
/* Each helper gives today's value for families 1 to 3. With the switch off
 * each is a macro of today's expression, which evaluates its argument
 * exactly as today's code did, so every other reader keeps its bytes. */
#if KUI_NATIVE_EARLY_SDK
#if KUI_NATIVE_PD107
/* pd 1.09 or pd 1.07: the same helpers (spec 3.2); the window alone is
 * pd 1.07's own. */
static inline bool kui_vmu_native_pd109(uint32_t family) {
    return family==KUI_VMU_NATIVE_FAMILY_PD109_V1 || family==KUI_VMU_NATIVE_FAMILY_PD107_V1;
}
static inline bool kui_vmu_native_pd107(uint32_t family) {
    return family==KUI_VMU_NATIVE_FAMILY_PD107_V1;
}
#else
static inline bool kui_vmu_native_pd109(uint32_t family) {
    return family==KUI_VMU_NATIVE_FAMILY_PD109_V1;
}
#define kui_vmu_native_pd107(family) false
#endif
/* The server runs at its caller's interrupt level (pd 1.46 and pd 1.09). */
static inline bool kui_vmu_native_caller_level_server(uint32_t family) {
    return kui_vmu_native_pd109(family) || kui_vmu_native_early_server(family);
}
/* Bytes to take off each manager offset. */
static inline uint32_t kui_vmu_native_manager_shift(uint32_t family) {
    return kui_vmu_native_pd109(family)?8u:0u;
}
static inline bool kui_vmu_native_has_gun(uint32_t family) {
    return !kui_vmu_native_pd109(family);
}
/* No coherence gate: the lock keeps its cached pointer (families 2 and 4). */
static inline bool kui_vmu_native_cached_lock(uint32_t family) {
    return family==KUI_VMU_NATIVE_FAMILY_EARLY_V1 || kui_vmu_native_pd109(family);
}
#if KUI_NATIVE_PD202
static inline bool kui_vmu_native_pd202(uint32_t family) {
    return family==KUI_VMU_NATIVE_FAMILY_PD202_V1;
}
#else
#define kui_vmu_native_pd202(family) false
#endif
/* The submit window's place in its long word: 2 mod 4 for pd 1.09, pd 1.07
 * and pd 2.02. */
#define kui_vmu_native_submit_phase(family) \
    ((kui_vmu_native_pd109(family) || kui_vmu_native_pd202(family))?2u:0u)
#if KUI_NATIVE_PD202
/* The submit's start value and the register that names the manager cell. pd
 * 2.02 has neither: its window's own MOV #1 and literal, which the stage
 * checks word for word, make both, so the frame gives today's answer for
 * families 1 to 5 and the window's for family 6. */
#define kui_vmu_native_start_value(frame,family) \
    (kui_vmu_native_pd202(family)?1u:kui_vmu_native_pd109(family)?(frame)->r13:(frame)->r12)
#define kui_vmu_native_manager_register(frame,driver) \
    (kui_vmu_native_pd202((driver).family)?(driver).manager_cell:(frame)->r14)
#else
/* The submit's start value: R13 for pd 1.09, R12 otherwise. Any frame
 * with r12 and r13 fields. */
#define kui_vmu_native_start_value(frame,family) \
    (kui_vmu_native_pd109(family)?(frame)->r13:(frame)->r12)
#define kui_vmu_native_manager_register(frame,driver) ((frame)->r14)
#endif
#else
#define kui_vmu_native_pd202(family) false
#define kui_vmu_native_manager_register(frame,driver) ((frame)->r14)
#define kui_vmu_native_pd109(family) false
#define kui_vmu_native_pd107(family) false
#define kui_vmu_native_caller_level_server(family) kui_vmu_native_early_server(family)
#define kui_vmu_native_manager_shift(family) 0u
#define kui_vmu_native_has_gun(family) true
#define kui_vmu_native_cached_lock(family) ((family)==KUI_VMU_NATIVE_FAMILY_EARLY_V1)
#define kui_vmu_native_start_value(frame,family) ((frame)->r12)
#endif
/* An ABI discriminator for a separately proved early-P2 startup that calls
 * two additional setup routines between heap and Maple initialization. */
static inline bool kui_vmu_native_deferred_maple_startup(uint32_t family,uint32_t heap_call,uint32_t maple_call) {
    return family==KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1 && maple_call>heap_call && maple_call-heap_call==44u;
}
/* Bytes from the Maple server entry to its completion call. */
static inline uint32_t kui_vmu_native_server_span(uint32_t family) {
    return kui_vmu_native_pd202(family)?0x64u:kui_vmu_native_pd109(family)?0x38u:
        kui_vmu_native_early_server(family)?0x3au:0x4au;
}
/* The register the gate and ready code load the MMIO base in: R12 or R13,
 * and R3 for pd 2.02 alone. */
#define kui_vmu_native_gate_register_valid(d) \
    (kui_vmu_native_pd202((d)->family)?(d)->gate_register==3u: \
     ((d)->gate_register==12u || (d)->gate_register==13u))
/* Discovery is never authority to patch or reserve game RAM. These three
 * capabilities must be supplied independently on every actual launch. */
#define KUI_VMU_NATIVE_NEEDS_MEMORY 1u
#define KUI_VMU_NATIVE_NEEDS_LIVE_STATE 2u
#define KUI_VMU_NATIVE_NEEDS_LIFETIME 4u
#define KUI_VMU_NATIVE_REQUIREMENTS 7u
enum kui_vmu_native_discovery_result {
    KUI_VMU_NATIVE_NOT_FOUND=0, KUI_VMU_NATIVE_RESOLVED=1,
    KUI_VMU_NATIVE_INVALID=-1, KUI_VMU_NATIVE_AMBIGUOUS=-2,
    KUI_VMU_NATIVE_INCOMPLETE=-3
};
/* Native fixed-width cache payload. An outer file codec must encode its
 * fields explicitly; do not serialize compiler-dependent struct layouts.
 * Preserve original U0/P1/P2 pointer values; code locations use load alias. */
struct kui_vmu_native_discovery {
    uint32_t version,bytes,family,image_bytes,load_address,requirements;
    uint32_t submit,resume,initializer,manager_cell,manager_initial,lock_cell;
    uint32_t completion_slot,completion_call,consumer,gate,ready,gate_register;
    uint8_t image_sha256[32];
};
/* The lock pointer the initializer leaves in the lock cell: pd 1.50 stores
 * the P2 alias of the byte after the cell; pd 1.46 keeps the image's own
 * cached pointer, lock_cell+4 in the literal's U0 or P1 area. */
static inline uint32_t kui_vmu_native_lock_pointer(const struct kui_vmu_native_discovery *d) {
    return kui_vmu_native_cached_lock(d->family)?d->lock_cell+4u:
        ((d->lock_cell&UINT32_C(0x1fffffff))+4u)|UINT32_C(0xa0000000);
}
/* Immutable loaded executable only; no MMIO access, game calls or writes.
 * Bounded to12MiB. Failure clears out except invalid overlapping buffers,
 * which are untouched. Exactly one complete candidate required. */
enum kui_vmu_native_discovery_result kui_vmu_native_discover(
    const void *image,size_t bytes,uint32_t load,struct kui_vmu_native_discovery *out);
struct kui_sha256_prefix;
/* GUI fresh discovery on the same exclusively owned, immutable source buffer.
 * A missing set of marks runs ordinary hashing. */
enum kui_vmu_native_discovery_result kui_vmu_native_discover_prefixed(
    const void *image,size_t bytes,uint32_t load,struct kui_vmu_native_discovery *out,
    const struct kui_sha256_prefix *source);
#if defined(KUI_NATIVE_EARLY_SDK_DISCOVERY) && KUI_NATIVE_EARLY_SDK_DISCOVERY
/* docs/cdda-early-sdk-spec.md 3.3: the pd 1.09 driver (family 4), K-UI's
 * record builder and host tests only. The same contract as the discovery
 * above; source (or NULL) is the GUI's one SHA-256 pass. */
enum kui_vmu_native_discovery_result kui_vmu_native_discover_pd109(
    const void *image,size_t bytes,uint32_t load,struct kui_vmu_native_discovery *out,
    const struct kui_sha256_prefix *source);
#endif
#if defined(KUI_NATIVE_PD107_DISCOVERY) && KUI_NATIVE_PD107_DISCOVERY
/* docs/cdda-early-sdk-pd107-spec.md 3.3: the pd 1.07 driver (family 5),
 * K-UI's record builder and host tests only, with the same contract. */
enum kui_vmu_native_discovery_result kui_vmu_native_discover_pd107(
    const void *image,size_t bytes,uint32_t load,struct kui_vmu_native_discovery *out,
    const struct kui_sha256_prefix *source);
#endif
#if defined(KUI_NATIVE_PD202_DISCOVERY) && KUI_NATIVE_PD202_DISCOVERY
/* docs/cdda-cleopatra-study.md 4.4: the pd 2.02 driver (family 6), K-UI's
 * record builder and host tests only, with the same contract. */
enum kui_vmu_native_discovery_result kui_vmu_native_discover_pd202(
    const void *image,size_t bytes,uint32_t load,struct kui_vmu_native_discovery *out,
    const struct kui_sha256_prefix *source);
#endif
/* Bind an untrusted cached resolution to the exact executable and schema,
 * replaying all witnesses and uniqueness. This reference path does not skip
 * the scan for speed and still supplies no runtime capability. */
bool kui_vmu_native_discovery_cache_valid(const struct kui_vmu_native_discovery *,
    const void *image,size_t bytes,uint32_t load);
#if defined(KUI_NATIVE_EARLY_P2_FORM3) && KUI_NATIVE_EARLY_P2_FORM3
/* Group E round 1b. The digest is the reviewed executable prefix, excluding
 * the independently validated zero tail. The two helpers have separate PCs. */
#if (defined(KUI_NATIVE_F3_TAILS) && KUI_NATIVE_F3_TAILS) || (defined(KUI_NATIVE_RALLY_LOCK) && KUI_NATIVE_RALLY_LOCK)
struct kui_native_f3_start {
    uint32_t bytes,cell,init,submit,wrapper,store,literals,heap,slot,allocator,controller;
    uint8_t digest[32];
};
#endif
#if defined(KUI_NATIVE_F3_TAILS) && KUI_NATIVE_F3_TAILS
const struct kui_native_f3_start *kui_native_f3_start(const struct kui_vmu_native_discovery *);
#endif
#if defined(KUI_NATIVE_RALLY_LOCK) && KUI_NATIVE_RALLY_LOCK
/* South Park Rally (US) (docs/cdda-south-park-lock.md): the same in-place
 * normalization of the lock, right before the call that its reviewed arena
 * borrows. Its record is an arena's, never an allocator's. */
const struct kui_native_f3_start *kui_native_rally_start(const struct kui_vmu_native_discovery *);
#endif
struct kui_native_split_start {
    uint32_t bytes,start,heap,maple;
    uint8_t sha256[32];
};
const struct kui_native_split_start *kui_native_split_start(const struct kui_vmu_native_discovery *);
#endif
/* Cold, immutable startup-role binding for EARLY_P2 only. The unique source
 * normalizer dominates the heap-call head; the independently proved heap
 * and Maple calls must be its exact ordered call sites. This is not live
 * alias ownership or cache-coherence authority. Neither output ABI grows. */
bool kui_vmu_native_early_p2_calls_valid(const void *image,size_t bytes,
    const struct kui_vmu_native_discovery *,uint32_t heap_call,uint32_t maple_call);
/* During layout discovery the allocator has not been independently bound
 * yet; compare the Maple call to the same fully recognized startup head.
 * Cache and stage admission later require both independently bound calls. */
bool kui_vmu_native_early_p2_layout_call_valid(const void *image,size_t bytes,
    const struct kui_vmu_native_discovery *,uint32_t maple_call);
#if defined(KUI_NATIVE_EARLY_P2_FORM2) && KUI_NATIVE_EARLY_P2_FORM2
/* The second start-up form (docs/cdda-f1-later-round-1b-spec.md 3.2): where
 * the driver is EARLY_P2 and its one start-up is that form, its heap call in
 * closed form: out[0] the slot (the literal its JSR's register loads), out[1]
 * the slot's word, out[2] the load, out[3] the JSR, out[4] the pool's first
 * byte (R4 after the delay slot), out[5] its bytes (R5), from the end cell's
 * word in the image. The load is the slot's only PC-relative consumer and no
 * image word names the slot. False for the first form and for any refusal. */
bool kui_vmu_native_early_p2_form2_call(const void *image,size_t bytes,
    const struct kui_vmu_native_discovery *,uint32_t out[6]);
#endif
#endif
