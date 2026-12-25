/* SPDX-License-Identifier: GPL-3.0-only */
#include "kui/pack_hook.h"
#include "kui/hash.h"
#include "kui/native_standalone_foreground.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SECTOR 2048u
#define BLOCK 512u
#define CODE_BYTES 244u     /* The transfer code at the start of its sector. */
#define CODE_SECTOR 4u      /* That sector within the file. */
#define STUB_AT 0x100u
#define PARAMETERS_AT 4u    /* In the stub, after its branch. */
#define SEED 0x4B504831u
#define STEP 0x9E3779B1u
#define FLASH 0x02000000u
#define ROUNDS 0x00010000u
#define WINDOW (KUI_PACK_HOOK_SPARE+2u*KUI_PACK_HOOK_GUARD)
#define DIRECTORY_BYTES KUI_GAME_METADATA_MAX_DIRECTORY_BYTES

typedef enum kui_pack_hook_result result;
struct directory {uint32_t lba,bytes,level;};
struct walk {
    struct kui_pack_hook *hook;
    const struct kui_pack_hook_ops *ops;
    const struct kui_retail_manifest *map;
    const char *name;
    uint32_t first,end;         /* The sectors `used` covers. */
    uint8_t *used;
    struct directory *directories;
    uint8_t data[SECTOR];
};

