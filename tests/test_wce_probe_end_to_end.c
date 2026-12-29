/* SPDX-License-Identifier: GPL-3.0-only */
/* End to end, on the host, through the probe build's own code:
 *  1. a FAT32 or exFAT RAM disk holding a blank KUI/WCEDATA/WCEDATA.BIN made
 *     by tools/wce_probe_data.py (optionally fragmented);
 *  2. the stage's lookup and claim (src/core/wce_probe_fat.c) and its writes
 *     (stage report, CLAIMED header), as the stage makes them;
 *  3. the reader (src/loader/wce_probe_reader.inc, compiled here with its
 *     hardware hooks mapped onto a host model of RAM and registers): GD calls,
 *     Maple sampling, and the end-of-game writer;
 *  4. the file is copied back out for tools/wce_probe_data.py to decode
 *     (tests/test_wce_probe_end_to_end.py checks the decode and the dump).
 * Every card write must fall inside the claimed slot.
 * usage: test-wce-probe-end-to-end exfat|fat32 FRAGMENT BLANK OUT_DATA OUT_RAM OUT_JSON */
#define _POSIX_C_SOURCE 200809L
#include "ff.h"
#include "diskio.h"
#include <setjmp.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- the reader's environment ---- */
#define KUI_RETAIL_CE 1
#define KUI_RETAIL_ASYNC 1
#ifndef KUI_WCE_PROBE
#define KUI_WCE_PROBE 1 /* 2: the timing session's reader (request ring, no Maple sampling) */
#endif
#define KUI_CE_SCI_SLOW_AFTER_OVERRUN 1
#define KUI_WCE_PROBE_HOST_TEST 1
#include "kui/wce_probe.h"
#if KUI_CE_FILM
#include "kui/ce_film.h"
#endif
#include "kui/gd_service.h"
#include "sd_reader.h"
enum {KUI_RETAIL_GD_PLAY=20,KUI_RETAIL_GD_PLAY2=21,KUI_RETAIL_GD_PAUSE=22,KUI_RETAIL_GD_RELEASE=23};
#define KUI_RETAIL_GD_DMAREAD_STREAM 38u
#define KUI_RETAIL_GD_PIOREAD_STREAM 39u
#define KUI_RETAIL_ASYNC_SPILL_BYTES 2048u
enum kui_sci_stream_result {KUI_SCI_STREAM_OK=0};
#include "retail_display.h"
#define BLOCKS_FOR_MAP (128u*1024u*1024u/512u)
static struct {
    uint8_t area0[544] __attribute__((aligned(32)));
    uint8_t area1[544] __attribute__((aligned(32)));
    uint8_t spill[KUI_RETAIL_ASYNC_SPILL_BYTES];
    struct {
        struct {uint32_t count,outputs[4],lba,token,pending,error,status;} service;
        struct {struct {struct kui_loader_sd sd;} device;} card;
        struct {struct {uint32_t overruns,slow_blocks;} stats;} stream;
    } shared;
} R;
struct host_manifest {uint64_t card_sectors,partition_start,partition_end;};
static const struct host_manifest host_map={BLOCKS_FOR_MAP,0u,BLOCKS_FOR_MAP};
static struct {
    uint32_t opened;const struct host_manifest *manifest;
    struct {uint32_t irq_blocks,call_blocks;} stats;
    bool isr;
} e;
/* CE's kernel words: word 2 is KData + 0x84, CE's millisecond count follows. */
volatile uint32_t kui_retail_ce_kernel[4]={0x8c1203c0u,0x8c1202a8u,0x8c120084u,0x8c1204c4u};
#define CE_MS_OFFSET 0x120088u
static uint32_t mmucr,tcnt0,tcor0=124999u; /* TMU0 at Pphi/4: 12500 ticks a ms */
/* The timing session's: TCR0 (TPSC 0; bit 8 is UNF) and VBR (bootstrap 2's
 * until CE's). */
static uint16_t host_tcr0 __attribute__((unused));
static uint32_t host_vbr __attribute__((unused))=0x8c00f400u;
volatile uint32_t kui_retail_hook_fault;
volatile uint32_t kui_retail_hook_caller[2];

#define BLOCKS (128u*1024u*1024u/512u)
static uint8_t *disk;
static uint8_t *ram;           /* the console's 16 MiB, physical 0x0c000000.. */
static uint32_t mdstar,rtc_seconds=0x12345678u;
static jmp_buf rebooted;
static uint16_t colors[8];static unsigned color_count;
#if KUI_WCE_PROBE == 3
#define PADS() (pad_script=0u) /* each end page has the same pads */
#else
#define PADS() ((void)0)
#endif
static uint32_t slot_first,slot_last;  /* the claimed slot's card sectors */
static unsigned writes,stream_stops;
static bool fail_writes,interrupt_claim;
static unsigned fail_after;    /* fail every write after this many (0: never) */
static unsigned fail_once;     /* fail only the write after this many (0: never) */
static unsigned write_attempts;

static void fail(const char *what) {fprintf(stderr,"FAIL %s\n",what);exit(1);}
static void check(bool ok,const char *what) {if(!ok) fail(what);}

#if KUI_WCE_PROBE == 3
/* The measuring session's: the clock TMU2 counts, the interrupt under way,
 * the watchdog, its level, the picture shown and the pads at the end. */
