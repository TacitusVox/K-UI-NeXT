/* SPDX-License-Identifier: GPL-3.0-only */
/* The pack-disc hook's preparation on authored volumes
 * (docs/pack-hook-proof-spec.md, 6.1 and 6.2). No byte of a game is here.
 * The module is included so that the walk's own table of used sectors can be
 * compared, sector by sector, with the one the volume's builder keeps. */
#include "../src/core/pack_hook.c"
#include "../src/apps/pack_hook_stub.inc"
#include <assert.h>

static unsigned checks;
#define CHECK(test) do { ++checks; assert(test); } while(0)
#define S 45000u                    /* The boot session, track 3. */
#define PARTITION 100u
#define CARD 24000u
#define XFER "GINXFER.BIN"
#define XFER_BYTES 8436u

/* ---- An image: tracks, their files, and the card they lie on ---- */

struct track {
    uint32_t start,sectors;
    uint8_t control;                /* The map's bits, without the offset's. */
    uint32_t offset;
    uint32_t cuts[4];               /* File blocks at which an extent ends. */
};
static struct track tracks[8];
static unsigned track_count;
static uint8_t *files[8];           /* From the first block of the first extent. */
static uint8_t card[CARD*512u];
static struct kui_retail_manifest map,original;
static bool expected[2000];         /* Used sectors from S on, by the builder. */
static uint8_t xfer[XFER_BYTES];
static struct kui_pack_hook_code code={XFER,XFER_BYTES,{0},kui_pack_hook_stub,sizeof(kui_pack_hook_stub)};
static struct kui_pack_hook hook;

static uint32_t stride_of(const struct track *t) {
    return t->control&KUI_RETAIL_TRACK_COOKED?2048u:t->control&KUI_RETAIL_TRACK_2336?2336u:
        t->control&KUI_RETAIL_TRACK_2448?2448u:2352u;
}
static uint32_t header_of(const struct track *t) {
    return t->control&KUI_RETAIL_TRACK_COOKED?0u:t->control&KUI_RETAIL_TRACK_2336?8u:
        t->control&KUI_RETAIL_TRACK_MODE2?24u:16u;
}
static uint32_t blocks_of(const struct track *t) {return (t->offset+t->sectors*stride_of(t)+511u)/512u;}
static uint8_t bcd(uint32_t n) {return (uint8_t)(n/10u<<4|n%10u);}
/* The user bytes of one sector in its track's file. */
static uint8_t *user(uint32_t lba) {
    for(unsigned i=0;i<track_count;i++) {
        const struct track *t=&tracks[i];
        if(lba>=t->start && lba<t->start+t->sectors)
            return files[i]+t->offset+(lba-t->start)*stride_of(t)+header_of(t);
    }
    assert(!"a sector outside the image");return NULL;
}
static void image_begin(const struct track *list,unsigned count) {
    for(unsigned i=0;i<8u;i++) {free(files[i]);files[i]=NULL;}
    memcpy(tracks,list,count*sizeof(*list));track_count=count;
    memset(expected,0,sizeof(expected));
    for(unsigned i=0;i<count;i++) {
        const struct track *t=&tracks[i];
        files[i]=malloc(blocks_of(t)*512u);assert(files[i]);
        memset(files[i],0xE5,blocks_of(t)*512u); /* What lies around the track's bytes. */
        for(uint32_t s=0;s<t->sectors;s++) {
            uint8_t *p=files[i]+t->offset+s*stride_of(t);
            memset(p,0,stride_of(t));
            if(header_of(t)==16u) {
                const uint32_t fad=t->start+s+150u;
                memset(p+1,0xff,10);
                p[12]=bcd(fad/4500u);p[13]=bcd(fad/75u%60u);p[14]=bcd(fad%75u);p[15]=1u;
                for(uint32_t b=2064u;b<stride_of(t);b++)p[b]=(uint8_t)(s*7u+b); /* EDC, ECC. */
            }
        }
    }
}
/* Put the files on the card, no two extents next to each other. */
static void image_end(void) {
    memset(card,0xCC,sizeof(card));memset(&map,0,sizeof(map));
    map.card_sectors=map.partition_end=CARD;map.partition_start=PARTITION;
    map.track_count=track_count;map.session_lba=S;map.boot_lba=S+24u;map.boot_bytes=5000u;
    map.storage_transport=KUI_STORAGE_SCI;
    strcpy(map.title,"Authored");strcpy(map.product,"T0000");strcpy(map.bootfile,"1ST_READ.BIN");
    strcpy(map.region,"JUE");
    uint32_t slot=track_count,place=PARTITION+3u;
    for(unsigned i=0;i<track_count;i++) {
        const struct track *t=&tracks[i];
        struct kui_retail_track *to=&map.slots[i].track;
        to->start_lba=t->start;to->end_lba=t->start+t->sectors;
        to->first_extent=(uint16_t)(slot|(t->offset&255u)<<8);
        to->control=(uint8_t)(t->control|(t->offset&256u?KUI_RETAIL_TRACK_OFFSET_HIGH:0u));
        if(!(t->control&4u))continue; /* Audio, listed only. */
        uint32_t at=0u;
        for(unsigned c=0;at<blocks_of(t);c++) {
            const uint32_t end=c<4u && t->cuts[c]?t->cuts[c]:blocks_of(t);
            map.slots[slot].extent=(struct kui_retail_extent){at,place,end-at};
            memcpy(card+place*512u,files[i]+at*512u,(end-at)*512u);
            place+=end-at+5u;at=end;slot++;to->extent_count++;
        }
    }
    map.extent_count=slot-track_count;
    assert(place<20000u);           /* The hook file goes above. */
    assert(kui_retail_manifest_validate(&map)==KUI_GAME_OK);
    original=map;
}

