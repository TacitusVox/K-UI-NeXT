/* SPDX-License-Identifier: GPL-3.0-only */
/* How long this console takes to unpack one game sector in each candidate
 * format, and how small the sectors get (docs/sector-pack-times.md). The
 * sectors come from games on the card. They are packed here in RAM, unpacked
 * and compared. The card is only read, apart from the saved log, which holds
 * sizes and times but nothing of the games. */
#include "../bootmeasure/boot_measure.h"
#include "sector_codecs.h"
#include "platform.h"
#include "boot_storage.h"
#include "kui/boot_volume.h"
#include "kui/media.h"
#include "kui/runtime.h"
#include "kui/storage.h"
#include "kui/target.h"
#include "ff.h"
#include <kos/thread.h>
#include <kos/timer.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { SECTORS=200, ROUNDS=5, GAMES=3, GAMES_MAX=400, PATH_BYTES=300, GUARD=64, DAMAGE_EVERY=8 };
/* What a sector costs the processor today, and what of it grows with the
 * bytes taken from the card (console and source, docs/sector-pack-times.md). */
enum { RAW_US=445, CARD_BLOCK_US=86, FIXED_US=18 };

volatile bool kui_measure_quiet;
static char results[10][77];
static unsigned result_count,reports;
static char report_path[64];

static uint64_t now(void) {return timer_us_gettime64();}
static void __attribute__((format(printf,1,2))) note(const char *format,...) {
    char spare[sizeof(results[0])];
    char *line=result_count<sizeof(results)/sizeof(results[0])?results[result_count++]:spare;
    va_list args;
    va_start(args,format);vsnprintf(line,sizeof(spare),format,args);va_end(args);
    kui_log("%s",line);
}
void kui_measure_mark(enum kui_measure_step step) {(void)step;}
void kui_measure_saved(const char *path) {
    ++reports;
    snprintf(report_path,sizeof(report_path),"%s",path);
}

/* --- the candidates --------------------------------------------------------- */
typedef int (*unpack_fn)(const uint8_t *,uint32_t,uint8_t *,uint32_t);
enum format { LZ4, LZO, ZX, FORMATS };
enum way { WAY_LZ4, WAY_LZO, WAY_LZO_FAST, WAY_ZX, WAYS };
static const struct {const char *name;unpack_fn unpack;enum format format;bool checked;} ways[WAYS]={
    {"LZ4",kui_lz4_unpack,LZ4,true},
    {"LZO",kui_lzo_unpack,LZO,true},
    {"LZO unchecked",kui_lzo_unpack_fast,LZO,false},
    {"ZX0 type",kui_zx_unpack,ZX,true},
};
struct tally {
    unsigned sectors,blank,stored[FORMATS],wrong;
    uint64_t bytes[FORMATS],pack_us[FORMATS];
    uint64_t all_us[WAYS],best_us[WAYS];       /* every round; each sector's quickest */
    uint32_t slowest[WAYS],peak[WAYS];         /* of the quickest; of every round */
    unsigned damaged[WAYS],passed[WAYS];
};
struct room {
    _Alignas(32) uint8_t in[2352u+16u];        /* one raw sector */
    _Alignas(32) uint8_t packed[KUI_SECTOR_PACK_BYTES+64u];
    _Alignas(32) uint8_t damaged[KUI_SECTOR_PACK_BYTES+64u];
    _Alignas(32) uint8_t out[GUARD+KUI_SECTOR_BYTES+GUARD];
    _Alignas(32) uint8_t work[KUI_LZO_WORK_BYTES];
};
static uint32_t noise=0x2545f491u;
static uint32_t chance(void) {noise^=noise<<13;noise^=noise>>17;noise^=noise<<5;return noise;}

/* Write back and forget, line by line: a reader finds its input and output
 * outside the cache (measure.c says why not dcache_purge_range). */
