/* SPDX-License-Identifier: GPL-3.0-only */
/* The Games scan over the production FatFs glue and media layer on a card
 * image: how many card reads it needs, and that the catalogue it saves does
 * not depend on the order of the work. Driven by test_games_scan_reads.py. */
#define _POSIX_C_SOURCE 200809L
#include "kui/games.h"
#include "kui/games_covers.h"
#include "kui/games_identity.h"
#include "kui/games_library.h"
#include "kui/games_storage.h"
#include "kui/game_cover.h"
#include "kui/media.h"
#include "kui/storage.h"
#include "ff.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

#define GAMES "/Games"
static struct {
    FILE *image;
    uint64_t blocks;
    bool connected,counting,marking;
    unsigned long reads,writes;  /* card commands while counting */
    unsigned long sectors;       /* sectors those reads returned */
    uint16_t *fetched;           /* per sector: one-sector reads while counting */
    uint8_t *listed;             /* directory sectors of the scanned folder */
    unsigned long fat_first,fat_end;
    unsigned long polls,stop_at; /* the scan's stop requests */
    unsigned long fail_at;       /* the card read that fails, and all after it */
    unsigned root_opens;         /* times the scanned folder was opened */
    unsigned limit_logs;         /* "holds N items; the limit is" lines */
    char last_log[256];
    unsigned failures;
} test;
static struct {uint8_t *gdi,*track1,*track2,*track3;size_t gdi_bytes,track1_bytes,track2_bytes,track3_bytes;} fixture;

static void check(bool ok,const char *format,...) {
    if(ok)return;
    ++test.failures;
    va_list args;va_start(args,format);fputs("FAIL ",stdout);vprintf(format,args);va_end(args);putchar('\n');
}
static void require(bool ok,const char *what) {
    if(ok)return;
    printf("FAIL setup: %s\n",what);exit(1);
}
static void log_line(const char *format,...) {
    va_list args;va_start(args,format);vsnprintf(test.last_log,sizeof(test.last_log),format,args);va_end(args);
    if(strstr(test.last_log,"the limit is 1024 per folder"))++test.limit_logs;
}
/* One fault in one folder, from the moment that folder is opened. */
enum fault_kind {FAULT_NONE,FAULT_OPEN,FAULT_READ_ENTRY,FAULT_CLOSE,FAULT_CALLOC,FAULT_REALLOC};
static struct {enum fault_kind kind;const char *path;unsigned entry,times;DIR *dir;unsigned seen,fired;} fault;
static void fault_set(enum fault_kind kind,const char *path,unsigned entry,unsigned times) {
    memset(&fault,0,sizeof(fault));fault.kind=kind;fault.path=path;fault.entry=entry;fault.times=times;
}
static bool fault_due(enum fault_kind kind) {
    if(fault.kind!=kind || fault.fired>=fault.times)return false;
    ++fault.fired;return true;
}
void *__real_calloc(size_t,size_t);
void *__wrap_calloc(size_t count,size_t bytes) {
    return fault.dir && fault_due(FAULT_CALLOC)?NULL:__real_calloc(count,bytes);
}
void *__real_realloc(void *,size_t);
void *__wrap_realloc(void *old,size_t bytes) {
    return fault.dir && fault_due(FAULT_REALLOC)?NULL:__real_realloc(old,bytes);
}
FRESULT __real_f_opendir(DIR *,const TCHAR *);
FRESULT __wrap_f_opendir(DIR *dir,const TCHAR *path) {
    if(test.counting && !strcmp(path,"0:" GAMES))++test.root_opens;
    bool match=fault.kind && !strcmp(path+2,fault.path);
    if(match && fault_due(FAULT_OPEN))return FR_DISK_ERR;
    FRESULT result=__real_f_opendir(dir,path);
    if(match && result==FR_OK) {fault.dir=dir;fault.seen=0;}
    return result;
}
FRESULT __real_f_readdir(DIR *,FILINFO *);
FRESULT __wrap_f_readdir(DIR *dir,FILINFO *info) {
    if(dir==fault.dir && info && ++fault.seen==fault.entry && fault_due(FAULT_READ_ENTRY))return FR_DISK_ERR;
    return __real_f_readdir(dir,info);
}
FRESULT __real_f_closedir(DIR *);
FRESULT __wrap_f_closedir(DIR *dir) {
    FRESULT result=__real_f_closedir(dir);
    if(dir!=fault.dir)return result;
    fault.dir=NULL;return fault_due(FAULT_CLOSE)?FR_DISK_ERR:result;
}
static uint64_t image_blocks(void *ctx) {(void)ctx;return test.blocks;}
static int image_read(void *ctx,uint32_t block,size_t count,uint8_t *data) {
    (void)ctx;
    if(test.marking && count==1u)test.listed[block]=1;
    if(test.counting) {
        ++test.reads;
        test.sectors+=count;
        if(count==1u && test.fetched[block]<UINT16_MAX)++test.fetched[block];
        if(test.fail_at && test.reads>=test.fail_at)return -1;
    }
    return fseeko(test.image,(off_t)block*512,SEEK_SET) || fread(data,512,count,test.image)!=count?-1:0;
}
static int image_write(void *ctx,uint32_t block,size_t count,const uint8_t *data) {
    (void)ctx;if(test.counting)++test.writes;
    return fseeko(test.image,(off_t)block*512,SEEK_SET) || fwrite(data,512,count,test.image)!=count?-1:0;
}
static int image_sync(void *ctx) {(void)ctx;return fflush(test.image)?-1:0;}
static const struct kui_media_ops media={NULL,image_blocks,image_read,image_write,image_sync};
unsigned kui_storage_active(void) {return KUI_STORAGE_SCIF;}
bool kui_sd_connect(void) {require(!test.connected,"one card connection at a time");test.connected=true;kui_media_set(&media);return true;}
void kui_sd_disconnect(void) {require(test.connected,"disconnect follows connect");test.connected=false;kui_media_set(NULL);}
static bool cancel(void) {++test.polls;return test.stop_at && test.polls>=test.stop_at;}

