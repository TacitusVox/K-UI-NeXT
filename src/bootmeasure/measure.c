/* SPDX-License-Identifier: GPL-3.0-only */
/* What a boot disc does at every start, each part timed on the console it has
 * to run on. The parts are the disc's own code or its exact loops, run in
 * buffers of their own. Nothing on the card changes except the saved log. */
#include "boot_measure.h"
#include "platform.h"
#include "boot_storage.h"
#include "kui/boot_volume.h"
#include "kui/media.h"
#include "kui/runtime.h"
#include "kui/splash.h"
#include "kui/storage.h"
#include "kui/storage_policy.h"
#include "kui/target.h"
#include <dc/spu.h>
#include <dc/sq.h>
#include <dc/video.h>
#include <kos/thread.h>
#include <kos/timer.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MIB (1024u*1024u)
/* 256 sectors: the card driver repeats a late answer for no larger request. */
#define WHOLE_PIECE (128u*1024u)
/* Microseconds as milliseconds with one decimal, for "%lu.%lu". */
#define MS(us) (unsigned long)((us)/1000u),(unsigned long)((us)/100u%10u)
/* A RAM address round the caches: how the jump reads, writes and fetches with
 * both caches off, and how the starter fills and checks the program. */
#ifdef KUI_ON_CONSOLE
#define UNCACHED(p) ((uintptr_t)(p)|0x20000000u)
#else
#define UNCACHED(p) ((uintptr_t)(p))
#endif

volatile bool kui_measure_quiet;
/* The closing page: these lines, the report's name and the end notice. */
static char results[10][77];
static unsigned result_count,reports;
static char report_path[64];
static uint64_t marks[KUI_MEASURE_STEPS];
static uint64_t memory_clear;

static uint64_t now(void) {return timer_us_gettime64();}
static uint64_t better(const uint64_t us[2]) {return us[0]<us[1]?us[0]:us[1];}

static void __attribute__((format(printf,1,2))) note(const char *format,...) {
    char spare[sizeof(results[0])];
    char *line=result_count<sizeof(results)/sizeof(results[0])?results[result_count++]:spare;
    va_list args;
    va_start(args,format);vsnprintf(line,sizeof(spare),format,args);va_end(args);
    kui_log("%s",line);
}
void kui_measure_mark(enum kui_measure_step step) {marks[step]=now();}
void kui_measure_saved(const char *path) {
    ++reports;
    snprintf(report_path,sizeof(report_path),"%s",path);
}

/* A redraw takes about 40 ms of the processor. Let the screen catch up with
 * the log, then keep it still until the timed part is over. */
static void still(void) {thd_sleep(700);kui_measure_quiet=true;thd_sleep(100);}
static void moving(void) {kui_measure_quiet=false;}

/* --- memory ---------------------------------------------------------------- */
typedef void (*copy_fn)(const uint32_t *,uint32_t *,uint32_t);
/* KOS copies the next program into place with this loop, both caches off
 * (arch_exec's trampoline, execasm.s). The link check compares its bytes. */
static void __attribute__((noinline,aligned(32))) copy_loop(const uint32_t *from,uint32_t *to,uint32_t words) {
#ifdef KUI_SH_COMPILER
    register const uint32_t *r0 __asm__("r0")=from;
    register uint32_t *r1 __asm__("r1")=to;
    register uint32_t r2 __asm__("r2")=words;
    __asm__ __volatile__(
        "   .align 2\n"
        "1: mov.l @r0+,r3\n"
        "   mov.l r3,@r1\n"
        "   add #-1,r2\n"
        "   cmp/pl r2\n"
        "   bt.s 1b\n"
        "   add #4,r1\n"
        : "+r"(r0),"+r"(r1),"+r"(r2) : : "r3","t","memory");
#else
    memcpy(to,from,words*4u);
#endif
}
/* Line by line, as disc.c does it. In code built with -Os KOS's own
 * dcache_purge_range() does nothing from 39,936 bytes on: it writes 0 to the
 * cache's address array with the association bit set, which only an entry of
 * tag 0 would obey. The link check keeps it out of every boot program. */
