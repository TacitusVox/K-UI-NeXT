/* SPDX-License-Identifier: GPL-3.0-only */
/* KUI_CE_REPORT_SAVE, the cold stage's half
 * (include/kui/armada_ce_stream_report.h): what toy_survey_stage.inc does
 * for the regular games' readers. Included by retail_stage.c only in that
 * build.
 *
 * Once the kernel is loaded and checked, and before the reader is installed:
 * look 0:/KUI/SURVEY/STREAM.TXT up (read-only), take its first slot whose
 * three sectors all read back blank, write the launch record into the first
 * and leave the other two to the controller as its seed. The one sector
 * written here was read back as that slot's blank part 0 a moment before,
 * lies in the partition and in no extent of the game's, and is read back
 * after the write. Any failure leaves the launch as it is without the file;
 * the seed then says why, for the report's page. */
#include "kui/armada_ce_stream_report.h"
#include "kui/toy_survey.h"
#include "sci_sd_bus.h"
#include "../core/toy_survey.c"
#include "../core/toy_survey_fat.c"
#include "../dreamcast/sci_sd_storage.c"
__asm__(".global __kui_ce_report_stage\n.set __kui_ce_report_stage,1\n");

static struct kui_wce_probe_layout report_layout;
static struct kui_toy_survey_claim report_claim;
static uint8_t report_work[KUI_TOY_SURVEY_SECTOR] __attribute__((aligned(32)));
static uint8_t report_text[KUI_TOY_SURVEY_SECTOR] __attribute__((aligned(32)));

static int report_read(void *context,uint32_t lba,uint8_t out[512]) {
    (void)context;
    if(kui_retail_storage_acquire(&card)!=KUI_LOADER_SD_OK) return -1;
    enum kui_loader_sd_result read=kui_retail_storage_read_run(&card,lba,1u,out);
    enum kui_loader_sd_result stop=kui_retail_storage_stop(&card);
    kui_retail_storage_release(&card);
    return read==KUI_LOADER_SD_OK && stop==KUI_LOADER_SD_OK?0:-1;
}
static bool report_outside(const struct kui_retail_manifest *map,uint32_t lba) {
    for(uint32_t j=0u;j<map->extent_count;j++) {
        const struct kui_retail_extent *e=&map->slots[map->track_count+j].extent;
        if(lba>=e->card_lba && lba-e->card_lba<e->blocks) return false;
    }
    return true;
}
/* Inside the partition and the card, and in no extent of the image: the
 * data tracks' and, in the complete map, the audio tracks'. */
static bool report_place(uint32_t lba) {
    return lba && lba>=manifest.partition_start && lba<manifest.partition_end &&
        lba<manifest.card_sectors && lba<card.device.sd.blocks &&
        report_outside(&manifest,lba) && report_outside(&armada_stream_manifest,lba);
}
/* One sector, by programmed bytes: the stage's block path only reads. */
static int report_write(uint32_t lba,const uint8_t *data) {
    if(!report_place(lba) || kui_retail_storage_acquire(&card)!=KUI_LOADER_SD_OK) return -1;
    struct kui_loader_sd *sd=&card.device.sd;
    bool (*block)(void *,const uint8_t *,uint8_t *,size_t,bool,uint16_t *)=sd->bus.transfer_block;
    sd->bus.transfer_block=NULL;
    report_wrote=true;
    enum kui_loader_sd_result result=kui_sci_sd_write(sd,lba,1u,data);
    /* A failed write leaves the card idle: a launch without the file must
     * still go on, so the card is kept while it answers its status. A write
     * error stays for the first status, which clears it. */
    if(result!=KUI_LOADER_SD_OK) {
        sd->ready=true;
        if(kui_sci_sd_sync(sd)!=KUI_LOADER_SD_OK) {sd->ready=true;(void)kui_sci_sd_sync(sd);}
    }
    if(!kui_sci_sd_healthy()) sd->ready=false;
    sd->bus.transfer_block=block;
    kui_retail_storage_release(&card);
    return result==KUI_LOADER_SD_OK && sd->ready?0:-1;
}
static void report_line(uint32_t slot) {
    char line[]="REPORT SAVES TO SLOT 000";
    const unsigned at=sizeof(line)-4u;
    line[at]=(char)('0'+slot/100u%10u);line[at+1u]=(char)('0'+slot/10u%10u);line[at+2u]=(char)('0'+slot%10u);
    retail_display_line(line);
}
static enum kui_ce_report_state report_look(void) {
    if(manifest.storage_transport!=KUI_STORAGE_SCI || !card.device.sd.ready ||
       manifest.partition_end>UINT32_MAX || manifest.partition_start>=manifest.partition_end)
        return KUI_CE_REPORT_CARD;
    const struct kui_wce_probe_volume volume={(uint32_t)manifest.partition_start,
        (uint32_t)manifest.partition_end,report_read,NULL};
    enum kui_wce_probe_fat_result found=kui_wce_probe_fat_find(&volume,&report_layout,report_work);
    if(found!=KUI_WCE_PROBE_FAT_OK)
        return found==KUI_WCE_PROBE_FAT_MISSING?KUI_CE_REPORT_NO_FILE:
            found==KUI_WCE_PROBE_FAT_IO?KUI_CE_REPORT_CARD:KUI_CE_REPORT_BAD_FILE;
    const struct kui_toy_survey_claim *c=&report_claim;
    enum kui_toy_survey_claim_result claimed=kui_toy_survey_claim_find(&volume,&report_layout,
        report_work,report_text,&report_claim);
    if(claimed!=KUI_TOY_SURVEY_CLAIM_OK)
        return claimed==KUI_TOY_SURVEY_CLAIM_FULL?KUI_CE_REPORT_FULL:
            claimed==KUI_TOY_SURVEY_CLAIM_IO?KUI_CE_REPORT_CARD:KUI_CE_REPORT_BAD_FILE;
    for(unsigned i=0u;i<KUI_TOY_SURVEY_PARTS;i++) if(!report_place(c->lba[i])) return KUI_CE_REPORT_BAD_FILE;