/* The harness's own mount, for seeding and for reading results back. The
 * production session must be released while it is in use. */
static FATFS own;
static void own_mount(bool on) {
    require(!test.connected && !test.counting,"production session released");
    if(on) {kui_media_set(&media);require(f_mount(&own,"0:",1)==FR_OK,"mount image");}
    else {require(f_mount(NULL,"0:",0)==FR_OK,"unmount image");kui_media_set(NULL);}
}
static void put_file(const char *path,const void *data,size_t bytes) {
    FIL file;UINT put=0;
    require(f_open(&file,path,FA_WRITE|FA_CREATE_ALWAYS)==FR_OK,path);
    require(f_write(&file,data,(UINT)bytes,&put)==FR_OK && put==bytes,path);
    require(f_close(&file)==FR_OK,path);
}
static void make_folder(const char *path) {require(f_mkdir(path)==FR_OK,path);}
static uint8_t *host_file(const char *folder,const char *name,size_t *bytes) {
    char path[1024];snprintf(path,sizeof(path),"%s/%s",folder,name);
    FILE *file=fopen(path,"rb");require(file!=NULL,path);
    require(!fseek(file,0,SEEK_END),path);long size=ftell(file);rewind(file);
    uint8_t *data=malloc((size_t)size+1u);
    require(data && size>0 && fread(data,1,(size_t)size,file)==(size_t)size,path);fclose(file);
    *bytes=(size_t)size;return data;
}
static void fixture_load(const char *folder) {
    fixture.gdi=host_file(folder,"disc.gdi",&fixture.gdi_bytes);
    fixture.track1=host_file(folder,"track01.bin",&fixture.track1_bytes);
    fixture.track2=host_file(folder,"track02.raw",&fixture.track2_bytes);
    fixture.track3=host_file(folder,"track03.bin",&fixture.track3_bytes);
}
/* One ripped game: a GDI descriptor and its three tracks in a folder. */
static void seed_game(const char *folder) {
    char path[512];
    snprintf(path,sizeof(path),"0:%s",folder);make_folder(path);
    snprintf(path,sizeof(path),"0:%s/disc.gdi",folder);put_file(path,fixture.gdi,fixture.gdi_bytes);
    snprintf(path,sizeof(path),"0:%s/track01.bin",folder);put_file(path,fixture.track1,fixture.track1_bytes);
    snprintf(path,sizeof(path),"0:%s/track02.raw",folder);put_file(path,fixture.track2,fixture.track2_bytes);
    snprintf(path,sizeof(path),"0:%s/track03.bin",folder);put_file(path,fixture.track3,fixture.track3_bytes);
}
/* The saved box-art record whose title the list shows for that game. */
static void seed_cover(const char *name,const char *folder) {
    static uint8_t cover[KUI_COVER_FILE_BYTES];
    struct kui_cover_record record={0};char key[KUI_COVER_PATH_CAP],path[512];
    int length=snprintf(record.gdi_path,sizeof(record.gdi_path),"%s/disc.gdi",folder);
    require(length>0 && (size_t)length<sizeof(record.gdi_path),folder);
    snprintf(record.title,sizeof(record.title),"TITLE OF %.100s",name);
    strcpy(record.product,"KUI-TEST");strcpy(record.version,"V1.000");strcpy(record.region,"U");
    record.source=KUI_COVER_SOURCE_DISC;
    require(kui_cover_header_encode(cover,&record) && kui_cover_key(name,key),"cover record");
    snprintf(path,sizeof(path),"0:/KUI/covers/%s.kcv",key);put_file(path,cover,sizeof(cover));
}
/* Plausible, deterministic folder names of 20 to 60 bytes. */
static uint32_t name_state=0x1234abcdu;
static unsigned pick(unsigned n) {name_state=name_state*1664525u+1013904223u;return (name_state>>8)%n;}
static void game_name(unsigned index,char out[KUI_DEST_NAME_CAP]) {
    static const char *const first[]={"Sonic","Crazy","Shadow","Virtua","Dead","Power","Metal","Space","Soul","Jet","Blue","Street"};
    static const char *const second[]={"Adventure","Taxi","Fighter","Tennis","Racer","Stone","Channel","Calibur","Grind Radio","Stinger"};
    static const char *const third[]={"","",""," 2"," 3"," Alpha"," Turbo"," - Millennium Edition"};
    static const char *const region[]={"(USA)","(Europe)","(Japan)","(USA) (Rev A)","(Europe) (En,Fr,De,Es)"};
    snprintf(out,KUI_DEST_NAME_CAP,"%s %s%s %04u %s",first[pick(12)],second[pick(10)],third[pick(8)],index,region[pick(5)]);
}
/* Learn which sectors hold the scanned folder's own directory entries. */
static void mark_listed(const char *folder) {
    char path[300];snprintf(path,sizeof(path),"0:%s",folder);
    test.fat_first=own.fatbase;test.fat_end=own.fatbase+(unsigned long)own.fsize*own.n_fats;
    DIR dir;FILINFO info;
    require(f_opendir(&dir,path)==FR_OK,path);
    test.marking=true;
    do require(f_readdir(&dir,&info)==FR_OK,path); while(info.fname[0]);
    test.marking=false;
    require(f_closedir(&dir)==FR_OK,path);
    for(unsigned long b=test.fat_first;b<test.fat_end;b++)test.listed[b]=0;
}
static void count_begin(void) {
    test.reads=test.writes=0;
    test.sectors=0;
    memset(test.fetched,0,(size_t)test.blocks*sizeof(*test.fetched));
    test.polls=0;test.root_opens=test.limit_logs=0;test.counting=true;
}
static void count_end(void) {test.counting=false;}
/* The most often that any one directory sector of the scanned folder came
 * from the card: each search of the folder that the memo did not serve
 * fetches its first sectors once more. */