static void __attribute__((noinline)) purge(const void *from,size_t bytes) {
#ifdef KUI_SH_COMPILER
    for(uintptr_t at=(uintptr_t)from&~(uintptr_t)31u,end=(uintptr_t)from+bytes;at<end;at+=32u)
        __asm__ __volatile__("ocbp @%0"::"r"(at):"memory");
#else
    (void)from;(void)bytes;
#endif
}
enum copy_way { COPY_TODAY, COPY_CACHED, COPY_BURST, COPY_WAYS };
static bool timed_copy(enum copy_way way,const uint32_t *from,uint32_t *to,uint64_t *us) {
    memset(to,0,MIB);
    /* RAM has to hold both buffers and the cache neither of them. */
    purge(from,MIB);
    purge(to,MIB);
    uint64_t start=now();
    if(way==COPY_TODAY)
        ((copy_fn)UNCACHED(copy_loop))((const uint32_t *)UNCACHED(from),(uint32_t *)UNCACHED(to),MIB/4u);
    else if(way==COPY_CACHED) copy_loop(from,(uint32_t *)UNCACHED(to),MIB/4u);
    else {sq_cpy(to,from,MIB);sq_wait();}
    *us=now()-start;
    return !memcmp(from,to,MIB);
}
static bool memory_parts(void) {
    uint32_t *from=aligned_alloc(32u,MIB),*to=aligned_alloc(32u,MIB);
    uint64_t copy[COPY_WAYS][2],check[2],starter[2],clear[2];
    unsigned wrong=0;
    const bool room=from && to;
    if(!room) note("Memory parts not measured: no room");
    else {
        uint32_t x=0x2545f491u;
        for(unsigned i=0;i<MIB/4u;i++) {x^=x<<13;x^=x>>17;x^=x<<5;from[i]=x;}
        still();
        for(unsigned pass=0;pass<2u;pass++) {
            for(unsigned way=0;way<COPY_WAYS;way++)
                if(!timed_copy((enum copy_way)way,from,to,&copy[way][pass])) wrong|=1u<<way;
            purge(from,MIB);
            uint64_t start=now();
            uint32_t crc=kui_crc32(0,from,MIB);
            check[pass]=now()-start;
            start=now();
            if(crc!=kui_stage1_crc32(0,(const void *)UNCACHED(from),MIB)) wrong|=1u<<COPY_WAYS;
            starter[pass]=now()-start;
            start=now();
            memset(to,0,MIB);
            clear[pass]=now()-start;
        }
        moving();
        for(unsigned pass=0;pass<2u;pass++) {
            kui_log("Pass %u: copy today %lu.%lu, cached %lu.%lu, burst %lu.%lu ms",pass+1u,
                MS(copy[COPY_TODAY][pass]),MS(copy[COPY_CACHED][pass]),MS(copy[COPY_BURST][pass]));
            kui_log("Pass %u: check K-UI %lu.%lu, starter %lu.%lu, clear %lu.%lu ms",pass+1u,
                MS(check[pass]),MS(starter[pass]),MS(clear[pass]));
        }
        if(wrong) kui_log("Wrong in memory:%s%s%s%s",wrong&1u<<COPY_TODAY?" copy today":"",
            wrong&1u<<COPY_CACHED?" copy cached":"",wrong&1u<<COPY_BURST?" copy burst":"",
            wrong&1u<<COPY_WAYS?" checksum":"");
        memory_clear=better(clear);
        note("Copy 1 MiB: today %lu.%lu, cached %lu.%lu, burst %lu.%lu ms%s",MS(better(copy[COPY_TODAY])),
            MS(better(copy[COPY_CACHED])),MS(better(copy[COPY_BURST])),wrong?" WRONG":"");
        note("Check 1 MiB: K-UI %lu.%lu, starter %lu.%lu ms",MS(better(check)),MS(better(starter)));
    }
    free(from);free(to);
    return room && !wrong;
}

