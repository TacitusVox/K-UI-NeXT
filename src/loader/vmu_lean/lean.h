/* SPDX-License-Identifier: GPL-3.0-only */
/* The small virtual VMU (docs/smash-genesis-start-spec.md, and
 * docs/vmu-reservation-study.md section 8 for the design and its contract).
 * It works on the game's own Maple request list in place. */
#ifndef KUI_LEAN_H
#define KUI_LEAN_H
#include "kui/vmu_emulation.h"
#include "kui/vmu_sd_lease.h"
#include "sd_reader.h"

struct lean_extent {uint32_t lba,blocks;};
struct lean_card {
    /* Filled by the launch stage, which opens, recovers, checks and
     * checkpoints the card file with K-UI's store before the game starts. */
    kui_vmu_emulation_t protocol;
    struct lean_extent map[18];           /* image extents, then the journal's */
    uint8_t cid[16],image_id[16];
    uint64_t card_sectors,sequence;
    uint32_t mapping_crc;
    uint8_t image_count,high_capacity,faulted,journal_seen;
    uint32_t check[256];
    /* One transaction at a time. */
    uint8_t *out;
    const uint8_t *in;
    uint16_t block;
    uint8_t invoked,verified;
};
/* What the request list looked like when it went out. */
struct lean_list {uint32_t start,bytes,count;};
extern struct lean_card lean_card;
extern struct lean_list lean_list;

/* Before the chip starts, with the list's physical address / after it has
 * finished that list. Nonzero: the list was not touched. */
int lean_before(uint32_t start);
int lean_after(void);
/* Emulation callbacks; the stage stores them in the card. */
int lean_read(void *,uint16_t,uint8_t[512]);
int lean_commit(void *,uint16_t,const uint8_t[512]);
/* One SD command path for the card's identity, sector reads and writes. */
int lean_sd_in(struct kui_loader_sd *,unsigned command,uint32_t lba,
    uint8_t *out,const uint8_t *want,unsigned count);
int lean_sd_out(struct kui_loader_sd *,uint32_t lba,const uint8_t *data,
    unsigned count,uint32_t tail);
uint32_t kui_retail_crc32(uint32_t,const void *,size_t);
#endif