/* ---- A volume in it ---- */

static void both32_put(uint8_t *p,uint32_t v) {
    put32(p,v);p[4]=(uint8_t)(v>>24);p[5]=(uint8_t)(v>>16);p[6]=(uint8_t)(v>>8);p[7]=(uint8_t)v;
}
static void both16_put(uint8_t *p,uint32_t v) {p[0]=p[3]=(uint8_t)v;p[1]=p[2]=(uint8_t)(v>>8);}
static void take(uint32_t lba,uint32_t bytes) {
    for(uint32_t s=0;s<(bytes+2047u)/2048u;s++)
        if(lba+s>=S)expected[lba+s-S]=true;
}
static uint8_t *record(uint8_t *p,uint32_t lba,uint32_t bytes,unsigned flags,const void *name,unsigned length) {
    const unsigned size=33u+length+(length&1u?0u:1u);
    memset(p,0,size);p[0]=(uint8_t)size;both32_put(p+2,lba);both32_put(p+10,bytes);
    p[25]=(uint8_t)flags;both16_put(p+28,1u);p[32]=(uint8_t)length;memcpy(p+33,name,length);
    return p+size;
}
/* A directory with its own two records; its sectors are taken. */
struct dir {uint32_t lba,bytes,sector;uint8_t *at;};
static struct dir dir_begin(uint32_t lba,uint32_t bytes,uint32_t parent) {
    struct dir d={lba,bytes,0u,user(lba)};
    take(lba,bytes);
    d.at=record(d.at,lba,bytes,2u,"\0",1u);
    d.at=record(d.at,parent,2048u,2u,"\1",1u);
    return d;
}
static uint8_t *dir_add(struct dir *d,uint32_t lba,uint32_t bytes,unsigned flags,const char *name) {
    const unsigned length=(unsigned)strlen(name);
    if((size_t)(d->at-user(d->lba+d->sector))+34u+length>2048u) {
        d->sector++;assert(d->sector*2048u<d->bytes);d->at=user(d->lba+d->sector);
    }
    uint8_t *p=d->at;
    d->at=record(p,lba,bytes,flags,name,length);
    return p;
}
static void file_put(struct dir *d,uint32_t lba,uint32_t bytes,const char *name) {
    dir_add(d,lba,bytes,0u,name);take(lba,bytes);
    for(uint32_t b=0;b<bytes;b++)user(lba+b/2048u)[b%2048u]=(uint8_t)(b*13u+lba+1u);
}
static void xfer_put(struct dir *d,uint32_t lba,const char *name) {
    dir_add(d,lba,XFER_BYTES,0u,name);take(lba,XFER_BYTES);
    for(uint32_t b=0;b<XFER_BYTES;b++)user(lba+b/2048u)[b%2048u]=xfer[b];
}
static uint8_t *descriptor(uint32_t lba,unsigned type,uint32_t tables,uint32_t path_bytes,
    uint32_t root,uint32_t root_bytes) {
    uint8_t *d=user(lba);
    take(lba,2048u);d[0]=(uint8_t)type;memcpy(d+1,"CD001",5);d[6]=1u;
    if(type==255u)return d;
    both32_put(d+80,300u);both16_put(d+120,1u);both16_put(d+124,1u);both16_put(d+128,2048u);
    both32_put(d+132,path_bytes);
    const uint32_t each=(path_bytes+2047u)/2048u;
    put32(d+140,tables);take(tables,path_bytes);
    uint8_t m[8];both32_put(m,tables+each);memcpy(d+148,m+4,4);take(tables+each,path_bytes);
    record(d+156,root,root_bytes,2u,"\0",1u);d[881]=1u;
    return d;
}
/* The volume most cases start from. In sectors from S: descriptors 16, 17;
 * path tables 18, 19; root directory 20; boot file 24 to 26; the transfer
 * file 30 to 34; one file 300 to 309. Free, 16 kept at the end of a
 * 400-sector track: 21, 27, 35 (265 of them) and 310 (74). */
static struct dir volume(void) {
    take(S,16u*2048u);
    descriptor(S+16u,1u,S+18u,10u,S+20u,2048u);descriptor(S+17u,255u,0u,0u,0u,0u);
    struct dir root=dir_begin(S+20u,2048u,S+20u);
    file_put(&root,S+24u,5000u,"1ST_READ.BIN;1");
    xfer_put(&root,S+30u,XFER ";1");
    file_put(&root,S+300u,20480u,"DATA.BIN;1");
    return root;
}
#define COOKED (4u|KUI_RETAIL_TRACK_COOKED)
static const struct track plain[4]={
    {0u,40u,COOKED,0u,{0}},{100u,200u,0u,0u,{0}},
    {S,400u,COOKED,0u,{0}},{S+450u,60u,COOKED,300u,{0}}};
static struct dir image(uint8_t control,uint32_t offset) {
    struct track list[4];
    memcpy(list,plain,sizeof(list));
    list[2].control=control;list[2].offset=offset;
    image_begin(list,4u);
    return volume();
}

/* ---- The callbacks ---- */

enum {HOOK_AT=20000u};
static uint32_t bad_sector,cancel_sector,published,publish_at,spoil;
static enum kui_game_metadata_io_result publish_result,blocks_result;
static bool card_fails,blocks_differ;

