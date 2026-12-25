/* SPDX-License-Identifier: GPL-3.0-only */
/* Run the boot disc measuring job on the PC: the real job, drive adapter,
 * card loader, FatFs, pictures and starter. This file plays only the BIOS,
 * the card's bus, the clock and the console's own memory clears. The disc is
 * a rebuilt boot disc image. The checks here hold in every case; what each
 * case must report is in test_boot_measure.py. */
#define _POSIX_C_SOURCE 200809L
#include "../src/bootmeasure/boot_measure.h"
#include "platform.h"
#include "boot_storage.h"
#include "kui/boot_volume.h"
#include "kui/media.h"
#include "kui/runtime.h"
#include "kui/shell_font.h"
#include "kui/storage.h"
#include <arch/cache.h>
#include <dc/sq.h>
#include <dc/spu.h>
#include <dc/syscalls.h>
#include <dc/video.h>
#include <kos/rtc.h>
#include <kos/thread.h>
#include <kos/timer.h>
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { TRACK=11852, CDI_SECTOR=2336 };   /* the boot disc's data track */
static uint64_t us=2000,stop_at;
static FILE *disc,*card;
static long disc_base;
static uint64_t card_blocks;
static const char *fault="";
static char lines[2000][256];
static unsigned line_count,sessions_open,opens,reports,room,refuse_room;
static bool card_writable,halted;

static bool is(const char *name) {return !strcmp(fault,name);}

/* --- console ---------------------------------------------------------------- */
char test_cache_log[64];unsigned test_cache_n;uintptr_t test_cache_start[16];size_t test_cache_bytes[16];
uint64_t timer_us_gettime64(void) {return ++us;}
uint64_t timer_ms_gettime64(void) {return ++us/1000u;}
time_t rtc_boot_time(void) {return 1766700000;}
uint32_t kui_clock_fattime(void) {return 0;}
void thd_sleep(unsigned ms) {us+=ms*1000u;}
void thd_pass(void) {us+=200;}
bool kui_cancelled(void) {return stop_at && us>=stop_at;}
void kui_log(const char *format,...) {
    va_list args;va_start(args,format);
    assert(line_count<sizeof(lines)/sizeof(lines[0]));
    int n=vsnprintf(lines[line_count++],sizeof(lines[0]),format,args);va_end(args);
    assert(n>=0 && (size_t)n<sizeof(lines[0]));
}
void sq_cpy(void *to,const void *from,size_t bytes) {
    assert(kui_measure_quiet && !((uintptr_t)to&31u) && !(bytes&31u));
    memcpy(to,from,bytes);us+=12345;
}
void sq_wait(void) {}
void spu_disable(void) {assert(kui_measure_quiet);us+=10;}
void spu_memset_sq(uintptr_t to,uint32_t what,size_t bytes) {assert(!to && !what && bytes==2u<<20);us+=54321;}
int spu_init(void) {us+=70000;return 0;}
void vid_empty(void) {assert(kui_measure_quiet);us+=8765;}
/* Room for the big buffers can be missing. */
void *__real_aligned_alloc(size_t alignment,size_t bytes);
void *__wrap_aligned_alloc(size_t alignment,size_t bytes) {
    assert(bytes%alignment==0);
    return ++room==refuse_room?NULL:__real_aligned_alloc(alignment,bytes);
}

