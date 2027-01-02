/* SPDX-License-Identifier: GPL-3.0-only */
/* The saved report of the Windows CE CD music modules, the cold stage's half
 * (src/loader/armada_ce_report_stage.inc) on cards FatFs formats, with the
 * real sector write (sci_sd_storage.c) on the byte-level card model. The
 * stage's globals and its storage calls are supplied here. */
#include "ff.h"
#include "diskio.h"
#include <stdlib.h>
#include "kui/retail_image.h"
#include "kui/storage.h"
#include "retail_storage.h"
#include "sd_spi_card_model.h"
#include "kui/armada_ce_stream_report.h"

#define BLOCKS (96u*1024u*1024u/512u)
#define SLOTS 5u
#define FILE_SECTORS (1u+3u*SLOTS)
#define PATH "0:/KUI/SURVEY/STREAM.TXT"
static uint8_t *disk,*before;
static uint32_t part_first,part_end;
static struct kui_retail_manifest manifest,armada_stream_manifest;
static struct kui_retail_storage card;
static uint32_t boot_crc,exec_bytes;
static bool report_wrote;
static bool owned,open_read,unhealthy;static unsigned reads,fail_read_at,busy_at,acquires;
static uint32_t gap[16];           /* the bytes the seed goes to */
/* The one store through P2 this text makes, brought to the test's own memory. */
#undef KUI_CE_REPORT_SEED_P2
#define KUI_CE_REPORT_SEED_P2 ((uintptr_t)gap)

static bool block_path(void *c,const uint8_t *t,uint8_t *r,size_t n,bool s,uint16_t *crc) {
    (void)c;(void)t;(void)r;(void)n;(void)s;(void)crc;assert(!"the stage's block path only reads");return false;
}
enum kui_loader_sd_result kui_retail_storage_acquire(struct kui_retail_storage *s) {
    assert(s==&card && !owned);
    if(++acquires==busy_at) return KUI_LOADER_SD_TIMEOUT;
    owned=true;return KUI_LOADER_SD_OK;
}
enum kui_loader_sd_result kui_retail_storage_read_run(struct kui_retail_storage *s,uint32_t lba,uint32_t n,uint8_t out[512]) {
    assert(s==&card && owned && !open_read && n==1u && lba>=part_first && lba<part_end);
    if(!card.device.sd.ready) return KUI_LOADER_SD_NOT_READY;
    open_read=true;
    if(++reads==fail_read_at) return KUI_LOADER_SD_TIMEOUT;
    memcpy(out,disk+(size_t)lba*512u,512u);return KUI_LOADER_SD_OK;
}
enum kui_loader_sd_result kui_retail_storage_stop(struct kui_retail_storage *s) {assert(s==&card && owned);open_read=false;return KUI_LOADER_SD_OK;}
void kui_retail_storage_release(struct kui_retail_storage *s) {assert(s==&card && owned && !open_read);owned=false;}
bool kui_sci_sd_healthy(void) {return !unhealthy;}
static char shown[3][80];static unsigned lines;
void retail_display_line(const char *text) {assert(lines<3u);snprintf(shown[lines++],80u,"%s",text);}

#define KUI_ARMADA_CE_STREAM_REPORT 1
#include "../src/loader/armada_ce_report_stage.inc"