static uint32_t ticks,intevt,pteh,shown,spc;
static uint16_t wtcsr,wtcnt=0x55u,iprb=0x0030u;
static unsigned wdt_clears,maple_frames,pad_script;
static const void *host_ram(uint32_t address);
static void host_set16(uint32_t address,uint16_t value);
static void host_set(uint32_t address,uint32_t value);
void kui_retail_ce_isr(void);
void kui_retail_ce_isr(void) {}
#define POOL 0x8cfb0000u
#define WCE_PROBE_REG8(address) ((uint8_t)host_reg(address))
#define WCE_PROBE_SET16(address,value) host_set16(address,(uint16_t)(value))
#define WCE_PROBE_SET(address,value) host_set(address,value)
#define WCE_PROBE_ENTRY(address) (*(uint32_t *)(uintptr_t)host_ram(address))
#define WCE_PROBE_SPC() spc
#define WCE_PROBE_MEASURE ((struct kui_wce_measure *)(uintptr_t)(kui_wce_probe_seed.reserved?host_ram(kui_wce_probe_seed.reserved):NULL))
#define WCE_PROBE_LINE_PURGE(at) ((void)(at))
#define WCE_PROBE_UNCACHED(at) ((volatile uint32_t *)(void *)(at))
#endif
static uint32_t host_reg(uint32_t address) {
    switch(address) {
    case 0xff000010u: return mmucr;
    case 0xffd80008u: return tcor0;
    case 0xffd8000cu: return tcnt0;
    case 0xa05f6c04u: return mdstar;
#if KUI_WCE_PROBE == 3
    case 0xff000028u: return intevt;
    case 0xff000000u: return pteh;
    case 0xffd80004u: return 7u;
    case 0xffd80024u: return ~ticks;
    case 0xffc0000cu: return wtcsr;
    case 0xffd00008u: return iprb;
    case 0xa05f8050u: return shown;
    case 0xffa00018u: return 77u;
    case 0xffe00004u: return 1u; /* half clock */
    case 0xffa0002cu: return 0x12c1u;
    case 0xa05f6900u: return 1u<<19;
    case 0xa05f6c18u: return 0u;
#endif
    case 0xa0710000u: return rtc_seconds>>16;
    case 0xa0710004u: return rtc_seconds&0xffffu;
    case 0xa05f80d0u: return 0x00000150u;   /* a recognisable SPG_CONTROL */
    default: return 0u;                     /* G2 idle, everything else zero */
    }
}
static const void *host_ram(uint32_t address) {
    uint32_t physical=address&0x1fffffffu;
    if(physical<0x0c000000u || physical>=0x0d000000u) fail("RAM access outside main RAM");
    return ram+(physical-0x0c000000u);
}
#define WCE_PROBE_REG(address) host_reg(address)
#define WCE_PROBE_REG16(address) ((address)==0xffd80010u?host_tcr0:(uint16_t)host_reg(address))
#define WCE_PROBE_VBR() host_vbr
#define WCE_PROBE_TIMING ((struct kui_wce_probe_timing *)(void *)(ram+(KUI_WCE_PROBE_TIMING_ADDRESS-0x8c000000u)))
#define WCE_PROBE_RAM(address) host_ram(address)
#define WCE_PROBE_REBOOT() longjmp(rebooted,1)
static unsigned cache_purges;
#define WCE_PROBE_CACHE_PURGE(ccr) ((void)(ccr),++cache_purges)

enum kui_sci_stream_result kui_sci_stream_stop(void) {++stream_stops;return KUI_SCI_STREAM_OK;}
void kui_sci_stream_discard(void) {}
#if KUI_CE_FAST_CHECK
/* The faster check's tables: given once, in the record's zero first page,
 * before anything is measured; the record must not touch them. */
static uint16_t *fast_room;
void kui_sci_stream_fast_room(uint16_t *room) {
    check(!fast_room && !((uintptr_t)room&31u),"the tables' room, once and aligned");
    for(unsigned i=0;i<512u;i++) {check(!room[i],"the tables' room is free");room[i]=(uint16_t)(0xa000u+i);}
    fast_room=room;
}
static void fast_room_kept(void) {
    check(fast_room && (uint8_t *)fast_room==WCE_PROBE_MEASURE->page+KUI_WCE_MEASURE_FAST_TABLES,"the tables lie in the first page");
    for(unsigned i=0;i<512u;i++) check(fast_room[i]==0xa000u+i,"the record leaves the tables alone");
}
#endif
void retail_display_color(const struct retail_display_state *s,uint16_t color) {
    (void)s;if(color_count<8u) colors[color_count++]=color;
}
void retail_display_pause(uint32_t frames) {(void)frames;}
enum kui_loader_sd_result kui_sci_sd_write(struct kui_loader_sd *card,uint32_t lba,uint32_t count,const uint8_t *data) {
    check(card && card->ready && card->bus.transfer_block==NULL,"reader writes through the byte path");
    ++write_attempts;
    if(fail_writes || (fail_after && writes>=fail_after)) return KUI_LOADER_SD_TIMEOUT;
    if(fail_once && writes==fail_once) {fail_once=0u;return KUI_LOADER_SD_CRC;}
    if(lba<slot_first || lba>=slot_last || count>slot_last-lba) fail("a reader write left the claimed slot");
    memcpy(disk+(size_t)lba*512u,data,(size_t)count*512u);
    ++writes;return KUI_LOADER_SD_OK;
}
#include "../src/loader/wce_probe_reader.inc"
#if KUI_WCE_PROBE == 3
static void host_set16(uint32_t address,uint16_t value) {
    if(address==0xffc00008u) {check(value>>8==0x5au,"WTCNT's key");wtcnt=value&0xffu;}
    else if(address==0xffc0000cu) {
        check(value>>8==0xa5u && !(value&0x40u),"WTCSR's key, never the watchdog's reset mode");
        if((wtcsr&8u) && !(value&8u)) ++wdt_clears;
        wtcsr=value&0xffu;
    } else if(address==0xffd00008u) iprb=value;
    else fail("an unexpected 16-bit register write");
}
/* The pads at the end page: port B's controller. Start still down from the
 * game's end, no answer, up, no controller's reply, down; and port A holds
 * Start all along, which must not end the page. */
static void host_set(uint32_t address,uint32_t value) {
    static uint32_t at,on;
    if(address==0xa05f6c04u) at=value;
    else if(address==0xa05f6c14u) on=value;
    else if(address==0xa05f6c10u) check(!value,"Maple started by hand");
    else if(address==0xa05f6c8cu) check(value==0x6155404fu,"Maple may write main RAM");
    else if(address==0xa05f6c18u) {
        uint32_t *list=(uint32_t *)(void *)R.area1,port=list[0]>>16&3u;
        check(on==1u && value==1u && at==((uint32_t)(uintptr_t)R.area1&0x1fffffffu) && list[1]==at+64u,"Maple list");
        check(list[0]==(0x80000001u|port<<16) && list[2]==(0x01002009u|port<<14|port<<22) && list[3]==0x01000000u,
              "one get-condition frame");
        ++maple_frames;
        if(port==0u) {list[16]=0x03002008u;list[17]=0x01000000u;list[18]=0xfff7u;return;}
        if(port!=1u) {list[16]=0xffffffffu;return;}
        switch(pad_script++) {
        case 0: list[16]=0x03006008u;list[17]=0x01000000u;list[18]=0xfff7u;return;
        case 1: list[16]=0xffffffffu;return;
        case 2: list[16]=0x03006008u;list[17]=0x01000000u;list[18]=0xffffu;return;
        case 3: list[16]=0x03006008u;list[17]=0x02000000u;list[18]=0xfff7u;return;
        case 4: list[16]=0x03006008u;list[17]=0x01000000u;list[18]=0xfff7u;return;
        default: fail("Start pressed, and the page went on");
        }
    } else fail("an unexpected register write");
}
#endif
/* The data session's counters are the resident's; the timing session's live
 * in its ring area, which session() takes afresh. */
