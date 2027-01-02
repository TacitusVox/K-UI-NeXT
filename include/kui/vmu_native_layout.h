/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_VMU_NATIVE_LAYOUT_H
#define KUI_VMU_NATIVE_LAYOUT_H
#include "kui/vmu_native_runtime.h"
#define KUI_VMU_NATIVE_LAYOUT_VERSION 1u
#define KUI_VMU_NATIVE_LAYOUT_INFILE_VERSION 2u
#if defined(KUI_NATIVE_AIRFORCE) && KUI_NATIVE_AIRFORCE
/* Version 3 is a pd 1.09 uniform pair outside the executable. input_array
 * is the in-file arena pointer cell and index_array the literal naming the
 * cell, followed at +0x34/+0x38 by the TX/RX offsets. The two raw bases
 * and the 48 slots retain their ordinary meanings. */
#define KUI_VMU_NATIVE_LAYOUT_COMPUTED_VERSION 3u
#endif
#define KUI_VMU_NATIVE_LAYOUT_INPUTS 24u
/* Immutable provenance for the reviewed SDK initializers. Explicit mode's
 * raw pointer array and indices are both in the preloaded executable.
 * Uniform versions 1 and 2 have inputs==1: input_array/index_array name the immutable
 * RX/TX literal slots, and input_values[0]/indices[0] hold their raw bases.
 * Binding checks their exact admitted values, reproduces the initializer's
 * align/P2/two-bank assignment and validates every live manager entry.
 * Version 1 permits writable rings only outside the executable. Version 2
 * additionally certifies that at least one exact SDK ring lies wholly in
 * the immutable source image and that every such ring was zero-filled.
 * Fresh discovery proves its initializer-derived bounds and object/ring
 * separation before initialization; live binding preserves these bounds
 * after the SDK has populated the rings. Cached version-2 metadata must
 * replay that fresh proof against the exact source image and detector epoch.
 * Neither operation writes game memory. */
struct kui_vmu_native_layout {
    uint32_t version,bytes,initializer,initializer_wrapper,initializer_call;
    uint32_t tx_base,rx_layout,rx_base,rx_slots[KUI_VMU_NATIVE_RX_SLOTS];
    uint32_t gun_flag,timer1_callback,timer2_callback;
    uint32_t inputs,input_array,index_array,indices[KUI_VMU_NATIVE_LAYOUT_INPUTS];
    uint32_t input_values[KUI_VMU_NATIVE_LAYOUT_INPUTS];
};
bool kui_vmu_native_layout_discover(const void *image,size_t bytes,
    const struct kui_vmu_native_discovery *,struct kui_vmu_native_layout *);
/* Resolve the driver and layout together from the same still-immutable image.
 * This performs driver discovery/hash/uniqueness exactly once. It cannot admit
 * an untrusted cached driver: both outputs are produced by this call. On a
 * normal failure both outputs are cleared; overlapping output/image storage
 * is rejected without writes. */
bool kui_vmu_native_discover_layout(const void *image,size_t bytes,uint32_t load,
    struct kui_vmu_native_discovery *,struct kui_vmu_native_layout *);
/* Same fresh GUI proof with invocation-local SHA checkpoints. */
bool kui_vmu_native_discover_layout_prefixed(const void *image,size_t bytes,uint32_t load,
    struct kui_vmu_native_discovery *,struct kui_vmu_native_layout *,
    const struct kui_sha256_prefix *source);
/* The layout rules (docs/cdda-groups-c-d-study.md, Round D-1): K-UI's record
 * builder and host tests only (KUI_NATIVE_LAYOUT_RULES), never a reader's
 * recipe. Each rule is a final pass of the layout proof, tried only where no
 * earlier pass found a layout and only with the passes `rules` names. *rule
 * (if given) names the rule that found it, or 0. Without `rules` this is the
 * call above. */
#define KUI_VMU_NATIVE_LAYOUT_RULE_D2 1u
#define KUI_VMU_NATIVE_LAYOUT_RULE_D1 2u
/* Round 3 (docs/cdda-groups-b-d-after-e1-study.md, "The spec", commit 8):
 * layout rule D3, the uniform proof with raw buffers of any alignment. */
#define KUI_VMU_NATIVE_LAYOUT_RULE_D3 3u
/* Commit 9: layout rule D4, D3's pass where a second uniform root with the
 * same two raw buffers as the first is not counted as a second root. */
#define KUI_VMU_NATIVE_LAYOUT_RULE_D4 4u
#if defined(KUI_NATIVE_ENTRY_ROOT) && KUI_NATIVE_ENTRY_ROOT
/* Group E round 1 (docs/cdda-group-e-round-1-spec.md 3.2): layout rule
 * D9, the uniform root as a function's whole entry: R14 and PR pushed
 * between the three literal loads, mode zero before the call. K-UI only
 * (KUI_NATIVE_ENTRY_ROOT), never a reader's recipe. */
