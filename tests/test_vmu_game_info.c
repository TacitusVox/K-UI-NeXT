/* SPDX-License-Identifier: GPL-3.0-only */
/* Real preference/assignment/binding codecs and summary worker. The fake
 * filesystem permits metadata reads only and rejects every image open/write. */
#include "kui/game_vmu_tested.h"
#include "kui/vmu_game_info.h"
#include "kui/vmu_game_assign.h"
#include "kui/vmu_game_card_service.h"
#include "kui/vmu_emulation_settings.h"
#include "kui/vmu_library.h"
#include "kui/vmu_backing.h"
#include "kui/games_storage.h"
#include "kui/media.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned checks,opens,releases,metadata_reads,labels,writes;
#define CHECK(x) do {++checks;if(!(x)){fprintf(stderr,"%s:%u: %s\n",__FILE__,__LINE__,#x);exit(1);}} while(0)
struct entry {char path[192];uint8_t *bytes;size_t length;bool read_error;};
static struct entry files[40];static unsigned file_count;
static char directories[20][6];static unsigned directory_count,directory_index;
static bool lookup;static unsigned lookups;
static bool mounted,directory_open,release_error,open_error,identity_error,swap_after_label;
static unsigned card_cid=1,cancel_after,cancel_calls;
static int name_error;static char nickname[49];
static unsigned candidate_reads,identity_reads,directory_reads,default_writes;
static int candidate_result=KUI_VMU_GAME_CANDIDATES_ABSENT;
static struct kui_vmu_game_candidates_view candidate_view;
static struct kui_volume volume={2048,65536,true};
static bool cancel(void) {return cancel_after && ++cancel_calls>=cancel_after;}
static int find(const char *path) {for(unsigned i=0;i<file_count;i++) if(!strcmp(files[i].path,path)) return (int)i;return -1;}
static void add(const char *path,const void *bytes,size_t length) {
    CHECK(file_count<40 && find(path)<0);struct entry *f=files+file_count++;
    snprintf(f->path,sizeof(f->path),"%s",path);f->length=length;
    if(bytes) {f->bytes=malloc(length);CHECK(f->bytes);memcpy(f->bytes,bytes,length);}
}
static void clear(void) {
    CHECK(!mounted && !directory_open);
    for(unsigned i=0;i<file_count;i++) free(files[i].bytes);
    memset(files,0,sizeof(files));file_count=directory_count=0;
    release_error=open_error=identity_error=swap_after_label=false;card_cid=1;
    cancel_after=cancel_calls=0;name_error=0;nickname[0]=0;
    candidate_result=KUI_VMU_GAME_CANDIDATES_ABSENT;memset(&candidate_view,0,sizeof(candidate_view));
}
static void put32(uint8_t *out,uint32_t value) {for(unsigned i=0;i<4;i++) out[i]=(uint8_t)(value>>(8u*i));}
static void preference(bool enabled) {
    uint8_t wire[64]={0};memcpy(wire,"KUIVMUE1",8);put32(wire+8,1);put32(wire+12,64);
    put32(wire+16,1);put32(wire+24,enabled?1:0);put32(wire+60,kui_crc32(0,wire,60));
    add(KUI_VMU_EMULATION_SETTINGS_PATH_A,wire,sizeof(wire));
}
static void assignment(unsigned slot,uint64_t sequence,unsigned pair,unsigned identity,bool corrupt) {
    struct kui_vmu_game_assign_table table={.sequence=sequence,.count=1};
    strcpy(table.entries[0].key,"T1211N");table.entries[0].pair=pair;
    memset(table.entries[0].identity,(int)identity,16);
    uint8_t wire[KUI_VMU_GAME_ASSIGN_WIRE_BYTES];CHECK(kui_vmu_game_assign_encode(&table,wire));
    if(corrupt) wire[101]^=1;
    add(slot?KUI_VMU_GAME_CARD_ROOT "/assign-b.bin":KUI_VMU_GAME_CARD_ROOT "/assign-a.bin",wire,sizeof(wire));
}
static void card(unsigned pair,const char *key,bool imported) {
    CHECK(directory_count<20);snprintf(directories[directory_count++],6,"p%04u",pair);
    char path[192];uint8_t identity[16];memset(identity,(int)pair,16);
    snprintf(path,sizeof(path),KUI_VMU_GAME_CARD_ROOT "/p%04u/identity.bin",pair);add(path,identity,16);
    snprintf(path,sizeof(path),KUI_VMU_GAME_CARD_ROOT "/p%04u/card.vmd",pair);add(path,NULL,KUI_VMU_IMAGE_BYTES);
    snprintf(path,sizeof(path),KUI_VMU_GAME_CARD_ROOT "/p%04u/card.journal",pair);add(path,NULL,1024);
    if(key) {
        char canonical[12];uint8_t wire[64];CHECK(kui_vmu_game_card_key(key,canonical));
        CHECK(kui_vmu_game_card_binding_encode(canonical,wire));
        snprintf(path,sizeof(path),KUI_VMU_GAME_CARD_ROOT "/p%04u/game.bin",pair);add(path,wire,sizeof(wire));
    }
    if(imported) {
        uint8_t wire[64]={0};memcpy(wire,"KUIVMUI1",8);memcpy(wire+16,identity,16);
        put32(wire+60,kui_crc32(0,wire,60));
        snprintf(path,sizeof(path),KUI_VMU_GAME_CARD_ROOT "/p%04u/import.bin",pair);add(path,wire,sizeof(wire));
    }
}
enum kui_games_storage_result kui_games_storage_open(kui_log_fn log) {
    (void)log;CHECK(!mounted);++opens;if(open_error) return KUI_GAMES_STORAGE_NO_CARD;
    mounted=true;return KUI_GAMES_STORAGE_OK;
}
/* The binding scan alone runs in the sector memo: a card's own records and
 * its name are read from the device. The scopes do not nest. */
