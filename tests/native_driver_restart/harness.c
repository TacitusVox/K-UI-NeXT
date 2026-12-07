/* SPDX-License-Identifier: GPL-3.0-only */
/* docs/cdda-d1-spec-s-h1.md 2.8, the linked model of fix S: the production
 * worker C (src/loader/vmu_native_passive.c with its split controller path),
 * compiled for the host as tests/test_vmu_native_split_controller.c builds it,
 * bound to Speed Devils' own driver. tests/test_native_driver_restart.py runs
 * the game's driver in an SH model that shares this file's 16 MiB main RAM
 * and Maple registers, and calls in here at the submit hook and the
 * completion hook.
 *
 * The reader's config is K-UI's discovery and layout proof of the supplied
 * program (the same production C as the GUI's). The heap lease, exits and
 * card hand-off stay the persistent fixture's: this model covers the
 * controller transfer, not the lease. The fixture's heap entries, exits and
 * allocator table lie at 8C011100-8C011107 and 8C013000-8C0135FF, inside the
 * program; those bytes keep the fixture's words and the SH model refuses to
 * run or touch them (the Python side checks). */
#define KUI_SPLIT_CONTROLLER_TEST_MAIN original_split_tests
#include "../test_vmu_native_split_controller.c"

static kui_retail_async_region_type region;
void *kui_vmu_native_reader_test_region(uint32_t address) {
    (void)address;
    return &region;
}
#if KUI_NATIVE_HEAP_RESTART
/* No second heap start is staged for this game; the block stays empty. */
const char kui_native_heap_restart_entry[4],kui_native_heap_restart_return[4];
struct kui_native_heap_restart_block kui_native_heap_restart_block;
#endif
#ifndef KUI_NATIVE_DRIVER_RESTART
#define KUI_NATIVE_DRIVER_RESTART 0
#endif

/* The fixture's own words inside the program's span: kept, never the game's. */
static const uint32_t kept[][2]={{0x0c011100u,0x0c011108u},{0x0c013000u,0x0c013600u}};

int harness_kept(unsigned i,uint32_t *begin,uint32_t *end) {
    if(i>=sizeof(kept)/sizeof(kept[0])) return 0;
    *begin=kept[i][0];*end=kept[i][1];return 1;
}
uint8_t *harness_memory(void) {return memory;}
uint32_t *harness_mmio(void) {return mmio;}
unsigned harness_bus_reads(void) {return bus_reads;}

static uint32_t layout_rule;
uint32_t harness_layout_rule(void) {return layout_rule;}
/* K-UI's proof of a program, without arming: out as harness_setup's. */
int harness_discover(const uint8_t *image,uint32_t n,uint32_t *out) {
    struct kui_vmu_native_discovery d;struct kui_vmu_native_layout l;
    if(n<0x300u || n>0x5e0000u ||
       !kui_vmu_native_discover_layout_rules(image,n,UINT32_C(0x8c010000),&d,&l,NULL,true,&layout_rule))
        return 2;
    const uint32_t values[16]={d.submit,d.resume,d.completion_slot,d.completion_call,d.consumer,
        d.manager_cell,d.manager_initial,d.lock_cell,l.tx_base,l.rx_base,d.family,0u,0u,
        d.gate,d.ready,d.initializer};
    memcpy(out,values,sizeof(values));
    return 0;
}
/* out: submit, resume, completion_slot, completion_call, consumer,
 * manager_cell, manager_initial, lock_cell, tx_base, rx_base, family,
 * submit_hook, complete_hook, gate, ready, initializer. */