#define KUI_VMU_NATIVE_LAYOUT_RULE_D9 5u
#if defined(KUI_NATIVE_HOOK_ENTRY_ROOT) && KUI_NATIVE_HOOK_ENTRY_ROOT
#define KUI_VMU_NATIVE_LAYOUT_RULE_D13 9u
#endif
#if defined(KUI_NATIVE_EXIT_J) && KUI_NATIVE_EXIT_J
#define KUI_VMU_NATIVE_LAYOUT_RULE_R14 7u
#endif
#endif
#if KUI_NATIVE_MH2_LAYOUT
#define KUI_VMU_NATIVE_LAYOUT_RULE_D11 6u
#endif
#if defined(KUI_NATIVE_VPOINT) && KUI_NATIVE_VPOINT
/* Vanishing Point's uniform call after JSR @R1 / MOV #8,R8. */
#define KUI_VMU_NATIVE_LAYOUT_RULE_D10 8u
#endif
#if defined(KUI_NATIVE_EARLY_ROWS) && KUI_NATIVE_EARLY_ROWS
/* Two exact programs with the early server (driver family 2) under a
 * library K-UI has no table for (docs/cdda-hidden-start-study.md):
 * D17 Marionette Handler (J), D18 Seventh Cross Evolution (US). */
#define KUI_VMU_NATIVE_LAYOUT_RULE_D17 13u
#define KUI_VMU_NATIVE_LAYOUT_RULE_D18 14u
#endif
#if defined(KUI_NATIVE_POOL_BUFFERS) && KUI_NATIVE_POOL_BUFFERS
/* D16 (docs/cdda-4-wheel-thunder-study.md, section 5): two cells that the
 * program fills from its own heap, for the programs of
 * native_pool_buffers.h only. */
#define KUI_VMU_NATIVE_LAYOUT_RULE_D16 12u
#endif
#if defined(KUI_NATIVE_SWAP_ROOT) && KUI_NATIVE_SWAP_ROOT
/* D19 (docs/cdda-speed-devils-online-study.md, 9.3): D2's root with the
 * three literal loads in the other order. */
#define KUI_VMU_NATIVE_LAYOUT_RULE_D19 15u
#endif
#if defined(KUI_NATIVE_B2_ARENA) && KUI_NATIVE_B2_ARENA
/* Round B2 (docs/cdda-b2-build.md): D14, Reel Fishing Wild (US) alone. D13's
 * whole function entry with its instructions in another order. D20, South
 * Park Rally (US) alone: two cells that the program fills from its own heap. */
#define KUI_VMU_NATIVE_LAYOUT_RULE_D14 10u
#define KUI_VMU_NATIVE_LAYOUT_RULE_D20 16u
#endif
#if defined(KUI_NATIVE_MK_GOLD) && KUI_NATIVE_MK_GOLD
/* D15, Mortal Kombat Gold (docs/cdda-mk-gold-study.md) and NBA Hoopz
 * (docs/stragglers-for-3.0-study.md 5.1) alone: D10's call behind another
 * routine. */
#define KUI_VMU_NATIVE_LAYOUT_RULE_D15 11u
#endif
#if defined(KUI_NATIVE_SOCCER) && KUI_NATIVE_SOCCER
/* D21, Sega Worldwide Soccer 2000 and its Euro Edition alone
 * (docs/stragglers-for-3.0-study.md 5.2): R14's form, with other facts. */
#define KUI_VMU_NATIVE_LAYOUT_RULE_D21 17u
#endif
/* The passes `rules` asks for: D2 and D1; D3 and D4 (for a reader that
 * binds raw buffers of any alignment); round B2's, on its reader's route. */
#define KUI_VMU_NATIVE_LAYOUT_RULES_D12 1u
#define KUI_VMU_NATIVE_LAYOUT_RULES_UNALIGNED 2u
#define KUI_VMU_NATIVE_LAYOUT_RULES_B2 4u
#if defined(KUI_NATIVE_LAYOUT_RULES) && KUI_NATIVE_LAYOUT_RULES
bool kui_vmu_native_discover_layout_rules(const void *image,size_t bytes,uint32_t load,
    struct kui_vmu_native_discovery *,struct kui_vmu_native_layout *,
    const struct kui_sha256_prefix *source,uint32_t rules,uint32_t *rule);
#endif
#if defined(KUI_NATIVE_EARLY_SDK_DISCOVERY) && KUI_NATIVE_EARLY_SDK_DISCOVERY
/* docs/cdda-early-sdk-spec.md 3.3: the pd 1.09 driver (family 4) and its
 * layout, K-UI's record builder and host tests only. The driver from
 * kui_vmu_native_discover_pd109(), then the layout with its own witnesses:
 * the uniform form, gun_flag 0, today's first root form only, no layout
 * rule. Fills nothing on failure. */
