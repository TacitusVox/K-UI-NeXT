/* SPDX-License-Identifier: GPL-3.0-only */
/* Boot-only discovery. No file system traversal in the resident or the game. */
#include "kui/hash.h"
#include "qvu_profiles.h"
static struct qvu_profile qvu_launch;
static struct qvu_profile *qvu_selected;
static struct qvu_file qvu_dirs[128], qvu_movies[48];
static unsigned qvu_ndirs, qvu_nmovies;
static bool qvu_read(uint32_t lba,uint32_t count) {
    if(!count || count>BOOT_CHUNK_SECTORS || lba<manifest.session_lba || lba>719850u-count)return false;
    last_card_result=kui_retail_storage_acquire(&card);
    if(last_card_result!=KUI_LOADER_SD_OK)return false;
    enum kui_game_result r=kui_retail_image_read(&image,lba,count,KUI_GAME_SECTOR_MODE1,
            raw_boot,(size_t)count*2048u);
    enum kui_loader_sd_result stop=kui_retail_storage_stop(&card);
    kui_retail_storage_release(&card);
    if(r!=KUI_GAME_OK || stop!=KUI_LOADER_SD_OK) {image.cache_valid=0;return false;}
    return true;
}
/* A CE ROM module can shadow its ISO file. Read the directory by address
 * within the loaded image. Unknown, ambiguous or compressed layouts decline. */
#define QVU_BASE 0x8c010000u
#define QVU_TEXT 0x7bbf9u
static bool qvu_inside(uint32_t x,uint32_t n,uint32_t end) {
    return x>=QVU_BASE && x<=end && n<=end-x;
}
static bool qvu_name(const uint8_t *s,const char *name) {
    while(*name) {
        unsigned c=*s++;
        if(c>='A' && c<='Z')c+=32u;
        if(c!=(unsigned)*name++)return false;
    }
    return !*s;
}
static bool qvu_rom(struct qvu_profile *p,const uint8_t *body,uint32_t bytes) {
    uint32_t h=word(body+68u);
    if(memcmp(body+64u,"ECEC",4) || (h&3u) || h!=word(body+0x1bac) ||
       !qvu_inside(h,84u,QVU_BASE+bytes))return false;
    const uint8_t *hdr=(const void *)(uintptr_t)h;
    if(!kui_ce_romhdr_layout_valid(hdr,QVU_BASE,bytes))return false;
    uint32_t n=word(hdr+16),end=word(hdr+12);
    if(!n || n>128u || !qvu_inside(h,84u+32u*n,end))return false;
    p->header=h;
    for(unsigned i=0;i<n;i++) {
        const uint8_t *t=hdr+84u+32u*i;
        uint32_t s=word(t+16);
        if(!qvu_inside(s,13u,end))return false;
        const uint8_t *name=(const void *)(uintptr_t)s;
        if(qvu_name(name,"amstream.dll"))return false;
        if(!qvu_name(name,"quartz.dll"))continue;
        uint32_t e=word(t+20),o=word(t+24);
        if(p->text || word(t+12)!=573522u || ((e|o)&3u) ||
           !qvu_inside(e,100u,h) || !qvu_inside(o,72u,h))return false;
        const uint8_t *eh=(const void *)(uintptr_t)e,*oh=(const void *)(uintptr_t)o;
        uint32_t base=word(eh+8),x=word(oh+12);
        if(word(eh)!=0x210e0003u || word(eh+20)!=0xb9000u ||
           base<0x10000u || base>0x2000000u-0xb9000u || (base&65535u) ||
           word(oh)!=QVU_TEXT || word(oh+4)!=0x1000u ||
           word(oh+8)!=0x7bc00u || (x&4095u) || x<QVU_BASE+0x10000u ||
           !qvu_inside(x,0x7bc00u,h) || word(oh+16)!=base+0x2001000u ||
           word(oh+20)!=0x60000020u)return false;
        const uint8_t *text=(const void *)(uintptr_t)x;
        if(word(text+0x50364u-4096u)!=base+0x8403cu ||
           word(text+0x5f450u-4096u)!=base+0xab37cu)return false;
        p->text=x;p->base=base;
    }
    return true;
}
/* Authenticate the complete code section against its full, hashed PE.
 * Pin every moved word by a bitmap, independently of the ROM load base.
 * The last byte is outside the last complete word. */
