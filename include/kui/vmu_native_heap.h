/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_VMU_NATIVE_HEAP_H
#define KUI_VMU_NATIVE_HEAP_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define KUI_VMU_NATIVE_HEAP_VERSION 1u
#define KUI_VMU_NATIVE_HEAP_TAIL32 1u
/* No SDK allocator at all: a reviewed fixed arena is the whole lease. The
 * owner names only its image and the borrowed call's literal; every other
 * allocator role is zero, and no release or initializer entry exists. */
#define KUI_VMU_NATIVE_HEAP_ARENA 2u
/* syMalloc1.35: the same32-byte tail allocator with direct function entries.
 * No dispatch cell or table exists; both descriptor roles must be zero. */
#define KUI_VMU_NATIVE_HEAP_DIRECT32 3u
#define KUI_VMU_NATIVE_HEAP_DISPATCH2 1u
#define KUI_VMU_NATIVE_HEAP_DIRECT 2u
/* syMalloc2.01 (docs/cdda-e1-allocator-spec.md): the reviewed dispatch-table
 * heap and cells, with its own code shape and a jsr from its initializer
 * into release. Its own family and layout keep every check that names only
 * TAIL32 closed until it is taught. Only KUI_NATIVE_HEAP_V201 builds know it. */
#if defined(KUI_NATIVE_HEAP_V201) && KUI_NATIVE_HEAP_V201
#define KUI_VMU_NATIVE_HEAP_V201 5u
#define KUI_VMU_NATIVE_HEAP_LAYOUT_V201 3u
#define KUI_VMU_NATIVE_HEAP_IS_V201(family) ((family)==KUI_VMU_NATIVE_HEAP_V201)
#else
#define KUI_VMU_NATIVE_HEAP_IS_V201(family) 0
#endif
/* syMalloc 1.01 (docs/cdda-early-sdk-pd107-spec.md 3.4): the direct
 * allocator of the pd 1.07 programs, with its own code shape (allocate
 * +0xAA, release +0x166 at 2 mod 4) and its own pool rounding: begin is
 * (R4+32)&~31, not (R4+31)&~31, and bytes is R5. No dispatch cell or table.
 * Only KUI_NATIVE_PD107 builds know it. */
#if defined(KUI_NATIVE_PD107) && KUI_NATIVE_PD107
#if !(defined(KUI_NATIVE_HEAP_V201) && KUI_NATIVE_HEAP_V201)
#error "KUI_NATIVE_PD107 needs KUI_NATIVE_HEAP_V201 (docs/cdda-early-sdk-pd107-spec.md 3)"
#endif
#define KUI_VMU_NATIVE_HEAP_V101 7u
#define KUI_VMU_NATIVE_HEAP_LAYOUT_V101 4u
#define KUI_VMU_NATIVE_HEAP_IS_V101(family) ((family)==KUI_VMU_NATIVE_HEAP_V101)
/* The pool an initializer call makes from its R4: (R4+31)&~31, or 1.01's
 * (R4+32)&~31. Bytes are R5 for both (the call proof admits only 32-byte
 * multiples). The call record keeps the R4 and R5 the call passes. */
#define KUI_VMU_NATIVE_HEAP_POOL_BEGIN(family,r4) \
    ((KUI_VMU_NATIVE_HEAP_IS_V101(family)?(r4)+32u:(r4)+31u)&~31u)
/* The initializer offset of the direct allocators' three identity literals
 * (begin, begin copy, bytes): 1.35's at +0x14C, 1.01's at +0x148. */
#define KUI_VMU_NATIVE_HEAP_IDENTITY_AT(family) (KUI_VMU_NATIVE_HEAP_IS_V101(family)?0x148u:0x14cu)
/* The release entry's address mod 4: 2 for 1.01, else 0 (the initializer
 * is 0 mod 4 for every family). */
#define KUI_VMU_NATIVE_HEAP_RELEASE_PHASE(family) (KUI_VMU_NATIVE_HEAP_IS_V101(family)?2u:0u)
/* A direct allocator: no dispatch cell or table (1.35, and 1.01). */
#define KUI_VMU_NATIVE_HEAP_IS_DIRECT(family) \
    ((family)==KUI_VMU_NATIVE_HEAP_DIRECT32 || KUI_VMU_NATIVE_HEAP_IS_V101(family))