static unsigned listed_fetches(void) {
    unsigned most=0;
    for(uint64_t b=0;b<test.blocks;b++)if(test.listed[b] && test.fetched[b]>most)most=test.fetched[b];
    return most;
}
static void ram_clear(void) {
    require(kui_games_storage_release(),"release session");
    kui_games_library_clear();kui_games_cache_clear();kui_games_covers_cache_clear();
}
static uint64_t mix(uint64_t hash,const void *data,size_t bytes) {
    const uint8_t *p=data;
    for(size_t i=0;i<bytes;i++) {hash^=p[i];hash*=1099511628211ull;}
    return hash;
}
static uint64_t mix_text(uint64_t hash,const char *text) {return mix(hash,text,strlen(text)+1u);}
struct rows {unsigned count,sets;uint64_t hash;bool ok;};
/* Every library page of the folder as the menu shows it, from RAM. */
static struct rows library_rows(const char *root,bool (*each)(const struct kui_games_entry *entry,void *ctx),void *ctx) {
    static struct kui_games_page page;
    struct rows rows={0,0,1469598103934665603ull,true};
    for(unsigned offset=0;;offset+=KUI_GAMES_ROWS) {
        if(!kui_games_library_rows(root,"",offset,KUI_GAMES_VIEW_LIST,&page,log_line,NULL)) {rows.ok=false;break;}
        for(unsigned i=0;i<page.count;i++) {
            const struct kui_games_entry *entry=&page.entries[i];
            rows.hash=mix_text(mix_text(mix_text(rows.hash,entry->name),entry->path),entry->variant_2048_path);
            rows.hash=mix_text(mix_text(mix_text(rows.hash,entry->title),entry->region),entry->group);
            uint8_t flags[3]={entry->directory,entry->disabled,(uint8_t)entry->disc};rows.hash=mix(rows.hash,flags,sizeof(flags));
            if(entry->group[0])++rows.sets;
            if(each && !each(entry,ctx))rows.ok=false;
        }
        rows.count+=page.count;
        if(!page.has_more)break;
    }
    return rows;
}
/* The records of the newest saved catalogue, without its header (which
 * carries the generation number). Zero when none is saved. */
