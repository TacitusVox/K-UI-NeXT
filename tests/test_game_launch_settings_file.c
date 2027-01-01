/* SPDX-License-Identifier: GPL-3.0-only */
#include "kui/game_launch_settings.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/* A small FatFs model injects faults at the actual file API boundaries. It
 * keeps both slots independently, so every attempted write can be checked
 * against the previously authoritative on-card bytes. */
struct image {bool exists;size_t size;uint8_t data[KUI_GAME_LAUNCH_SETTINGS_RECORD_MAX];};
/* Page 0's slots, the two legacy JSON files, then the further pages' slots. */
enum {PAGES_AT=4,DISKS=PAGES_AT+2*(KUI_GAME_LAUNCH_SETTINGS_PAGES-1)};
static struct image disk[DISKS], snapshot[DISKS];
static unsigned page_opens;
static unsigned slot_of(unsigned page,unsigned slot) {return page?PAGES_AT+2u*(page-1u)+slot:slot;}
static unsigned read_opens,write_opens,last_written,opened,closed;
static bool parents[3],file_in_parent;
enum fault {NONE,READ_OPEN,READ_ERROR,READ_SHORT,READ_CLOSE,WRITE_OPEN,WRITE_ERROR,
    WRITE_SHORT,SYNC_ERROR,WRITE_CLOSE,VERIFY_OPEN,VERIFY_CORRUPT,VERIFY_SHORT,
    VERIFY_CLOSE,CHANGED_DURING_READ,PARENT_ERROR};
static enum fault failure;
static const struct kui_game_launch_settings old_choice={.reader=KUI_GAME_READER_BACKGROUND,.encoding=KUI_GAME_ENCODING_PLAIN};
static const struct kui_game_launch_settings new_choice={.reader=KUI_GAME_READER_EAGER,.cdda=true,.encoding=KUI_GAME_ENCODING_SCRAMBLED,
    .patches={.entries={{.address=UINT32_C(0x8c200000),.value=UINT32_C(0xdeadbeef),.enabled=true},
        {.address=UINT32_MAX,.value=UINT32_C(0x12345678)}}}};