#else
/* Without the switch, today's expressions. */
#define KUI_VMU_NATIVE_HEAP_IS_V101(family) 0
#define KUI_VMU_NATIVE_HEAP_POOL_BEGIN(family,r4) (((r4)+31u)&~31u)
#define KUI_VMU_NATIVE_HEAP_IDENTITY_AT(family) 0x14cu
#define KUI_VMU_NATIVE_HEAP_IS_DIRECT(family) ((family)==KUI_VMU_NATIVE_HEAP_DIRECT32)
#endif
/* pd 1.07's RAM-end tolerance (docs/cdda-early-sdk-pd107-round-3-spec.md
 * 3.2, 3.5, 3.6). The five programs' start-up code makes R4+R5 = 0D000000;
 * syMalloc 1.01 begins at R4+32 and keeps R5 bytes, so its pool ends at
 * exactly 0D000020, its last 32-byte unit past main RAM. Only the CD music
 * reader's stage, worker and entry know it (recipe flag TOY_PD107_RAM_END):
 * - KUI_VMU_NATIVE_HEAP_RAM_END_POOL: such a pool, family 7 only, with the
 *   bytes it keeps (R5) and an allowed alias. Nothing beyond 1.01's own 32
 *   bytes is admitted.
 * - KUI_VMU_NATIVE_HEAP_POOL_SPAN: a pool's span check, the file's own
 *   span(begin,bytes), or this rule and the span to the end of RAM
 *   (bytes-32). The allocator's bytes stay R5 everywhere else.
 * - The release check's two bounds: a released payload past 0D000000, and a
 *   free node at or past it, refuse (the body reads through an unbounded
 *   read; for every pool in RAM, end<=0D000000 already refuses them).
 * Without the switch each site's macro is today's expression. */
#if defined(KUI_NATIVE_PD107_RAM_END) && KUI_NATIVE_PD107_RAM_END
#if !(defined(KUI_NATIVE_PD107) && KUI_NATIVE_PD107)
#error "KUI_NATIVE_PD107_RAM_END needs KUI_NATIVE_PD107 (docs/cdda-early-sdk-pd107-round-3-spec.md 3.3)"
#endif
#define KUI_VMU_NATIVE_HEAP_RAM_END_POOL(family,begin,bytes) \
    (KUI_VMU_NATIVE_HEAP_IS_V101(family) && (bytes)>=64u && \
     ((begin)&UINT32_C(0x1fffffff))<UINT32_C(0x0d000000) && \
     (bytes)==UINT32_C(0x0d000020)-((begin)&UINT32_C(0x1fffffff)))
#define KUI_VMU_NATIVE_HEAP_POOL_SPAN(span,family,begin,bytes) \
    (span(begin,bytes) || \
     (KUI_VMU_NATIVE_HEAP_RAM_END_POOL(family,begin,bytes) && span(begin,(bytes)-32u)))
#define KUI_VMU_NATIVE_HEAP_RELEASE_PAST_RAM(at) (at)>UINT32_C(0x0d000000) ||
#define KUI_VMU_NATIVE_HEAP_NODE_PAST_RAM(at) (at)>=UINT32_C(0x0d000000) ||
#else
#define KUI_VMU_NATIVE_HEAP_POOL_SPAN(span,family,begin,bytes) span(begin,bytes)
#define KUI_VMU_NATIVE_HEAP_RELEASE_PAST_RAM(at)
#define KUI_VMU_NATIVE_HEAP_NODE_PAST_RAM(at)
#endif
#define KUI_VMU_NATIVE_HEAP_FREE_LIMIT 1024u
enum kui_vmu_native_heap_result {
    KUI_VMU_NATIVE_HEAP_NONE=0, KUI_VMU_NATIVE_HEAP_FOUND=1,
    KUI_VMU_NATIVE_HEAP_INVALID=-1, KUI_VMU_NATIVE_HEAP_AMBIGUOUS=-2
};
/* Immutable family metadata only. This grants no permission to call code,
 * patch an initializer, overwrite RAM, or retain memory across a reset.
 * A zero initializer_slot means no immutable pointer was present. Multiple
 * pointer copies require exactly one proved startup call among at most eight
 * candidates; an unused export-table copy cannot select an initializer. */
