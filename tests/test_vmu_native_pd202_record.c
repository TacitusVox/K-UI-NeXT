/* SPDX-License-Identifier: GPL-3.0-only */
/* docs/cdda-cleopatra-study.md 4.3, commit 1: the pd 2.02 record (driver
 * family 6, gate register 3, exit family 26) in the reader's own checks. The
 * addresses are Cleopatra Fortune's; the image is authored filler with its
 * own SHA-256, so this proves the record's form, not the program. Built
 * without KUI_NATIVE_PD202 it checks that the same record is refused. */
#include "kui/vmu_native_resolution_cache.h"
#include "kui/vmu_native_cache.h"
#include "kui/hash.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned checks;
#define CHECK(x) do {++checks;if(!(x)){fprintf(stderr,"pd 2.02 record check failed at %u: %s\n",__LINE__,#x);exit(1);}}while(0)
#define IMAGE_BYTES 558756u
#define FAMILY 6u
#define PAIR 26u
static const uint32_t load=UINT32_C(0x8c010000);
static uint8_t image[IMAGE_BYTES];
static void sha(const void *p,size_t n,uint8_t out[32]) {
    struct kui_sha256 h;kui_sha256_init(&h);kui_sha256_update(&h,p,n);kui_sha256_digest(&h,out);
}
static void record(struct kui_vmu_native_resolution *r) {
    memset(r,0,sizeof(*r));
    r->driver=(struct kui_vmu_native_discovery){.version=1u,.bytes=sizeof(r->driver),.family=FAMILY,
        .image_bytes=IMAGE_BYTES,.load_address=load,.requirements=KUI_VMU_NATIVE_REQUIREMENTS,
        .submit=0x8c029f32u,.resume=0x8c029f3eu,.initializer=0x8c029834u,.manager_cell=0x8c0a50f8u,
        .manager_initial=0x8c0a3ffcu,.lock_cell=0x8c02c458u,.completion_slot=0x8c01b5f0u,
        .completion_call=0x8c01b538u,.consumer=0x8c02a0d8u,.gate=0x8c02a04cu,.ready=0x8c02a0bcu,.gate_register=3u};
    sha(image,sizeof(image),r->driver.image_sha256);
    r->layout=(struct kui_vmu_native_layout){.version=1u,.bytes=sizeof(r->layout),.initializer=0x8c029834u,
        .initializer_wrapper=0x8c01b05cu,.initializer_call=0x8c03b4f8u,.tx_base=0xac0c6760u,
        .rx_layout=KUI_VMU_NATIVE_RX_UNIFORM48,.rx_base=0xac0ba740u,.gun_flag=0x8c0a1f8cu,
        .timer1_callback=0x8c099430u,.timer2_callback=0x8c099438u,.inputs=1u,
        .input_array=0x8c03b59cu,.index_array=0x8c03b598u};
    r->layout.input_values[0]=0x8c0ba75fu;r->layout.indices[0]=0x8c0c677fu;
    for(unsigned i=0;i<48u;i++) r->layout.rx_slots[i]=r->layout.rx_base+1024u*i;
    r->heap=(struct kui_vmu_native_heap){.version=KUI_VMU_NATIVE_HEAP_VERSION,.bytes=sizeof(r->heap),
        .family=KUI_VMU_NATIVE_HEAP_TAIL32,.layout=KUI_VMU_NATIVE_HEAP_DISPATCH2,.image_bytes=IMAGE_BYTES,.load=load,
        .initializer=0x8c01459cu,.initializer_slot=0x8c03b58cu,.initializer_target=0x8c01459cu,.release=0x8c01474cu};
    r->call=(struct kui_vmu_native_heap_call){.load=0x8c03b4ceu,.call=0x8c03b4dau,.return_pr=0x8c03b4deu,
        .entry_begin=0x8c18c940u,.entry_bytes=0x00e736c0u};
    r->exits=(struct kui_vmu_native_exit){.version=KUI_VMU_NATIVE_EXIT_VERSION,.bytes=sizeof(r->exits),.family=PAIR,
        .load=load,.image_bytes=IMAGE_BYTES,.count=2u,.entries={0x8c0137bcu,0x8c0137f6u,0u,0u},
        .bios_vector_literal=0x8c013828u,.cleanup=0x8c01ebc8u};
}
static bool encodes(const struct kui_vmu_native_resolution *r) {
    uint8_t wire[1024];return kui_vmu_native_resolution_cache_encode(r,wire,sizeof(wire));
}
#if KUI_NATIVE_PD202
static uint8_t good[1024];
static uint32_t get32(const uint8_t *p) {
    return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
static void put32(uint8_t *p,uint32_t v) {for(unsigned i=0;i<4u;i++) p[i]=(uint8_t)(v>>(8u*i));}
/* One word of the good record changed and its own checksum made again: the
 * record's checks refuse it, whatever the checksum says. */
static void refused_word(unsigned at,uint32_t was,uint32_t value) {
    uint8_t wire[1024],pin[32];memcpy(wire,good,sizeof(wire));
    CHECK(get32(wire+at)==was);put32(wire+at,value);sha(wire,992u,wire+992u);
    CHECK(!kui_vmu_native_resolution_cache_record_digest(wire,sizeof(wire),pin));
}
static uint32_t cell[2][2];static unsigned cells;
static uint32_t manager_words[0x1100u/4u];
static bool live(void *context,uint32_t address,unsigned width,uint32_t *value) {
    (void)context;if(width!=4u) return false;
    if(address-0x8c0a3ffcu<0x1100u) {*value=manager_words[(address-0x8c0a3ffcu)/4u];return true;}
    for(unsigned i=0;i<cells;i++) if(cell[i][0]==address) {*value=cell[i][1];return true;}
    return false;
}
static bool bind(const struct kui_vmu_native_resolution *r) {
    struct kui_vmu_native_runtime_config out={.version=1u,.bytes=sizeof(out),.lease_address=0x8c18c960u,
        .lease_bytes=0x47000u,.lease_header_bytes=32u};
    struct kui_vmu_native_layout_diagnostic diag;
    return kui_vmu_native_layout_bind_checked(&r->layout,&r->driver,live,NULL,&out,&diag);
}
#endif
int main(void) {
    struct kui_vmu_native_resolution r;
    for(size_t i=0;i<sizeof(image);i++) image[i]=(uint8_t)(i*17u+(i>>8)+1u);
    record(&r);
#if !KUI_NATIVE_PD202
    /* Every reader from before the switch: no family 6, no exit family 26. */
    uint8_t small[KUI_VMU_NATIVE_CACHE_BYTES];
    CHECK(!kui_vmu_native_family_valid(FAMILY) && !kui_vmu_native_exit_shape_valid(&r.exits));
    CHECK(!encodes(&r) && !kui_vmu_native_cache_encode(&r.driver,small,sizeof(small)));
    r.driver.gate_register=12u;CHECK(!encodes(&r));
    printf("pd 2.02 record: refused without the switch, %u checks\n",checks);
#else
    struct kui_vmu_native_resolution out,bad;uint8_t pin[32];
    CHECK(KUI_VMU_NATIVE_FAMILY_PD202_V1==FAMILY && KUI_VMU_NATIVE_EXIT_PD202_PAIR==PAIR);
    CHECK(KUI_VMU_NATIVE_EXIT_RULE_LAST==PAIR && KUI_VMU_NATIVE_EXIT_RULE_BIT(PAIR)==0x4000u);
    /* The family's helpers. */
    for(uint32_t f=0u;f<=8u;f++) CHECK(kui_vmu_native_family_valid(f)==(f>=1u && f<=6u));
    CHECK(kui_vmu_native_pd202(6u) && !kui_vmu_native_pd109(6u) && !kui_vmu_native_pd107(6u));
    CHECK(!kui_vmu_native_early_server(6u) && !kui_vmu_native_caller_level_server(6u));
    CHECK(!kui_vmu_native_manager_shift(6u) && kui_vmu_native_has_gun(6u) && !kui_vmu_native_cached_lock(6u));
    CHECK(kui_vmu_native_server_span(6u)==0x64u && kui_vmu_native_submit_phase(6u)==2u);
    CHECK(kui_vmu_native_lock_pointer(&r.driver)==0xac02c45cu);
    for(uint32_t f=1u;f<=5u;f++)
        CHECK(!kui_vmu_native_pd202(f) && kui_vmu_native_submit_phase(f)==(f>=4u?2u:0u));
    {
        struct {uint32_t r12,r13,r14;} frame={0x12u,0x13u,0x14u};
        CHECK(kui_vmu_native_start_value(&frame,6u)==1u && kui_vmu_native_manager_register(&frame,r.driver)==r.driver.manager_cell);
        bad=r;
        for(uint32_t f=1u;f<=5u;f++) {
            bad.driver.family=f;
            CHECK(kui_vmu_native_start_value(&frame,f)==(f>=4u?0x13u:0x12u));
            CHECK(kui_vmu_native_manager_register(&frame,bad.driver)==0x14u);
        }
    }
    /* The record goes out and comes back the same, and replays. */
    CHECK(kui_vmu_native_resolution_cache_encode(&r,good,sizeof(good)) && get32(good+20u)==6u);
    CHECK(kui_vmu_native_resolution_cache_inspect_config(good,sizeof(good),&out) && !memcmp(&out,&r,sizeof(r)));
    CHECK(kui_vmu_native_resolution_cache_record_digest(good,sizeof(good),pin));
    memset(&out,0,sizeof(out));
    CHECK(kui_vmu_native_resolution_cache_replay(image,sizeof(image),load,good,sizeof(good),pin,&out) && !memcmp(&out,&r,sizeof(r)));
    uint8_t small[KUI_VMU_NATIVE_CACHE_BYTES];struct kui_vmu_native_discovery d;
    CHECK(kui_vmu_native_cache_encode(&r.driver,small,sizeof(small)) && kui_vmu_native_cache_decode(&d,small,sizeof(small)) &&
        !memcmp(&d,&r.driver,sizeof(d)));
    /* Every byte of it is under the pin. */
    for(unsigned at=0u;at<sizeof(good);at++) {
        uint8_t wire[1024];memcpy(wire,good,sizeof(wire));wire[at]^=1u;
        CHECK(!kui_vmu_native_resolution_cache_replay(image,sizeof(image),load,wire,sizeof(wire),pin,&out));
    }
    /* Any one fact changed, with a checksum of its own. */
    for(uint32_t f=0u;f<=7u;f++) if(f!=6u) refused_word(72u,6u,f);
    for(uint32_t g=0u;g<16u;g++) if(g!=3u) refused_word(132u,3u,g);
    for(uint32_t f=0u;f<=30u;f++) if(f!=PAIR) refused_word(708u,PAIR,f);
    for(uint32_t n=0u;n<=4u;n++) if(n!=2u) refused_word(720u,2u,n);
    refused_word(724u,0x8c0137bcu,0x8c0137beu);refused_word(724u,0x8c0137bcu,0u);
    refused_word(728u,0x8c0137f6u,0x8c0137f4u);refused_word(728u,0x8c0137f6u,0x8c0137bcu+48u);
    refused_word(728u,0x8c0137f6u,0x8c0137bcu+54u);
    refused_word(732u,0u,0x8c013900u);refused_word(736u,0u,0x8c013900u);refused_word(744u,0u,0x8c013900u);
    refused_word(20u,6u,1u); /* the record's kind */
    /* Both ways: the pair with another driver, gate 3 with another driver. */
    for(uint32_t f=1u;f<=5u;f++) for(uint32_t g=0u;g<2u;g++) {
        bad=r;bad.driver.family=f;bad.driver.gate_register=g?12u:3u;CHECK(!encodes(&bad));
        CHECK(kui_vmu_native_cache_encode(&bad.driver,small,sizeof(small))==(g!=0u));
    }
    /* The live bind: this program masks its raw pointers down. */
    manager_words[0xfc4u/4u]=r.layout.tx_base;manager_words[0xfc8u/4u]=r.layout.rx_base;
    for(unsigned i=0;i<48u;i++) manager_words[0xfe8u/4u+i]=r.layout.rx_slots[i];
    cell[0][0]=r.layout.input_array;cell[0][1]=r.layout.input_values[0];
    cell[1][0]=r.layout.index_array;cell[1][1]=r.layout.indices[0];
    cells=2u;manager_words[0x10fcu/4u]=r.driver.manager_initial; /* the manager cell, one word before its end */
    CHECK(bind(&r));
    bad=r;bad.driver.family=1u;CHECK(!bind(&bad)); /* family 1 rounds up */
    bad=r;bad.layout.rx_base+=32u;for(unsigned i=0;i<48u;i++) bad.layout.rx_slots[i]+=32u;CHECK(!bind(&bad));
    bad=r;bad.layout.tx_base+=32u;CHECK(!bind(&bad));
    cell[0][1]^=1u;CHECK(!bind(&r));cell[0][1]^=1u;
    manager_words[0xfe8u/4u+47u]^=1024u;CHECK(!bind(&r));manager_words[0xfe8u/4u+47u]^=1024u;
    CHECK(bind(&r));
    printf("pd 2.02 record: %u checks (form, codec, replay, one-word changes, live bind)\n",checks);
#endif
    return 0;
}