static uint8_t qvu_reloc[15840];
static const uint8_t qvu_map_sha[32]={
    0x02,0x47,0xf5,0x58,0x6e,0xb3,0x61,0x24,0x3b,0xa8,0x8a,0xf8,0xd5,0xfd,0x26,0xc8,
    0x0b,0x50,0x4e,0xc0,0x69,0xaf,0x14,0x07,0x0d,0x6b,0x8c,0xfd,0x06,0xe9,0xac,0xb0};
static bool qvu_compare(const struct qvu_profile *p,uint32_t offset,uint32_t amount) {
    const uint8_t *text=(const void *)(uintptr_t)p->text;
    for(uint32_t j=offset?0:1024u;j<amount;j+=4u) {
        uint32_t i=offset+j-1024u;
        if(i>=QVU_TEXT-1u)return i!=QVU_TEXT-1u || text[i]==raw_boot[j];
        uint32_t from=word(raw_boot+j),live=word(text+i);
        if(from==live)continue;
        if(from<0x10000000u || from>=0x100b9000u || live!=from-0x10000000u+p->base)return false;
        qvu_reloc[i>>5]|=(uint8_t)(1u<<((i>>2)&7u));
    }
    return true;
}
static bool qvu_hash(struct qvu_file f,const uint8_t expected[32],struct qvu_profile *rom) {
    uint32_t offset=0;
    if(rom)memset(qvu_reloc,0,sizeof(qvu_reloc));
    struct kui_sha256 hash;uint8_t sum[32];
    kui_sha256_init(&hash);
    while(f.bytes) {
        uint32_t sectors=(f.bytes+2047u)/2048u;
        if(sectors>BOOT_CHUNK_SECTORS)sectors=BOOT_CHUNK_SECTORS;
        if(!qvu_read(f.lba,sectors))return false;
        uint32_t amount=sectors*2048u;
        if(amount>f.bytes)amount=f.bytes;
        if(rom && !qvu_compare(rom,offset,amount))return false;
        offset+=amount;
        kui_sha256_update(&hash,raw_boot,amount);
        f.bytes-=amount;f.lba+=sectors;
    }
    kui_sha256_digest(&hash,sum);
    if(memcmp(expected,sum,32))return false;
    if(rom) {
        kui_sha256_init(&hash);
        kui_sha256_update(&hash,qvu_reloc,sizeof(qvu_reloc));
        kui_sha256_digest(&hash,sum);
        if(memcmp(qvu_map_sha,sum,32))return false;
        rom->text_crc=kui_retail_crc32(0,(const void *)(uintptr_t)rom->text,QVU_TEXT);
    }
    return true;
}
/* A ROM without a companion PE cannot be compared to a disc file. Use
 * the same authenticated relocation positions. Restore preferred addresses
 * only in the existing scratch buffer, then hash every byte of code. */
