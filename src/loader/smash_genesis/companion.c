/* SPDX-License-Identifier: GPL-3.0-only */
/* What stays beside the emulator (docs/smash-genesis-start-spec.md): the small
 * virtual VMU, a faster read of the game's file, and the way to the menu. */
#include "companion.h"
#include "card_io.h"
#include "kui/smash_genesis.h"
#include "kui/smash_menu_music.h"
#include "../smash_return_fault_display.h"
#include <string.h>
#define MDST (*(volatile uint32_t *)UINT32_C(0xa05f6c18))
#define RAW UINT32_C(0xac008100)               /* the menu's reader, and its card */
#define RETURN_P2 UINT32_C(0xac008300)
#define RETURN_END UINT32_C(0xac00b800)
#define GAME_FILE UINT32_C(0x8cc00000)         /* the emulator's file buffer */
#define ORIGINAL_READ UINT32_C(0x8c1a87f6)
#define SLICE 16u                              /* sectors with interrupts masked */
_Static_assert(KUI_RETAIL_MANIFEST_SLOTS==GENESIS_COMPANION_SLOTS,"companion map");
extern uint8_t genesis_returning[],genesis_returning_end[];
extern void genesis_answers(void);
static struct kui_retail_manifest manifest;
static struct kui_loader_sd sd;
static uint32_t probe_lba;

static uint32_t mask(void) {
    uint32_t sr;
    __asm__ volatile("stc sr,%0":"=r"(sr));
    __asm__ volatile("ldc %0,sr"::"r"(sr|0xf0u):"memory");
    return sr;
}
static void unmask(uint32_t sr) {__asm__ volatile("ldc %0,sr"::"r"(sr):"memory");}
/* Zero: the menu's reader has no work, and the card is ours to borrow. */
static uint32_t reader(void) {
    return ((uint32_t (*)(uint32_t,uint8_t *,uint32_t))(uintptr_t)RAW)(probe_lba,
        (uint8_t *)(uintptr_t)GAME_FILE,1u|KUI_SMASH_MENU_PROBE);
}
/* With interrupts masked, for one save-card operation. */
int kui_vmu_observe_sd_lease(kui_vmu_sd_transaction work,void *context) {
    if(reader()) return KUI_VMU_SD_LEASE_BUSY;
    sd.blocks=lean_card.card_sectors;sd.high_capacity=lean_card.high_capacity;
    sd.ready=true;sd.slow=false;
    if(!genesis_io_open(&sd)) return KUI_VMU_SD_LEASE_BUSY;
    int result=work(context,&sd);
    return genesis_io_close() && !result?KUI_VMU_SD_LEASE_OK:KUI_VMU_SD_LEASE_FAULT;
}
/* In place of the function that masks the request list's address. */
static uint32_t genesis_maple(uint32_t list) {
    list&=UINT32_C(0x0fffffff);
    (void)lean_before(list);
    return list;
}
/* In place of the emulator's read of the game's file, with its arguments.
 * Whatever is not that read, or does not work here, goes to the original. */
static int genesis_read(uint8_t *file,uint32_t sectors,uint32_t to) {
    volatile uint32_t *f=(volatile uint32_t *)(void *)file;
    uint32_t lba=f[2]-150u,done=0u;
    if(!f[5] && sectors && sectors<=f[4] && to==GAME_FILE && sectors<=UINT32_C(0x400000)/2048u) {
        sd.blocks=lean_card.card_sectors;sd.high_capacity=lean_card.high_capacity;
        sd.ready=true;sd.slow=false;
        while(done<sectors) {
            uint32_t n=sectors-done<SLICE?sectors-done:SLICE,sr=mask();
            int bad=reader() || !genesis_io_open(&sd);
            if(!bad) {
                bad=genesis_io_sectors(&sd,&manifest,lba+done,n,(uint8_t *)(uintptr_t)(to+done*2048u));
                bad=!genesis_io_close() || bad;
            }
            unmask(sr);
            if(bad) break;
            done+=n;
        }
        for(uint32_t p=to;p<to+sectors*2048u;p+=32u)__asm__ volatile("ocbp @%0"::"r"(p):"memory");
        if(done==sectors) {f[5]=sectors;return 0;}
    }
    return ((int (*)(uint8_t *,uint32_t,uint32_t))(uintptr_t)ORIGINAL_READ)(file,sectors,to);
}
/* The return loader asks once more; genesis_leave waited before. */
static int genesis_retire(void) {return 1;}
/* In place of the emulator's own reset. From here nothing of it runs, so the
 * return loader can take the place of the hand-over that brought us here. */
static void __attribute__((noreturn)) genesis_leave(void) {
    uint32_t sr=mask();
    for(uint32_t n=0u;(MDST&1u) || reader();n++) {
        unmask(sr);
        if(n>20000u) {kui_smash_return_fault_display(0x4701u,reader());for(;;)__asm__ volatile("nop");}
        for(uint32_t i=0u;i<2000u;i++)__asm__ volatile("nop");
        sr=mask();
    }
    for(uint32_t p=RETURN_P2;p<RETURN_END;p+=32u)
        __asm__ volatile("ocbi @%0"::"r"(p-UINT32_C(0x20000000)):"memory");
    uint32_t bytes=(uint32_t)(genesis_returning_end-genesis_returning);
    memcpy((void *)(uintptr_t)RETURN_P2,genesis_returning,bytes);
    memset((void *)(uintptr_t)(RETURN_P2+bytes),0,RETURN_END-RETURN_P2-bytes);
    __asm__ volatile("jmp @%0\nnop"::"r"(RETURN_P2):"memory");
    __builtin_unreachable();
}
__attribute__((used,section(".header"))) const struct genesis_companion genesis_header={
    GENESIS_COMPANION_MAGIC,
    (uint32_t)(uintptr_t)genesis_maple,(uint32_t)(uintptr_t)genesis_answers,
    (uint32_t)(uintptr_t)genesis_read,(uint32_t)(uintptr_t)genesis_leave,(uint32_t)(uintptr_t)genesis_retire,
    (uint32_t)(uintptr_t)lean_read,(uint32_t)(uintptr_t)lean_commit,
    &lean_card,&manifest,genesis_returning,genesis_returning_end,&probe_lba
};
