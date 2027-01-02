/* SPDX-License-Identifier: GPL-3.0-only */
/* Changes in a game's own program, the cold stage's half
 * (include/kui/armada_ce_program_change.h). Included by retail_stage.c only
 * in builds with such a change. Reads the disc image, never writes the card.
 *
 * Walks the image's ISO 9660 root and the directories in it, searches every
 * EXE and DLL file for the code of each change, and gives the controller the
 * card block and byte of each place. A directory or file that does not add up
 * is left out; the game then plays as it always did. */
#include "kui/armada_ce_program_change.h"
__asm__(".global __kui_ce_program_stage\n.set __kui_ce_program_stage,1\n");

#define PROGRAM_CHUNK 8u
#define PROGRAM_DIRECTORIES 24u
#define PROGRAM_DIRECTORY_BYTES (64u*2048u)
#define PROGRAM_FILE_LEAST (32u*1024u)
#define PROGRAM_FILE_MOST (4u*1024u*1024u)
#define PROGRAM_TOTAL_MOST (8u*1024u*1024u) /* about six seconds of the card's time */
_Static_assert((KUI_CE_PROGRAM_CODE_MOST-1u)*2u<=32u,"a code across two chunks");

static struct kui_ce_program_seed program;
static uint32_t program_bytes,program_directories;
static struct {uint32_t lba,bytes;} program_directory[PROGRAM_DIRECTORIES];
/* The end of the previous chunk, then the chunk. */
static uint8_t program_data[32u+PROGRAM_CHUNK*2048u] __attribute__((aligned(32)));
static uint8_t program_list[2048u] __attribute__((aligned(32)));
static uint8_t program_block[512u] __attribute__((aligned(32)));

