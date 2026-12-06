/* SPDX-License-Identifier: GPL-3.0-only */
/* The pool-watch test's free-list walk (docs/cdda-sakatsuku-pool-watch.md,
 * check 5): one block, many blocks, the block after the lease present and
 * absent, 1,024 and 1,025 blocks, and each malformed list, which is reported
 * and never followed. Addresses are the game's P1 ones; the pool is
 * Sakatsuku's, 1,572,864 bytes at 8CE80000, the sentinel at 8C196B98. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define KUI_TOY_POOL_WATCH_HOST_TEST 1
#define POOL UINT32_C(0x8ce80000)
#define POOL_BYTES UINT32_C(1572864)
#define SENTINEL UINT32_C(0x8c196b98)
static uint32_t pool[POOL_BYTES/4u];
static uint32_t sentinel_next;
static unsigned reads_outside;
static uint32_t kui_toy_pool_watch_word(uint32_t address) {
    uint32_t at=address&UINT32_C(0x1fffffff);
    if(at==(SENTINEL&UINT32_C(0x1fffffff))) return sentinel_next;
    if(!(address&3u) && at>=(POOL&UINT32_C(0x1fffffff)) &&
       at-(POOL&UINT32_C(0x1fffffff))<POOL_BYTES) return pool[(at-(POOL&UINT32_C(0x1fffffff)))/4u];
    ++reads_outside;return UINT32_C(0xdeadbeef);
}
#include "kui/toy_pool_watch.h"

static unsigned failures;
#define CHECK(c) do{if(!(c)){printf("FAIL %s:%d %s\n",__FILE__,__LINE__,#c);++failures;}}while(0)

/* The lease: header at the pool's bottom, 290,880 bytes with its header. */
#define LEASE_END (POOL+UINT32_C(290880))
static void block(uint32_t at,uint32_t next,uint32_t units) {
    pool[(at-POOL)/4u]=next;pool[(at-POOL)/4u+1u]=units;
}
static struct kui_toy_pool_watch_free walk(void) {
    reads_outside=0u;
    return kui_toy_pool_watch_walk(SENTINEL,POOL,POOL_BYTES,LEASE_END);
}
static void reset(void) {memset(pool,0,sizeof(pool));sentinel_next=SENTINEL;}

int main(void) {
    struct kui_toy_pool_watch_free f;
    /* An empty list. */
    reset();f=walk();
    CHECK(!f.status && !f.blocks && !f.total && !f.largest && !f.after);
    /* One block, right after the lease: the rest of the pool. */
    reset();sentinel_next=LEASE_END;block(LEASE_END,SENTINEL,(POOL_BYTES-290880u)/32u);
    f=walk();
    CHECK(!f.status && f.blocks==1u && f.total==POOL_BYTES-290880u &&
          f.largest==f.total && f.after==f.total && !reads_outside);
    /* Many blocks, the one after the lease present and not the largest. */
    reset();sentinel_next=LEASE_END;
    block(LEASE_END,LEASE_END+0x1000u,4u);
    block(LEASE_END+0x1000u,LEASE_END+0x9000u,0x100u);
    block(LEASE_END+0x9000u,SENTINEL,2u);
    f=walk();
    CHECK(!f.status && f.blocks==3u && f.total==(4u+0x100u+2u)*32u &&
          f.largest==0x2000u && f.after==128u);
    /* The block after the lease absent: the lease's neighbour is in use. */
    reset();sentinel_next=LEASE_END+0x40u;
    block(LEASE_END+0x40u,LEASE_END+0x1000u,1u);
    block(LEASE_END+0x1000u,SENTINEL,8u);
    f=walk();
    CHECK(!f.status && f.blocks==2u && !f.after && f.largest==256u);
    /* 1,024 blocks: complete. 1,025: stopped at the limit, status 1. */
    for(unsigned n=1024u;n<=1025u;n++) {
        reset();sentinel_next=LEASE_END;
        for(unsigned i=0;i<n;i++)
            block(LEASE_END+64u*i,i+1u<n?LEASE_END+64u*(i+1u):SENTINEL,1u);
        f=walk();
        if(n==1024u) CHECK(!f.status && f.blocks==1024u && f.total==1024u*32u);
        else CHECK(f.status==1u && f.blocks==1024u);
    }
    /* Not rising: the second block lies below the first. Not followed. */
    reset();sentinel_next=LEASE_END+0x2000u;
    block(LEASE_END+0x2000u,LEASE_END+0x1000u,1u);
    block(LEASE_END+0x1000u,SENTINEL,1u);
    f=walk();
    CHECK(f.status==LEASE_END+0x1000u && f.blocks==1u);
    /* Overlapping: the next block starts inside the one before. */
    reset();sentinel_next=LEASE_END;
    block(LEASE_END,LEASE_END+0x20u,2u);
    block(LEASE_END+0x20u,SENTINEL,1u);
    f=walk();
    CHECK(f.status==LEASE_END+0x20u && f.blocks==1u);
    /* Out of range: below the pool, past its end, a null pointer. */
    reset();sentinel_next=POOL-0x20u;f=walk();
    CHECK(f.status==POOL-0x20u && !f.blocks && !reads_outside);
    reset();sentinel_next=POOL+POOL_BYTES;f=walk();
    CHECK(f.status==POOL+POOL_BYTES && !f.blocks && !reads_outside);
    reset();sentinel_next=LEASE_END;block(LEASE_END,0u,1u);f=walk();
    CHECK(f.status==2u && f.blocks==1u);
    /* Unaligned. */
    reset();sentinel_next=LEASE_END+4u;f=walk();
    CHECK(f.status==LEASE_END+4u && !f.blocks && !reads_outside);
    /* A size of zero, and one that runs past the pool's end. */
    reset();sentinel_next=LEASE_END;block(LEASE_END,SENTINEL,0u);f=walk();
    CHECK(f.status==LEASE_END && !f.blocks);
    reset();sentinel_next=LEASE_END;
    block(LEASE_END,SENTINEL,(POOL_BYTES-290880u)/32u+1u);f=walk();
    CHECK(f.status==LEASE_END && !f.blocks);
    /* The last block ending exactly at the pool's end is whole. */
    reset();sentinel_next=POOL+POOL_BYTES-64u;block(POOL+POOL_BYTES-64u,SENTINEL,2u);f=walk();
    CHECK(!f.status && f.blocks==1u && f.total==64u);
    if(failures) {printf("toy pool watch: %u failures\n",failures);return 1;}
    printf("PASS toy pool watch walk: 15 lists, malformed ones reported and not followed\n");
    return 0;
}