DSTATUS disk_initialize(BYTE d) {return d || !disk?STA_NOINIT:0;}
DSTATUS disk_status(BYTE d) {return disk_initialize(d);}
DRESULT disk_read(BYTE d,BYTE *o,LBA_t s,UINT n) {if(d || s>=BLOCKS || n>BLOCKS-s) return RES_PARERR;memcpy(o,disk+(size_t)s*512u,(size_t)n*512u);return RES_OK;}
DRESULT disk_write(BYTE d,const BYTE *i,LBA_t s,UINT n) {if(d || s>=BLOCKS || n>BLOCKS-s) return RES_PARERR;memcpy(disk+(size_t)s*512u,i,(size_t)n*512u);return RES_OK;}
DRESULT disk_ioctl(BYTE d,BYTE op,void *o) {
    if(d) return RES_NOTRDY;
    switch(op) {
    case CTRL_SYNC:return RES_OK;
    case GET_SECTOR_COUNT:*(LBA_t *)o=BLOCKS;return RES_OK;
    case GET_SECTOR_SIZE:*(WORD *)o=512;return RES_OK;
    case GET_BLOCK_SIZE:*(DWORD *)o=1;return RES_OK;
    default:return RES_PARERR;
    }
}
DWORD get_fattime(void) {return ((2026u-1980u)<<25)|(12u<<21)|(29u<<16);}
static const struct kui_toy_survey_file survey={{0xce,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15},SLOTS};
static uint8_t blank[FILE_SECTORS*512u];static uint32_t place[FILE_SECTORS];
static void card_make(bool exfat,bool partitioned,bool with_file) {
    static FATFS fs;static BYTE work[65536];FIL file;UINT done;
    memset(disk,0,(size_t)BLOCKS*512u);
    MKFS_PARM p={.fmt=(BYTE)((exfat?FM_EXFAT:FM_FAT32)|(partitioned?0:FM_SFD)),.n_fat=2,.align=1,.n_root=512,.au_size=exfat?4096u:512u};
    assert(f_mkfs("0:",&p,work,sizeof(work))==FR_OK);
    part_first=0u;part_end=BLOCKS;
    if(partitioned) {part_first=le32(disk+454u);part_end=part_first+le32(disk+458u);assert(part_first && part_end<=BLOCKS);}
    assert(f_mount(&fs,"0:",1)==FR_OK && f_mkdir("0:/KUI")==FR_OK && f_mkdir("0:/KUI/SURVEY")==FR_OK);
    kui_toy_survey_file_sector(&survey,blank);
    for(uint32_t s=0;s<SLOTS;s++) for(uint32_t q=0;q<3u;q++) kui_toy_survey_blank_sector(&survey,s,q,blank+512u*kui_toy_survey_sector(s,q));
    if(with_file) assert(f_open(&file,PATH,FA_WRITE|FA_CREATE_ALWAYS)==FR_OK && f_write(&file,blank,sizeof(blank),&done)==FR_OK &&
        done==sizeof(blank) && f_close(&file)==FR_OK);
    assert(f_mount(NULL,"0:",0)==FR_OK);
    for(uint32_t s=0;with_file && s<FILE_SECTORS;s++) {
        place[s]=0;
        for(uint32_t l=0;l<BLOCKS && !place[s];l++) if(!memcmp(disk+(size_t)l*512u,blank+512u*s,512u)) place[s]=l;
        assert(place[s]);
    }
}
static struct kui_ce_report_seed launch(void) {
    memcpy(before,disk,(size_t)BLOCKS*512u);
    memset(&sd,0,sizeof(sd));sd.disk=disk;sd.blocks=BLOCKS;sd.high_capacity=true;sd.crc_on=true;
    memset(&manifest,0,sizeof(manifest));
    manifest.card_sectors=BLOCKS;manifest.partition_start=part_first;manifest.partition_end=part_end;
    manifest.reader=1u;manifest.storage_transport=KUI_STORAGE_SCI;manifest.flags=4u;manifest.session_lba=45150u;
    manifest.boot_lba=45200u;manifest.boot_crc32=0x49755325u;
    memcpy(manifest.title,"EXAMPLE CE GAME",15u);memcpy(manifest.product,"T-9714N",7u);memcpy(manifest.bootfile,"0WINCEOS.BIN",12u);
    memcpy(manifest.region,"U",1u);boot_crc=0x9abcdef0u;exec_bytes=4057056u;
    manifest.track_count=4u;
    for(unsigned i=0;i<4u;i++) manifest.slots[i].track=(struct kui_retail_track){i<2u?150u+1000u*i:45150u+1000u*i,
        i<2u?1150u+1000u*i:46150u+1000u*i,0u,(uint8_t)(i==2u),(uint8_t)(i==2u?4u:0u)};
    /* The complete map also has the audio tracks' places. */
    armada_stream_manifest=manifest;
    armada_stream_manifest.slots[1].track.extent_count=1u;armada_stream_manifest.slots[3].track.extent_count=1u;
    manifest.extent_count=1u;armada_stream_manifest.extent_count=2u;
    manifest.slots[4].extent=(struct kui_retail_extent){0u,BLOCKS-4096u,1024u};
    armada_stream_manifest.slots[4].extent=manifest.slots[4].extent;
    armada_stream_manifest.slots[5].extent=(struct kui_retail_extent){1024u,BLOCKS-2048u,1024u};
    memset(&card,0,sizeof(card));card.transport=KUI_STORAGE_SCI;
    card.device.sd.blocks=BLOCKS;card.device.sd.ready=card.device.sd.high_capacity=true;
    card.device.sd.bus=(struct kui_loader_sd_bus){NULL,NULL,NULL,sd_select,sd_transfer,sd_ticks,block_path};
    reads=acquires=lines=0;fail_read_at=busy_at=0;unhealthy=false;report_wrote=false;memset(shown,0,sizeof(shown));memset(gap,0xee,sizeof(gap));
    return (struct kui_ce_report_seed){0};
}
static struct kui_ce_report_seed run(void) {
    struct kui_ce_report_seed s;
    report_stage_prepare();
    assert(!owned && card.device.sd.bus.transfer_block==block_path);
    memcpy(&s,gap,sizeof(s));
    assert(s.magic[0]==KUI_CE_REPORT_MAGIC0 && s.magic[1]==KUI_CE_REPORT_MAGIC1 && s.crc32==kui_retail_crc32(0u,&s,60u));
    return s;
}
static uint32_t changed(void) {
    uint32_t n=0;for(uint32_t l=0;l<BLOCKS;l++) if(memcmp(disk+(size_t)l*512u,before+(size_t)l*512u,512u)) ++n;return n;
}
static void good(uint32_t slot) {
    char line[40];(void)launch();
    struct kui_ce_report_seed s=run();
    snprintf(line,sizeof(line),"REPORT SAVES TO SLOT %03u",(unsigned)slot);
    if(s.state || strcmp(shown[0],line)) {fprintf(stderr,"FAIL state %u shown %s | %s\n",(unsigned)s.state,shown[0],shown[1]);exit(1);}
    assert(lines==1u && s.slot==slot && report_wrote && card.device.sd.ready && changed()==1u && sd.writes==1u &&
        sd.written[0]==place[kui_toy_survey_sector(slot,0u)]);
    for(unsigned i=0;i<2u;i++) assert(s.lba[i]==place[kui_toy_survey_sector(slot,1u+i)] &&
        s.blank_crc[i]==kui_retail_crc32(0u,disk+(size_t)s.lba[i]*512u,512u));
    assert(s.high_capacity==1u && s.blocks==BLOCKS && s.partition_start==part_first && s.partition_end==part_end);
    const char *r=(const char *)disk+(size_t)sd.written[0]*512u;char text[513];memcpy(text,r,512u);text[512]=0;
    assert(strstr(text," ==== LAUNCH ====\nSURVEY 83 BUILD " KUI_BUILD_ID "\nPRODUCT T-9714N\nTITLE EXAMPLE CE GAME\n"));
    assert(strstr(text,"BOOTCRC 49755325") && strstr(text,"EXECCRC 9ABCDEF0"));
    assert(strstr(text,"TRACKS 4 RAW 1 COOKED 0 AUDIO 3 HDAUDIO 1 MAPPED 2 OTHER 0 EXTENTS 1\n"));
}
/* No slot: the launch goes on, the card as it was but for `writes`. */
static void off(enum kui_ce_report_state why,uint32_t writes,bool still_ready) {
    struct kui_ce_report_seed s=run();
    if(s.state!=(uint32_t)why) {fprintf(stderr,"FAIL state %u, not %u (%s)\n",(unsigned)s.state,(unsigned)why,shown[1]);exit(1);}
    assert(!s.lba[0] && !s.lba[1] && lines==2u && changed()==writes && card.device.sd.ready==still_ready);
}
static uint8_t *at(uint32_t s) {return disk+(size_t)place[s]*512u;}
static void card_cases(bool exfat,bool partitioned) {
    card_make(exfat,partitioned,true);
    good(0u);good(1u);
    /* A slot with one part no longer blank is passed over. */
    at(kui_toy_survey_sector(2u,2u))[9]^=1u;good(3u);
    /* Reads that fail: at the lookup, at the file, at the read back. */
    unsigned all=reads;
    for(unsigned n=1;n<=all;n++) {
        (void)launch();fail_read_at=n;
        struct kui_ce_report_seed s=run();
        /* One unread sector of a used slot costs nothing; anywhere else the launch goes on without. */
        assert(card.device.sd.ready && changed()<=1u && (s.state || s.slot==4u));
        memcpy(disk,before,(size_t)BLOCKS*512u);
    }
    for(unsigned n=1;n<=all+1u;n++) {(void)launch();busy_at=n;(void)run();assert(changed()<=1u);memcpy(disk,before,(size_t)BLOCKS*512u);}
    /* The write refused, lost, and refused by a port that is no longer well. */
    (void)launch();sd.refuse_writes=1u;off(KUI_CE_REPORT_CARD,0u,true);assert(report_wrote);
    (void)launch();sd.lose_writes=1u;off(KUI_CE_REPORT_CARD,0u,true);
    (void)launch();unhealthy=true;off(KUI_CE_REPORT_CARD,1u,false);
    memcpy(disk,before,(size_t)BLOCKS*512u);
    /* The file inside the game's image, by either map. */
    for(unsigned m=0;m<2u;m++) for(unsigned q=0;q<3u;q++) {
        (void)launch();
        struct kui_retail_manifest *map=m?&armada_stream_manifest:&manifest;
        map->slots[map->track_count+map->extent_count-1u].extent=
            (struct kui_retail_extent){0u,place[kui_toy_survey_sector(4u,q)],1u};
        off(KUI_CE_REPORT_BAD_FILE,0u,true);assert(!sd.writes);
    }
    (void)launch();manifest.card_sectors=place[kui_toy_survey_sector(4u,0u)];off(KUI_CE_REPORT_BAD_FILE,0u,true);
    (void)launch();card.device.sd.ready=false;off(KUI_CE_REPORT_CARD,0u,false);
    (void)launch();manifest.storage_transport=0u;off(KUI_CE_REPORT_CARD,0u,true);
    good(4u);
    (void)launch();off(KUI_CE_REPORT_FULL,0u,true);assert(!strcmp(shown[1],"STREAM.TXT IS FULL"));
    at(0u)[3]^=1u;(void)launch();off(KUI_CE_REPORT_BAD_FILE,0u,true);
    card_make(exfat,partitioned,false);(void)launch();off(KUI_CE_REPORT_NO_FILE,0u,true);
    assert(!strcmp(shown[0],"NO REPORT FILE FOR THIS LAUNCH") && !strcmp(shown[1],"NO KUI/SURVEY/STREAM.TXT"));
}
int main(void) {
    disk=malloc((size_t)BLOCKS*512u);before=malloc((size_t)BLOCKS*512u);assert(disk && before);
    for(unsigned c=0;c<4u;c++) card_cases(c&1u,c&2u);
    puts("PASS WinCE CD music saved report: stage, FAT32 and exFAT, with and without a partition table (host model)");
    free(disk);free(before);return 0;
}
