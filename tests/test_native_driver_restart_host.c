/* SPDX-License-Identifier: GPL-3.0-only */
/* docs/cdda-d1-spec-s-h1.md 2.8, the host model of fix S: the production
 * worker as tests/test_vmu_native_split_controller.c builds it, in the CD
 * music reader's reader-only suite mode, with and without
 * KUI_NATIVE_DRIVER_RESTART. Speed Devils' mode change is modelled as the
 * fixture's driver words after its init: a capture is pending, its end never
 * comes, the ready word is 1 again and the controller DMA is idle when the
 * next start reaches the submit hook. tests/test_native_driver_restart.py
 * runs both builds and compares their ordinary cycles. */
#define KUI_SPLIT_CONTROLLER_TEST_MAIN original_split_tests
#include "test_vmu_native_split_controller.c"

static kui_retail_async_region_type region;
void *kui_vmu_native_reader_test_region(uint32_t address) {
    (void)address;
    return &region;
}
#if KUI_NATIVE_HEAP_RESTART
/* The heap restart's handler entry and block are assembly and the stage's in
 * the real build; here the block is empty (no second heap start is staged),
 * as for every game but Unreal Tournament. */
const char kui_native_heap_restart_entry[4];
struct kui_native_heap_restart_block kui_native_heap_restart_block;
#endif
#ifndef KUI_NATIVE_DRIVER_RESTART
#define KUI_NATIVE_DRIVER_RESTART 0
#endif
static const uint32_t controller_fn=UINT32_C(0x01000000);
/* The count since the last reader_setup: the real worker's data is cleared
 * at each load, the fixture's arm does not reload it. */
static uint32_t restarts_base __attribute__((unused));

static void reader_setup(void) {
    split_prepare();
    input.diagnostics=KUI_VMU_NATIVE_DIAGNOSTICS_READER_ONLY;
    memset(&input.durable,0,sizeof(input.durable));
    arm();install_hooks();
    CHECK(reader_only() && !state.pending && !controller_pair.pending);
#if KUI_NATIVE_DRIVER_RESTART
    restarts_base=driver_restarts;
#endif
}
static uint32_t restarts(void) {
#if KUI_NATIVE_DRIVER_RESTART
    return driver_restarts-restarts_base;
#else
    return 0u;
#endif
}
/* One ordinary cycle on the split path: capture, the DMA's end, completion. */
static void split_cycle(void) {
    split_batch(1u,0u,0u);split_submit_ok();split_done(1u,0u,controller_fn);complete_return();
}
/* One ordinary cycle on the full path with a mixed batch (A condition and an
 * ancillary query): the general reader-only capture. */
static void general_cycle(void) {
    stage_batch(1u,0u);submit();CHECK(!controller_pair.pending);
    physical_complete();put(rx_at(VIRTUAL),4u,UINT32_MAX);complete_return();
}
/* The three kinds of pending capture spec 1.2 names. */
enum kind {CAPTURED_KIND,PREPARED_KIND,GENERAL_KIND};
static const char *const kind_name[]={"CAPTURED","PREPARED","general"};
static void pending(enum kind kind) {
    switch(kind) {
    case CAPTURED_KIND:split_batch(1u,0u,0u);split_submit_ok();
        CHECK(controller_pair.pending==NATIVE_CONTROLLER_CAPTURED);break;
    case PREPARED_KIND:split_batch(1u,0u,0u);submit();
        CHECK(controller_pair.pending==NATIVE_CONTROLLER_PREPARED);break;
    default:stage_batch(1u,0u);submit();
        CHECK(controller_pair.pending==NATIVE_CONTROLLER_IDLE);break;
    }
    CHECK(state.pending && state.submitted==state.completed+1u);
}
/* The game's next start after its driver's shutdown and init: a new list,
 * the ready word at 1 (stage_batch writes it), the DMA idle. */
static void next_start(void) {
    split_batch(1u,0u,0u);put(0xa05f6c18u,4u,0u);
}
static uint32_t refusal_at,refusal_value,refusal_expect;
static unsigned submit_code(const struct kui_vmu_native_passive_frame *f) {
    if(setjmp(terminal)==0) {kui_vmu_native_passive_split_submit(f);return 0u;}
    return terminal_error;
}
static unsigned complete_code(void) {
    if(setjmp(terminal)==0) {kui_vmu_native_passive_complete(&frame);return 0u;}
    return terminal_error;
}
/* What an ordinary run leaves, printed for the comparison of the two builds
 * (the Python side compares them; the counts are the same calls and reads). */
