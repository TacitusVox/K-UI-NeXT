/* SPDX-License-Identifier: GPL-3.0-only */
/* KUI_CE_SOFDEC_CLOCK, the cold stage's half
 * (include/kui/armada_ce_sofdec_clock.h). Included by retail_stage.c only in
 * that build. Reads the disc image, never writes the card.
 *
 * Walks the image's ISO 9660 root and the directories in it, searches every
 * EXE and DLL file for the one call, and gives the controller the card block
 * and byte of its operand. A directory or file that does not add up is left
 * out; the movies then play as they always did. */
#include "kui/armada_ce_sofdec_clock.h"
__asm__(".global __kui_ce_sofdec_stage\n.set __kui_ce_sofdec_stage,1\n");

#define SOFDEC_CHUNK 8u
#define SOFDEC_DIRECTORIES 24u
#define SOFDEC_DIRECTORY_BYTES (64u*2048u)
#define SOFDEC_FILE_LEAST (32u*1024u)
#define SOFDEC_FILE_MOST (4u*1024u*1024u)
#define SOFDEC_TOTAL_MOST (8u*1024u*1024u) /* about six seconds of the card's time */
#define SOFDEC_TAIL ((KUI_CE_SOFDEC_CODE_HALFWORDS-1u)*2u)

static struct kui_ce_sofdec_seed sofdec;
static uint32_t sofdec_bytes,sofdec_directories;
static struct {uint32_t lba,bytes;} sofdec_directory[SOFDEC_DIRECTORIES];
/* The end of the previous chunk, then the chunk. */
static uint8_t sofdec_data[32u+SOFDEC_CHUNK*2048u] __attribute__((aligned(32)));
static uint8_t sofdec_list[2048u] __attribute__((aligned(32)));
static uint8_t sofdec_block[512u] __attribute__((aligned(32)));

/* The ordinary data track that holds all of [lba, lba + count). */
static const struct kui_retail_track *sofdec_track(uint32_t lba,uint32_t count) {
    for(uint32_t i=0u;i<manifest.track_count;i++) {
        const struct kui_retail_track *t=&manifest.slots[i].track;
        if(lba<t->start_lba || lba>=t->end_lba) continue;
        return kui_retail_track_control(t) && !(t->control&KUI_RETAIL_TRACK_MODE2) &&
            count<=t->end_lba-lba?t:NULL;
    }
    return NULL;
}
/* As load_sectors reads, but what does not read or add up is only left out:
 * nothing here may stop a launch. */