static int block_read(void *context,uint32_t lba,uint8_t out[512]) {
    (void)context;assert(lba<CARD);memcpy(out,card+lba*512u,512u);return 0;
}
static enum kui_game_metadata_io_result sector_cb(void *context,uint32_t lba,uint8_t out[2048]) {
    static struct kui_retail_image reader;
    assert(context==&bad_sector);
    if(lba==cancel_sector)return KUI_GAME_METADATA_IO_CANCELLED;
    if(lba==bad_sector)return KUI_GAME_METADATA_IO_ERROR;
    assert(kui_retail_image_init(&reader,&original,block_read,NULL)==KUI_GAME_OK);
    return kui_retail_image_read(&reader,lba,1u,KUI_GAME_SECTOR_MODE1,out,2048u)==KUI_GAME_OK?
        KUI_GAME_METADATA_IO_OK:KUI_GAME_METADATA_IO_ERROR;
}
static enum kui_game_metadata_io_result blocks_cb(void *context,uint32_t track,uint32_t block,
    uint32_t count,uint8_t *out) {
    assert(context==&bad_sector && track<track_count && block+count<=blocks_of(&tracks[track]));
    memcpy(out,files[track]+block*512u,count*512u);
    if(blocks_differ)out[700]^=1u;
    return blocks_result;
}
static enum kui_game_metadata_io_result publish_cb(void *context,const struct kui_retail_manifest *m,
    const uint8_t *data,uint32_t bytes,uint32_t *lba) {
    assert(context==&bad_sector && !memcmp(m,&original,sizeof(*m)));
    published++;
    if(publish_result!=KUI_GAME_METADATA_IO_OK)return publish_result;
    if(publish_at>=HOOK_AT)memcpy(card+publish_at*512u,data,bytes);
    if(spoil)card[publish_at*512u+spoil]^=1u;
    *lba=publish_at;
    return KUI_GAME_METADATA_IO_OK;
}
static enum kui_game_metadata_io_result card_cb(void *context,uint32_t lba,uint8_t out[512]) {
    assert(context==&bad_sector);
    block_read(NULL,lba,out);
    return card_fails?KUI_GAME_METADATA_IO_ERROR:KUI_GAME_METADATA_IO_OK;
}
static const struct kui_pack_hook_ops ops={&bad_sector,sector_cb,blocks_cb,publish_cb,card_cb};
static void faults_clear(void) {
    bad_sector=cancel_sector=UINT32_MAX;published=spoil=0u;publish_at=HOOK_AT;
    publish_result=blocks_result=KUI_GAME_METADATA_IO_OK;card_fails=blocks_differ=false;
}
static enum kui_pack_hook_result read_hook(void) {
    kui_pack_hook_free(&hook);
    enum kui_pack_hook_result r=kui_pack_hook_read(&hook,&ops,&code,&map,S+30u,true);
    CHECK(!memcmp(&map,&original,sizeof(map)));
    return r;
}
static enum kui_pack_hook_result fresh(void) {faults_clear();image_end();return read_hook();}

/* The walk alone, its table against the builder's. */
static void walk_matches(void) {
    faults_clear();image_end();
    static struct kui_pack_hook h;static struct walk w;
    memset(&h,0,sizeof(h));
    const uint32_t end=map.slots[map.track_count-1u].track.end_lba;
    w=(struct walk){.hook=&h,.ops=&ops,.map=&map,.name=XFER,.first=S,.end=end};
    w.used=calloc((end-S+7u)/8u,1u);w.directories=malloc(KUI_PACK_HOOK_DIRECTORIES*sizeof(*w.directories));
    CHECK(walk(&w)==KUI_PACK_HOOK_OK);
    for(uint32_t s=0;s<end-S;s++)CHECK(is_used(&w,S+s)==expected[s]);
    free(w.used);free(w.directories);
}

/* ---- 6.1 ---- */

static void walks(void) {
    image(COOKED,0u);walk_matches();
    CHECK(fresh()==KUI_PACK_HOOK_OK);
    CHECK(hook.directories==1u && hook.records==5u && hook.copy_count==1u && hook.hooked==1u);
    CHECK(hook.copies[0].lba==S+30u && hook.copies[0].known);
    CHECK(hook.free_lba==S+35u && hook.free_sectors==265u && hook.free_track==2u && hook.free_sector_bytes==2048u);
    CHECK(hook.spare_lba==S+35u+100u+16u && hook.slots_before==7u);

    /* Three levels; the second directory has two sectors, the copy's record
     * in the second one. An empty file with an impossible place, a file that
     * ends on a sector, and a copy that is not the known file. */
    struct dir root=image(COOKED,0u);
    dir_add(&root,S+40u,4096u,2u,"DEMO");
    struct dir demo=dir_begin(S+40u,4096u,S+20u);
    dir_add(&demo,S+45u,2048u,2u,"DEEP");
    for(unsigned i=0;i<45u;i++) {
        char name[16];snprintf(name,sizeof(name),"EMPTY%02u.TXT;1",i);
        dir_add(&demo,i?0u:900000u,0u,0u,name);
    }
    CHECK(demo.sector==1u);
    xfer_put(&demo,S+50u,"ginxfer.bin");
    struct dir deep=dir_begin(S+45u,2048u,S+40u);
    file_put(&deep,S+60u,4096u,"EXACT.DAT;1");
    file_put(&deep,S+70u,XFER_BYTES,XFER ";1");
    file_put(&deep,S+80u,100u,"GINXFER.BIN;2"); /* Another version: another name. */
    walk_matches();
    CHECK(fresh()==KUI_PACK_HOOK_OK);
    CHECK(hook.directories==3u && hook.records==6u+2u+1u+45u+1u+5u);
    CHECK(hook.copy_count==3u && hook.hooked==2u && hook.run_count==3u);
    CHECK(hook.copies[1].lba==S+50u && hook.copies[1].known && hook.copies[2].lba==S+70u && !hook.copies[2].known);
    CHECK(hook.runs[1].lba==S+54u && hook.free_lba==S+81u && hook.free_sectors==219u);

    /* A supplementary descriptor with its own tree, which names the same
     * transfer file again. */
    image(COOKED,0u);
    memset(user(S+17u),0,2048u);
    descriptor(S+17u,2u,S+21u,3000u,S+36u,2048u);descriptor(S+18u,255u,0u,0u,0u,0u);
    descriptor(S+16u,1u,S+27u,10u,S+20u,2048u);expected[19]=false;
    struct dir second=dir_begin(S+36u,2048u,S+36u);
    dir_add(&second,S+30u,XFER_BYTES,0u,XFER ";1");
    file_put(&second,S+100u,2049u,"ONLY.HERE");
    walk_matches();
    CHECK(fresh()==KUI_PACK_HOOK_OK && hook.directories==2u && hook.copy_count==1u && hook.hooked==1u);
    CHECK(hook.free_lba==S+102u && hook.free_sectors==198u);
}