static uint32_t le32(const uint8_t *p) {
    return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
static uint32_t be32(const uint8_t *p) {
    return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|(uint32_t)p[3];
}
static void put32(uint8_t *p,uint32_t value) {
    p[0]=(uint8_t)value;p[1]=(uint8_t)(value>>8);p[2]=(uint8_t)(value>>16);p[3]=(uint8_t)(value>>24);
}
static bool both32(const uint8_t *p,uint32_t *out) {*out=le32(p);return *out==be32(p+4);}
static bool both16(const uint8_t *p,uint32_t value) {
    return (uint32_t)(p[0]|p[1]<<8)==value && (uint32_t)(p[2]<<8|p[3])==value;
}
static result io(enum kui_game_metadata_io_result r,result failure) {
    return r==KUI_GAME_METADATA_IO_OK?KUI_PACK_HOOK_OK:
        r==KUI_GAME_METADATA_IO_CANCELLED?KUI_PACK_HOOK_CANCELLED:failure;
}
static result read_sector(struct kui_pack_hook *hook,const struct kui_pack_hook_ops *ops,
    uint32_t lba,uint8_t out[SECTOR]) {
    hook->at=lba;
    return io(ops->read_sector(ops->context,lba,out),KUI_PACK_HOOK_READ);
}

/* ---- 4.3: the walk ---- */

/* Every sector lies in a mapped data track. A file may cross from one data
 * track into the next where no gap divides them. */
static bool in_data(const struct kui_retail_manifest *map,uint32_t lba,uint32_t count) {
    if(!count || count>UINT32_MAX-lba)return false;
    uint32_t at=lba,end=lba+count;
    for(uint32_t i=0;i<map->track_count && at<end;i++) {
        const struct kui_retail_track *t=&map->slots[i].track;
        if(at<t->start_lba)return false;
        if(at<t->end_lba) {
            if(kui_retail_track_control(t)!=4u || !t->extent_count)return false;
            at=t->end_lba;
        }
    }
    return at>=end;
}
static result mark(struct walk *w,uint32_t lba,uint32_t bytes) {
    uint32_t count=bytes/SECTOR+(bytes%SECTOR?1u:0u);
    w->hook->at=lba;
    if(!in_data(w->map,lba,count))return KUI_PACK_HOOK_EXTENT;
    for(uint32_t s=lba<w->first?w->first:lba;s<lba+count && s<w->end;s++)
        w->used[(s-w->first)/8u]|=(uint8_t)(1u<<(s-w->first)%8u);
    return KUI_PACK_HOOK_OK;
}
static bool is_used(const struct walk *w,uint32_t lba) {
    return w->used[(lba-w->first)/8u]>>(lba-w->first)%8u&1u;
}
static unsigned fold(unsigned c) {return c>='a' && c<='z'?c-('a'-'A'):c;}
/* As kui_game_metadata_find compares names. */
static bool same_name(const uint8_t *name,size_t size,const char *wanted) {
    size_t length=strlen(wanted);
    if(size!=length && !(size==length+2u && name[length]==';' && name[length+1u]=='1'))return false;
    for(size_t i=0;i<length;i++)if(fold(name[i])!=fold((unsigned char)wanted[i]))return false;
    return true;
}
/* A record's shape, as src/core/game_metadata.c checks it. */
static bool record_valid(const uint8_t *p,size_t available,uint32_t *lba,uint32_t *bytes) {
    return available>=34u && p[0]>=34u && p[0]<=available && !(p[0]&1u) && p[32] &&
        33u+p[32]+((p[32]&1u)?0u:1u)<=p[0] && both32(p+2,lba) && both32(p+10,bytes) && both16(p+28,1u);
}
/* An extended attribute, an interleave, or a flag beyond hidden and
 * directory: the extent is not simply the file. */
static bool record_plain(const uint8_t *p) {return !p[1] && !p[26] && !p[27] && !(p[25]&~3u);}

static result directory_add(struct walk *w,uint32_t lba,uint32_t bytes,uint32_t level) {
    w->hook->at=lba;
    if(level>KUI_PACK_HOOK_LEVELS)return KUI_PACK_HOOK_LEVEL;
    if(!bytes || bytes>DIRECTORY_BYTES)return KUI_PACK_HOOK_DIRECTORY;
    if(w->hook->directories==KUI_PACK_HOOK_DIRECTORIES)return KUI_PACK_HOOK_COUNT;
    result r=mark(w,lba,bytes);
    if(r!=KUI_PACK_HOOK_OK)return r;
    w->directories[w->hook->directories++]=(struct directory){lba,bytes,level};
    return KUI_PACK_HOOK_OK;
}
static result copy_add(struct kui_pack_hook *h,uint32_t lba,uint32_t bytes) {
    /* A second descriptor names the same files again. */
    for(uint32_t i=0;i<h->copy_count;i++)
        if(h->copies[i].lba==lba && h->copies[i].bytes==bytes)return KUI_PACK_HOOK_OK;
    if(h->copy_count==KUI_PACK_HOOK_COPIES)return KUI_PACK_HOOK_MANY;
    h->copies[h->copy_count++]=(struct kui_pack_hook_copy){lba,bytes,false};
    return KUI_PACK_HOOK_OK;
}
static result directory_read(struct walk *w,struct directory d) {
    for(uint32_t done=0;done<d.bytes;done+=SECTOR) {
        result r=read_sector(w->hook,w->ops,d.lba+done/SECTOR,w->data);
        if(r!=KUI_PACK_HOOK_OK)return r;
        size_t amount=d.bytes-done<SECTOR?d.bytes-done:SECTOR;
        for(size_t pos=0;pos<amount;) {
            const uint8_t *p=w->data+pos;
            if(!p[0]) {
                for(;pos<amount;pos++)if(w->data[pos])return KUI_PACK_HOOK_RECORD;
                break;
            }
            uint32_t lba,bytes;
            if(!record_valid(p,amount-pos,&lba,&bytes) || !record_plain(p))return KUI_PACK_HOOK_RECORD;
            if(++w->hook->records>KUI_PACK_HOOK_RECORDS)return KUI_PACK_HOOK_COUNT;
            pos+=p[0];
            if(p[32]==1u && p[33]<=1u)continue; /* The directory itself, its parent. */
            if(p[25]&2u)r=directory_add(w,lba,bytes,d.level+1u);
            else if(!bytes)continue; /* Owns no sector, whatever its LBA says. */
            else {
                r=mark(w,lba,bytes);
                if(r==KUI_PACK_HOOK_OK && same_name(p+33,p[32],w->name))r=copy_add(w->hook,lba,bytes);
            }
            if(r!=KUI_PACK_HOOK_OK)return r;
            w->hook->at=d.lba+done/SECTOR;
        }
    }
    return KUI_PACK_HOOK_OK;
}
static result descriptors_read(struct walk *w) {
    bool primary=false;
    for(uint32_t i=0;i<16u;i++) {
        const uint32_t lba=w->map->session_lba+16u+i;
        result r=read_sector(w->hook,w->ops,lba,w->data);
        if(r==KUI_PACK_HOOK_OK)r=mark(w,lba,SECTOR);
        if(r!=KUI_PACK_HOOK_OK)return r;
        const uint8_t *d=w->data;
        if(memcmp(d+1,"CD001",5) || d[6]!=1u)return KUI_PACK_HOOK_DESCRIPTOR;
        if(d[0]==255u)return primary?KUI_PACK_HOOK_OK:KUI_PACK_HOOK_DESCRIPTOR;
        uint32_t path_bytes,root_lba,root_bytes;
        if((d[0]!=1u && d[0]!=2u) || d[881]!=1u || !both16(d+120,1u) || !both16(d+124,1u) ||
           !both16(d+128,SECTOR) || !both32(d+132,&path_bytes) || !path_bytes ||
           d[156]!=34u || !record_valid(d+156,34u,&root_lba,&root_bytes) || !record_plain(d+156) ||
           d[156+32]!=1u || d[156+33] || !(d[156+25]&2u))return KUI_PACK_HOOK_DESCRIPTOR;
        /* The path tables: one of each byte order, and an optional second. */
        const uint32_t tables[4]={le32(d+140),le32(d+144),be32(d+148),be32(d+152)};
        if(!tables[0] || !tables[2])return KUI_PACK_HOOK_DESCRIPTOR;
        for(unsigned t=0;t<4u;t++)if(tables[t] && (r=mark(w,tables[t],path_bytes))!=KUI_PACK_HOOK_OK)return r;
        r=directory_add(w,root_lba,root_bytes,1u);
        if(r!=KUI_PACK_HOOK_OK)return r;
        primary=primary || d[0]==1u;
    }
    return KUI_PACK_HOOK_DESCRIPTOR; /* No terminator. */
}
static result walk(struct walk *w) {
    result r=mark(w,w->map->session_lba,16u*SECTOR);
    if(r==KUI_PACK_HOOK_OK)r=descriptors_read(w);
    for(uint32_t i=0;r==KUI_PACK_HOOK_OK && i<w->hook->directories;i++)r=directory_read(w,w->directories[i]);
    return r;
}

/* ---- 4.3: the free runs and the choice ---- */

static bool mode1(const struct kui_retail_track *t) {
    const uint32_t header=kui_retail_track_header_bytes(t);
    return kui_retail_track_control(t)==4u && t->extent_count && (!header || header==16u);
}
struct space {uint32_t lba,sectors,track;};
/* The largest runs first; of two the same length, the lower. */
static void space_add(struct space list[KUI_PACK_HOOK_CANDIDATES],struct space s) {
    for(uint32_t i=0;i<KUI_PACK_HOOK_CANDIDATES;i++)
        if(s.sectors>list[i].sectors) {struct space moved=list[i];list[i]=s;s=moved;}
}
static void spaces_find(const struct walk *w,struct space list[KUI_PACK_HOOK_CANDIDATES]) {
    memset(list,0,KUI_PACK_HOOK_CANDIDATES*sizeof(*list));
    for(uint32_t i=0;i<w->map->track_count;i++) {
        const struct kui_retail_track *t=&w->map->slots[i].track;
        if(!mode1(t) || t->start_lba<w->map->session_lba ||
           t->end_lba-t->start_lba<=2u*KUI_PACK_HOOK_GUARD)continue;
        const uint32_t end=t->end_lba-KUI_PACK_HOOK_GUARD;
        for(uint32_t lba=t->start_lba+KUI_PACK_HOOK_GUARD;lba<end;) {
            if(is_used(w,lba)) {lba++;continue;}
            struct space s={lba,0u,i};
            while(lba<end && !is_used(w,lba))lba++;
            s.sectors=lba-s.lba;space_add(list,s);
        }
    }
}
static result spare_choose(struct walk *w) {
    struct kui_pack_hook *h=w->hook;
    struct space list[KUI_PACK_HOOK_CANDIDATES];
    spaces_find(w,list);
    h->free_lba=list[0].lba;h->free_sectors=list[0].sectors;h->free_track=list[0].track;
    h->free_sector_bytes=list[0].sectors?kui_retail_track_sector_bytes(&w->map->slots[list[0].track].track):0u;
    for(uint32_t i=0;i<KUI_PACK_HOOK_CANDIDATES && list[i].sectors>=WINDOW;i++) {
        const uint32_t first=list[i].lba+(list[i].sectors-WINDOW)/2u;
        bool zero=true;
        for(uint32_t s=0;zero && s<WINDOW;s++) {
            result r=read_sector(h,w->ops,first+s,w->data);
            if(r==KUI_PACK_HOOK_CANCELLED)return r;
            zero=r==KUI_PACK_HOOK_OK;
            for(uint32_t b=0;zero && b<SECTOR;b++)zero=!w->data[b];
        }
        if(zero) {h->spare_lba=first+KUI_PACK_HOOK_GUARD;return KUI_PACK_HOOK_OK;}
    }
    h->at=h->free_lba;
    return KUI_PACK_HOOK_NO_SPACE;
}

/* ---- 4.2: the transfer files ---- */

static result copies_check(struct walk *w,const struct kui_pack_hook_code *code,uint32_t root_lba) {
    struct kui_pack_hook *h=w->hook;
    bool root=false;
    for(uint32_t i=0;i<h->copy_count;i++) {
        struct kui_pack_hook_copy *copy=&h->copies[i];
        if(copy->bytes!=code->bytes)continue;
        struct kui_sha256 sha;uint8_t digest[32];
        kui_sha256_init(&sha);
        for(uint32_t done=0;done<copy->bytes;done+=SECTOR) {
            result r=read_sector(h,w->ops,copy->lba+done/SECTOR,w->data);
            if(r!=KUI_PACK_HOOK_OK)return r;
            kui_sha256_update(&sha,w->data,copy->bytes-done<SECTOR?copy->bytes-done:SECTOR);
        }
        kui_sha256_digest(&sha,digest);
        copy->known=!memcmp(digest,code->sha256,sizeof(digest));
        h->hooked+=copy->known;
        root=root || (copy->known && copy->lba==root_lba);
    }
    h->at=root_lba;
    return !root?KUI_PACK_HOOK_UNKNOWN:h->hooked>KUI_PACK_HOOK_FILES?KUI_PACK_HOOK_MANY:KUI_PACK_HOOK_OK;
}

/* ---- 3.1, 3.2 and 4.4: the hook file ---- */

uint32_t kui_pack_hook_pattern(uint32_t fad,uint32_t word) {return SEED+fad+word*STEP;}
bool kui_pack_hook_sector(const uint8_t original[2048],const uint8_t *stub,size_t stub_bytes,
    uint32_t fad,bool stop,uint8_t out[2048]) {
    memset(out,0,SECTOR);
    if(stub_bytes<PARAMETERS_AT+32u || stub_bytes>KUI_PACK_HOOK_STUB_MAX ||
       original[0]!=0x00u || original[1]!=0xB0u)return false;
    memcpy(out,original,CODE_BYTES);
    out[0]=0x7Eu;out[1]=0xA0u; /* bra to 100h, with the original's delay slot. */
    memcpy(out+STUB_AT,stub,stub_bytes);
    uint8_t *p=out+STUB_AT+PARAMETERS_AT;
    memcpy(p,"KPH1",4);
    put32(p+4,fad);put32(p+8,KUI_PACK_HOOK_SPARE);put32(p+12,SEED+fad);put32(p+16,stop?1u:0u);
    put32(p+20,FLASH);put32(p+24,ROUNDS);put32(p+28,0u);
    return true;
}
static uint32_t file_byte(const struct kui_retail_track *t,uint32_t lba) {
    return kui_retail_track_file_offset(t)+(lba-t->start_lba)*kui_retail_track_sector_bytes(t);
}
/* Find the run's blocks. False if they touch the track's first or last file
 * block, or a sector of the boot file or of the session's first 16. */
static bool run_place(const struct kui_retail_manifest *map,struct kui_pack_hook_run *run) {
    uint32_t i=0;
    while(i<map->track_count && map->slots[i].track.end_lba<=run->lba)i++;
    if(i==map->track_count)return false;
    const struct kui_retail_track *t=&map->slots[i].track;
    if(run->lba<t->start_lba || run->sectors>t->end_lba-run->lba || !mode1(t))return false;
    const uint32_t end=(file_byte(t,run->lba+run->sectors)+BLOCK-1u)/BLOCK;
    run->track=i;run->block=file_byte(t,run->lba)/BLOCK;run->blocks=end-run->block;
    if(!run->block || end>=(file_byte(t,t->end_lba)+BLOCK-1u)/BLOCK)return false;
    /* The sectors whose bytes lie in those blocks. */
    const uint32_t stride=kui_retail_track_sector_bytes(t),offset=kui_retail_track_file_offset(t);
    const uint32_t low=t->start_lba+(run->block*BLOCK-offset)/stride;
    const uint32_t high=t->start_lba+(end*BLOCK-1u-offset)/stride+1u;
    const uint32_t boot_end=map->boot_lba+(map->boot_bytes+SECTOR-1u)/SECTOR;
    return !(low<boot_end && high>map->boot_lba) &&
        !(low<map->session_lba+16u && high>map->session_lba);
}
static result run_add(struct walk *w,uint32_t lba,uint32_t sectors) {
    struct kui_pack_hook *h=w->hook;
    struct kui_pack_hook_run *run=&h->runs[h->run_count];
    h->at=lba;run->lba=lba;run->sectors=sectors;
    if(!run_place(w->map,run))return KUI_PACK_HOOK_PLACE;
    for(uint32_t i=0;i<h->run_count;i++) {
        const struct kui_pack_hook_run *q=&h->runs[i];
        if(q->track==run->track && q->block<run->block+run->blocks && run->block<q->block+q->blocks)
            return KUI_PACK_HOOK_PLACE;
    }
    run->at=h->blocks;h->blocks+=run->blocks;h->run_count++;
    return KUI_PACK_HOOK_OK;
}
/* Sector s of a run in the hook file: its 2048 data bytes. */
static uint8_t *run_data(const struct kui_pack_hook *h,const struct kui_retail_manifest *map,
    const struct kui_pack_hook_run *run,uint32_t s) {
    const struct kui_retail_track *t=&map->slots[run->track].track;
    return h->data+run->at*BLOCK+(file_byte(t,run->lba+s)-run->block*BLOCK)+kui_retail_track_header_bytes(t);
}
static result run_fill(struct walk *w,const struct kui_pack_hook_code *code,struct kui_pack_hook_run *run) {
    struct kui_pack_hook *h=w->hook;
    result r=io(w->ops->read_blocks(w->ops->context,run->track,run->block,run->blocks,h->data+run->at*BLOCK),
        KUI_PACK_HOOK_BLOCKS);
    if(r==KUI_PACK_HOOK_OK)r=read_sector(h,w->ops,run->lba-1u,run->before);
    if(r==KUI_PACK_HOOK_OK)r=read_sector(h,w->ops,run->lba+run->sectors,run->after);
    for(uint32_t s=0;r==KUI_PACK_HOOK_OK && s<run->sectors;s++) {
        uint8_t *data=run_data(h,w->map,run,s);
        r=read_sector(h,w->ops,run->lba+s,w->data);
        if(r!=KUI_PACK_HOOK_OK)break;
        /* The blocks and the sector are one place in the image. */
        if(memcmp(data,w->data,SECTOR))return KUI_PACK_HOOK_BLOCKS;
        if(run->lba==h->spare_lba) {
            for(uint32_t i=0;i<SECTOR/4u;i++)
                put32(data+4u*i,kui_pack_hook_pattern(h->spare_lba+150u,s*(SECTOR/4u)+i));
        } else if(!kui_pack_hook_sector(w->data,code->stub,code->stub_bytes,h->spare_lba+150u,h->stop,data))
            return KUI_PACK_HOOK_ARGUMENT;
    }
    return r;
}
static result build(struct walk *w,const struct kui_pack_hook_code *code) {
    struct kui_pack_hook *h=w->hook;
    result r=KUI_PACK_HOOK_OK;
    for(uint32_t i=0;r==KUI_PACK_HOOK_OK && i<h->copy_count;i++)
        if(h->copies[i].known)r=run_add(w,h->copies[i].lba+CODE_SECTOR,1u);
    if(r==KUI_PACK_HOOK_OK)r=run_add(w,h->spare_lba,KUI_PACK_HOOK_SPARE);
    if(r!=KUI_PACK_HOOK_OK)return r;
    h->data=malloc((size_t)h->blocks*BLOCK);
    if(!h->data)return KUI_PACK_HOOK_MEMORY;
    for(uint32_t i=0;r==KUI_PACK_HOOK_OK && i<h->run_count;i++)r=run_fill(w,code,&h->runs[i]);
    return r;
}

enum kui_pack_hook_result kui_pack_hook_read(struct kui_pack_hook *h,const struct kui_pack_hook_ops *ops,
    const struct kui_pack_hook_code *code,const struct kui_retail_manifest *map,uint32_t root_lba,bool stop) {
    if(!h)return KUI_PACK_HOOK_ARGUMENT;
    memset(h,0,sizeof(*h));h->stop=stop;
    if(!ops || !ops->read_sector || !ops->read_blocks || !code || !code->name || !code->stub || !map ||
       code->bytes<CODE_SECTOR*SECTOR+CODE_BYTES || !map->track_count)return KUI_PACK_HOOK_ARGUMENT;
    h->slots_before=map->track_count+map->extent_count;
    const uint32_t end=map->slots[map->track_count-1u].track.end_lba;
    if(end<=map->session_lba)return KUI_PACK_HOOK_ARGUMENT;
    struct walk *w=malloc(sizeof(*w));
    if(!w)return KUI_PACK_HOOK_MEMORY;
    *w=(struct walk){.hook=h,.ops=ops,.map=map,.name=code->name,.first=map->session_lba,.end=end};
    w->used=calloc((end-map->session_lba+7u)/8u,1u);
    w->directories=malloc(KUI_PACK_HOOK_DIRECTORIES*sizeof(*w->directories));
    result r=w->used && w->directories?walk(w):KUI_PACK_HOOK_MEMORY;
    if(r==KUI_PACK_HOOK_OK) {
        /* The free space is recorded even where the files rule the hook out. */
        const result files=copies_check(w,code,root_lba);
        r=files==KUI_PACK_HOOK_OK || files==KUI_PACK_HOOK_UNKNOWN || files==KUI_PACK_HOOK_MANY?
            spare_choose(w):files;
        if(r!=KUI_PACK_HOOK_CANCELLED && files!=KUI_PACK_HOOK_OK) {r=files;h->at=root_lba;}
    }
    if(r==KUI_PACK_HOOK_OK)r=build(w,code);
    free(w->used);free(w->directories);free(w);
    return r;
}

/* ---- 4.5: the map ---- */

/* The run that holds this block of this track, or else the next one. */
static const struct kui_pack_hook_run *run_from(const struct kui_pack_hook *h,uint32_t track,uint32_t block) {
    const struct kui_pack_hook_run *next=NULL;
    for(uint32_t i=0;i<h->run_count;i++) {
        const struct kui_pack_hook_run *run=&h->runs[i];
        if(run->track==track && run->block+run->blocks>block && (!next || run->block<next->block))next=run;
    }
    return next;
}
enum kui_pack_hook_result kui_pack_hook_map(const struct kui_pack_hook *h,const struct kui_retail_manifest *map,
    uint32_t card_lba,uint32_t slots,struct kui_retail_manifest *out) {
    if(slots>KUI_RETAIL_MANIFEST_SLOTS)slots=KUI_RETAIL_MANIFEST_SLOTS;
    *out=*map;
    uint32_t used=map->track_count;
    memset(&out->slots[used],0,(KUI_RETAIL_MANIFEST_SLOTS-used)*sizeof(out->slots[0]));
    for(uint32_t i=0;i<map->track_count;i++) {
        const struct kui_retail_track *from=&map->slots[i].track;
        struct kui_retail_track *to=&out->slots[i].track;
        const uint32_t first=used;
        for(uint32_t j=0;j<from->extent_count;j++) {
            const struct kui_retail_extent *e=&map->slots[kui_retail_track_first_extent(from)+j].extent;
            const uint32_t end=e->file_block+e->blocks;
            for(uint32_t at=e->file_block;at<end;) {
                const struct kui_pack_hook_run *run=run_from(h,i,at);
                struct kui_retail_extent piece={at,e->card_lba+(at-e->file_block),end-at};
                if(run && run->block<=at) {
                    /* One extent for the run, however many it replaces. */
                    piece=(struct kui_retail_extent){at,card_lba+run->at,run->blocks};
                    const uint32_t after=run->block+run->blocks;
                    const bool begins=at==run->block;
                    at=after<end?after:end;
                    if(!begins)continue;
                } else {
                    if(run && run->block<end)piece.blocks=run->block-at;
                    at+=piece.blocks;
                }
                if(used==slots)return KUI_PACK_HOOK_SLOTS;
                out->slots[used++].extent=piece;
            }
        }
        if(used-first>UINT8_MAX || first>UINT8_MAX)return KUI_PACK_HOOK_SLOTS;
        to->extent_count=(uint8_t)(used-first);
        to->first_extent=(uint16_t)((from->first_extent&0xff00u)|first);
    }
    out->extent_count=used-map->track_count;
    return KUI_PACK_HOOK_OK;
}

/* ---- 4.6: the check ---- */

static int card_read(void *context,uint32_t lba,uint8_t out[512]) {
    const struct kui_pack_hook_ops *ops=context;
    return ops->read_card(ops->context,lba,out)==KUI_GAME_METADATA_IO_OK?0:-1;
}
static bool sector_is(struct kui_pack_hook *h,struct kui_retail_image *image,uint32_t lba,
    const uint8_t want[SECTOR],uint8_t got[SECTOR]) {
    h->at=lba;
    return kui_retail_image_read(image,lba,1u,KUI_GAME_SECTOR_MODE1,got,SECTOR)==KUI_GAME_OK &&
        !memcmp(got,want,SECTOR);
}
static bool read_back(struct kui_pack_hook *h,const struct kui_pack_hook_ops *ops,
    const struct kui_retail_manifest *map,uint8_t got[SECTOR]) {
    struct kui_retail_image image;
    if(kui_retail_image_init(&image,map,card_read,(void *)(uintptr_t)ops)!=KUI_GAME_OK)return false;
    for(uint32_t i=0;i<h->run_count;i++) {
        const struct kui_pack_hook_run *run=&h->runs[i];
        if(!sector_is(h,&image,run->lba-1u,run->before,got))return false;
        for(uint32_t s=0;s<run->sectors;s++)
            if(!sector_is(h,&image,run->lba+s,run_data(h,map,run,s),got))return false;
        if(!sector_is(h,&image,run->lba+run->sectors,run->after,got))return false;
    }
    return true;
}
enum kui_pack_hook_result kui_pack_hook_apply(struct kui_pack_hook *h,const struct kui_pack_hook_ops *ops,
    struct kui_retail_manifest *map,uint32_t slots) {
    if(!h || !h->data || !h->run_count || !ops || !ops->publish || !ops->read_card || !map)
        return KUI_PACK_HOOK_ARGUMENT;
    struct kui_retail_manifest *changed=malloc(sizeof(*changed));
    uint8_t *got=malloc(SECTOR);
    /* Whether it fits does not depend on the place, so ask before writing. */
    result r=changed && got?kui_pack_hook_map(h,map,0u,slots,changed):KUI_PACK_HOOK_MEMORY;
    if(r==KUI_PACK_HOOK_OK)
        r=io(ops->publish(ops->context,map,h->data,h->blocks*BLOCK,&h->card_lba),KUI_PACK_HOOK_PUBLISH);
    if(r==KUI_PACK_HOOK_OK)r=kui_pack_hook_map(h,map,h->card_lba,slots,changed);
    if(r==KUI_PACK_HOOK_OK && (kui_retail_manifest_validate(changed)!=KUI_GAME_OK ||
       !kui_native_foreground_manifest_valid(changed)))r=KUI_PACK_HOOK_MAP;
    if(r==KUI_PACK_HOOK_OK && !read_back(h,ops,changed,got))r=KUI_PACK_HOOK_CHECK;
    if(r==KUI_PACK_HOOK_OK) {
        h->slots_after=changed->track_count+changed->extent_count;
        *map=*changed;
    }
    free(changed);free(got);
    return r;
}
void kui_pack_hook_free(struct kui_pack_hook *h) {
    if(h) {free(h->data);h->data=NULL;h->run_count=0;}
}

/* ---- 4.7: the texts ---- */

const char *kui_pack_hook_result_text(enum kui_pack_hook_result r) {
    /* At most 42 characters: the launch report's field. */
    static const char *const text[KUI_PACK_HOOK_RESULTS]={
        [KUI_PACK_HOOK_OK]="prepared",
        [KUI_PACK_HOOK_CANCELLED]="cancelled",
        [KUI_PACK_HOOK_ARGUMENT]="internal error",
        [KUI_PACK_HOOK_MEMORY]="not enough memory",
        [KUI_PACK_HOOK_READ]="a disc sector does not read",
        [KUI_PACK_HOOK_DESCRIPTOR]="unknown volume descriptor",
        [KUI_PACK_HOOK_RECORD]="unknown directory record",
        [KUI_PACK_HOOK_DIRECTORY]="directory size out of range",
        [KUI_PACK_HOOK_COUNT]="too many directories or files",
        [KUI_PACK_HOOK_LEVEL]="more than 8 directory levels",
        [KUI_PACK_HOOK_EXTENT]="a file lies outside the data tracks",
        [KUI_PACK_HOOK_UNKNOWN]="unknown transfer file",
        [KUI_PACK_HOOK_MANY]="too many transfer files",
        [KUI_PACK_HOOK_NO_SPACE]="no free zero sectors",
        [KUI_PACK_HOOK_PLACE]="a sector lies in a protected place",
        [KUI_PACK_HOOK_BLOCKS]="track file blocks do not match",
        [KUI_PACK_HOOK_SLOTS]="the track map is full",
        [KUI_PACK_HOOK_PUBLISH]="cannot write the hook file",
        [KUI_PACK_HOOK_MAP]="the changed map is not valid",
        [KUI_PACK_HOOK_CHECK]="read-back differs"};
    return (unsigned)r<KUI_PACK_HOOK_RESULTS?text[r]:"internal error";
}
void kui_pack_hook_reader_text(const struct kui_pack_hook *h,enum kui_pack_hook_result r,
    char out[KUI_PACK_HOOK_TEXT]) {
    if(r==KUI_PACK_HOOK_OK)
        snprintf(out,KUI_PACK_HOOK_TEXT,"Standard, hook %s: files %u, spare %u+%u, free %u",
            h->stop?"stop":"pass",(unsigned)h->hooked,(unsigned)h->spare_lba,KUI_PACK_HOOK_SPARE,
            (unsigned)h->free_sectors);
    else snprintf(out,KUI_PACK_HOOK_TEXT,"Standard, hook off: %s",kui_pack_hook_result_text(r));
}