#define CATALOGUE_HEADER 96u
static uint64_t saved_records(unsigned *files) {
    ram_clear();own_mount(true);
    DIR dir;FILINFO info;uint64_t newest=0,hash=0;*files=0;
    if(f_opendir(&dir,"0:/KUI/games-library")==FR_OK) {
        while(f_readdir(&dir,&info)==FR_OK && info.fname[0]) {
            size_t size=strlen(info.fname);
            if(size<5u || strcmp(info.fname+size-4u,".bin") || info.fsize<=CATALOGUE_HEADER)continue;
            char path[1024];snprintf(path,sizeof(path),"0:/KUI/games-library/%s",info.fname);
            uint8_t *data=malloc((size_t)info.fsize);FIL file;UINT got=0;
            require(data && f_open(&file,path,FA_READ)==FR_OK && f_read(&file,data,(UINT)info.fsize,&got)==FR_OK &&
                got==info.fsize && f_close(&file)==FR_OK,path);
            if(!memcmp(data,"KUIGLIB4",8)) {
                uint64_t sequence=0;for(unsigned i=0;i<8;i++)sequence|=(uint64_t)data[16u+i]<<(8u*i);
                ++*files;
                if(sequence>=newest) {newest=sequence;hash=mix(1469598103934665603ull,data+CATALOGUE_HEADER,(size_t)info.fsize-CATALOGUE_HEADER);}
            }
            free(data);
        }
        require(f_closedir(&dir)==FR_OK,"close catalogue folder");
    }
    own_mount(false);
    return hash;
}
static void forget_saved(void) {
    ram_clear();own_mount(true);
    DIR dir;FILINFO info;
    if(f_opendir(&dir,"0:/KUI/games-library")==FR_OK) {
        for(;;) {
            require(f_readdir(&dir,&info)==FR_OK,"read catalogue folder");
            if(!info.fname[0])break;
            char path[1024];snprintf(path,sizeof(path),"0:/KUI/games-library/%s",info.fname);
            require(f_unlink(path)==FR_OK,path);
            require(f_readdir(&dir,NULL)==FR_OK,"rewind catalogue folder");
        }
        require(f_closedir(&dir)==FR_OK,"close catalogue folder");
    }
    own_mount(false);
}
static struct kui_games_page shown;
static bool first_page(const char *root) {
    return kui_games_library_rows(root,"",0,KUI_GAMES_VIEW_SAVED,&shown,log_line,cancel);
}

/* A library of ripped games with saved titles, a few shelves (plain folders
 * holding games), an empty folder and a few converted "-2048" copies. */
