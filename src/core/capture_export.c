/* SPDX-License-Identifier: GPL-3.0-only */
#include "capture_export_internal.h"
#include "miniz.h"
#include "minilzo.h"
#include <stdio.h>
#include <string.h>

/* The sole capture worker owns these fixed buffers. No image or complete
 * index is held in RAM; codec state is independent of disc size. */
static tdefl_compressor deflater;
static tinfl_decompressor inflater;
static _Alignas(max_align_t) uint8_t lzo_work[LZO1X_1_MEM_COMPRESS];
static uint8_t raw[KUI_RAW_BYTES],decoded[KUI_DATA_BYTES];
static uint8_t packed[KUI_DATA_BYTES+KUI_DATA_BYTES/16u+67u],chunk[4096];

size_t kui_export_deflate(const uint8_t *src,size_t bytes,uint8_t *out,size_t capacity) {
    size_t used=bytes,written=capacity;
    int flags=(int)tdefl_create_comp_flags_from_zip_params(1,-15,0);
    if(tdefl_init(&deflater,NULL,NULL,flags)!=TDEFL_STATUS_OKAY) return 0;
    tdefl_status result=tdefl_compress(&deflater,src,&used,out,&written,TDEFL_FINISH);
    return result==TDEFL_STATUS_DONE && used==bytes?written:0;
}
bool kui_export_inflate(const uint8_t *src,size_t bytes,uint8_t *out,size_t expected) {
    size_t used=bytes,written=expected;tinfl_init(&inflater);
    tinfl_status status=tinfl_decompress(&inflater,src,&used,out,out,&written,
        TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF);
    return status==TINFL_STATUS_DONE && used==bytes && written==expected;
}
static void put32(uint8_t *p,uint32_t v) {
    for(unsigned i=0;i<4;i++) p[i]=(uint8_t)(v>>(8u*i));
}
static uint32_t get32(const uint8_t *p) {
    return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
static bool stopped(const struct kui_capture_export_io *io) {
    return io->cancelled && io->cancelled(io->ctx);
}
static bool refuse(char *why,size_t cap,const char *text) {
    if(why && cap) snprintf(why,cap,"%s",text);
    return false;
}
bool kui_capture_export_preflight(const struct kui_capture_plan *plan,const struct kui_checkpoint *state,
    enum kui_capture_format format,char *why,size_t capacity) {
    if(why && capacity) why[0]=0;
    if(!plan || !state || !plan->count || plan->count>99u || state->count!=plan->count)
        return refuse(why,capacity,"Invalid capture plan/checkpoint");
    if(format!=KUI_CAPTURE_FORMAT_CSO && format!=KUI_CAPTURE_FORMAT_ZSO && format!=KUI_CAPTURE_FORMAT_CHD && format!=KUI_CAPTURE_FORMAT_GDI_2048)
        return refuse(why,capacity,"Unsupported derivative format");
    unsigned high_data=0;
    for(unsigned i=0;i<plan->count;i++) {
        const struct kui_capture_track *t=&plan->tracks[i];
        if(t->number!=i+1u || (t->control!=0u && t->control!=4u) ||
           t->session>1u || t->start<150u || t->end<=t->start || t->toc_end<t->end ||
           t->toc_end>0xffffffu || (uint64_t)(t->end-t->start)*KUI_RAW_BYTES>UINT32_MAX ||
           (i && (t->start<plan->tracks[i-1u].end || t->session<plan->tracks[i-1u].session)))
            return refuse(why,capacity,"The raw capture track layout is invalid");
        if(t->session==1u && t->control==4u) {
            ++high_data;
            if((format==KUI_CAPTURE_FORMAT_CSO || format==KUI_CAPTURE_FORMAT_ZSO) && t->start!=45150u)
                return refuse(why,capacity,"CSO/ZSO require the high-density data track at FAD 45150; raw capture retained");
        }
    }
    if((format==KUI_CAPTURE_FORMAT_CSO || format==KUI_CAPTURE_FORMAT_ZSO) && high_data!=1u)
        return refuse(why,capacity,"CSO/ZSO support one high-density data track; use GDI/CUE/CHD for this layout");
    if(format==KUI_CAPTURE_FORMAT_CHD) {
        bool high=false;
        if(plan->tracks[0].start!=150u || plan->tracks[0].session!=0u)
            return refuse(why,capacity,"CHD requires the declared two-density GD capture profile");
        for(unsigned i=1;i<plan->count;i++) {
            const struct kui_capture_track *t=&plan->tracks[i],*p=&plan->tracks[i-1u];
            if(t->start<p->toc_end) return refuse(why,capacity,"CHD track geometry overlaps");
            if(t->session==p->session) {
                if(t->start!=p->toc_end || p->toc_end-p->end!=(t->control!=p->control?150u:0u))
                    return refuse(why,capacity,"CHD requires the declared omitted-pregap capture profile");
            } else {
                if(high || t->start!=45150u || t->control!=4u || p->end!=p->toc_end)
                    return refuse(why,capacity,"CHD high-density transition is unsupported");
                high=true;
            }
        }
        const struct kui_capture_track *last=&plan->tracks[plan->count-1u];
        if(!high || last->end!=last->toc_end)
            return refuse(why,capacity,"CHD requires a complete high-density session");
    }
    uint64_t bound=0;
    if(!kui_capture_export_bound(plan,format,&bound))
        return refuse(why,capacity,"Container exceeds its bounded offset/size limit");
    return true;
}
bool kui_capture_export_bound(const struct kui_capture_plan *plan,enum kui_capture_format format,uint64_t *bytes) {
    if(!plan || !bytes || !plan->count || plan->count>99u) return false;
    if(format==KUI_CAPTURE_FORMAT_GDI_2048) {
        *bytes=8192u;
        for(unsigned i=0;i<plan->count;i++) {
            if(plan->tracks[i].end<=plan->tracks[i].start)return false;
            if(plan->tracks[i].control==4u)
                *bytes+=(uint64_t)(plan->tracks[i].end-plan->tracks[i].start)*KUI_DATA_BYTES;
        }
        return true;
    }
    if(format==KUI_CAPTURE_FORMAT_CSO || format==KUI_CAPTURE_FORMAT_ZSO) {
        unsigned found=0;uint64_t blocks=0;
        for(unsigned i=0;i<plan->count;i++) if(plan->tracks[i].session==1u && plan->tracks[i].control==4u) {
            if(plan->tracks[i].end<=plan->tracks[i].start) return false;
            ++found;blocks=plan->tracks[i].end-plan->tracks[i].start;
        }
        if(found!=1u) return false;
        *bytes=24u+4u*(blocks+1u)+blocks*KUI_DATA_BYTES;
        return *bytes<UINT64_C(0x80000000);
    }
    if(format==KUI_CAPTURE_FORMAT_CHD) {
        /* Captured frames + density padding never exceed disc LBA span;
         * at most three alignment frames per track plus seven final hunk
         * frames. Metadata is bounded by 256 bytes plus its 16-byte header. */
        uint32_t end=plan->tracks[plan->count-1u].end;
        if(end<=150u) return false;
        uint64_t frames=(uint64_t)end-150u+3u*plan->count;
        uint64_t hunks=(frames+7u)/8u;
        *bytes=108u+16u*(hunks+1u)+hunks*8u*2448u+272u*plan->count;
        return *bytes<=UINT32_MAX;
    }
    return false;
}
void kui_export_hash_begin(struct kui_export_track_hash *hash,const struct kui_checkpoint *state) {
    hash->crc=0;
    if(!state->crc_only) kui_sha256_init(&hash->sha);
}
void kui_export_hash_update(struct kui_export_track_hash *hash,const struct kui_checkpoint *state,
    const void *bytes,size_t count) {
    hash->crc=kui_crc32_capture(hash->crc,bytes,count);
    if(!state->crc_only) kui_sha256_update(&hash->sha,bytes,count);
}
bool kui_export_hash_matches(const struct kui_export_track_hash *hash,const struct kui_checkpoint *state,
    unsigned track) {
    if(hash->crc!=state->track[track].crc32) return false;
    if(state->crc_only) return true;
    uint8_t digest[32];
    kui_sha256_digest(&hash->sha,digest);
    return !memcmp(digest,state->track[track].sha256,sizeof(digest));
}

enum { CISO_HEADER=24, CISO_BATCH=sizeof(chunk)/4u-1u };
#define CISO_PLAIN UINT32_C(0x80000000)

static size_t encode_block(enum kui_capture_format format,const uint8_t *data) {
    if(format==KUI_CAPTURE_FORMAT_CSO)
        return kui_export_deflate(data,KUI_DATA_BYTES,packed,sizeof(packed));
    lzo_uint n=sizeof(packed);
    if(lzo1x_1_compress(data,KUI_DATA_BYTES,packed,&n,lzo_work)!=LZO_E_OK) return 0;
    return (size_t)n;
}
static bool decode_block(enum kui_capture_format format,size_t bytes,bool plain,const uint8_t *data) {
    if(plain) return bytes==KUI_DATA_BYTES && !memcmp(packed,data,bytes);
    if(bytes>=KUI_DATA_BYTES) return false; /* Writer always stores those blocks plain. */
    if(format==KUI_CAPTURE_FORMAT_CSO) {
        if(!kui_export_inflate(packed,bytes,decoded,sizeof(decoded))) return false;
    } else {
        lzo_uint n=sizeof(decoded);
        if(lzo1x_decompress_safe(packed,bytes,decoded,&n,NULL)!=LZO_E_OK || n!=sizeof(decoded))
            return false;
    }
    return !memcmp(decoded,data,sizeof(decoded));
}

static bool ciso_pass(const struct kui_checkpoint *state,unsigned track,enum kui_capture_format format,
    const struct kui_capture_export_io *io,bool verify,uint64_t *bytes) {
    const uint32_t blocks=state->track[track].sectors;
    const uint64_t logical=(uint64_t)blocks*KUI_DATA_BYTES;
    uint64_t position=CISO_HEADER+4u*((uint64_t)blocks+1u);
    uint8_t header[CISO_HEADER]={0};
    memcpy(header,format==KUI_CAPTURE_FORMAT_CSO?"CISO":"ZISO",4);
    put32(header+4,CISO_HEADER);
    for(unsigned i=0;i<8;i++) header[8u+i]=(uint8_t)(logical>>(8u*i));
    put32(header+16,KUI_DATA_BYTES);
    header[20]=1u;
    if(verify) {
        if(*bytes<=position || *bytes>position+logical ||
           !io->read(io->ctx,0,chunk,sizeof(header)) || memcmp(chunk,header,sizeof(header))) return false;
    } else {
        if(!io->write(io->ctx,0,header,sizeof(header))) return false;
        memset(chunk,0,sizeof(chunk));
        for(uint64_t offset=CISO_HEADER;offset<position;) {
            if(stopped(io)) return false;
            size_t n=position-offset>sizeof(chunk)?sizeof(chunk):(size_t)(position-offset);
            if(!io->write(io->ctx,offset,chunk,n)) return false;
            offset+=n;
        }
    }

    /* FatFs may walk a cluster chain from its beginning on a backward seek.
     * Batch index entries and stream the corresponding payloads sequentially.
     * The extra entry gives the end offset of the batch's last block. */
    struct kui_export_track_hash hash;
    kui_export_hash_begin(&hash,state);
    for(uint32_t base=0;base<blocks;) {
        uint32_t count=blocks-base;
        if(count>CISO_BATCH) count=CISO_BATCH;
        uint64_t index=CISO_HEADER+4u*(uint64_t)base;
        if(verify && !io->read(io->ctx,index,chunk,4u*(count+1u))) return false;
        for(uint32_t i=0;i<count;i++) {
            if(stopped(io)) return false;
            uint32_t block=base+i;
            if(!io->track_read(io->ctx,track,(uint64_t)block*KUI_RAW_BYTES,raw,sizeof(raw))) return false;
            const uint8_t *data=kui_export_payload(raw,state->track[track].sector_mode);
            if(!data) return false;
            kui_export_hash_update(&hash,state,raw,sizeof(raw));
            uint8_t *entry=chunk+4u*i;
            if(verify) {
                uint32_t first=get32(entry),next=get32(entry+4);
                uint32_t end=next&~CISO_PLAIN;
                if((first&~CISO_PLAIN)!=position || end<=position || end>*bytes ||
                   end-position>KUI_DATA_BYTES || (block+1u==blocks && next!=*bytes)) return false;
                size_t n=(size_t)(end-position);
                if(!io->read(io->ctx,position,packed,n) ||
                   !decode_block(format,n,(first&CISO_PLAIN)!=0,data)) return false;
                position=end;
            } else {
                size_t n=encode_block(format,data);
                if(!n) return false;
                bool plain=n>=KUI_DATA_BYTES;
                if(plain) n=KUI_DATA_BYTES;
                put32(entry,(uint32_t)position|(plain?CISO_PLAIN:0u));
                if(!io->write(io->ctx,position,plain?data:packed,n)) return false;
                position+=n;
            }
            if(io->progress) io->progress(io->ctx,(uint64_t)(block+1u)*KUI_DATA_BYTES,logical,verify);
        }
        base+=count;
        if(!verify) {
            if(base==blocks) {
                put32(chunk+4u*count,(uint32_t)position);
                ++count;
            }
            if(!io->write(io->ctx,index,chunk,4u*count)) return false;
        }
    }
    if(!kui_export_hash_matches(&hash,state,track)) return false;
    *bytes=position;
    return true;
}

static bool ciso(const struct kui_capture_plan *plan,const struct kui_checkpoint *state,
    enum kui_capture_format format,const struct kui_capture_export_io *io,uint64_t existing_bytes,
    struct kui_capture_export_report *report) {
    unsigned track=0;
    while(track<plan->count && !(plan->tracks[track].session==1u && plan->tracks[track].control==4u)) ++track;
    if(track==plan->count || (format==KUI_CAPTURE_FORMAT_ZSO && lzo_init()!=LZO_E_OK)) return false;
    uint64_t bytes=existing_bytes;
    if(!existing_bytes && (!ciso_pass(state,track,format,io,false,&bytes) || !io->sync(io->ctx))) return false;
    if(!ciso_pass(state,track,format,io,true,&bytes)) return false;
    report->bytes=bytes;
    report->logical_bytes=(uint64_t)state->track[track].sectors*KUI_DATA_BYTES;
    report->data_track=plan->tracks[track].number;
    return true;
}

static enum kui_capture_export_result container(const struct kui_capture_plan *plan,
    const struct kui_checkpoint *state,enum kui_capture_format format,const struct kui_capture_export_io *io,
    uint64_t existing_bytes,struct kui_capture_export_report *report) {
    if(!report) return KUI_EXPORT_FAILED;
    memset(report,0,sizeof(*report));
    if(!io || !io->track_read || !io->read || (!existing_bytes && (!io->write || !io->sync)) ||
       format==KUI_CAPTURE_FORMAT_GDI_2048 || !kui_capture_export_preflight(plan,state,format,NULL,0))
        return KUI_EXPORT_FAILED;
    for(unsigned i=0;i<plan->count;i++)
        if(state->track[i].sectors!=plan->tracks[i].end-plan->tracks[i].start) return KUI_EXPORT_FAILED;
    if(stopped(io)) return KUI_EXPORT_STOPPED;
    struct kui_capture_export_report result={0};
    if(format==KUI_CAPTURE_FORMAT_CHD) {
        enum kui_capture_export_result status=kui_export_chd(plan,state,io,existing_bytes,&result);
        if(status!=KUI_EXPORT_COMPLETE) return status;
    } else if(!ciso(plan,state,format,io,existing_bytes,&result)) {
        return stopped(io)?KUI_EXPORT_STOPPED:KUI_EXPORT_FAILED;
    }
    /* Hash the complete finalized container, including the header/map/metadata.
     * These hashes are independent of the captured track digests. */
    struct kui_sha256 hash;
    kui_sha256_init(&hash);
    for(uint64_t offset=0;offset<result.bytes;) {
        if(stopped(io)) return KUI_EXPORT_STOPPED;
        size_t n=result.bytes-offset>sizeof(chunk)?sizeof(chunk):(size_t)(result.bytes-offset);
        if(!io->read(io->ctx,offset,chunk,n)) return KUI_EXPORT_FAILED;
        kui_sha256_update(&hash,chunk,n);
        result.crc32=kui_crc32_capture(result.crc32,chunk,n);
        offset+=n;
    }
    if(!existing_bytes && !io->sync(io->ctx)) return KUI_EXPORT_FAILED;
    kui_sha256_digest(&hash,result.sha256);
    *report=result;
    return KUI_EXPORT_COMPLETE;
}

enum kui_capture_export_result kui_capture_export_write(const struct kui_capture_plan *plan,
    const struct kui_checkpoint *state,enum kui_capture_format format,const struct kui_capture_export_io *io,
    struct kui_capture_export_report *report) {
    return container(plan,state,format,io,0,report);
}

enum kui_capture_export_result kui_export_verify(const struct kui_capture_plan *plan,
    const struct kui_checkpoint *state,const struct kui_capture_export_io *io,uint64_t bytes,
    struct kui_capture_export_report *report) {
    if(!state || !bytes) {
        if(report) memset(report,0,sizeof(*report));
        return KUI_EXPORT_FAILED;
    }
    return container(plan,state,state->format,io,bytes,report);
}
