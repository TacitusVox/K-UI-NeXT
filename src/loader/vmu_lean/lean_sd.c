/* SPDX-License-Identifier: GPL-3.0-only */
/* K-UI's SD rules (sd_reader.c, sci_sd_storage.c, vmu_backing.c) in one
 * command path: same commands, checks, waits and byte-wise transfer; a write
 * is good only after the data reply, the end of busy and a clean CMD13. */
#include "lean.h"
#define READY_TICKS (500u*12500u)

static uint8_t lean_byte(struct kui_loader_sd *c,uint8_t v) {
    return c->bus.transfer(c->bus.ctx,v,false);
}
/* Wait for a byte that is (ready) or is not (token) FF; -1 on timeout. */
static int lean_wait(struct kui_loader_sd *c,bool ready) {
    uint32_t start=c->bus.ticks(c->bus.ctx);
    for(unsigned n=0;n<1000000u;n++) {
        uint8_t v=lean_byte(c,0xff);
        if((v==0xff)==ready) return v;
        if((uint32_t)(c->bus.ticks(c->bus.ctx)-start)>=READY_TICKS) break;
    }
    return -1;
}
static uint16_t lean_crc16(uint16_t crc,uint8_t v) {
    uint32_t x=(crc>>8)^v;x^=x>>4;
    return (uint16_t)((crc<<8)^(x<<12)^(x<<5)^x);
}
static int lean_command(struct kui_loader_sd *c,unsigned cmd,uint32_t arg) {
    if(lean_wait(c,true)<0) return -1;
    uint8_t crc=0,v=(uint8_t)(0x40u|cmd);
    for(unsigned i=0;;) {
        (void)lean_byte(c,v);
        for(unsigned bit=0;bit<8u;bit++,v=(uint8_t)(v<<1)) {
            crc=(uint8_t)(crc<<1);
            if((crc^v)&0x80u) crc^=9u;
        }
        if(++i==5u) break;
        v=(uint8_t)(arg>>24);arg<<=8;
    }
    (void)lean_byte(c,(uint8_t)((crc<<1)|1u));
    for(unsigned i=0;i<20u;i++) {
        v=lean_byte(c,0xff);
        if(!(v&0x80u)) return v?-1:0;
    }
    return -1;
}
static int lean_end(struct kui_loader_sd *c,int result) {
    c->bus.select(c->bus.ctx,false);(void)lean_byte(c,0xff);
    if(result) c->ready=false;
    return result;
}
static uint32_t lean_address(const struct kui_loader_sd *c,uint32_t lba) {
    return c->high_capacity?lba:lba<<9;
}
/* out: store. out NULL: compare with want, or with zeros when want is NULL. */
int lean_sd_in(struct kui_loader_sd *c,unsigned cmd,uint32_t lba,
    uint8_t *out,const uint8_t *want,unsigned count) {
    int result=-1;
    c->bus.select(c->bus.ctx,true);
    if(!lean_command(c,cmd,lean_address(c,lba)) && lean_wait(c,false)==0xfe) {
        uint16_t crc=0;uint8_t differs=0;
        for(unsigned i=0;i<count;i++) {
            uint8_t v=lean_byte(c,0xff);crc=lean_crc16(crc,v);
            if(out) out[i]=v;
            else differs|=(uint8_t)(v^(want?want[i]:0u));
        }
        crc^=(uint16_t)(lean_byte(c,0xff)<<8);crc^=lean_byte(c,0xff);
        result=crc || differs?-1:0;
    }
    return lean_end(c,result);
}
/* Writes count bytes, zeros, then tail in the last four bytes (count<509). */
int lean_sd_out(struct kui_loader_sd *c,uint32_t lba,const uint8_t *data,
    unsigned count,uint32_t tail) {
    int result=-1;
    c->bus.select(c->bus.ctx,true);
    if(!lean_command(c,24,lean_address(c,lba)) && lean_wait(c,true)>=0) {
        (void)lean_byte(c,0xfe);
        uint16_t crc=0;
        for(unsigned i=0;i<512u;i++) {
            uint8_t v=0;
            if(i<count) v=data[i];
            else if(i>=508u) {v=(uint8_t)tail;tail>>=8;}
            crc=lean_crc16(crc,v);(void)lean_byte(c,v);
        }
        (void)lean_byte(c,(uint8_t)(crc>>8));(void)lean_byte(c,(uint8_t)crc);
        uint8_t reply=0xff;
        for(unsigned i=0;i<20u && reply==0xff;i++) reply=lean_byte(c,0xff);
        if(lean_wait(c,true)>=0 && (reply&0x1fu)==5u &&
           !lean_command(c,13,0) && !lean_byte(c,0xff)) result=0;
    }
    return lean_end(c,result);
}
