/* SPDX-License-Identifier: GPL-3.0-only */
#include "capture_export_internal.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

/* CHDv4 avoids a whole-image map allocation: reserve the fixed-width map,
 * append independent raw-DEFLATE hunks, then fill each map entry in place.
 * The input is this project's declared raw capture, not a forensic disc image.
 * CHGD metadata declares absent subchannels and zero padding for omitted
 * profile tails and the density gap; these bytes were not captured. */
#define CHD_HEADER 108u
#define CHD_FRAME 2448u
#define CHD_FRAMES 8u
#define CHD_HUNK (CHD_FRAME*CHD_FRAMES)
#define CHD_META_CAP 256u
#define CHD_MAP 16u

struct chd_sha1 { uint32_t h[5]; uint64_t bytes; uint8_t block[64]; };
struct chd_track {
    uint32_t captured,frames,pad,stored;
    unsigned mode;
};
struct chd_cursor {
    unsigned track;
    uint32_t frame;
    struct kui_export_track_hash source;
};
struct chd_work {
    struct chd_track tracks[99];
    /* The map is finished before metadata processing on both passes. */
    union {
        uint8_t metadata_hash[99][24];
        uint8_t entries[128][CHD_MAP];
    };
    uint8_t expected[CHD_HUNK],decoded[CHD_HUNK],compressed[CHD_HUNK];
    uint8_t raw[CHD_FRAMES*KUI_RAW_BYTES];
};

static uint32_t be32(const uint8_t *p) {
    return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3];
}
static uint64_t be64(const uint8_t *p) { return (uint64_t)be32(p)<<32|be32(p+4); }
static void put32(uint8_t *p,uint32_t value) {
    for(unsigned i=0;i<4u;i++) p[i]=(uint8_t)(value>>(24u-8u*i));
}
static void put64(uint8_t *p,uint64_t value) {
    put32(p,(uint32_t)(value>>32));put32(p+4,(uint32_t)value);
}
static uint32_t rol(uint32_t n,unsigned shift) { return n<<shift|n>>(32u-shift); }
static void sha1_block(struct chd_sha1 *s,const uint8_t *block) {
    /* A 16-word rolling schedule keeps the compressor worker's stack bounded. */
    uint32_t w[16],a=s->h[0],b=s->h[1],c=s->h[2],d=s->h[3],e=s->h[4];
    for(unsigned i=0;i<16u;i++) w[i]=be32(block+4u*i);
    for(unsigned i=0;i<80u;i++) {
        if(i>=16u) w[i&15u]=rol(w[(i-3u)&15u]^w[(i-8u)&15u]^w[(i-14u)&15u]^w[i&15u],1u);
        uint32_t f,k;
        if(i<20u) {f=(b&c)|(~b&d);k=0x5a827999u;}
        else if(i<40u) {f=b^c^d;k=0x6ed9eba1u;}
        else if(i<60u) {f=(b&c)|(b&d)|(c&d);k=0x8f1bbcdcu;}
        else {f=b^c^d;k=0xca62c1d6u;}
        uint32_t next=rol(a,5u)+f+e+k+w[i&15u];
        e=d;d=c;c=rol(b,30u);b=a;a=next;
    }
    s->h[0]+=a;s->h[1]+=b;s->h[2]+=c;s->h[3]+=d;s->h[4]+=e;
}
static void sha1_init(struct chd_sha1 *s) {
    memset(s,0,sizeof(*s));
    s->h[0]=0x67452301u;s->h[1]=0xefcdab89u;s->h[2]=0x98badcfeu;
    s->h[3]=0x10325476u;s->h[4]=0xc3d2e1f0u;
}
static void sha1_update(struct chd_sha1 *s,const void *data,size_t bytes) {
    const uint8_t *p=data;
    while(bytes) {
        size_t used=(size_t)(s->bytes&63u),take=64u-used;
        if(take>bytes) take=bytes;
        memcpy(s->block+used,p,take);s->bytes+=take;p+=take;bytes-=take;
        if((s->bytes&63u)==0u) sha1_block(s,s->block);
    }
}
static void sha1_digest(const struct chd_sha1 *state,uint8_t digest[20]) {
    struct chd_sha1 s=*state;uint64_t bits=s.bytes*8u;uint8_t last[128]={0x80};
    size_t used=(size_t)(s.bytes&63u),pad=used<56u?56u-used:120u-used;
    put64(last+pad,bits);sha1_update(&s,last,pad+8u);
    for(unsigned i=0;i<5u;i++) put32(digest+4u*i,s.h[i]);
}
static bool cancelled(const struct kui_capture_export_io *io) {
    return io->cancelled && io->cancelled(io->ctx);
}
static void progress(const struct kui_capture_export_io *io,uint64_t done,uint64_t total,bool verify) {
    if(io->progress) io->progress(io->ctx,done,total,verify);
}