static uint8_t *root_record(unsigned index) {
    uint8_t *p=user(S+20u);
    while(index--)p+=p[0];
    return p;
}
static void gives_up(void) {
    struct {enum kui_pack_hook_result want;unsigned at;} const cases[]={
        {KUI_PACK_HOOK_RECORD,1},{KUI_PACK_HOOK_RECORD,2},{KUI_PACK_HOOK_RECORD,3},{KUI_PACK_HOOK_RECORD,4},
        {KUI_PACK_HOOK_RECORD,5},{KUI_PACK_HOOK_RECORD,6},{KUI_PACK_HOOK_RECORD,7},{KUI_PACK_HOOK_RECORD,8},
        {KUI_PACK_HOOK_RECORD,9},{KUI_PACK_HOOK_EXTENT,10},{KUI_PACK_HOOK_EXTENT,11},{KUI_PACK_HOOK_EXTENT,12},
        {KUI_PACK_HOOK_DIRECTORY,13},{KUI_PACK_HOOK_DIRECTORY,14},{KUI_PACK_HOOK_EXTENT,15},{KUI_PACK_HOOK_LEVEL,16},
        {KUI_PACK_HOOK_DESCRIPTOR,17},{KUI_PACK_HOOK_DESCRIPTOR,18},{KUI_PACK_HOOK_DESCRIPTOR,19},
        {KUI_PACK_HOOK_DESCRIPTOR,20},{KUI_PACK_HOOK_DESCRIPTOR,21},{KUI_PACK_HOOK_EXTENT,22},
        {KUI_PACK_HOOK_DESCRIPTOR,23},{KUI_PACK_HOOK_READ,24},{KUI_PACK_HOOK_CANCELLED,25},{KUI_PACK_HOOK_DESCRIPTOR,26}};
    for(size_t i=0;i<sizeof(cases)/sizeof(cases[0]);i++) {
        struct dir root=image(COOKED,0u);
        uint8_t *file=root_record(4u),*volume_at=user(S+16u); /* DATA.BIN */
        switch(cases[i].at) {
        case 1:file[1]=1u;break;                        /* An extended attribute. */
        case 2:file[26]=1u;break;                       /* An interleave. */
        case 3:file[27]=1u;break;
        case 4:file[25]=0x80u;break;                    /* More extents follow. */
        case 5:file[9]^=1u;break;                       /* The two byte orders differ. */
        case 6:file[0]=35u;break;                       /* An odd length. */
        case 7:file[32]=0u;break;                       /* No name. */
        case 8:file[0]=250u;file[32]=230u;break;        /* A name past its record. */
        case 9:root.at[100]=1u;break;                   /* Bytes after the last record. */
        case 10:both32_put(file+2,S+395u);break;        /* Past the track's end. */
        case 11:both32_put(file+2,150u);break;          /* In an audio track. */
        case 12:both32_put(file+2,UINT32_MAX-3u);break; /* Wraps. */
        case 13:dir_add(&root,S+40u,256u*1024u+2048u,2u,"BIG");break;
        case 14:dir_add(&root,S+40u,0u,2u,"NONE");break;
        case 15:dir_add(&root,S+420u,2048u,2u,"GAP");break;
        case 16:dir_add(&root,S+40u,2048u,2u,"CHILD");  /* Its child is the root. */
            {struct dir d=dir_begin(S+40u,2048u,S+20u);dir_add(&d,S+20u,2048u,2u,"PARENT");}break;
        case 17:volume_at[1]='X';break;
        case 18:volume_at[0]=3u;break;                  /* A partition descriptor. */
        case 19:both16_put(volume_at+128,512u);break;
        case 20:volume_at[156+32]=2u;break;             /* A root record with a name. */
        case 21:memset(volume_at+140,0,4);break;        /* No path table. */
        case 22:put32(volume_at+144,S+449u);break;      /* The optional one, in a gap. */
        case 23:memset(user(S+17u),0,2048u);break;      /* No terminator. */
        case 24:case 25:break;
        case 26:volume_at[6]=2u;break;
        }
        faults_clear();image_end();
        if(cases[i].at==24u)bad_sector=S+20u;
        if(cases[i].at==25u)cancel_sector=S+20u;
        CHECK(read_hook()==cases[i].want);
        CHECK(!hook.data && !hook.spare_lba);
    }
    /* No terminator within 16 descriptors. */
    image(COOKED,0u);
    for(uint32_t i=0;i<16u;i++) {memset(user(S+16u+i),0,2048u);descriptor(S+16u+i,1u,S+40u,10u,S+42u,2048u);}
    dir_begin(S+42u,2048u,S+42u);
    CHECK(fresh()==KUI_PACK_HOOK_DESCRIPTOR);

    /* Eight levels are walked, nine are not. */
    for(unsigned levels=8u;levels<=9u;levels++) {
        struct dir at=image(COOKED,0u);
        for(uint32_t level=2u;level<=levels;level++) {
            dir_add(&at,S+40u+level,2048u,2u,"NEXT");at=dir_begin(S+40u+level,2048u,at.lba);
        }
        CHECK(fresh()==(levels==8u?KUI_PACK_HOOK_OK:KUI_PACK_HOOK_LEVEL));
        CHECK(hook.directories==8u);
    }
    /* 1,024 directories, and one more; then 8,192 records, and one more.
     * One sector stands for them all: the walk counts what it visits. */
    for(unsigned extra=0;extra<2u;extra++) {
        struct dir root=image(COOKED,0u);
        both32_put(user(S+16u)+156+10,50u*2048u);
        dir_add(&root,S+100u,50u*2048u,2u,"MANY");
        both32_put(user(S+16u)+156+10,2048u);
        struct dir many=dir_begin(S+100u,50u*2048u,S+20u);
        for(unsigned i=0;i<1022u+extra;i++) {char name[8];snprintf(name,sizeof(name),"D%04u",i);dir_add(&many,S+90u,2048u,2u,name);}
        dir_begin(S+90u,2048u,S+100u);
        CHECK(fresh()==(extra?KUI_PACK_HOOK_COUNT:KUI_PACK_HOOK_OK));
        CHECK(hook.directories==1024u);
    }
    for(unsigned extra=0;extra<2u;extra++) {
        /* 6 records in the root, 2 + 199 + 25 in MANY, and 199 visits to a
         * directory of 40. */
        struct dir root=image(COOKED,0u);
        dir_add(&root,S+100u,10u*2048u,2u,"MANY");
        struct dir many=dir_begin(S+100u,10u*2048u,S+20u);
        for(unsigned i=0;i<199u;i++) {char name[8];snprintf(name,sizeof(name),"D%04u",i);dir_add(&many,S+90u,2048u,2u,name);}
        struct dir one=dir_begin(S+90u,2048u,S+100u);
        for(unsigned i=0;i<38u;i++) {char name[8];snprintf(name,sizeof(name),"F%04u",i);dir_add(&one,0u,0u,0u,name);}
        for(unsigned i=0;i<25u+extra;i++) {char name[8];snprintf(name,sizeof(name),"E%04u",i);dir_add(&many,0u,0u,0u,name);}
        CHECK(fresh()==(extra?KUI_PACK_HOOK_COUNT:KUI_PACK_HOOK_OK));
        CHECK(hook.records==8192u+extra);
    }
}

