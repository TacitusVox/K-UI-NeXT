/* SPDX-License-Identifier: GPL-3.0-only */
#include "kui/music_player.h"
#include "kui/music.h"
#include "kui/wav.h"
#include "platform.h"
#include "storage_session.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

static bool cancelled(kui_cancel_fn cancel) {return cancel && cancel();}
static bool audio_name(const char *name) {
    size_t n=strlen(name);if(n<4 || name[n-4]!='.') return false;
    return ((name[n-3]=='w'||name[n-3]=='W') && (name[n-2]=='a'||name[n-2]=='A') &&
        (name[n-1]=='v'||name[n-1]=='V')) ||
        ((name[n-3]=='o'||name[n-3]=='O') && (name[n-2]=='g'||name[n-2]=='G') &&
        (name[n-1]=='g'||name[n-1]=='G'));
}
/* Pack names once and sort 16-bit references. Only the I/O worker owns this
 * snapshot. No filesystem object survives the directory read. */
#define DIRECTORY_BIT 0x8000u
static struct music_folder {
    char root[KUI_DEST_ROOT_CAP];
    uint16_t count,used;
    uint16_t entries[2048];
    char names[28u*1024u];
} *folder;
void kui_music_player_forget_listing(void) {
    free(folder);folder=NULL;
}
static const char *indexed_name(unsigned ref) {
    return folder->names+(ref&~DIRECTORY_BIT);
}
static int order_names(const void *left,const void *right) {
    unsigned a=*(const uint16_t *)left,b=*(const uint16_t *)right;
    if((a^b)&DIRECTORY_BIT) return (a&DIRECTORY_BIT)?-1:1;
    return strcasecmp(indexed_name(a),indexed_name(b));
}
static void append_row(struct kui_music_player_page *out,const char *name,bool directory) {
    if(out->count==KUI_MUSIC_PLAYER_ROWS) {out->has_more=true;return;}
    struct kui_music_player_entry *entry=&out->entries[out->count++];
    entry->directory=directory;
    if(!*name || strlen(name)>=sizeof(entry->name)) {
        strcpy(entry->name,"[Name too long]");entry->disabled=true;
    } else {
        strcpy(entry->name,name);
        char joined[KUI_DEST_ROOT_CAP];
        entry->disabled=!kui_destination_join(joined,out->root,entry->name);
    }
}
static void indexed_page(struct kui_music_player_page *out,unsigned offset) {
    out->count=0;out->has_more=false;
    for(unsigned i=offset;i<folder->count && !out->has_more;i++) {
        unsigned ref=folder->entries[i];
        append_row(out,indexed_name(ref),(ref&DIRECTORY_BIT)!=0);
    }
    snprintf(out->message,sizeof(out->message),"WAV / Ogg Vorbis / bundled ADPCM. Custom files up to 6 MiB.");
}
static void remember_row(struct kui_music_player_page *out,unsigned *skip,const char *name,bool directory) {
    /* Also collect the requested page in card order so even allocation
     * failure or index overflow never truncates a folder or needs a retry. */
    if(*skip) --*skip;
    else if(!out->has_more) append_row(out,name,directory);
    if(!folder) return;
    if(strlen(name)>=KUI_DEST_NAME_CAP) name="";
    size_t bytes=strlen(name)+1u;
    if(folder->count==sizeof(folder->entries)/sizeof(folder->entries[0]) ||
       bytes>sizeof(folder->names)-folder->used) {
        kui_music_player_forget_listing();return;
    }
    folder->entries[folder->count++]=folder->used|(directory?DIRECTORY_BIT:0u);
    memcpy(folder->names+folder->used,name,bytes);
    folder->used+=bytes;
}
/* The loader always prefers native ADPCM, then Ogg, then legacy PCM.
 * A manual-copy upgrade often leaves all three names on the card. */