#if KUI_WCE_PROBE == 1
#define RESET_COUNTERS() memset(&probe,0,sizeof(probe))
#else
#define RESET_COUNTERS() ((void)0)
#endif

/* ---- FatFs RAM disk ---- */
DSTATUS disk_initialize(BYTE drive) {return drive || !disk?STA_NOINIT:0;}
DSTATUS disk_status(BYTE drive) {return disk_initialize(drive);}
DRESULT disk_read(BYTE drive,BYTE *out,LBA_t start,UINT count) {
    if(drive || start>=BLOCKS || count>BLOCKS-start) return RES_PARERR;
    memcpy(out,disk+(size_t)start*512u,(size_t)count*512u);return RES_OK;
}
DRESULT disk_write(BYTE drive,const BYTE *in,LBA_t start,UINT count) {
    if(drive || start>=BLOCKS || count>BLOCKS-start) return RES_PARERR;
    memcpy(disk+(size_t)start*512u,in,(size_t)count*512u);return RES_OK;
}
DRESULT disk_ioctl(BYTE drive,BYTE operation,void *out) {
    if(drive) return RES_NOTRDY;
    switch(operation) {
    case CTRL_SYNC:return RES_OK;
    case GET_SECTOR_COUNT:*(LBA_t *)out=BLOCKS;return RES_OK;
    case GET_SECTOR_SIZE:*(WORD *)out=512;return RES_OK;
    case GET_BLOCK_SIZE:*(DWORD *)out=1;return RES_OK;
    default:return RES_PARERR;
    }
}
DWORD get_fattime(void) {return ((2026u-1980u)<<25)|(11u<<21)|(17u<<16);}
static int card_read(void *context,uint32_t lba,uint8_t sector[512]) {
    (void)context;if(lba>=BLOCKS) return -1;
    memcpy(sector,disk+(size_t)lba*512u,512u);return 0;
}
static void stage_write(uint32_t lba,uint32_t count,const void *data) {
    if(lba<slot_first || lba>=slot_last || count>slot_last-lba) fail("a stage write left the claimed slot");
    memcpy(disk+(size_t)lba*512u,data,(size_t)count*512u);
}

/* The stage's part, as wce_probe_stage.inc does it, without the console. */
static void stage(struct kui_wce_probe_seed *seed,uint32_t expected_slot,const char *product) {
    static uint8_t work[512];
    static struct kui_wce_probe_layout layout;
    struct kui_wce_probe_volume v={0u,BLOCKS,card_read,NULL};
    check(kui_wce_probe_fat_find(&v,&layout,work)==KUI_WCE_PROBE_FAT_OK,"lookup");
    struct kui_wce_probe_claim c;
    check(kui_wce_probe_claim_find(&v,&layout,work,&c)==KUI_WCE_PROBE_CLAIM_OK,"claim");
    check(c.slot==expected_slot,"the first EMPTY slot is claimed");
    uint32_t base=c.file.first_slot+c.slot*c.file.slot_sectors;
    slot_first=kui_wce_probe_lba(&layout,base);
    slot_last=kui_wce_probe_lba(&layout,base+c.file.slot_sectors-1u)+1u;
    check(slot_last>slot_first,"slot bounds");
    /* A fragmented slot: the bound above covers its runs only if they rise. */
    for(uint32_t i=0;i<c.run_count;i++) check(c.runs[i].lba>=slot_first && c.runs[i].lba+c.runs[i].sectors<=slot_last,"run in slot");
    static union {struct kui_wce_probe_stage r;uint8_t b[KUI_WCE_PROBE_STAGE_SECTORS*512u];} report;
    memset(&report,0,sizeof(report));
    memcpy(report.r.magic,"KUIWCEST",8u);report.r.version=1u;report.r.bytes=sizeof(report.r);
    memcpy(report.r.build,"0000000000aa",12u);report.r.rtc=rtc_seconds;report.r.slot=c.slot;
    report.r.kernel_bytes=1253376u;report.r.kernel_crc32=0xa5a5a5a5u;report.r.track_count=3u;
    report.r.flags=KUI_WCE_PROBE==2?2u:KUI_WCE_PROBE==3?8u:0u; /* as wce_probe_stage.inc marks a timing build */
    memcpy(report.r.ip,"SEGA SEGAKATANA SEGA ENTERPRISES",32u);
    memcpy(report.r.ip+64,product,strlen(product));
    memcpy(report.r.ip+128,"HOST TEST GAME",14u);
    /* The CLAIMED header first, then the stage report (wce_probe_stage.inc). */
    struct kui_wce_probe_slot claimed;
    kui_wce_probe_slot_header(&claimed,c.slot,KUI_WCE_PROBE_CLAIMED,c.used+1u,rtc_seconds,c.file.file_id);
    memset(work,0,512u);memcpy(work,&claimed,sizeof(claimed));
    stage_write(c.header_lba,1u,work);
    if(interrupt_claim) return; /* power off between the two writes */
    const uint8_t *from=report.b;
    for(uint32_t i=0;i<c.stage_count;i++) {
        stage_write(c.stage_runs[i].lba,c.stage_runs[i].sectors,from);from+=c.stage_runs[i].sectors*512u;
    }
    kui_wce_probe_seed_build(&c,rtc_seconds,1u,seed);
#if KUI_WCE_PROBE == 3
    /* As wce_probe_stage.inc adds the pool; slot 5's kernel gave none. */
    if(expected_slot!=5u) {
        seed->reserved=POOL;
        seed->crc32=kui_wce_probe_crc32(0u,seed,offsetof(struct kui_wce_probe_seed,crc32));
    }
    memset(ram+(POOL-0x8c000000u),0,KUI_WCE_MEASURE_BYTES); /* as the relay has checked */
#endif
}

#if KUI_WCE_PROBE >= 2
static void set_ms(uint32_t ms) {memcpy(ram+CE_MS_OFFSET,&ms,4u);}
/* The end of a GD call or an interrupt that took `ticks` (TMU0 counts down;
 * an underflow pending now was pending at its start too). */