static void ordinary_digest(void) {
    reader_setup();
    unsigned reads=bus_reads;
    for(unsigned i=0u;i<6u;i++) {split_cycle();if(i&1u) general_cycle();}
    printf("ordinary submitted=%u completed=%u pending=%u pair=%u error=%u result=%08x at=%08x "
           "value=%08x expect=%08x prepared=%u reads=%u restarts=%u\n",
           state.submitted,state.completed,state.pending,controller_pair.pending,state.error,
           state.runtime_result,state.fault_at,state.fault_value,state.fault_expect,
           overlay.stats.prepared,bus_reads-reads,restarts());
    CHECK(!restarts() && !state.runtime_result);
}
#if KUI_NATIVE_DRIVER_RESTART
/* (b) Each kind is retired by the next start, which then takes the new
 * capture; that capture's completion runs as an ordinary one. */
static void retire_each_kind(void) {
    for(unsigned kind=0u;kind<3u;kind++) {
        reader_setup();split_cycle();
        pending((enum kind)kind);
        uint32_t submitted=state.submitted,completed=state.completed,prepared=overlay.stats.prepared;
        next_start();split_submit_ok();
        CHECK(restarts()==1u && state.submitted==submitted+1u && state.completed==completed+1u);
        CHECK(controller_pair.pending==NATIVE_CONTROLLER_CAPTURED && !state.runtime_result);
        split_done(1u,0u,controller_fn);complete_return();
        CHECK(controller_pair.pending==NATIVE_CONTROLLER_IDLE && overlay.stats.prepared==prepared+1u);
        split_cycle();CHECK(restarts()==1u && !state.error);
        printf("retire %s: submitted=%u completed=%u restarts=%u\n",kind_name[kind],
               state.submitted,state.completed,restarts());
    }
}
/* (c) Five restarts in a row, each start retiring the capture before it;
 * then ordinary cycles. Nothing else drifts. */
static void five_restarts(void) {
    reader_setup();split_cycle();pending(CAPTURED_KIND);
    for(unsigned i=0u;i<5u;i++) {next_start();split_submit_ok();}
    CHECK(restarts()==5u && state.submitted==state.completed+1u);
    split_done(1u,0u,controller_fn);complete_return();
    for(unsigned i=0u;i<4u;i++) split_cycle();
    CHECK(restarts()==5u && state.submitted==state.completed && !state.error && !state.runtime_result);
    printf("five restarts: submitted=%u completed=%u restarts=%u\n",state.submitted,state.completed,restarts());
}
/* (d) Each condition failing in turn: today's code 1, RESULT 0x7000n with the
 * word read, and the capture left pending. */
static void refusals(void) {
    for(unsigned n=1u;n<=9u;n++) {
        reader_setup();split_cycle();pending(CAPTURED_KIND);next_start();
        const struct kui_vmu_native_passive_frame *f=&frame;
        uint32_t manager=value_at(input.driver.manager_cell);
        unsigned condition=n;
        switch(n) {
        case 1u:state.armed=0u;
            refusal_at=(uint32_t)(uintptr_t)&state.armed;refusal_value=0u;refusal_expect=1u;break;
        case 2u:++state.submitted;
            refusal_at=(uint32_t)(uintptr_t)&state.submitted;refusal_value=state.submitted;
            refusal_expect=state.completed+1u;break;
        case 3u:overlay.pending=1u;
            refusal_at=(uint32_t)(uintptr_t)&overlay.pending;refusal_value=1u;refusal_expect=0u;break;
        case 4u:f=NULL;refusal_at=0u;refusal_value=0u;refusal_expect=1u;break;
        case 5u:condition=4u;frame.r12=2u;refusal_at=12u;refusal_value=2u;refusal_expect=1u;break;
        case 6u:condition=4u;frame.r14=input.driver.lock_cell;
            refusal_at=14u;refusal_value=frame.r14;refusal_expect=input.driver.manager_cell;break;
        case 7u:condition=5u;put(input.driver.manager_cell,4u,manager+0x2000u);
            refusal_at=frame.r14;refusal_value=manager+0x2000u;refusal_expect=input.driver.manager_initial;break;
        case 8u:condition=6u;put(manager+0xfc0u,4u,0u);
            refusal_at=manager+0xfc0u;refusal_value=0u;refusal_expect=1u;break;
        default:condition=7u;put(0xa05f6c18u,4u,1u);
            refusal_at=0xa05f6c18u;refusal_value=1u;refusal_expect=0u;break;
        }
        uint32_t submitted=state.submitted,completed=state.completed;
        unsigned code=submit_code(f);
        printf("refusal %u (condition %u): code=%u result=%08x at=%08x value=%08x expect=%08x\n",
               n,condition,code,state.runtime_result,state.fault_at,state.fault_value,state.fault_expect);
        CHECK(code==1u && state.runtime_result==UINT32_C(0x70000)+condition);
        CHECK(state.fault_at==refusal_at && state.fault_value==refusal_value && state.fault_expect==refusal_expect);
        CHECK(!restarts() && state.pending && state.submitted==submitted && state.completed==completed);
        CHECK(controller_pair.pending==NATIVE_CONTROLLER_CAPTURED);
        frame.r12=1u;frame.r14=input.driver.manager_cell;
    }
}
/* (f) After a retire, a stale end that comes once nothing is pending stops
 * with 8; one that comes while the new transfer runs is shown as it is. */