bool kui_vmu_native_discover_layout_pd109(const void *image,size_t bytes,uint32_t load,
    struct kui_vmu_native_discovery *,struct kui_vmu_native_layout *,
    const struct kui_sha256_prefix *source);
#endif
#if defined(KUI_NATIVE_PD107_DISCOVERY) && KUI_NATIVE_PD107_DISCOVERY
/* docs/cdda-early-sdk-pd107-spec.md 3.3: the pd 1.07 driver (family 5) and
 * its layout, K-UI's record builder and host tests only. The driver from
 * kui_vmu_native_discover_pd107(), then the layout with its own witnesses:
 * the uniform form, gun_flag 0, today's first root form; where none is
 * found and rules asks for D1 and D2 (KUI_VMU_NATIVE_LAYOUT_RULES_D12),
 * layout rule D2's root form, under KUI_NATIVE_LAYOUT_RULES
 * (docs/cdda-early-sdk-pd107-round-4-spec.md 3.5). On success *rule, when
 * given, names the rule applied, or 0. Fills nothing on failure. */
bool kui_vmu_native_discover_layout_pd107(const void *image,size_t bytes,uint32_t load,
    struct kui_vmu_native_discovery *,struct kui_vmu_native_layout *,
    const struct kui_sha256_prefix *source,uint32_t rules,uint32_t *rule);
#endif
#if defined(KUI_NATIVE_PD202_DISCOVERY) && KUI_NATIVE_PD202_DISCOVERY
/* docs/cdda-cleopatra-study.md 4.4: the pd 2.02 driver (family 6) and its
 * layout, K-UI's record builder and host tests only: the uniform form with a
 * light-gun flag, and the one root form that rounds both buffers down.
 * Fills nothing on failure. */
bool kui_vmu_native_discover_layout_pd202(const void *image,size_t bytes,uint32_t load,
    struct kui_vmu_native_discovery *,struct kui_vmu_native_layout *,
    const struct kui_sha256_prefix *source);
#endif
/* Layout must be freshly resolved from the immutable executable. An installed
 * hook/lifetime adapter remains independently necessary. Out is modified only
 * on success; the caller's prepopulated lease fields are preserved. */
bool kui_vmu_native_layout_bind(const struct kui_vmu_native_layout *,
    const struct kui_vmu_native_discovery *,kui_vmu_native_runtime_read,void *,
    struct kui_vmu_native_runtime_config *);
enum kui_vmu_native_layout_bind_code {
    KUI_VMU_LAYOUT_BIND_OK=0,KUI_VMU_LAYOUT_BIND_ARGUMENT=1,
    KUI_VMU_LAYOUT_BIND_SCHEMA=2,KUI_VMU_LAYOUT_BIND_SPAN=3,
    KUI_VMU_LAYOUT_BIND_ARRAY_LOCATION=4,KUI_VMU_LAYOUT_BIND_ARRAY_CONFLICT=5,
    KUI_VMU_LAYOUT_BIND_INDEX=6,KUI_VMU_LAYOUT_BIND_INPUT_READ=7,
    KUI_VMU_LAYOUT_BIND_INPUT_VALUE=8,KUI_VMU_LAYOUT_BIND_BUFFER_SPAN=9,
    KUI_VMU_LAYOUT_BIND_BUFFER_CONFLICT=10,KUI_VMU_LAYOUT_BIND_SLOT_PROVENANCE=11,
    KUI_VMU_LAYOUT_BIND_MANAGER_READ=12,KUI_VMU_LAYOUT_BIND_MANAGER_VALUE=13,
    KUI_VMU_LAYOUT_BIND_TX_READ=14,KUI_VMU_LAYOUT_BIND_TX_VALUE=15,
    KUI_VMU_LAYOUT_BIND_RX_READ=16,KUI_VMU_LAYOUT_BIND_RX_VALUE=17,
    KUI_VMU_LAYOUT_BIND_SLOT_READ=18,KUI_VMU_LAYOUT_BIND_SLOT_VALUE=19,
    KUI_VMU_LAYOUT_BIND_INPUT_CHANGED=20
};
/* First refusal only. For schema failures address names the copied metadata
 * field; for live failures it names the attempted game word; for conflicts
 * value/expected carry the protected span's begin/length. Success clears it. */
struct kui_vmu_native_layout_diagnostic {uint32_t code,address,value,expected;};
bool kui_vmu_native_layout_bind_checked(const struct kui_vmu_native_layout *,
    const struct kui_vmu_native_discovery *,kui_vmu_native_runtime_read,void *,
    struct kui_vmu_native_runtime_config *,struct kui_vmu_native_layout_diagnostic *);
#endif
