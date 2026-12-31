/* SPDX-License-Identifier: GPL-3.0-only */
/* The Windows CE data probe, stage side (include/kui/wce_probe.h). Included
 * by retail_stage.c only in the probe build (KUI_WCE_PROBE), which installs
 * as a test ce-boot.kui.
 *
 * Before Windows CE starts: find 0:/KUI/WCEDATA/WCEDATA.BIN, claim its first
 * EMPTY slot (src/core/wce_probe_fat.c), write the stage report and the
 * CLAIMED header into it, and, after the reader's init, hand the slot's card
 * runs to the reader through its seed entry word. Every write goes into the
 * claimed slot: its header, read back as this file's EMPTY header for that
 * slot, and runs whose first sectors were read back blank. Any failure leaves
 * the launch unchanged, with no probe armed.
 * KUI_WCE_PROBE_ZERO (default on) also clears the RAM the launcher left from
 * the end of the loaded kernel up to this stage's prefix, and from this
 * stage's BSS up to its stack reservation, so in those ranges the end-of-game
 * dump holds only what Windows CE and the game wrote. */
#include "kui/wce_probe.h"
#include "../core/wce_probe_fat.c"
#include "../dreamcast/sci_sd_storage.c"
__asm__(".global __kui_wce_probe_stage\n.set __kui_wce_probe_stage,1\n");

#ifndef KUI_WCE_PROBE_ZERO
#define KUI_WCE_PROBE_ZERO 1
#endif
#define WCE_PROBE_ZERO_CEILING 0x8ce00000u /* this stage's prefix and image follow */
/* The stage's BSS end (retail_stage_ce.ld); its 64 KiB stack reservation
 * starts at KUI_RETAIL_STAGE_MEMORY_END. */
extern const uint8_t probe_stage_bss_end[] __asm__("__retail_stage_bss_end");

static struct kui_wce_probe_seed probe_seed;
static bool probe_armed;
static uint8_t probe_sector[512] __attribute__((aligned(4)));
static struct kui_wce_probe_layout probe_layout;
static struct kui_wce_probe_claim probe_claim;
static union {
    struct kui_wce_probe_stage report;
    uint8_t bytes[KUI_WCE_PROBE_STAGE_SECTORS*KUI_WCE_PROBE_SECTOR];
} probe_stage __attribute__((aligned(4)));
/* Recorded by ce_load. */
static uint32_t probe_body,probe_body_bytes,probe_prefix,probe_prefix_bytes;

