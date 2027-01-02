/* SPDX-License-Identifier: GPL-3.0-only */
/* Test 91's CD music reader on a card image: the actual Games launcher
 * (src/apps/games_retail.c, built with its virtual-card code and launch
 * timing), FatFs and module admission, for CD music On with Background
 * loading New (X) (0x801) and the routes beside it. A synthetic executable
 * never passes the real SDK check, so that check's answer is the one explicit
 * adversary, as in test_games_native_route.c: "ready" (an ordinary 4 MiB
 * pool), "small" (Tokyo Xtreme Racer's 448 KiB pool), "overlap" (a pool over
 * the program), "old" (a tail-call proof that a module without its record
 * cannot admit) or "unresolved" (the real refusal). A "large" launch is
 * refused the memory for the whole program, as the console refuses it for a
 * program larger than K-UI's free memory. This decides routes, the bytes
 * they stage and what they say. It makes no claim about a console, a game or
 * its music.
 *
 *   seed  IMAGE FIXTURE CASE on|off [CARD-PATH=HOST-FILE ...]
 *   check IMAGE FIXTURE CASE ANSWER whole|large READER-HEX OUTPUT-DIRECTORY
 *
 * Built with -DKUI_NATIVE_DIRECT_START=1 and the candidate wrapped, a fixture
 * directory's direct.row gives the test its own direct start row for its
 * authored launcher and game pair (docs/cdda-f2-handover-spec.md, 5.6 check
 * 2): "PRODUCT VERSION REGION IP-CRC32 LAUNCHER-BYTES LAUNCHER-SHA256 TARGET
 * TARGET-BYTES TARGET-SHA256", and then FOLDER for a target in a folder
 * (tests/test_games_direct_folder_route.py). Without that file the real table answers. The
 * same with -DKUI_NATIVE_SHORT_START=1 and short.row, the test's own short
 * start row (docs/cdda-4-wheel-thunder-study.md, section 5): "PRODUCT VERSION
 * REGION BOOTFILE IP-CRC32 FILE-BYTES PROGRAM-BYTES PROGRAM-SHA256". The
 * environment's CDDA_ROUTE_RAM_PATCH=1 turns one RAM patch on. Built with
 * -DROUTE_PACK_DISC=1 (tests/test_games_pack_route.py), pack.row gives the
 * test its own pack disc row: "PRODUCT VERSION REGION IP-CRC32 LAUNCHER-BYTES
 * LAUNCHER-SHA256 TRANSFER-BYTES TRANSFER-SHA256 PROGRAMS", then seven hex
 * words for each program. Built with -DROUTE_OWN_PROGRAM=1
 * (tests/test_games_silent_reader_route.py), own.row makes an authored program
 * stand for one of games_cdda_trials.inc's, whose size and CRC-32 it has:
 * "ITS-OWN-SHA256 THE-LISTED-SHA256".
 *
 * The fixture directory holds the packages tests/test_games_retail.py makes,
 * disc.gdi and cdda.files: the disc's files in GDI order, each optionally
 * followed by "fragmented" (written one cluster per piece), "sparse" (one
 * contiguous allocation; only its nonzero blocks are written) and "counted"
 * (the file whose sector reads are counted; track03.bin otherwise). */
#define main retail_fixture_main
#include "games_retail.c"
#undef main
#define main codec_fixture_main
#include "test_vmu_native_resolution_cache.c"
#undef main
#include "kui/vmu_native_cache_seed.h"
#include "kui/vmu_native_mode.h"
#include "kui/vmu_backing.h"
#include "kui/vmu_history.h"
#include "kui/native_background_route.h"
#include "kui/games_retail_refusal.h"
#include "kui/native_direct_start.h"
#include "kui/native_short_start.h"
#include "kui/game_ram_patches.h"
#include "kui/pack_hook.h"

/* The virtual-card code links the SD card's identity, its raw reads and the
 * VMU history. The host has no SD controller: the identity is a fixed CID and
 * the image's size, raw reads are unavailable, and no launch here may reach
 * the history (no virtual card is prepared with these modules). */
