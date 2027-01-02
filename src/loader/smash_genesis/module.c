/* SPDX-License-Identifier: GPL-3.0-only */
/* K-UI's own start of Smash Pack's Genesis games: the save card, the
 * emulator, its launch data and the companion, in that order, then the
 * emulator as GINXFER would have entered it. Entered with interrupts blocked
 * (the menu's hand-over), with the menu's reader idle in low memory. */
#include "card_io.h"
#include "companion.h"
#include "smash_return_symbols.h"
#include "kui/retail_loader_layout.h"
#include "kui/smash_ce_gin.h"
#include "kui/smash_genesis.h"
#include "kui/smash_menu_loader_runtime.h"
#include "kui/smash_menu_return_loader.h"
#include "kui/smash_native_child.h"
#include "kui/smash_native_gin.h"
#include "kui/smash_native_menu.h"
#include "kui/vmu_persist_stage.h"
#include "../smash_return_fault_display.h"
#include <string.h>
#define WINDOW 32u                                     /* card blocks read at once */
#define ENGINE UINT32_C(0x8c010000)
#define P2(p) ((uint32_t)(uintptr_t)(p)|UINT32_C(0x20000000))

/* The screen shows RET, this reason and one value. */
static void __attribute__((noreturn)) failed(uint32_t reason,uint32_t value) {
    kui_smash_return_fault_display(UINT32_C(0x4700)+reason,value);
    for(;;)__asm__ volatile("nop":::"memory");
}
static uint32_t crc32_fast(uint32_t crc,const void *data,size_t bytes) {
    static uint32_t table[256];
    if(!table[1])for(uint32_t i=0u;i<256u;i++) {
        uint32_t c=i;for(unsigned k=0u;k<8u;k++)c=(c>>1)^(c&1u?UINT32_C(0xedb88320):0u);
        table[i]=c;
    }
    const uint8_t *p=data;
    for(crc=~crc;bytes;bytes--)crc=(crc>>8)^table[(crc^*p++)&255u];
    return ~crc;
}
/* The card record's own code stops with a text: show its checksum instead
 * (docs/evidence/smash-genesis-start/README.md lists them). */
static void __attribute__((noreturn)) stopped(const char *text,uint32_t value) {
    failed(UINT32_C(0x10000)|(crc32_fast(0u,text,strlen(text))&UINT32_C(0xffff)),value);
}
static struct kui_retail_manifest manifest;
#include "../smash_card_session_stage.inc"

extern struct kui_smash_genesis_launch genesis_launch;
extern struct kui_smash_card_receipt genesis_receipt;
extern const uint8_t genesis_map[],genesis_profile[],genesis_companion_image[],genesis_companion_image_end[];

static struct kui_loader_sd sd;
static struct kui_vmu_persist_profile profile;
static struct kui_vmu_persist_stage_workspace work;
static struct kui_vmu_durable_handoff handoff;
static uint8_t window[WINDOW*512u] __attribute__((aligned(32)));
static uint32_t window_lba,window_blocks;

static int card_identity(void *context,struct kui_vmu_persist_session_identity *out) {
    (void)context;
    if(lean_sd_in(&sd,10u,0u,out->cid,NULL,16u))return -1;
    out->card_sectors=sd.blocks;out->high_capacity=sd.high_capacity;
    return 0;
}
static int card_read(void *context,uint64_t lba,void *out) {
    (void)context;
    if(lba>=sd.blocks)return -1;
    uint32_t at=(uint32_t)lba;
    /* The save file is read from its first block to its last to be checked:
     * then a window at a time. Everything else is asked of the card alone. */
    if(work.session.phase==KUI_VMU_PERSIST_SESSION_VALIDATION) {
        if(at-window_lba>=window_blocks) {
            uint32_t n=1u;
            for(uint32_t i=0u;i<profile.files[0].useful_count;i++) {
                const struct kui_vmu_persist_extent *e=&profile.files[0].useful[i];
                if(at-e->lba<e->blocks)n=e->blocks-(at-e->lba);
            }
            if(n>WINDOW)n=WINDOW;
            window_blocks=0u;
            if(genesis_io_blocks(&sd,at,n,window))return -1;
            window_lba=at;window_blocks=n;
        }
        memcpy(out,window+(at-window_lba)*512u,512u);
        return 0;
    }
    return lean_sd_in(&sd,17u,at,out,NULL,512u);
}
static int card_write(void *context,uint64_t lba,const void *in) {
    (void)context;window_blocks=0u;
    return lba>=sd.blocks?-1:lean_sd_out(&sd,(uint32_t)lba,in,512u,0u);
}
/* A write is good only once the card has ended it and said so (CMD13). */
static int card_sync(void *context) {(void)context;window_blocks=0u;return 0;}
static bool card_healthy(void *context) {(void)context;return sd.ready && kui_sci_sd_healthy();}