struct kui_vmu_native_heap {
    uint32_t version,bytes,family,layout,image_bytes,load;
    uint32_t initializer,initializer_slot,initializer_target,allocate,release;
    uint32_t dispatch_cell,dispatch_table,sentinel,cursor_cell;
    uint32_t begin_cell,bytes_cell,begin_copy_cell;
};
/* Scalar allocator descriptor admission only; no RAM reads or authority to
 * call/patch code. ARENA uses its separate exact arena/lease admission. */
bool kui_vmu_native_heap_metadata_valid(const struct kui_vmu_native_heap *);
enum kui_vmu_native_heap_result kui_vmu_native_heap_discover(
    const void *,size_t,uint32_t,struct kui_vmu_native_heap *);
struct kui_vmu_native_heap_call {uint32_t load,call,return_pr,entry_begin,entry_bytes;};
/* Only the paired compact stages publish support for the tail-call ABI.
 * Other on-console profiles continue to build with their original decoder. */
#if !KUI_ON_CONSOLE || KUI_GUI_DIGEST_REUSE || (KUI_NATIVE_BACKGROUND_COMPACT && KUI_NATIVE_DUAL_READERS && !KUI_NATIVE_SESSION_CONTROLS)
#define KUI_NATIVE_TAIL_HEAP_PROOF 1
#else
#define KUI_NATIVE_TAIL_HEAP_PROOF 0
#endif
/* A direct JSR sits within 16 bytes after its pointer load. For the proved
 * tail wrapper, call identifies the caller's BSR that actually supplies PR,
 * outside that interval. Fixed/arena plans have their own representation. */
static inline bool kui_vmu_native_heap_call_is_tail(const struct kui_vmu_native_heap *heap,
    const struct kui_vmu_native_heap_call *call) {
    return KUI_NATIVE_TAIL_HEAP_PROOF &&
        (heap->family==KUI_VMU_NATIVE_HEAP_TAIL32 || heap->family==KUI_VMU_NATIVE_HEAP_DIRECT32 ||
         KUI_VMU_NATIVE_HEAP_IS_V201(heap->family)) &&
        heap->initializer_slot && !((call->load|call->call)&1u) &&
        heap->image_bytes>=6u && heap->image_bytes<=UINT32_MAX-heap->load &&
        call->load>=heap->load && call->load-heap->load<=heap->image_bytes-2u &&
        call->call>=heap->load && call->call-heap->load<=heap->image_bytes-6u &&
        call->return_pr==call->call+4u &&
        (call->call<call->load || call->call-call->load>16u);
}
/* Resolve a bounded immutable argument path, including a forward conditional
 * guard only when TST operands prove its decision before the selected target
 * load. The selected pointer load must execute and remain untransformed until
 * JSR samples it; argument preparation in the delay slot is decoded separately.
 * The patched word has one encoded PC-relative consumer and no immutable
 * address-of-slot references; its replacement target cannot feed data operands.
 * Unknown state or multiple complete calls cannot authorize a hook. */
bool kui_vmu_native_heap_call_discover(const void *,size_t,
    const struct kui_vmu_native_heap *,struct kui_vmu_native_heap_call *);
/* A reviewed second heap start (docs/cdda-unreal-round-1.md): K-UI's builds
 * and host tests only (KUI_NATIVE_EXIT_RULES), never a reader's recipe, so
 * every other build keeps its bytes. For exactly the listed images (size and
 * SHA-256), whose discovery above is ambiguous only because the game starts
 * its pool a second time and a data word beside each pointer slot reads as a
 * load of it: the one allocator, exactly the two listed slots, the listed
 * data word below each, and both calls proved with the same pool, each with
 * only its own data word excused. Gives the startup slot and its call. */
#if defined(KUI_NATIVE_EXIT_RULES) && KUI_NATIVE_EXIT_RULES
#define KUI_VMU_NATIVE_HEAP_REVIEWED 1
bool kui_vmu_native_heap_reviewed_reinit(const void *,size_t,uint32_t base,
    const uint8_t sha256[32],struct kui_vmu_native_heap *,struct kui_vmu_native_heap_call *);