bool kui_sd_vmu_profile_identity(struct kui_vmu_sd_identity *out) {
    memset(out,0,sizeof(*out));memset(out->cid,0x91,sizeof(out->cid));
    out->sectors=test.blocks;out->high_capacity=true;return true;
}
bool kui_sd_raw_read_ops(struct kui_media_ops *out) {memset(out,0,sizeof(*out));return false;}
int kui_vmu_history_launch_mounted(const struct kui_vmu_game_selection *card,
    struct kui_vmu_history_view *out,kui_log_fn log,kui_cancel_fn cancel) {
    (void)card;(void)out;(void)log;(void)cancel;assert(!"no virtual card is prepared here");return -1;
}
int kui_vmu_history_allocation_mounted(kui_cancel_fn cancel) {
    (void)cancel;assert(!"no virtual card is prepared here");return -1;
}

static const char *answer="unresolved";
static bool large;
static unsigned builds,refused_allocations,released;
void kui_games_retail_set_memory_release(void (*release)(void));
/* "freed": the first allocation is refused, the launch's memory release
 * runs, and the program then fits. */
static void route_release(void) {assert(test.active && large);large=false;++released;}
/* The launcher is built with -DKUI_NATIVE_CACHE_BOOT_ALLOC=route_boot_alloc:
 * its one allocation for the whole program comes here. */
void *route_boot_alloc(size_t bytes) {
    assert(test.active && bytes);
    if(!large)return malloc(bytes);
    ++refused_allocations;return NULL;
}
bool __real_kui_vmu_native_resolution_cache_build_prefixed(const void *,size_t,uint32_t,void *,size_t,
    struct kui_vmu_native_resolution *,const struct kui_sha256_prefix *);
bool __wrap_kui_vmu_native_resolution_cache_build_prefixed(const void *source,size_t bytes,uint32_t address,
    void *wire,size_t wire_bytes,struct kui_vmu_native_resolution *out,const struct kui_sha256_prefix *marks) {
    assert(test.active && address==load && wire_bytes==1024u && out);
    assert(marks && marks->source==source && marks->bytes==bytes);
    ++builds;
    /* The real check refuses every synthetic executable first. */
    assert(!__real_kui_vmu_native_resolution_cache_build_prefixed(source,bytes,address,wire,wire_bytes,out,marks));
    if(!strcmp(answer,"unresolved"))return false;
    struct kui_vmu_native_resolution record;mock(source,bytes,&record);
    record.heap.initializer_slot=0x8c010100u;
    record.call.entry_begin=0x8c800000u;record.call.entry_bytes=0x400000u;
    if(!strcmp(answer,"small")) {
        /* Tokyo Xtreme Racer's pool. */
        record.call.entry_begin=0x8cdb0000u;record.call.entry_bytes=0x70000u;
    } else if(!strcmp(answer,"overlap")) {
        record.call.entry_begin=load;
        assert(kui_vmu_native_pool_overlaps_program(&record));
    } else if(!strcmp(answer,"old")) {
        /* The tail-call wrapper of tests/test_vmu_native_resolution_cache.c;
         * only a module with the KUIHAP01 record admits it. */
        record.heap.initializer_slot=load+0x300u;
        record.call.load=load+0x100u;record.call.call=load+0x200u;record.call.return_pr=record.call.call+4u;
        assert(kui_vmu_native_heap_call_is_tail(&record.heap,&record.call));
    } else assert(!strcmp(answer,"ready"));
    if(strcmp(answer,"overlap"))assert(!kui_vmu_native_pool_overlaps_program(&record));
    assert(kui_vmu_native_resolution_cache_encode(&record,wire,wire_bytes));*out=record;return true;
}

static unsigned direct_candidates;
#if KUI_NATIVE_DIRECT_START
/* The test's own row for the authored pair, matched as the table's
 * candidate test matches its rows; the real table answers first and must
 * give no row for an authored disc. */
