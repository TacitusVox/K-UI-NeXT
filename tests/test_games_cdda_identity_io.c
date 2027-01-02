/* SPDX-License-Identifier: GPL-3.0-only */
/* The production inspector's bounded identity pass, with generated sectors
 * and public geometry. No proprietary boot or audio content is present. */
#include "../src/apps/games.c"
#define main cdda_status_policy_fixture_main
#include "test_games_cdda_status.c"
#undef main

static struct {
    unsigned fault,opens,closes,reads,seeks,track,profile_lookups,reader_stats;
    bool cancelled,lookup,reader_absent;
    FIL *active;
} identity_io;
/* The folder search of a track is inside one lookup; what is read from the
 * open file, and closing it, is outside. */
void kui_games_storage_lookup_begin(void) {CHECK(!identity_io.lookup);identity_io.lookup=true;}
void kui_games_storage_lookup_end(void) {CHECK(identity_io.lookup);identity_io.lookup=false;}
static bool identity_cancel(void) {return identity_io.cancelled;}
static void identity_log(const char *format,...) {CHECK(format!=NULL);}
unsigned kui_storage_active(void) {return KUI_STORAGE_SCI;}
FRESULT f_stat(const TCHAR *path,FILINFO *info) {
    unsigned track=0;
    if(!strcmp(path,"0:/KUI/apps/games/retail-native-cdda.kui")) {
        ++identity_io.reader_stats;return identity_io.reader_absent?FR_NO_FILE:FR_OK;
    }
    CHECK(identity_io.lookup);
    CHECK(sscanf(strrchr(path,'/')+1u,"track%u.bin",&track)==1 && track && track<=image.count);
    memset(info,0,sizeof(*info));info->fsize=image.tracks[track-1u].file_bytes;
    return FR_OK;
}
FRESULT f_open(FIL *file,const TCHAR *path,BYTE mode) {
    CHECK(!identity_io.active && mode==FA_READ);
    if(!strcmp(path,KUI_GAME_PROFILE_PACK_PATH)) {++identity_io.profile_lookups;return FR_NO_FILE;}
    unsigned track=0;
    CHECK(identity_io.lookup);
    CHECK(sscanf(strrchr(path,'/')+1u,"track%u.bin",&track)==1 && track && track<=image.count);
    ++identity_io.opens;
    if(identity_io.fault==6u && track==5u) return FR_DISK_ERR;
    memset(file,0,sizeof(*file));file->obj.objsize=image.tracks[track-1u].file_bytes;
    identity_io.active=file;identity_io.track=track;return FR_OK;
}
FRESULT f_close(FIL *file) {
    CHECK(file==identity_io.active && !identity_io.lookup);identity_io.active=NULL;++identity_io.closes;
    if(identity_io.fault==4u && identity_io.track==5u) return FR_DISK_ERR;
    if(identity_io.fault==7u && identity_io.track==3u) return FR_DISK_ERR;
    return FR_OK;
}
FRESULT f_lseek(FIL *file,FSIZE_t offset) {
    CHECK(file==identity_io.active && !identity_io.lookup && offset<=file->obj.objsize);++identity_io.seeks;
    if(identity_io.fault==3u && identity_io.track==5u) return FR_DISK_ERR;
    file->fptr=offset;return FR_OK;
}
FRESULT f_read(FIL *file,void *out,UINT bytes,UINT *got) {
    CHECK(file==identity_io.active && !identity_io.lookup && bytes==2352u && bytes<=file->obj.objsize-file->fptr);
    ++identity_io.reads;
    if(identity_io.fault==1u && identity_io.reads==19u) {*got=0;return FR_DISK_ERR;}
    uint8_t *data=out;
    for(unsigned i=0;i<bytes;i++) data[i]=(uint8_t)(file->fptr+i*29u+53u);
    data[0]=data[11]=0;memset(data+1u,255,10u);data[15]=1u;
    file->fptr+=bytes;*got=bytes;
    if(identity_io.fault==2u && identity_io.reads==19u) --*got;
    if(identity_io.fault==5u && identity_io.reads==19u) identity_io.cancelled=true;
    return FR_OK;
}
/* The discs that start with CD music On: product, version and program size. */
static bool works(const char *product,const char *version,uint32_t bytes,bool ce,bool sci) {
    struct kui_game_metadata m={.boot_bytes=bytes};struct kui_games_detail d={.format=KUI_GAME_IMAGE_GDI,
        .windows_ce=ce,.native_gd=!ce,.background_default=sci && !ce};
    snprintf(m.product,sizeof(m.product),"%s",product);snprintf(m.version,sizeof(m.version),"%s",version);
    return cdda_default(&d,&m);
}
static bool whole(const char *product,const char *version,uint32_t bytes) {
    struct kui_game_metadata m={.boot_bytes=bytes};
    snprintf(m.product,sizeof(m.product),"%s",product);snprintf(m.version,sizeof(m.version),"%s",version);
    return whole_memory(&m);
}
static void cdda_defaults(void) {
    memset(&identity_io,0,sizeof(identity_io));
    CHECK(works("T40219N","V1.000",849824u,false,true) && works("T15105D 50","V0.002",0u,false,true)==false);
    for(size_t i=0u;i<sizeof(cdda_works_rows)/sizeof(cdda_works_rows[0]);i++) {
        const struct cdda_works_row *row=&cdda_works_rows[i];char version[8];
        snprintf(version,sizeof(version),"V%u.%03u",row->version/1000u%10u,row->version%1000u);
        CHECK(works(row->product,version,row->boot_bytes,!row->version,true));
        CHECK(!works(row->product,version,row->boot_bytes+4u,!row->version,true));
        CHECK(!works(row->product,"V9.999",row->boot_bytes,false,true));
    }
    /* The discs that need all of the game's memory start without Background loading: that version and size only, and none of
     * them is in the list above. */
    for(size_t i=0u;i<sizeof(whole_memory_rows)/sizeof(whole_memory_rows[0]);i++) {
        const struct cdda_works_row *row=&whole_memory_rows[i];char version[8];
        snprintf(version,sizeof(version),"V%u.%03u",row->version/1000u%10u,row->version%1000u);
        CHECK(whole(row->product,version,row->boot_bytes) && !works(row->product,version,row->boot_bytes,false,true));
        CHECK(!whole(row->product,version,row->boot_bytes+4u) && !whole(row->product,"V9.999",row->boot_bytes));
    }
    CHECK(whole("T1402M","V1.002",936608u) && !whole("T1402N","V1.001",939488u) && works("T1402N","V1.001",939488u,false,true));
    /* Arabian Nights, started by reader sm2, and NBA Showtime, started by sm3. In Europe 4Wheelthunder has NBA Showtime's
     * product number: the version and the size tell them apart. */
    CHECK(works("T41405N","V1.001",759680u,false,true) && works("T-9706N","V1.003",3175076u,false,true));
    CHECK(works("T-9706D-50","V1.001",3175076u,false,true) && !works("T-9706D-50","V1.002",3175076u,false,true) &&
          works("T-9706D-50","V1.002",3662048u,false,true) && !works("T-9706D-50","V1.001",3662048u,false,true));
    /* Hydro Thunder's later US pressing has the European disc's program, the first one its own. */
    CHECK(works("T-9702N","V1.020",1888290u,false,true) && works("T-9702D-50","V1.009",1888290u,false,true) &&
          works("T-9702N","V1.002",1922582u,false,true) && !works("T-9702N","V1.020",1922582u,false,true));
    /* Resident Evil 2 (US) as its disc names it; the European disc has not run on a console. */
    CHECK(works("T1205N","V1.001",1206272u,true,true) && !works("T7004D  50","V1.000",1206272u,true,true));
    /* Sega Smash Pack, Quake III, no product; another card slot; a K-UI without the reader. */
    CHECK(!works("MK-51146","V1.002",0u,false,true) && !works("MK-51061","V0.800",98692u,false,true) && !works("","",0u,false,true));
    CHECK(!works("T40219N","V1.000",849824u,false,false));
    CHECK(!works("T40219N","1.000",849824u,false,true) && !works("T40219N","V1.0x0",849824u,false,true));
    identity_io.reader_absent=true;
    CHECK(!works("T40219N","V1.000",849824u,false,true) && works("T41902N","V1.000",1116160u,true,true));
}
int main(void) {
    cdda_defaults();
    for(unsigned fault=0;fault<10u;fault++) {
        fixture(1u);memset(&identity_io,0,sizeof(identity_io));identity_io.fault=fault;
        strcpy(meta.version,"V1.000");strcpy(meta.region,"U");
        if(fault==8u) identity_io.cancelled=true;
        if(fault==9u) --meta.boot_bytes; /* Noncandidate: no identity reads. */
        struct image_files files={.cancel=identity_cancel,.log=identity_log};
        strcpy(files.root,"/Games/Test");
        image.files=(struct kui_game_file_ops){&files,image_stat,image_read};
        enum kui_game_cdda_compatibility status=KUI_GAME_CDDA_TESTED;
        struct kui_game_profile_identity candidate={.transport=KUI_STORAGE_SCI,.format=image.format,
            .audio_candidate=kui_games_cdda_test_candidate(&image,&meta),.boot_bytes=meta.boot_bytes,
            .windows_ce=meta.windows_ce,.native_gd=meta.native_gd};
        strcpy(candidate.product,meta.product);strcpy(candidate.version,meta.version);strcpy(candidate.region,meta.region);
        CHECK(kui_game_profile_candidate(&candidate,NULL)==(fault!=9u));
        struct kui_game_profile_match profile;memset(&profile,0xa5,sizeof(profile));
        bool smash_child=false;
        enum kui_game_result result=tested_audio_status(&image,&files,&meta,&status,&profile,&smash_child,identity_log);
        enum kui_game_result expected=(fault==0u || fault==9u)?KUI_GAME_OK:
            (fault==5u || fault==8u)?KUI_GAME_CANCELLED:KUI_GAME_IO;
        CHECK(result==expected && status==KUI_GAME_CDDA_UNTESTED);
        CHECK(!profile.matched && !profile.automatic && !profile.name[0] && !profile.evidence[0]);
        CHECK(identity_io.profile_lookups==1u);
        CHECK(!identity_io.active && !identity_io.lookup && !files.identity_reader && !files.identity_open);
        CHECK(identity_io.opens==identity_io.closes+(fault==6u?1u:0u));
        if(fault==0u) {
            CHECK(identity_io.opens==2u && identity_io.closes==2u);
            CHECK(identity_io.reads==16u+(meta.boot_bytes+2047u)/2048u);
        }
        if(fault>=8u) CHECK(!identity_io.opens && !identity_io.closes && !identity_io.reads);
    }
    printf("PASS inspector identity IO: %u checks; generated unknown SHA never tested or profile-matched, cached handles close on read/short-read/seek/open/close/cancel failures, noncandidates read no images\n",checks);
    return 0;
}