/* --- drive: the BIOS calls the real adapter makes ---------------------------- */
static struct {
    int command,sector_type;
    cd_read_params_t read;
    cd_toc_t *toc;
    unsigned polls,inits,reads,failed;
    uint32_t head;
    bool aborted,turning,mode_set;
} bios;
static cd_disc_types_t disc_type(void) {return is("gdrom")?CD_GDROM:is("music")?CD_CDDA:CD_CDROM_XA;}
void kui_drive_init_bus(void) {}
int syscall_gdrom_check_drive(cd_check_drive_status_t *out) {
    out->disc_type=is("nodisc")?CD_CDDA:disc_type();
    out->status=is("open")?CD_STATUS_OPEN:is("nodisc")?CD_STATUS_NO_DISC:
        !bios.turning?CD_STATUS_STANDBY:CD_STATUS_PAUSED;
    return 0;
}
int syscall_gdrom_sector_mode(cd_sec_mode_params_t *p) {
    /* Exactly the starter's own selection for this disc. */
    assert(p->operation==0 && p->part==CDROM_READ_DATA_AREA && p->track_type==2048 && p->size==2048);
    bios.mode_set=true;
    return is("mode")?-1:0;
}
int syscall_gdrom_send_command(cd_cmd_code_t code,void *params) {
    assert(!bios.command && !sessions_open);
    bios.command=code;bios.polls=0;bios.aborted=false;
    if(code==CD_CMD_INIT) ++bios.inits;
    if(code==CD_CMD_GETTOC2) bios.toc=((cd_cmd_toc_params_t *)params)->toc;
    if(code==CD_CMD_PIOREAD) {
        bios.read=*(cd_read_params_t *)params;++bios.reads;
        assert(bios.mode_set && bios.turning && !bios.read.is_test && bios.read.num_sec<=16u);
    }
    return 7;
}
void syscall_gdrom_exec_server(void) {us+=5;}
void syscall_gdrom_abort_command(int handle) {assert(handle==7);bios.aborted=true;}
static void toc_of(cd_toc_t *t) {
    memset(t,0xff,sizeof(*t));
    if(is("gdrom")) {
        t->first=0x41010000u;t->last=0x01020000u;t->entry[0]=0x41000000u|150u;
        t->entry[1]=0x01000000u|650u;t->leadout_sector=0x01000000u|950u;
        return;
    }
    const unsigned data=is("music")?0u:0x40000000u;
    t->first=0x01010000u;t->last=data|0x01020000u;
    t->entry[0]=0x01000000u|150u;t->entry[1]=data|0x01000000u|(uint32_t)TRACK;
    t->leadout_sector=data|0x01000000u|90000u;
}
static bool sector(uint32_t fad,uint8_t *out) {
    uint8_t raw[CDI_SECTOR];
    assert(fad>=TRACK);
    if(fseek(disc,disc_base+(long)(fad-TRACK)*CDI_SECTOR,SEEK_SET) || fread(raw,1,sizeof(raw),disc)!=sizeof(raw)) return false;
    memcpy(out,raw+8,KUI_DATA_BYTES);
    return true;
}
/* The second copy's place on this disc, for the cases that damage it. */
static uint32_t second_copy;
static bool bad_sector(uint32_t fad) {
    if(is("scratch")) return fad==second_copy+100u;             /* never reads */
    if(is("dust")) return fad==second_copy+100u && !bios.failed; /* reads the second time */
    return is("hang") && fad==second_copy+100u;
}
int syscall_gdrom_check_command(int handle,cd_cmd_chk_status_t *detail) {
    assert(handle==7 && bios.command);
    us+=100;
    if(bios.aborted) {
        if(is("hang")) return 1;                 /* the command never ends */
        bios.command=0;return 0;
    }
    const int code=bios.command;
    if(code==CD_CMD_STOP) {us+=bios.turning?400000u:1500u;bios.turning=false;}
    else if(code==CD_CMD_INIT) {
        /* A CD that was stopped is "not ready" until it turns fast enough. */
        us+=900000;bios.turning=bios.inits>2u;
        if(!bios.turning) {detail->err1=2;bios.command=0;return -1;}
    } else if(code==CD_CMD_GETTOC2) toc_of(bios.toc);
    else {
        assert(code==CD_CMD_PIOREAD);
        us+=1000u*bios.read.num_sec+(bios.read.start_sec==bios.head?0u:300000u);
        bios.head=bios.read.start_sec+bios.read.num_sec;
        for(uint32_t i=0;i<bios.read.num_sec;i++) {
            const uint32_t fad=bios.read.start_sec+i;
            if(bad_sector(fad)) {
                if(is("hang")) return 1;
                ++bios.failed;detail->err1=3;detail->size=i*KUI_DATA_BYTES;bios.command=0;return -1;
            }
            if(!sector(fad,(uint8_t *)bios.read.buffer+i*KUI_DATA_BYTES)) {
                detail->err1=3;bios.command=0;return -1;
            }
            if(is("othercd") && fad==TRACK+16u) memset(bios.read.buffer,0,KUI_DATA_BYTES);
            if(is("silent") && fad==second_copy+100u) ((uint8_t *)bios.read.buffer)[i*KUI_DATA_BYTES+9u]^=1u;
        }
        detail->size=bios.read.num_sec*KUI_DATA_BYTES;
    }
    bios.command=0;
    return 2;
}

/* --- card: the bus only; volume scan, FatFs and the loader are real ---------- */
static uint64_t blocks(void *ctx) {(void)ctx;return card_blocks;}
static int card_read(void *ctx,uint32_t block,size_t count,uint8_t *data) {
    (void)ctx;
    assert(block<card_blocks && count<=card_blocks-block);
    if(!card_writable) assert(sessions_open && kui_measure_quiet && !bios.command);
    us+=350u*count;
    if(is("cardread") && opens>2u && count>=8u) return -1;    /* inside K-UI, second round */
    return fseeko(card,(off_t)block*512,SEEK_SET) || fread(data,512,count,card)!=count?-1:0;
}
static int card_write(void *ctx,uint32_t block,size_t count,const uint8_t *data) {
    (void)ctx;assert(card_writable);
    return fseeko(card,(off_t)block*512,SEEK_SET) || fwrite(data,512,count,card)!=count?-1:0;
}
static int card_sync(void *ctx) {(void)ctx;return fflush(card);}
bool kui_boot_read_open(unsigned transport,struct kui_media_ops *raw) {
    assert(transport==KUI_STORAGE_SCI && !sessions_open && !raw->read);
    us+=300000;++opens;
    if(is("cardopen")) return false;
    sessions_open=1;
    *raw=(struct kui_media_ops){.blocks=blocks,.read=card_read};
    return true;
}
void kui_sd_disconnect(void) {
    assert(sessions_open);sessions_open=0;
    if(is("cardhalt")) halted=true;
}
bool kui_boot_storage_halted(void) {return halted || kui_disc_reset_required() || kui_disc_read_pending(NULL);}
unsigned kui_storage_selected(void) {return KUI_STORAGE_SCI;}
static unsigned device_set=KUI_STORAGE_AUTO;
void kui_sd_set_params(unsigned transport,bool crc) {assert(crc && !sessions_open);device_set=transport;}