static struct kui_native_direct_start direct_row;
static char direct_product[16],direct_version[16],direct_region[16],direct_target[64],direct_folder[64];
static bool direct_row_loaded;
const struct kui_native_direct_start *__real_kui_native_direct_start_candidate(const struct kui_game_metadata *);
const struct kui_native_direct_start *__wrap_kui_native_direct_start_candidate(const struct kui_game_metadata *m) {
    const struct kui_native_direct_start *real=__real_kui_native_direct_start_candidate(m);
    ++direct_candidates;
    if(!direct_row_loaded)return real;
    assert(!real);
    return m && m->ip_valid && m->boot_valid && m->native_gd && !m->windows_ce &&
        !strcmp(m->bootfile,"1ST_READ.BIN") && !strcmp(m->product,direct_row.product) &&
        !strcmp(m->version,direct_row.version) && !strcmp(m->region,direct_row.region) &&
        m->boot_bytes==direct_row.launcher_bytes?&direct_row:NULL;
}
static void direct_hex(const char *text,uint8_t out[32]) {
    assert(strlen(text)==64u);
    for(unsigned i=0;i<32u;i++) {unsigned value;assert(sscanf(text+2u*i,"%2x",&value)==1);out[i]=(uint8_t)value;}
}
static void direct_load(const char *directory) {
    char path[1024];assert(snprintf(path,sizeof(path),"%s/direct.row",directory)<(int)sizeof(path));
    FILE *file=fopen(path,"r");if(!file)return;
    char launcher[80],target[80];unsigned ip,launcher_bytes,target_bytes;
    /* A tenth word is the folder; without it the game file is in the root. */
    const int words=fscanf(file,"%15s %15s %15s %x %u %79s %63s %u %79s %63s",direct_product,direct_version,
        direct_region,&ip,&launcher_bytes,launcher,direct_target,&target_bytes,target,direct_folder);
    assert((words==9 || words==10) && !fclose(file));
    direct_row=(struct kui_native_direct_start){direct_product,direct_version,direct_region,ip,launcher_bytes,{0},
        direct_target,target_bytes,{0},words==10?direct_folder:NULL};
    direct_hex(launcher,direct_row.launcher_sha256);direct_hex(target,direct_row.target_sha256);
    direct_row_loaded=true;
}
#endif
static unsigned short_candidates;
#if KUI_NATIVE_SHORT_START
/* The test's own short start row, matched as the table matches its rows; the
 * real table answers first and must give no row for an authored disc. */
static struct kui_native_short_start short_row;
static char short_product[16],short_version[16],short_region[16],short_bootfile[17];
static bool short_row_loaded;
const struct kui_native_short_start *__real_kui_native_short_start_candidate(const struct kui_game_metadata *,uint32_t);
const struct kui_native_short_start *__wrap_kui_native_short_start_candidate(const struct kui_game_metadata *m,
    uint32_t ip_crc32) {
    assert(!__real_kui_native_short_start_candidate(m,ip_crc32));
    ++short_candidates;
    return short_row_loaded && m && m->ip_valid && m->boot_valid && m->native_gd && !m->windows_ce &&
        !strcmp(m->product,short_row.product) && !strcmp(m->version,short_row.version) &&
        !strcmp(m->region,short_row.region) && !strcmp(m->bootfile,short_row.bootfile) &&
        m->boot_bytes==short_row.file_bytes && ip_crc32==short_row.ip_crc32?&short_row:NULL;
}
static void short_load(const char *directory) {
    char path[1024];assert(snprintf(path,sizeof(path),"%s/short.row",directory)<(int)sizeof(path));
    FILE *file=fopen(path,"r");if(!file)return;
    char program[80];unsigned ip,file_bytes,program_bytes;
    assert(fscanf(file,"%15s %15s %15s %16s %x %u %u %79s",short_product,short_version,short_region,short_bootfile,&ip,
        &file_bytes,&program_bytes,program)==8 && !fclose(file) && strlen(program)==64u);
    short_row=(struct kui_native_short_start){short_product,short_version,short_region,short_bootfile,ip,file_bytes,
        program_bytes,{0}};
    for(unsigned i=0;i<32u;i++) {
        unsigned value;assert(sscanf(program+2u*i,"%2x",&value)==1);short_row.program_sha256[i]=(uint8_t)value;
    }
    short_row_loaded=true;
}
#endif
#if ROUTE_PACK_DISC
/* The test's own pack disc row, matched as the table matches its rows; the
 * real table answers first and must give no row for an authored disc. */
