/* SPDX-License-Identifier: GPL-3.0-only */
/* C-L batch 2 failure diagnosis: tests/test_games_native_cdda_route.c as it
 * stands. The optional pin override (-DB2DIAG_TRIAL_OVERRIDE) lives in the
 * scratch tree's games_cdda_trials.inc only (see trial-route-patch.diff).
 * This copy (docs/evidence/cdda-sg2-round-1/trial/) differs from
 * docs/evidence/cdda-cl-batch2-failure/b2diag_route.c only in the run-B mock
 * pool's place for a program longer than 7.3 MB. */
#include "test_games_native_cdda_route.c"
/* With K-UI's production switches the launcher calls the heap builder, not
 * the prefixed one the test wraps. Run B only (B2DIAG_READY=1): after the
 * real builder refuses the authored program, answer as the test's "ready"
 * does (an ordinary record, a 4 MiB pool), so the launch reaches staging. */
bool __real_kui_vmu_native_resolution_cache_build_heap(const void *,size_t,uint32_t,void *,size_t,
    struct kui_vmu_native_resolution *,const struct kui_sha256_prefix *,uint32_t,bool *,uint32_t *,bool);
bool __wrap_kui_vmu_native_resolution_cache_build_heap(const void *image,size_t n,uint32_t load,void *wire,
    size_t wire_bytes,struct kui_vmu_native_resolution *out,const struct kui_sha256_prefix *source,uint32_t rules,
    bool *proof,uint32_t *layout_rule,bool heap_v201) {
    if(__real_kui_vmu_native_resolution_cache_build_heap(image,n,load,wire,wire_bytes,out,source,rules,proof,
        layout_rule,heap_v201))return true;
    if(!getenv("B2DIAG_READY"))return false;
    ++builds;
    if(proof)*proof=false;
    if(layout_rule)*layout_rule=0u;
    struct kui_vmu_native_resolution record;mock(image,n,&record);
    record.heap.initializer_slot=0x8c010100u;
    /* Star Gladiator 2 round 1 (docs/cdda-sg2-plasma-study.md 7.5): a 4 MiB
     * pool at 8C800000 lies inside a program longer than 7.3 MB; for such a
     * program the mock pool starts at the next 64 KiB past its end. */
    uint32_t begin=0x8c800000u;
    if(load+n>begin)begin=(uint32_t)((load+n+0xffffu)&~0xffffu);
    record.call.entry_begin=begin;record.call.entry_bytes=0x400000u;
    assert(!kui_vmu_native_pool_overlaps_program(&record));
    assert(kui_vmu_native_resolution_cache_encode(&record,wire,wire_bytes));*out=record;
    puts("B2DIAG mocked-ready");
    return true;
}