static unsigned preference(unsigned index,const char *name) {
    if(!*name) return 0u;
    if(!strcasecmp(name,kui_music_track_file(index))) return 3u;
    return !strcasecmp(name+strlen(name)-4u,".ogg")?2u:1u;
}
bool kui_music_player_list(const char *root,unsigned offset,struct kui_music_player_page *out,
    kui_log_fn log,kui_cancel_fn cancel) {
    if(!out) return false;
    memset(out,0,sizeof(*out));
    if(!kui_destination_normalize(out->root,root) || offset>8192u) {
        snprintf(out->message,sizeof(out->message),"Invalid music folder/page");return false;
    }
    if(cancelled(cancel)) {snprintf(out->message,sizeof(out->message),"Browse stopped");return false;}
    if(folder && !strcmp(folder->root,out->root)) {indexed_page(out,offset);return true;}
    kui_music_player_forget_listing();
    struct kui_storage_session card={0};
    const char *error=kui_storage_session_open_media(&card,false);
    if(error) {snprintf(out->message,sizeof(out->message),"%s",error);return false;}
    FATFS fs;DIR dir;bool opened=false,ok=false;
    const char *problem="Cannot mount SD card";
    char path[KUI_DEST_ROOT_CAP+3];snprintf(path,sizeof(path),"0:%s",out->root);
    if(!kui_mount(&fs,log)) goto done;
    if(f_opendir(&dir,path)!=FR_OK) {problem="Cannot open music folder";goto done;}
    opened=true;
    folder=malloc(sizeof(*folder));
    if(folder) {
        strcpy(folder->root,out->root);
        folder->used=folder->count=0;
    }
    const bool bundled=!strcasecmp(out->root,"/KUI/apps/music");
    char preferred[KUI_MUSIC_CLASSIC][40]={{0}};
    unsigned skip=offset;
    for(;;) {
        if(cancelled(cancel)) {problem="Browse stopped";goto done;}
        FILINFO info;FRESULT r=f_readdir(&dir,&info);
        if(r!=FR_OK) {problem="Cannot read music folder";goto done;}
        if(!info.fname[0]) break;
        if(!strcmp(info.fname,".") || !strcmp(info.fname,"..") ||
           (info.fattrib&(AM_HID|AM_SYS))) continue;
        bool directory=(info.fattrib&AM_DIR)!=0;
        if(!directory && !audio_name(info.fname)) continue;
        if(bundled && !directory && strlen(info.fname)<sizeof(preferred[0])) {
            unsigned index=kui_music_bundle_index(info.fname);
            if(index<KUI_MUSIC_CLASSIC) {
                if(preference(index,info.fname)>preference(index,preferred[index]))
                    strcpy(preferred[index],info.fname);
                continue;
            }
        }
        remember_row(out,&skip,info.fname,directory);
        if(!folder && out->has_more) break;
    }
    for(unsigned i=0;i<KUI_MUSIC_CLASSIC;i++)
        if(*preferred[i]) remember_row(out,&skip,preferred[i],false);
    ok=true;
done:
    if(opened && f_closedir(&dir)!=FR_OK) {ok=false;problem="Cannot close music folder";}
    error=kui_storage_session_close(&card);
    if(error) {ok=false;problem=error;}
    if(ok && folder) {
        qsort(folder->entries,folder->count,sizeof(folder->entries[0]),order_names);
        indexed_page(out,offset);
    } else if(ok) {
        snprintf(out->message,sizeof(out->message),"Showing card order. Custom WAV / Ogg files up to 6 MiB.");
    } else {
        kui_music_player_forget_listing();
        snprintf(out->message,sizeof(out->message),"%s",problem);
        out->count=0;out->has_more=false;if(log) log("Music browser: %s",problem);
    }
    return ok;
}
/* A shuffle without a table: the order of a hash of the name and the seed.
 * One seed is one order, so every song comes once in a round and a step back
 * undoes a step on. */
