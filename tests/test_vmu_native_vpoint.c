/* SPDX-License-Identifier: GPL-3.0-only */
/* The two complete owner executables are external, read-only inputs. */
#include "kui/native_sdk_proof_capability.h"
#include "kui/native_vpoint.h"
#include "kui/sha256_prefix.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned checks;
#define CHECK(x) do {++checks;if(!(x)){fprintf(stderr,"VP proof failed at %u\n",__LINE__);exit(1);}} while(0)
static void reseal(uint8_t *wire) {
    struct kui_sha256 hash;kui_sha256_init(&hash);kui_sha256_update(&hash,wire,992u);
    kui_sha256_digest(&hash,wire+992u);
}
static void check_file(const char *path,unsigned id) {
    FILE *f=fopen(path,"rb");CHECK(f && !fseek(f,0,SEEK_END));
    const long bytes=ftell(f);CHECK(bytes>0 && !fseek(f,0,SEEK_SET));
    const size_t n=(size_t)bytes;
    uint8_t *p=malloc(n);
    CHECK(p && fread(p,1u,n,f)==n && !fclose(f));
    struct kui_sha256_prefix marks={0};uint8_t sha[32];
    kui_sha256_prefix_hash(&marks,p,n,sha);
    const struct kui_native_vpoint *vp=kui_native_vpoint_image(n,sha);
    CHECK(vp && n==(id==1395u?1514304u:1512224u));
    const uint32_t base=0x8c010000u,rules=KUI_NATIVE_EXIT_RULE_KUI_BITS |
        KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF | KUI_VMU_NATIVE_RESOLUTION_START_ROWS;
    struct kui_vmu_native_resolution r,replayed;
    uint8_t wire[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES],digest[32];
    uint32_t applied=0;bool proof=false;
    CHECK(!kui_vmu_native_resolution_cache_build_heap(p,n,base,wire,sizeof(wire),&r,&marks,
        rules&~KUI_VMU_NATIVE_RESOLUTION_START_ROWS,&proof,&applied,true));
    CHECK(!kui_vmu_native_resolution_cache_build_heap(p,n,base,wire,sizeof(wire),&r,&marks,
        rules&~KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF,&proof,&applied,true));
    CHECK(!kui_vmu_native_resolution_cache_build_heap(p,n,base,wire,sizeof(wire),&r,&marks,
        rules,&proof,&applied,false));
    CHECK(kui_vmu_native_resolution_cache_build_heap(p,n,base,wire,sizeof(wire),&r,&marks,
        rules,&proof,&applied,true));
    CHECK(proof && applied==KUI_VMU_NATIVE_LAYOUT_RULE_D10 && wire[20]==9u);
    CHECK(r.driver.family==KUI_VMU_NATIVE_FAMILY_UNIFORM_V1 && r.driver.lock_cell==0x8c076220u &&
        r.driver.image_bytes==n && r.exits.family==4u && r.layout.initializer_call==0x8c08b792u);
    CHECK(r.heap.family==KUI_VMU_NATIVE_HEAP_V201 && r.heap.initializer==vp->initializer &&
        r.heap.initializer_slot==0x8c08b828u && r.call.call==0x8c08b738u &&
        r.call.return_pr==0x8c08b73cu && r.call.entry_begin==0x8c900000u &&
        r.call.entry_bytes==0x6f0000u && !kui_vmu_native_pool_overlaps_program(&r));
    CHECK(kui_vmu_native_resolution_cache_record_digest(wire,sizeof(wire),digest) &&
        !memcmp(digest,vp->record,32u));
    CHECK(kui_vmu_native_resolution_cache_replay(p,n,base,wire,sizeof(wire),digest,&replayed));
    struct kui_vmu_native_heap_preclear plan;
    CHECK(kui_vmu_native_heap_preclear_plan(p,n,sha,&r.heap,&r.call,&plan)==1);
    CHECK(plan.slot==0x8c08b820u && plan.return_pr==r.call.load && plan.target==vp->clear &&
        plan.begin==r.call.entry_begin && plan.bytes==r.call.entry_bytes);
    uint8_t module[0x220]={0},*cap=module+KUI_NATIVE_EXIT_RULE_OFFSET;
    memcpy(cap,KUI_NATIVE_EXIT_RULE_MAGIC,8u);cap[8]=KUI_NATIVE_EXIT_RULE_VERSION;
    cap[12]=0xff;cap[13]=0x03;cap[14]=0xa0;cap[15]=0xff;
    CHECK(!kui_native_reader_admits_sdk_proof(module,sizeof(module),true,&r));
    cap[14]|=0x02;
    CHECK(kui_native_reader_admits_sdk_proof(module,sizeof(module),true,&r));
    CHECK(!kui_native_reader_admits_sdk_proof(module,sizeof(module),false,&r));
    cap[15]&=0x7fu;CHECK(!kui_native_reader_admits_sdk_proof(module,sizeof(module),true,&r));
    /* Change the type, owner or roles and recompute the wire seal. */
    const size_t fields[]={20u,24u,32u,64u+72u,64u+104u+16u,64u+104u+440u+28u,
        64u+104u+440u+72u+8u,64u+104u+440u+72u+12u};
    for(size_t i=0;i<sizeof(fields)/sizeof(fields[0]);i++) {
        uint8_t bad[sizeof(wire)];memcpy(bad,wire,sizeof(bad));
        bad[fields[i]]^=fields[i]==20u?8u:4u;reseal(bad);
        CHECK(!kui_vmu_native_resolution_cache_record_digest(bad,sizeof(bad),digest));
    }
    const struct kui_vmu_native_heap_preclear saved=plan;
    sha[31]^=1u;
    CHECK(kui_vmu_native_heap_preclear_plan(p,n,sha,&r.heap,&r.call,&plan)==-1);
    sha[31]^=1u;
    CHECK(kui_vmu_native_heap_preclear_plan(p,n-1u,sha,&r.heap,&r.call,&plan)==-1);
    struct kui_vmu_native_heap_call wrong=r.call;wrong.return_pr+=2u;
    CHECK(kui_vmu_native_heap_preclear_plan(p,n,sha,&r.heap,&wrong,&plan)==-1);
    /* Each instruction or literal independently with the old digest. */
    const size_t first[]={0x7b728u,vp->clear-base,0x7b81cu},count[]={10u,12u,8u};
    for(size_t block=0;block<3u;block++)for(size_t i=0;i<count[block];i++) {
        size_t at=first[block]+i*2u;p[at]^=1u;
        CHECK(kui_vmu_native_heap_preclear_plan(p,n,sha,&r.heap,&r.call,&plan)==-1);
        p[at]^=1u;
    }
    for(unsigned i=0;i<2u;i++) {
        uint8_t copy[4];memcpy(copy,p+0x100u,4u);
        const uint32_t alias=0xac08b820u+8u*i;
        for(unsigned j=0;j<4u;j++)p[0x100u+j]=(uint8_t)(alias>>(8u*j));
        CHECK(kui_vmu_native_heap_preclear_plan(p,n,sha,&r.heap,&r.call,&plan)==-1);
        memcpy(p+0x100u,copy,4u);
        memcpy(copy,p+0x7b800u,2u);
        p[0x7b800u]=(uint8_t)(7u+i*2u);p[0x7b801u]=0xd1u;
        CHECK(kui_vmu_native_heap_preclear_plan(p,n,sha,&r.heap,&r.call,&plan)==-1);
        memcpy(p+0x7b800u,copy,2u);
    }
    CHECK(!memcmp(&saved,&plan,sizeof(plan)));
    p[0x7b78au]^=1u;
    CHECK(!kui_vmu_native_resolution_cache_replay(p,n,base,wire,sizeof(wire),vp->record,&replayed));
    p[0x7b78au]^=1u;
    CHECK(kui_vmu_native_heap_preclear_plan(p,n,sha,&r.heap,&r.call,&plan)==1);
    printf("%u D10 %08x clear %08x heap %08x PR %08x\n",id,r.layout.initializer_call,
        plan.target,r.heap.initializer,r.call.return_pr);
    kui_sha256_prefix_free(&marks);free(p);
}
int main(int argc,char **argv) {
    CHECK(argc==3);
    check_file(argv[1],1395u);check_file(argv[2],1396u);
    printf("Vanishing Point passed %u checks\n",checks);
}