static unsigned index_of(const char *path) {
    if(!strcmp(path,KUI_GAME_LAUNCH_SETTINGS_PATH_A)) return 0;
    if(!strcmp(path,KUI_GAME_LAUNCH_SETTINGS_PATH_B)) return 1;
    if(!strcmp(path,KUI_GAME_LAUNCH_LEGACY_PATH)) return 2;
    if(!strcmp(path,KUI_GAME_LAUNCH_LEGACY_BACKUP_PATH)) return 3;
    for(unsigned page=1;page<KUI_GAME_LAUNCH_SETTINGS_PAGES;page++) for(unsigned slot=0;slot<2;slot++) {
        char name[64];snprintf(name,sizeof(name),"0:/KUI/apps/games/launch-settings-%u-%c.bin",page+1u,slot?'b':'a');
        if(!strcmp(path,name)) {++page_opens;return slot_of(page,slot);}
    }
    assert(!"unexpected file path");return 0;
}
static int parent_of(const char *path) {
    static const char *const names[]={"0:/KUI","0:/KUI/apps","0:/KUI/apps/games"};
    for(unsigned i=0;i<3;i++) if(!strcmp(path,names[i])) return (int)i;
    assert(!"unexpected filesystem path");return -1;
}
FRESULT f_open(FIL *file,const TCHAR *path,BYTE mode) {
    unsigned index=index_of(path);bool writing=(mode&FA_WRITE)!=0;
    if(writing) {
        assert(index<2 || index>=PAGES_AT); /* Legacy inputs must never be opened for writes. */
        ++write_opens;
        if(failure==WRITE_OPEN) return FR_DISK_ERR;
        if((mode&FA_CREATE_NEW) && disk[index].exists) return FR_EXIST;
        last_written=index;disk[index].exists=true;disk[index].size=0;
    } else {
        ++read_opens;
        if(failure==READ_OPEN || (failure==VERIFY_OPEN && write_opens)) return FR_DISK_ERR;
        if(!disk[index].exists) return FR_NO_FILE;
        if(failure==CHANGED_DURING_READ && read_opens==3) {
            disk[index].data[16]++;
            uint32_t crc=kui_crc32(0,disk[index].data,disk[index].size-4);
            for(unsigned i=0;i<4;i++) disk[index].data[disk[index].size-4+i]=(uint8_t)(crc>>(8*i));
        }
    }
    memset(file,0,sizeof(*file));file->obj.id=(WORD)(index+1);file->obj.objsize=disk[index].size;
    file->flag=mode;++opened;return FR_OK;
}
FRESULT f_read(FIL *file,void *buffer,UINT wanted,UINT *got) {
    unsigned index=(unsigned)file->obj.id-1;assert(index<DISKS && !(file->flag&FA_WRITE));
    size_t at=(size_t)file->fptr,available=disk[index].size-at;
    UINT count=available<wanted?(UINT)available:wanted;
    if((failure==READ_SHORT || (failure==VERIFY_SHORT && write_opens)) && count) --count;
    memcpy(buffer,disk[index].data+at,count);file->fptr+=count;*got=count;
    return failure==READ_ERROR?FR_DISK_ERR:FR_OK;
}
FRESULT f_write(FIL *file,const void *buffer,UINT wanted,UINT *written) {
    unsigned index=(unsigned)file->obj.id-1;assert((index<2 || index>=PAGES_AT) && (file->flag&FA_WRITE));
    UINT count=(failure==WRITE_SHORT || failure==WRITE_ERROR)?wanted/2:wanted;
    assert((size_t)file->fptr+count<=sizeof(disk[index].data));
    memcpy(disk[index].data+(size_t)file->fptr,buffer,count);file->fptr+=count;
    disk[index].size=(size_t)file->fptr;file->obj.objsize=disk[index].size;*written=count;
    return failure==WRITE_ERROR?FR_DISK_ERR:FR_OK;
}
FRESULT f_sync(FIL *file) {
    assert(file->flag&FA_WRITE);return failure==SYNC_ERROR?FR_DISK_ERR:FR_OK;
}
FRESULT f_close(FIL *file) {
    unsigned index=(unsigned)file->obj.id-1;assert(index<DISKS);++closed;
    if((file->flag&FA_WRITE) && failure==VERIFY_CORRUPT) disk[index].data[0]^=1;
    if((file->flag&FA_WRITE) && failure==WRITE_CLOSE) return FR_DISK_ERR;
    if(!(file->flag&FA_WRITE) && (failure==READ_CLOSE || (failure==VERIFY_CLOSE && write_opens))) return FR_DISK_ERR;
    return FR_OK;
}
FRESULT f_stat(const TCHAR *path,FILINFO *info) {
    int index=parent_of(path);memset(info,0,sizeof(*info));
    if(failure==PARENT_ERROR) return FR_DISK_ERR;
    if(!parents[index]) return FR_NO_PATH;
    info->fattrib=file_in_parent?0:AM_DIR;return FR_OK;
}
FRESULT f_mkdir(const TCHAR *path) {parents[parent_of(path)]=true;return FR_OK;}
static void same(struct kui_game_launch_settings a,struct kui_game_launch_settings b) {
    assert(a.reader==b.reader && a.cdda==b.cdda && a.encoding==b.encoding && a.codec==b.codec);
    for(unsigned i=0;i<2;i++) {
        assert(a.patches.entries[i].address==b.patches.entries[i].address);
        assert(a.patches.entries[i].value==b.patches.entries[i].value);
        assert(a.patches.entries[i].enabled==b.patches.entries[i].enabled);
    }
}
static void reset(void) {
    memset(disk,0,sizeof(disk));memset(snapshot,0,sizeof(snapshot));memset(parents,0,sizeof(parents));file_in_parent=false;
    failure=NONE;read_opens=write_opens=opened=closed=page_opens=0;last_written=99;
}
static void clear_faults(void) {failure=NONE;read_opens=write_opens=opened=closed=page_opens=0;last_written=99;}
static void seed(unsigned slot,uint64_t sequence,const char *path,const struct kui_game_launch_settings *choice) {
    static struct kui_game_launch_table table;
    kui_game_launch_table_clear(&table);assert(kui_game_launch_table_upsert(&table,path,choice));
    assert(kui_game_launch_settings_encode(disk[slot].data,sizeof(disk[slot].data),&disk[slot].size,&table,sequence));
    disk[slot].exists=true;
}
static void seed_legacy(unsigned slot,uint64_t sequence) {
    /* Independent v1 layout, deliberately not produced by the current codec. */
    static const uint8_t fixture[]={
        'K','U','I','L','C','H','0','1',1,0,0,0,56,0,0,0,
        0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,
        12,0,1,0,1,0,0,0,'/','g','a','m','e','s','/','a','.','g','d','i',0,0,0,0};
    memcpy(disk[slot].data,fixture,sizeof(fixture));
    for(unsigned i=0;i<8;i++) disk[slot].data[16+i]=(uint8_t)(sequence>>(i*8));
    uint32_t crc=kui_crc32(0,disk[slot].data,sizeof(fixture)-4u);
    for(unsigned i=0;i<4;i++) disk[slot].data[sizeof(fixture)-4u+i]=(uint8_t)(crc>>(i*8));
    disk[slot].size=sizeof(fixture);disk[slot].exists=true;
}
static void expect_load(const char *path,const struct kui_game_launch_settings *choice) {
    struct kui_game_launch_settings got=new_choice;
    assert(kui_game_launch_settings_load(path,&got,NULL));same(got,*choice);
    assert(opened==closed);
}
static void recovery_and_merging(void) {
    reset();struct kui_game_launch_settings defaults;kui_game_launch_settings_default(&defaults);
    expect_load("/games/a.gdi",&defaults);assert(!write_opens);
    assert(kui_game_launch_settings_save("/games/a.gdi",&old_choice,NULL));
    assert(last_written==0 && parents[0] && parents[1] && parents[2]);
    clear_faults();expect_load("0:\\GAMES\\A.GDI",&old_choice);
    assert(kui_game_launch_settings_save("/games/b.gdi",&new_choice,NULL));assert(last_written==1);
    clear_faults();expect_load("/games/a.gdi",&old_choice);expect_load("/games/b.gdi",&new_choice);
    snapshot[1]=disk[1];
    assert(kui_game_launch_settings_save("/games/a.gdi",&new_choice,NULL));assert(last_written==0);
    assert(!memcmp(&snapshot[1],&disk[1],sizeof(snapshot[1])));
    clear_faults();expect_load("/games/a.gdi",&new_choice);expect_load("/games/b.gdi",&new_choice);
    assert(kui_game_launch_settings_save("/GAMES/A.GDI",&new_choice,NULL));assert(!write_opens);
    disk[0].data[0]^=1;clear_faults();expect_load("/games/a.gdi",&old_choice);
    assert(kui_game_launch_settings_save("/games/a.gdi",&new_choice,NULL));assert(last_written==0);
    /* A torn newest slot falls back to the complete earlier generation. */
    disk[0].size/=2;clear_faults();expect_load("/games/b.gdi",&new_choice);
    reset();disk[0].exists=disk[1].exists=true;disk[0].size=1;disk[1].size=35;
    expect_load("/games/a.gdi",&defaults);
    puts("PASS launch files: cold-boot defaults, aliases, per-key merges, alternating slots and corrupt/torn newest recovery");
}
static void faults_preserve_authority(void) {
    const enum fault cases[]={READ_OPEN,READ_ERROR,READ_SHORT,READ_CLOSE,WRITE_OPEN,WRITE_ERROR,
        WRITE_SHORT,SYNC_ERROR,WRITE_CLOSE,VERIFY_OPEN,VERIFY_CORRUPT,VERIFY_SHORT,VERIFY_CLOSE,PARENT_ERROR};
    for(unsigned current=0;current<2;current++) for(unsigned i=0;i<sizeof(cases)/sizeof(cases[0]);i++) {
        reset();seed_legacy(current,7);seed(1-current,6,"/games/a.gdi",&new_choice);
        snapshot[current]=disk[current];failure=cases[i];
        assert(!kui_game_launch_settings_save("/games/a.gdi",&new_choice,NULL));
        assert(!memcmp(&snapshot[current],&disk[current],sizeof(snapshot[current])));
        assert(opened==closed);
        /* Failed sync/close/verify may leave a complete newer slot: never
         * assume failure undoes bytes the device already accepted. */
        if(cases[i]==WRITE_ERROR || cases[i]==WRITE_SHORT || cases[i]==VERIFY_CORRUPT) {
            clear_faults();expect_load("/games/a.gdi",&old_choice);
        }
    }
    reset();seed(0,7,"/games/a.gdi",&old_choice);failure=READ_OPEN;
    struct kui_game_launch_settings out=new_choice,defaults;kui_game_launch_settings_default(&defaults);
    assert(!kui_game_launch_settings_load("/games/a.gdi",&out,NULL));same(out,defaults);
    assert(!write_opens);
    reset();seed(0,7,"/games/a.gdi",&old_choice);failure=CHANGED_DURING_READ;
    assert(!kui_game_launch_settings_save("/games/a.gdi",&new_choice,NULL));assert(!write_opens);
    reset();seed(0,UINT64_MAX,"/games/a.gdi",&old_choice);snapshot[0]=disk[0];
    assert(!kui_game_launch_settings_save("/games/a.gdi",&new_choice,NULL));
    assert(!write_opens && !memcmp(&snapshot[0],&disk[0],sizeof(snapshot[0])));
    reset();seed(0,7,"/games/a.gdi",&old_choice);parents[0]=true;file_in_parent=true;
    assert(!kui_game_launch_settings_save("/games/a.gdi",&new_choice,NULL));assert(!write_opens);
    struct kui_game_launch_settings invalid=new_choice;invalid.encoding=KUI_GAME_ENCODING_COUNT;
    clear_faults();assert(!kui_game_launch_settings_save("/games/a.gdi",&invalid,NULL));
    assert(!kui_game_launch_settings_save("/games/../a.gdi",&new_choice,NULL));
    assert(!read_opens && !write_opens);
    puts("PASS launch files: v1-to-v3 read/write/flush/close/verify fault refusal, untouched authoritative slot, read races and sequence exhaustion");
}
static void mixed_version_migration(void) {
    for(unsigned legacy=0;legacy<2;legacy++) {
        reset();seed_legacy(legacy,7);seed(1-legacy,6,"/games/a.gdi",&new_choice);
        expect_load("/games/a.gdi",&old_choice);snapshot[legacy]=disk[legacy];
        assert(kui_game_launch_settings_save("/games/b.gdi",&new_choice,NULL));
        assert(last_written==1-legacy && disk[last_written].data[8]==3);
        assert(!memcmp(&snapshot[legacy],&disk[legacy],sizeof(snapshot[legacy])));
        clear_faults();expect_load("/games/a.gdi",&old_choice);expect_load("/games/b.gdi",&new_choice);
        struct kui_game_launch_settings changed=old_choice;changed.patches=new_choice.patches;
        assert(kui_game_launch_settings_save("/games/a.gdi",&changed,NULL));
        assert(last_written==legacy && disk[legacy].data[8]==3);
        clear_faults();expect_load("/games/a.gdi",&changed);expect_load("/games/b.gdi",&new_choice);
        /* A newer v1 remains authoritative over v3; version is never used
         * as generation priority, and a torn v2 falls back to that v1. */
        reset();seed_legacy(legacy,9);seed(1-legacy,10,"/games/a.gdi",&new_choice);
        expect_load("/games/a.gdi",&new_choice);disk[1-legacy].size/=2;
        clear_faults();expect_load("/games/a.gdi",&old_choice);
        reset();seed_legacy(legacy,10);seed(1-legacy,9,"/games/a.gdi",&new_choice);
        expect_load("/games/a.gdi",&old_choice);
    }
    puts("PASS launch files: highest-sequence v1/v2/v3 selection, non-destructive migration, preserved entries and torn migration recovery");
}
static void patch_tuple_updates(void) {
    reset();struct kui_game_launch_settings choice=old_choice;
    assert(kui_game_launch_settings_save("/games/a.gdi",&choice,NULL));
    for(unsigned change=0;change<12;change++) {
        clear_faults();assert(kui_game_launch_settings_save("/games/a.gdi",&choice,NULL));assert(!write_opens);
        switch(change) {
        case 0: choice.patches.entries[0].address=1;break;
        case 1: choice.patches.entries[0].value=UINT32_C(0xdeadbeef);break;
        case 2: choice.patches.entries[0].address=UINT32_C(0x8c200000);break;
        case 3: choice.patches.entries[0].enabled=true;break;
        case 4: choice.patches.entries[0].address=UINT32_C(0x8c200004);break;
        case 5: choice.patches.entries[0].value=UINT32_C(0x89abcdef);break;
        case 6: choice.patches.entries[1].address=UINT32_C(0xac200008);break;
        case 7: choice.patches.entries[1].value=UINT32_MAX;break;
        case 8: choice.patches.entries[1].enabled=true;break;
        case 9: choice.patches.entries[1].address=UINT32_C(0xac20000c);break;
        case 10: choice.patches.entries[1].value=UINT32_C(0x87654321);break;
        case 11: choice.patches.entries[0].enabled=false;break;
        }
        assert(kui_game_launch_settings_save("/games/a.gdi",&choice,NULL));assert(write_opens==1);
        clear_faults();expect_load("/games/a.gdi",&choice);
    }
    clear_faults();choice.patches.entries[0]=choice.patches.entries[1];
    assert(!kui_game_launch_settings_save("/games/a.gdi",&choice,NULL));assert(!read_opens && !write_opens);
    puts("PASS launch files: patch-only address, value and enable changes save; disabled tuples survive and enabled duplicate targets fail before I/O");
}
/* A full page's record, as an older K-UI with 128 games wrote page 0. */
static void seed_page(unsigned page,unsigned slot,uint64_t sequence) {
    static struct kui_game_launch_table table;
    struct image *image=&disk[slot_of(page,slot)];kui_game_launch_table_clear(&table);
    for(unsigned i=0;i<KUI_GAME_LAUNCH_SETTINGS_ENTRIES;i++) {
        char path[64];snprintf(path,sizeof(path),"/games/title-%u/disc.gdi",page*KUI_GAME_LAUNCH_SETTINGS_ENTRIES+i);
        assert(kui_game_launch_table_upsert(&table,path,&old_choice));
    }
    assert(kui_game_launch_settings_encode(image->data,sizeof(image->data),&image->size,&table,sequence));
    image->exists=true;
}
static void only_changed(unsigned index) {
    for(unsigned i=0;i<DISKS;i++) if(i!=index) assert(!memcmp(&snapshot[i],&disk[i],sizeof(disk[i])));
}
/* What an older K-UI finds: page 0 alone, never more than 128 games. */
static unsigned older_kui_games(void) {
    static struct kui_game_launch_table table;uint64_t sequence,best=0;unsigned games=0;
    for(unsigned i=0;i<2;i++) if(disk[i].exists) {
        assert(disk[i].size<=KUI_GAME_LAUNCH_SETTINGS_RECORD_MAX);
        assert(kui_game_launch_settings_decode(&table,&sequence,disk[i].data,disk[i].size));
        assert(table.count<=128u);if(sequence>best) {best=sequence;games=table.count;}
    }
    return games;
}
static void full_collection(void) {
    /* 127 games: the 128th still goes to page 0 and no other page is looked at. */
    reset();struct kui_game_launch_settings got;bool found;
    for(unsigned i=0;i<KUI_GAME_LAUNCH_SETTINGS_ENTRIES;i++) {
        char path[64];snprintf(path,sizeof(path),"/games/title-%u/disc.gdi",i);
        assert(kui_game_launch_settings_lookup(path,&got,&found,NULL) && !found);
        assert(kui_game_launch_settings_save(path,&old_choice,NULL));
    }
    assert(!page_opens && older_kui_games()==128u);
    /* Updating one of 128 entries exercises chunked readback of the whole
     * page and leaves every other slot alone. */
    reset();seed_page(0,1,20);memcpy(snapshot,disk,sizeof(disk));
    assert(kui_game_launch_settings_save("/games/title-127/disc.gdi",&new_choice,NULL));
    assert(last_written==0 && !page_opens);only_changed(0);
    clear_faults();expect_load("/games/title-0/disc.gdi",&old_choice);
    expect_load("/games/title-127/disc.gdi",&new_choice);
    /* The 129th game goes to page 1. Page 0 keeps its exact bytes. */
    memcpy(snapshot,disk,sizeof(disk));
    assert(kui_game_launch_settings_lookup("/games/one-more.gdi",&got,&found,NULL) && !found && !write_opens);
    assert(kui_game_launch_settings_save("/games/one-more.gdi",&new_choice,NULL));
    assert(last_written==slot_of(1,0) && write_opens==1);only_changed(slot_of(1,0));
    assert(older_kui_games()==128u);
    clear_faults();expect_load("0:\\GAMES\\ONE-MORE.GDI",&new_choice);expect_load("/games/title-0/disc.gdi",&old_choice);
    memcpy(snapshot,disk,sizeof(disk));
    assert(kui_game_launch_settings_save("/games/one-more.gdi",&new_choice,NULL));assert(!write_opens);
    assert(kui_game_launch_settings_save("/games/one-more.gdi",&old_choice,NULL));
    assert(last_written==slot_of(1,1));only_changed(slot_of(1,1));
    /* An older K-UI changes one of its 128 games; both collections survive. */
    clear_faults();seed_page(0,1,30);
    expect_load("/games/one-more.gdi",&old_choice);expect_load("/games/title-127/disc.gdi",&old_choice);
    /* A torn newest page 1 slot falls back to that page's earlier one. */
    disk[slot_of(1,1)].size/=2;clear_faults();expect_load("/games/one-more.gdi",&new_choice);
    /* Every page full but the last one's last place, then no room at all. */
    reset();for(unsigned page=0;page<KUI_GAME_LAUNCH_SETTINGS_PAGES;page++) seed_page(page,page&1u,5);
    clear_faults();expect_load("/games/title-2047/disc.gdi",&old_choice);
    memcpy(snapshot,disk,sizeof(disk));
    assert(kui_game_launch_settings_save("/games/title-2047/disc.gdi",&new_choice,NULL));
    assert(last_written==slot_of(15,0));only_changed(slot_of(15,0));
    memcpy(snapshot,disk,sizeof(disk));clear_faults();
    assert(!kui_game_launch_settings_save("/games/one-too-many.gdi",&new_choice,NULL));
    assert(!write_opens && !memcmp(snapshot,disk,sizeof(disk)));
    puts("PASS launch files: 2,048 games in 16 pages, page 0 never past 128 and byte-identical when another page is written, overflow without eviction");
}
static void page_faults(void) {
    /* A failed write of page 1 leaves page 0 and page 1's current slot as they were. */
    const enum fault cases[]={WRITE_OPEN,WRITE_ERROR,WRITE_SHORT,SYNC_ERROR,WRITE_CLOSE,VERIFY_OPEN,VERIFY_CORRUPT,VERIFY_SHORT,VERIFY_CLOSE,PARENT_ERROR};
    for(unsigned current=0;current<2;current++) for(unsigned i=0;i<sizeof(cases)/sizeof(cases[0]);i++) {
        reset();seed_page(0,0,9);seed(slot_of(1,current),7,"/games/a.gdi",&old_choice);
        memcpy(snapshot,disk,sizeof(disk));failure=cases[i];
        assert(!kui_game_launch_settings_save("/games/b.gdi",&new_choice,NULL));
        only_changed(slot_of(1,1u-current));assert(opened==closed);
        clear_faults();expect_load("/games/a.gdi",&old_choice);expect_load("/games/title-3/disc.gdi",&old_choice);
    }
    /* A read failure on page 1 is a failure, not an absent setting, and a
     * legacy JSON belongs to page 0 only. */
    reset();seed_page(0,0,9);struct kui_game_launch_settings got;bool found=true;
    disk[2].exists=true;disk[2].size=4;memcpy(disk[2].data,"{bad",4);
    assert(kui_game_launch_settings_lookup("/games/a.gdi",&got,&found,NULL) && !found);
    assert(kui_game_launch_settings_save("/games/a.gdi",&new_choice,NULL) && last_written==slot_of(1,0));
    clear_faults();failure=READ_SHORT;found=true;
    assert(!kui_game_launch_settings_lookup("/games/a.gdi",&got,&found,NULL) && !found);
    puts("PASS launch files: write faults on a further page keep page 0 and that page's current slot; legacy JSON stays page 0's");
}
static void codec_updates(void) {
    reset();struct kui_game_launch_settings a={0},b={.codec=KUI_ZSO_LZO1X};
    assert(kui_game_launch_settings_save("/games/first.zso",&a,NULL));
    unsigned writes=write_opens;
    assert(kui_game_launch_settings_save("/games/first.zso",&b,NULL));
    assert(write_opens>writes);expect_load("/games/first.zso",&b);
    assert(kui_game_launch_settings_save("/games/second.zso",&a,NULL));
    expect_load("/games/first.zso",&b);expect_load("/games/second.zso",&a);
    puts("PASS saved codecs: changing only codec writes; exact images retain separate choices");
}
static const char legacy_json[]="{\"version\":1,\"profiles\":{\"/Games/A.gdi\":{\"reader\":\"y\",\"cdda\":true},"
    "\"/Games/B.gdi\":{\"reader\":\"x\",\"cdda\":false,\"release_loader\":false},"
    "\"/Games/Old.gdi\":{\"reader\":\"y\",\"cdda\":true,\"release_loader\":true}}}";