#define SCAN_GAMES 120u
#define SCAN_SHELVES 7u
#define SCAN_PAIRS 4u
struct expected {char names[SCAN_GAMES][KUI_DEST_NAME_CAP];bool seen[SCAN_GAMES];unsigned shelves,others;};
static bool expect_row(const struct kui_games_entry *entry,void *ctx) {
    struct expected *expected=ctx;
    if(entry->directory) {
        bool shelf=!strncmp(entry->name,"Shelf ",6);
        if(shelf)++expected->shelves;else ++expected->others;
        return shelf;
    }
    for(unsigned i=0;i<SCAN_GAMES;i++)if(!strcmp(entry->name,expected->names[i])) {
        char path[KUI_GAMES_FILE_CAP],title[KUI_COVER_TITLE_CAP];
        snprintf(path,sizeof(path),GAMES "/%s/disc.gdi",expected->names[i]);
        snprintf(title,sizeof(title),"TITLE OF %.100s",expected->names[i]);
        bool pair=i<SCAN_PAIRS,ok=!expected->seen[i] && !strcmp(entry->path,path) && !strcmp(entry->title,title) &&
            (entry->variant_2048_path[0]!=0)==pair && !entry->disabled;
        expected->seen[i]=true;return ok;
    }
    ++expected->others;return false;
}
static void seed_scan(struct expected *expected) {
    size_t cooked1_bytes=fixture.track1_bytes/2352u*2048u,cooked3_bytes=fixture.track3_bytes/2352u*2048u;
    uint8_t *cooked1=calloc(1,cooked1_bytes),*cooked3=calloc(1,cooked3_bytes);
    require(cooked1 && cooked3,"converted tracks");
    for(size_t at=0;at<cooked3_bytes/2048u;at++)memcpy(cooked3+at*2048u,fixture.track3+at*2352u+16u,2048u);
    own_mount(true);
    make_folder("0:" GAMES);make_folder("0:/KUI");make_folder("0:/KUI/covers");
    for(unsigned i=0;i<SCAN_GAMES;i++) {
        char folder[300];game_name(i,expected->names[i]);
        snprintf(folder,sizeof(folder),GAMES "/%s",expected->names[i]);
        seed_game(folder);seed_cover(expected->names[i],folder);
        if(i<SCAN_PAIRS) {
            /* The converted copy keeps the audio track and has 2048-byte data tracks. */
            char path[512];static const char gdi[]="3\n1 0 4 2048 track01.iso 0\n2 4 0 2352 track02.raw 0\n3 45000 4 2048 track03.iso 0\n";
            snprintf(path,sizeof(path),"0:%s-2048",folder);make_folder(path);
            snprintf(path,sizeof(path),"0:%s-2048/disc.gdi",folder);put_file(path,gdi,sizeof(gdi)-1u);
            snprintf(path,sizeof(path),"0:%s-2048/track01.iso",folder);
            put_file(path,cooked1,cooked1_bytes);
            snprintf(path,sizeof(path),"0:%s-2048/track02.raw",folder);put_file(path,fixture.track2,fixture.track2_bytes);
            snprintf(path,sizeof(path),"0:%s-2048/track03.iso",folder);
            put_file(path,cooked3,cooked3_bytes);
        }
    }
    for(unsigned shelf=0;shelf<SCAN_SHELVES;shelf++) {
        char folder[300];
        snprintf(folder,sizeof(folder),"0:" GAMES "/Shelf %02u",shelf);make_folder(folder);
        for(unsigned game=0;game<2u;game++) {
            snprintf(folder,sizeof(folder),GAMES "/Shelf %02u/Shelved game %u",shelf,game);seed_game(folder);
        }
    }
    make_folder("0:" GAMES "/Unfinished rip");
    mark_listed(GAMES);
    own_mount(false);free(cooked1);free(cooked3);
}
static void scan_case(void) {
    static struct expected expected;
    seed_scan(&expected);
    kui_games_storage_hold(true); /* as the storage worker does */

    /* The first open, with nothing saved: what the background warm-up does. */
    count_begin();bool ok=first_page(GAMES);count_end();
    unsigned long first_reads=test.reads;unsigned first_fetches=listed_fetches();
    struct rows rows=library_rows(GAMES,expect_row,&expected);
    unsigned missing=0;for(unsigned i=0;i<SCAN_GAMES;i++)if(!expected.seen[i])++missing;
    check(ok && rows.ok && rows.count==SCAN_GAMES+SCAN_SHELVES && !missing && expected.shelves==SCAN_SHELVES && !expected.others,
        "first scan lists every game once with its path and saved title: ok=%d rows=%u missing=%u shelves=%u others=%u",
        ok,rows.count,missing,expected.shelves,expected.others);
    unsigned files=0;uint64_t first_saved=saved_records(&files);
    check(files==1u && first_saved,"first scan saves one catalogue (%u found)",files);

    /* START > Refresh library: the explicit scan, breadcrumbs and all. */
    kui_games_storage_hold(true);
    count_begin();ok=kui_games_library_refresh(GAMES,log_line,cancel);count_end();
    unsigned long refresh_reads=test.reads,refresh_writes=test.writes;unsigned refresh_fetches=listed_fetches();
    struct rows again=library_rows(GAMES,NULL,NULL);
    uint64_t refresh_saved=saved_records(&files);
    check(ok && again.ok && again.count==rows.count && again.hash==rows.hash,
        "Refresh shows the rows of the first scan: ok=%d rows=%u/%u",ok,again.count,rows.count);
    check(files==2u && refresh_saved==first_saved,"Refresh saves the same records as the first scan (%u catalogues)",files);

    unsigned pages=(SCAN_GAMES+SCAN_SHELVES+1u+KUI_GAMES_ROWS-1u)/KUI_GAMES_ROWS;
    printf("EVIDENCE scan: %u folders; first scan %lu card reads, a listed directory sector fetched at most %u times; "
        "Refresh %lu card reads, %lu writes, at most %u fetches over %u pages\n",
        SCAN_GAMES+SCAN_SHELVES+1u+SCAN_PAIRS,first_reads,first_fetches,refresh_reads,refresh_writes,refresh_fetches,pages);
    /* Every folder is opened, and its descriptor is found twice more. None
     * of those searches may fetch the listed folder from the card again:
     * what remains is the listing's own passes and one fill of the memo. */
    check(first_fetches<=10u,"first scan fetches each listed directory sector a few times, not once per search (%u)",first_fetches);
    check(first_reads<=24u*SCAN_GAMES,"first scan stays within its card read budget (%lu)",first_reads);
    /* Each page's breadcrumb write ends the memo, so a Refresh fetches the
     * listed folder about once per page, not three times per game. */
    check(refresh_fetches<=pages+10u,"Refresh fetches each listed directory sector about once per page (%u)",refresh_fetches);

    /* A first scan stopped anywhere, in either pass, leaves nothing wrong
     * behind: the next request builds and saves the same catalogue. */
    forget_saved();kui_games_storage_hold(true);
    count_begin();ok=first_page(GAMES);count_end();
    unsigned long polls=test.polls;
    check(ok,"a first scan after forgetting the catalogue succeeds");
    unsigned stopped_scans=0;
    for(unsigned part=1;part<=12u;part++) {
        forget_saved();kui_games_storage_hold(true);
        count_begin();test.stop_at=polls*part/13u+1u;bool stopped=!first_page(GAMES);test.stop_at=0;count_end();
        if(stopped)++stopped_scans;
        count_begin();ok=first_page(GAMES);count_end();
        struct rows resumed=library_rows(GAMES,NULL,NULL);
        uint64_t resumed_saved=saved_records(&files);
        check(stopped && ok && resumed.ok && resumed.count==rows.count && resumed.hash==rows.hash && resumed_saved==first_saved,
            "scan stopped at %u/13 then repeated: stopped=%d ok=%d rows=%u same rows=%d same records=%d",
            part,stopped,ok,resumed.count,resumed.hash==rows.hash,resumed_saved==first_saved);
        kui_games_storage_hold(true);
    }
    /* A card that fails at any of these reads ends the scan the same way:
     * the storage message, nothing saved, and the next request succeeds. */
    unsigned long healthy=first_reads,failed_scans=0;
    for(unsigned part=1;part<=8u;part++) {
        forget_saved();kui_games_storage_hold(true);
        count_begin();test.fail_at=healthy*part/9u+1u;bool failed=!first_page(GAMES);test.fail_at=0;count_end();
        bool said=!strcmp(shown.message,"Cannot load Games library; scan or check storage.") && !shown.count;
        bool idle=!kui_media_read_cache_active();
        ram_clear();ok=first_page(GAMES);
        struct rows resumed=library_rows(GAMES,NULL,NULL);
        uint64_t resumed_saved=saved_records(&files);
        if(failed)++failed_scans;
        check(failed && said && idle && ok && files==1u && resumed.hash==rows.hash && resumed_saved==first_saved,
            "card failing at read %lu: refused=%d message=\"%s\" memo closed=%d; then ok=%d files=%u",
            healthy*part/9u+1u,failed,shown.message,idle,ok,files);
        kui_games_storage_hold(true);
    }
    /* A folder that cannot be opened once is asked again and is a game. */
    char flaky[KUI_GAMES_FILE_CAP];snprintf(flaky,sizeof(flaky),GAMES "/%s",expected.names[SCAN_GAMES/2u]);
    forget_saved();kui_games_storage_hold(true);fault_set(FAULT_OPEN,flaky,0,1);
    ok=first_page(GAMES);unsigned fired=fault.fired;fault_set(FAULT_NONE,"",0,0);
    struct rows once=library_rows(GAMES,NULL,NULL);
    check(ok && fired==1u && once.hash==rows.hash,"one failed look into a folder is repeated: ok=%d fired=%u same=%d",ok,fired,once.hash==rows.hash);
    printf("EVIDENCE scan: %lu of 8 card failures refused the page with the storage message; every repeat matched\n",failed_scans);
    printf("EVIDENCE scan: %u of 12 part-way stops refused the page; every repeat matched (%lu stop polls in a whole scan)\n",stopped_scans,polls);
    ram_clear();kui_games_storage_hold(false);
}