static struct kui_pack_disc pack_row;
static char pack_product[16],pack_version[16],pack_region[16];
static bool pack_row_loaded;
const struct kui_pack_disc *__real_kui_pack_disc_candidate(const struct kui_game_metadata *);
const struct kui_pack_disc *__wrap_kui_pack_disc_candidate(const struct kui_game_metadata *m) {
    assert(m && !__real_kui_pack_disc_candidate(m));
    return pack_row_loaded && m->ip_valid && m->boot_valid && m->native_gd && !m->windows_ce &&
        !strcmp(m->bootfile,"1ST_READ.BIN") && !strcmp(m->product,pack_row.product) &&
        !strcmp(m->version,pack_row.version) && !strcmp(m->region,pack_row.region) &&
        m->boot_bytes==pack_row.launcher_bytes?&pack_row:NULL;
}
static void pack_hex(const char *text,uint8_t out[32]) {
    assert(strlen(text)==64u);
    for(unsigned i=0;i<32u;i++) {unsigned value;assert(sscanf(text+2u*i,"%2x",&value)==1);out[i]=(uint8_t)value;}
}
static void pack_load(const char *directory) {
    char path[1024];assert(snprintf(path,sizeof(path),"%s/pack.row",directory)<(int)sizeof(path));
    FILE *file=fopen(path,"r");if(!file)return;
    char launcher[80],transfer[80];unsigned ip,launcher_bytes,transfer_bytes,programs;
    assert(fscanf(file,"%15s %15s %15s %x %u %79s %u %79s %u",pack_product,pack_version,pack_region,&ip,
        &launcher_bytes,launcher,&transfer_bytes,transfer,&programs)==9 && programs<=KUI_PACK_HOOK_PROGRAMS);
    pack_row=(struct kui_pack_disc){.product=pack_product,.version=pack_version,.region=pack_region,.ip_crc32=ip,
        .launcher_bytes=launcher_bytes,.transfer_bytes=transfer_bytes,.program_count=programs};
    pack_hex(launcher,pack_row.launcher_sha256);pack_hex(transfer,pack_row.transfer_sha256);
    for(unsigned i=0;i<programs;i++) {
        unsigned w[7];
        for(unsigned n=0;n<7u;n++)assert(fscanf(file,"%x",&w[n])==1);
        pack_row.programs[i]=(struct kui_pack_program){w[0],w[1],w[2],w[3],w[4],w[5],w[6]};
    }
    assert(!fclose(file));pack_row_loaded=true;
}
#endif
#if ROUTE_OWN_PROGRAM
/* One hash is answered with another: the authored program's with the listed
 * program's. Every other hash is as it is. */