static uint32_t probe_word(const uint8_t *p) {
    return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
/* The AICA clock, in seconds, read only as K-UI's other masked readers do
 * (src/core/smash_phase_clock.c): with no G2 FIFO entry queued and no G2
 * DMA channel armed or running. Otherwise 0: unknown. */
static uint32_t probe_rtc(void) {
    if(*(volatile const uint32_t *)(uintptr_t)0xa05f688cu&0x31u) return 0u;
    for(unsigned i=0;i<4u;i++) {
        uint32_t base=0xa05f7800u+32u*i;
        if((*(volatile const uint32_t *)(uintptr_t)(base+20u)|
            *(volatile const uint32_t *)(uintptr_t)(base+24u))&1u) return 0u;
    }
    volatile const uint32_t *rtc=(volatile const uint32_t *)(uintptr_t)0xa0710000u;
    uint32_t high=rtc[0]&0xffffu,low=rtc[1]&0xffffu;
    return high==(rtc[0]&0xffffu)?high<<16|low:0u;
}
static int probe_read(void *context,uint32_t lba,uint8_t out[512]) {
    (void)context;
    if(kui_retail_storage_acquire(&card)!=KUI_LOADER_SD_OK) return -1;
    enum kui_loader_sd_result read=kui_retail_storage_read_run(&card,lba,1u,out);
    enum kui_loader_sd_result stop=kui_retail_storage_stop(&card);
    kui_retail_storage_release(&card);
    return read==KUI_LOADER_SD_OK && stop==KUI_LOADER_SD_OK?0:-1;
}
static int probe_write(uint32_t lba,uint32_t count,const uint8_t *data) {
    if(lba<manifest.partition_start || lba>=manifest.partition_end ||
       count>manifest.partition_end-lba) return -1;
    if(kui_retail_storage_acquire(&card)!=KUI_LOADER_SD_OK) return -1;
    /* The stage's block path is read-only: write through the byte path. */
    struct kui_loader_sd sd=card.device.sd;
    sd.bus.transfer_block=NULL;
    enum kui_loader_sd_result result=kui_sci_sd_write(&sd,lba,count,data);
    /* A failed write must not stop a launch the installed module would boot:
     * keep the card while it still answers CMD13 (status). A write-error
     * token leaves its cause for the first CMD13, which reads and clears it,
     * so a second CMD13 decides. */
    if(result!=KUI_LOADER_SD_OK) {
        sd.ready=true;
        if(kui_sci_sd_sync(&sd)!=KUI_LOADER_SD_OK) {sd.ready=true;(void)kui_sci_sd_sync(&sd);}
    }
    card.device.sd.ready=sd.ready;
    card.device.sd.last_command=sd.last_command;card.device.sd.last_response=sd.last_response;
    kui_retail_storage_release(&card);
    return result==KUI_LOADER_SD_OK?0:-1;
}

/* "WCE DATA ..." on the launch screen says what the probe found. */
static void probe_stage_prepare(const uint8_t *ip) {
    probe_armed=false;
    memset(&probe_seed,0,sizeof(probe_seed));
    if(manifest.storage_transport!=KUI_STORAGE_SCI) {retail_display_line("WCE DATA OFF NOT SCI");return;}
    const struct kui_wce_probe_volume volume={manifest.partition_start,manifest.partition_end,probe_read,NULL};
    enum kui_wce_probe_fat_result found=kui_wce_probe_fat_find(&volume,&probe_layout,probe_sector);
    if(found!=KUI_WCE_PROBE_FAT_OK) {
        retail_display_hex(found==KUI_WCE_PROBE_FAT_MISSING?"WCE DATA OFF NO DATA FILE":
            "WCE DATA OFF FILE LOOKUP",(uint32_t)found);
        return;
    }
    enum kui_wce_probe_claim_result claimed=kui_wce_probe_claim_find(&volume,&probe_layout,probe_sector,&probe_claim);
    if(claimed!=KUI_WCE_PROBE_CLAIM_OK) {
        retail_display_hex(claimed==KUI_WCE_PROBE_CLAIM_FULL?"WCE DATA OFF ALL SLOTS USED":
            "WCE DATA OFF SLOT CHECK",(uint32_t)claimed);
        return;
    }
    const struct kui_wce_probe_claim *c=&probe_claim;
    /* Stage report. */
    struct kui_wce_probe_stage *r=&probe_stage.report;
    memset(&probe_stage,0,sizeof(probe_stage));
    memcpy(r->magic,"KUIWCEST",8u);
    r->version=KUI_WCE_PROBE_VERSION;r->bytes=sizeof(*r);
    memcpy(r->build,KUI_BUILD_ID,sizeof(KUI_BUILD_ID)<sizeof(r->build)?sizeof(KUI_BUILD_ID):sizeof(r->build));
    r->rtc=probe_rtc();r->transport=manifest.storage_transport;
    r->card_high_capacity=card.device.sd.high_capacity;r->card_blocks=(uint32_t)card.device.sd.blocks;
    r->partition_start=manifest.partition_start;r->partition_end=manifest.partition_end;
    r->track_count=manifest.track_count;r->extent_count=manifest.extent_count;
    r->map_slots=KUI_RETAIL_ASYNC_SLOTS;r->kernel_bytes=exec_bytes;r->kernel_crc32=boot_crc;
    r->kernel_head_crc32=kui_retail_crc32(0,ce_prefix,sizeof(ce_prefix));
    const uint8_t *body=(const uint8_t *)(uintptr_t)probe_body;
    uint32_t header=probe_body_bytes>=0x48u?probe_word(body+0x44u):0u;
    if(probe_body_bytes>=0x48u && probe_word(body+0x40u)==0x43454345u && !(header&3u) &&
       header>=probe_body && header-probe_body<=probe_body_bytes-84u) {
        const uint8_t *h=(const uint8_t *)(uintptr_t)header;
        r->rom_header=header;r->rom_header_method=1u;
        r->ram_start=probe_word(h+20u);r->ram_free=probe_word(h+24u);r->ram_end=probe_word(h+28u);
        memcpy(r->rom_header_bytes,h,sizeof(r->rom_header_bytes));
    }
    r->file_runs=probe_layout.run_count;r->slot=c->slot;r->slot_runs=c->run_count;r->sequence=c->used+1u;
    r->flags=(manifest.reader!=KUI_RETAIL_READER_STANDARD?1u:0u)|(KUI_WCE_PROBE==2?2u:0u)|(KUI_WCE_PROBE==3?8u:0u);
#if KUI_RETAIL_CE_POOL_KIB
    /* The kernel as admitted, before the pool's word: its CRC and header
     * (found by structure, method 2, also where no ECEC pointer exists).
     * Bit 2: the pool was reserved below that RAM end. */
    if(ce_pool_reserved) {
        r->kernel_crc32=ce_pool_body_crc;
        r->rom_header=ce_pool.header;r->rom_header_method=2u;
        r->ram_start=ce_pool.ram_start;r->ram_free=ce_pool.ram_free;r->ram_end=ce_pool.ram_end;
        memcpy(r->rom_header_bytes,ce_pool_original,sizeof(r->rom_header_bytes));
        r->flags|=4u;
    }
#endif
#if KUI_WCE_SKIP
    /* Only this disc, kernel, placement and recording profile. Nothing
     * is installed here. The relay has to revalidate after bootstrap 2. */
    if(ce_pool_reserved && r->flags==13u && r->kernel_bytes==1320960u &&
       r->kernel_crc32==0x13182ebcu && r->kernel_head_crc32==0x2a362353u &&
       r->rom_header==0x8c15211cu && ce_pool.pool_begin==0x8cf90000u &&
       ce_pool.pool_end==0x8cfd0000u && probe_body==0x8c010000u &&
       ce_kernel[2]==0x8c155884u && probe_word(body+0x74c8u)==0x8c155800u &&
       !memcmp(ip+64,"T40207N   V1.000",16u))r->flags|=512u;
#endif
    memcpy(r->ip,ip,sizeof(r->ip));
#if KUI_WCE_PROBE_ZERO
    /* Nothing the launch still needs lives here: firmware, IP.BIN and the
     * resident are below the body (0x8c010000), the prefix copy and this stage
     * (BSS, then the stack reservation) above 0x8ce00000. */
    uint32_t zero_begin=(probe_body+probe_body_bytes+0xfffu)&~0xfffu;
    uint32_t zero_end=WCE_PROBE_ZERO_CEILING;
    if(probe_prefix_bytes && probe_prefix<zero_end && probe_prefix+probe_prefix_bytes>zero_begin)
        zero_end=probe_prefix&~0xfffu;
    if(probe_body>=KUI_RETAIL_EXEC_ADDRESS && zero_end>zero_begin) {r->zero_begin=zero_begin;r->zero_end=zero_end;}
    uint32_t high=((uint32_t)(uintptr_t)probe_stage_bss_end+0xfffu)&~0xfffu;
    if(high<KUI_RETAIL_STAGE_MEMORY_END) {r->zero_high_begin=high;r->zero_high_end=KUI_RETAIL_STAGE_MEMORY_END;}
#endif
    /* The CLAIMED header first: an interrupted claim leaves a used slot, which
     * later launches skip, never an EMPTY slot over written sectors. Then the
     * stage report. */
    struct kui_wce_probe_slot claimed_header;
    kui_wce_probe_slot_header(&claimed_header,c->slot,KUI_WCE_PROBE_CLAIMED,c->used+1u,r->rtc,c->file.file_id);
    memset(probe_sector,0,sizeof(probe_sector));memcpy(probe_sector,&claimed_header,sizeof(claimed_header));
    if(probe_write(c->header_lba,1u,probe_sector)) {retail_display_line("WCE DATA OFF SLOT WRITE");return;}
    const uint8_t *from=probe_stage.bytes;
    for(uint32_t i=0;i<c->stage_count;i++) {
        if(probe_write(c->stage_runs[i].lba,c->stage_runs[i].sectors,from)) {retail_display_line("WCE DATA OFF STAGE WRITE");return;}
        from+=c->stage_runs[i].sectors*KUI_WCE_PROBE_SECTOR;
    }
    kui_wce_probe_seed_build(c,r->rtc,r->flags,&probe_seed);
#if KUI_WCE_PROBE == 3
#if KUI_RETAIL_CE_POOL_KIB*1024 != 0x40000
#error "The measuring session fills a 256 KiB pool (KUI_CE_POOL_KIB=256)"
#endif
    /* Where the measuring record goes; 0 on a kernel that gave no pool. */
    if(ce_pool_reserved) {
        probe_seed.reserved=ce_pool.pool_begin;
        probe_seed.crc32=kui_wce_probe_crc32(0u,&probe_seed,offsetof(struct kui_wce_probe_seed,crc32));
    } else retail_display_line("WCE MEASURING OFF NO POOL");
#endif
#if KUI_WCE_PROBE_ZERO
    /* Word stores: the freestanding memset stores bytes (up to 14 MiB here).
     * Every bound is 4 KiB aligned. */
    const uint32_t ranges[2][2]={{r->zero_begin,r->zero_end},{r->zero_high_begin,r->zero_high_end}};
    for(unsigned k=0;k<2u;k++)
        for(uint32_t *w=(uint32_t *)(uintptr_t)ranges[k][0];(uintptr_t)w<ranges[k][1];w+=4) {
            w[0]=0u;w[1]=0u;w[2]=0u;w[3]=0u;
        }
#endif
    probe_armed=manifest.reader!=KUI_RETAIL_READER_STANDARD;
    retail_display_hex(probe_armed?"WCE DATA ON SLOT":"WCE DATA STAGE ONLY SLOT",c->slot);
}

/* After the resident's init: its seed entry word must name a seed in its
 * BSS (past the image bytes the relay checks again, below its stack). */
static void probe_stage_install(size_t resident_bytes_copied) {
    if(!probe_armed || resident_blob!=__retail_resident_scia_blob_start) return;
    uint32_t at=*(volatile const uint32_t *)(uintptr_t)KUI_RETAIL_CE_PROBE_SEED_ENTRY;
    if((at&3u) || at<KUI_RETAIL_RESIDENT_ADDRESS+resident_bytes_copied ||
       at+sizeof(probe_seed)>KUI_RETAIL_CE_ASYNC_LIMIT) {
        probe_armed=false;retail_display_hex("WCE DATA OFF RESIDENT SEED",at);return;
    }
    memcpy((void *)(uintptr_t)at,&probe_seed,sizeof(probe_seed));
}

#if KUI_WCE_SKIP
static void relay_stopped(const char *,uint32_t) __attribute__((noreturn));
extern const uint8_t qsk_start[] __asm__("__qsk_start");
extern const uint8_t qsk_end[] __asm__("__qsk_end");
_Static_assert(offsetof(struct kui_wce_measure,counters)+sizeof(struct kui_wce_probe_counters)<=704u,
    "QSK1 counters overlap");
_Static_assert(KUI_WCE_MEASURE_FAST_TABLES==3072u &&
    offsetof(struct kui_wce_measure,loss)==0x31000u && sizeof(struct kui_wce_measure_loss)==12u &&
    KUI_WCE_MEASURE_LOSSES==3072u &&
    offsetof(struct kui_wce_measure,requests)==56u && offsetof(struct kui_wce_measure,current)==60u &&
    offsetof(struct kui_wce_measure,request)==0x3a000u && sizeof(struct kui_wce_measure_request)==32u &&
    offsetof(struct kui_wce_measure_request,lba)==8u && KUI_WCE_MEASURE_REQUESTS==768u,
    "QSK1 D9 offsets changed");
#if !KUI_WCE_QWT3
#error QVA10 needs the private QWT3 region
#endif
#include "qva10_words.h"
static void __attribute__((noinline)) qsk_install(void) {
    /* The relay has verified the original entry, complete boot CRC, empty
     * reservation and unmodified reader. D-cache is disabled. Publish the
     * QSK1 marker last and use the existing P2 cache invalidation on return. */
    if(!probe_armed || probe_seed.flags!=525u || probe_seed.reserved!=0x8cf90000u ||
       manifest.storage_transport!=KUI_STORAGE_SCI || !ce_pool_reserved ||
       resident_blob!=__retail_resident_scia_blob_start ||
       probe_seed.crc32!=kui_wce_probe_crc32(0,&probe_seed,offsetof(struct kui_wce_probe_seed,crc32)))return;
    size_t len=(uintptr_t)qsk_end-(uintptr_t)qsk_start;
    if(len<8u || len>2048u || (len&1u) || ce_pool.pool_begin!=0x8cf90000u ||
       ce_pool.pool_end!=0x8cfd0000u || *(volatile const uint32_t *)0x8c152138u!=0x8cf90000u ||
       *(volatile const uint32_t *)0x8c0174c8u!=0x8c155800u ||
       *(volatile const uint32_t *)0x8c011914u!=0x8c02cc40u ||
       kui_retail_crc32(0,(const void *)0x8c016250u,180u)!=0x9454aabbu ||
       kui_retail_crc32(0,(const void *)0x8c01734cu,902u)!=0xb6e1e266u ||
       kui_retail_crc32(0,(const void *)0x8c01a974u,108u)!=0xa2388097u)return;
    uint8_t *dst=(void *)0x8cf90400u;
    memcpy(dst,qsk_start,len);
    if(memcmp(dst,qsk_start,len))relay_stopped("SNO SKIP COPY FAILED",len);
#if KUI_WCE_QWT3
    extern const uint8_t qwt_start[] __asm__("__qwt_start");
    extern const uint8_t qwt_end[] __asm__("__qwt_end");
    size_t n=(uintptr_t)qwt_end-(uintptr_t)qwt_start;
    if(n<8u || n>3072u || (n&1u))relay_stopped("QWT3 LENGTH",n);
    uint8_t *t=(void *)0x8cfc1c00u;
    memcpy(t,qwt_start,n);
    if(memcmp(t,qwt_start,n))relay_stopped("QWT3 COPY FAILED",n);
    uint8_t *words=(void *)0x8cfc8800u;
    memcpy(words,qva10_words,sizeof qva10_words);
    if(memcmp(words,qva10_words,sizeof qva10_words))
        relay_stopped("QVA10 DATA FAILED",sizeof qva10_words);
    volatile uint32_t *book=(void *)0x8cfc2800u;
    *book=0x33545751u;
    if(*book!=0x33545751u)relay_stopped("QWT3 MARK FAILED",*book);
#endif
    volatile uint32_t *marker=(void *)0x8cf902c0u;
    *marker=0x314b5351u;
    if(*marker!=0x314b5351u)relay_stopped("SNO SKIP MARK FAILED",*marker);
#if KUI_WCE_QWT3
    retail_display_line("SNO CPU QVA10 ARMED");
#else
    retail_display_line("SNO SKIP QSK1 ARMED");
#endif
}
#endif