/* The ordinary data track that holds all of [lba, lba + count). */
static const struct kui_retail_track *program_track(uint32_t lba,uint32_t count) {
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
static bool program_read(uint32_t lba,uint32_t count,uint8_t *out) {
    const struct kui_retail_track *t=program_track(lba,count);
    if(!t || count>PROGRAM_CHUNK || kui_retail_storage_acquire(&card)!=KUI_LOADER_SD_OK) return false;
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
static bool program_place(uint32_t lba,uint32_t at,uint32_t *card_lba,uint32_t *byte) {
    const struct kui_retail_track *t=program_track(lba,1u);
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
/* The code the reader will find there: read back from the card itself. */
static bool program_proved(uint32_t card_lba,uint32_t byte,const struct kui_ce_program_change *c) {
    if(kui_retail_storage_acquire(&card)!=KUI_LOADER_SD_OK) return false;
    enum kui_loader_sd_result read=kui_retail_storage_read_run(&card,card_lba,1u,program_block);
    enum kui_loader_sd_result stop=kui_retail_storage_stop(&card);
    kui_retail_storage_release(&card);
    return read==KUI_LOADER_SD_OK && stop==KUI_LOADER_SD_OK &&
        !memcmp(program_block+byte,c->code+c->first,c->changed*2u);
}
/* What changes must lie in one card block: then all of it is changed, or none. */
static void program_hit(uint32_t lba,uint32_t at,uint32_t change) {
    const struct kui_ce_program_change *c=&kui_ce_program_changes[change];
    uint32_t card_lba,byte,bytes=c->changed*2u;
    lba+=at/2048u;at%=2048u;
    if(at+bytes>2048u || !program_place(lba,at,&card_lba,&byte) || byte+bytes>512u ||
       !program_proved(card_lba,byte,c)) return;
    if(program.found<KUI_CE_PROGRAM_PLACES) {
        program.place[program.found].card_lba=card_lba;
        program.place[program.found].at=(uint16_t)byte;program.place[program.found].change=(uint16_t)change;
    }
    ++program.found;
}
static void program_search(uint32_t lba,uint32_t bytes) {
    uint8_t *chunk=program_data+32u;
    uint32_t sectors=(bytes+2047u)/2048u;
    if(bytes>PROGRAM_TOTAL_MOST-program_bytes || !program_track(lba,sectors)) return;
    program_bytes+=bytes;++program.files;
    memset(program_data,0,32u);
    for(uint32_t done=0u;done<sectors;) {
        uint32_t count=sectors-done;
        if(count>PROGRAM_CHUNK) count=PROGRAM_CHUNK;
        if(!program_read(lba+done,count,chunk)) return; /* the rest of this file */
        uint32_t here=done*2048u,end=count*2048u;
        if(here+end>bytes) end=bytes-here;
        /* Each place where a code ends in this chunk. */
        for(uint32_t i=0u;i<KUI_CE_PROGRAM_CHANGES;i++) {
            const struct kui_ce_program_change *c=&kui_ce_program_changes[i];
            uint32_t size=c->halfwords*2u;
            for(uint32_t p=34u-size;p+size<=32u+end;p+=2u) {
                const uint16_t *h=(const uint16_t *)(const void *)(program_data+p);
                if(h[0]!=c->code[0] || h[1]!=c->code[1] || memcmp(h,c->code,size)) continue;
                program_hit(lba,here+p-32u+c->first*2u,i);
            }
        }
        memcpy(program_data,chunk+count*2048u-32u,32u);
        done+=count;
    }
}
static bool program_name(const uint8_t *name,uint32_t length) {
    for(uint32_t i=0u;i<length;i++) if(name[i]==';') length=i;
    if(length<5u) return false;
    uint32_t end=0u;
    for(uint32_t i=length-4u;i<length;i++)
        end=end<<8|(name[i]>='a' && name[i]<='z'?name[i]-32u:name[i]);
    return end==0x2e455845u || end==0x2e444c4cu; /* .EXE .DLL */
}
/* One directory; the directories in the root are kept for their own turn. */
static void program_walk(uint32_t lba,uint32_t bytes,bool root) {
    if(!bytes || bytes>PROGRAM_DIRECTORY_BYTES || !program_track(lba,(bytes+2047u)/2048u)) return;
    for(uint32_t done=0u;done<bytes;done+=2048u) {
        if(!program_read(lba+done/2048u,1u,program_list)) return;
        for(uint32_t p=0u;p<2048u-33u;) {
            const uint8_t *r=program_list+p;
            uint32_t size=r[0],length=r[32];
            if(size<34u || size>2048u-p || length>size-33u) break; /* the sector's last */
            uint32_t at=word(r+2),data=word(r+10);
            p+=size;
            if(r[25]&2u) {
                if(root && length>=1u && r[33]>1u && program_directories<PROGRAM_DIRECTORIES) {
                    program_directory[program_directories].lba=at;
                    program_directory[program_directories++].bytes=data;
                }
            } else if(!(r[25]&0x80u) && data>=PROGRAM_FILE_LEAST && data<=PROGRAM_FILE_MOST &&
                      program_name(r+33,length)) program_search(at,data);
        }
    }
}
static void program_stage_prepare(void) {
    memset(&program,0,sizeof(program));
    program_bytes=0u;program_directories=0u;
    retail_display_line(KUI_CE_PROGRAM_NAME ": LOOKING FOR ITS PLACE");
    uint32_t volume=manifest.session_lba+16u;
    if(program_read(volume,1u,program_list) && program_list[0]==1u && !memcmp(program_list+1,"CD001",5u)) {
        program_walk(word(program_list+158),word(program_list+166),true);
        for(uint32_t i=0u;i<program_directories;i++)
            program_walk(program_directory[i].lba,program_directory[i].bytes,false);
    }
    program.magic[0]=KUI_CE_PROGRAM_MAGIC0;program.magic[1]=KUI_CE_PROGRAM_MAGIC1;
    program.kib=(program_bytes+1023u)/1024u;
    /* More than the seed holds: not the code that was studied. */
    program.count=program.found<=KUI_CE_PROGRAM_PLACES?program.found:0u;
    program.crc32=kui_retail_crc32(0u,&program,offsetof(struct kui_ce_program_seed,crc32));
    retail_display_line(program.count?KUI_CE_PROGRAM_NAME ": ON":KUI_CE_PROGRAM_NAME ": NOTHING TO CHANGE");
    /* Uncached, as the report's seed: the controller finds it after
     * bootstrap 2, whose changes, if any, the CRC shows. */
    volatile uint32_t *to=(volatile uint32_t *)KUI_CE_PROGRAM_SEED_P2;
    const uint32_t *from=(const uint32_t *)(const void *)&program;
    for(unsigned i=0u;i<sizeof(program)/sizeof(uint32_t);i++) to[i]=from[i];
}