static void purge(const void *from,size_t bytes) {
#ifdef KUI_SH_COMPILER
    for(uintptr_t at=(uintptr_t)from&~(uintptr_t)31u,end=(uintptr_t)from+bytes;at<end;at+=32u)
        __asm__ __volatile__("ocbp @%0"::"r"(at):"memory");
#else
    (void)from;(void)bytes;
#endif
}
static int pack(enum format format,const uint8_t *sector,struct room *room) {
    if(format==LZ4) return kui_lz4_pack(sector,room->packed);
    if(format==ZX) return kui_zx_pack(sector,room->packed);
    return kui_lzo_pack(sector,room->packed,room->work);
}
static bool guards_hold(const struct room *room) {
    for(unsigned i=0;i<GUARD;i++)
        if(room->out[i]!=0xa5u || room->out[GUARD+KUI_SECTOR_BYTES+i]!=0xa5u) return false;
    return true;
}
/* Half a block, single wrong bits and noise. A wrong literal still makes a
 * full sector, so only the half block has to be refused; the memory round
 * the output must survive all of them. */
static void damage(enum way way,uint32_t bytes,struct room *room,struct tally *t) {
    for(unsigned kind=0;kind<4u;kind++) {
        memcpy(room->damaged,room->packed,sizeof(room->damaged));
        if(kind==3u) for(uint32_t i=0;i<bytes;i++) room->damaged[i]=(uint8_t)chance();
        else if(kind) room->damaged[chance()%bytes]^=(uint8_t)(1u<<chance()%8u);
        memset(room->out,0xa5,sizeof(room->out));
        const int got=ways[way].unpack(room->damaged,kind?bytes:bytes/2u,room->out+GUARD,KUI_SECTOR_BYTES);
        ++t->damaged[way];
        if(got>(int)KUI_SECTOR_BYTES || (!kind && got==(int)KUI_SECTOR_BYTES) || !guards_hold(room)) ++t->passed[way];
    }
}
static void unpack(enum way way,const uint8_t *sector,uint32_t bytes,struct room *room,struct tally *t,bool harm) {
    uint32_t best=UINT32_MAX;
    /* The first call brings the code into the cache and is not counted. */
    for(unsigned round=0;round<=ROUNDS;round++) {
        memset(room->out,0xa5,sizeof(room->out));
        purge(room->out,sizeof(room->out));
        purge(room->packed,bytes+1u);
        const uint64_t start=now();
        const int got=ways[way].unpack(room->packed,bytes,room->out+GUARD,KUI_SECTOR_BYTES);
        const uint32_t took=(uint32_t)(now()-start);
        if(got!=(int)KUI_SECTOR_BYTES || memcmp(room->out+GUARD,sector,KUI_SECTOR_BYTES) || !guards_hold(room)) ++t->wrong;
        if(!round) continue;
        t->all_us[way]+=took;
        if(took>t->peak[way]) t->peak[way]=took;
        if(took<best) best=took;
    }
    t->best_us[way]+=best;
    if(best>t->slowest[way]) t->slowest[way]=best;
    if(harm && ways[way].checked) damage(way,bytes,room,t);
}
static void measure_sector(const uint8_t *sector,struct room *room,struct tally *t) {
    unsigned same=1;
    while(same<KUI_SECTOR_BYTES && sector[same]==sector[0]) ++same;
    if(same==KUI_SECTOR_BYTES) {++t->blank;return;}        /* padding: no game waits for it */
    const bool harm=t->sectors++%DAMAGE_EVERY==0;
    for(unsigned format=0;format<FORMATS;format++) {
        memset(room->packed,0,sizeof(room->packed));
        const uint64_t start=now();
        const int bytes=pack((enum format)format,sector,room);
        t->pack_us[format]+=now()-start;
        if(bytes<0) {++t->wrong;continue;}
        t->bytes[format]+=bytes?(unsigned)bytes:KUI_SECTOR_BYTES;
        if(!bytes) {++t->stored[format];continue;}         /* kept as it is: nothing to unpack */
        for(unsigned way=0;way<WAYS;way++)
            if(ways[way].format==(enum format)format)
                unpack((enum way)way,sector,(uint32_t)bytes,room,t,harm);
    }
}