/* --- pictures and the clears every program start and hand-over pays for ---- */
static bool picture_parts(void) {
    uint64_t us[3];
    bool good=true;
    still();
    for(unsigned i=0;i<3u;i++) {
        size_t bytes=0;
        const uint8_t *stored=kui_boot_splash_scene(i,&bytes);
        uint64_t start=now();
        uint16_t *pixels=stored?kui_splash_art_decode(stored,bytes):NULL;
        us[i]=now()-start;
        good&=pixels!=NULL;
        free(pixels);
    }
    moving();
    note("Unpack a picture: %lu.%lu, %lu.%lu, %lu.%lu ms%s",MS(us[0]),MS(us[1]),MS(us[2]),good?"":" WRONG");
    return good;
}
static void clear_parts(void) {
    still();
    /* As arch_exec's shutdown does it, then as every program start does it. */
    spu_disable();
    uint64_t start=now();
    spu_memset_sq(0,0,SPU_RAM_SIZE);
    uint64_t sound=now()-start;
    start=now();
    (void)spu_init();
    uint64_t begin=now()-start;
    start=now();
    vid_empty();   /* the picture comes back with the next line of the log */
    uint64_t video=now()-start;
    moving();
    kui_log("Sound chip start, its 10 ms pause included: %lu.%lu ms",MS(begin));
    note("Clear: sound 2 MiB %lu.%lu, video 8 MiB %lu.%lu, RAM 1 MiB %lu.%lu ms",
        MS(sound),MS(video),MS(memory_clear));
}

/* --- K-UI from the card ---------------------------------------------------- */
struct load { uint64_t open,mount,load,check,mark; uint32_t bytes; };
static bool load_today(unsigned device,struct load *out) {
    struct kui_runtime_image image;
    uint64_t start=now();
    bool good=kui_runtime_read(KUI_RUNTIME_PATH,&image,kui_log,kui_cancelled)==KUI_RUNTIME_OK;
    out->load=now()-start;
    out->bytes=image.info.payload_bytes;
    /* The boot program then searches the whole of it for the one record that
     * tells K-UI which card adapter it came from. This image is thrown away. */
    start=now();
    if(good && kui_storage_patch_boot(image.data,image.info.payload_bytes,device)) out->mark=now()-start;
    kui_runtime_free(&image);
    return good;
}
/* The same file and the same checks, but read from its first byte in pieces
 * that begin and end with a sector: one card request for 128 KiB. Today every
 * 32 KiB behind the 64-byte header take two, 63 sectors and one. */
static bool load_whole(struct load *out) {
    FIL file;
    struct kui_runtime_info info;
    const uint64_t begin=now();
    if(f_open(&file,KUI_RUNTIME_PATH,FA_READ)!=FR_OK) return false;
    const size_t size=(size_t)f_size(&file);
    uint8_t *data=size>KUI_RUNTIME_HEADER_BYTES && size<=KUI_RUNTIME_HEADER_BYTES+KUI_RUNTIME_MAX_BYTES?
        aligned_alloc(32u,(size+31u)&~(size_t)31u):NULL;
    bool good=data!=NULL;
    for(size_t at=0;good && at<size;at+=WHOLE_PIECE) {
        UINT n=(UINT)(size-at<WHOLE_PIECE?size-at:WHOLE_PIECE),done=0;
        good=!kui_cancelled() && f_read(&file,data+at,n,&done)==FR_OK && done==n;
    }
    if(f_close(&file)!=FR_OK) good=false;
    if(good && kui_runtime_header(data,size,&info)==KUI_RUNTIME_OK) {
        uint64_t start=now();
        good=kui_crc32(0,data+KUI_RUNTIME_HEADER_BYTES,info.payload_bytes)==info.crc32;
        out->check=now()-start;
        out->bytes=info.payload_bytes;
    } else good=false;
    out->load=now()-begin;
    free(data);
    return good;
}
/* One card session for each load, so that the card's own counters, which the
 * session logs when it closes, belong to that load alone. */
