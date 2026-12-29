/* SPDX-License-Identifier: GPL-3.0-only */
/* Find the table of program copies on the boot disc in the drive. The disc
 * says where its copies are and what they must contain, so the measuring
 * program carries no address of any particular disc. Portable: the PC test
 * runs this on the image today's disc was burned from. */
#include "boot_measure.h"
#include <string.h>

#define SECTOR KUI_BOOT_COPIES_SECTOR_BYTES

static uint32_t le32(const uint8_t *p) {
    return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}

/* 1ST_READ.BIN is stored scrambled on a CD; the BIOS puts it back in order.
 * The same steps as descramble() in tools/boot_disc.py. */
static void descramble(const uint8_t *in,uint32_t bytes,uint8_t *out) {
    static uint16_t order[KUI_MEASURE_STAGE_BYTES/32u];
    uint32_t seed=bytes&0xffffu,left=bytes;
    for(uint32_t piece=KUI_MEASURE_STAGE_BYTES;piece>=32u;piece/=2u) {
        for(;left>=piece;left-=piece,out+=piece) {
            for(uint32_t i=0;i<piece/32u;i++) order[i]=(uint16_t)i;
            for(uint32_t i=piece/32u;i-->0u;) {
                seed=(seed*2109u+9273u)&0x7fffu;
                uint32_t other=((seed+0xc000u)&0xffffu)*i>>16;
                uint16_t slice=order[other];
                order[other]=order[i];order[i]=slice;
                memcpy(out+32u*slice,in,32u);in+=32u;
            }
        }
    }
    memcpy(out,in,left);
}

/* One file of a directory held in memory: its first sector and size. */
static bool find_file(const uint8_t *dir,uint32_t bytes,const char *name,uint32_t *lba,uint32_t *size) {
    const uint32_t length=(uint32_t)strlen(name);
    for(uint32_t at=0;at<bytes;) {
        const uint32_t record=dir[at];
        if(!record) {at=(at/SECTOR+1u)*SECTOR;continue;}   /* records never cross a sector */
        if(record<34u || record>bytes-at || dir[at+32u]>record-33u) return false;
        const uint32_t held=dir[at+32u];
        if(!(dir[at+25u]&2u) && held>=length && !memcmp(dir+at+33u,name,length) &&
           (held==length || dir[at+33u+length]==';')) {
            *lba=le32(dir+at+2u);*size=le32(dir+at+10u);
            return true;
        }
        at+=record;
    }
    return false;
}

const char *kui_measure_find_file(kui_measure_read_fn read,void *ctx,uint32_t track,
        uint8_t *work,const char *name,uint32_t *fad,uint32_t *size) {
    uint32_t lba,bytes;
    if(!read(ctx,track+16u,1u,work)) return "its first page was not read";
    if(memcmp(work,"\1CD001\1",7u)) return "no file system on it";
    lba=le32(work+158u);bytes=le32(work+166u);
    if(!bytes || bytes>KUI_MEASURE_STAGE_BYTES) return "unexpected folder size";
    if(!read(ctx,lba+150u,(bytes+SECTOR-1u)/SECTOR,work)) return "its folder was not read";
    if(!find_file(work,bytes,name,&lba,size)) return "not a K-UI boot disc";
    *fad=lba+150u;
    return NULL;
}

const char *kui_measure_find_table(kui_measure_read_fn read,void *ctx,uint32_t track,
        uint8_t *work,struct kui_boot_copies *out) {
    uint8_t *const program=work+KUI_MEASURE_STAGE_BYTES;
    uint32_t lba,size;
    if(!read(ctx,track+16u,1u,work)) return "its first page was not read";
    if(memcmp(work,"\1CD001\1",7u)) return "no file system on it";
    lba=le32(work+158u);size=le32(work+166u);
    if(!size || size>KUI_MEASURE_STAGE_BYTES) return "unexpected folder size";
    if(!read(ctx,lba+150u,(size+SECTOR-1u)/SECTOR,work)) return "its folder was not read";
    if(!find_file(work,size,"1ST_READ.BIN",&lba,&size)) return "no start program on it";
    if(!size || size>KUI_MEASURE_STAGE_BYTES) return "not a K-UI boot disc";
    if(!read(ctx,lba+150u,(size+SECTOR-1u)/SECTOR,work)) return "its start program was not read";
    descramble(work,size,program);
    /* The starter's own check holds the same name, so only a valid table counts. */
    for(uint32_t at=0;at+sizeof(*out)<=size;at+=4u) {
        if(memcmp(program+at,KUI_BOOT_COPIES_MAGIC,sizeof(out->magic))) continue;
        memcpy(out,program+at,sizeof(*out));
        if(kui_boot_copies_valid(out)) return NULL;
    }
    return "not a K-UI boot disc";
}