static void transfer_files(void) {
    /* The root copy is another file; its free space is still recorded. */
    image(COOKED,0u);user(S+32u)[9]^=1u;
    CHECK(fresh()==KUI_PACK_HOOK_UNKNOWN && hook.copy_count==1u && !hook.hooked && hook.free_sectors==265u && !hook.data);
    image(COOKED,0u);both32_put(root_record(3u)+10,XFER_BYTES-1u);
    CHECK(fresh()==KUI_PACK_HOOK_UNKNOWN);
    /* Four copies are hooked, five are not. */
    for(unsigned n=4u;n<=5u;n++) {
        struct dir root=image(COOKED,0u);
        dir_add(&root,S+40u,2048u,2u,"MORE");
        struct dir more=dir_begin(S+40u,2048u,S+20u);
        for(unsigned i=1;i<n;i++) {
            char name[8];snprintf(name,sizeof(name),"D%u",i);
            dir_add(&more,S+40u+i,2048u,2u,name);
            struct dir d=dir_begin(S+40u+i,2048u,S+40u);xfer_put(&d,S+45u+5u*i,XFER);
        }
        CHECK(fresh()==(n==4u?KUI_PACK_HOOK_OK:KUI_PACK_HOOK_MANY));
        CHECK(hook.hooked==n && hook.run_count==(n==4u?5u:0u) && hook.free_sectors);
    }
}