/* --- main.c's part, its own text --------------------------------------------- */
static void save_report(const char *trigger,const char *outcome,bool automatic) {
    assert(automatic && device_set==KUI_STORAGE_SCI && !sessions_open && !kui_measure_quiet);
    device_set=KUI_STORAGE_AUTO;
    if(kui_cancelled()) return;
    if(kui_boot_storage_halted()) {kui_log("REPORT REFUSED");return;}
    us+=900000;
    if(is("nosave") || kui_cancelled()) {kui_log("Report save FAILED or cancelled.");return;}
    char path[64];snprintf(path,sizeof(path),"/KUI/probes/p%04u/diagnostics.txt",++reports);
    kui_measure_saved(path);
    kui_log("Report saved: %s (%s: %s)",path,trigger,outcome);
}
#include "measure_operation.inc"

/* Put a K-UI on a freshly formatted card; the measuring runs only read it. */
static void seed(const char *from) {
    FATFS fs;FIL out;FILE *in=fopen(from,"rb");
    assert(in);
    card_writable=true;
    const struct kui_media_ops ops={.blocks=blocks,.read=card_read,.write=card_write,.sync=card_sync};
    kui_media_set(&ops);
    assert(kui_mount(&fs,kui_log) && f_mkdir("0:/KUI")==FR_OK);
    if(!is("empty")) {
        assert(f_open(&out,KUI_RUNTIME_PATH,FA_WRITE|FA_CREATE_NEW)==FR_OK);
        static uint8_t data[65536];size_t n;bool first=true;
        while((n=fread(data,1,sizeof(data),in))) {
            if(is("damaged") && first) data[5000]^=1u;
            first=false;
            UINT done;assert(f_write(&out,data,(UINT)n,&done)==FR_OK && done==n);
        }
        assert(f_close(&out)==FR_OK);
    }
    assert(f_mount(NULL,"0:",0)==FR_OK);
    kui_media_set(NULL);fclose(in);
}

/* seed card.img runtime.kui good|damaged|empty
 * run card.img disc.cdi track-base second-copy case number */
int main(int argc,char **argv) {
    const bool seeding=argc==5 && !strcmp(argv[1],"seed");
    assert(seeding || (argc==8 && !strcmp(argv[1],"run")));
    card=fopen(argv[2],seeding?"r+b":"rb");
    assert(card && !fseeko(card,0,SEEK_END));
    card_blocks=(uint64_t)ftello(card)/512u;
    fault=argv[seeding?4:6];
    if(seeding) {seed(argv[3]);return fclose(card);}
    disc=fopen(argv[3],"rb");disc_base=atol(argv[4]);second_copy=(uint32_t)atol(argv[5]);
    assert(disc);
    if(is("room")) refuse_room=(unsigned)atoi(argv[7]);

    /* Figures as wide as a console may give: the page must hold them. */
    us=888800;kui_measure_mark(KUI_MEASURE_MAIN);
    us+=888800;kui_measure_mark(KUI_MEASURE_PICTURE);
    us+=888800;kui_measure_mark(KUI_MEASURE_STOP);
    us+=888800;kui_measure_mark(KUI_MEASURE_VMU);
    const uint64_t began=us;
    if(is("stop")) stop_at=began+(uint64_t)atoll(argv[7]);
    measure_operation();
    const unsigned page=line_count;
    kui_measure_finish();

    assert(!kui_measure_quiet && !sessions_open);
    assert(line_count-page<=12u);                      /* all on one page */
    for(unsigned i=page;i<line_count;i++)
        assert(strlen(lines[i])<=76u && kui_shell_font_width(lines[i],false)<=598u-42u);
    /* A drive that answered is left stopped, as the boot program leaves it. */
    if(bios.inits && !kui_disc_reset_required()) assert(!bios.turning && !bios.command);
    for(unsigned i=0;i<line_count;i++) printf("%s%s\n",i==page?"--- closing page ---\n":"",lines[i]);
    printf("--- %u reports, %u reads, %llu us\n",reports,bios.reads,(unsigned long long)(us-began));
    return 0;
}