/* What the first pass must leave to the second, and the scopes themselves. */
#define LIMIT_ITEMS 1025u
struct visitor {unsigned seen,stop_after;bool discard,write;bool before,after,active,restarted;};
static bool visit_entry(void *ctx,const char *name,bool directory) {
    struct visitor *visitor=ctx;(void)name;(void)directory;
    if(++visitor->seen==1u) {
        visitor->active=kui_media_read_cache_active();
        if(visitor->discard) {
            kui_games_storage_lookup_discard();
            visitor->active=visitor->active && !kui_media_read_cache_active();
            kui_games_storage_lookup_begin();visitor->restarted=kui_media_read_cache_active();kui_games_storage_lookup_end();
        }
        if(visitor->write) {
            /* Both lookups search a folder whose sectors the memo holds. */
            char selected[KUI_GAMES_FILE_CAP];
            visitor->before=kui_games_single_image("/Late/Game",selected,NULL);
            put_file("0:/Late/Game/late.gdi",fixture.gdi,fixture.gdi_bytes);
            visitor->after=kui_games_single_image("/Late/Game",selected,NULL);
        }
    }
    return visitor->seen!=visitor->stop_after;
}
static bool visit(const char *root,struct visitor *visitor) {
    require(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK,"open session");
    bool ok=kui_games_visit_images(root,visit_entry,visitor,NULL);
    check(!kui_media_read_cache_active(),"visiting %s closes its lookup scope",root);
    /* A scope left open would keep this one's end from closing the memo. */
    kui_games_storage_lookup_begin();bool active=kui_media_read_cache_active();kui_games_storage_lookup_end();
    check(active && !kui_media_read_cache_active(),"a new scope after visiting %s starts and ends the memo",root);
    require(kui_games_storage_done(true),"end visit");
    return ok;
}
static void limits_case(void) {
    char path[300];
    own_mount(true);make_folder("0:" GAMES);make_folder("0:/Crowd");make_folder("0:/Late");make_folder("0:/Late/Game");
    for(unsigned i=0;i<LIMIT_ITEMS;i++) {snprintf(path,sizeof(path),"0:/Crowd/Item %04u.iso",i);put_file(path,"GAME",4);}
    for(unsigned i=0;i<40u;i++) {snprintf(path,sizeof(path),"0:" GAMES "/Game %02u",i);make_folder(path);
        snprintf(path,sizeof(path),"0:" GAMES "/Game %02u/disc.iso",i);put_file(path,"GAME",4);}
    own_mount(false);kui_games_storage_hold(true);

    /* One item too many: the message and one log line, as before. */
    count_begin();bool ok=first_page("/Crowd");count_end();
    check(!ok && !strcmp(shown.message,"More than 1024 items. Move some into subfolders of /Crowd.") && test.limit_logs==1u,
        "1025 items: ok=%d \"%s\" with %u log lines",ok,shown.message,test.limit_logs);
    ram_clear();

    /* A listing that cannot be kept in memory is read again for every page.
     * The first pass must not double that, and the scan fails as before. */
    static const enum fault_kind kinds[]={FAULT_READ_ENTRY,FAULT_CALLOC};
    for(unsigned i=0;i<2u;i++) {
        fault_set(kinds[i],GAMES,1,1000000u);
        count_begin();ok=first_page(GAMES);count_end();
        unsigned fired=fault.fired;fault_set(FAULT_NONE,"",0,0);
        printf("EVIDENCE limits: listing not kept (%s): folder opened %u times, %lu card reads\n",i?"allocation":"read",test.root_opens,test.reads);
        check(!ok && fired && !strcmp(shown.message,"Cannot load Games library; scan or check storage."),"unkept listing: ok=%d \"%s\"",ok,shown.message);
        check(test.root_opens<=2u*5u+1u,"an unkept listing is opened at most once more than by the single pass (%u)",test.root_opens);
        ram_clear();
    }
    ok=first_page(GAMES);check(ok && shown.total==40u,"the same folder lists once it can be kept: ok=%d total=%u",ok,shown.total);

    struct visitor all={0},stop={.stop_after=2u},drop={.discard=true},writer={.write=true},none={0};
    check(visit(GAMES,&all) && all.seen==40u && all.active,"visit every row inside a scope: %u",all.seen);
    check(!visit(GAMES,&stop) && stop.seen==2u,"a visitor stops the visit");
    check(!visit(GAMES "/No such folder",&none) && !none.seen,"a missing folder is not visited");
    check(visit(GAMES,&drop) && drop.seen==40u && drop.active && drop.restarted,"a visitor may discard the memo: %u %d %d",drop.seen,drop.active,drop.restarted);
    check(visit(GAMES,&writer) && !writer.before && writer.after,"a file written during a visit is found by the next lookup: %d %d",writer.before,writer.after);
    ram_clear();kui_games_storage_hold(false);
}