/* --- the sectors ------------------------------------------------------------ */
struct source {char path[PATH_BYTES];uint32_t sectors,step,offset;};
static bool read_at(FIL *file,uint64_t at,void *out,UINT bytes) {
    UINT done=0;
    return f_lseek(file,(FSIZE_t)at)==FR_OK && f_read(file,out,bytes,&done)==FR_OK && done==bytes;
}
static unsigned payload(const uint8_t *raw) {              /* of a 2,352-byte data sector */
    static const uint8_t sync[12]={0,255,255,255,255,255,255,255,255,255,255,0};
    if(memcmp(raw,sync,sizeof(sync))) return 0;
    return raw[15]==1u?16u:raw[15]==2u?24u:0u;
}
static bool describe(struct source *s,struct room *room) {
    FIL file;
    if(f_open(&file,s->path,FA_READ)!=FR_OK) return false;
    const uint64_t size=f_size(&file);
    bool good=size>=1024u*1024u && read_at(&file,0,room->in,2352u);
    if(good) {
        s->offset=payload(room->in);
        s->step=s->offset?2352u:KUI_SECTOR_BYTES;
        const char *end=strrchr(s->path,'.');
        /* Without sync bytes: a plain 2,048-byte image, or a music track. */
        if(!s->offset && memcmp(room->in,"SEGA SEGAKATANA",15u) &&
           !(end && (end[1]|32)=='i' && (end[2]|32)=='s' && (end[3]|32)=='o')) good=false;
        s->sectors=(uint32_t)(size/s->step);
    }
    if(f_close(&file)!=FR_OK) good=false;
    return good;
}
static bool is_track(const char *name) {
    const char *end=strrchr(name,'.');
    if(!end || strlen(end)!=4u) return false;
    const char a=(char)(end[1]|32),b=(char)(end[2]|32),c=(char)(end[3]|32);
    return (a=='b' && b=='i' && c=='n') || (a=='i' && b=='s' && c=='o');
}
/* Every folder below /Games, up to two levels down, that holds a track of at
 * least 1 MiB is one game; its largest track is the one to read. */
struct search {char path[PATH_BYTES];unsigned found,want,count;struct source *out;struct room *room;};
static void search_folder(struct search *s,unsigned depth) {
    DIR folder;
    FILINFO item;
    const size_t length=strlen(s->path);
    FSIZE_t largest=1024u*1024u-1u;
    char track[PATH_BYTES]="";
    if(f_opendir(&folder,s->path)!=FR_OK) return;
    while(s->found<GAMES_MAX && !kui_cancelled() && f_readdir(&folder,&item)==FR_OK && item.fname[0]) {
        const int n=snprintf(s->path+length,sizeof(s->path)-length,"/%s",item.fname);
        if(n>0 && (size_t)n<sizeof(s->path)-length) {
            if(item.fattrib&AM_DIR) {if(depth && item.fname[0]!='.') search_folder(s,depth-1u);}
            else if(item.fsize>largest && is_track(item.fname)) {
                largest=item.fsize;
                memcpy(track,s->path,sizeof(track));
            }
        }
        s->path[length]=0;
    }
    (void)f_closedir(&folder);
    if(!track[0]) return;
    const unsigned index=s->found++;
    /* Second pass: the first usable game from each wanted place on. */
    if(!s->out || s->count>=GAMES || index<s->want*s->count/GAMES) return;
    struct source *one=&s->out[s->count];
    memcpy(one->path,track,sizeof(one->path));
    if(describe(one,s->room)) ++s->count;
}
static unsigned find_games(struct source out[GAMES],struct room *room,unsigned *found) {
    static struct search s;
    for(unsigned pass=0;pass<2u;pass++) {
        const unsigned want=pass?s.found:0;
        s=(struct search){.want=want,.out=pass?out:NULL,.room=room};
        strcpy(s.path,"0:/Games");
        search_folder(&s,2u);
        if(!s.found) break;
    }
    *found=s.found;
    return s.count;
}

