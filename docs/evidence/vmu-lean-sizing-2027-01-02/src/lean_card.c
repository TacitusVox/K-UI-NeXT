/* SPDX-License-Identifier: GPL-3.0-only */
/* The resident half of K-UI's redo journal. On-card format and write order are
 * vmu_store.c's: marker cleared, data, marker, image, then read back. Recovery
 * stays in the launch stage, in vmu_store.c itself. */
#include "lean.h"
struct lean_card lean_card;

static uint32_t lean_lba(const struct lean_extent *e,unsigned logical) {
    for(;logical>=e->blocks;e++) logical-=e->blocks;
    return e->lba+logical;
}
static bool lean_check(struct lean_card *s,unsigned block,const uint8_t *data,bool set) {
#if LEAN_TABLE
    __typeof__(s->check[0]) crc=(__typeof__(s->check[0]))kui_retail_crc32(0,data,512u);
    if(set) s->check[block]=crc;
    return s->check[block]==crc;
#else
    (void)s;(void)block;(void)data;(void)set;return true;
#endif
}
#if LEAN_JOURNAL
struct lean_marker { /* the first 64 bytes; zeros and a CRC-32 follow */
    uint8_t magic[8];uint32_t version,bytes;uint8_t image_id[16];
    uint64_t card_sectors;uint32_t mapping_crc,block,data_crc,one;uint64_t sequence;
};
_Static_assert(sizeof(struct lean_marker)==64u,"journal marker format");
static int lean_journal(struct lean_card *s,struct kui_loader_sd *sd) {
    const struct lean_extent *j=s->map+s->image_count;
    uint32_t marker_lba=lean_lba(j,1u);
    if(!s->journal_seen) { /* the stage left it clean: proves the mapping */
        if(lean_sd_in(sd,17,marker_lba,NULL,NULL,512u)) return -1;
        s->journal_seen=1u;
    }
    if(lean_sd_out(sd,marker_lba,NULL,0,0) ||
       lean_sd_out(sd,lean_lba(j,0u),s->in,512u,0)) return -1;
    struct lean_marker m={{'K','U','I','V','M','U','J','1'},1u,512u,{0},
        s->card_sectors,s->mapping_crc,s->block,kui_retail_crc32(0,s->in,512u),1u,0};
    for(unsigned i=0;i<16u;i++) m.image_id[i]=s->image_id[i];
    if(!++s->sequence) s->sequence=1u;
    m.sequence=s->sequence;
    uint32_t crc=kui_retail_crc32(0,&m,sizeof(m));
    static const uint8_t zero[4];
    for(unsigned i=0;i<111u;i++) crc=kui_retail_crc32(crc,zero,4u);
    return lean_sd_out(sd,marker_lba,(const uint8_t *)&m,sizeof(m),crc);
}
#endif
int lean_transaction(void *context,struct kui_loader_sd *sd) {
    struct lean_card *s=context;
    if(s->invoked || !sd->ready || sd->slow || sd->blocks!=s->card_sectors ||
       sd->high_capacity!=!!s->high_capacity) goto failed;
    s->invoked=1u;
#if LEAN_IDENTITY
    if(lean_sd_in(sd,10,0,NULL,s->cid,16u)) goto failed;
#endif
    uint32_t lba=lean_lba(s->map,s->block);
    if(s->in) {
#if LEAN_JOURNAL
        if(lean_journal(s,sd)) goto failed;
#endif
        if(lean_sd_out(sd,lba,s->in,512u,0)) goto failed;
    }
    if(lean_sd_in(sd,17,lba,s->out,s->in,512u)) goto failed;
    s->verified=1u;return 0;
failed:
    sd->ready=false;return -1;
}
static int lean_run(struct lean_card *s,uint16_t block,uint8_t *out,const uint8_t *in) {
    if(s->faulted || block>=256u) return KUI_VMU_EMU_IO_ERROR;
    s->out=out;s->in=in;s->block=block;s->invoked=s->verified=0u;
    int lease=kui_vmu_observe_sd_lease(lean_transaction,s);
    if(lease==KUI_VMU_SD_LEASE_BUSY && !s->invoked) return KUI_VMU_EMU_IO_BUSY;
    if(lease!=KUI_VMU_SD_LEASE_OK || !s->verified ||
       !lean_check(s,block,in?in:out,in!=NULL)) {
        s->faulted=1u; /* as today: no further access, the game sees an error */
        return KUI_VMU_EMU_IO_ERROR;
    }
    return KUI_VMU_EMU_IO_OK;
}
int lean_read(void *s,uint16_t block,uint8_t out[512]) {return lean_run(s,block,out,NULL);}
int lean_commit(void *s,uint16_t block,const uint8_t in[512]) {return lean_run(s,block,NULL,in);}