static uint8_t own_is[32],own_listed[32];
static bool own_loaded;
void __real_kui_sha256_digest(const struct kui_sha256 *,uint8_t[32]);
void __wrap_kui_sha256_digest(const struct kui_sha256 *hash,uint8_t digest[32]) {
    __real_kui_sha256_digest(hash,digest);
    if(own_loaded && !memcmp(digest,own_is,32u))memcpy(digest,own_listed,32u);
}
static void own_load(const char *directory) {
    char path[1024];assert(snprintf(path,sizeof(path),"%s/own.row",directory)<(int)sizeof(path));
    FILE *file=fopen(path,"r");if(!file)return;
    char is[80],listed[80];
    assert(fscanf(file,"%79s %79s",is,listed)==2 && !fclose(file) && strlen(is)==64u && strlen(listed)==64u);
    for(unsigned i=0;i<32u;i++) {
        unsigned a,b;assert(sscanf(is+2u*i,"%2x",&a)==1 && sscanf(listed+2u*i,"%2x",&b)==1);
        own_is[i]=(uint8_t)a;own_listed[i]=(uint8_t)b;
    }
    own_loaded=true;
}
#endif
static uint32_t cdda_le32(const uint8_t *p) {
    return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
static uint8_t *cdda_host_read(const char *path,size_t *bytes) {
    FILE *file=fopen(path,"rb");assert(file);
    assert(!fseek(file,0,SEEK_END));long size=ftell(file);assert(size>0 && size<16L*1024L*1024L);
    assert(!fseek(file,0,SEEK_SET));
    uint8_t *data=malloc((size_t)size);assert(data);
    assert(fread(data,1,(size_t)size,file)==(size_t)size && !ferror(file) && !fclose(file));
    *bytes=(size_t)size;return data;
}
/* One cluster per piece: a blocker file follows every cluster written. */
static void cdda_write_fragmented(const char *path,const uint8_t *data,size_t bytes) {
    static unsigned blockers;
    FIL file;assert(f_open(&file,path,FA_WRITE|FA_CREATE_NEW)==FR_OK);
    const size_t chunk=(size_t)fs.csize*512u;
    uint8_t *blocker=malloc(chunk);assert(blocker);memset(blocker,0xd7,chunk);
    for(size_t at=0u;at<bytes;) {
        size_t take=bytes-at;if(take>chunk)take=chunk;
        UINT written=0;
        assert(f_write(&file,data+at,(UINT)take,&written)==FR_OK && written==take && f_sync(&file)==FR_OK);
        char name[96];snprintf(name,sizeof(name),"0:/Games/cdda-block-%05u.dat",blockers++);
        write_file(name,blocker,chunk);at+=take;
    }
    assert(f_close(&file)==FR_OK);free(blocker);
}
/* A large track: one contiguous allocation, then only its nonzero blocks. */
static void cdda_write_sparse(const char *path,const char *host) {
    FILE *in=fopen(host,"rb");assert(in);
    assert(!fseeko(in,0,SEEK_END));const off_t size=ftello(in);assert(size>0 && !fseeko(in,0,SEEK_SET));
    FIL file;assert(f_open(&file,path,FA_WRITE|FA_CREATE_NEW)==FR_OK && f_expand(&file,(FSIZE_t)size,1)==FR_OK);
    enum {BLOCK=65536};
    static uint8_t data[BLOCK],zero[BLOCK];
    for(off_t at=0;at<size;) {
        size_t take=size-at<BLOCK?(size_t)(size-at):BLOCK;
        assert(fread(data,1,take,in)==take);
        if(memcmp(data,zero,take)) {
            UINT written=0;
            assert(f_lseek(&file,(FSIZE_t)at)==FR_OK && f_write(&file,data,(UINT)take,&written)==FR_OK && written==take);
        }
        at+=(off_t)take;
    }
    assert(f_size(&file)==(FSIZE_t)size && f_close(&file)==FR_OK && !fclose(in));
}
/* One line of cdda.files: the name, and which marks follow it. */
static bool cdda_mark(char *line,const char *mark) {
    size_t length=strlen(line),bytes=strlen(mark);
    if(length<=bytes+1u || line[length-bytes-1u]!=' ' || strcmp(line+length-bytes,mark)) return false;
    line[length-bytes-1u]=0;return true;
}
struct cdda_file {char name[256];bool fragmented,sparse,counted;};
static bool cdda_next_file(FILE *files,struct cdda_file *out) {
    if(!fgets(out->name,sizeof(out->name),files)) return false;
    size_t length=strlen(out->name);assert(length && out->name[length-1u]=='\n');out->name[length-1u]=0;
    out->fragmented=out->sparse=out->counted=false;
    for(bool again=true;again;) {
        again=false;
        if(cdda_mark(out->name,"fragmented"))out->fragmented=again=true;
        if(cdda_mark(out->name,"sparse"))out->sparse=again=true;
        if(cdda_mark(out->name,"counted"))out->counted=again=true;
    }
    assert(out->name[0] && !strchr(out->name,'/') && !(out->fragmented && out->sparse));
    return true;
}
static FILE *cdda_files(const char *directory) {
    char list[1024];assert(snprintf(list,sizeof(list),"%s/cdda.files",directory)<(int)sizeof(list));
    FILE *files=fopen(list,"r");assert(files);return files;
}
static void cdda_seed(const char *directory,bool virtual_vmu,int count,char **installs) {
    const char *const folders[]={"0:/KUI","0:/KUI/apps","0:/KUI/apps/games","0:/Games","0:/Games/Reader Test"};
    for(unsigned i=0;i<sizeof(folders)/sizeof(folders[0]);i++)assert(f_mkdir(folders[i])==FR_OK);
    /* Today's installed modules, as tests/games_retail.c seeds them. */
    const char *const names[]={"retail-boot.kui","ce-probe.kui","retail-native-dual.kui",
        "retail-native-session.kui","runtime.kui"};
    const char *const paths[]={package,ce_package,dual_package,session_package,KUI_RUNTIME_PATH};
    for(unsigned i=0;i<sizeof(names)/sizeof(names[0]);i++) {
        size_t bytes;uint8_t *data=host_file(directory,names[i],&bytes);
        write_file(paths[i],data,bytes);free(data);
    }
    size_t bytes;uint8_t *data=host_file(directory,"disc.gdi",&bytes);
    write_file("0:/Games/Reader Test/disc.gdi",data,bytes);free(data);
    FILE *files=cdda_files(directory);
    struct cdda_file entry;unsigned disc_files=0u;
    while(cdda_next_file(files,&entry)) {
        char path[384];assert(snprintf(path,sizeof(path),"0:/Games/Reader Test/%s",entry.name)<(int)sizeof(path));
        char host[1400];assert(snprintf(host,sizeof(host),"%s/%s",directory,entry.name)<(int)sizeof(host));
        if(entry.sparse) {cdda_write_sparse(path,host);++disc_files;continue;}
        data=cdda_host_read(host,&bytes);
        if(entry.fragmented)cdda_write_fragmented(path,data,bytes);else write_file(path,data,bytes);
        free(data);++disc_files;
    }
    assert(!ferror(files) && !fclose(files) && disc_files);
    assert(kui_vmu_emulation_settings_save(virtual_vmu,log_line));
    /* CARD-PATH=HOST-FILE installs (or replaces) a file; CARD-PATH= removes it. */
    for(int i=0;i<count;i++) {
        char *split=strchr(installs[i],'=');assert(split && !strncmp(installs[i],"0:/KUI/",7));
        *split=0;
        if(!split[1]) {FRESULT removed=f_unlink(installs[i]);assert(removed==FR_OK || removed==FR_NO_FILE);}
        else {data=cdda_host_read(split+1,&bytes);write_file(installs[i],data,bytes);free(data);}
        printf("SEEDED %s %s\n",installs[i],split[1]?"installed":"absent");
    }
    printf("SEEDED disc files=%u virtual-vmu=%s\n",disc_files,virtual_vmu?"on":"off");
}
/* Runs of equal per-sector read counts on the data track: FIRST-LAST:COUNT. */
static void cdda_print_reads(void) {
    printf("TRACK03-READS");
    for(unsigned at=0u;at<CDDA_READER_SECTORS;) {
        unsigned end=at;
        while(end+1u<CDDA_READER_SECTORS && cdda_reader_reads[end+1u]==cdda_reader_reads[at])++end;
        if(cdda_reader_reads[at])printf(" %u-%u:%u",at,end,cdda_reader_reads[at]);
        at=end+1u;
    }
    puts("");
}
static void cdda_describe(const struct kui_runtime_image *staged,const char *out) {
    const uint8_t *p=staged->data;const size_t n=staged->info.payload_bytes;
    assert(p && n && n==staged->info.memory_bytes);
    host_write(out,"staged.bin",p,n);
    printf("STAGED build=%s crc32=%08X payload=%u\n",staged->info.build,(unsigned)staged->info.crc32,(unsigned)n);
    printf("STAGED dual=%d session=%d standalone=%d\n",kui_native_dual_descriptor_find(p,n,NULL),
        kui_native_session_descriptor_find(p,n,NULL),kui_native_standalone_descriptor_find(p,n,NULL));
    printf("STAGED title=%d\n",kui_native_dual_title_descriptor_find(p,n,NULL));
    for(size_t at=0u;at+KUI_VMU_NATIVE_MODE_BYTES<=n;at++)
        if(!memcmp(p+at,"KUINVM01",8u) && cdda_le32(p+at+8u)==1u && cdda_le32(p+at+12u)==KUI_VMU_NATIVE_MODE_BYTES)
            printf("STAGED mode at=%zu value=%u\n",at,cdda_le32(p+at+16u));
    const size_t slot=kui_vmu_native_cache_seed_find(p,n);
    const uint8_t *wire=NULL,*pin=NULL;
    const bool filled=slot!=SIZE_MAX && kui_vmu_native_cache_seed_read(p+slot,KUI_VMU_NATIVE_CACHE_SEED_BYTES,&wire,&pin);
    if(slot==SIZE_MAX)puts("STAGED seed none");
    else printf("STAGED seed at=%zu filled=%u\n",slot,filled);
    /* The runner reads the map's wire itself: this decoder validates the
     * fixed 64-slot map, while the encoder took the module's own capacity. */
    struct kui_retail_manifest *map=calloc(1,sizeof(*map));assert(map);
    printf("MAP decoded=%u\n",kui_retail_manifest_decode(p+KUI_RETAIL_MAP_OFFSET,map)==KUI_GAME_OK);
    free(map);
}
/* The launch's own report, read back after every file has closed. */
static void cdda_export_reports(const char *out) {
    const unsigned writes=test.writes;test.active=false;
    kui_media_set(&media);assert(kui_mount(&fs,log_line));
    const char *const paths[]={KUI_GAME_LAUNCH_REPORT_PATH_A,KUI_GAME_LAUNCH_REPORT_PATH_B};
    const char *const names[]={"last-launch-a.txt","last-launch-b.txt"};
    for(unsigned i=0;i<2u;i++) {
        FIL file;FRESULT opened=f_open(&file,paths[i],FA_READ);
        if(opened==FR_NO_FILE)continue;
        assert(opened==FR_OK && f_size(&file)<65536u);
        size_t bytes=(size_t)f_size(&file);uint8_t *data=malloc(bytes+1u);assert(data);
        UINT got=0;assert(f_read(&file,data,(UINT)bytes,&got)==FR_OK && got==bytes && f_close(&file)==FR_OK);
        host_write(out,names[i],data,bytes);free(data);
    }
    assert(f_mount(NULL,"0:",0)==FR_OK);kui_media_set(NULL);
    assert(test.writes==writes);test.active=true;
}
static void cdda_check(uint32_t reader,const char *out) {
    test.active=true;
    kui_smash_launch_timing_request(true,0u);
    struct kui_runtime_image staged={0};struct kui_game_ram_patches patches={0};
    if(getenv("CDDA_ROUTE_RAM_PATCH") && !strcmp(getenv("CDDA_ROUTE_RAM_PATCH"),"1"))
        patches.entries[0]=(struct kui_game_ram_patch){KUI_GAME_RAM_PATCH_EXEC_ADDRESS+0x100u,0u,true};
    const bool prepared=kui_games_retail_prepare_launch(selected,reader,&patches,&staged,log_line,cancel);
    assert(!test.files && !test.connected && test.connects==test.disconnects && !test.report_write);
#if KUI_SMASH_LAUNCH_TIMING
    kui_smash_launch_timing_freeze(prepared,log_line);
    static char timing[8192];const size_t timing_bytes=kui_smash_launch_timing_format(timing,sizeof(timing));
    if(timing_bytes)host_write(out,"launch-timing.txt",timing,timing_bytes);
    puts("TIMING linked");
#endif
    kui_games_retail_set_memory_release(NULL);
    printf("ROUTE prepared=%u writes=%u connects=%u family=%u builds=%u refused-allocations=%u source-passes=%u "
        "piece-passes=%u crc-passes=%u ip-reads=%u exec-reads=%u standalone-opens=%u dual-opens=%u direct-candidates=%u "
        "released=%u short-candidates=%u\n",
        prepared,test.writes,test.connects,test.family_calls,builds,refused_allocations,test.native_source_passes,
        test.native_piece_passes,test.direct_crc_passes,test.hash_reads[0],test.hash_reads[1],
        test.standalone_package_opens,test.dual_package_opens,direct_candidates,released,short_candidates);
    cdda_print_reads();
    if(prepared) {
        /* A prepared launch leaves no reason behind. */
        assert(!kui_games_retail_last_refusal()[0]);
        cdda_describe(&staged,out);
    } else {
        assert(!staged.data && !staged.info.payload_bytes && !test.writes);
        printf("REFUSAL %s\n",kui_games_retail_last_refusal());
        /* The next launch starts without it. */
        assert(!kui_games_retail_prepare_launch(selected,reader,&patches,NULL,log_line,cancel));
        assert(!kui_games_retail_last_refusal()[0]);
    }
    kui_runtime_free(&staged);
    cdda_export_reports(out);
}
int main(int argc,char **argv) {
    setvbuf(stdout,NULL,_IONBF,0);
    assert(argc>=6);
    struct stat st;assert(!lstat(argv[1],&st) && S_ISREG(st.st_mode) && !(st.st_size%512));
    test.image=fopen(argv[1],"r+b");assert(test.image);
    test.blocks=(uint64_t)st.st_size/512u;test.fault=argv[4];
    assert(cdda_reader_case());
    if(!strcmp(argv[3],"seed")) {
        assert(!strcmp(argv[5],"on") || !strcmp(argv[5],"off"));
        kui_media_set(&media);assert(kui_mount(&fs,log_line));
        cdda_seed(argv[2],!strcmp(argv[5],"on"),argc-6,argv+6);
        assert(f_mount(NULL,"0:",0)==FR_OK);kui_media_set(NULL);
    } else {
        assert(!strcmp(argv[3],"check") && argc==9);
        answer=argv[5];large=!strcmp(argv[6],"large") || !strcmp(argv[6],"freed");
        assert(large || !strcmp(argv[6],"whole"));
        if(!strcmp(argv[6],"freed"))kui_games_retail_set_memory_release(route_release);
        FILE *files=cdda_files(argv[2]);struct cdda_file entry;unsigned counted=0u;
        while(cdda_next_file(files,&entry)) if(entry.counted) {
            assert(snprintf(cdda_reader_counted,sizeof(cdda_reader_counted),"/%s",entry.name)<(int)sizeof(cdda_reader_counted));
            ++counted;
        }
        assert(!ferror(files) && !fclose(files) && counted<=1u);
#if KUI_NATIVE_DIRECT_START
        direct_load(argv[2]);
#endif
#if KUI_NATIVE_SHORT_START
        short_load(argv[2]);
#endif
#if ROUTE_PACK_DISC
        pack_load(argv[2]);
#endif
#if ROUTE_OWN_PROGRAM
        own_load(argv[2]);
#endif
        char *end=NULL;const unsigned long reader=strtoul(argv[7],&end,16);
        assert(end && end!=argv[7] && !*end && reader<=UINT32_MAX);
        cdda_check((uint32_t)reader,argv[8]);
    }
    assert(!fclose(test.image));return 0;
}
