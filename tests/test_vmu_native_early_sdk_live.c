/* SPDX-License-Identifier: GPL-3.0-only */
/* docs/cdda-early-sdk-spec.md 5, check 7 (authored model): the runtime
 * check, the live check and the layout bind accept one pd 1.09 (family 4)
 * manager image laid out at Wetrix+ (E)'s offsets (the manager cell at
 * manager_initial+0x10F4, every field 8 bytes lower, no gun flag, a cached
 * lock pointer) and refuse the same record over an image at pd 1.50's
 * offsets. Built with KUI_NATIVE_EARLY_SDK=1 over the production sources. */
#define main persistent_regression_main
#include "test_vmu_native_persistent.c"
#undef main
#if !KUI_NATIVE_EARLY_SDK
#error "Build this test with -DKUI_NATIVE_EARLY_SDK=1"
#endif
static struct kui_vmu_native_live plan;
/* The manager's fields from 0xFC0 to 0x1100 move 8 bytes lower. */
static void pd109_image(void) {
    uint8_t *m=memory+0x300000u;
    memmove(m+0xfb8u,m+0xfc0u,0x140u);memset(m+0x10f8u,0,8u);
}
static void pd109_record(bool shifted) {
    fixture();
    input.driver.family=KUI_VMU_NATIVE_FAMILY_PD109_V1;
    input.driver.manager_cell=0x0c3010f4u;
    input.layout.gun_flag=0u;
    /* Unshifted, the record's cell holds pd 1.50's MDST base instead. */
    if(shifted) pd109_image();
    /* The lock cell holds the lock cell + 4, as family 2; its byte held. */
    input.driver.lock_cell=0x8c011000u;
    put(input.driver.lock_cell,4u,kui_vmu_native_lock_pointer(&input.driver));
    put(0x0c011004u,1u,0x80u);
}
static uint32_t shift_of(bool shifted) {return shifted?8u:0u;}
static struct kui_vmu_native_runtime_boundary pd109_boundary(unsigned bank,unsigned phase,bool shifted) {
    uint32_t source=physical(input.tx_base)+bank*0x3000u,s=shift_of(shifted);
    put(0xa05f6c04u,4u,source);
    put(0x0c3010b0u-s,4u,source|0xa0000000u);put(0x0c3010b4u-s,4u,bank^phase);
    put(0x0c3010b8u-s,4u,bank^phase);put(0x0c300fc0u-s,4u,phase?0u:1u);
    return (struct kui_vmu_native_runtime_boundary){phase,0xf0u,phase?0xf0u:0x60u,
        0x0c012226u,source,source,48u};
}
static void uniform(bool shifted) {
    struct kui_vmu_native_layout *l=&input.layout;uint32_t s=shift_of(shifted);
    l->rx_layout=KUI_VMU_NATIVE_RX_UNIFORM48;l->inputs=1u;
    memset(l->input_values,0,sizeof(l->input_values));memset(l->indices,0,sizeof(l->indices));
    l->input_values[0]=0xac500004u;l->indices[0]=0xac400000u;l->rx_base=0xac500020u;
    put(l->input_array,4u,l->input_values[0]);put(l->index_array,4u,l->indices[0]);
    put(0x0c300fc8u-s,4u,l->rx_base);
    for(unsigned i=0;i<48u;i++) {l->rx_slots[i]=l->rx_base+i*1024u;
        put(0x0c300fe8u-s+i*4u,4u,l->rx_slots[i]);}
}
static int full(const struct kui_vmu_native_runtime_boundary *b,struct kui_vmu_native_runtime_snapshot *out) {
    struct kui_vmu_native_runtime_config c=input.runtime;
    if(!kui_vmu_native_layout_bind(&input.layout,&input.driver,read_value,NULL,&c))
        return KUI_VMU_NATIVE_RUNTIME_INVALID;
    return kui_vmu_native_runtime_check(&input.driver,&c,b,read_value,NULL,out);
}
int main(void) {
    struct kui_vmu_native_runtime_snapshot out,expected;
    struct kui_vmu_native_layout_diagnostic diagnostic;
    unsigned accepted=0u,refused=0u;
    CHECK(kui_vmu_native_family_valid(KUI_VMU_NATIVE_FAMILY_PD109_V1));
    CHECK(!kui_vmu_native_family_valid(5u));
    CHECK(kui_vmu_native_caller_level_server(4u) && !kui_vmu_native_early_server(4u));
    CHECK(kui_vmu_native_manager_shift(4u)==8u && !kui_vmu_native_has_gun(4u));
    CHECK(kui_vmu_native_server_span(4u)==0x38u);
    for(unsigned f=1u;f<=3u;f++) CHECK(!kui_vmu_native_manager_shift(f) && kui_vmu_native_has_gun(f) &&
        kui_vmu_native_caller_level_server(f)==kui_vmu_native_early_server(f));
    for(unsigned geometry=0;geometry<2u;geometry++)
        for(unsigned bank=0;bank<2u;bank++) for(unsigned phase=0;phase<2u;phase++) {
        /* Wetrix+ (E)'s layout: accepted by the bind, the full runtime
         * check and the live check, at the caller's level too. */
        pd109_record(true);if(geometry) uniform(true);
        struct kui_vmu_native_runtime_boundary b=pd109_boundary(bank,phase,true);
        struct kui_vmu_native_runtime_config c=input.runtime;
        CHECK(kui_vmu_native_layout_bind_checked(&input.layout,&input.driver,read_value,NULL,&c,&diagnostic));
        CHECK(full(&b,&expected)==KUI_VMU_NATIVE_RUNTIME_VALID && expected.bank==bank);
        c=input.runtime;
        CHECK(kui_vmu_native_live_prepare(&plan,&input.layout,&input.driver,&c,&b,read_value,NULL,
            &out,&diagnostic)==KUI_VMU_NATIVE_RUNTIME_VALID);
        CHECK(!memcmp(&out,&expected,sizeof(out)));
        CHECK(kui_vmu_native_live_check(&plan,&input.driver,&b,read_value,NULL,&out)==KUI_VMU_NATIVE_RUNTIME_VALID);
        CHECK(!memcmp(&out,&expected,sizeof(out)));
        for(unsigned level=0;level<16u;level++) {
            struct kui_vmu_native_runtime_boundary at=b;at.inherited_sr=level<<4;
            CHECK(full(&at,&expected)==KUI_VMU_NATIVE_RUNTIME_VALID);
            CHECK(kui_vmu_native_live_check(&plan,&input.driver,&at,read_value,NULL,&out)==KUI_VMU_NATIVE_RUNTIME_VALID);
        }
        ++accepted;
        /* A nonzero word where pd 1.50 keeps its gun flag is not read. */
        put(0x0c012300u,4u,1u);CHECK(full(&b,&expected)==KUI_VMU_NATIVE_RUNTIME_VALID);
        /* The same record over pd 1.50's layout: refused. */
        pd109_record(false);if(geometry) uniform(false);
        b=pd109_boundary(bank,phase,false);c=input.runtime;
        CHECK(full(&b,&expected)!=KUI_VMU_NATIVE_RUNTIME_VALID);
        CHECK(kui_vmu_native_live_prepare(&plan,&input.layout,&input.driver,&c,&b,read_value,NULL,
            &out,NULL)!=KUI_VMU_NATIVE_RUNTIME_VALID);
        /* And a pd 1.50 record over the shifted image: refused too. */
        pd109_record(true);if(geometry) uniform(true);
        input.driver.family=KUI_VMU_NATIVE_FAMILY_UNIFORM_V1;input.driver.manager_cell=0x0c3010fcu;
        b=pd109_boundary(bank,phase,true);
        CHECK(full(&b,&expected)!=KUI_VMU_NATIVE_RUNTIME_VALID);
        refused+=2u;
    }
    printf("PASS native early SDK live checks: %u checks; family 4 accepted on %u images, refused on %u at the other layout\n",
        checks,accepted,refused);
    return 0;
}