int harness_setup(const uint8_t *image,uint32_t n,uint32_t *out) {
    struct kui_vmu_native_discovery d;struct kui_vmu_native_layout l;
    if(n<0x300u || n>0x5e0000u) return 1;
    /* The GUI's proof with round D-1's layout rules, as K-UI builds it. */
    if(!kui_vmu_native_discover_layout_rules(image,n,UINT32_C(0x8c010000),&d,&l,NULL,true,&layout_rule))
        return 2;
    split_prepare();
    input.diagnostics=KUI_VMU_NATIVE_DIAGNOSTICS_READER_ONLY;
    memset(&input.durable,0,sizeof(input.durable));
    input.driver=d;input.layout=l;input.tx_base=l.tx_base;
    input.exits.image_bytes=input.lease.owner.image_bytes=d.image_bytes;
    input.runtime.rx_layout=l.rx_layout;input.runtime.rx_base=l.rx_base;
    memcpy(input.runtime.rx_slots,l.rx_slots,sizeof(l.rx_slots));
    input.runtime.gun_flag=l.gun_flag;
    input.runtime.timer1_callback=l.timer1_callback;input.runtime.timer2_callback=l.timer2_callback;
    kui_vmu_native_passive_resume=d.resume;kui_vmu_native_passive_consumer=d.consumer;
    /* A freshly loaded program: its span holds its bytes, the rest of the
     * game's area is zero; the fixture's kept words and lease stay. */
    static uint8_t keep[2][0x600];
    for(unsigned i=0u;i<2u;i++)
        memcpy(keep[i],memory+kept[i][0]-0x0c000000u,kept[i][1]-kept[i][0]);
    memset(memory+0x10000u,0,0x5e0000u);
    memcpy(memory+0x10000u,image,n);
    for(unsigned i=0u;i<2u;i++)
        memcpy(memory+kept[i][0]-0x0c000000u,keep[i],kept[i][1]-kept[i][0]);
    memset(mmio,0,sizeof(mmio));
#if KUI_NATIVE_DRIVER_RESTART
    driver_restarts=0u;     /* the worker's data is zero at each load */
#endif
    int result=kui_vmu_native_passive_arm(&input,NULL);
    if(result) return 100-result;
#if KUI_VMU_NATIVE_CACHED_CODE
    live_sp-=UINT32_C(0x20000000);
#endif
    install_hooks();
    if(!reader_only() || state.pending || controller_pair.pending) return 4;
    const uint32_t values[16]={d.submit,d.resume,d.completion_slot,d.completion_call,d.consumer,
        d.manager_cell,d.manager_initial,d.lock_cell,l.tx_base,l.rx_base,d.family,
        kui_vmu_native_worker_exports.submit_hook,kui_vmu_native_worker_exports.complete_hook,
        d.gate,d.ready,d.initializer};
    memcpy(out,values,sizeof(values));
    return 0;
}
/* regs: r0..r15, sr, pr, gbr, mach, macl. The frame is the hook's: the
 * caller's registers and SR as they stood at the patched site. */
static void frame_from(const uint32_t *regs,struct kui_vmu_native_passive_frame *f) {
    f->gbr=regs[18];f->macl=regs[20];f->mach=regs[19];f->pr=regs[17];
    f->r14=regs[14];f->r13=regs[13];f->r12=regs[12];f->r11=regs[11];f->r10=regs[10];
    f->r9=regs[9];f->r8=regs[8];f->r7=regs[7];f->r6=regs[6];f->r5=regs[5];f->r4=regs[4];
    f->r3=regs[3];f->r2=regs[2];f->sr=regs[16];f->r1=regs[1];
}
static struct kui_vmu_native_passive_frame call_frame;
/* kind 0: the submit hook (the split entry the CD music reader links);
 * kind 1: the completion hook. Returns the terminal code, 0 for a return. */
unsigned harness_call(unsigned kind,const uint32_t *regs) {
    frame_from(regs,&call_frame);
    terminal_error=0u;
    if(setjmp(terminal)==0) {
        if(kind) kui_vmu_native_passive_complete(&call_frame);
        else kui_vmu_native_passive_split_submit(&call_frame);
        return 0u;
    }
    return terminal_error?terminal_error:UINT32_MAX;
}
/* out: submitted, completed, pending, pair, error, result, at, value,
 * expect, prepared, restarts, switch. */
void harness_state(uint32_t *out) {
    const uint32_t values[12]={state.submitted,state.completed,state.pending,controller_pair.pending,
        state.error,state.runtime_result,state.fault_at,state.fault_value,state.fault_expect,
        overlay.stats.prepared,
#if KUI_NATIVE_DRIVER_RESTART
        driver_restarts,
#else
        0u,
#endif
        KUI_NATIVE_DRIVER_RESTART};
    memcpy(out,values,sizeof(values));
}
