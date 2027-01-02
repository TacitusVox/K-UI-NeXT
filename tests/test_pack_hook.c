/* SPDX-License-Identifier: GPL-3.0-only */
/* The pack-disc hook's preparation on authored images
 * (docs/pack-quake3-background-spec.md, 7.2). No byte of a game is here. */
#include "../src/core/pack_hook.c"
#include "../src/apps/pack_hook_stub.inc"
#include <assert.h>
#include <stdio.h>

static unsigned checks;
#define CHECK(test) do { ++checks; assert(test); } while(0)
#define S 45000u                    /* The boot session, track 3. */
#define PARTITION 100u
#define CARD 24000u

/* ---- An image: tracks, their files, and the card they lie on ---- */

struct track {
    uint32_t start,sectors;
    uint8_t control;                /* The map's bits, without the offset's. */
    uint32_t offset;
    uint32_t cuts[130];             /* File blocks at which an extent ends, then zeros. */
};
static struct track tracks[8];
static unsigned track_count;
static uint8_t *files[8];           /* From the first block of the first extent. */
static uint8_t card[CARD*512u];
static struct kui_retail_manifest map,original;
static struct kui_pack_hook hook;
static uint8_t prepared[2048];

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
    for(unsigned i=0;i<count;i++) {
        const struct track *t=&tracks[i];
        files[i]=malloc(blocks_of(t)*512u);assert(files[i]);
        memset(files[i],0xE5,blocks_of(t)*512u); /* What lies around the track's bytes. */
        for(uint32_t s=0;s<t->sectors;s++) {
            uint8_t *p=files[i]+t->offset+s*stride_of(t);
            /* No two sectors are alike, nor the raw ones' outer bytes. */
            for(uint32_t b=0;b<stride_of(t);b++)p[b]=(uint8_t)((t->start+s)*7u+b*13u+(t->start+s)/256u+b/256u);
            if(header_of(t)==16u) {
                const uint32_t fad=t->start+s+150u;
                p[0]=p[11]=0u;memset(p+1,0xff,10);
                p[12]=bcd(fad/4500u);p[13]=bcd(fad/75u%60u);p[14]=bcd(fad%75u);p[15]=1u;
            }
        }
    }
}
/* The map as the image reader takes more than 64 slots of it. */
static const struct kui_retail_manifest *standard(const struct kui_retail_manifest *m) {
    static struct kui_retail_manifest copy;
    copy=*m;copy.reader=KUI_RETAIL_READER_STANDARD;return &copy;
}
/* Put the files on the card, no two extents next to each other. */
static void image_end(void) {
    memset(card,0xCC,sizeof(card));memset(&map,0,sizeof(map));
    map.card_sectors=map.partition_end=CARD;map.partition_start=PARTITION;
    map.track_count=track_count;map.session_lba=S;map.boot_lba=S+24u;map.boot_bytes=5000u;
    map.storage_transport=KUI_STORAGE_SCI;map.reader=KUI_RETAIL_READER_ASYNC;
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
            const uint32_t end=t->cuts[c]?t->cuts[c]:blocks_of(t);
            map.slots[slot].extent=(struct kui_retail_extent){at,place,end-at};
            memcpy(card+place*512u,files[i]+at*512u,(end-at)*512u);
            place+=end-at+5u;at=end;slot++;to->extent_count++;
        }
    }
    map.extent_count=slot-track_count;
    assert(place<20000u);           /* The hook file goes above. */
    assert(kui_retail_manifest_validate(standard(&map))==KUI_GAME_OK);
    original=map;
}

#define COOKED (4u|KUI_RETAIL_TRACK_COOKED)
#define AT (S+34u)                  /* The sector most cases replace. */
static const struct track plain[4]={
    {0u,40u,COOKED,0u,{0}},{100u,200u,0u,0u,{0}},
    {S,400u,COOKED,0u,{0}},{S+450u,60u,COOKED,300u,{0}}};
