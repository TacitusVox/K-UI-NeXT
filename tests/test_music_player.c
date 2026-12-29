/* SPDX-License-Identifier: GPL-3.0-only */
#include "kui/music_player.h"
#include "kui/music.h"
#include "platform.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
enum test_folder { NORMAL, BUNDLES, OVERFLOW, LONG_NAMES, SINGLE };
static struct {
    bool connected,cancel,load_error,audio_error,dir_error;
    enum test_folder folder;
    unsigned cancel_at;
    unsigned connects,disconnects,unmounts,dirpos,dircloses,loads,progress,resumes,volume;
    struct kui_music_status status;
} fake;
static bool cancel(void) {return fake.cancel || (fake.connected && fake.cancel_at && fake.dirpos>=fake.cancel_at);}
static void log_line(const char *fmt,...) {(void)fmt;}
static void progress(const struct kui_app_status *s) {assert(s->done<=s->total);++fake.progress;}
bool kui_music_load_path(const char *path,const char *title,kui_cancel_fn cancelled) {
    assert(((!strcmp(path,"/Music/test.wav") && !strcmp(title,"test.wav")) ||
        (!strcmp(path,"/Music/test.ogg") && !strcmp(title,"test.ogg"))) && cancelled==cancel);++fake.loads;
    if(fake.load_error) {strcpy(fake.status.message,"Track read failed; previous song retained");return false;}
    fake.status.loaded=true;fake.status.pcm_bytes=3u*1024u*1024u;fake.status.sample_rate=22050;return true;
}
void kui_music_set_config(bool enabled,unsigned volume) {assert(enabled);fake.volume=volume;}
void kui_music_resume(void) {++fake.resumes;fake.status.playing=fake.volume && !fake.audio_error;if(fake.audio_error) strcpy(fake.status.message,"Audio stream unavailable");}
void kui_music_status_copy(struct kui_music_status *out) {*out=fake.status;}
const char *kui_music_track_file(unsigned index) {
    assert(index<2u);
    return index?"neon-circuit-aica.wav":"menu-aica.wav";
}
unsigned kui_music_bundle_index(const char *name) {
    if(!strcasecmp(name,"menu-aica.wav") || !strcasecmp(name,"menu.ogg") || !strcasecmp(name,"menu.wav")) return 0;
    if(!strcasecmp(name,"neon-circuit.ogg") || !strcasecmp(name,"neon-circuit.wav")) return 1;
    return KUI_MUSIC_CUSTOM_INDEX;
}
bool kui_sd_connect(void) {assert(!fake.connected);fake.connected=true;++fake.connects;return true;}
void kui_sd_disconnect(void) {assert(fake.connected);fake.connected=false;++fake.disconnects;}
bool kui_mount(FATFS *fs,kui_log_fn log) {(void)fs;(void)log;assert(fake.connected);return true;}
FRESULT f_mount(FATFS *fs,const TCHAR *path,BYTE mode) {
    assert(!fs && !strcmp(path,"0:") && !mode);++fake.unmounts;return FR_OK;
}
FRESULT f_opendir(DIR *dir,const TCHAR *path) {
    (void)dir;assert((!strcmp(path,"0:/Music") || !strcasecmp(path,"0:/KUI/apps/music")) && fake.connected);
    fake.dirpos=0;return FR_OK;
}
FRESULT f_readdir(DIR *dir,FILINFO *info) {
    (void)dir;memset(info,0,sizeof(*info));unsigned at=fake.dirpos++;
    if(fake.folder==BUNDLES) {
        const char *names[]={"menu.wav","Zebra.wav","MENU-AICA.wav","menu.ogg","neon-circuit.OGG",
            "Neon-Circuit.wav","zoo","Alpha.ogg"};
        if(at<sizeof(names)/sizeof(names[0])) strcpy(info->fname,names[at]);
        if(at==6) info->fattrib=AM_DIR;
        return FR_OK;
    }
    if(fake.folder==OVERFLOW) {
        if(at<2083u) snprintf(info->fname,sizeof(info->fname),"a%04u.wav",2082u-at);
        return FR_OK;
    }
    if(fake.folder==LONG_NAMES) {
        if(!at) {memset(info->fname,'a',KUI_DEST_NAME_CAP);strcpy(info->fname+KUI_DEST_NAME_CAP,".wav");}
        if(at==1) strcpy(info->fname,"CON.wav");
        return FR_OK;
    }
    if(fake.folder==SINGLE) {if(!at) strcpy(info->fname,"only.ogg");return FR_OK;}
    if(at==0) {strcpy(info->fname,"Albums");info->fattrib=AM_DIR;}
    else if(at==1) strcpy(info->fname,"ignore.mp3");
    else if(at==2) {strcpy(info->fname,"hidden.wav");info->fattrib=AM_HID;}
    else if(at==13) strcpy(info->fname,"compressed.OGG");
    else if(at<13) snprintf(info->fname,sizeof(info->fname),"song%02u.%s",at-3u,at&1u?"WAV":"wav");
    return FR_OK;
}
FRESULT f_closedir(DIR *dir) {(void)dir;++fake.dircloses;return fake.dir_error?FR_DISK_ERR:FR_OK;}
/* The songs of a folder one after another, without a list. */
static void folder_order(void) {
    char at[KUI_DEST_NAME_CAP],next[KUI_DEST_NAME_CAP];unsigned songs;
    unsigned connects=fake.connects,closes=fake.dircloses,passes=0;
    fake.connected=true;fake.folder=NORMAL;
    /* By name: ten WAVs after the Ogg. Folders, an MP3 and a hidden file are
     * no songs. After the last one comes the first; back is the way back. */
    strcpy(at,"compressed.OGG");
    for(unsigned i=0;i<10u;i++) {
        char wanted[32];snprintf(wanted,sizeof(wanted),"song%02u.%s",i,i&1u?"wav":"WAV");
        assert(kui_music_folder_next("/Music",at,false,false,0,next,&songs,cancel) && songs==11u);
        assert(!strcasecmp(next,wanted));char before[KUI_DEST_NAME_CAP];
        assert(kui_music_folder_next("/Music",next,true,false,0,before,&songs,cancel) && !strcmp(before,at));
        strcpy(at,next);passes+=2;
    }
    assert(kui_music_folder_next("/Music",at,false,false,0,next,&songs,cancel) && !strcmp(next,"compressed.OGG"));
    assert(kui_music_folder_next("/Music",next,true,false,0,next,&songs,cancel) && !strcmp(next,at));
    /* A song that is gone still has a place. */
    assert(kui_music_folder_next("/Music","song03z.wav",false,false,0,next,&songs,cancel) && !strcasecmp(next,"song04.wav"));
    passes+=3;
    /* Shuffled: every song once in a round for any seed, and back again. */
    unsigned plain=0;
    for(uint32_t seed=1;seed<=20u;seed++) {
        char order[11][KUI_DEST_NAME_CAP];strcpy(order[0],"song05.wav");
        assert(kui_music_folder_next("/Music","song04.wav",false,false,0,order[0],&songs,cancel));
        for(unsigned i=1;i<=11u;i++) {
            assert(kui_music_folder_next("/Music",order[i-1u],false,true,seed,next,&songs,cancel));
            if(i==11u) {assert(!strcmp(next,order[0]));break;}
            for(unsigned j=0;j<i;j++) assert(strcmp(next,order[j]));
            strcpy(order[i],next);
            assert(kui_music_folder_next("/Music",next,true,true,seed,at,&songs,cancel) && !strcmp(at,order[i-1u]));
            if(!strcasecmp(order[1],"song06.wav")) ++plain;
        }
        passes+=22;
    }
    assert(plain<100u);
    /* K-UI's own songs in their folder are left out, not elsewhere. */
    fake.folder=BUNDLES;
    assert(kui_music_folder_next("/KUI/apps/music","Zebra.wav",false,false,0,next,&songs,cancel));
    assert(songs==2u && !strcmp(next,"Alpha.ogg"));
    assert(kui_music_folder_next("/Music","Zebra.wav",false,false,0,next,&songs,cancel) && songs==7u);
    /* One song: no other. Names the player cannot open do not count. */
    fake.folder=SINGLE;
    assert(kui_music_folder_next("/Music","only.ogg",false,true,5,next,&songs,cancel) && songs==1u && !next[0]);
    fake.folder=LONG_NAMES;
    assert(kui_music_folder_next("/Music","only.ogg",false,false,0,next,&songs,cancel) && !songs && !next[0]);
    /* Far more songs than a listing can hold. */
    fake.folder=OVERFLOW;
    assert(kui_music_folder_next("/Music","a2082.wav",false,false,0,next,&songs,cancel) && songs==2083u && !strcmp(next,"a0000.wav"));
    passes+=5;
    /* Stopped, or a read that did not end well: no answer. */
    fake.cancel_at=4;assert(!kui_music_folder_next("/Music","a0004.wav",false,false,0,next,&songs,cancel) && !next[0]);
    fake.cancel_at=0;fake.dir_error=true;
    assert(!kui_music_folder_next("/Music","a0004.wav",false,false,0,next,&songs,cancel) && !next[0]);
    fake.dir_error=false;passes+=2;
    assert(fake.connects==connects && fake.dircloses==closes+passes);fake.connected=false;
}
int main(void) {
    struct kui_app_status out;struct kui_music_player_page page;
    kui_music_player_run("/Music/test.wav",75,&out,log_line,cancel,progress);
    assert(out.complete && out.passed && !out.stopped && !out.errors && out.done==3u*1024u*1024u);
    assert(fake.loads==1 && fake.resumes==1 && fake.volume==75 && fake.status.playing);
    assert(!fake.connects && strstr(out.message,"Background song selected"));
    /* Return completed to the shell while music remains playing: navigation
     * no longer waits for EOF or requires a Stop action. */
    kui_music_player_run("/Music/test.ogg",30,&out,log_line,cancel,progress);
    assert(out.passed && fake.loads==2 && fake.volume==30);
    /* A song of the owner's own is followed by its folder, except with Repeat one. */
    fake.status.current_index=KUI_MUSIC_CUSTOM_INDEX;
    kui_music_player_run("/Music/test.ogg",30,&out,log_line,cancel,progress);
    assert(out.passed && strstr(out.message,"This folder's songs follow"));
    fake.status.mode=KUI_MUSIC_REPEAT;
    kui_music_player_run("/Music/test.ogg",30,&out,log_line,cancel,progress);
    assert(out.passed && strstr(out.message,"Background song selected"));
    fake.status.mode=fake.status.current_index=0;
    kui_music_player_run("/Music/test.ogg",0,&out,log_line,cancel,progress);
    assert(out.passed && !fake.status.playing && strstr(out.message,"volume"));
    fake.volume=75;fake.status.playing=true;
    fake.load_error=true;
    kui_music_player_run("/Music/test.wav",20,&out,log_line,cancel,progress);
    assert(out.complete && !out.passed && out.errors==1 && fake.status.playing && fake.volume==75);
    assert(strstr(out.message,"previous song retained"));
    fake.load_error=false;fake.audio_error=true;
    kui_music_player_run("/Music/test.wav",20,&out,log_line,cancel,progress);
    assert(out.complete && !out.passed && out.errors==1 && strstr(out.message,"Audio stream unavailable"));
    fake.audio_error=false;fake.status.playing=true;
    unsigned loads=fake.loads;fake.cancel=true;
    kui_music_player_run("/Music/test.wav",20,&out,log_line,cancel,progress);
    assert(out.stopped && !out.errors && fake.loads==loads && fake.status.playing);
    fake.cancel=false;
    kui_music_player_run("/Music/../bad.wav",10,&out,log_line,cancel,progress);assert(!out.passed && fake.loads==loads);
    kui_music_player_run("/Music/test.mp3",10,&out,log_line,cancel,progress);assert(!out.passed && fake.loads==loads);
    assert(kui_music_player_list("/Music",0,&page,log_line,cancel));
    assert(page.count==8 && page.has_more && page.entries[0].directory && !strcmp(page.entries[0].name,"Albums"));
    assert(!strcmp(page.entries[1].name,"compressed.OGG") && !page.entries[1].directory);
    assert(fake.disconnects==1 && fake.dircloses==1 && fake.status.playing);
    assert(kui_music_player_list("/Music",8,&page,log_line,cancel));
    assert(page.count==4 && !page.has_more && !strcmp(page.entries[0].name,"song06.WAV"));
    assert(kui_music_player_list("/Music/",0,&page,log_line,cancel));
    assert(page.count==8 && page.has_more && fake.connects==1 && fake.dircloses==1);
    unsigned connects=fake.connects;fake.cancel=true;
    assert(!kui_music_player_list("/Music",0,&page,log_line,cancel) && fake.connects==connects);
    fake.cancel=false;
    /* Refresh sees a changed card. Bundled aliases collapse only inside
     * the managed music folder, preserving independently named custom files. */
    fake.folder=BUNDLES;kui_music_player_forget_listing();
    assert(kui_music_player_list("/Music",0,&page,log_line,cancel));
    assert(fake.connects==connects+1 && page.count==8 && !page.has_more);
    assert(kui_music_player_list("/kUi/apps/music",0,&page,log_line,cancel));
    assert(page.count==5 && !page.has_more && page.entries[0].directory);
    assert(!strcmp(page.entries[1].name,"Alpha.ogg") && !strcmp(page.entries[2].name,"MENU-AICA.wav"));
    assert(!strcmp(page.entries[3].name,"neon-circuit.OGG") && !strcmp(page.entries[4].name,"Zebra.wav"));
    /* A partial or unclean directory read must never install an index. */
    fake.cancel_at=4;
    assert(!kui_music_player_list("/Music",0,&page,log_line,cancel) && !page.count && !fake.connected);
    fake.cancel_at=0;fake.dir_error=true;
    assert(!kui_music_player_list("/Music",0,&page,log_line,cancel) && !page.count && !fake.connected);
    fake.dir_error=false;fake.folder=LONG_NAMES;
    assert(kui_music_player_list("/Music",0,&page,log_line,cancel));
    assert(page.count==2 && page.entries[0].disabled && page.entries[1].disabled);
    assert(!strcmp(page.entries[0].name,"[Name too long]"));
    /* Even if a folder cannot fit the snapshot, every row stays accessible. */
    fake.folder=OVERFLOW;kui_music_player_forget_listing();
    assert(kui_music_player_list("/Music",0,&page,log_line,cancel));
    assert(page.has_more && !strcmp(page.entries[0].name,"a2082.wav") && strstr(page.message,"card order"));
    assert(kui_music_player_list("/Music",2080,&page,log_line,cancel));
    assert(page.count==3 && !page.has_more && !strcmp(page.entries[2].name,"a0000.wav"));
    kui_music_player_forget_listing();
    assert(fake.connects==fake.disconnects && fake.connects==fake.dircloses && fake.connects==fake.unmounts);
    folder_order();
    puts("PASS Music browser: sorted cached paging, bundled aliases, refresh, overflow, mute, cancellation and recovery");return 0;
}