/* Pressing A on a game: a three-track and a twenty-track image at the
 * start, the middle and the end of a long /Games folder. */
#define INSPECT_FOLDERS 300u
#define INSPECT_AUDIO 17u
static void seed_tracks(const char *folder) {
    /* Tracks 4 to 20 are audio, as on a disc with CD music. */
    char path[512],gdi[2048];size_t at=0;
    at+=(size_t)snprintf(gdi,sizeof(gdi),"20\n1 0 4 2352 track01.bin 0\n2 4 0 2352 track02.raw 0\n3 45000 4 2352 track03.bin 0\n");
    for(unsigned track=4;track<4u+INSPECT_AUDIO;track++) {
        at+=(size_t)snprintf(gdi+at,sizeof(gdi)-at,"%u %u 0 2352 track%02u.raw 0\n",track,46000u+track*100u,track);
        snprintf(path,sizeof(path),"0:%s/track%02u.raw",folder,track);put_file(path,fixture.track2,fixture.track2_bytes);
    }
    require(at<sizeof(gdi),"descriptor");
    snprintf(path,sizeof(path),"0:%s/disc.gdi",folder);put_file(path,gdi,at);
}
static void inspect_case(void) {
    static const unsigned positions[]={0u,INSPECT_FOLDERS/2u,INSPECT_FOLDERS-2u};
    char paths[6][KUI_GAMES_FILE_CAP];unsigned games=0;
    own_mount(true);make_folder("0:" GAMES);
    for(unsigned i=0;i<INSPECT_FOLDERS;i++) {
        char name[KUI_DEST_NAME_CAP],folder[300],path[400];
        game_name(i,name);snprintf(folder,sizeof(folder),GAMES "/%s",name);
        bool game=i==positions[games/2u]+games%2u;
        if(game) {
            seed_game(folder);if(games%2u)seed_tracks(folder);
            snprintf(paths[games++],sizeof(paths[0]),"%s/disc.gdi",folder);
            if(games==6u)games=5u; /* the last position is the last folder */
        } else {snprintf(path,sizeof(path),"0:%s",folder);make_folder(path);}
    }
    own_mount(false);
    kui_games_storage_hold(true);
    for(unsigned i=0;i<6u;i++) {
        static struct kui_games_detail detail;
        unsigned tracks=i%2u?3u+INSPECT_AUDIO:3u;
        uint64_t bytes=fixture.track1_bytes+fixture.track2_bytes+fixture.track3_bytes+(i%2u?INSPECT_AUDIO*fixture.track2_bytes:0u);
        ram_clear();
        count_begin();bool ok=kui_games_inspect(paths[i],&detail,log_line,cancel);count_end();
        check(ok && detail.valid && detail.tracks==tracks && detail.bytes==bytes && detail.data_tracks==2u &&
            !strcmp(detail.product,"KUI-TEST") && !strcmp(detail.boot_file,"1ST_READ.BIN"),
            "inspection of %s: ok=%d valid=%d tracks=%u bytes=%llu \"%s\"",paths[i],ok,detail.valid,detail.tracks,
            (unsigned long long)detail.bytes,detail.message);
        printf("EVIDENCE inspect: %u tracks, folder %u of %u: %lu card reads\n",tracks,positions[i/2u]+i%2u+1u,INSPECT_FOLDERS,test.reads);
        /* One search of /Games and of the game's own folder, whatever the
         * number of tracks, and the image sectors themselves. */
        check(test.reads<=140u,"inspection stays within its card read budget (%lu)",test.reads);
        /* Verifying reads what is on the card: every track byte, every time. */
        for(unsigned pass=0;pass<2u;pass++) {
            struct kui_games_identity identity;
            count_begin();ok=kui_games_identity_verify(paths[i],KUI_ZSO_LZ4,&identity,NULL,NULL);count_end();
            check(ok && test.sectors>=bytes/512u && !kui_media_read_cache_active(),"verify %u of %s reads all %llu track sectors (%lu)",
                pass,paths[i],(unsigned long long)(bytes/512u),test.sectors);
        }
    }
    ram_clear();kui_games_storage_hold(false);
}

int main(int argc,char **argv) {
    if(argc!=4) {fprintf(stderr,"usage: %s <image> <case> <fixture folder>\n",argv[0]);return 2;}
    require(!setvbuf(stdout,NULL,_IONBF,0),"unbuffered output");
    test.image=fopen(argv[1],"r+b");require(test.image!=NULL,argv[1]);
    struct stat info;require(!fstat(fileno(test.image),&info) && info.st_size>0 && !(info.st_size%512),"image size");
    test.blocks=(uint64_t)info.st_size/512u;
    test.fetched=calloc((size_t)test.blocks,sizeof(*test.fetched));test.listed=calloc((size_t)test.blocks,1);
    require(test.fetched && test.listed,"sector maps");
    fixture_load(argv[3]);
    if(!strcmp(argv[2],"scan"))scan_case();
    else if(!strcmp(argv[2],"limits"))limits_case();
    else if(!strcmp(argv[2],"inspect"))inspect_case();
    else {fprintf(stderr,"unknown case %s\n",argv[2]);return 2;}
    require(!fclose(test.image),"close image");
    if(test.failures) {printf("%u checks failed\n",test.failures);return 1;}
    printf("PASS %s\n",argv[2]);return 0;
}
