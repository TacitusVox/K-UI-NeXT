/* SPDX-License-Identifier: GPL-3.0-only */
/* A kernel of World Party's group whose stream pool is not World Party's: the
 * blank seed K-UI recognises, the stage's one move of its addresses, and the
 * stage limits with the pool on either side of the stage. No kernel bytes. */
#define KUI_ARMADA_CE_STREAM 1
#include "kui/armada_ce_audio_admission.h"
#include "kui/armada_ce_stream_seed.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    static const uint32_t blank[KUI_ARMADA_CE_STREAM_SEED_WORDS]=KUI_ARMADA_CE_STREAM_BLANK_WORDS;
    uint32_t seed[KUI_ARMADA_CE_STREAM_SEED_WORDS];
    const uint32_t stage=KUI_ARMADA_CE_EXCERPT_STAGE_BEGIN,pool=KUI_ARMADA_CE_EXCERPT_POOL_BEGIN;
    /* K-UI's side: every kernel's seed names the profile's pool. */
    assert(kui_wince_cdda_seed_pool(KUI_WINCE_CDDA_WORMS_WORLD_PARTY)==0x8cf50000u);
    assert(blank[2]==0x8cf50040u && blank[4]==0x8cfbf000u);
    memcpy(seed,blank,sizeof(seed));
    assert(pool==KUI_WINCE_CDDA_WWP_POOL_END-0x80000u && KUI_ARMADA_CE_EXCERPT_POOL_END==pool+0x80000u);
    /* A RAM end below World Party's takes the pool with it; one above does not. */
    const uint32_t ram_end=KUI_WINCE_CDDA_WWP_RAM_END;
    assert(KUI_ARMADA_CE_EXCERPT_POOL_END==(ram_end>0x8cfd0000u?0x8cfd0000u:ram_end));
    assert(KUI_ARMADA_CE_EXCERPT_KERNEL_RAM_END==ram_end);
    struct kui_armada_ce_excerpt_pool_limits limits={stage+0x20000u,stage+0x30000u,true};
    assert(kui_armada_ce_excerpt_pool_limits_valid(&limits)==KUI_ARMADA_CE_EXCERPT_POOL_OK);
    limits.stage_end=stage-1u;
    assert(kui_armada_ce_excerpt_pool_limits_valid(&limits)==KUI_ARMADA_CE_EXCERPT_POOL_STAGE);
    limits.stage_end=limits.bss_end+1u;
    assert(kui_armada_ce_excerpt_pool_limits_valid(&limits)==KUI_ARMADA_CE_EXCERPT_POOL_STAGE);
#if KUI_ARMADA_CE_STREAM_MOVED_POOL
    assert(KUI_ARMADA_CE_EXCERPT_POOL_END<=stage);
    assert(!kui_armada_ce_stream_seed_header_valid(seed)); /* not before the move */
    assert(!kui_armada_ce_stream_seed_move(NULL));
    seed[2]^=4u;assert(!kui_armada_ce_stream_seed_move(seed));seed[2]^=4u;
    seed[4]^=4u;assert(!kui_armada_ce_stream_seed_move(seed));seed[4]^=4u;
    assert(!memcmp(seed,blank,sizeof(seed)));
    assert(kui_armada_ce_stream_seed_move(seed));
    assert(seed[2]==pool+0x40u && seed[4]==pool+0x6f000u);
    for(unsigned i=0;i<KUI_ARMADA_CE_STREAM_SEED_WORDS;i++) assert(i==2u || i==4u || seed[i]==blank[i]);
    assert(kui_armada_ce_stream_seed_header_valid(seed));
    assert(!kui_armada_ce_stream_seed_move(seed)); /* only once */
    puts("PASS WinCE moved stream pool: nominal seed, one move, pool below the stage");
#else
    assert(pool==0x8cf50000u && kui_armada_ce_stream_seed_header_valid(seed));
    limits.stage_end=stage+0x20000u;limits.bss_end=pool;
    assert(kui_armada_ce_excerpt_pool_limits_valid(&limits)==KUI_ARMADA_CE_EXCERPT_POOL_STAGE);
    puts("PASS WinCE World Party stream pool: seed used as packaged");
#endif
    return 0;
}
