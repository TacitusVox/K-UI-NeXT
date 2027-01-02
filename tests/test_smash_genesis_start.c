/* SPDX-License-Identifier: GPL-3.0-only */
/* K-UI's part for tests/test_smash_genesis_start.py: the two built modules as
 * capsules on a card, with an authored save card and disc map, and the record
 * the menu's module keeps in low memory.
 * Usage: GENESIS.kui MENU.kui PROFILE HANDOFF.bin MDE_US.BIN OUTPUT-FOLDER */
#include "kui/runtime.h"
#include "kui/smash_menu_loader_runtime.h"
#include "kui/smash_menu_collection.h"
#include "kui/smash_phase_video.h"
#include "kui/smash_native_child.h"
#include "kui/retail_image.h"
#include "kui/vmu_image.h"
#include "kui/vmu_fs_witness.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define RAW_LBA 30000u
static const char *folder;
static void save(const char *name,const void *data,size_t bytes) {
    char path[512];assert(snprintf(path,sizeof(path),"%s/%s",folder,name)<(int)sizeof(path));
    FILE *f=fopen(path,"wb");assert(f && fwrite(data,1u,bytes,f)==bytes && !fclose(f));
}
static uint8_t *load(const char *path,size_t *bytes) {
    FILE *f=fopen(path,"rb");assert(f && !fseek(f,0,SEEK_END));*bytes=(size_t)ftell(f);rewind(f);
    uint8_t *data=calloc(1u,*bytes+2048u);
    assert(data && fread(data,1u,*bytes,f)==*bytes && !fclose(f));return data;
}
/* A module's payload, which K-UI changes before it goes to the card. */
static uint8_t *payload(const char *path,uint32_t *bytes) {
    size_t n;uint8_t *file=load(path,&n);struct kui_runtime_info info;
    assert(kui_runtime_header(file,n,&info)==KUI_RUNTIME_OK);*bytes=info.payload_bytes;
    return file+(n-info.payload_bytes);
}
static struct kui_smash_menu_loader_seed plan(const uint8_t *data,uint32_t bytes,uint32_t lba,size_t seed_at) {
    struct kui_smash_menu_loader_seed s={KUI_SMASH_MENU_LOADER_SEED_BLANK_WORDS};
    s.payload_bytes=bytes;s.padded_bytes=(bytes+511u)&~511u;s.menu_seed_offset=(uint32_t)seed_at;
    s.payload_crc32=kui_retail_crc32(0u,data,s.padded_bytes);
    s.block_count=s.padded_bytes/512u;s.first_lba=lba;s.first_blocks=40u;s.second_lba=lba+900u;
    return s;
}
static void copy(const struct kui_smash_menu_loader_seed *s,const char *name,const uint8_t *data) {
    save(name,data,s->padded_bytes);
}
int main(int argc,char **argv) {
    assert(argc==7);folder=argv[6];
    uint32_t genesis_bytes,menu_bytes;size_t n;
    uint8_t *genesis=payload(argv[1],&genesis_bytes),*menu=payload(argv[2],&menu_bytes);
    static struct kui_vmu_persist_profile profile;
    uint8_t *wire=load(argv[3],&n);assert(!kui_vmu_persist_profile_decode(&profile,wire,n));
    /* The card's own number, as an owner's profile has it. */
    uint8_t *at=NULL;for(size_t i=0u;i+4096u<=genesis_bytes;i+=4u)if(!memcmp(genesis+i,wire,4096u)) {assert(!at);at=genesis+i;}
    assert(at);
    for(unsigned i=0u;i<16u;i++)profile.cid[i]=(uint8_t)(0x31u+7u*i);
    assert(!kui_vmu_persist_profile_encode(&profile,wire));memcpy(at,wire,4096u);
    save("cid.bin",profile.cid,16u);
    static uint8_t base[256][512],identity[512];
    for(unsigned i=0u;i<256u;i++)assert(!kui_vmu_image_blank_block((uint16_t)i,base[i]));
    memcpy(identity,profile.image_id,16u);
    save("base.bin",base,sizeof(base));save("identity.bin",identity,sizeof(identity));
    /* The disc: three pieces in one raw track. */
    static struct kui_retail_manifest m;
    m.card_sectors=profile.card_sectors;m.partition_start=profile.partition_first;m.partition_end=profile.partition_end;
    m.track_count=1u;m.extent_count=3u;m.session_lba=45000u;m.boot_lba=45200u;
    size_t engine_bytes;uint8_t *engine=load(argv[5],&engine_bytes);assert(engine_bytes==KUI_SMASH_NATIVE_ENGINE_BYTES);
    m.boot_bytes=(uint32_t)engine_bytes;m.boot_crc32=kui_retail_crc32(0u,engine,engine_bytes);
    m.storage_transport=KUI_STORAGE_SCI;m.reader=KUI_RETAIL_READER_STANDARD;m.flags=KUI_RETAIL_IMAGE_BOOT_CRC;
    m.ip_crc32=KUI_SMASH_NATIVE_IP_CRC32;
    strcpy(m.title,"SEGA SMASH PACK");strcpy(m.product,"MK-51146");strcpy(m.bootfile,"MDE_US.BIN");strcpy(m.region,"U");
    m.slots[0].track=(struct kui_retail_track){.start_lba=45000u,.end_lba=48000u,.first_extent=1u,.extent_count=3u,.control=4u};
    const uint32_t blocks=(3000u*2352u+511u)/512u;
    m.slots[1].extent=(struct kui_retail_extent){0u,100000u,1001u};
    m.slots[2].extent=(struct kui_retail_extent){1001u,300000u,5003u};
    m.slots[3].extent=(struct kui_retail_extent){6004u,200000u,blocks-6004u};
    uint8_t map[KUI_RETAIL_IMAGE_WIRE_BYTES];
    enum kui_game_result made=kui_retail_manifest_encode(&m,map);
    if(made!=KUI_GAME_OK) {printf("map %d\n",made);return 1;}
    memcpy(genesis+0x1000u,map,sizeof(map));
    /* One generation of the save card for both modules. */
    const uint32_t some=KUI_VMU_FS_WITNESS_FILE_BYTES/512u;
    const uint32_t lba=(uint32_t)(profile.geometry.data_first_lba+profile.geometry.cluster_count-2048u);
    const struct kui_smash_menu_capsule_runs data={lba,some,0u,some},allocated={lba,some+1u,0u,some+1u};
    static struct kui_smash_card_config configs[2];struct kui_vmu_fs_witness_binding binding;
    uint8_t *modules[2]={menu,genesis};const uint32_t sizes[2]={menu_bytes,genesis_bytes};
    size_t info_bytes;uint8_t *file=load(argv[1],&info_bytes);struct kui_runtime_info info;
    assert(kui_runtime_header(file,info_bytes,&info)==KUI_RUNTIME_OK);
    char build[13]={0};memcpy(build,info.build,12u);
    for(unsigned i=0u;i<2u;i++) {
        size_t where=kui_smash_card_config_find(modules[i],sizes[i]);assert(where!=SIZE_MAX);
        memcpy(&configs[i],modules[i]+where,sizeof(configs[i]));
        assert(kui_smash_card_configure(&configs[i],i+1u,19u,build,&data,&allocated,&profile));
        memcpy(modules[i]+where,&configs[i],sizeof(configs[i]));
    }
    assert(kui_smash_card_binding(&configs[0],&profile,&binding));
    static struct kui_smash_menu_loader_runtime r;
    uint8_t admission[32];memset(admission,0x6b,sizeof(admission));
    r.card_receipt=(struct kui_smash_card_receipt){.magic0=KUI_SMASH_CARD_RECEIPT_MAGIC0,
        .magic1=KUI_SMASH_CARD_RECEIPT_MAGIC1,.version=KUI_SMASH_CARD_RECEIPT_VERSION,.bytes=sizeof(r.card_receipt)};
    assert(kui_smash_card_receipt_mint(&r.card_receipt,&binding,admission));
    /* Plans, and what the menu's module adds to them when it starts. */
    size_t return_at=kui_smash_menu_return_seed_find(menu,menu_bytes);assert(return_at!=SIZE_MAX);
    const uint32_t collection[6]={KUI_SMASH_MENU_COLLECTION_MAGIC0,KUI_SMASH_MENU_COLLECTION_MAGIC1,1u,
        sizeof(r.collection),3u,KUI_SMASH_MENU_COLLECTION_FLAGS};
    memcpy(&r.collection,collection,sizeof(collection));
    size_t handoff_bytes;uint8_t *handoff=load(argv[4],&handoff_bytes),raw[512];
    for(unsigned i=0u;i<512u;i++)raw[i]=(uint8_t)(i*29u+(i>>8));
    save("raw.bin",raw,sizeof(raw));
    for(unsigned i=0u;i<3u;i++) {
        struct kui_smash_menu_loader_seed s=plan(genesis,genesis_bytes,RAW_LBA+i*2000u,i?0x3000u:
            kui_smash_menu_return_seed_find(genesis,genesis_bytes)-304u);
        s.handoff_crc32=kui_retail_crc32(0u,handoff,handoff_bytes);s.raw_crc32=kui_retail_crc32(0u,raw,sizeof(raw));
        assert(kui_smash_menu_loader_seed_seal(&s));r.collection.plans[i]=s;
    }
    assert(kui_smash_menu_collection_seal(&r.collection) && kui_smash_menu_collection_valid(&r.collection));
    copy(&r.collection.plans[0],"genesis.cap",genesis);
    struct kui_smash_menu_loader_seed outer=plan(menu,menu_bytes,RAW_LBA+8000u,return_at);
    assert(kui_smash_menu_loader_seed_seal(&outer));copy(&outer,"menu.cap",menu);
    const uint32_t blank[4]={KUI_SMASH_MENU_RETURN_SEED_MAGIC0,KUI_SMASH_MENU_RETURN_SEED_MAGIC1,1u,sizeof(r.returning)};
    memcpy(&r.returning,blank,sizeof(blank));
    assert(kui_smash_menu_return_seed_configure(&r.returning,&outer));
    for(unsigned i=0u;i<9u;i++)r.firmware[i]=0x8c001200u+i*0x24u;
    r.stop_entry=0xac005000u;save("runtime.bin",&r,sizeof(r));
    /* A 640x480 screen in the shape the modules ask for. */
    struct kui_smash_phase_video_seed video;
    const uint32_t sizes_and_times[14]={5u,1u,0u,1280u,319u|479u<<10|1u<<20,0u,0x100u};
    assert(kui_smash_phase_video_capture(&video,sizes_and_times));save("video.bin",&video,sizeof(video));
    printf("%u %u %u %u\n",genesis_bytes,menu_bytes,r.collection.plans[0].menu_seed_offset,outer.menu_seed_offset);
    return 0;
}