static void late_ends(void) {
    reader_setup();split_cycle();pending(CAPTURED_KIND);next_start();split_submit_ok();
    split_done(1u,0u,controller_fn);complete_return();
    unsigned code=complete_code();
    printf("late end, nothing pending: code=%u\n",code);
    CHECK(code==8u);
    reader_setup();split_cycle();pending(CAPTURED_KIND);next_start();split_submit_ok();
    put(0xa05f6c18u,4u,1u);
    code=complete_code();
    printf("late end, new transfer running: code=%u result=%08x at=%08x value=%08x expect=%08x\n",
           code,state.runtime_result,state.fault_at,state.fault_value,state.fault_expect);
}
#else
/* (e) Without the switch, (b)'s inputs stop with code 1 and RESULT 0. */
static void without_switch(void) {
    for(unsigned kind=0u;kind<3u;kind++) {
        reader_setup();split_cycle();pending((enum kind)kind);next_start();
        unsigned code=submit_code(&frame);
        printf("without switch %s: code=%u result=%08x\n",kind_name[kind],code,state.runtime_result);
        CHECK(code==1u && !state.runtime_result && state.pending);
    }
}
#endif
#if KUI_NATIVE_HEAP_RESTART_START
/* docs/cdda-h2-spec.md 5.8 check 4 (fix H2-A): the worker's witness. A row
 * whose restart slot is the startup slot accepts the handler there and
 * refuses the low heap hook; UT's row (its slot apart) is as before. */
static void start_setup(uint32_t slot) {
    split_prepare();
    input.diagnostics=KUI_VMU_NATIVE_DIAGNOSTICS_READER_ONLY;
    memset(&input.durable,0,sizeof(input.durable));
    memset(&kui_native_heap_restart_block,0,sizeof(kui_native_heap_restart_block));
    kui_native_heap_restart_block.slot=slot;
    arm();install_hooks();
}
static void heap_start_witness(void) {
    const uint32_t handler=(uint32_t)(uintptr_t)kui_native_heap_restart_entry;
    /* A start row: the stage writes the handler into the startup slot. */
    start_setup(input.lease.owner.initializer_slot);
    const uint32_t slot=input.lease.owner.initializer_slot;
    CHECK(!installed_hooks_valid());          /* the low heap hook is still there */
    put(slot,4u,handler);CHECK(installed_hooks_valid());
    put(slot,4u,input.low_heap_hook);CHECK(!installed_hooks_valid());
    put(slot,4u,handler^4u);CHECK(!installed_hooks_valid());
    put(slot,4u,handler);CHECK(installed_hooks_valid());
    printf("start row: handler accepted, low heap hook refused\n");
    /* UT's row: its own slot apart, the startup slot keeps the low heap hook. */
    const uint32_t other=UINT32_C(0x8c0f0000);
    start_setup(other);
    put(other,4u,handler);CHECK(installed_hooks_valid());
    put(slot,4u,handler);CHECK(!installed_hooks_valid());
    put(slot,4u,input.low_heap_hook);CHECK(installed_hooks_valid());
    put(other,4u,input.low_heap_hook);CHECK(!installed_hooks_valid());
    put(other,4u,handler);CHECK(installed_hooks_valid());
    printf("UT row: as before\n");
    memset(&kui_native_heap_restart_block,0,sizeof(kui_native_heap_restart_block));
}
#endif
#ifdef KUI_DRIVER_RESTART_TEST_MAIN
int KUI_DRIVER_RESTART_TEST_MAIN(void);
int KUI_DRIVER_RESTART_TEST_MAIN(void) {
#else
int main(void) {
#endif
    setvbuf(stdout,NULL,_IONBF,0);
    ordinary_digest();
#if KUI_NATIVE_DRIVER_RESTART
    retire_each_kind();
    five_restarts();
    refusals();
    late_ends();
#else
    without_switch();
#endif
#if KUI_NATIVE_HEAP_RESTART_START
    heap_start_witness();
#endif
    (void)refusal_at;(void)refusal_value;(void)refusal_expect;(void)submit_code;(void)complete_code;
    printf("driver restart host model: %u checks\n",checks);
    return 0;
}