void kui_games_storage_lookup_begin(void) {CHECK(mounted && !lookup);lookup=true;++lookups;}
void kui_games_storage_lookup_end(void) {CHECK(mounted && lookup && !directory_open);lookup=false;}
bool kui_games_storage_release(void) {CHECK(mounted && !directory_open && !lookup);mounted=false;++releases;return !release_error;}
const struct kui_volume *kui_media_volume(void) {return &volume;}
bool kui_sd_vmu_profile_identity(struct kui_vmu_sd_identity *out) {
    CHECK(mounted);++identity_reads;memset(out,0,sizeof(*out));if(identity_error) return false;
    out->cid[0]=(uint8_t)card_cid;out->sectors=131072;out->high_capacity=true;return true;
}
FRESULT f_stat(const TCHAR *path,FILINFO *info) {
    CHECK(mounted);int at=find(path);memset(info,0,sizeof(*info));if(at<0) return FR_NO_FILE;
    info->fsize=files[at].length;return FR_OK;
}
FRESULT f_open(FIL *file,const TCHAR *path,BYTE mode) {
    CHECK(mounted && !directory_open && mode==FA_READ);
    CHECK(!strstr(path,"card.vmd") && !strstr(path,"card.journal"));
    CHECK(lookup==(strstr(path,"/game.bin")!=NULL));
    int at=find(path);if(at<0) return FR_NO_FILE;CHECK(files[at].bytes);
    memset(file,0,sizeof(*file));file->obj.id=(WORD)(at+1);file->obj.objsize=files[at].length;return FR_OK;
}
FRESULT f_read(FIL *file,void *data,UINT requested,UINT *got) {
    CHECK(mounted && file->obj.id && file->obj.id<=file_count);struct entry *f=files+file->obj.id-1;
    ++metadata_reads;if(f->read_error) return FR_DISK_ERR;
    size_t count=requested;if(count>f->length-file->fptr) count=f->length-file->fptr;
    memcpy(data,f->bytes+file->fptr,count);file->fptr+=count;*got=(UINT)count;return FR_OK;
}
FRESULT f_close(FIL *file) {(void)file;CHECK(mounted && !directory_open);return FR_OK;}
FRESULT f_opendir(DIR *dir,const TCHAR *path) {
    ++directory_reads;
    (void)dir;CHECK(mounted && !directory_open && !strcmp(path,KUI_VMU_GAME_CARD_ROOT));
    if(!directory_count) return FR_NO_PATH;
    directory_open=true;directory_index=0;return FR_OK;
}
FRESULT f_readdir(DIR *dir,FILINFO *info) {
    (void)dir;CHECK(mounted && directory_open);memset(info,0,sizeof(*info));
    if(directory_index<directory_count) {strcpy(info->fname,directories[directory_index++]);info->fattrib=AM_DIR;}
    return FR_OK;
}
FRESULT f_closedir(DIR *dir) {(void)dir;CHECK(mounted && directory_open);directory_open=false;return FR_OK;}
FRESULT f_write(FIL *file,const void *data,UINT size,UINT *written) {(void)file;(void)data;(void)size;(void)written;++writes;CHECK(false);return FR_DISK_ERR;}
FRESULT f_sync(FIL *file) {(void)file;++writes;CHECK(false);return FR_DISK_ERR;}
FRESULT f_mkdir(const TCHAR *path) {(void)path;++writes;CHECK(false);return FR_DISK_ERR;}
int kui_vmu_game_candidates_list(const char *product,const struct kui_vmu_game_candidates_storage *storage,
    struct kui_vmu_game_candidates_view *out,kui_log_fn log,kui_cancel_fn stop) {
    (void)log;(void)stop;CHECK(mounted && !directory_open && !lookup && storage && product);++candidate_reads;
    *out=candidate_view;
    if(candidate_result==KUI_VMU_GAME_CANDIDATES_OK) {
        snprintf(out->key,sizeof(out->key),"%s",product);out->storage=*storage;
    }
    return candidate_result;
}
int kui_vmu_game_candidates_set_default(const char *product,const struct kui_vmu_game_candidate_target *target,
    uint64_t sequence,const struct kui_vmu_game_candidates_storage *storage,kui_log_fn log,kui_cancel_fn stop) {
    (void)log;(void)stop;CHECK(mounted && storage && !strcmp(product,"T1211N"));
    if(sequence!=candidate_view.sequence) return KUI_VMU_GAME_CANDIDATES_STALE;
    uint32_t index=KUI_VMU_GAME_CANDIDATES_NO_DEFAULT;
    if(target) {
        for(unsigned i=0;i<candidate_view.count;i++) if(candidate_view.targets[i].pair==target->pair &&
            !memcmp(candidate_view.targets[i].identity,target->identity,16u)) index=i;
        if(index==KUI_VMU_GAME_CANDIDATES_NO_DEFAULT) return KUI_VMU_GAME_CANDIDATES_STALE;
    }
    candidate_view.default_index=index;++candidate_view.sequence;++default_writes;return KUI_VMU_GAME_CANDIDATES_OK;
}
int kui_vmu_library_label(const char *path,const uint8_t expected[16],char out[49],kui_cancel_fn stop) {
    (void)stop;CHECK(mounted && !directory_open && !lookup && strstr(path,"/card.vmd"));++labels;
    char identity_path[192];size_t prefix=(size_t)(strrchr(path,'/')-path);
    CHECK(prefix+14<sizeof(identity_path));memcpy(identity_path,path,prefix);strcpy(identity_path+prefix,"/identity.bin");
    int at=find(identity_path);CHECK(at>=0 && !memcmp(expected,files[at].bytes,16));
    if(name_error) return name_error;
    strcpy(out,nickname);if(swap_after_label) ++card_cid;return KUI_VMU_LIBRARY_OK;
}
static struct kui_vmu_game_info result;
static void run(const char *key,bool native) {
    kui_vmu_game_info_run(key,native,&result,NULL,cancel);CHECK(!mounted && !directory_open && !lookup && !writes);
}
int main(void) {
    clear();run(" t1211n ",true);CHECK(result.known && result.enabled && !strcmp(result.product,"T1211N"));
    CHECK(!strcmp(result.label,"Automatic game card") && strstr(result.notice,"checked at launch"));
    clear();preference(false);unsigned before=metadata_reads;run("T1211N",true);
    CHECK(result.known && !result.enabled && !strcmp(result.label,"Physical VMUs"));CHECK(metadata_reads==before+1);
    /* Smash Pack has its own card whatever the preference says. */
    clear();preference(false);run(" mk-51146 ",true);
    CHECK(result.known && !result.enabled && !result.count && !strcmp(result.label,KUI_VMU_SMASHPACK_LABEL) &&
        strstr(result.notice,"also with Virtual VMU Off"));
    /* Both reader selections share this frontdoor: Off may only read the
     * preference. Missing/damaged choices and failed card identity are inert. */
    for(unsigned reader=0;reader<2u;reader++) {
        clear();preference(false);candidate_result=KUI_VMU_GAME_CANDIDATES_INVALID;identity_error=true;
        unsigned c=candidate_reads,d=directory_reads,l=labels,id=identity_reads;
        run("T1211N",true);CHECK(result.known && !result.enabled && !result.count);
        CHECK(candidate_reads==c && directory_reads==d && labels==l && identity_reads==id);
    }
    clear();preference(false);files[0].bytes[30]^=1;run("T1211N",true);
    CHECK(!result.known && !strcmp(result.label,"Unavailable"));
    before=opens;run("T1211N",false);CHECK(result.known && !strcmp(result.label,"Physical / loader specific") && opens==before);
    clear();run("",true);CHECK(result.known && !strcmp(result.label,"Physical VMUs"));
    /* A game with no recorded console pass gets its real VMU, with the
     * preference On and whatever cards and assignments it has. */
    CHECK(kui_game_vmu_tested("T1204N") && kui_game_vmu_tested(" mk-51146 ") && kui_game_vmu_tested("17707N    "));
    CHECK(!kui_game_vmu_tested(NULL) && !kui_game_vmu_tested("") && !kui_game_vmu_tested("   ") && !kui_game_vmu_tested("T1204") &&
        !kui_game_vmu_tested("T1204NN") && !kui_game_vmu_tested("T1204D") && !kui_game_vmu_tested("MK-51146-00000"));
    clear();card(5,"BETA-1",false);before=lookups;run("BETA-1",true);
    CHECK(result.known && !result.enabled && !result.count && !strcmp(result.product,"BETA-1") && lookups==before &&
        !strcmp(result.label,"Physical VMUs") && strstr(result.notice,"not ready for this game"));
    run("",true);CHECK(result.known && !result.enabled);
    clear();card(5,NULL,true);assignment(0,10,5,5,false);strcpy(nickname,"Shared imports");run("T1211N",true);
    CHECK(result.known && !strcmp(result.label,"Shared imports"));
    clear();card(5,NULL,true);assignment(0,10,5,5,false);assignment(1,11,6,6,true);run("T1211N",true);
    CHECK(result.known && !strcmp(result.label,"Shared virtual VMU"));
    clear();card(5,NULL,true);card(6,NULL,true);assignment(0,10,5,5,false);assignment(1,11,6,6,false);
    run("T1211N",true);CHECK(result.known && !strcmp(result.label,"Shared virtual VMU"));
    clear();card(5,NULL,true);assignment(0,10,5,6,false);run("T1211N",true);
    CHECK(!result.known && strstr(result.notice,"identity changed"));
    clear();card(5,NULL,true);assignment(0,10,5,5,false);assignment(1,10,6,6,false);run("T1211N",true);
    CHECK(!result.known && strstr(result.notice,"disagree"));
    clear();assignment(0,10,5,5,true);run("T1211N",true);CHECK(!result.known && strstr(result.notice,"damaged"));
    clear();card(5,NULL,true);assignment(0,10,5,5,false);
    files[find(KUI_VMU_GAME_CARD_ROOT "/p0005/import.bin")].bytes[20]^=1;
    run("T1211N",true);CHECK(!result.known);
    clear();card(5,"T1211N",false);strcpy(nickname,"Code Veronica saves");run("T1211N",true);
    CHECK(result.known && !strcmp(result.label,"Code Veronica saves"));
    clear();card(5,"T1211N",false);run("T1211N",true);CHECK(result.known && !strcmp(result.label,"Game card T1211N"));
    clear();card(5,"T1211N",false);card(6,"T1211N",false);run("T1211N",true);
    CHECK(!result.known && strstr(result.notice,"Several"));
    /* Each way out of the scan closes its scope once. */
    unsigned scopes=lookups;
    clear();card(5,"BETA-1",false);card(6,"BETA-2",false);files[find(KUI_VMU_GAME_CARD_ROOT "/p0006/game.bin")].read_error=true;
    run("T1211N",true);CHECK(!result.known && strstr(result.notice,"game binding") && lookups==scopes+1u);
    for(cancel_after=2u;;cancel_after++) {
        unsigned wanted=cancel_after;scopes=lookups;
        clear();card(5,"BETA-1",false);card(6,"BETA-2",false);cancel_after=wanted;run("T1211N",true);
        CHECK(lookups<=scopes+1u);if(result.known) break;
        CHECK(strstr(result.notice,"cancelled"));
    }
    CHECK(lookups==scopes+1u);
    clear();card(5,"BETA-1",false);run("T1211N",true);CHECK(result.known && !strcmp(result.label,"Automatic game card"));
    clear();card(5,"T1211N",false);name_error=KUI_VMU_LIBRARY_INVALID;run("T1211N",true);CHECK(!result.known);
    clear();card(5,"T1211N",false);swap_after_label=true;run("T1211N",true);CHECK(!result.known && strstr(result.notice,"changed"));
    clear();card(5,NULL,true);assignment(0,10,5,5,false);files[find(KUI_VMU_GAME_CARD_ROOT "/assign-a.bin")].read_error=true;
    run("T1211N",true);CHECK(!result.known && strstr(result.notice,"Cannot read"));
    clear();open_error=true;run("T1211N",true);CHECK(!result.known);
    clear();release_error=true;run("T1211N",true);CHECK(!result.known && strstr(result.notice,"release"));
    clear();identity_error=true;run("T1211N",true);CHECK(!result.known);
    clear();cancel_after=2;run("T1211N",true);CHECK(!result.known && strstr(result.notice,"cancelled"));
    clear();card(5,NULL,true);card(6,NULL,true);candidate_result=KUI_VMU_GAME_CANDIDATES_OK;
    candidate_view=(struct kui_vmu_game_candidates_view){.present=true,.sequence=9,.count=2,
        .default_index=KUI_VMU_GAME_CANDIDATES_NO_DEFAULT};
    for(unsigned i=0;i<2u;i++) {candidate_view.targets[i].pair=5u+i;memset(candidate_view.targets[i].identity,(int)(5u+i),16u);}
    run("T1211N",true);CHECK(result.known && result.choice_required && result.count==2 && !result.default_pair);
    struct kui_vmu_game_selection selected;CHECK(kui_vmu_game_info_choose(&result,1,&selected));
    CHECK(selected.pair==6 && selected.candidates_sequence==9 && selected.storage.partition_first==volume.start);
    struct kui_vmu_game_info saved;unsigned prior=default_writes;
    CHECK(kui_vmu_game_info_default(&selected,false,&saved,NULL,cancel));
    CHECK(default_writes==prior+1u && saved.known && saved.default_pair==6 && !saved.choice_required);
    CHECK(!kui_vmu_game_info_default(&selected,true,&saved,NULL,cancel) && default_writes==prior+1u);
    CHECK(kui_vmu_game_info_choose(&result,0,&selected));selected.candidates_sequence=candidate_view.sequence;
    CHECK(kui_vmu_game_info_default(&selected,true,&saved,NULL,cancel));
    CHECK(saved.known && saved.choice_required && !saved.default_pair);
    selected.storage.cid[0]^=1u;prior=default_writes;
    CHECK(!kui_vmu_game_info_default(&selected,false,&saved,NULL,cancel) && default_writes==prior);
    clear();card(5,"T1211N",true);assignment(0,10,5,5,false);
    candidate_result=KUI_VMU_GAME_CANDIDATES_OK;
    candidate_view=(struct kui_vmu_game_candidates_view){.present=true,.sequence=11,
        .default_index=KUI_VMU_GAME_CANDIDATES_NO_DEFAULT};
    unsigned directories_before=directory_reads,labels_before=labels;
    run("T1211N",true);
    CHECK(result.known && !result.count && !result.choice_required && !result.default_pair);
    CHECK(!strcmp(result.label,"No matching cards") && strstr(result.notice,"Card deleted; assign or import"));
    CHECK(directory_reads==directories_before && labels==labels_before && result.candidates_sequence==11);
    CHECK(!kui_vmu_game_info_choose(&result,0,&selected));
    candidate_view.default_index=0;run("T1211N",true);
    CHECK(!result.known && strstr(result.notice,"unavailable"));
    CHECK(opens==releases+1);clear();printf("VMU game information: %u checks passed; metadata reads %u, names %u, writes %u\n",checks,metadata_reads,labels,writes);return 0;
}