static void image(uint8_t control,uint32_t offset) {
    struct track list[4];
    memcpy(list,plain,sizeof(list));
    list[2].control=control;list[2].offset=offset;
    image_begin(list,4u);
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
    assert(kui_retail_image_init(&reader,standard(&original),block_read,NULL)==KUI_GAME_OK);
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
static enum kui_pack_hook_result read_hook(uint32_t lba) {
    enum kui_pack_hook_result r=kui_pack_hook_read(&hook,&ops,&map,lba,prepared);
    CHECK(!memcmp(&map,&original,sizeof(map)));
    return r;
}
static enum kui_pack_hook_result fresh(uint32_t lba) {faults_clear();image_end();return read_hook(lba);}

/* ---- The map ---- */

/* What the game will read, sector by sector, against the image. */
static void every_sector(void) {
    static struct kui_retail_image reader;
    uint8_t got[2048];
    CHECK(kui_retail_manifest_validate(standard(&map))==KUI_GAME_OK);
    CHECK(kui_retail_image_init(&reader,standard(&map),block_read,NULL)==KUI_GAME_OK);
    unsigned replaced=0;
    for(unsigned t=0;t<track_count;t++) {
        CHECK(kui_retail_track_file_offset(&map.slots[t].track)==tracks[t].offset);
        if(!(tracks[t].control&4u))continue;
        for(uint32_t s=0;s<tracks[t].sectors;s++) {
            const uint32_t lba=tracks[t].start+s;
            CHECK(kui_retail_image_read(&reader,lba,1u,KUI_GAME_SECTOR_MODE1,got,2048u)==KUI_GAME_OK);
            CHECK(!memcmp(got,lba==hook.lba?prepared:user(lba),2048u));
            replaced+=lba==hook.lba;
        }
    }
    CHECK(replaced==1u);
}
static void applied(uint32_t slots,uint32_t blocks) {
    CHECK(kui_pack_hook_apply(&hook,&ops,&map,slots)==KUI_PACK_HOOK_OK);
    CHECK(published==1u && hook.slots_after==slots && hook.blocks==blocks && hook.card_lba==HOOK_AT);
    CHECK(map.track_count+map.extent_count==slots && map.reader==KUI_RETAIL_READER_ASYNC);
    every_sector();
}
static void formats(void) {
    /* Slots before: 4 tracks, 3 extents. A sector inside an extent adds 2. */
    image(COOKED,0u);CHECK(fresh(AT)==KUI_PACK_HOOK_OK && hook.slots_before==7u);applied(9u,4u);
    image(COOKED,300u);CHECK(fresh(AT)==KUI_PACK_HOOK_OK);applied(9u,5u);
    image(COOKED,511u);CHECK(fresh(AT)==KUI_PACK_HOOK_OK);applied(9u,5u);
    /* Raw: sector 34 is bytes 79,968 to 82,320, blocks 156 to 160. */
    image(4u,0u);CHECK(fresh(AT)==KUI_PACK_HOOK_OK && hook.block==156u);applied(9u,5u);
    image(4u,301u);CHECK(fresh(AT)==KUI_PACK_HOOK_OK);applied(9u,6u); /* Bytes 80,269 on. */
    /* 2,448: 83,232 to 85,680, blocks 162 to 167. */
    image(4u|KUI_RETAIL_TRACK_2448,0u);CHECK(fresh(AT)==KUI_PACK_HOOK_OK && hook.block==162u);applied(9u,6u);
    /* Every place of a raw sector in its blocks, and every one fits. */
    image(4u|KUI_RETAIL_TRACK_2448,77u);
    for(uint32_t s=0;s<32u;s++) {
        CHECK(fresh(S+30u+s)==KUI_PACK_HOOK_OK && hook.blocks>=5u && hook.blocks<=KUI_PACK_HOOK_FILE_BLOCKS);
        applied(9u,hook.blocks);
    }
    /* The track after it, at an odd offset. */
    image(COOKED,0u);CHECK(fresh(S+470u)==KUI_PACK_HOOK_OK && hook.track==3u);applied(9u,5u);
}
static void extents(void) {
    /* Track 3 whole; the sector's blocks are 136 to 139. Its extents
     * afterwards, by hand; the rest of the map has 6 slots. */
    static const struct {uint32_t cuts[4],after;} cases[]={
        {{0},3u},
        {{136u},3u},        /* The sector starts an extent. */
        {{140u},3u},        /* It ends one. */
        {{138u},3u},        /* It lies across two. */
        {{136u,140u},3u},   /* It is one. */
        {{136u,137u,139u,140u},3u},
        {{137u,138u,139u},3u},
        {{300u},4u},        /* A cut that touches it nowhere. */
        {{100u,138u,300u,700u},6u}};
    for(size_t i=0;i<sizeof(cases)/sizeof(cases[0]);i++) {
        image(COOKED,0u);memcpy(tracks[2].cuts,cases[i].cuts,sizeof(cases[i].cuts));
        CHECK(fresh(AT)==KUI_PACK_HOOK_OK);applied(6u+cases[i].after,4u);
        /* The file blocks of the track after it did not move. */
        const struct kui_retail_extent *last=&map.slots[map.track_count+map.extent_count-1u].extent;
        CHECK(!last->file_block && last->blocks==blocks_of(&tracks[3]));
    }
    /* A raw sector across a cut. */
    image(4u,0u);tracks[2].cuts[0]=158u;tracks[2].cuts[1]=700u;
    CHECK(fresh(AT)==KUI_PACK_HOOK_OK);applied(6u+4u,5u);
}
/* The stand-alone reader's 128 slots: full, and one too many. */
static void capacity(void) {
    for(unsigned cuts=119u;cuts<=120u;cuts++) {
        image(COOKED,0u);
        for(unsigned i=0;i<cuts;i++)tracks[2].cuts[i]=10u*i+13u;
        CHECK(fresh(AT)==KUI_PACK_HOOK_OK && hook.slots_before==4u+2u+cuts+1u);
        if(cuts==119u) {applied(128u,4u);continue;}
        CHECK(kui_pack_hook_apply(&hook,&ops,&map,128u)==KUI_PACK_HOOK_SLOTS);
        CHECK(!published && !memcmp(&map,&original,sizeof(map)));
    }
}
static void protected_places(void) {
    /* The last track's last file block, and the one before. */
    image(COOKED,0u);CHECK(fresh(S+509u)==KUI_PACK_HOOK_PLACE && !hook.blocks);
    CHECK(read_hook(S+508u)==KUI_PACK_HOOK_OK);
    /* A track's first file block; the session's first 16 sectors. */
    CHECK(read_hook(S+450u)==KUI_PACK_HOOK_PLACE && read_hook(S+451u)==KUI_PACK_HOOK_OK);
    CHECK(read_hook(S+15u)==KUI_PACK_HOOK_PLACE && read_hook(S+16u)==KUI_PACK_HOOK_OK);
    /* No track, and an audio track. */
    CHECK(read_hook(S+420u)==KUI_PACK_HOOK_PLACE && read_hook(S+900u)==KUI_PACK_HOOK_PLACE);
    CHECK(read_hook(150u)==KUI_PACK_HOOK_PLACE);
    /* The boot file next to it: apart where sectors are whole blocks, the
     * same block where they are raw. */
    for(unsigned raw=0;raw<2u;raw++) {
        image(raw?4u:COOKED,0u);faults_clear();image_end();
        map.boot_lba=AT+1u;original=map;
        CHECK(read_hook(AT)==(raw?KUI_PACK_HOOK_PLACE:KUI_PACK_HOOK_OK));
        map.boot_lba=AT;original=map;
        CHECK(read_hook(AT)==KUI_PACK_HOOK_PLACE);
    }
    /* A mode 2 track is never changed. */
    struct track list[5];memcpy(list,plain,sizeof(plain));
    list[4]=(struct track){S+600u,60u,4u|KUI_RETAIL_TRACK_MODE2,0u,{0}};
    image_begin(list,5u);
    CHECK(fresh(S+614u)==KUI_PACK_HOOK_PLACE);
}
static void failures(void) {
    static struct kui_retail_manifest before;
    for(unsigned way=0;way<13u;way++) {
        static const enum kui_pack_hook_result want[13]={KUI_PACK_HOOK_SLOTS,KUI_PACK_HOOK_PUBLISH,
            KUI_PACK_HOOK_CANCELLED,KUI_PACK_HOOK_MAP,KUI_PACK_HOOK_CHECK,KUI_PACK_HOOK_CHECK,
            KUI_PACK_HOOK_CHECK,KUI_PACK_HOOK_CHECK,KUI_PACK_HOOK_MAP,KUI_PACK_HOOK_MAP,
            KUI_PACK_HOOK_MAP,KUI_PACK_HOOK_MAP,KUI_PACK_HOOK_OK};
        /* Raw and at 301, the sector's outer blocks hold user bytes of both
         * neighbours. */
        image(way==5u || way==6u?4u:COOKED,way==5u || way==6u?301u:0u);
        CHECK(fresh(AT)==KUI_PACK_HOOK_OK);
        if(way==1u)publish_result=KUI_GAME_METADATA_IO_ERROR;
        if(way==2u)publish_result=KUI_GAME_METADATA_IO_CANCELLED;
        if(way==3u)publish_at=PARTITION+3u;         /* On a track's file. */
        if(way==4u)spoil=100u;                      /* A byte of the prepared sector. */
        if(way==5u)spoil=90u;                       /* A byte of the raw sector before it. */
        if(way==6u)spoil=6u*512u-1u;                /* The sector after it. */
        if(way==7u)card_fails=true;
        if(way==8u)map.reader=KUI_RETAIL_READER_STANDARD; /* Not a stand-alone map. */
        if(way==9u)publish_at=PARTITION-1u;         /* Outside the partition. */
        if(way==10u)map.storage_transport=KUI_STORAGE_IDE;
        if(way==11u)map.flags|=KUI_RETAIL_IMAGE_CD;
        if(way==12u)map.flags|=KUI_RETAIL_IMAGE_BOOT_CRC;
        original=before=map;
        CHECK(kui_pack_hook_apply(&hook,&ops,&map,way?9u:8u)==want[way]);
        CHECK(published==(way?1u:0u));
        if(way<12u)CHECK(!memcmp(&map,&before,sizeof(map)) && !hook.slots_after);
        else every_sector();
    }
    /* The reading part's own: the track's blocks fail, or are not the
     * sector; one of the three sectors does not read. */
    image(COOKED,0u);faults_clear();image_end();blocks_result=KUI_GAME_METADATA_IO_ERROR;
    CHECK(read_hook(AT)==KUI_PACK_HOOK_BLOCKS);
    blocks_result=KUI_GAME_METADATA_IO_CANCELLED;CHECK(read_hook(AT)==KUI_PACK_HOOK_CANCELLED);
    blocks_result=KUI_GAME_METADATA_IO_OK;blocks_differ=true;CHECK(read_hook(AT)==KUI_PACK_HOOK_BLOCKS);
    blocks_differ=false;
    for(uint32_t lba=AT-1u;lba<=AT+1u;lba++) {
        bad_sector=lba;CHECK(read_hook(AT)==KUI_PACK_HOOK_READ && hook.at==lba);
        cancel_sector=lba;CHECK(read_hook(AT)==KUI_PACK_HOOK_CANCELLED);
        bad_sector=cancel_sector=UINT32_MAX;
    }
    /* Nothing is applied after a failed reading part. */
    bad_sector=AT;CHECK(read_hook(AT)==KUI_PACK_HOOK_READ);
    CHECK(kui_pack_hook_apply(&hook,&ops,&map,64u)==KUI_PACK_HOOK_ARGUMENT && !published);
}
/* ---- The transfer file and the sector ---- */

static uint8_t transfer[5u*2048u];
static enum kui_game_metadata_io_result transfer_cb(void *context,uint32_t lba,uint8_t out[2048]) {
    (void)context;
    if(lba==cancel_sector)return KUI_GAME_METADATA_IO_CANCELLED;
    if(lba==bad_sector)return KUI_GAME_METADATA_IO_ERROR;
    assert(lba>=700u && lba<705u);memcpy(out,transfer+(lba-700u)*2048u,2048u);
    return KUI_GAME_METADATA_IO_OK;
}
static void transfer_file(void) {
    const struct kui_pack_hook_ops reads={.read_sector=transfer_cb};
    struct kui_pack_disc d={.transfer_bytes=8436u,.program_count=1u};
    uint8_t out[2048];uint32_t at;
    for(unsigned i=0;i<sizeof(transfer);i++)transfer[i]=(uint8_t)(i*29u+i/256u+3u);
    struct kui_sha256 sha;kui_sha256_init(&sha);kui_sha256_update(&sha,transfer,8436u);
    kui_sha256_digest(&sha,d.transfer_sha256);
    faults_clear();
    CHECK(kui_pack_hook_transfer(&reads,&d,700u,8436u,out,&at)==KUI_PACK_HOOK_OK);
    CHECK(!memcmp(out,transfer+8192u,2048u));
    CHECK(kui_pack_hook_transfer(&reads,&d,700u,8435u,out,&at)==KUI_PACK_HOOK_UNKNOWN && at==700u);
    CHECK(kui_pack_hook_transfer(&reads,&d,700u,8437u,out,&at)==KUI_PACK_HOOK_UNKNOWN);
    transfer[8436]^=1u;     /* After the file's end: not the file's. */
    CHECK(kui_pack_hook_transfer(&reads,&d,700u,8436u,out,&at)==KUI_PACK_HOOK_OK);
    for(unsigned i=0;i<8436u;i+=i<8190u?2047u:81u) {
        transfer[i]^=1u;CHECK(kui_pack_hook_transfer(&reads,&d,700u,8436u,out,&at)==KUI_PACK_HOOK_UNKNOWN);transfer[i]^=1u;
    }
    for(uint32_t lba=700u;lba<705u;lba++) {
        bad_sector=lba;CHECK(kui_pack_hook_transfer(&reads,&d,700u,8436u,out,&at)==KUI_PACK_HOOK_READ && at==lba);
        cancel_sector=lba;CHECK(kui_pack_hook_transfer(&reads,&d,700u,8436u,out,&at)==KUI_PACK_HOOK_CANCELLED);
        bad_sector=cancel_sector=UINT32_MAX;
    }
    d.transfer_bytes=8435u;CHECK(kui_pack_hook_transfer(&reads,&d,700u,8435u,out,&at)==KUI_PACK_HOOK_ARGUMENT);
}
static uint32_t word_at(const uint8_t *p) {return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static void sector(void) {
    const uint8_t *stub=kui_pack_hook_stub;const size_t size=sizeof(kui_pack_hook_stub);
    uint8_t out[2048],from[2048],large[1537];
    for(unsigned i=0;i<2048u;i++)from[i]=(uint8_t)(i*31u+7u);
    from[0]=0u;from[1]=0xB0u;
    struct kui_game_metadata m={.ip_valid=true,.boot_valid=true,.native_gd=true,.boot_bytes=98692u};
    strcpy(m.product,"MK-51061");strcpy(m.version,"V0.800");strcpy(m.region,"U");strcpy(m.bootfile,"1ST_READ.BIN");
    struct kui_pack_disc d=*kui_pack_disc_candidate(&m);
    CHECK(kui_pack_hook_sector(from,&d,stub,size,out));
    CHECK(out[0]==0x7Eu && out[1]==0xA0u && !memcmp(out+2,from+2,242u));
    for(unsigned i=244u;i<256u;i++)CHECK(!out[i]);
    CHECK(!memcmp(out+256,stub,4u) && !memcmp(out+0x194,stub+0x94,size-0x94u));
    for(size_t i=256u+size;i<2048u;i++)CHECK(!out[i]);
    /* The block of the spec's 3.3, word by word. */
    static const uint32_t block[36]={0x3248504Bu,2u,0u,0u,
        0x8CF70000u,174u,0x8C04DEF8u,0x8C04DF84u,0x8C04E0ECu,0x8C041C54u,0x000238D4u,0u,
        0x8CE80000u,643u,0x8C128054u,0x8C1280E0u,0x8C128248u,0x8C11F704u,0x0010DFF8u,0u};
    for(unsigned w=0;w<36u;w++)CHECK(word_at(out+0x104+4u*w)==block[w]);

    memset(large,0x5A,sizeof(large));
    CHECK(kui_pack_hook_sector(from,&d,large,1536u,out) && out[0x6FF]==0x5Au && !out[0x700] && out[0x103]==0x5Au);
    CHECK(out[0x194]==0x5Au && !out[0x193]);    /* The block's place is the block's alone. */
    CHECK(!kui_pack_hook_sector(from,&d,large,1537u,out) && !out[0] && !out[256]);
    CHECK(!kui_pack_hook_sector(from,&d,large,147u,out) && kui_pack_hook_sector(from,&d,large,148u,out));
    d.program_count=0u;CHECK(!kui_pack_hook_sector(from,&d,stub,size,out));
    d.program_count=5u;CHECK(!kui_pack_hook_sector(from,&d,stub,size,out));
    d.program_count=4u;CHECK(kui_pack_hook_sector(from,&d,stub,size,out) && word_at(out+0x108)==4u);
    from[1]=0xA0u;CHECK(!kui_pack_hook_sector(from,&d,stub,size,out));
    from[1]=0xB0u;from[0]=1u;CHECK(!kui_pack_hook_sector(from,&d,stub,size,out) && !out[2]);
}

/* ---- The row ---- */

static struct kui_game_metadata quake3(void) {
    struct kui_game_metadata m={.ip_valid=true,.boot_valid=true,.native_gd=true,.boot_bytes=98692u};
    strcpy(m.product,"MK-51061");strcpy(m.version,"V0.800");strcpy(m.region,"U");strcpy(m.bootfile,"1ST_READ.BIN");
    return m;
}
static void rows(void) {
    struct kui_game_metadata m=quake3();
    const struct kui_pack_disc *d=kui_pack_disc_candidate(&m);
    CHECK(d && !kui_pack_disc_candidate(NULL));
    for(unsigned way=0;way<11u;way++) {
        m=quake3();
        switch(way) {
        case 0:m.ip_valid=false;break;
        case 1:m.boot_valid=false;break;
        case 2:m.native_gd=false;break;
        case 3:m.windows_ce=true;break;
        case 4:m.boot_bytes++;break;
        case 5:m.product[7]='2';break;
        case 6:strcat(m.product,"1");break;
        case 7:m.version[3]='9';break;
        case 8:strcpy(m.region,"E");break;
        case 9:strcpy(m.region,"JUE");break;
        case 10:strcpy(m.bootfile,"1ST_READ.BIX");break;
        }
        CHECK(!kui_pack_disc_candidate(&m));
    }
    uint8_t sha[32];memcpy(sha,d->launcher_sha256,32u);
    CHECK(kui_pack_disc_launcher(d,0x6fda226eu,sha));
    CHECK(!kui_pack_disc_launcher(d,0x6fda226fu,sha) && !kui_pack_disc_launcher(NULL,0x6fda226eu,sha));
    CHECK(!kui_pack_disc_launcher(d,0x6fda226eu,NULL));
    for(unsigned i=0;i<32u;i++) {sha[i]^=1u;CHECK(!kui_pack_disc_launcher(d,0x6fda226eu,sha));sha[i]^=1u;}
    /* A launcher stages the transfer file at 8CFD0000, and the program below
     * it, on 64 KiB. */
    static const uint32_t bytes[2]={354724u,1316164u}; /* INTRO.BIN, Q3_USA.BIN */
    CHECK(d->program_count==2u && d->transfer_bytes==8436u);
    for(unsigned i=0;i<2u;i++) {
        const struct kui_pack_program *p=&d->programs[i];
        const uint32_t sectors=(bytes[i]+2047u)/2048u;
        CHECK(p->sectors==sectors && p->staged==((0x8cfd0000u-sectors*2048u)&~0xffffu));
        CHECK(p->exit_word && !(p->exit_word&3u) && p->exit_word+4u<=bytes[i]);
        const uint32_t family[4]={p->vector,p->normal,p->fpu,p->original};
        for(unsigned f=0;f<4u;f++)CHECK(!(family[f]&1u) && family[f]-0x8c010000u<bytes[i]);
    }
    for(unsigned i=2;i<KUI_PACK_HOOK_PROGRAMS;i++)CHECK(!d->programs[i].staged && !d->programs[i].sectors);
}
static void texts(void) {
    for(unsigned r=0;r<KUI_PACK_HOOK_RESULTS;r++) {
        const char *why=kui_pack_hook_result_text((enum kui_pack_hook_result)r);
        CHECK(why && *why && strlen(why)<=42u);
    }
    CHECK(!strcmp(kui_pack_hook_result_text(KUI_PACK_HOOK_RESULTS),"internal error"));
}

int main(void) {
    for(unsigned i=0;i<2048u;i++)prepared[i]=(uint8_t)(i*29u+i/256u*5u+3u);
    formats();extents();capacity();protected_places();failures();transfer_file();sector();rows();texts();
    for(unsigned i=0;i<8u;i++)free(files[i]);
    printf("PASS pack hook preparation: %u checks\n",checks);
    return 0;
}