static void seed_json(unsigned slot,const char *json) {
    assert(slot==2 || slot==3);disk[slot].exists=true;disk[slot].size=strlen(json);
    memcpy(disk[slot].data,json,disk[slot].size);snapshot[slot]=disk[slot];
}
static void json_unchanged(void) {
    assert(!memcmp(&snapshot[2],&disk[2],sizeof(disk[2])));
    assert(!memcmp(&snapshot[3],&disk[3],sizeof(disk[3])));
}
static void json_migration(void) {
    const struct kui_game_launch_settings a={.reader=KUI_GAME_READER_EAGER,.cdda=true};
    const struct kui_game_launch_settings b={.reader=KUI_GAME_READER_BACKGROUND};
    struct kui_game_launch_settings defaults;kui_game_launch_settings_default(&defaults);
    for(unsigned primary=0;primary<3;primary++) {
        reset();if(primary==0) seed_json(2,legacy_json);
        else {if(primary==2) seed_json(2,"{bad");seed_json(3,legacy_json);}
        expect_load("/games/a.gdi",&a);assert(last_written==0 && write_opens==1);json_unchanged();
        clear_faults();expect_load("/games/b.gdi",&b);expect_load("/games/old.gdi",&defaults);
        assert(!write_opens);json_unchanged();
        /* Existing binary state always wins, even when legacy input later changes. */
        assert(kui_game_launch_settings_save("/games/a.gdi",&old_choice,NULL));
        clear_faults();expect_load("/games/a.gdi",&old_choice);json_unchanged();
    }
    reset();seed_json(2,legacy_json);seed(0,9,"/games/a.gdi",&old_choice);
    clear_faults();expect_load("/games/a.gdi",&old_choice);assert(!write_opens);json_unchanged();
    disk[0].data[0]^=1;clear_faults();expect_load("/games/a.gdi",&defaults);
    assert(!write_opens);json_unchanged(); /* Corrupt binary must not resurrect JSON. */
    clear_faults();failure=READ_OPEN;struct kui_game_launch_settings out;
    assert(!kui_game_launch_settings_load("/games/a.gdi",&out,NULL));assert(!write_opens);json_unchanged();
    reset();seed_json(2,"{bad");seed_json(3,"{bad");
    assert(!kui_game_launch_settings_load("/games/a.gdi",&out,NULL));assert(!write_opens);json_unchanged();
    reset();seed_json(2,legacy_json);seed_json(3,"{bad");
    expect_load("/games/a.gdi",&a);assert(read_opens==5);json_unchanged(); /* Valid primary never opens .bak. */
    reset();seed_json(2,legacy_json);disk[2].size=KUI_GAME_LAUNCH_LEGACY_JSON_MAX+1u;snapshot[2]=disk[2];
    assert(!kui_game_launch_settings_load("/games/a.gdi",&out,NULL));assert(!write_opens);json_unchanged();
    const enum fault faults[]={READ_ERROR,READ_SHORT,READ_CLOSE,WRITE_OPEN,WRITE_ERROR,WRITE_SHORT,
        SYNC_ERROR,WRITE_CLOSE,VERIFY_OPEN,VERIFY_CORRUPT,VERIFY_SHORT,VERIFY_CLOSE,PARENT_ERROR};
    for(unsigned i=0;i<sizeof(faults)/sizeof(faults[0]);i++) {
        reset();seed_json(2,legacy_json);failure=faults[i];
        assert(!kui_game_launch_settings_load("/games/a.gdi",&out,NULL));same(out,defaults);
        assert(opened==closed);json_unchanged();
        if(faults[i]==READ_ERROR || faults[i]==READ_SHORT || faults[i]==READ_CLOSE) assert(read_opens==3);
    }
    puts("PASS legacy JSON files: primary/backup import, skipped unsupported loader, immutable originals, binary authority and migration read/write/sync/verify fault refusal");
}
static void explicit_reader_presence(void) {
    struct kui_game_launch_settings value;
    bool found=true;
    reset();
    assert(kui_game_launch_settings_lookup("/games/new.gdi",&value,&found,NULL) && !found);
    assert(!write_opens); /* Merely inspecting an unconfigured image saves nothing. */
    const struct kui_game_launch_settings off={.reader=KUI_GAME_READER_STANDARD};
    assert(kui_game_launch_settings_save("/games/new.gdi",&off,NULL));
    clear_faults();found=false;
    assert(kui_game_launch_settings_lookup("0:/GAMES/NEW.GDI",&value,&found,NULL) && found);
    same(value,off);assert(!write_opens);
    found=true;
    assert(kui_game_launch_settings_lookup("/games/other.gdi",&value,&found,NULL) && !found);
    /* An older wire-format Standard setting is explicit, too. */
    reset();seed_legacy(0,7u);disk[0].data[34]=KUI_GAME_READER_STANDARD;
    uint32_t crc=kui_crc32(0,disk[0].data,disk[0].size-4u);
    for(unsigned i=0;i<4u;i++) disk[0].data[disk[0].size-4u+i]=(uint8_t)(crc>>(i*8u));
    found=false;
    assert(kui_game_launch_settings_lookup("/games/a.gdi",&value,&found,NULL) && found);
    assert(value.reader==KUI_GAME_READER_STANDARD && !write_opens);
    reset();seed_json(2,"{\"version\":1,\"profiles\":{\"/Games/Old.gdi\":{\"reader\":\"standard\",\"cdda\":false}}}");
    found=false;
    assert(kui_game_launch_settings_lookup("/games/old.gdi",&value,&found,NULL) && found);
    same(value,off);json_unchanged();
    clear_faults();failure=READ_OPEN;found=true;
    assert(!kui_game_launch_settings_lookup("/games/old.gdi",&value,&found,NULL) && !found);
    assert(!write_opens);
    assert(!kui_game_launch_settings_lookup("/games/old.gdi",&value,NULL,NULL));
    puts("PASS reader presence: absent presets cause no write; explicit Off survives current/old binary and JSON import; read failures remain distinct");
}
int main(void) {codec_updates();recovery_and_merging();faults_preserve_authority();mixed_version_migration();patch_tuple_updates();full_collection();page_faults();json_migration();explicit_reader_presence();return 0;}