static void free_runs(void) {
    /* A session of data tracks: the volume's; one that follows it without a
     * gap; an audio track and a mode 2 track, both far larger; another. */
    const struct track list[7]={{0u,40u,COOKED,0u,{0}},{100u,20u,0u,0u,{0}},
        {S,130u,COOKED,0u,{0}},{S+130u,150u,4u,0u,{0}},{S+300u,900u,0u,0u,{0}},
        {S+1250u,400u,4u|KUI_RETAIL_TRACK_MODE2,0u,{0}},{S+1700u,140u,4u|KUI_RETAIL_TRACK_2448,0u,{0}}};
    for(unsigned n=5u;n<=7u;n++) {
        image_begin(list,n);volume();
        /* DATA.BIN at 300 is in the audio track here: move it. */
        both32_put(root_record(4u)+2,S+36u);memset(expected+300,0,10);take(S+36u,20480u);
        CHECK(fresh()==KUI_PACK_HOOK_OK);
        /* Volume: 46 to 113, 68 of them. Next track: 146 to 263, 118. The
         * two are never one run. The last: 1716 to 1823, 108. */
        CHECK(hook.free_lba==S+146u && hook.free_sectors==118u && hook.free_track==3u && hook.free_sector_bytes==2352u);
        CHECK(hook.spare_lba==S+146u+27u+16u);
        /* Without that one the choice goes to the next in size. */
        user(S+146u+27u+63u)[2047]=1u;
        CHECK(fresh()==KUI_PACK_HOOK_OK && hook.free_lba==S+146u && hook.free_sectors==118u);
        CHECK(hook.spare_lba==(n==7u?S+1716u+22u+16u:S+46u+2u+16u));
    }
    /* The largest run is not zero, or has a sector that does not read. */
    for(unsigned way=0;way<2u;way++) {
        image(COOKED,0u);
        if(!way)user(S+135u)[0]=1u;     /* The window's first byte. */
        faults_clear();image_end();
        if(way)bad_sector=S+135u+63u;   /* Its last sector. */
        CHECK(read_hook()==KUI_PACK_HOOK_OK);
        CHECK(hook.free_lba==S+35u && hook.free_sectors==265u && hook.spare_lba==S+310u+5u+16u);
        bad_sector=S+135u;cancel_sector=S+136u;
        CHECK(read_hook()==KUI_PACK_HOOK_OK); /* Left at the first bad one. */
        bad_sector=UINT32_MAX;
        if(way)CHECK(read_hook()==KUI_PACK_HOOK_CANCELLED);
    }
    /* Neither run has 64 zero sectors: a file leaves 63 of the second. */
    for(unsigned bytes=10u*2048u;bytes<=11u*2048u;bytes+=2048u) {
        struct dir root=image(COOKED,0u);
        file_put(&root,S+310u,bytes,"MORE.BIN;1");user(S+150u)[77]=1u;
        CHECK(fresh()==(bytes==10u*2048u?KUI_PACK_HOOK_OK:KUI_PACK_HOOK_NO_SPACE));
        CHECK(hook.free_sectors==265u && hook.spare_lba==(bytes==10u*2048u?S+320u+16u:0u));
    }
}

/* ---- 6.2 ---- */

static void sector_and_pattern(void) {
    uint8_t out[2048],from[2048];
    for(unsigned i=0;i<2048u;i++)from[i]=(uint8_t)(i*31u+7u);
    from[0]=0u;from[1]=0xB0u;
    CHECK(kui_pack_hook_sector(from,kui_pack_hook_stub,sizeof(kui_pack_hook_stub),45301u,true,out));
    CHECK(out[0]==0x7Eu && out[1]==0xA0u && !memcmp(out+2,from+2,242u));
    for(unsigned i=244u;i<256u;i++)CHECK(!out[i]);
    CHECK(!memcmp(out+256,kui_pack_hook_stub,4u));
    static const uint8_t block[32]={'K','P','H','1',0xF5,0xB0,0,0,32,0,0,0,0x26,0xF9,0x50,0x4B,
        1,0,0,0,0,0,0,2,0,0,1,0,0,0,0,0};
    CHECK(!memcmp(out+260,block,32u));
    CHECK(!memcmp(out+292,kui_pack_hook_stub+36,sizeof(kui_pack_hook_stub)-36u));
    for(unsigned i=256u+sizeof(kui_pack_hook_stub);i<2048u;i++)CHECK(!out[i]);
    CHECK(kui_pack_hook_sector(from,kui_pack_hook_stub,sizeof(kui_pack_hook_stub),45301u,false,out) && !out[260+16]);

    uint8_t large[1537];memset(large,0x5A,sizeof(large));
    CHECK(kui_pack_hook_sector(from,large,1536u,150u,true,out) && out[0x6FF]==0x5Au && !out[0x700]);
    CHECK(!kui_pack_hook_sector(from,large,1537u,150u,true,out) && !out[0] && !out[256]);
    from[1]=0xA0u;
    CHECK(!kui_pack_hook_sector(from,kui_pack_hook_stub,sizeof(kui_pack_hook_stub),150u,true,out));

    uint64_t want=UINT64_C(0x4B504831)+45301u; /* By addition alone. */
    for(uint32_t w=0;w<32u*512u;w++) {
        CHECK(kui_pack_hook_pattern(45301u,w)==want);
        want=(want+UINT64_C(0x9E3779B1))%(UINT64_C(1)<<32);
    }
}