static bool load_once(unsigned device,bool whole,struct load *out) {
    struct kui_media_ops raw={0};
    struct kui_boot_layout layout;
    FATFS fs;
    bool good=false,mounted=false;
    *out=(struct load){0};
    uint64_t start=now();
    if(!kui_boot_read_open(device,&raw)) {kui_log("The card did not open.");return false;}
    out->open=now()-start;
    start=now();
    if(kui_boot_volume_scan(&raw,&layout)==KUI_BOOT_VOLUME_OK)
        for(unsigned i=0;i<layout.count && !mounted;i++)
            mounted=layout.candidates[i].kind!=KUI_BOOT_VOLUME_LINUX_CANDIDATE &&
                kui_media_boot_view(&raw,&layout.candidates[i].volume) && kui_mount(&fs,kui_log);
    out->mount=now()-start;
    if(mounted) {
        good=whole?load_whole(out):load_today(device,out);
        if(f_mount(NULL,"0:",0)!=FR_OK) good=false;
    }
    kui_media_set(NULL);
    kui_sd_disconnect();
    return good && !kui_boot_storage_halted();
}
static bool load_parts(unsigned device) {
    struct load run[2][2];
    bool good=true;
    for(unsigned i=0;i<4u && good && !kui_cancelled();i++) {
        struct load *one=&run[i&1u][i/2u];
        still();
        good=load_once(device,(i&1u)!=0,one);
        moving();
        kui_log("K-UI in %s pieces: %s, %lu bytes",i&1u?"whole":"today's",good?"good":"FAILED",(unsigned long)one->bytes);
        kui_log("  card start %lu.%lu, find and mount %lu.%lu, load %lu.%lu ms",MS(one->open),MS(one->mount),MS(one->load));
        if(one->check) kui_log("  of which the check %lu.%lu ms",MS(one->check));
        if(one->mark) kui_log("  then the search for the card record %lu.%lu ms",MS(one->mark));
    }
    if(kui_cancelled()) good=false;
    if(good) note("Load K-UI: today %lu.%lu, %lu.%lu; whole pieces %lu.%lu, %lu.%lu ms",
        MS(run[0][0].load),MS(run[0][1].load),MS(run[1][0].load),MS(run[1][1].load));
    else note("Load K-UI: not measured, the log says why");
    return good;
}
bool kui_measure_card(unsigned device) {
    note("Start: main %lu.%lu, picture %lu.%lu, stop at rest %lu.%lu, VMU %lu.%lu ms",
        MS(marks[KUI_MEASURE_MAIN]),MS(marks[KUI_MEASURE_PICTURE]-marks[KUI_MEASURE_MAIN]),
        MS(marks[KUI_MEASURE_STOP]-marks[KUI_MEASURE_PICTURE]),MS(marks[KUI_MEASURE_VMU]-marks[KUI_MEASURE_STOP]));
    bool good=memory_parts();
    if(!kui_cancelled()) good&=picture_parts();
    if(!kui_cancelled()) clear_parts();
    if(!kui_cancelled()) good&=load_parts(device);
    return good && !kui_cancelled();
}

/* --- the boot disc in the drive -------------------------------------------- */
/* The first command holds the way to the copy; the speed is that of the rest. */
struct disc_run { uint64_t first,rest; uint32_t sectors; unsigned commands,failed; };
static bool read_sectors(void *ctx,uint32_t fad,unsigned sectors,void *out) {
    (void)ctx;
    return kui_disc_measure_read(fad,sectors,out);
}
static int read_program(void *ctx,uint32_t fad,uint32_t count,void *out) {
    struct disc_run *run=ctx;
    /* A copy that fails three times is bad: do not spend minutes mending it. */
    if(run->failed>=3u || kui_cancelled()) return -1;
    uint64_t start=now();
    bool good=kui_disc_measure_read(fad,count,out);
    const uint64_t took=now()-start;
    if(!run->commands++) run->first=took;
    else {run->rest+=took;if(good) run->sectors+=count;}
    if(!good) ++run->failed;
    return good?0:-1;
}
/* The starter's own loader (src/bootstage/stage1_load.c) with this one copy to
 * choose from: 16 sectors a command, each piece checked, then the whole. */