static uint32_t pending(void) {return host_tcr0&0x100u?KUI_WCE_PROBE_TMU_PENDING:0u;}
static void timed_call(uint32_t function,uint32_t ticks) {(void)function;tcnt0=60000u-ticks;kui_wce_probe_time_call(60000u|pending());}
static void timed_irq(uint32_t ticks) {tcnt0=60000u-ticks;kui_wce_probe_time_irq(60000u|pending());}
#endif
#if KUI_WCE_PROBE == 3
#define TABLE_ENTRY (*(uint32_t *)(void *)(ram+0x1204c4u+0xacu))
static void sample(uint32_t pc,uint32_t at) {
    intevt=0x560u;spc=pc;ticks=at;wtcsr|=8u;
    unsigned was=wdt_clears;
    check(kui_wce_probe_irq_begin() && wdt_clears==was+1u && (wtcsr&0xc7u)==0x87u,"the watchdog is answered");
}
static void sci(uint32_t pc,uint32_t at,uint32_t took,uint32_t lost) {
    intevt=0x500u;spc=pc;ticks=at;
    check(!kui_wce_probe_irq_begin(),"the SCI's interrupt goes to the reader");
    R.shared.stream.stats.overruns+=lost;
    ticks=at+took;kui_wce_probe_time_irq(at);
}
static void call(uint32_t at,uint32_t took) {ticks=at+took;kui_wce_probe_time_call(at);}
/* What tests/test_wce_probe_end_to_end.py expects back. */
static void measure_session(void) {
    probe_measure_on=NULL;R.shared.stream.stats.overruns=40u; /* lost while CE started */
#if KUI_CE_FILM
    /* The movies' RAM: only with the stage's word for it, and once the
     * record above it is the reader's. */
    const uint32_t flags=kui_wce_probe_seed.flags;
    mmucr=0u;check(!kui_ce_film_ram(),"no movie before CE runs");
#else
    probe_losses=0u;
#endif
#if KUI_CE_FAST_CHECK
    fast_room=NULL;
#endif
    wtcsr=0u;iprb=0x0030u;
    e.isr=false;e.stats.irq_blocks=900u;e.stats.call_blocks=100u;
    const uint32_t *pool=(const uint32_t *)(void *)(ram+(POOL-0x8c000000u));
    /* Bootstrap 2 still runs: nothing is written, nothing started. */
    mmucr=0u;host_vbr=0x8c0c4000u;kui_retail_hook_caller[1]=0x8c0fff00u;
    kui_wce_probe_record(KUI_GD_INIT,0u,0);call(100u,10u);sample(0x8c010000u,120u);sci(0x8c010000u,130u,5u,0u);
    wtcsr=0u;
    mmucr=0x105u;host_vbr=0x8c00f400u;call(100u,10u);
    host_vbr=0x8c0c4000u;kui_retail_hook_caller[1]=0x8c00f3f8u;call(100u,10u);
    kui_retail_hook_caller[1]=0x8c0fff00u;
    for(uint32_t i=0;i<KUI_WCE_MEASURE_BYTES/4u;i++) check(!pool[i],"the pool waits for CE");
    check(!probe_measure_on && !(wtcsr&0x80u) && iprb==0x0030u,"no watchdog before CE runs");
    if(!kui_wce_probe_seed.reserved) {call(100u,10u);check(!probe_measure_on && !(wtcsr&0x80u),"no pool: nothing measured");return;}
    /* CE runs, but the reader is not in its handler table yet; then the
     * entry is not a handler of CE's; then it is. */
    set_ms(5000u);ticks=1000u;TABLE_ENTRY=0x00000000u;
    kui_wce_probe_record(KUI_GD_INIT,0u,0);
    check(probe_measure_on && !(wtcsr&0x80u) && !TABLE_ENTRY,"the record begins; no interrupt yet");
    e.isr=true;call(1000u,10u);
    check(!TABLE_ENTRY && !(wtcsr&0x80u),"an entry that is no handler of CE's stays");
    TABLE_ENTRY=0x8c012344u;call(2000u,10u);
    check(TABLE_ENTRY==(uint32_t)(uintptr_t)kui_retail_ce_isr && wtcsr==0x87u && !wtcnt && iprb==0x1030u,"the watchdog runs at level 1");
    iprb&=0x0f0fu;call(3000u,10u);check(iprb==0x1000u,"a held interrupt's level is raised again");iprb=0x1030u;
    struct kui_wce_measure *t=WCE_PROBE_MEASURE;
#if KUI_CE_FILM
    kui_wce_probe_seed.flags=flags&~KUI_CE_FILM_SEED_FLAG;
    check(!kui_ce_film_ram(),"no movie where the stage kept no RAM for one");
    kui_wce_probe_seed.flags=flags|KUI_CE_FILM_SEED_FLAG;
    check(kui_ce_film_ram()==(uint8_t *)t-KUI_CE_FILM_BYTES,"the movies lie right below the record");
    kui_wce_probe_seed.flags=flags;
#endif
    check(t->starts==1u && t->entry_was==0x8c012344u,"started once over CE's own handler");
    /* 800 reads, 2 ms each, every 10 ms: the last 768 stay; read 799 is open.
     * Reads 700 on lose 2 bytes in an interrupt, 1 in a CHECK. */
    for(uint32_t i=0;i<800u;i++) {
        uint32_t at=10000u+125000u*i;
        R.shared.service.count=32u;R.shared.service.lba=45000u+i;R.shared.service.token=i+1u;
        R.shared.service.pending=1u;R.shared.service.error=0u;R.shared.service.status=KUI_GD_PROCESSING;
        ticks=at;kui_wce_probe_record(KUI_GD_REQUEST,KUI_GD_DMAREAD,(int32_t)(i+1u));call(at,500u);
        check(t->open==1u,"a read is open");
        sci(0x8c123400u+i,at+5000u,250u,i>=700u?2u:0u);
        if(i==799u) break;
        R.shared.service.pending=0u;R.shared.service.status=i==790u?KUI_GD_FAILED:KUI_GD_COMPLETED;
        if(i>=700u) ++R.shared.stream.stats.overruns;
        ticks=at+25000u-100u;kui_wce_probe_record(KUI_GD_CHECK,0u,(int32_t)(i+1u));call(at+25000u-100u,100u);
        check(!t->open,"the read ended");
    }
    R.shared.service.pending=0u;R.shared.service.status=KUI_GD_COMPLETED;call(100100000u,1u);
    /* 24576 + 100 samples 65536 ticks apart: a new picture every fourth, a
     * read open in the last 50, process 2 in odd ones. */
    for(uint32_t i=0;i<KUI_WCE_MEASURE_SAMPLES+100u;i++) {
        if(i%4u==0u) shown+=0x1000u;
        pteh=0xabcd0000u|(i&1u?2u:1u);
        if(i==KUI_WCE_MEASURE_SAMPLES+50u) {
            R.shared.service.token=9999u;R.shared.service.pending=1u;R.shared.service.status=KUI_GD_PROCESSING;
            kui_wce_probe_record(KUI_GD_REQUEST,KUI_GD_PIOREAD,9999);
        }
        sample(i%3u?0x8c123456u:0x00011000u,200000000u+65536u*i);
    }
    set_ms(200000u);
#if KUI_CE_FAST_CHECK
    fast_room_kept();
#endif
}
#endif
static void session(void) {
#if KUI_WCE_PROBE == 3
    measure_session();return;
#endif
    /* A GD session: init, reads, CD audio, a refused tray command, and enough
     * calls for the Maple sampler. The timing reader also times every read:
     * the ring stays untouched until CE runs (its MMU on, its own VBR and
     * stack, for a prepared session); read i is issued 34999 TMU0 ticks into
     * a tick of CE's and ends 10 + i ms later by CE's count, (i + 1) * 125
     * ticks after the next tick's 65000th; it spends 100 us in its REQUEST,
     * two 200 us interrupts and a CHECK of (i + 1) * 10 us; read 5 ends with
     * an underflow pending, read 7 fails, read 39 is still open at the end. */
#if KUI_WCE_PROBE == 2
    /* Bootstrap 2's area holds its pattern again (an earlier session's ring
     * may be there). */
    for(uint32_t page=14u;page<16u;page++)
        for(uint32_t i=0;i<1024u;i++) ((uint32_t *)(void *)ram)[page*1024u+i]=page*2654435761u^i;
    mmucr=0u;set_ms(5u);probe_timing_on=0u;host_tcr0=0u;
    host_vbr=0x8c0c4000u;kui_retail_hook_caller[1]=0x8c0fff00u;
#endif
    kui_wce_probe_record(KUI_GD_INIT,0u,0);
#if KUI_WCE_PROBE == 2
    timed_call(KUI_GD_INIT,1000u);timed_irq(500u);
    /* CE's MMU on, but bootstrap 2's VBR; then the boot stack some kernels
     * call from; then a session the stage did not prepare. */
    mmucr=0x105u;host_vbr=0x8c00f400u;kui_wce_probe_record(KUI_GD_DRIVE,0u,0);
    host_vbr=0x8c0c4000u;kui_retail_hook_caller[1]=0x8c00f3f8u;kui_wce_probe_record(KUI_GD_DRIVE,0u,0);
    kui_retail_hook_caller[1]=0x8c0fff00u;
    uint32_t seed_magic=kui_wce_probe_seed.magic;kui_wce_probe_seed.magic=0u;
    kui_wce_probe_record(KUI_GD_DRIVE,0u,0);kui_wce_probe_seed.magic=seed_magic;
    check(!probe_timing_on && ((uint32_t *)(void *)ram)[0xe000u/4u]==14u*2654435761u &&
          ((uint32_t *)(void *)ram)[0xf000u/4u+5u]==(15u*2654435761u^5u),
          "the ring waits for CE's MMU, VBR and stack and a prepared session: bootstrap 2's area untouched");
#endif
    for(unsigned i=0;i<40u;i++) {
        R.shared.service.count=32u+i;
#if KUI_WCE_PROBE == 2
        set_ms(1000u+100u*i);tcnt0=90000u;
        R.shared.service.lba=45000u+64u*i;R.shared.service.token=i+1u;R.shared.service.pending=1u;
        R.shared.service.error=0u;R.shared.service.status=KUI_GD_PROCESSING;
#endif
        kui_wce_probe_record(KUI_GD_REQUEST,KUI_GD_DMAREAD,(int32_t)(i+1u));
#if KUI_WCE_PROBE == 2
        timed_call(KUI_GD_REQUEST,1250u);
        R.shared.stream.stats.overruns+=i%3u;R.shared.stream.stats.slow_blocks+=i%5u;
        timed_irq(2500u);timed_irq(2500u);
        set_ms(1000u+100u*i+10u+i);
        if(i==7u) R.shared.service.error=4u;
        if(i!=39u) {R.shared.service.pending=0u;R.shared.service.status=i==7u?KUI_GD_FAILED:KUI_GD_COMPLETED;}
        if(i==5u) host_tcr0=0x100u;
#endif
        kui_wce_probe_record(KUI_GD_CHECK,0u,2);
#if KUI_WCE_PROBE == 2
        timed_call(KUI_GD_CHECK,125u*(i+1u));
        host_tcr0=0u;
#endif
    }
#if KUI_WCE_PROBE == 2
    /* TMU0 reloaded during an interrupt: 100 ticks before, 51 after; then an
     * underflow raised during one and still pending at its end. */
    tcnt0=tcor0-50u;kui_wce_probe_time_irq(100u);
    tcnt0=50u;host_tcr0=0x100u;kui_wce_probe_time_irq(100u);host_tcr0=0u;
    set_ms(9000u);
#endif
    for(unsigned i=0;i<14u;i++) {
        R.shared.service.outputs[0]=2u+i;R.shared.service.outputs[1]=3u+i;R.shared.service.outputs[2]=15u;
        kui_wce_probe_record(KUI_GD_REQUEST,i%2u?KUI_RETAIL_GD_PAUSE:KUI_RETAIL_GD_PLAY,(int32_t)(100u+i));
    }
    kui_wce_probe_record(KUI_GD_REQUEST,26u,0); /* OPEN_TRAY, refused */
    for(unsigned i=0;i<8u;i++) kui_wce_probe_record(KUI_GD_DRIVE,0u,0);
}