/* Whether an image is one of the listed ones (for K-UI's log line only). */
bool kui_vmu_native_heap_reviewed_image(const uint8_t sha256[32],uint32_t image_bytes);
#if defined(KUI_NATIVE_HEAP_RESTART_CALL) && KUI_NATIVE_HEAP_RESTART_CALL
/* docs/cdda-f1-later-round-2-spec.md 3.3: whether an image is one of the
 * listed call rows, a reviewed second heap start with no data word below
 * either slot. K-UI's launch check asks the reader's bit 24 for it. */
bool kui_vmu_native_heap_restart_call_image(const uint8_t sha256[32],uint32_t image_bytes);
#endif
#if defined(KUI_NATIVE_HEAP_RESTART_DIRECT) && KUI_NATIVE_HEAP_RESTART_DIRECT
/* docs/cdda-f1-later-round-2b-spec.md 3.2: whether an image is one of the
 * DIRECT32 restart rows. K-UI's launch check asks the reader's bit 22. */
bool kui_vmu_native_heap_restart_direct_image(const uint8_t sha256[32],uint32_t image_bytes);
/* 3.3: Roadsters' routine rows: one slot, loaded by the start-up call and by
 * the restart routine. The call is the ordinary proof's with the routine's
 * load excused; the routine is proved by its form and its pool. */
bool kui_vmu_native_heap_restart_routine(const void *image,size_t n,const uint8_t sha256[32],
    const struct kui_vmu_native_heap *h,struct kui_vmu_native_heap_call *out);
#endif
/* Reviewed start-up pools (docs/cdda-f1-pool-table.md, 7.2): for exactly
 * the listed images (size and SHA-256), whose start-up call the ordinary
 * proof above cannot read, a row names the call's load, its JSR and the
 * pool. The row is given only where the ordinary proof finds no call
 * (call_discover returns exactly 0), the slot and its one PC-relative load
 * are the ordinary proof's, the call is the plain form within 16 bytes of
 * the load, and the pool lies in main RAM. The reader's hook compares the
 * game's real call with the record before any lease. */
bool kui_vmu_native_heap_start_row(const void *image,size_t n,
    const uint8_t sha256[32],const struct kui_vmu_native_heap *h,
    struct kui_vmu_native_heap_call *out);
/* Whether a size and SHA-256 are listed (for K-UI's stored key and log). */
bool kui_vmu_native_heap_start_row_image(const uint8_t sha256[32],
    uint32_t image_bytes);
#if defined(KUI_NATIVE_MH2_WRAPPER) && KUI_NATIVE_MH2_WRAPPER
/* Exact whole-image identity of Marionette Handler 2's reviewed start row.
 * Its JSR reaches the initializer via a JMP. Each literal has one load. */
bool kui_vmu_native_heap_mh2_image(const uint8_t sha256[32],uint32_t image_bytes);
#endif
#if defined(KUI_NATIVE_ZERO_TAIL) && KUI_NATIVE_ZERO_TAIL
/* A zero-tail row's prefix (docs/cdda-f1-later-round-1-spec.md 3.4): the
 * executable K-UI proves for a listed file, in place of the whole file. */
#if defined(KUI_NATIVE_ZERO_TAIL_MARKS) && KUI_NATIVE_ZERO_TAIL_MARKS
/* docs/cdda-s2-prefix-sha-spec.md 3.2: the same answer, with the prefix's
 * SHA-256 resumed from the whole-file pass's 64 KiB states (marks, made
 * from this image by kui_sha256_prefix_hash). */
struct kui_sha256_prefix;
bool kui_vmu_native_heap_start_row_extent(const void *image,size_t n,uint32_t load,
    const struct kui_sha256_prefix *marks,size_t *out);
#else
bool kui_vmu_native_heap_start_row_extent(const void *image,size_t n,uint32_t load,size_t *out);
#endif
#if defined(KUI_NATIVE_ZERO_TAIL_STORE) && KUI_NATIVE_ZERO_TAIL_STORE
/* A whole size only selects candidates. A replay must match both sizes
 * and the executable digest in the same reviewed row. */
