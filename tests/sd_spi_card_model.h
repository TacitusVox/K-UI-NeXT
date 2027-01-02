/* SPDX-License-Identifier: GPL-3.0-only */
/* An SD card on its SPI pins, byte by byte, for host tests of the code that
 * talks to one: commands with their CRC-7, single and open-ended reads, the
 * stop command inside a read, single writes with their CRC-16, busy times
 * and status. It answers only while it is selected. */
#ifndef KUI_TEST_SD_SPI_CARD_MODEL_H
#define KUI_TEST_SD_SPI_CARD_MODEL_H
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static struct sd_model {
    uint8_t *disk;uint32_t blocks;bool high_capacity;
    bool selected,idle,streaming,crc_on,app;
    uint32_t stream_lba,write_lba;
    uint8_t command[6];unsigned have;
    uint8_t out[1200];unsigned head,tail;
    unsigned writing;                  /* 0, 1 waits for the token, 2 data */
    uint8_t block[514];unsigned filled;
    uint32_t work;
    /* faults */
    bool dead,deaf;                    /* deaf: hears only CMD0 */
    unsigned refuse_writes,lose_writes;/* the next n writes */
    uint8_t status;                    /* what the next status reports */
    unsigned commands,writes,inits,stops,reads;
    uint32_t written[16];
} sd;

static uint8_t sd_crc7(const uint8_t *p,unsigned n) {
    uint8_t crc=0;
    while(n--) {uint8_t v=*p++;for(unsigned b=0;b<8u;b++) {crc=(uint8_t)(crc<<1);if((crc^v)&0x80u) crc^=9u;v=(uint8_t)(v<<1);}}
    return (uint8_t)(crc<<1|1u);
}
static uint16_t sd_crc16(const uint8_t *p,unsigned n) {
    uint16_t crc=0;
    while(n--) {crc^=(uint16_t)(*p++<<8);for(unsigned b=0;b<8u;b++) crc=(uint16_t)((uint32_t)crc<<1^(crc&0x8000u?0x1021u:0u));}
    return crc;
}
static void sd_push(uint8_t v) {assert(sd.tail<sizeof(sd.out));sd.out[sd.tail++]=v;}
static void sd_clear(void) {sd.head=sd.tail=0u;}
static void sd_push_block(const uint8_t *p,unsigned n) {
    uint16_t crc=sd_crc16(p,n);
    sd_push(0xff);sd_push(0xfe);for(unsigned i=0;i<n;i++) sd_push(p[i]);
    sd_push((uint8_t)(crc>>8));sd_push((uint8_t)crc);
}
static uint32_t sd_lba(uint32_t argument) {
    if(sd.high_capacity) return argument;
    assert(!(argument&511u));return argument>>9;
}
static void sd_run(void) {
    uint8_t index=sd.command[0]&0x3fu;
    uint32_t arg=(uint32_t)sd.command[1]<<24|(uint32_t)sd.command[2]<<16|(uint32_t)sd.command[3]<<8|sd.command[4];
    bool app=sd.app;sd.app=false;
    if(sd.deaf && index!=0u) return;
    ++sd.commands;
    if(index==12u) {
        bool was=sd.streaming;
        ++sd.stops;sd_clear();sd.streaming=false;
        sd_push(0x3f);sd_push(0xff);sd_push(was?0x00:0x04); /* the stuff byte first */
        if(was) {sd_push(0);sd_push(0);sd_push(0);}
        return;
    }
    if(sd.streaming && index!=0u) return; /* in a read a card takes only its stop */
    sd_clear();sd_push(0xff);
    if((sd.crc_on || index==0u || index==8u) && sd_crc7(sd.command,5u)!=sd.command[5]) {sd_push(0x08);return;}
    uint8_t r1=sd.idle?1u:0u;
    switch(index) {
    case 0:sd.idle=true;sd.streaming=false;sd.deaf=false;sd.crc_on=false;sd.writing=0;++sd.inits;sd_push(1);break;
    case 8:sd_push(r1);sd_push(0);sd_push(0);sd_push(1);sd_push(0xaa);break;
    case 55:sd.app=true;sd_push(r1);break;
    case 41:assert(app);sd.idle=false;sd_push(0);break;
    case 58:sd_push(r1);sd_push(sd.high_capacity?0xc0:0x80);sd_push(0x30);sd_push(0);sd_push(0);break;
    case 59:sd.crc_on=arg&1u;sd_push(r1);break;
    case 16:assert(arg==512u);sd_push(r1);break;
    case 9: {
        uint8_t csd[16]={0};
        if(sd.high_capacity) {uint32_t c=(sd.blocks>>10)-1u;csd[0]=0x40;csd[7]=(uint8_t)(c>>16&0x3f);csd[8]=(uint8_t)(c>>8);csd[9]=(uint8_t)c;}
        else { /* blocks = (size+1) << (mult+2), 512-byte blocks */
            uint32_t size=(sd.blocks>>9)-1u;assert(size<4096u);
            csd[5]=9;csd[6]=(uint8_t)(size>>10&3u);csd[7]=(uint8_t)(size>>2);csd[8]=(uint8_t)(size<<6);csd[9]=3;csd[10]=0x80;
        }
        sd_push(r1);sd_push_block(csd,16);break;
    }
    case 13:sd_push(r1);sd_push(sd.status);sd.status=0;break;
    case 17:assert(sd_lba(arg)<sd.blocks);++sd.reads;sd_push(0);sd_push_block(sd.disk+(size_t)sd_lba(arg)*512u,512u);break;
    case 24:assert(sd_lba(arg)<sd.blocks);sd.write_lba=sd_lba(arg);sd_push(0);sd.writing=1u;sd.filled=0;break;
    default:sd_push(r1|4u);break;
    }
}
static uint8_t sd_transfer(void *context,uint8_t in,bool slow) {
    (void)context;sd.work+=slow?256u:8u;
    if(!sd.selected || sd.dead) {sd.have=0;return 0xff;}
    if(sd.streaming && sd.head==sd.tail) {
        assert(sd.stream_lba<sd.blocks);
        sd_clear();sd_push_block(sd.disk+(size_t)sd.stream_lba++*512u,512u);
    }
    uint8_t reply=sd.head<sd.tail?sd.out[sd.head++]:0xff;
    if(sd.writing==1u && sd.head==sd.tail && in==0xfe) {sd.writing=2u;return reply;}
    if(sd.writing==2u) {
        sd.block[sd.filled++]=in;
        if(sd.filled==514u) {
            sd.writing=0;sd_clear();
            bool good=sd_crc16(sd.block,512u)==(uint16_t)(sd.block[512]<<8|sd.block[513]);
            assert(sd.writes<16u);sd.written[sd.writes++]=sd.write_lba;
            if(!good) sd_push(0x0b);
            else if(sd.refuse_writes) {--sd.refuse_writes;sd.status=4;sd_push(0x0d);}
            else {
                if(sd.lose_writes) --sd.lose_writes; else memcpy(sd.disk+(size_t)sd.write_lba*512u,sd.block,512u);
                sd_push(0xe5);sd_push(0);sd_push(0);
            }
        }
        return reply;
    }
    if(!sd.have && (in&0xc0u)!=0x40u) return reply;
    sd.command[sd.have++]=in;
    if(sd.have==6u) {sd.have=0;sd_run();}
    return reply;
}
static void sd_select(void *context,bool on) {
    (void)context;sd.selected=on;sd.have=0;
    if(!on && !sd.streaming) sd_clear();
}
static uint32_t sd_ticks(void *context) {(void)context;return sd.work;}
#endif