static bool copy_part(const struct kui_boot_copies *table,uint32_t index) {
    static struct kui_boot_copies one;
    const size_t room=(table->image_bytes+KUI_BOOT_COPIES_SECTOR_BYTES-1u)&~(size_t)(KUI_BOOT_COPIES_SECTOR_BYTES-1u);
    uint8_t *program=aligned_alloc(32u,room);
    if(!program) {note("CD copy %lu not measured: no room",(unsigned long)index+1u);return false;}
    one=*table;
    one.copy_count=1u;
    one.copy_fad[0]=table->copy_fad[index];
    one.table_crc32=kui_stage1_crc32(0,&one,offsetof(struct kui_boot_copies,table_crc32));
    memset(program,0,room);
    purge(program,room);
    struct disc_run run={0};
    still();
    uint64_t start=now();
    enum kui_stage1_result result=kui_stage1_load(&one,(uint8_t *)UNCACHED(program),read_program,&run);
    uint64_t total=now()-start;
    moving();
    const uint64_t read=run.first+run.rest;
    note("CD copy %lu: %lu KiB/s, read %lu.%lu, check %lu.%lu ms, %s",(unsigned long)index+1u,
        run.rest?(unsigned long)(run.sectors*UINT64_C(2000000)/run.rest):0ul,MS(read),MS(total-read),
        result==KUI_STAGE1_OK?(run.failed?"MENDED":"no errors"):kui_cancelled()?"stopped":
        result==KUI_STAGE1_UNREADABLE?"UNREADABLE":"DAMAGED");
    kui_log("  its first command, the way there included: %lu.%lu ms",MS(run.first));
    /* After a command that could not be ended the drive may still write here. */
    if(!kui_disc_reset_required()) free(program);
    return result==KUI_STAGE1_OK;
}
bool kui_measure_disc(void) {
    static struct kui_toc sessions[2];
    static struct kui_boot_copies table;
    const char *problem=NULL;
    uint8_t *work=NULL;
    uint32_t track=0;
    bool cd=false,good=false,stopped=true;
    uint64_t stop[2]={0};
    kui_log("Now the boot disc. It stays in the drive.");
    still();
    uint64_t start=now();
    /* Waits up to 10 s while the disc spins up, as a game start does. */
    enum kui_disc_launch_prepare_result ready=kui_disc_prepare_launch(sessions,&cd,NULL);
    uint64_t spin=now()-start;
    moving();
    if(ready==KUI_DISC_LAUNCH_OPEN) problem="the lid is open";
    else if(ready==KUI_DISC_LAUNCH_NO_DISC) problem="no disc in the drive";
    else if(ready!=KUI_DISC_LAUNCH_PREPARED) problem="the drive did not get ready";
    else if(!cd) problem="this is not a CD";
    else for(unsigned i=0;i<sessions[0].count;i++)
        if(sessions[0].tracks[i].control&4u) track=sessions[0].tracks[i].start;
    if(!problem && !track) problem="no data on it";
    if(!problem && !kui_disc_measure_begin()) problem="its sectors were refused";
    if(!problem && !(work=aligned_alloc(32u,2u*KUI_MEASURE_STAGE_BYTES))) problem="no room";
    if(!problem) problem=kui_measure_find_table(read_sectors,NULL,track,work,&table);
    if(!kui_disc_reset_required()) free(work);
    if(problem) note("CD not measured: %s",problem);
    else {
        kui_log("The disc's program: %lu bytes, %lu copies at %lu, %lu, %lu",(unsigned long)table.image_bytes,
            (unsigned long)table.copy_count,(unsigned long)table.copy_fad[0],(unsigned long)table.copy_fad[1],
            (unsigned long)table.copy_fad[2]);
        good=true;
        for(uint32_t i=0;i<table.copy_count && !kui_cancelled() && !kui_disc_reset_required();i++)
            good&=copy_part(&table,i);
    }
    /* From a turning disc, as at every start, and once more at rest. */
    still();
    for(unsigned i=0;i<2u && stopped;i++) {
        start=now();
        stopped=kui_disc_stop();
        stop[i]=now()-start;
    }
    moving();
    note("Drive: ready after %lu.%lu, stop %lu.%lu, again %lu.%lu ms%s",
        MS(spin),MS(stop[0]),MS(stop[1]),stopped?"":" FAILED");
    return good && stopped && !kui_cancelled();
}

void kui_measure_finish(void) {
    for(unsigned i=0;i<result_count;i++) kui_log("%s",results[i]);
    const char *end="MEASURING FINISHED. You can switch the console off.";
    if(reports>1u) kui_log("Saved: %s",report_path);
    else if(kui_cancelled()) end="STOPPED. Open Card tools again to repeat it.";
    else kui_log("%s Please photograph this page.",reports?"Saved without the CD part.":"NOT SAVED.");
    kui_log("%s",end);
}