static bool sofdec_read(uint32_t lba,uint32_t count,uint8_t *out) {
    const struct kui_retail_track *t=sofdec_track(lba,count);
    if(!t || count>SOFDEC_CHUNK || kui_retail_storage_acquire(&card)!=KUI_LOADER_SD_OK) return false;
    bool raw=kui_retail_track_sector_bytes(t)==KUI_GAME_RAW_BYTES && !(manifest.flags&KUI_RETAIL_IMAGE_CD);
    size_t bytes=count*(size_t)(raw?KUI_GAME_RAW_BYTES:KUI_GAME_DATA_BYTES);
    enum kui_game_result read=kui_retail_image_read(&image,lba,count,
        raw?KUI_GAME_SECTOR_RAW:KUI_GAME_SECTOR_MODE1,raw?raw_boot:out,bytes);
    enum kui_loader_sd_result stop=kui_retail_storage_stop(&card);
    kui_retail_storage_release(&card);
    if(read!=KUI_GAME_OK || stop!=KUI_LOADER_SD_OK) {image.cache_valid=0;return false;}
    uint32_t failed;
    return !raw || kui_retail_boot_copy(raw_boot,out,lba,count,KUI_GAME_RAW_BYTES,&failed)==KUI_RETAIL_HEADER_OK;
}
/* As file_read (src/core/retail_image.c) finds it. */
static bool sofdec_place(uint32_t lba,uint32_t at,uint32_t *card_lba,uint32_t *byte) {
    const struct kui_retail_track *t=sofdec_track(lba,1u);
    if(!t) return false;
    uint32_t offset=(lba-t->start_lba)*kui_retail_track_sector_bytes(t)+
        kui_retail_track_header_bytes(t)+at+kui_retail_track_file_offset(t);
    uint32_t block=offset/512u,first=kui_retail_track_first_extent(t);
    for(uint32_t i=first;i<first+t->extent_count;i++) {
        const struct kui_retail_extent *e=&manifest.slots[i].extent;
        if(block<e->file_block || block-e->file_block>=e->blocks) continue;
        *card_lba=e->card_lba+block-e->file_block;*byte=offset%512u;
        return true;
    }
    return false;
}
/* The byte the reader will find there: read back from the card itself. */
static bool sofdec_proved(uint32_t card_lba,uint32_t byte) {
    if(kui_retail_storage_acquire(&card)!=KUI_LOADER_SD_OK) return false;
    enum kui_loader_sd_result read=kui_retail_storage_read_run(&card,card_lba,1u,sofdec_block);
    enum kui_loader_sd_result stop=kui_retail_storage_stop(&card);
    kui_retail_storage_release(&card);
    return read==KUI_LOADER_SD_OK && stop==KUI_LOADER_SD_OK &&
        sofdec_block[byte]==KUI_CE_SOFDEC_TIMER && (byte==511u || sofdec_block[byte+1u]==0xe6u);
}
static void sofdec_hit(uint32_t lba,uint32_t at) {
    uint32_t card_lba,byte;
    lba+=at/2048u;at%=2048u;
    if(!sofdec_place(lba,at,&card_lba,&byte) || !sofdec_proved(card_lba,byte)) return;
    if(sofdec.found<KUI_CE_SOFDEC_HITS) {
        sofdec.hit[sofdec.found].card_lba=card_lba;sofdec.hit[sofdec.found].at=byte;
    }
    ++sofdec.found;
}
static void sofdec_search(uint32_t lba,uint32_t bytes) {
    static const uint16_t code[KUI_CE_SOFDEC_CODE_HALFWORDS]=KUI_CE_SOFDEC_CODE;
    uint8_t *chunk=sofdec_data+32u;
    uint32_t sectors=(bytes+2047u)/2048u;
    if(bytes>SOFDEC_TOTAL_MOST-sofdec_bytes || !sofdec_track(lba,sectors)) return;
    sofdec_bytes+=bytes;++sofdec.files;
    memset(sofdec_data,0,32u);
    for(uint32_t done=0u;done<sectors;) {
        uint32_t count=sectors-done;
        if(count>SOFDEC_CHUNK) count=SOFDEC_CHUNK;
        if(!sofdec_read(lba+done,count,chunk)) return; /* the rest of this file */
        uint32_t here=done*2048u,end=count*2048u;
        if(here+end>bytes) end=bytes-here;
        /* Each place where the code ends in this chunk. */
        for(uint32_t p=32u-SOFDEC_TAIL;p+sizeof(code)<=32u+end;p+=2u) {
            const uint16_t *h=(const uint16_t *)(const void *)(sofdec_data+p);
            if(h[0]!=code[0] || h[1]!=code[1] || memcmp(h,code,sizeof(code))) continue;
            sofdec_hit(lba,here+p-32u+KUI_CE_SOFDEC_OPERAND);
        }
        memcpy(sofdec_data,chunk+count*2048u-32u,32u);
        done+=count;
    }
}
static bool sofdec_program(const uint8_t *name,uint32_t length) {
    for(uint32_t i=0u;i<length;i++) if(name[i]==';') length=i;
    if(length<5u) return false;
    uint32_t end=0u;
    for(uint32_t i=length-4u;i<length;i++)
        end=end<<8|(name[i]>='a' && name[i]<='z'?name[i]-32u:name[i]);
    return end==0x2e455845u || end==0x2e444c4cu; /* .EXE .DLL */
}
/* One directory; the directories in the root are kept for their own turn. */
static void sofdec_walk(uint32_t lba,uint32_t bytes,bool root) {
    if(!bytes || bytes>SOFDEC_DIRECTORY_BYTES || !sofdec_track(lba,(bytes+2047u)/2048u)) return;
    for(uint32_t done=0u;done<bytes;done+=2048u) {
        if(!sofdec_read(lba+done/2048u,1u,sofdec_list)) return;
        for(uint32_t p=0u;p<2048u-33u;) {
            const uint8_t *r=sofdec_list+p;
            uint32_t size=r[0],length=r[32];
            if(size<34u || size>2048u-p || length>size-33u) break; /* the sector's last */
            uint32_t at=word(r+2),data=word(r+10);
            p+=size;
            if(r[25]&2u) {
                if(root && length>=1u && r[33]>1u && sofdec_directories<SOFDEC_DIRECTORIES) {
                    sofdec_directory[sofdec_directories].lba=at;
                    sofdec_directory[sofdec_directories++].bytes=data;
                }
            } else if(!(r[25]&0x80u) && data>=SOFDEC_FILE_LEAST && data<=SOFDEC_FILE_MOST &&
                      sofdec_program(r+33,length)) sofdec_search(at,data);
        }
    }
}
static void sofdec_stage_prepare(void) {
    memset(&sofdec,0,sizeof(sofdec));
    sofdec_bytes=0u;sofdec_directories=0u;
    retail_display_line("LOOKING FOR THE MOVIE PLAYER");
    uint32_t volume=manifest.session_lba+16u;
    if(sofdec_read(volume,1u,sofdec_list) && sofdec_list[0]==1u && !memcmp(sofdec_list+1,"CD001",5u)) {
        sofdec_walk(word(sofdec_list+158),word(sofdec_list+166),true);
        for(uint32_t i=0u;i<sofdec_directories;i++)
            sofdec_walk(sofdec_directory[i].lba,sofdec_directory[i].bytes,false);
    }
    sofdec.magic[0]=KUI_CE_SOFDEC_MAGIC0;sofdec.magic[1]=KUI_CE_SOFDEC_MAGIC1;
    sofdec.kib=(sofdec_bytes+1023u)/1024u;
    /* More than the seed holds: not the call that was studied. */
    sofdec.count=sofdec.found<=KUI_CE_SOFDEC_HITS?sofdec.found:0u;
    sofdec.crc32=kui_retail_crc32(0u,&sofdec,offsetof(struct kui_ce_sofdec_seed,crc32));
    retail_display_line(sofdec.count?"MOVIES WILL FOLLOW THEIR SOUND":"NO MOVIE PLAYER TO CHANGE");
    /* Uncached, as the report's seed: the controller finds it after
     * bootstrap 2, whose changes, if any, the CRC shows. */
    volatile uint32_t *to=(volatile uint32_t *)KUI_CE_SOFDEC_SEED_P2;
    const uint32_t *from=(const uint32_t *)(const void *)&sofdec;
    for(unsigned i=0u;i<sizeof(sofdec)/sizeof(uint32_t);i++) to[i]=from[i];
}