#include "qvu_reloc.h"
static bool qvu_rom_only(struct qvu_profile *p) {
    if(!p->text || p->quartz.lba)return false;
    unsigned pos=0;
    for(unsigned i=0;i<sizeof(qvu_positions);) {
        unsigned tag=qvu_positions[i++],n=1u+(tag&127u);
        if(n>sizeof(qvu_reloc)-pos)return false;
        if(tag&128u)memset(qvu_reloc+pos,0,n);
        else {
            if(n>sizeof(qvu_positions)-i)return false;
            memcpy(qvu_reloc+pos,qvu_positions+i,n);
            i+=n;
        }
        pos+=n;
    }
    if(pos!=sizeof(qvu_reloc))return false;
    struct kui_sha256 hash;
    uint8_t sum[32];
    kui_sha256_init(&hash);
    kui_sha256_update(&hash,qvu_reloc,sizeof(qvu_reloc));
    kui_sha256_digest(&hash,sum);
    if(memcmp(qvu_map_sha,sum,32))return false;
    const uint8_t *text=(const void *)(uintptr_t)p->text;
    kui_sha256_init(&hash);
    for(unsigned off=0;off<QVU_TEXT;off+=32768u) {
        unsigned n=QVU_TEXT-off;
        if(n>32768u)n=32768u;
        memcpy(raw_boot,text+off,n);
        for(unsigned j=0;j<n;j+=32u) {
            unsigned mask=qvu_reloc[(off+j)>>5];
            for(unsigned b=0;mask;b+=4,mask>>=1) {
                if(!(mask&1u))continue;
                if(j+b+4u>n)return false;
                uint8_t *slot=raw_boot+j+b;
                uint32_t value=word(slot)-p->base;
                if(value>=0xb9000u)return false;
                value+=0x10000000u;
                memcpy(slot,&value,4);
            }
        }
        kui_sha256_update(&hash,raw_boot,n);
    }
    kui_sha256_digest(&hash,sum);
    if(memcmp(qvu_text_sha,sum,32))return false;
    p->text_crc=kui_retail_crc32(0,text,QVU_TEXT);
    return true;
}
static bool qvu_dual(const uint8_t *p,uint32_t *n) {
    *n=word(p);
    return *n==(((uint32_t)p[4]<<24)|((uint32_t)p[5]<<16)|((uint32_t)p[6]<<8)|p[7]);
}
static bool qvu_extent(const uint8_t *p,struct qvu_file *f) {
    return !p[1] && !(p[25]&~3u) && !p[26] && !p[27] &&
        p[28]==1 && !p[29] && !p[30] && p[31]==1 &&
        qvu_dual(p+2,&f->lba) && qvu_dual(p+10,&f->bytes) &&
        f->lba>=manifest.session_lba && f->lba<719850u && f->bytes &&
        f->bytes<=(719850u-f->lba)*2048u;
}
static bool qvu_same(struct qvu_file a,struct qvu_file b) {return a.lba==b.lba && a.bytes==b.bytes;}
static bool qvu_ls(struct qvu_profile *cfg) {
#if KUI_CE_CDDA_QUARTZ && KUI_CE_CDDA_COMPACT
    struct qvu_file player={0,0};
    unsigned players=0,sfd=0;
#endif
    qvu_nmovies=0;qvu_ndirs=1;
    if(!qvu_read(manifest.session_lba+16u,1) || memcmp(raw_boot,"\1CD001\1",7) ||
       memcmp(raw_boot+128,"\0\10\10\0",4) ||
       raw_boot[156]!=34 || raw_boot[181]!=2 || raw_boot[188]!=1 || raw_boot[189] ||
       !qvu_extent(raw_boot+156,qvu_dirs))return false;
    unsigned budget=256,boots=0;
    for(unsigned d=0;d<qvu_ndirs;d++) {
        struct qvu_file dir=qvu_dirs[d];
        if(dir.bytes>65536u || (dir.bytes&2047u))return false;
        unsigned dots=0;
        for(uint32_t i=0;i<dir.bytes/2048u;i++) {
            if(!budget-- || !qvu_read(dir.lba+i,1))return false;
            for(unsigned pos=0;pos<2048u;) {
                const uint8_t *p=raw_boot+pos;
                unsigned n=*p;
                if(!n) {
                    for(;pos<2048u;pos++)if(raw_boot[pos])return false;
                    break;
                }
                if(n<34 || n>2048u-pos || !p[32] || p[32]>n-33u)return false;
                pos+=n;
                const uint8_t *s=p+33;unsigned z=p[32];
                struct qvu_file f;
                if(dots<2) {
                    if(i || z!=1 || s[0]!=dots || !(p[25]&2) || !qvu_extent(p,&f) ||
                       (!dots && !qvu_same(f,dir)))return false;
                    dots++;continue;
                }
                if(p[25]&2) {
                    if(!qvu_extent(p,&f) || qvu_ndirs>=128)return false;
                    for(unsigned j=0;j<qvu_ndirs;j++)if(qvu_dirs[j].lba==f.lba)return false;
                    qvu_dirs[qvu_ndirs++]=f;continue;
                }
                if(z>2 && s[z-2]==';' && s[z-1]=='1')z-=2;
                if(z==12 && !memcmp(s,"0WINCEOS.BIN",12)) {
                    if(d || boots++ || !qvu_extent(p,&f) || f.lba!=manifest.boot_lba ||
                       f.bytes!=manifest.boot_bytes)return false;
#if KUI_CE_CDDA_QUARTZ && KUI_CE_CDDA_COMPACT
                } else if(!d && z>4 && !memcmp(s+z-4,".EXE",4)) {
                    if(qvu_extent(p,&f) && f.bytes==QVU_SFD_BYTES) {player=f;players++;}
                } else if(!d && z>4 && !memcmp(s+z-4,".SFD",4)) {
                    if(qvu_extent(p,&f) && f.bytes>=65536u)sfd++;
#endif
                } else if(z==10 && !memcmp(s,"QUARTZ.DLL",10)) {
                    if(cfg->quartz.lba || !qvu_extent(p,&cfg->quartz) || cfg->quartz.bytes!=573522u)return false;
                } else if(z==12 && !memcmp(s,"AMSTREAM.DLL",12)) {
                    if(cfg->amstream.lba || !qvu_extent(p,&cfg->amstream) || cfg->amstream.bytes!=94806u)return false;
                } else if((z>=4 && !memcmp(s+z-4,".MPG",4)) || (z>=5 && !memcmp(s+z-5,".MPEG",5))) {
                    if(qvu_nmovies>=48 || !qvu_extent(p,&f) || f.bytes<65536u)return false;
                    qvu_movies[qvu_nmovies++]=f;
                }
            }
        }
        if(dots!=2)return false;
    }
#if KUI_CE_CDDA_QUARTZ && KUI_CE_CDDA_COMPACT
    /* File-backed player selection is exclusive. The presence of a DLL
     * alone does not imply the movies use Quartz. Pin the entire player
     * before allowing the Sofdec changes. No title string or fixed LBA. */
    if(boots==1 && !qvu_nmovies && !cfg->text && players==1 && sfd==11) {
        static const uint8_t expected[32]={
            0x76,0x3d,0x17,0x34,0xad,0x15,0xa7,0x98,0x45,0x8c,0x62,0xa4,0xd9,0x9e,0x41,0x85,
            0x0c,0x0d,0xde,0x25,0x51,0xb3,0x4e,0xc7,0x29,0x44,0x89,0x1b,0x2c,0x5e,0xc1,0xcc};
        if(!qvu_hash(player,expected,NULL))return false;
        cfg->quartz=player;
        cfg->binding.mode=QVU_SFD1;
        return true;
    }
#endif
    return boots==1 && qvu_nmovies && (cfg->quartz.lba || cfg->text) && cfg->amstream.lba;
}
/* Only qualify the observed MPEG-1 PS forms. Look for a sequence in the first
 * video PES. Unknown dimensions/rates keep the stock player. */