static void write_file(const char *path,const void *data,size_t bytes) {
    FILE *f=fopen(path,"wb");
    if(!f || fwrite(data,1,bytes,f)!=bytes || fclose(f)) fail("host write");
}

int main(int argc,char **argv) {
    /* argv[7], the timing build's only: where its wrapped ring goes. */
    if(argc!=7 && !(KUI_WCE_PROBE==2 && argc==8)) return 2;
    bool exfat=!strcmp(argv[1],"exfat");unsigned fragment=(unsigned)atoi(argv[2]);
    disk=calloc(BLOCKS,512u);ram=calloc(1u,0x01000000u);
    if(!disk || !ram) return 2;
    static BYTE work[65536];
    MKFS_PARM p={.fmt=(BYTE)((exfat?FM_EXFAT:FM_FAT32)|FM_SFD),.n_fat=2,.align=1,.n_root=512,.au_size=exfat?4096u:512u};
    check(f_mkfs("0:",&p,work,sizeof(work))==FR_OK,"mkfs");
    static FATFS fs;FIL out,spacer;UINT done;
    check(f_mount(&fs,"0:",1)==FR_OK,"mount");
    check(f_mkdir("0:/KUI")==FR_OK && f_mkdir("0:/KUI/WCEDATA")==FR_OK,"mkdir");
    FILE *blank=fopen(argv[3],"rb");if(!blank) fail("blank file");
    check(f_open(&out,"0:/KUI/WCEDATA/WCEDATA.BIN",FA_WRITE|FA_CREATE_ALWAYS)==FR_OK,"open data");
    if(fragment) check(f_open(&spacer,"0:/SPACER.BIN",FA_WRITE|FA_CREATE_ALWAYS)==FR_OK,"open spacer");
    static uint8_t chunk[1u<<20];size_t n;unsigned pieces=0;
    while((n=fread(chunk,1,sizeof(chunk),blank))>0) {
        check(f_write(&out,chunk,(UINT)n,&done)==FR_OK && done==n,"copy data");
        check(f_sync(&out)==FR_OK,"sync data");
        /* Spacers after the first few MiB only: a slot then spans a few
         * runs, within the reader's eight. */
        if(fragment && pieces++<fragment) {
            check(f_write(&spacer,chunk,4096u,&done)==FR_OK && done==4096u && f_sync(&spacer)==FR_OK,"spacer");
        }
    }
    fclose(blank);
    check(f_close(&out)==FR_OK,"close data");
    if(fragment) {check(f_close(&spacer)==FR_OK,"close spacer");check(f_unlink("0:/SPACER.BIN")==FR_OK,"unlink");}
    check(f_mount(NULL,"0:",0)==FR_OK,"unmount");

    /* RAM: non-zero pages with a pattern, zero pages in between (free RAM),
     * and a Maple DMA list at physical 0x0c100000. */
    for(uint32_t page=0;page<4096u;page++) {
        if(page%7u==3u || (page>=2048u && page<3000u)) continue;
        for(uint32_t i=0;i<1024u;i++) ((uint32_t *)(void *)ram)[page*1024u+i]=page*2654435761u^i;
    }
    uint32_t *list=(uint32_t *)(void *)(ram+0x100000u);
    memset(list,0,96u);
    list[0]=1u|0u<<16;list[1]=0x0c200000u;list[2]=9u|0x20u<<8|1u<<24;list[3]=0x01000000u;
    list[4]=2u|0u<<16;list[5]=0x0c200100u;list[6]=12u|0x01u<<8|2u<<24;list[7]=0x02000000u;list[8]=0;
    /* The VMU's screen: a block write to A1's LCD is not a save. */
    list[9]=2u|0u<<16;list[10]=0x0c200180u;list[11]=12u|0x01u<<8|2u<<24;list[12]=0x04000000u;list[13]=0;
    list[14]=0x80000000u|1u|1u<<16;list[15]=0x0c200200u;list[16]=10u|(0x40u|0x02u)<<8|1u<<24;list[17]=0x02000000u;
    mdstar=0x0c100000u;
    R.shared.card.device.sd.ready=true;R.shared.card.device.sd.blocks=BLOCKS;
    R.shared.card.device.sd.high_capacity=true;
    R.shared.card.device.sd.bus.transfer_block=(bool (*)(void *,const uint8_t *,uint8_t *,size_t,bool,uint16_t *))1;
    e.opened=1u;e.manifest=&host_map;

    /* Session 1: slot 0, A+B+X+Y+Start; one transient write error on the
     * way is retried. */
    fail_once=5u;
    stage(&kui_wce_probe_seed,0u,"T13004N");
    session();
    static const struct retail_display_state display;
    if(!setjmp(rebooted)) {kui_wce_probe_terminal(&display,KUI_WCE_PROBE_MENU,1u,0x8c123456u,0x8c0fff00u);fail("no restart");}
    check(color_count==2u && colors[0]==PROBE_BLUE && colors[1]==PROBE_GREEN,"blue then green");
#if KUI_WCE_PROBE == 2
    check(WCE_PROBE_TIMING->end_ms==9000u && WCE_PROBE_TIMING->open==1u,"the ring's end and its open read");
#endif
    check(stream_stops==1u && writes>4u && cache_purges==1u,"cache written back, stream stopped, slot written");
    check(!fail_once && write_attempts==writes+1u,"a transient write error was retried once");
    uint32_t first_writes=writes;
    /* The dump's expected content, for the decode check. */
#if KUI_WCE_PROBE == 3
    /* The save keeps the low 3 MiB and the pool. */
    {
        uint8_t *kept=calloc(1u,0x01000000u);if(!kept) return 2;
        memcpy(kept,ram,KUI_WCE_MEASURE_LOW_PAGES*4096u);
        memcpy(kept+(POOL-0x8c000000u),ram+(POOL-0x8c000000u),KUI_WCE_MEASURE_BYTES);
        write_file(argv[5],kept,0x01000000u);free(kept);
        check(!(wtcsr&0x80u),"the watchdog is off before the save");
        check(pad_script==5u && maple_frames==4u*4u+2u,"only port B's Start, let go of and pressed, ends the page");
    }
#else
    write_file(argv[5],ram,0x01000000u);
#endif
    /* Session 2: slot 1; the reader's writes fail: red, slot stays CLAIMED. */
    RESET_COUNTERS();color_count=0u;PADS();fail_writes=true;
    stage(&kui_wce_probe_seed,1u,"T42101N");
    session();
    if(!setjmp(rebooted)) {kui_wce_probe_terminal(&display,KUI_WCE_PROBE_FAULT,7u,0u,0u);fail("no restart");}
    check(color_count==2u && colors[1]==PROBE_RED,"red on a failed write");
    fail_writes=false;
    /* A seed that is not exactly what the stage installed writes nothing:
     * a changed LBA, another version, a run past the partition, or runs that
     * do not cover one slot's terminal area (the last two re-sealed). */
    const struct kui_wce_probe_seed saved=kui_wce_probe_seed;
    static const struct host_manifest small_map={BLOCKS_FOR_MAP,0u,1024u};
    for(volatile unsigned damage=0;damage<4u;damage++) {
        kui_wce_probe_seed=saved;color_count=0u;PADS();writes=0u;e.manifest=&host_map;
        if(damage==0u) kui_wce_probe_seed.runs[0].lba^=1u;
        if(damage==1u) kui_wce_probe_seed.version=2u;
        if(damage==2u) e.manifest=&small_map;
        if(damage==3u) {
            kui_wce_probe_seed.runs[0].sectors-=1u;
            kui_wce_probe_seed.crc32=kui_wce_probe_crc32(0u,&kui_wce_probe_seed,offsetof(struct kui_wce_probe_seed,crc32));
        }
        if(!setjmp(rebooted)) {kui_wce_probe_terminal(&display,KUI_WCE_PROBE_MENU,1u,0u,0u);fail("no restart");}
        check(color_count==1u && colors[0]==PROBE_YELLOW && !writes,"a damaged seed: yellow, nothing written");
    }
    e.manifest=&host_map;
    /* No seed (no data file at launch): yellow, no write at all. */
    memset(&kui_wce_probe_seed,0,sizeof(kui_wce_probe_seed));color_count=0u;PADS();writes=0u;
    if(!setjmp(rebooted)) {kui_wce_probe_terminal(&display,KUI_WCE_PROBE_MENU,1u,0u,0u);fail("no restart");}
    check(color_count==1u && colors[0]==PROBE_YELLOW && !writes,"yellow, nothing written");
    /* Session 3 claims slot 2: a COMPLETE and a CLAIMED slot are both skipped. */
    struct kui_wce_probe_seed third;
    stage(&third,2u,"T9504M");
    /* Power off between the CLAIMED header and the stage report: slot 3 is
     * used with no report, and the next launch claims slot 4. */
    interrupt_claim=true;stage(&third,3u,"T40301N");interrupt_claim=false;
    stage(&third,4u,"T12509N");
    /* Session 6: slot 5 ends in a reader fault (a refused request), named as
     * the probe's report_fault macro names it: by its message's length. */
    RESET_COUNTERS();color_count=0u;PADS();writes=0u;
    stage(&kui_wce_probe_seed,5u,"T40601N");
    session();
    if(!setjmp(rebooted)) {kui_wce_probe_terminal(&display,KUI_WCE_PROBE_FAULT,KUI_GD_REQUEST,
        (uint32_t)sizeof("GD REQUEST REJECTED"),0u);fail("no restart");}
    check(color_count==2u && colors[1]==PROBE_GREEN,"a fault's dump completes");
    /* Session 7: slot 6; the card fails part-way through the pages: red,
     * and the slot keeps its report and the pages written so far. */
    RESET_COUNTERS();color_count=0u;PADS();writes=0u;fail_after=6u;
    stage(&kui_wce_probe_seed,6u,"T44102N");
    session();
    if(!setjmp(rebooted)) {kui_wce_probe_terminal(&display,KUI_WCE_PROBE_MENU,1u,0u,0u);fail("no restart");}
    check(color_count==2u && colors[1]==PROBE_RED && writes==6u,"red after a mid-dump failure");
    fail_after=0u;
#if KUI_WCE_PROBE == 2
    /* The ring keeps the latest 190 of 256 reads, the newest at current;
     * argv[7] receives it for the decoder. Read 247 asks for 70000 sectors. */
    {
        struct kui_wce_probe_timing *t=WCE_PROBE_TIMING;
        probe_timing_on=0u;mmucr=0x105u;
        for(unsigned i=0;i<250u;i++) {
            set_ms(20000u+i);R.shared.service.token=1000u+i;R.shared.service.pending=1u;
            R.shared.service.lba=i;R.shared.service.count=i==247u?70000u:1u;
            R.shared.service.status=KUI_GD_PROCESSING;
            probe_time_begin(KUI_GD_PIOREAD);
            R.shared.service.pending=0u;R.shared.service.status=KUI_GD_COMPLETED;timed_call(KUI_GD_CHECK,1u);
            check((t->ring[t->current].flags&(KUI_WCE_PROBE_TIME_ENDED|KUI_WCE_PROBE_TIME_FAILED))==
                  KUI_WCE_PROBE_TIME_ENDED,"a completed read");
        }
        check(t->count==250u && t->current==(250u-1u)%KUI_WCE_PROBE_TIMING_REQUESTS && !t->open,"ring count");
        check(t->ring[247u%KUI_WCE_PROBE_TIMING_REQUESTS].sectors==UINT16_MAX,"sectors saturate");
        check(t->ring[t->current].lba==249u &&
              t->ring[(t->current+1u)%KUI_WCE_PROBE_TIMING_REQUESTS].lba==250u-KUI_WCE_PROBE_TIMING_REQUESTS,
              "newest at current, oldest after it");
        /* A request that begins before the last one's end replaces it. */
        R.shared.service.token=7u;R.shared.service.pending=1u;probe_time_begin(KUI_GD_PIOREAD);
        uint32_t was=t->current;
        R.shared.service.token=8u;probe_time_begin(KUI_GD_PIOREAD);
        check((t->ring[was].flags&KUI_WCE_PROBE_TIME_REPLACED) && t->open && t->current!=was,"a replaced request");
        R.shared.service.token=9u;timed_call(KUI_GD_CHECK,1u);
        check(!t->open && (t->ring[t->current].flags&KUI_WCE_PROBE_TIME_REPLACED),"another token ends it");
        /* An aborted read failed; the call total carries past 32 bits. */
        R.shared.service.pending=1u;R.shared.service.status=KUI_GD_PROCESSING;probe_time_begin(KUI_GD_PIOREAD);
        R.shared.service.pending=0u;R.shared.service.status=KUI_GD_FAILED;timed_call(KUI_GD_ABORT,1u);
        check((t->ring[t->current].flags&KUI_WCE_PROBE_TIME_FAILED) && !t->open,"an aborted read failed");
        t->call_ticks=UINT32_MAX-5u;timed_call(KUI_GD_CHECK,10u);
        check(t->call_ticks==4u && t->call_wraps==1u,"the call total carries");
        /* Calls while one read is open saturate at 65535. */
        R.shared.service.pending=1u;R.shared.service.token=10u;R.shared.service.status=KUI_GD_PROCESSING;
        probe_time_begin(KUI_GD_PIOREAD);
        for(unsigned i=0;i<70000u;i++) timed_call(KUI_GD_CHECK,1u);
        check(t->ring[t->current].calls==UINT16_MAX && t->open,"calls saturate");
        R.shared.service.pending=0u;R.shared.service.status=KUI_GD_COMPLETED;timed_call(KUI_GD_CHECK,1u);
        /* CE's INIT or RESET ends a read: reset() clears pending, keeps the
         * token and leaves status NOT_FOUND. It did not complete. */
        R.shared.service.pending=1u;R.shared.service.token=11u;R.shared.service.status=KUI_GD_PROCESSING;
        probe_time_begin(KUI_GD_PIOREAD);
        R.shared.service.pending=0u;R.shared.service.status=KUI_GD_NOT_FOUND;timed_call(KUI_GD_INIT,1u);
        check((t->ring[t->current].flags&(KUI_WCE_PROBE_TIME_ENDED|KUI_WCE_PROBE_TIME_FAILED|KUI_WCE_PROBE_TIME_REPLACED))==
              (KUI_WCE_PROBE_TIME_ENDED|KUI_WCE_PROBE_TIME_FAILED),"a read ended by a reset failed");
        /* The interrupt total carries too, on its own. */
        t->irq_ticks=UINT32_MAX-5u;timed_irq(10u);
        check(t->irq_ticks==4u && t->irq_wraps==1u && t->call_wraps==1u,"the interrupt total carries");
        /* A read longer than 65535 ms by CE's count. */
        set_ms(100000u);R.shared.service.pending=1u;R.shared.service.token=12u;
        R.shared.service.status=KUI_GD_PROCESSING;probe_time_begin(KUI_GD_PIOREAD);
        set_ms(170000u);R.shared.service.pending=0u;R.shared.service.status=KUI_GD_COMPLETED;
        timed_call(KUI_GD_CHECK,1u);
        check(t->ring[t->current].latency_ms==UINT16_MAX && t->count==256u && !t->open,"latency saturates");
        t->end_ms=170500u;
        if(argc>7) write_file(argv[7],t,sizeof(*t));
    }
#endif
    /* The claim's refusals on the filled file. */
    {
        static uint8_t work[512];
        static struct kui_wce_probe_layout layout;
        struct kui_wce_probe_volume v={0u,BLOCKS,card_read,NULL};
        struct kui_wce_probe_claim c;
        check(kui_wce_probe_fat_find(&v,&layout,work)==KUI_WCE_PROBE_FAT_OK,"lookup");
        check(kui_wce_probe_claim_find(&v,&layout,work,&c)==KUI_WCE_PROBE_CLAIM_FULL,"every slot used: FULL");
        uint8_t *head=disk+(size_t)kui_wce_probe_lba(&layout,0u)*512u;
        head[0]^=1u;
        check(kui_wce_probe_claim_find(&v,&layout,work,&c)==KUI_WCE_PROBE_CLAIM_NOT_FILE,"bad file header: NOT_FILE");
        head[0]^=1u;
        uint8_t *slot3=disk+(size_t)kui_wce_probe_lba(&layout,2048u+3u*KUI_WCE_PROBE_SLOT_SECTORS)*512u;
        uint8_t keep[64];memcpy(keep,slot3,64u);
        slot3[60]^=1u;
        check(kui_wce_probe_claim_find(&v,&layout,work,&c)==KUI_WCE_PROBE_CLAIM_SLOT_HEADER,"damaged slot header");
        /* An EMPTY header over written sectors (slot 3's report area is
         * blank, so use slot 6's, which holds a report and pages). */
        memcpy(slot3,keep,64u);
        uint8_t *slot6=disk+(size_t)kui_wce_probe_lba(&layout,2048u+6u*KUI_WCE_PROBE_SLOT_SECTORS)*512u;
        struct kui_wce_probe_slot empty;
        kui_wce_probe_slot_header(&empty,6u,KUI_WCE_PROBE_EMPTY,0u,0u,((const struct kui_wce_probe_file *)(const void *)head)->file_id);
        uint8_t keep6[64];memcpy(keep6,slot6,64u);memcpy(slot6,&empty,sizeof(empty));
        check(kui_wce_probe_claim_find(&v,&layout,work,&c)==KUI_WCE_PROBE_CLAIM_NOT_BLANK,"EMPTY over written sectors: NOT_BLANK");
        memcpy(slot6,keep6,64u);
        check(kui_wce_probe_claim_find(&v,&layout,work,&c)==KUI_WCE_PROBE_CLAIM_FULL,"restored");
    }

    /* Copy the file out for the decoder. */
    check(f_mount(&fs,"0:",1)==FR_OK,"mount");
    check(f_open(&out,"0:/KUI/WCEDATA/WCEDATA.BIN",FA_READ)==FR_OK,"reopen");
    FILE *copy=fopen(argv[4],"wb");if(!copy) fail("out data");
    while(f_read(&out,chunk,sizeof(chunk),&done)==FR_OK && done) check(fwrite(chunk,1,done,copy)==done,"out write");
    fclose(copy);f_close(&out);
    FILE *summary=fopen(argv[6],"w");if(!summary) fail("json");
#if KUI_WCE_PROBE == 1
    const struct kui_wce_probe_counters *counted=&probe;
#elif KUI_WCE_PROBE == 3
    kui_wce_probe_seed.reserved=POOL;probe_measure_on=WCE_PROBE_MEASURE;
    const struct kui_wce_probe_counters *counted=&probe_measure_on->counters;
#else
    const struct kui_wce_probe_counters *counted=&WCE_PROBE_TIMING->counters;
#endif
    fprintf(summary,"{\"calls\":%u,\"audio\":%u,\"maple_samples\":%u,\"first_writes\":%u,\"pages\":%u}\n",
        (unsigned)counted->calls,(unsigned)counted->audio_count,(unsigned)counted->maple_samples,first_writes,0u);
    fclose(summary);
    printf("PASS WinCE data probe end to end (%s, %u fragments): stage claim, reader session and "
        "end-of-game dump stayed inside their slots; red, yellow and full-slot paths\n",argv[1],fragment);
    free(disk);free(ram);
    return 0;
}