bool kui_vmu_native_heap_start_row_whole(size_t n);
bool kui_vmu_native_heap_start_row_prefix(size_t whole,const uint8_t sha256[32],size_t bytes);
#endif
#endif
#if defined(KUI_NATIVE_HEAP_V201) && KUI_NATIVE_HEAP_V201
/* syMalloc2.01 (docs/cdda-e1-allocator-spec.md 3.4): the same answers as
 * discover above, for family 5 only. K-UI runs it only when the reader
 * publishes bit 31 and the plain scan finds no allocator. */
enum kui_vmu_native_heap_result kui_vmu_native_heap_discover_v201(
    const void *,size_t,uint32_t,struct kui_vmu_native_heap *);
#endif
#if defined(KUI_NATIVE_PD107_DISCOVERY) && KUI_NATIVE_PD107_DISCOVERY
/* syMalloc 1.01 (docs/cdda-early-sdk-pd107-spec.md 3.4): the same answers
 * as discover above, for family 7 only. K-UI runs it only when the reader
 * publishes bit 28 and the plain and 2.01 scans find no allocator. */
enum kui_vmu_native_heap_result kui_vmu_native_heap_discover_v101(
    const void *,size_t,uint32_t,struct kui_vmu_native_heap *);
/* A syMalloc 1.01 start-up call through the wrapper form
 * (docs/cdda-early-sdk-pd107-round-4-spec.md 3.3): the call is not the
 * plain form 2 to 16 bytes after the load. A direct family-7 call, and a
 * start-up row's, answer no. For K-UI's launch check only. */
static inline bool kui_vmu_native_heap_call_is_wrapper(const struct kui_vmu_native_heap *heap,
    const struct kui_vmu_native_heap_call *call) {
    return KUI_VMU_NATIVE_HEAP_IS_V101(heap->family) &&
        (call->call<call->load || call->call-call->load>16u);
}
#endif
#else
#define KUI_VMU_NATIVE_HEAP_REVIEWED 0
#endif
#if defined(KUI_NATIVE_TWIN_START) && KUI_NATIVE_TWIN_START
/* docs/cdda-early-sdk-leftovers-spec.md 3.2: a program with two identical
 * system start-up copies, of which it calls only the first. */
struct kui_vmu_native_twin_start {
    uint32_t bytes;uint8_t sha256[32];
    uint32_t slot,call,twin_slot,twin_call,pool,pool_bytes,api_call,twin_api_call;
};
const struct kui_vmu_native_twin_start *kui_vmu_native_twin_start_row(
    const uint8_t sha256[32],uint32_t image_bytes);
bool kui_vmu_native_heap_twin_start(const void *image,size_t n,uint32_t base,
    const uint8_t sha256[32],struct kui_vmu_native_heap *out);
#endif
/* A reviewed startup may clear its complete arena immediately before this
 * initializer call. That clear also covers a temporary high installer. This
 * cold, immutable-image proof names its sole clear call and complete original
 * helper; it does not authorize omitting any game bytes from the clear. The
 * caller supplies SHA-256 already bound to this complete immutable image.
 * Returns 1 for the exact reviewed owner, 0 for other owners, and -1 for an
 * unreviewed/malformed variant of that owner. Output is unchanged on 0/-1.
 * A successful caller must either preserve only its actual linked temporary
 * interval and finish that deferred clear from retained low code before any
 * guest resumes, or refuse launch. Its unique startup-clear call must then
 * remain terminal: a later arena clear would precede the initializer guard
 * and destroy retained allocations. No serialized heap/call record changes. */
struct kui_vmu_native_heap_preclear {uint32_t slot,target,return_pr,begin,bytes;};
int kui_vmu_native_heap_preclear_plan(const void *,size_t,const uint8_t sha256[32],
    const struct kui_vmu_native_heap *,const struct kui_vmu_native_heap_call *,
    struct kui_vmu_native_heap_preclear *);