static uint32_t shuffled(uint32_t seed,const char *name) {
    uint32_t h=seed^2166136261u;
    while(*name) h=(h^(uint8_t)*name++)*16777619u;
    h=(h^(h>>15))*0x85ebca6bu;h=(h^(h>>13))*0xc2b2ae35u;
    return h^(h>>16);
}
static int order_songs(const char *a,const char *b,bool shuffle,uint32_t seed) {
    if(shuffle) {
        uint32_t x=shuffled(seed,a),y=shuffled(seed,b);
        if(x!=y) return x<y?-1:1;
    }
    return strcasecmp(a,b);
}
bool kui_music_folder_next(const char *root,const char *name,bool back,bool shuffle,uint32_t seed,
    char out[KUI_DEST_NAME_CAP],unsigned *songs,kui_cancel_fn cancel) {
    /* The nearest name after this one, and the first of all for the last. */
    char after[KUI_DEST_NAME_CAP]="",first[KUI_DEST_NAME_CAP]="";
    char path[KUI_DEST_ROOT_CAP+3];snprintf(path,sizeof(path),"0:%s",root);
    const bool bundled=!strcasecmp(root,"/KUI/apps/music");
    DIR dir;bool ok=false;
    *songs=0;out[0]=0;
    if(f_opendir(&dir,path)!=FR_OK) return false;
    while(!cancelled(cancel)) {
        FILINFO info;char joined[KUI_DEST_ROOT_CAP];
        if(f_readdir(&dir,&info)!=FR_OK) break;
        if(!info.fname[0]) {ok=true;break;}
        if((info.fattrib&(AM_DIR|AM_HID|AM_SYS)) || !audio_name(info.fname) ||
           strlen(info.fname)>=KUI_DEST_NAME_CAP || !kui_destination_join(joined,root,info.fname) ||
           (bundled && kui_music_bundle_index(info.fname)<KUI_MUSIC_TRACKS)) continue;
        ++*songs;
        int side=order_songs(info.fname,name,shuffle,seed);
        if(!side) continue;
        char *best=(side<0)==back?after:first;
        int nearer=best[0]?order_songs(info.fname,best,shuffle,seed):0;
        if(!best[0] || (nearer<0)!=back) strcpy(best,info.fname);
    }
    if(f_closedir(&dir)!=FR_OK) ok=false;
    if(ok) strcpy(out,after[0]?after:first);
    return ok;
}
void kui_music_player_run(const char *path,unsigned volume,struct kui_app_status *out,
    kui_log_fn log,kui_cancel_fn cancel,kui_app_progress_fn progress) {
    if(!out) return;
    memset(out,0,sizeof(*out));
    char normalized[KUI_DEST_ROOT_CAP];
    bool ok=false;
    const char *problem="Invalid WAV/Ogg path";
    if(!kui_destination_normalize(normalized,path) || !audio_name(normalized)) goto done;
    const char *name=strrchr(normalized,'/');name=name?name+1:normalized;
    snprintf(out->lines[out->line_count++],KUI_APP_LINE_CAP,"%.79s",name);
    snprintf(out->message,sizeof(out->message),"Loading song into RAM; B cancels");
    if(progress) progress(out);
    if(cancelled(cancel)) {out->stopped=true;snprintf(out->message,sizeof(out->message),"Song load stopped; previous song retained");goto done;}
    /* This is a bounded preload, not a foreground streaming loop. The backend
     * keeps the prior cached song playing while the I/O worker reads the new
     * file, then closes/unmounts SD before atomically selecting the new PCM. */
    ok=kui_music_load_path(normalized,name,cancel);
    if(ok) {
        kui_music_set_config(true,volume);kui_music_resume();
        struct kui_music_status status;kui_music_status_copy(&status);
        out->done=out->total=status.pcm_bytes;
        if(!status.playing && volume) {
            ok=false;snprintf(out->message,sizeof(out->message),"%s",status.message);
            goto done;
        }
        snprintf(out->lines[out->line_count++],KUI_APP_LINE_CAP,"%u Hz | %s | cached in RAM",(unsigned)status.sample_rate,status.adpcm?"AICA ADPCM":status.compressed?"Ogg Vorbis":"PCM16");
        snprintf(out->lines[out->line_count++],KUI_APP_LINE_CAP,"Playback continues in other apps, including the ripper.");
        snprintf(out->lines[out->line_count++],KUI_APP_LINE_CAP,"Home Y changes volume/off. Triggers include your selected song.");
        problem=volume && status.current_index==KUI_MUSIC_CUSTOM_INDEX && status.mode!=KUI_MUSIC_REPEAT?
            "Playing. This folder's songs follow. START for Home.":volume?"Background song selected; continue browsing or press Start for Home":
            "Song selected. Use Home Y to raise the volume.";
    } else {
        struct kui_music_status status;kui_music_status_copy(&status);
        snprintf(out->message,sizeof(out->message),"%s",status.message);
        out->stopped=cancelled(cancel);
    }
done:
    out->complete=true;out->passed=ok;out->errors=ok||out->stopped?0u:1u;
    if(ok || !out->message[0]) snprintf(out->message,sizeof(out->message),"%s",problem);
    if(log) log("Music player: %s",out->message);
    if(progress) progress(out);
}