/* --- one source ------------------------------------------------------------- */
static unsigned share(uint64_t part,uint64_t whole,unsigned parts) {
    return whole?(unsigned)((part*parts+whole/2u)/whole):0u;
}
#define PER_MILLE(part,whole) share(part,whole,1000u)
#define TENTHS(total,count) share(total,count,10u)
static uint32_t estimate(const struct tally *t,enum way way) {
    const uint64_t full=(uint64_t)t->sectors*KUI_SECTOR_BYTES;
    if(!full) return 0;
    return (uint32_t)((CARD_BLOCK_US*4u*t->bytes[ways[way].format]+full/2u)/full+CARD_BLOCK_US*6u/100u+
        FIXED_US+t->all_us[way]/(ROUNDS*t->sectors));
}
static void report(const char *name,const struct tally *t) {
    kui_log("%s: %u sectors, %u blank ones left out, %u wrong",name,t->sectors,t->blank,t->wrong);
    for(unsigned f=0;f<FORMATS;f++) {
        static const char *const names[FORMATS]={"LZ4","LZO","ZX0 type"};
        const unsigned pack_us=TENTHS(t->pack_us[f],t->sectors);
        kui_log("  %s: size .%03u, %u kept as they are, pack %u.%u us",names[f],
            PER_MILLE(t->bytes[f],(uint64_t)t->sectors*KUI_SECTOR_BYTES),t->stored[f],pack_us/10u,pack_us%10u);
    }
    for(unsigned w=0;w<WAYS;w++) {
        const unsigned packed=t->sectors-t->stored[ways[w].format];
        const unsigned all=TENTHS(t->all_us[w],packed*ROUNDS),best=TENTHS(t->best_us[w],packed);
        kui_log("  %s: unpack %u.%u us, quickest rounds %u.%u, slowest sector %lu, peak %lu",ways[w].name,
            all/10u,all%10u,best/10u,best%10u,(unsigned long)t->slowest[w],(unsigned long)t->peak[w]);
        if(ways[w].checked) kui_log("  %s: %u damaged blocks, %u got through",ways[w].name,t->damaged[w],t->passed[w]);
    }
}
static void add(struct tally *all,const struct tally *one) {
    all->sectors+=one->sectors;all->blank+=one->blank;all->wrong+=one->wrong;
    for(unsigned f=0;f<FORMATS;f++) {
        all->stored[f]+=one->stored[f];all->bytes[f]+=one->bytes[f];all->pack_us[f]+=one->pack_us[f];
    }
    for(unsigned w=0;w<WAYS;w++) {
        all->all_us[w]+=one->all_us[w];all->best_us[w]+=one->best_us[w];
        if(one->slowest[w]>all->slowest[w]) all->slowest[w]=one->slowest[w];
        if(one->peak[w]>all->peak[w]) all->peak[w]=one->peak[w];
        all->damaged[w]+=one->damaged[w];all->passed[w]+=one->passed[w];
    }
}
static bool measure_source(const struct source *s,struct room *room,struct tally *t) {
    FIL file;
    if(f_open(&file,s->path,FA_READ)!=FR_OK) return false;
    bool good=true;
    /* Let the screen catch up, then keep it still: a redraw takes 40 ms. */
    thd_sleep(700);kui_measure_quiet=true;thd_sleep(100);
    for(unsigned i=0;i<SECTORS && good && !kui_cancelled();i++) {
        const uint32_t sector=(uint32_t)((2u*i+1u)*(uint64_t)s->sectors/(2u*SECTORS));
        good=read_at(&file,(uint64_t)sector*s->step,room->in,(UINT)s->step);
        /* A raw image may hold other sectors between its data. */
        const unsigned offset=s->offset?payload(room->in):0;
        if(!good || (s->offset && !offset)) continue;
        memmove(room->in,room->in+offset,KUI_SECTOR_BYTES);
        measure_sector(room->in,room,t);
    }
    kui_measure_quiet=false;
    if(f_close(&file)!=FR_OK) good=false;
    return good;
}
static bool measure_all(struct room *room) {
    static struct source games[GAMES];
    static struct tally all,one;
    unsigned found=0,count=find_games(games,room,&found);
    bool good=kui_lzo_start();
    if(kui_cancelled()) return false;
    if(count) note("Sectors from %u of the %u games in /Games",count,found);
    else {
        /* Real program code, if not a real game. */
        note("No game image in /Games. Using K-UI itself instead.");
        games[0]=(struct source){.step=KUI_SECTOR_BYTES};
        strcpy(games[0].path,KUI_RUNTIME_PATH);
        FILINFO info;
        if(f_stat(KUI_RUNTIME_PATH,&info)!=FR_OK || info.fsize<1024u*1024u) return false;
        games[0].sectors=(uint32_t)(info.fsize/KUI_SECTOR_BYTES);
        count=1;
    }
    for(unsigned i=0;i<count && !kui_cancelled();i++) {
        char name[24];
        snprintf(name,sizeof(name),"Source %u",i+1u);
        kui_log("%s of %u: about 5 seconds, the screen stands still",name,count);
        memset(&one,0,sizeof(one));
        if(!measure_source(&games[i],room,&one)) {kui_log("%s: the card did not read",name);good=false;}
        report(name,&one);
        add(&all,&one);
    }
    if(!all.sectors) return false;
    report("All sources",&all);
    unsigned passed=0,quickest=0;
    for(unsigned w=0;w<WAYS;w++) {
        const unsigned packed=all.sectors-all.stored[ways[w].format],us=TENTHS(all.all_us[w],packed*ROUNDS);
        note("%s: unpack %u.%u us, slowest %lu, size .%03u",ways[w].name,us/10u,us%10u,(unsigned long)all.slowest[w],
            PER_MILLE(all.bytes[ways[w].format],(uint64_t)all.sectors*KUI_SECTOR_BYTES));
        passed+=all.passed[w];
        if(estimate(&all,(enum way)w)<estimate(&all,(enum way)quickest)) quickest=w;
    }
    note("Work per sector: now %u us, LZ4 %lu, LZO %lu, ZX0 type %lu",(unsigned)RAW_US,
        (unsigned long)estimate(&all,WAY_LZ4),(unsigned long)estimate(&all,WAY_LZO),(unsigned long)estimate(&all,WAY_ZX));
    note("%u sectors, %s. Damaged blocks %s.",all.sectors,all.wrong?"SOME CAME OUT WRONG":"all came out right",
        passed?"GOT THROUGH":"were all caught");
    return good && !all.wrong && !passed && !kui_cancelled();
}