/* What the game will read, sector by sector, against the image. */
static void every_sector(void) {
    static struct kui_retail_image reader;
    uint8_t got[2048],want[2048];
    CHECK(kui_retail_manifest_validate(&map)==KUI_GAME_OK);
    CHECK(kui_retail_image_init(&reader,&map,block_read,NULL)==KUI_GAME_OK);
    unsigned replaced=0;
    for(unsigned t=0;t<track_count;t++) {
        CHECK(kui_retail_track_file_offset(&map.slots[t].track)==tracks[t].offset);
        if(!(tracks[t].control&4u))continue;
        for(uint32_t s=0;s<tracks[t].sectors;s++) {
            const uint32_t lba=tracks[t].start+s;
            memcpy(want,user(lba),2048u);
            for(uint32_t i=0;i<hook.copy_count;i++)if(hook.copies[i].known && lba==hook.copies[i].lba+4u) {
                CHECK(kui_pack_hook_sector(user(lba),kui_pack_hook_stub,sizeof(kui_pack_hook_stub),
                    hook.spare_lba+150u,hook.stop,want));replaced++;
            }
            if(lba>=hook.spare_lba && lba<hook.spare_lba+32u) {
                for(uint32_t w=0;w<512u;w++)
                    put32(want+4u*w,kui_pack_hook_pattern(hook.spare_lba+150u,(lba-hook.spare_lba)*512u+w));
                replaced++;
            }
            CHECK(kui_retail_image_read(&reader,lba,1u,KUI_GAME_SECTOR_MODE1,got,2048u)==KUI_GAME_OK);
            CHECK(!memcmp(got,want,2048u));
        }
    }
    CHECK(replaced==hook.hooked+32u);
}
static void applied(uint32_t slots,uint32_t blocks) {
    CHECK(kui_pack_hook_apply(&hook,&ops,&map,slots)==KUI_PACK_HOOK_OK);
    CHECK(published==1u && hook.slots_after==slots && hook.blocks==blocks && hook.card_lba==HOOK_AT);
    CHECK(map.track_count+map.extent_count==slots);
    every_sector();
}
static void formats(void) {
    /* Slots before: 4 tracks, 3 extents. A copy's sector and the spare run
     * inside one extent add 2 each. */
    image(COOKED,0u);CHECK(fresh()==KUI_PACK_HOOK_OK);applied(11u,4u+128u);
    image(COOKED,300u);CHECK(fresh()==KUI_PACK_HOOK_OK);applied(11u,5u+129u);
    image(COOKED,511u);CHECK(fresh()==KUI_PACK_HOOK_OK);applied(11u,5u+129u);
    /* Raw: sector 34 is bytes 79,968 to 82,320, blocks 156 to 160. Sectors
     * 151 to 182 are 355,152 to 430,416, blocks 693 to 840. */
    image(4u,0u);CHECK(fresh()==KUI_PACK_HOOK_OK);applied(11u,5u+148u);
    image(4u,301u);CHECK(fresh()==KUI_PACK_HOOK_OK);applied(11u,6u+148u); /* Bytes 80,269 and 355,453 on. */
    /* 2,448: 83,232 to 85,680, blocks 162 to 167; 369,648 to 447,984,
     * blocks 721 to 874. */
    image(4u|KUI_RETAIL_TRACK_2448,0u);CHECK(fresh()==KUI_PACK_HOOK_OK);applied(11u,6u+154u);
}
static void extents(void) {
    /* Track 3 whole; the copy's blocks are 136 to 139, the spare 604 to 731.
     * Its extents afterwards, by hand; the rest of the map has 6 slots. */
    static const struct {uint32_t cuts[4],after;} cases[]={
        {{0},5u},
        {{604u},5u},        /* The spare run starts an extent. */
        {{732u},5u},        /* It ends one. */
        {{650u},5u},        /* It lies across two. */
        {{604u,732u},5u},   /* It is one. */
        {{610u,650u,700u},5u},
        {{136u,137u,139u,140u},5u},
        {{300u},6u},        /* A cut that touches neither. */
        {{100u,138u,300u,700u},7u}};
    for(size_t i=0;i<sizeof(cases)/sizeof(cases[0]);i++) {
        image(COOKED,0u);memcpy(tracks[2].cuts,cases[i].cuts,sizeof(tracks[2].cuts));
        CHECK(fresh()==KUI_PACK_HOOK_OK);applied(6u+cases[i].after,132u);
        /* The file blocks of the track after it did not move. */
        const struct kui_retail_extent *last=&map.slots[map.track_count+map.extent_count-1u].extent;
        CHECK(!last->file_block && last->blocks==blocks_of(&tracks[3]));
    }
    /* Raw sectors: the run's blocks 693 to 840 across a cut, and one inside
     * the first block's own sector. */
    image(4u,0u);tracks[2].cuts[0]=158u;tracks[2].cuts[1]=700u;
    CHECK(fresh()==KUI_PACK_HOOK_OK);applied(6u+5u,153u);

    /* Two tracks: a second copy in track 4, which starts at an odd offset.
     * Three runs in all: 5 extents in track 3, 3 in track 4. */
    struct dir root=image(COOKED,0u);
    dir_add(&root,S+40u,2048u,2u,"TWO");
    struct dir two=dir_begin(S+40u,2048u,S+20u);xfer_put(&two,S+470u,XFER);
    CHECK(fresh()==KUI_PACK_HOOK_OK && hook.run_count==3u && hook.runs[1].track==3u);
    applied(4u+1u+5u+3u,4u+5u+128u);
}
static void protected_places(void) {
    /* The copy's fifth sector at the end of the last track: its last file
     * block is the track's. */
    for(unsigned gap=0;gap<2u;gap++) {
        struct dir root=image(COOKED,0u);
        dir_add(&root,S+40u,2048u,2u,"TWO");
        struct dir two=dir_begin(S+40u,2048u,S+20u);xfer_put(&two,S+505u-gap,XFER);
        CHECK(fresh()==(gap?KUI_PACK_HOOK_OK:KUI_PACK_HOOK_PLACE));
    }
    /* The boot file next to it: apart where sectors are whole blocks, the
     * same block where they are raw. */
    for(unsigned raw=0;raw<2u;raw++) {
        image(raw?4u:COOKED,0u);faults_clear();image_end();
        map.boot_lba=S+35u;original=map;
        CHECK(read_hook()==(raw?KUI_PACK_HOOK_PLACE:KUI_PACK_HOOK_OK));
        map.boot_lba=S+34u;original=map;
        CHECK(read_hook()==KUI_PACK_HOOK_PLACE);
    }
    /* A mode 2 track is never changed. */
    struct track list[5];memcpy(list,plain,sizeof(plain));
    list[4]=(struct track){S+600u,60u,4u|KUI_RETAIL_TRACK_MODE2,0u,{0}};
    image_begin(list,5u);struct dir root=volume();
    dir_add(&root,S+610u,XFER_BYTES,0u,"GINXFER.BIN");take(S+610u,XFER_BYTES);
    faults_clear();image_end();
    static struct kui_pack_hook h;
    memset(&h,0,sizeof(h));h.runs[0].lba=S+614u;h.runs[0].sectors=1u;
    CHECK(!run_place(&map,&h.runs[0]));
}
static void failures(void) {
    static struct kui_retail_manifest before;
    for(unsigned way=0;way<10u;way++) {
        static const enum kui_pack_hook_result want[10]={KUI_PACK_HOOK_SLOTS,KUI_PACK_HOOK_PUBLISH,
            KUI_PACK_HOOK_CANCELLED,KUI_PACK_HOOK_MAP,KUI_PACK_HOOK_CHECK,KUI_PACK_HOOK_CHECK,
            KUI_PACK_HOOK_CHECK,KUI_PACK_HOOK_CHECK,KUI_PACK_HOOK_MAP,KUI_PACK_HOOK_MAP};
        /* Raw and at 301, the runs' outer blocks hold user bytes of both
         * neighbours. */
        image(way==5u || way==6u?4u:COOKED,way==5u || way==6u?301u:0u);
        CHECK(fresh()==KUI_PACK_HOOK_OK);
        if(way==1u)publish_result=KUI_GAME_METADATA_IO_ERROR;
        if(way==2u)publish_result=KUI_GAME_METADATA_IO_CANCELLED;
        if(way==3u)publish_at=PARTITION+3u;         /* On a track's file. */
        if(way==4u)spoil=100u;                      /* A byte of the prepared sector. */
        if(way==5u)spoil=90u;                       /* A byte of the raw sector before it. */
        if(way==6u)spoil=6u*512u-1u;                /* The sector after it. */
        if(way==7u)card_fails=true;
        if(way==8u) {map.reader=KUI_RETAIL_READER_ASYNC;original=map;} /* Not a foreground map. */
        if(way==9u)publish_at=PARTITION-1u;         /* Outside the partition. */
        before=map;
        CHECK(kui_pack_hook_apply(&hook,&ops,&map,way?11u:10u)==want[way]);
        CHECK(!memcmp(&map,&before,sizeof(map)) && published==(way?1u:0u) && !hook.slots_after);
    }
    /* The reading part's own: the track's blocks fail, or are not the sector. */
    image(COOKED,0u);faults_clear();image_end();blocks_result=KUI_GAME_METADATA_IO_ERROR;
    CHECK(read_hook()==KUI_PACK_HOOK_BLOCKS);
    blocks_result=KUI_GAME_METADATA_IO_CANCELLED;CHECK(read_hook()==KUI_PACK_HOOK_CANCELLED);
    blocks_result=KUI_GAME_METADATA_IO_OK;blocks_differ=true;CHECK(read_hook()==KUI_PACK_HOOK_BLOCKS);
    CHECK(kui_pack_hook_apply(&(struct kui_pack_hook){0},&ops,&map,64u)==KUI_PACK_HOOK_ARGUMENT);
    /* A stub that does not fit ends the preparation too. */
    static uint8_t large[1537];
    blocks_differ=false;code.stub=large;code.stub_bytes=sizeof(large);
    CHECK(read_hook()==KUI_PACK_HOOK_ARGUMENT);
    code.stub=kui_pack_hook_stub;code.stub_bytes=sizeof(kui_pack_hook_stub);
}
static void texts(void) {
    char out[KUI_PACK_HOOK_TEXT];
    kui_pack_hook_free(&hook);
    hook=(struct kui_pack_hook){.stop=true,.hooked=1u,.spare_lba=123456u,.free_sectors=400000u};
    kui_pack_hook_reader_text(&hook,KUI_PACK_HOOK_OK,out);
    CHECK(!strcmp(out,"Standard, hook stop: files 1, spare 123456+32, free 400000"));
    hook.stop=false;hook.hooked=4u;hook.free_sectors=504150u;
    kui_pack_hook_reader_text(&hook,KUI_PACK_HOOK_OK,out);
    CHECK(!strcmp(out,"Standard, hook pass: files 4, spare 123456+32, free 504150"));
    for(unsigned r=1;r<KUI_PACK_HOOK_RESULTS;r++) {
        const char *why=kui_pack_hook_result_text((enum kui_pack_hook_result)r);
        CHECK(why && strlen(why)<=42u);
        kui_pack_hook_reader_text(&hook,(enum kui_pack_hook_result)r,out);
        CHECK(!strncmp(out,"Standard, hook off: ",20u) && !strcmp(out+20,why));
    }
}

int main(void) {
    for(unsigned i=0;i<XFER_BYTES;i++)xfer[i]=(uint8_t)(i*29u+3u);
    /* The authored fifth sector: 244 bytes that start with the known two
     * instructions. */
    static const uint8_t start[4]={0x00,0xB0,0x09,0x00};
    memcpy(xfer+8192,start,4);
    struct kui_sha256 sha;kui_sha256_init(&sha);kui_sha256_update(&sha,xfer,sizeof(xfer));
    kui_sha256_digest(&sha,code.sha256);
    walks();gives_up();transfer_files();free_runs();
    sector_and_pattern();formats();extents();protected_places();failures();texts();
    kui_pack_hook_free(&hook);
    for(unsigned i=0;i<8u;i++)free(files[i]);
    printf("PASS pack hook preparation: %u checks\n",checks);
    return 0;
}