static bool geometry(const struct kui_capture_plan *plan,const struct kui_checkpoint *state,
    const struct kui_capture_export_io *io,struct chd_work *work,uint64_t *frames) {
    /* Preflight has checked the session transition, track bounds and gaps.
     * Represent omitted ranges as zero PAD tails. PREGAP stays zero because
     * consumers add virtual pregaps to cumulative addresses. */
    *frames=0;
    for(unsigned i=0;i<plan->count;i++) {
        const struct kui_capture_track *source=&plan->tracks[i];
        struct chd_track *t=&work->tracks[i];
        t->captured=state->track[i].sectors;
        t->pad=i+1u<plan->count?plan->tracks[i+1u].start-source->end:0u;
        t->frames=t->captured+t->pad;
        t->stored=(t->frames+3u)&~3u;
        *frames+=t->stored;
        if(source->control==4u) {
            t->mode=state->track[i].sector_mode;
            if(!t->mode) {
                if(!io->track_read(io->ctx,i,0u,work->raw,KUI_RAW_BYTES)) return false;
                t->mode=work->raw[15];
            }
            if(t->mode!=1u && t->mode!=2u) return false;
        }
    }
    return true;
}

static const char *track_type(const struct chd_track *t) {
    return t->mode==1u?"MODE1_RAW":t->mode==2u?"MODE2_RAW":"AUDIO";
}
static size_t metadata(const struct chd_work *work,unsigned track,char text[CHD_META_CAP]) {
    const struct chd_track *t=&work->tracks[track];
    int n=snprintf(text,CHD_META_CAP,
        "TRACK:%u TYPE:%s SUBTYPE:NONE FRAMES:%u PAD:%u PREGAP:0 PGTYPE:MODE1 PGSUB:NONE POSTGAP:0",
        track+1u,track_type(t),(unsigned)t->frames,(unsigned)t->pad);
    return n>0 && (unsigned)n<CHD_META_CAP?(size_t)n+1u:0u;
}
static bool hunk(const struct kui_capture_plan *plan,const struct kui_checkpoint *state,
    const struct kui_capture_export_io *io,struct chd_work *work,
    struct chd_cursor *cursor,unsigned *logical_frames) {
    unsigned filled=0;memset(work->expected,0,CHD_HUNK);
    while(filled<CHD_FRAMES && cursor->track<plan->count) {
        const struct chd_track *t=&work->tracks[cursor->track];
        uint32_t left=t->stored-cursor->frame;
        unsigned take=CHD_FRAMES-filled;if(take>left) take=(unsigned)left;
        unsigned raw_frames=0;
        if(cursor->frame<t->captured) {
            if(!cursor->frame) kui_export_hash_begin(&cursor->source,state);
            uint32_t raw_left=t->captured-cursor->frame;
            raw_frames=take;if(raw_frames>raw_left) raw_frames=(unsigned)raw_left;
            if(!io->track_read(io->ctx,cursor->track,(uint64_t)cursor->frame*KUI_RAW_BYTES,
                work->raw,(size_t)raw_frames*KUI_RAW_BYTES)) return false;
            size_t source_bytes=(size_t)raw_frames*KUI_RAW_BYTES;
            kui_export_hash_update(&cursor->source,state,work->raw,source_bytes);
            if(cursor->frame+raw_frames==t->captured &&
               !kui_export_hash_matches(&cursor->source,state,cursor->track)) return false;
            for(unsigned i=0;i<raw_frames;i++) {
                uint8_t *dest=work->expected+(filled+i)*CHD_FRAME;
                const uint8_t *raw=work->raw+i*KUI_RAW_BYTES;
                if(t->mode && raw[15]!=t->mode) return false;
                memcpy(dest,raw,KUI_RAW_BYTES);
                /* GDI/CUE CDDA files have little-endian samples; CHGD stores
                 * canonical big-endian samples. This is exactly reversible. */
                if(!t->mode) for(unsigned j=0;j<KUI_RAW_BYTES;j+=2u) {
                    uint8_t temp=dest[j];dest[j]=dest[j+1u];dest[j+1u]=temp;
                }
            }
        }
        filled+=take;cursor->frame+=take;
        if(cursor->frame==t->stored) {cursor->track++;cursor->frame=0;}
    }
    *logical_frames=filled;return filled!=0u;
}

