/* SPDX-License-Identifier: GPL-3.0-only */
/* SIZING PROTOTYPE, NOT A READER. Never linked into a K-UI module, never run
 * on a console (docs/vmu-reservation-study.md, section 8, step 0).
 * Written from K-UI's own card code and hardware documentation only. */
#ifndef KUI_LEAN_H
#define KUI_LEAN_H
#include "kui/vmu_emulation.h"
#include "kui/vmu_sd_lease.h"
#include "sd_reader.h"

/* Every switch below removes a protection and exists only to show its price. */
#ifndef LEAN_JOURNAL
#define LEAN_JOURNAL 1     /* 0: a power cut during a save can lose the block */
#endif
#ifndef LEAN_TABLE
#define LEAN_TABLE 32      /* check bits kept per card block: 32, 16 or 0 */
#endif
#ifndef LEAN_READDRESS
#define LEAN_READDRESS 1   /* 0: requests can reach a real card */
#endif
#ifndef LEAN_IDENTITY
#define LEAN_IDENTITY 1    /* 0: a swapped SD card is not noticed */
#endif

enum lean_stop {LEAN_STOP_REAL_DEVICE=1,LEAN_STOP_REAL_REPLY=2,LEAN_STOP_LIST=3};

struct lean_extent {uint32_t lba,blocks;};
struct lean_card {
    /* Filled by the launch stage, which opens, recovers and checks the card
     * file with K-UI's existing store before the game starts. */
    kui_vmu_emulation_t protocol;
    struct lean_extent map[18];           /* image extents, then the journal's */
    uint8_t cid[16],image_id[16];
    uint64_t card_sectors,sequence;
    uint32_t mapping_crc;
    uint8_t image_count,high_capacity,faulted,journal_seen;
#if LEAN_TABLE==32
    uint32_t check[256];
#elif LEAN_TABLE==16
    uint16_t check[256];
#endif
    /* One transaction at a time. */
    uint8_t *out;
    const uint8_t *in;
    uint16_t block;
    uint8_t invoked,verified;
};
/* What the request list looked like when it went out. */
struct lean_list {uint32_t start,bytes,count;};

#if LEAN_ACCEPTED /* K-UI's accepted card objects, unchanged, under the new list code */
#include "kui/vmu_durable.h"
extern struct kui_vmu_durable lean_durable;
#define lean_card lean_durable
#define lean_handle(request,bytes,reply,length) \
    kui_vmu_durable_handle(&lean_durable,request,bytes,reply,1024u,length)
#else
extern struct lean_card lean_card;
#define lean_handle(request,bytes,reply,length) \
    kui_vmu_emulation_handle(&lean_card.protocol,request,bytes,reply,1024u,length)
#endif
extern struct lean_list lean_list;

/* Before the chip starts / after it has finished. Nonzero: list not touched. */
int lean_before(void);
int lean_after(void);
/* Emulation callbacks and the loan callback; the stage stores the first two. */
int lean_read(void *,uint16_t,uint8_t[512]);
int lean_commit(void *,uint16_t,const uint8_t[512]);
int lean_transaction(void *,struct kui_loader_sd *);
/* One SD command path for the card's identity, sector reads and writes. */
int lean_sd_in(struct kui_loader_sd *,unsigned command,uint32_t lba,
    uint8_t *out,const uint8_t *want,unsigned count);
int lean_sd_out(struct kui_loader_sd *,uint32_t lba,const uint8_t *data,
    unsigned count,uint32_t tail);

/* Supplied by the reader that is already in memory. */
int kui_vmu_observe_sd_lease(kui_vmu_sd_transaction,void *);
void lean_reader_stop(uint32_t reason);
uint32_t kui_retail_crc32(uint32_t,const void *,size_t);
#endif