static unsigned qvu_video(struct qvu_file f) {
    if(!qvu_read(f.lba,3u) || memcmp(raw_boot,"\0\0\1\272",4) || (raw_boot[4]&0xf0u)!=0x20u)return 0;
    for(unsigned j=12;j+32u<=6144u;j++) {
        const uint8_t *p=raw_boot+j;
        if(p[0] || p[1] || p[2]!=1 || p[3]!=0xe0)continue;
        if(((unsigned)p[4]*256u+p[5])<26u)return 0;
        for(unsigned t=7;t<=23;t++) {
            const uint8_t *v=p+t;
            if(v[0] || v[1] || v[2]!=1 || v[3]!=0xb3)continue;
            if(v[4]!=0x14 || v[5] || v[6]!=0xf0)return 0;
            return v[7]&15u;
        }
        return 0;
    }
    return 0;
}
/* Two contiguous MPEG-1 Layer II frame headers at the computed spacing.
 * The accepted profiles all fit in the first packet. */
static bool qvu_audio(const uint8_t *p,unsigned have,unsigned *format) {
    if(have<32 || ((p[4]<<8)|p[5])<16 || p[6]!=0x40 || (p[8]>>4)!=2)return false;
    unsigned len=((unsigned)p[4]<<8)+p[5]+6u;
    if(len>have)return false;
    const uint8_t *a=p+13;
    if(a[0]!=255 || a[1]!=253 || (a[3]&3u)==2)return false;
    unsigned rate=a[2]&0xfcu,bytes;
    if(rate==0x88u && (a[3]>>6)==3) {bytes=576;*format=1;}
    else if((rate==0xa0u || rate==0xb0u) && (a[3]>>6)!=3) {
        bytes=rate==0xa0u?626u:731u;*format=0;
    } else return false;
    bytes+=(a[2]>>1)&1u;
    if(17u+bytes>len)return false;
    const uint8_t *b=a+bytes;
    return b[0]==255 && b[1]==253 && (b[2]&0xfcu)==rate && (b[3]&0xc0u)==(a[3]&0xc0u);
}
static bool qvu_format(struct qvu_file selected,unsigned *out) {
    unsigned format=0;
    /* A PS can contain a long video lead-in. Scan only at launch.
     * A 4 KiB overlap keeps the first PES together across a read boundary.
     * Never skip a malformed first audio packet to match a later one. */
    const unsigned cap=256u*1024u;
    const unsigned limit=selected.bytes<cap?selected.bytes:cap;
    for(unsigned step=0;step*2048u+4u<=limit;step+=14u) {
        unsigned left=limit-step*2048u,have=left>32768u?32768u:left;
        if(!qvu_read(selected.lba+step,(have+2047u)/2048u))return false;
        for(unsigned i=0;i+4<=have;i++) {
            if(have<left && i>=14u*2048u)break;
            const uint8_t *p=raw_boot+i;
            if(p[0] || p[1] || p[2]!=1 || (p[3]&0xe0)!=0xc0)continue;
            if(p[3]!=0xc0 || !qvu_audio(p,have-i,&format))return false;
            *out=format;
            return true;
        }
        if(have==left)break;
    }
    return false;
}
static bool qvu_pick(struct qvu_binding *plan,bool rom_only) {
    if(rom_only && qvu_nmovies>16u)return false;
    unsigned best=0;
    struct qvu_file selected={0,0};
    for(unsigned i=0;i<qvu_nmovies;i++) {
        struct qvu_file f=qvu_movies[i];
        unsigned fps=qvu_video(f);
        if(fps<3 || fps>5 || (rom_only && fps!=4))return false;
        if(fps>best || (fps==best && f.bytes>selected.bytes)) {best=fps;selected=f;}
    }
    unsigned ties=0;
    for(unsigned i=0;i<qvu_nmovies;i++)ties+=qvu_movies[i].bytes==selected.bytes;
    if(ties!=1)return false;
    unsigned format=0;
    if(rom_only) {
        /* Qualify every movie in this new family. Only the unique largest
         * graph can also request early PCM delivery or startup correction. */
        for(unsigned i=0;i<qvu_nmovies;i++)
            if(!qvu_format(qvu_movies[i],&format) || format)return false;
        plan->mode=3;
    } else {
        if(!qvu_format(selected,&format))return false;
        if(best==5 && !format)plan->mode=0;
        else if(best==4 && format)plan->mode=1;
        else if(best==3 && !format)plan->mode=2;
        else return false;
    }
    plan->movie_bytes=selected.bytes;
    return true;
}
static void qvu_bind(struct qvu_binding *b,uint32_t lba) {
    b->lba=lba;
    memcpy(b->code,qvu_template,QVU_SIZE);
    for(unsigned i=0;i<sizeof(qvu_modes)/sizeof(qvu_modes[0]);i++)
        b->code[qvu_modes[i].at]=qvu_modes[i].byte[b->mode];
    memcpy(b->code+QVU_SIZE_PACKED,&b->movie_bytes,4);
    memcpy(b->after,qvu_after[b->mode],sizeof(b->after));
    /* Equal-length CRC32s are affine. Apply just the new movie length delta
     * to the one precomputed 512-byte postimage containing this literal. */
    memset(raw_boot,0,512);
    memcpy(raw_boot+QVU_SIZE_BYTE,&b->movie_bytes,4);
    b->after[QVU_SIZE_BLOCK]^=kui_retail_crc32(0,raw_boot,512)^QVU_512_ZERO_CRC;
    b->crc=kui_retail_crc32(0,b,offsetof(struct qvu_binding,crc));
}
static __attribute__((noinline,noclone)) struct qvu_profile *qvu_admit(const uint8_t *ip,const uint8_t *body,
        uint32_t bytes,uint32_t body_crc,uint32_t prefix_crc) {
    struct qvu_profile *p=&qvu_launch;
    memset(p,0,sizeof(*p));
    if(!ip_windows_ce(ip) || memcmp(ip+96,"0WINCEOS.BIN    ",16) || manifest.session_lba!=45000u ||
       bytes<0xaa00u || bytes+sizeof(ce_prefix)!=manifest.boot_bytes || (uintptr_t)body!=0x8c010000u ||
       word(body+0x1914)!=0x8c02cc40u)return NULL;
    p->table=word(body+0x74c8);
    if((p->table&3u) || p->table<0x8c010000u || p->table>0x8cf8f000u ||
       ce_kernel[2]!=p->table+0x84u || ce_kernel[3]!=p->table+0x404u)return NULL;
    p->body_crc=body_crc;p->head_crc=prefix_crc;
    p->relay1=kui_retail_crc32(0,body+0x6250,180);
    p->relay2=kui_retail_crc32(0,body+0x734c,902);
    p->relay3=kui_retail_crc32(0,body+0xa974,108);
    if(!qvu_rom(p,body,bytes) || !qvu_ls(p))return NULL;
#if KUI_CE_CDDA_QUARTZ && KUI_CE_CDDA_COMPACT
    if(p->binding.mode==QVU_SFD1) {
        struct qvu_binding *b=&p->binding;
        b->lba=p->quartz.lba;
        b->movie_bytes=p->quartz.bytes;
        b->crc=kui_retail_crc32(0,b,offsetof(struct qvu_binding,crc));
        return p;
    }
#endif
    if(!qvu_hash(p->amstream,qvu_amstream_sha,NULL) ||
       !(p->quartz.lba?qvu_hash(p->quartz,qvu_quartz_sha,p->text?p:NULL):qvu_rom_only(p)) ||
       !qvu_pick(&p->binding,!p->quartz.lba)) {
        return NULL;
    }
    if(p->text) {
        /* No RAM is removed for an embedded provider. Keep the proven
         * uniqueness and free-memory checks even on this path. */
        struct kui_ce_ram_pool_plan check;
        if(kui_ce_ram_pool_plan(body,QVU_BASE,bytes,KUI_RETAIL_CE_POOL_BYTES,
                KUI_RETAIL_CE_POOL_KEEP,&check)!=KUI_CE_RAM_POOL_OK ||
           check.header!=p->header || check.ram_end!=QVU_END)return NULL;
    }
    qvu_bind(&p->binding,p->text?0:p->quartz.lba);
    return p;
}