    struct kui_toy_survey_launch launch={.build=KUI_BUILD_ID,
        .title=manifest.title,.title_bytes=sizeof(manifest.title),
        .product=manifest.product,.product_bytes=sizeof(manifest.product),
        .bootfile=manifest.bootfile,.bootfile_bytes=sizeof(manifest.bootfile),
        .region=manifest.region,.region_bytes=sizeof(manifest.region),
        .ip_crc32=manifest.ip_crc32,.gdi_crc32=manifest.gdi_crc32,
        .boot_crc32=manifest.boot_crc32,.boot_bytes=manifest.boot_bytes,
        .exec_crc32=boot_crc,.exec_bytes=exec_bytes,
        .reader=manifest.reader,.transport=manifest.storage_transport,.flags=manifest.flags,
        .tracks=manifest.track_count,.extents=manifest.extent_count,
        .session_lba=manifest.session_lba,.boot_lba=manifest.boot_lba};
    for(uint32_t i=0u;i<manifest.track_count;i++) {
        const struct kui_retail_track *track=&manifest.slots[i].track;
        if(!kui_retail_track_control(track)) {
            ++launch.audio;
            if(track->start_lba>=manifest.session_lba) ++launch.audio_high;
            if(armada_stream_manifest.slots[i].track.extent_count) ++launch.audio_mapped;
        } else if(kui_retail_track_sector_bytes(track)==KUI_GAME_RAW_BYTES &&
                  kui_retail_track_header_bytes(track)==16u) ++launch.raw;
        else if(kui_retail_track_sector_bytes(track)==KUI_GAME_DATA_BYTES) ++launch.cooked;
        else ++launch.other;
    }
    /* The launch record first, and read back: only a slot that names its
     * game is given to the controller. */
    kui_toy_survey_launch_sector(&c->file,c->slot,&launch,report_text);
    if(report_write(c->lba[0],report_text) || report_read(NULL,c->lba[0],report_work) ||
       memcmp(report_work,report_text,KUI_TOY_SURVEY_SECTOR)) return KUI_CE_REPORT_CARD;
    return KUI_CE_REPORT_READY;
}
static void report_stage_prepare(void) {
    static struct kui_ce_report_seed seed;
    memset(&seed,0,sizeof(seed));
    report_wrote=false;
    seed.magic[0]=KUI_CE_REPORT_MAGIC0;seed.magic[1]=KUI_CE_REPORT_MAGIC1;
    seed.state=report_look();
    if(seed.state==KUI_CE_REPORT_READY) {
        seed.slot=report_claim.slot;
        for(unsigned i=0u;i<2u;i++) {
            seed.lba[i]=report_claim.lba[1u+i];seed.blank_crc[i]=report_claim.blank_crc[1u+i];
        }
        seed.high_capacity=card.device.sd.high_capacity?1u:0u;
        seed.blocks=card.device.sd.blocks>UINT32_MAX?UINT32_MAX:(uint32_t)card.device.sd.blocks;
        seed.partition_start=(uint32_t)manifest.partition_start;
        seed.partition_end=(uint32_t)manifest.partition_end;
        report_line(seed.slot);
    } else {
        static const char *const why[]={"NO KUI/SURVEY/STREAM.TXT","STREAM.TXT IS FULL",
            "STREAM.TXT NOT USABLE","CARD ERROR"};
        retail_display_line("NO REPORT FILE FOR THIS LAUNCH");
        retail_display_line(why[seed.state-1u]);
    }
    seed.crc32=kui_retail_crc32(0u,&seed,offsetof(struct kui_ce_report_seed,crc32));
    /* Uncached, and nothing has read these bytes through the cache: the
     * controller finds them there after bootstrap 2, whose changes, if any,
     * the CRC shows. */
    volatile uint32_t *to=(volatile uint32_t *)KUI_CE_REPORT_SEED_P2;
    const uint32_t *from=(const uint32_t *)(const void *)&seed;
    for(unsigned i=0u;i<sizeof(seed)/sizeof(uint32_t);i++) to[i]=from[i];
}