static void overall_sha1(struct chd_work *work,unsigned tracks,const uint8_t raw[20],uint8_t digest[20]) {
    /* Metadata hashes are sorted by tag and digest, not track number. */
    for(unsigned i=1;i<tracks;i++) {
        uint8_t record[24];memcpy(record,work->metadata_hash[i],sizeof(record));unsigned j=i;
        while(j && memcmp(work->metadata_hash[j-1u],record,sizeof(record))>0) {
            memcpy(work->metadata_hash[j],work->metadata_hash[j-1u],sizeof(record));j--;
        }
        memcpy(work->metadata_hash[j],record,sizeof(record));
    }
    struct chd_sha1 sha;sha1_init(&sha);sha1_update(&sha,raw,20u);
    sha1_update(&sha,work->metadata_hash,(size_t)tracks*24u);sha1_digest(&sha,digest);
}
/* Header, cookie and metadata are small deterministic records. Compare
 * their exact bytes on readback, including the terminating NULs. */
static bool record(const struct kui_capture_export_io *io,bool verify,uint64_t at,
    const void *data,size_t bytes) {
    uint8_t saved[CHD_META_CAP];
    if(!verify) return io->write(io->ctx,at,data,bytes);
    return bytes<=sizeof(saved) && io->read(io->ctx,at,saved,bytes) && !memcmp(saved,data,bytes);
}

static bool chd_metadata(const struct kui_capture_plan *plan,const struct kui_capture_export_io *io,
    struct chd_work *work,bool verify,uint64_t *offset) {
    uint8_t header[16];
    char text[CHD_META_CAP];
    for(unsigned i=0;i<plan->count;i++) {
        size_t n=metadata(work,i,text);
        if(!n || cancelled(io)) return false;
        uint64_t next=*offset+sizeof(header)+n;
        memcpy(header,"CHGD",4);
        put32(header+4,0x01000000u|(uint32_t)n);
        put64(header+8,i+1u<plan->count?next:0u);
        if(!record(io,verify,*offset,header,sizeof(header)) ||
           !record(io,verify,*offset+sizeof(header),text,n)) return false;
        struct chd_sha1 sha;
        sha1_init(&sha);
        sha1_update(&sha,text,n);
        memcpy(work->metadata_hash[i],"CHGD",4);
        sha1_digest(&sha,work->metadata_hash[i]+4);
        *offset=next;
    }
    return true;
}

static size_t write_hunk(const struct kui_capture_export_io *io,struct chd_work *work,
    uint64_t offset,uint8_t entry[CHD_MAP]) {
    size_t compressed=kui_export_deflate(work->expected,CHD_HUNK,work->compressed,CHD_HUNK);
    bool use_compressed=compressed && compressed<CHD_HUNK;
    size_t stored=use_compressed?compressed:CHD_HUNK;
    if(!io->write(io->ctx,offset,use_compressed?work->compressed:work->expected,stored)) return 0;
    put64(entry,offset);
    put32(entry+8,kui_crc32_capture(0,work->expected,CHD_HUNK));
    entry[12]=(uint8_t)(stored>>8);
    entry[13]=(uint8_t)stored;
    entry[14]=(uint8_t)(stored>>16);
    entry[15]=(uint8_t)(use_compressed?1u:2u);
    return stored;
}

static size_t verify_hunk(const struct kui_capture_export_io *io,struct chd_work *work,
    uint64_t offset,const uint8_t entry[CHD_MAP],uint64_t limit) {
    uint32_t length=(uint32_t)entry[12]<<8|entry[13]|(uint32_t)entry[14]<<16;
    if(be64(entry)!=offset || !length || length>CHD_HUNK ||
       (entry[15]!=1u && entry[15]!=2u) || (entry[15]==2u)!=(length==CHD_HUNK) ||
       offset>limit || length>limit-offset) return 0;
    uint8_t *data=entry[15]==1u?work->compressed:work->decoded;
    if(!io->read(io->ctx,offset,data,length)) return 0;
    if(entry[15]==1u && !kui_export_inflate(data,length,work->decoded,CHD_HUNK)) return 0;
    if(memcmp(work->decoded,work->expected,CHD_HUNK) ||
       be32(entry+8)!=kui_crc32_capture(0,work->decoded,CHD_HUNK)) return 0;
    return length;
}