/* Some executables carry the reviewed allocator but never initialize it, so
 * no pointer names its initializer. For such an exact executable (bytes and
 * SHA-256), a reviewed plan names one startup call the installer borrows and
 * an arena that console RAM maps showed the game never writes. Once that call
 * returns, the installer initializes the game's own allocator over the arena,
 * and every ordinary lease check applies unchanged. The call is chosen to
 * follow the SDK hardware init, as an SDK allocator initializer would; its
 * target takes no stack arguments.
 * The call record names the borrowed site (load, call, return) and the arena
 * (entry_begin/entry_bytes); hook receives the borrowed literal's address and
 * original target. The site, its single PC-relative consumer and the absence
 * of any immutable address-of-slot word are checked here, as for an
 * initializer call. RAM-map evidence is not a whole-program proof. */
struct kui_vmu_native_heap_fixed_hook {uint32_t slot,target;};
bool kui_vmu_native_heap_fixed_plan(const void *image,size_t n,const uint8_t sha256[32],
    const struct kui_vmu_native_heap *,struct kui_vmu_native_heap_call *,
    struct kui_vmu_native_heap_fixed_hook *hook);
/* An exact executable that links no SDK allocator (bytes and SHA-256 at load):
 * a reviewed plan names the game init's single call into the SDK hardware
 * init, borrowed and checked exactly as for fixed_plan, and an arena outside
 * the image that console RAM maps showed the game never writes. The arena
 * becomes the whole lease (heap_arena_lease); owner is the ARENA descriptor,
 * call names the borrowed site and the arena, hook the literal and target.
 * RAM-map evidence is not a whole-program proof. */
bool kui_vmu_native_heap_arena_plan(const void *image,size_t n,const uint8_t sha256[32],uint32_t load,
    struct kui_vmu_native_heap *owner,struct kui_vmu_native_heap_call *call,
    struct kui_vmu_native_heap_fixed_hook *hook);
#if defined(KUI_NATIVE_B1_ARENA) && KUI_NATIVE_B1_ARENA
/* Round B1 (docs/cdda-b1-build-spec.md 2, 4): the same checks, arguments and
 * results for six programs that do link an SDK allocator, whose own pool is
 * too small for a lease. A separate table: neither function answers for the
 * other's programs. */
bool kui_vmu_native_heap_b1_arena_plan(const void *image,size_t n,const uint8_t sha256[32],uint32_t load,
    struct kui_vmu_native_heap *owner,struct kui_vmu_native_heap_call *call,
    struct kui_vmu_native_heap_fixed_hook *hook);
#endif

/* The caller must exclude allocator mutation across the entire check; the
 * reader must return cached owner state coherently, without changing it.
 * Every requested address is an aligned U0/P1/P2 main-RAM word. No actual
 * game calls or writes occur in this module. */
typedef bool (*kui_vmu_native_heap_read)(void *,uint32_t,uint32_t *);
struct kui_vmu_native_heap_lease {
    uint32_t version,bytes,phase,initializations;
    struct kui_vmu_native_heap owner;
    uint32_t begin,heap_bytes,lease_bytes,header,payload,units,remaining;
};
/* The arena lease: phase 2, one initialization, begin == payload, the
 * complete arena as both heap and lease bytes, no allocator header. Its
 * validity (heap_lease_valid) is this exact geometry; nothing is read. */
bool kui_vmu_native_heap_arena_lease(const struct kui_vmu_native_heap *owner,uint32_t begin,
    uint32_t bytes,uint32_t lease_bytes,struct kui_vmu_native_heap_lease *);
/* initializations is an independently maintained, live initializer-entry
 * count. Exactly the first initialization is supported. A caller must keep
 * observing reinitialization; metadata cannot detect an unobserved reset.
 * These checks establish this one allocator lease, never overall lifetime,
 * DMA exclusion, stage placement, or the validity of a worker relocation. */
bool kui_vmu_native_heap_fresh(const struct kui_vmu_native_heap *,
    kui_vmu_native_heap_read,void *,uint32_t begin,uint32_t heap_bytes,
    uint32_t initializations,uint32_t lease_bytes,struct kui_vmu_native_heap_lease *);
bool kui_vmu_native_heap_preallocate(const struct kui_vmu_native_heap_lease *,
    kui_vmu_native_heap_read,void *,uint32_t initializations);
bool kui_vmu_native_heap_postallocate(struct kui_vmu_native_heap_lease *,
    kui_vmu_native_heap_read,void *,uint32_t initializations,uint32_t actual_payload);
