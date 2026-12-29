/* SPDX-License-Identifier: GPL-3.0-only */
/* docs/cdda-cleopatra-study.md 4.3, commit 2, the host model: the production
 * worker with a pd 2.02 record (family 6, a submit window at 2 mod 4, exit
 * family 26), in the CD music reader's reader-only mode. The frame's R12 and
 * R14 hold unrelated values throughout, as the game's do. */
#define KUI_DRIVER_RESTART_TEST_MAIN driver_restart_model_not_run
#include "test_native_driver_restart_host.c"
#if !KUI_NATIVE_PD202 || !KUI_NATIVE_DRIVER_RESTART
#error "Build this test with KUI_NATIVE_PD202=1 and KUI_NATIVE_DRIVER_RESTART=1"
#endif
uint32_t kui_vmu_native_passive_submit_pd109; /* the hooks' data word, assembly in the real build */
#define JUNK12 UINT32_C(0x00e0b2d1)
#define JUNK14 UINT32_C(0x8c0f1235)
/* Cleopatra Fortune's controller buffers are the uniform form, and its raw
 * pointers are masked down. */
static void uniform_layout(void) {
    struct kui_vmu_native_layout *l=&input.layout;
    l->rx_layout=KUI_VMU_NATIVE_RX_UNIFORM48;l->inputs=1u;
    memset(l->input_values,0,sizeof(l->input_values));memset(l->indices,0,sizeof(l->indices));
    l->input_values[0]=0x8c50001fu;l->indices[0]=0x8c40001fu;l->rx_base=0xac500000u;
    put(l->input_array,4u,l->input_values[0]);put(l->index_array,4u,l->indices[0]);
    put(0x0c300fc8u,4u,l->rx_base);
    for(unsigned i=0u;i<48u;i++) {
        l->rx_slots[i]=l->rx_base+i*1024u;put(0x0c300fe8u+i*4u,4u,l->rx_slots[i]);
    }
    input.runtime.rx_layout=l->rx_layout;input.runtime.rx_base=l->rx_base;
}
static void pd202_prepare(void) {
    split_prepare();uniform_layout();
    input.diagnostics=KUI_VMU_NATIVE_DIAGNOSTICS_READER_ONLY;
    memset(&input.durable,0,sizeof(input.durable));
    input.driver.family=KUI_VMU_NATIVE_FAMILY_PD202_V1;input.driver.gate_register=3u;
    input.driver.submit=0x8c012002u;input.driver.resume=0x8c01200eu;
    kui_vmu_native_passive_resume=input.driver.resume;
    input.exits.family=KUI_VMU_NATIVE_EXIT_PD202_PAIR;input.exits.count=2u;
    input.exits.entries[1]=input.exits.entries[0]+58u;input.exits.entries[2]=0u;
    frame.r12=JUNK12;frame.r14=JUNK14;
}
static void pd202_setup(void) {
    pd202_prepare();arm();install_hooks();
    CHECK(kui_vmu_native_passive_submit_pd109==input.driver.manager_cell);
    CHECK(installed_hooks_valid() && reader_only());
}
int main(void) {
    setvbuf(stdout,NULL,_IONBF,0);
    /* Ordinary cycles on both paths. */
    pd202_setup();restarts_base=driver_restarts;
    for(unsigned i=0u;i<6u;i++) {split_cycle();if(i&1u) general_cycle();}
    CHECK(state.submitted==9u && state.completed==9u && !state.error && !state.runtime_result && !restarts());
    CHECK(frame.r12==JUNK12 && frame.r14==JUNK14);
    /* A driver that starts again retires its old capture, as family 1's. */
    for(unsigned kind=0u;kind<3u;kind++) {
        pd202_setup();restarts_base=driver_restarts;split_cycle();pending((enum kind)kind);next_start();split_submit_ok();
        CHECK(restarts()==1u);split_done(1u,0u,controller_fn);complete_return();split_cycle();
        CHECK(!state.error && state.submitted==state.completed);
    }
    /* What family 6 has no register for is still read: the manager cell, the
     * lock (uncached, held) and the ready word. Each wrong word stops the
     * split path and then the full submit. */
    for(unsigned n=0u;n<5u;n++) {
        pd202_setup();split_cycle();split_batch(1u,0u,0u);
        if(n==0u) put(input.driver.manager_cell,4u,input.driver.manager_initial+0x2000u);
        if(n==1u) put(input.driver.lock_cell,4u,input.driver.lock_cell+4u);   /* cached */
        if(n==2u) put(kui_vmu_native_lock_pointer(&input.driver),1u,0u);      /* not held */
        if(n==3u) put(input.driver.manager_initial+0xfc0u,4u,0u);             /* not ready */
        if(n==4u) put(input.driver.manager_initial+0x10f4u,4u,0xa05f6c04u);   /* another register base */
        unsigned code=submit_code(&frame);
        printf("changed word %u: code=%u result=%08x at=%08x\n",n,code,state.runtime_result,state.fault_at);
        CHECK(code);
    }
    /* A family-1 record with this frame is refused: the change is family 6's. */
    pd202_prepare();input.driver.family=KUI_VMU_NATIVE_FAMILY_UNIFORM_V1;input.driver.gate_register=12u;
    CHECK(kui_vmu_native_passive_arm(&input,NULL)<0 && !state.armed); /* 2 mod 4 */
    split_prepare();input.diagnostics=KUI_VMU_NATIVE_DIAGNOSTICS_READER_ONLY;memset(&input.durable,0,sizeof(input.durable));
    kui_vmu_native_passive_resume=input.driver.resume;
    arm();install_hooks();CHECK(!kui_vmu_native_passive_submit_pd109);
    split_batch(1u,0u,0u);frame.r12=JUNK12;frame.r14=JUNK14;CHECK(submit_code(&frame)==2u);
    /* And a family-6 window at 0 mod 4. */
    pd202_prepare();input.driver.submit-=2u;input.driver.resume-=2u;kui_vmu_native_passive_resume=input.driver.resume;
    CHECK(kui_vmu_native_passive_arm(&input,NULL)<0 && !state.armed);
    printf("pd 2.02 worker host model: %u checks\n",checks);
    return 0;
}