/* --- card session, as the boot program opens it ------------------------------ */
bool kui_measure_card(unsigned device) {
    struct kui_media_ops raw={0};
    struct kui_boot_layout layout;
    static FATFS fs;
    bool good=false,mounted=false;
    struct room *room=aligned_alloc(32u,(sizeof(*room)+31u)&~(size_t)31u);
    if(!room) {note("Not measured: no room");return false;}
    if(!kui_boot_read_open(device,&raw)) {note("Not measured: the card did not open");free(room);return false;}
    if(kui_boot_volume_scan(&raw,&layout)==KUI_BOOT_VOLUME_OK)
        for(unsigned i=0;i<layout.count && !mounted;i++)
            mounted=layout.candidates[i].kind!=KUI_BOOT_VOLUME_LINUX_CANDIDATE &&
                kui_media_boot_view(&raw,&layout.candidates[i].volume) && kui_mount(&fs,kui_log);
    if(mounted) {
        good=measure_all(room);
        if(f_mount(NULL,"0:",0)!=FR_OK) good=false;
    } else note("Not measured: no FAT32 or exFAT volume");
    kui_media_set(NULL);
    kui_sd_disconnect();
    free(room);
    return good && !kui_boot_storage_halted();
}
void kui_measure_finish(void) {
    for(unsigned i=0;i<result_count;i++) kui_log("%s",results[i]);
    if(reports) kui_log("Saved: %s",report_path);
    else kui_log("Nothing was saved. Please photograph this page.");
    kui_log(kui_cancelled()?"STOPPED.":"FINISHED. Put your usual Card tools back.");
}