static void card_open(void) {
    if(kui_vmu_persist_profile_decode(&profile,genesis_profile,KUI_VMU_PERSIST_PROFILE_WIRE_BYTES) ||
       kui_vmu_persist_stage_admit(&profile,&manifest))failed(0x10u,0u);
    sd.blocks=profile.card_sectors;sd.high_capacity=profile.high_capacity!=0u;sd.ready=true;
    if(!genesis_io_open(&sd))failed(0x11u,0u);
    const struct kui_vmu_persist_session_ops ops={NULL,card_identity,card_read,card_write,card_sync,card_healthy};
    int result=smash_card_session_prepare(&profile,&manifest,&ops,&work,&handoff);
    if(result)failed(0x12u,(uint32_t)-result<<16|(uint32_t)(-work.session.last_result&0xff)<<8|work.phase);
}
static void card_hand_over(struct lean_card *card) {
    memset(card,0,sizeof(*card));
    card->card_sectors=handoff.card_sectors;card->high_capacity=(uint8_t)handoff.high_capacity;
    memcpy(card->cid,handoff.cid,16u);memcpy(card->image_id,handoff.image_id,16u);
    card->image_count=(uint8_t)handoff.base_count;
    unsigned n=0u;
    for(unsigned i=0u;i<handoff.base_count;i++,n++)
        card->map[n]=(struct lean_extent){handoff.base[i].lba,handoff.base[i].blocks};
    for(unsigned i=0u;i<handoff.journal_count;i++,n++)
        card->map[n]=(struct lean_extent){handoff.journal[i].lba,handoff.journal[i].blocks};
    card->mapping_crc=work.session.store.mapping_crc;card->sequence=work.session.store.sequence;
    memcpy(card->check,handoff.block_crc,sizeof(card->check));
}
static void engine_read(void) {
    if(strcmp(manifest.bootfile,"MDE_US.BIN") || manifest.boot_bytes!=KUI_SMASH_NATIVE_ENGINE_BYTES ||
       manifest.boot_crc32!=KUI_SMASH_NATIVE_ENGINE_CRC32 ||
       genesis_io_sectors(&sd,&manifest,manifest.boot_lba,KUI_SMASH_GENESIS_SECTORS,(uint8_t *)(uintptr_t)ENGINE))
        failed(0x20u,manifest.boot_lba);
    uint32_t crc=crc32_fast(0u,(const void *)(uintptr_t)ENGINE,KUI_SMASH_NATIVE_ENGINE_BYTES);
    if(crc!=KUI_SMASH_NATIVE_ENGINE_CRC32)failed(0x21u,crc);
    /* What the last sector holds beyond the file is not the emulator's. */
    memset((void *)(uintptr_t)(ENGINE+KUI_SMASH_NATIVE_ENGINE_BYTES),0,
        KUI_SMASH_GENESIS_SECTORS*2048u-KUI_SMASH_NATIVE_ENGINE_BYTES);
}
/* The menu's choice, as GINXFER carries it into the emulator. */
static void launch_data(void) {
    /* A blank record, put together here: K-UI takes a module that holds
     * exactly one (module.S), so a second must not stand in the image. */
    static struct kui_smash_native_menu_seed menu;
    *(volatile uint32_t *)&menu.magic0=KUI_SMASH_NATIVE_MENU_SEED_MAGIC0;
    *(volatile uint32_t *)&menu.version=1u;
    *(volatile uint32_t *)&menu.magic1=KUI_SMASH_NATIVE_MENU_SEED_MAGIC1;
    *(volatile uint32_t *)&menu.bytes=KUI_SMASH_NATIVE_MENU_SEED_BYTES;
    static uint8_t data[KUI_SMASH_NATIVE_CONTEXT_BYTES] __attribute__((aligned(4)));
    uint8_t *to=(uint8_t *)(uintptr_t)(ENGINE+KUI_SMASH_NATIVE_CONTEXT_OFFSET);
    memcpy(data,(const void *)(uintptr_t)P2(KUI_SMASH_GENESIS_GIN),sizeof(data));
    if(!kui_smash_native_menu_seed_capture(&menu,data+0x100u,(const uint8_t *)(uintptr_t)UINT32_C(0xac0080f0)))
        failed(0x30u,0u);
    if(!kui_smash_native_gin_context_matches(to,data,data,&menu))failed(0x31u,menu.selection);
    memcpy(to,data,sizeof(data));
}
static void patch(uint32_t at,uint32_t old,uint32_t now) {
    uint32_t *p=(uint32_t *)(uintptr_t)at;
    if(*p!=old)failed(0x40u,at);
    *p=now;
}
static void companion(const struct kui_smash_menu_loader_runtime *outer,
    const struct kui_smash_phase_video_seed *video) {
    uint8_t *to=(uint8_t *)(uintptr_t)KUI_SMASH_GENESIS_COMPANION;
    const struct genesis_companion *c=(const void *)to;
    uint32_t bytes=(uint32_t)(genesis_companion_image_end-genesis_companion_image);
    memcpy(to,genesis_companion_image,bytes);
    memset(to+bytes,0,KUI_SMASH_GENESIS_COMPANION_BYTES-bytes);
    if(c->magic!=GENESIS_COMPANION_MAGIC)failed(0x41u,c->magic);
    card_hand_over(c->card);
    const struct kui_vmu_emulation_io io={c->card,(int (*)(void *,uint16_t,uint8_t[512]))(uintptr_t)c->card_read,
        (int (*)(void *,uint16_t,const uint8_t[512]))(uintptr_t)c->card_commit};
    if(kui_vmu_emulation_init(&c->card->protocol,2u,&io))failed(0x42u,0u);
    *c->probe_lba=(uint32_t)manifest.partition_start;
    memcpy(c->manifest,&manifest,offsetof(struct kui_retail_manifest,slots)+
        GENESIS_COMPANION_SLOTS*sizeof(manifest.slots[0]));
    /* The way back: the same return loader as before, with what the menu's
     * module knows and the card's receipt as this launch leaves it. */
    struct kui_smash_menu_return_runtime r={.returning=outer->returning,.stop_entry=outer->stop_entry,
        .retire_entry=c->retire,.raw_crc32=kui_retail_crc32(0u,(const void *)(uintptr_t)UINT32_C(0xac008100),512u),
        .card_receipt=smash_card_receipt,.phase_video=*video};
    memcpy(r.firmware,outer->firmware,sizeof(r.firmware));
    /* The restart arguments belong to the menu that has just ended. */
    if(!kui_smash_menu_return_seed_configure(&r.returning,&outer->returning.outer))failed(0x43u,0u);
    uint32_t code=kui_retail_crc32(0u,c->returning,(uint32_t)(c->returning_end-c->returning));
    r.code_crc32=kui_smash_menu_return_runtime_crc(code,&r);
    memcpy(c->returning+KUI_GENESIS_RETURN_RUNTIME,&r,sizeof(r));
    patch(UINT32_C(0x8c01019c),UINT32_C(0x0d000000),UINT32_C(0x0cff8000));
    patch(UINT32_C(0x8c1cc1bc),UINT32_C(0x8c1cd80a),c->maple);
    patch(UINT32_C(0x8c1bacf0),UINT32_C(0x8c1cc256),c->answers);
    patch(UINT32_C(0x8c0176e0),UINT32_C(0x8c1a87f6),c->read);
    if(kui_retail_crc32(0u,(const void *)(uintptr_t)KUI_SMASH_NATIVE_RESET_ENTRY,42u)!=UINT32_C(0xd71c4066))
        failed(0x40u,KUI_SMASH_NATIVE_RESET_ENTRY);
    uint32_t *leave=(uint32_t *)(uintptr_t)KUI_SMASH_NATIVE_RESET_ENTRY;
    leave[0]=UINT32_C(0x402bd001);leave[1]=UINT32_C(0x00090009); /* mov.l @(4,pc),r0; jmp @r0; nop; nop */
    leave[2]=c->leave;
}
void __attribute__((noreturn)) genesis_main(void) {
    const struct kui_smash_genesis_launch *l=&genesis_launch;
    if(l->magic0!=KUI_SMASH_GENESIS_CAP0 || l->magic1!=KUI_SMASH_GENESIS_CAP1 || l->version!=1u ||
       l->bytes!=sizeof(*l) || l->crc32!=kui_retail_crc32(0u,l,sizeof(*l)-4u))failed(1u,l->crc32);
    const struct kui_smash_menu_loader_runtime *outer=(const void *)(uintptr_t)l->runtime;
    const struct kui_smash_phase_video_seed *video=(const void *)(uintptr_t)l->video;
    if(!kui_smash_menu_return_seed_valid(&outer->returning) || !kui_smash_phase_video_valid(video))failed(2u,l->runtime);
    if(kui_retail_manifest_decode(genesis_map,&manifest)!=KUI_GAME_OK ||
       manifest.track_count+manifest.extent_count>GENESIS_COMPANION_SLOTS ||
       manifest.ip_crc32!=KUI_SMASH_NATIVE_IP_CRC32)failed(3u,0u);
    genesis_receipt=outer->card_receipt;
    smash_card_session_import(genesis_map);
    card_open();
    engine_read();
    if(!genesis_io_close() || !sd.ready)failed(4u,0u);
    launch_data();
    companion(outer,video);
    memcpy((void *)(uintptr_t)KUI_SMASH_CE_GIN_FRAME_P1,l->frame,sizeof(l->frame));
    ((void (*)(const uint32_t *,uint32_t))(uintptr_t)P2(kui_smash_ce_gin_resume))((const uint32_t *)(uintptr_t)KUI_SMASH_CE_GIN_FRAME_P1,l->ccr);
    __builtin_unreachable();
}
