#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The songs of the owner's folder play one after another.

Runs the actual main.c song helpers against the actual music.c, music_player.c
and Ogg/WAV code over simulated time: the audio service and one worker idle
pass every 32 ms, a card with a folder of small and large songs, and a ledger
of the RAM that songs hold. Reading the card takes simulated time, one second
per MiB, and the audio service runs meanwhile.
"""
import os
from pathlib import Path
import re
import shlex
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "src/dreamcast/main.c").read_text()


def function(name):
    match = re.search(r"static [^;{}]*\b" + re.escape(name) + r"\([^;{}]*\)\s*\{", SOURCE)
    if not match:
        return ""  # An older source without this helper still builds, and fails.
    depth, end = 1, SOURCE.index("{", match.end() - 1) + 1
    while depth:
        depth += (SOURCE[end] == "{") - (SOURCE[end] == "}")
        end += 1
    return SOURCE[match.start():end]


def block(start, after=""):
    i = SOURCE.index(start, SOURCE.index(after))
    end, depth = SOURCE.index("{", i) + 1, 1
    while depth:
        depth += (SOURCE[end] == "{") - (SOURCE[end] == "}")
        end += 1
    return SOURCE[i:end]


STATE = "\n".join(re.findall(
    r"^(?:static int music_requested=-1;|static unsigned music_request_generation[^;]*;|static unsigned music_cache_attempted;"
    r"|static uint64_t music_retry_at;|#define MUSIC_\w*TRIES .*|#define MUSIC_FOLDER_END_MS .*)$", SOURCE, re.M))
FOLDER = re.search(r"^static struct \{\n    char root\[KUI_DEST_ROOT_CAP\],name.*?^\} music_folder;$", SOURCE, re.M | re.S)
FOLDER = FOLDER.group(0) if FOLDER else r'''static struct {char root[128],name[128],next[128];int step;bool known;} music_folder;
static bool music_folder_on(void) {return false;}
static bool music_folder_waiting(void) {return false;}
static void music_folder_begin(void) {}'''
PRELUDE = r'''
#include "kui/music.h"
#include "kui/music_player.h"
#include "kui/music_ogg.h"
#include "kui/games_storage.h"
#include "kui/system_settings.h"
#include "platform.h"
#include <dc/sound/stream.h>
#include <dc/sound/sound.h>
#include <kos/timer.h>
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint64_t now_ms;
uint64_t timer_ms_gettime64(void) {return now_ms;}
static snd_stream_callback_t callback;static bool streaming;static int half;static uint64_t refill;
int snd_stream_init_ex(int channels,size_t bytes) {(void)channels;(void)bytes;return 0;}
void snd_stream_shutdown(void) {}
uint32_t snd_mem_available(void) {return 2097152u;}
snd_stream_hnd_t snd_stream_alloc(snd_stream_callback_t cb,int bytes) {(void)bytes;callback=cb;return 0;}
void snd_stream_destroy(snd_stream_hnd_t h) {(void)h;streaming=false;}
void snd_stream_queue_enable(snd_stream_hnd_t h) {(void)h;}
void snd_stream_queue_disable(snd_stream_hnd_t h) {(void)h;}
void snd_stream_queue_go(snd_stream_hnd_t h) {(void)h;streaming=true;refill=now_ms+700u;}
void snd_stream_volume(snd_stream_hnd_t h,int level) {(void)h;(void)level;}
void snd_stream_start(snd_stream_hnd_t h,uint32_t rate,int stereo) {
    (void)h;(void)rate;int got;half=stereo?65536:32768;callback(0,half,&got);callback(0,half,&got);
}
void snd_stream_start_adpcm(snd_stream_hnd_t h,uint32_t rate,int stereo) {
    (void)h;(void)rate;(void)stereo;int got;half=14336;callback(0,half,&got);callback(0,half,&got);
}
int snd_stream_poll(snd_stream_hnd_t h) {
    (void)h;while(streaming && now_ms>=refill) {int got=0;if(!callback(0,half,&got)) return -3;refill+=700u;}
    return 0;
}
#include "fixtures/music_vorbis.h"
/* The card. A WAV is silence: PCM16 mono, 22,050 Hz. */
struct file {const char *name;size_t size;bool ogg,damaged,broken,gone,folder;};
static struct file *card_files;static unsigned card_count;
static struct {unsigned sessions,open,folders,opens,at;bool out,fail_dir;const struct file *file;size_t pos;} card;
static void put(uint8_t *p,uint32_t n,unsigned bytes) {while(bytes--) {*p++=(uint8_t)n;n>>=8;}}
FRESULT f_opendir(DIR *dir,const TCHAR *path) {
    (void)dir;assert(card.open && !strcmp(path,"0:/Music/Mix"));++card.folders;card.at=0;
    return card.out || card.fail_dir?FR_DISK_ERR:FR_OK;
}
FRESULT f_readdir(DIR *dir,FILINFO *info) {
    (void)dir;memset(info,0,sizeof(*info));
    while(card.at<card_count && card_files[card.at].gone) ++card.at;
    if(card.at<card_count) {
        info->fsize=card_files[card.at].size;info->fattrib=card_files[card.at].folder?AM_DIR:0;
        strcpy(info->fname,card_files[card.at++].name);
    }
    return FR_OK;
}
FRESULT f_closedir(DIR *dir) {(void)dir;return FR_OK;}
FRESULT f_open(FIL *file,const TCHAR *path,BYTE mode) {
    (void)mode;assert(card.open);++card.opens;memset(file,0,sizeof(*file));
    if(!strncmp(path,"0:/KUI/apps/music/",18)) return FR_NO_FILE;
    assert(!strncmp(path,"0:/Music/Mix/",13));
    if(card.out) return FR_DISK_ERR;
    for(unsigned i=0;i<card_count;i++) if(!strcmp(card_files[i].name,path+13)) {
        if(card_files[i].gone) break;
        card.file=&card_files[i];card.pos=0;file->obj.objsize=card_files[i].size;return FR_OK;
    }
    return FR_NO_FILE;
}
static void (*during_read)(void);
static void note(void);
static void tick(void) {now_ms+=32u;kui_music_service();note();}
FRESULT f_read(FIL *file,void *out,UINT bytes,UINT *got) {
    (void)file;*got=0;assert(card.pos+bytes<=card.file->size);
    if(during_read) during_read();
    tick();   /* 32 KiB in 32 ms */
    if(card.out || card.file->broken) return FR_DISK_ERR;
    uint8_t header[44]={0};size_t pcm=card.file->size-44u;
    memcpy(header,"RIFF",4);put(header+4,(uint32_t)pcm+36u,4);memcpy(header+8,"WAVEfmt ",8);put(header+16,16,4);
    put(header+20,card.file->damaged?3:1,2);put(header+22,1,2);put(header+24,22050,4);put(header+28,44100,4);
    put(header+32,2,2);put(header+34,16,2);memcpy(header+36,"data",4);put(header+40,(uint32_t)pcm,4);
    for(UINT i=0;i<bytes;i++,card.pos++)
        ((uint8_t *)out)[i]=card.file->ogg?ogg_mono[card.pos]:card.pos<44u?header[card.pos]:0;
    *got=bytes;return FR_OK;
}
/* Only a bundled song's cancelled read continues from its bytes; this card has none. */
FRESULT f_lseek(FIL *file,FSIZE_t at) {(void)file;(void)at;assert(!"a song of the owner's folder is read from its start");return FR_INT_ERR;}
FRESULT f_close(FIL *file) {(void)file;return FR_OK;}
bool kui_sd_connect(void) {return false;}   /* Only the shared session is used here. */
void kui_sd_disconnect(void) {}
bool kui_mount(FATFS *fs,kui_log_fn log) {(void)fs;(void)log;return true;}
FRESULT f_mount(FATFS *fs,const TCHAR *path,BYTE opt) {(void)fs;(void)path;(void)opt;return FR_OK;}
static unsigned kept,given_up;
enum kui_games_storage_result kui_games_storage_open(kui_log_fn log) {
    (void)log;assert(!card.open);++card.sessions;if(card.out) return KUI_GAMES_STORAGE_NO_CARD;
    card.open=1;return KUI_GAMES_STORAGE_OK;
}
bool kui_games_storage_done(bool keep) {if(card.open) {++*(keep?&kept:&given_up);} card.open=0;return true;}
bool kui_games_storage_active(void) {return false;}
bool kui_games_storage_release(void) {return true;}
/* RAM that songs hold: every block over 256 KiB, a decoder's or a file's. */
static size_t held,peak;static unsigned ram_fails;
void *__real_malloc(size_t bytes);void __real_free(void *p);
void *__wrap_malloc(size_t bytes);void __wrap_free(void *p);
static struct {void *p;size_t bytes;} blocks[8];
void *__wrap_malloc(size_t bytes) {
    if(bytes>262144u && ram_fails) {--ram_fails;return NULL;}
    void *p=__real_malloc(bytes);
    if(bytes>262144u) {
        unsigned i=0;while(blocks[i].p) {++i;assert(i<8);}
        blocks[i].p=p;blocks[i].bytes=bytes;held+=bytes;if(held>peak) peak=held;
    }
    return p;
}
void __wrap_free(void *p) {
    for(unsigned i=0;p && i<8;i++) if(blocks[i].p==p) {held-=blocks[i].bytes;blocks[i].p=NULL;}
    __real_free(p);
}
/* The parts of main.c around the helpers. */
static int lock,locked;
static void mutex_lock(int *m) {assert(m==&lock && !locked);locked=1;}
static void mutex_unlock(int *m) {assert(m==&lock && locked);locked=0;}
static bool busy,video_preview,cancel_requested;static unsigned pending;
static struct kui_music_status music_snapshot;
static struct kui_app_status player_status;
static char music_path_pending[256];
#define kui_sd_set_params(mode,crc) ((void)0)
void kui_log(const char *format,...) {(void)format;}
bool kui_cd_audio_owns_drive(void) {return false;}
void kui_cd_audio_set_volume(unsigned level) {(void)level;}
'''
TESTS = r'''
static struct kui_music_status state(void) {struct kui_music_status s;kui_music_status_copy(&s);return s;}
static char played[4096];static uint64_t silent;static bool idle=true;
static void note(void) {
    static char title[40];struct kui_music_status s=state();
    if(!played[0]) title[0]=0;
    if(!s.playing) ++silent;
    if(s.playing && strcmp(title,s.title)) {
        snprintf(title,sizeof(title),"%s",s.title);
        size_t at=strlen(played);if(at<4000u) snprintf(played+at,sizeof(played)-at,"%.*s ",(int)strcspn(s.title,"."),s.title);
    }
}
static void run(unsigned seconds) {
    for(uint64_t end=now_ms+seconds*1000u;now_ms<end;) {
        tick();if(idle && !busy) music_idle_work();
        assert(!card.open && !locked);
    }
}
/* Job 24: the song is read through the player's own session, then the actual
 * lines of the worker publish its result. */
static void play(const char *name) {
    bool unplayable;struct kui_app_status result={.passed=true};
    snprintf(music_path_pending,sizeof(music_path_pending),"/Music/Mix/%s",name);
    card.open=1;assert(kui_music_load_alone(music_path_pending,name,NULL,&unplayable));card.open=0;
    mutex_lock(&lock);
    ''' + block("if(result.passed)", "if(files_music) files_song_result(&result);") + r'''
    mutex_unlock(&lock);
    if(result.passed) music_folder_begin();
    publish_music();note();silent=0;
}
static void setup(struct file *files,unsigned count,unsigned mode) {
    memset(&card,0,sizeof(card));card_files=files;card_count=count;kept=given_up=0;
    now_ms=5000;silent=0;played[0]=0;busy=false;idle=true;pending=0;during_read=NULL;ram_fails=0;
    music_requested=-1;music_cache_attempted=0;memset(&player_status,0,sizeof(player_status));
    kui_music_init(kui_log);kui_music_set_playlist(KUI_MUSIC_NEXT,mode);kui_music_set_config(true,30);
    assert(!held);peak=0;
}
static unsigned failures;
static void check(bool ok,const char *what) {
    if(!ok) {printf("FAIL %s: played '%s' silent=%lu ms sessions=%u message '%s'\n",what,played,
        (unsigned long)silent*32u,card.sessions,player_status.message);++failures;}
}
static bool heard(const char *songs) {return !strcmp(played,songs);}
#define MIB 1048576u
#define COUNT(a) (sizeof(a)/sizeof((a)[0]))
#define ARENA (KUI_OGG_WORKSPACE_BYTES+15u)
static void ui_stop(void) {
    mutex_lock(&lock);music_requested=-1;++music_request_generation;mutex_unlock(&lock);kui_music_pause();
    during_read=NULL;
}
static void ui_next(void) {during_read=NULL;music_step(1);}
static void ui_job(void) {pending=5;during_read=NULL;}
int main(void) {
    /* 1 MiB of these WAVs lasts 23.8 seconds and is read in one. */
    struct file mix[]={{.name="3.wav",.size=2*MIB},{.name="Live",.folder=true},{.name="1.wav",.size=6*MIB},
        {.name="2.wav",.size=6*MIB},{.name="cover.jpg",.size=1000}};
    setup(mix,COUNT(mix),KUI_MUSIC_SEQUENCE);play("2.wav");run(144+50+146+20);
    /* 2, 6 and 6 MiB were read. */
    check(heard("2 3 1 2 "),"in order, from the chosen song, round to the first");
    check(peak==6*MIB,"never two songs in RAM");
    check(silent*32u>=14000u && silent*32u<=14400u,"quiet only while a song is read");
    check(card.sessions==4 && kept==4 && card.folders==4,"one card session and one read of the folder for each song");
    check(music_folder_on() && !strcmp(music_folder.next,"3.wav"),"the next song is known");
    /* The gain and the settings stay; a level of the volume does not matter. */
    struct kui_system_settings off={.music_enabled=false},on={.music_enabled=true,.music_volume=50};
    configure_music(off,false,true);check(!state().playing,"off");run(5);
    configure_music(on,false,true);run(1);check(state().playing && music_folder_on(),"volume through Off keeps the folder");
    played[0]=0;run(160);check(heard("2 3 "),"and the folder goes on");
    /* Repeat one: the song alone, as before. Switched while it plays. */
    setup(mix,COUNT(mix),KUI_MUSIC_REPEAT);play("3.wav");run(200);
    check(heard("3 ") && !silent && card.sessions==1,"Repeat one repeats the song");
    kui_music_set_playlist(KUI_MUSIC_NEXT,KUI_MUSIC_SEQUENCE);run(60);check(heard("3 1 "),"the folder follows when Repeat one ends");
    /* Shuffled: each song once in a round. */
    struct file many[12];static char names[12][8];
    for(unsigned i=0;i<12;i++) {snprintf(names[i],8,"%c.wav",'a'+(char)i);many[i]=(struct file){.name=names[i],.size=100000};}
    unsigned sorted=0;
    for(unsigned round=0;round<6;round++) {
        setup(many,12,KUI_MUSIC_SHUFFLE);now_ms+=round*977u;play("d.wav");
        for(unsigned i=0;i<120u && strlen(played)<48;i++) run(1);
        unsigned seen=0;for(unsigned i=0;i<12 && played[i*2];i++) seen|=1u<<(played[i*2]-'a');
        check(seen==0xfffu && !strncmp(played,played+24,24),"every song once in a shuffled round");
        sorted+=!strncmp(played,"d e f g h ",10);
    }
    check(!sorted,"a shuffled round is not in order");
    /* One song: nothing is freed or read again, the folder is looked at once
     * a round, and a song that is added joins. */
    struct file one[]={{.name="only.ogg",.size=sizeof(ogg_mono),.ogg=true},{.name="then.wav",.size=MIB,.gone=true}};
    setup(one,2,KUI_MUSIC_SEQUENCE);play("only.ogg");size_t before=held;unsigned opens=card.opens;run(20);
    check(heard("only ") && !silent && held==before && card.opens==opens,"a folder with one song repeats it");
    check(state().loops && card.folders<=state().loops+1u,"one look at the folder a round");
    one[1].gone=false;run(15);check(heard("only then ") || heard("only then only "),"a song added later joins");
    /* An Ogg after an Ogg: one file and one decoder. */
    struct file oggs[]={{.name="a.ogg",.size=sizeof(ogg_mono),.ogg=true},{.name="b.ogg",.size=sizeof(ogg_mono),.ogg=true}};
    setup(oggs,2,KUI_MUSIC_SEQUENCE);play("a.ogg");run(20);
    check(strstr(played,"a b a b ") && peak==ARENA,"Ogg after Ogg");
    /* A song that cannot be played: a message, the next one plays. */
    struct file bad[]={{.name="1.wav",.size=MIB},{.name="2.wav",.size=7*MIB},{.name="3.wav",.size=MIB,.damaged=true},
        {.name="4.wav",.size=30},{.name="5.wav",.size=MIB}};
    setup(bad,5,KUI_MUSIC_SEQUENCE);play("1.wav");run(24);bad[4].gone=false;run(40);
    check(heard("1 5 1 "),"songs that cannot be played are passed over");
    setup(bad,3,KUI_MUSIC_SEQUENCE);play("1.wav");run(25);
    check(!strcmp(player_status.message,"Unsupported WAV. Skipped 3.wav") && player_status.complete && !player_status.passed,"the reason is said");
    /* The next song is deleted, or all of them. */
    setup(mix,COUNT(mix),KUI_MUSIC_SEQUENCE);play("3.wav");run(5);mix[2].gone=true;run(50);
    check(heard("3 2 "),"a deleted song");
    mix[3].gone=mix[0].gone=true;run(600);
    check(heard("3 2 ") && state().playing,"a folder that was emptied: the song in RAM goes on");
    mix[0].gone=mix[2].gone=mix[3].gone=false;
    /* No song can be played any more: it ends, and does not spin. */
    struct file none[]={{.name="1.wav",.size=MIB},{.name="2.wav",.size=MIB,.damaged=true},{.name="3.wav",.size=MIB,.damaged=true}};
    setup(none,3,KUI_MUSIC_SEQUENCE);play("1.wav");none[0].damaged=true;run(600);
    check(!state().playing && !music_folder_on() && card.opens==4 && !held,"a folder with nothing to play ends");
    check(strstr(player_status.message,"No other song")!=NULL && state().problem,"and says so");
    /* The worker is busy as the song ends: it plays again to its end. */
    setup(mix,COUNT(mix),KUI_MUSIC_SEQUENCE);play("3.wav");run(20);idle=false;run(40);idle=true;run(20);
    check(heard("3 ") && !silent,"no change in the middle of a song");
    run(30);check(heard("3 1 "),"the change comes at the next end");
    /* A job takes the card during the read: the read starts again after it. */
    setup(mix,COUNT(mix),KUI_MUSIC_SEQUENCE);play("3.wav");run(5);during_read=ui_job;run(45);
    check(pending==5 && !state().loaded && heard("3 ") && given_up==0,"a job goes first");
    check(music_folder_waiting(),"and the song is still wanted");
    configure_music(on,true,false);check(music_requested<0,"a volume key does not start K-UI's songs instead");
    pending=0;run(8);check(heard("3 1 "),"then the song is read");
    /* Stop during the read, and any other choice, ends the folder. */
    setup(mix,COUNT(mix),KUI_MUSIC_SEQUENCE);play("3.wav");run(5);during_read=ui_stop;run(100);
    check(!state().playing && !music_folder_on() && heard("3 "),"Stop during the read");
    setup(mix,COUNT(mix),KUI_MUSIC_SEQUENCE);play("3.wav");run(5);ui_stop();run(100);
    check(!state().playing && state().loaded && card.sessions==1,"Stop");
    kui_music_resume();run(100);check(heard("3 ") && state().playing,"the stopped song alone");
    /* Card out: the song in RAM plays on, one try at each end, and the folder
     * continues once the card is back. */
    setup(mix,COUNT(mix),KUI_MUSIC_SEQUENCE);play("3.wav");run(5);card.out=true;unsigned sessions=card.sessions;run(1000);
    check(heard("3 ") && !silent && card.sessions-sessions>=20 && card.sessions-sessions<=24,"card out");
    card.out=false;run(110);check(!strncmp(played,"3 1 ",4) || !strncmp(played,"3 2 ",4),"card back");
    /* A song whose bytes cannot be read: three tries, then the next one. */
    struct file broken[]={{.name="1.wav",.size=MIB},{.name="2.wav",.size=MIB,.broken=true},{.name="3.wav",.size=MIB}};
    setup(broken,3,KUI_MUSIC_SEQUENCE);play("1.wav");run(24);
    opens=card.opens;run(18);check(!state().loaded && card.opens==opens+1u,"a pause between the tries");
    run(8);check(heard("1 3 ") && given_up==3,"an unreadable song is passed over");
    broken[2].broken=broken[0].broken=true;run(600);
    check(!state().playing && !music_folder_on() && state().problem,"every read fails: it ends");
    /* RAM short for the next song: the same rule. */
    setup(mix,COUNT(mix),KUI_MUSIC_SEQUENCE);play("3.wav");ram_fails=3;run(80);
    check(heard("3 2 "),"no RAM for one song");
    /* L and R step in the folder, from the newest press, and round its ends. */
    struct file five[]={{.name="1.wav",.size=MIB},{.name="2.wav",.size=MIB},{.name="3.wav",.size=MIB},{.name="4.wav",.size=MIB},
        {.name="5.wav",.size=MIB}};
    setup(five,5,KUI_MUSIC_SEQUENCE);play("2.wav");run(1);
    music_step(1);check(music_folder_waiting() && music_requested<0 && state().playing,"R waits for the worker, the song plays on");
    run(2);check(heard("2 3 ") && !music_folder_waiting(),"R");
    music_step(-1);music_step(-1);run(2);check(heard("2 3 1 "),"L twice");
    music_step(-1);run(2);check(heard("2 3 1 5 "),"L from the first song");
    music_step(1);music_step(-1);run(5);check(heard("2 3 1 5 "),"R and L cancel out");
    music_step(1);during_read=ui_next;run(3);check(heard("2 3 1 5 2 "),"R again during the read");
    run(26);check(heard("2 3 1 5 2 3 "),"and the folder goes on from there");
    five[1].damaged=true;music_step(-1);run(3);check(heard("2 3 1 5 2 3 1 "),"L passes over a bad song backwards");
    busy=true;music_step(1);run(60);check(heard("2 3 1 5 2 3 1 ") && music_folder.step==1,"during a rip the press waits");
    busy=false;run(4);check(heard("2 3 1 5 2 3 1 3 "),"and is done after it");
    kui_music_pause();publish_music();music_step(1);run(2);check(heard("2 3 1 5 2 3 1 3 4 ") && state().playing,"R plays a stopped folder on");
    kui_music_set_playlist(KUI_MUSIC_NEXT,KUI_MUSIC_REPEAT);publish_music();music_step(1);run(60);
    check(heard("2 3 1 5 2 3 1 3 4 5 "),"with Repeat one, R still steps");
    /* After Stop, and with only one song, L and R are K-UI's own again. */
    ui_stop();publish_music();music_step(1);check(music_requested>=0 && music_requested<(int)KUI_MUSIC_TRACKS,"after Stop");
    setup(one,1,KUI_MUSIC_SEQUENCE);play("only.ogg");run(2);music_step(1);
    check(music_requested>=0 && !music_folder_on(),"a folder with one song");
    kui_music_shutdown();assert(!held);
    if(failures) {printf("%u checks failed\n",failures);return 1;}
    puts("PASS folder music: in order, shuffled and repeat one, one song in RAM, one card session a song, bad, deleted and added songs, busy worker, Stop, card out, unreadable songs, short RAM, L and R");
    return 0;
}
'''
NAMES = ("music_folder_on music_folder_waiting music_snapshot_store publish_music publish_music_if_ready music_preload_cancelled "
         "music_retry_waiting music_read_failed next_after_missing music_cache music_folder_begin music_folder_look "
         "music_folder_cancelled music_folder_load music_folder_failed music_folder_work music_idle_work configure_music music_step").split()

with tempfile.TemporaryDirectory(prefix="kui-music-folder-") as work:
    source = Path(work) / "music_folder.c"
    source.write_text(PRELUDE + STATE + "\n" + FOLDER + "\n" + "\n".join(function(name) for name in NAMES) + TESTS)
    binary = Path(work) / "music_folder"
    subprocess.run([*shlex.split(os.environ.get("CC", "cc")), "-std=c11", "-O1", "-g",
                    "-Wall", "-Wextra", "-Werror", "-Wpedantic", "-Wno-unused-function", "-fsanitize=address,undefined",
                    "-fno-omit-frame-pointer", "-I" + str(ROOT / "include"),
                    "-I" + str(ROOT / ".deps/fatfs/source"), "-I" + str(ROOT / "tests/stubs"),
                    "-I" + str(ROOT / "tests"), "-I" + str(ROOT / "src/dreamcast"),
                    "-I" + str(ROOT / "firmware/kui-wifi/components/kwlink/include"),
                    str(source), *(str(ROOT / p) for p in ("src/apps/music.c", "src/apps/music_player.c", "src/core/data.c",
                                                          "src/core/destination.c", "src/apps/wav.c", "src/apps/music_ogg.c")),
                    "-Wl,--wrap=malloc,--wrap=free", "-lm", "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True,
                   env=dict(os.environ, ASAN_OPTIONS="detect_leaks=0", UBSAN_OPTIONS="halt_on_error=1"))