static bool chd_pass(const struct kui_capture_plan *plan,const struct kui_checkpoint *state,
    const struct kui_capture_export_io *io,struct chd_work *work,uint64_t frames,bool verify,
    uint64_t *bytes) {
    const uint64_t logical=frames*CHD_FRAME;
    const uint32_t hunks=(uint32_t)((frames+CHD_FRAMES-1u)/CHD_FRAMES);
    uint64_t offset=CHD_HEADER+(hunks+1u)*CHD_MAP;
    if(verify) {
        if(*bytes<=offset || *bytes>UINT32_MAX) return false;
    } else {
        /* Reserve the map without relying on sparse-file support. */
        memset(work->decoded,0,CHD_HUNK);
        for(uint64_t at=0;at<offset;) {
            if(cancelled(io)) return false;
            size_t n=offset-at>CHD_HUNK?CHD_HUNK:(size_t)(offset-at);
            if(!io->write(io->ctx,at,work->decoded,n)) return false;
            at+=n;
        }
    }
    if(!record(io,verify,offset-CHD_MAP,"EndOfListCookie",CHD_MAP)) return false;

    struct chd_cursor cursor={0};
    struct chd_sha1 sha;
    sha1_init(&sha);
    uint64_t processed=0;
    /* Keep the FAT file positioned at the payload between adjacent hunks. */
    for(uint32_t base=0;base<hunks;) {
        uint32_t count=hunks-base;
        const uint32_t capacity=sizeof(work->entries)/CHD_MAP;
        if(count>capacity) count=capacity;
        uint64_t map_at=CHD_HEADER+base*CHD_MAP;
        if(verify && !io->read(io->ctx,map_at,work->entries,count*CHD_MAP)) return false;
        for(uint32_t i=0;i<count;i++) {
            unsigned used=0;
            if(cancelled(io) || !hunk(plan,state,io,work,&cursor,&used)) return false;
            size_t stored=verify?verify_hunk(io,work,offset,work->entries[i],*bytes):
                write_hunk(io,work,offset,work->entries[i]);
            if(!stored) return false;
            size_t n=(size_t)used*CHD_FRAME;
            sha1_update(&sha,verify?work->decoded:work->expected,n);
            offset+=stored;
            processed+=n;
            progress(io,processed,logical,verify);
        }
        if(!verify && !io->write(io->ctx,map_at,work->entries,count*CHD_MAP)) return false;
        base+=count;
    }
    if(processed!=logical || cursor.track!=plan->count) return false;
    uint64_t meta_offset=offset;
    if(!chd_metadata(plan,io,work,verify,&offset) || (verify && offset!=*bytes)) return false;
    uint8_t header[CHD_HEADER]={0};
    memcpy(header,"MComprHD",8);
    put32(header+8,CHD_HEADER);
    put32(header+12,4u);
    put32(header+20,1u);
    put32(header+24,hunks);
    put64(header+28,logical);
    put64(header+36,meta_offset);
    put32(header+44,CHD_HUNK);
    sha1_digest(&sha,header+88);
    overall_sha1(work,plan->count,header+88,header+48);
    if(!record(io,verify,0,header,sizeof(header))) return false;
    *bytes=offset;
    return true;
}

enum kui_capture_export_result kui_export_chd(const struct kui_capture_plan *plan,
    const struct kui_checkpoint *state,const struct kui_capture_export_io *io,
    uint64_t existing_bytes,struct kui_capture_export_report *report) {
    struct chd_work *work=calloc(1u,sizeof(*work));
    if(!work) return KUI_EXPORT_FAILED;
    uint64_t frames=0,bytes=existing_bytes;
    bool ok=geometry(plan,state,io,work,&frames);
    if(ok && !existing_bytes) ok=chd_pass(plan,state,io,work,frames,false,&bytes) && io->sync(io->ctx);
    if(ok) ok=chd_pass(plan,state,io,work,frames,true,&bytes);
    free(work);
    if(!ok) return cancelled(io)?KUI_EXPORT_STOPPED:KUI_EXPORT_FAILED;
    report->bytes=bytes;
    report->logical_bytes=frames*CHD_FRAME;
    return KUI_EXPORT_COMPLETE;
}