/* Reserve the same owned allocation at the arena's bottom without changing
 * its initializer arguments, control identity, or upper allocation boundary.
 * The caller holds IMASK15 throughout all checks and original SDK calls:
 *
 * bottom_fresh -> original allocate(heap_bytes - lease_bytes - 64)
 * -> bottom_placeholder -> original allocate(lease_bytes)
 * -> bottom_allocated -> full lease_valid_with_release(placeholder)
 * -> original release(placeholder) -> bottom_ready.
 *
 * The placeholder payload is begin + lease_bytes + 64. The retained payload
 * is begin + 32, with its original 32-byte allocation header at begin. These
 * functions only read coherent owner state; they never call or modify it.
 * A failed mutating transition invalidates the local lease. No operation may
 * be skipped or retried after refusal. The intermediate phase3 is not an
 * armed/runtime lease; bottom_allocated publishes the ordinary phase2 only
 * after both original allocations and the empty free list are verified.
 * bottom_ready then requires precisely the restored upper free block. */
bool kui_vmu_native_heap_bottom_fresh(const struct kui_vmu_native_heap *,
    kui_vmu_native_heap_read,void *,uint32_t begin,uint32_t heap_bytes,
    uint32_t initializations,uint32_t lease_bytes,struct kui_vmu_native_heap_lease *);
bool kui_vmu_native_heap_bottom_placeholder(struct kui_vmu_native_heap_lease *,
    kui_vmu_native_heap_read,void *,uint32_t initializations,uint32_t actual_placeholder);
bool kui_vmu_native_heap_bottom_allocated(struct kui_vmu_native_heap_lease *,
    kui_vmu_native_heap_read,void *,uint32_t initializations,uint32_t actual_payload);
bool kui_vmu_native_heap_bottom_ready(const struct kui_vmu_native_heap_lease *,
    kui_vmu_native_heap_read,void *,uint32_t initializations);
/* Admit the complete reviewed original allocation/free bodies and decoded
 * literal roles before the bottom transaction calls them. This is an
 * additional cold-code contract; heap discovery/identity alone does not
 * establish the placeholder's bounded metadata-only write footprint. */
bool kui_vmu_native_heap_bottom_code_valid(const struct kui_vmu_native_heap *,
    kui_vmu_native_heap_read,void *);
/* Constant-size identity witness, NOT a free-list ownership proof. This checks
 * the original arena/dispatch identity and allocated lease header without
 * traversing mutable free blocks. A runtime may use it between full proofs
 * only while retaining its independent lifetime contract: the reviewed
 * allocator and its valid allocation/free callers remain unchanged, every
 * reinitializer is intercepted, and every release is admitted against a full
 * coherent free-list walk before its original code runs. Normal allocation
 * only removes/splits existing free blocks; admitted releases cannot extend
 * them into the protected lease. Initial arm and external storage boundaries still
 * require kui_vmu_native_heap_lease_valid. The caller excludes mutation and
 * supplies coherent reads throughout either check. */
bool kui_vmu_native_heap_lease_identity_valid(const struct kui_vmu_native_heap_lease *,
    kui_vmu_native_heap_read,void *,uint32_t initializations);
bool kui_vmu_native_heap_lease_valid(const struct kui_vmu_native_heap_lease *,
    kui_vmu_native_heap_read,void *,uint32_t initializations);
/* One coherent ownership walk with an optional release candidate. A nonzero
 * payload must use the arena's raw alias and its complete allocated chunk must
 * exclude the lease and every current free block. This retains the SDK's
 * ordinary valid-free contract; an invented aligned interior pointer is not
 * proved to have been returned by allocate. NULL payload preserves the lease
 * validator's behavior. On success release_bytes, when nonnull, receives the
 * whole chunk size including its 32-byte header (zero for NULL payload).
 * The caller excludes allocator mutation for the complete call. */
bool kui_vmu_native_heap_lease_valid_with_release(const struct kui_vmu_native_heap_lease *,
    kui_vmu_native_heap_read,void *,uint32_t initializations,uint32_t payload,
    uint32_t *release_bytes);
#endif
