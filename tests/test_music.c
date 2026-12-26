/* SPDX-License-Identifier: GPL-3.0-only */
#include "kui/music.h"
#include "kui/wav.h"
#include "kui/music_ogg.h"
#include "fixtures/music_vorbis.h"
#include "platform.h"
#if KUI_SCI2_STORAGE_GUI
#include "storage_session.h"
#include <kos/sem.h>
#endif
#include <dc/sound/stream.h>
#include <kos/timer.h>
#include <dc/sound/sound.h>
#ifdef KUI_ON_CONSOLE
#include <kos/thread.h>
#endif
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
/* The player's one shared decoder allocation, including alignment slack. */
#define ARENA_BYTES (KUI_OGG_WORKSPACE_BYTES+15u)
/* A 1.5 card holds PCM WAVs for the first five songs only. */
#define LEGACY_TRACKS (KUI_MUSIC_CLASSIC-1u)
#define HARBOR (KUI_MUSIC_CLASSIC-1u)
#define ALL_CLASSIC ((1u<<KUI_MUSIC_CLASSIC)-1u)
#define ALL_BUNDLED ((1u<<KUI_MUSIC_TRACKS)-1u)
#ifdef KUI_MUSIC_ALLOC_TEST
/* The linker wraps the real allocation calls in the player. This independent
 * ledger catches retained allocations even if status accounting is wrong. */
static struct {
    struct {void *pointer;size_t bytes;} live[KUI_MUSIC_TRACKS+5];
    void *scratch;
    size_t scratch_bytes;
    size_t bytes,peak,high; /* high: peak since a test last cleared it. */
    unsigned allocations,frees;
    unsigned fail_at; /* 1 fails the next allocation, 2 the one after, ... */
} heap;
void *__real_malloc(size_t bytes);
void __real_free(void *pointer);
void *__wrap_malloc(size_t bytes) {
    if(heap.fail_at && !--heap.fail_at) return NULL;
    void *pointer=__real_malloc(bytes);
    if(!pointer) return NULL;
    /* Only the PCM callback fixture requests these two aligned allocations.
     * Account for it separately from the staging-inclusive file budget. */
    if(bytes==65536u+31u || bytes==131072u+31u) {
        assert(!heap.scratch);
        heap.scratch=pointer;
        heap.scratch_bytes=bytes;
        return pointer;
    }
    unsigned i=0;while(i<KUI_MUSIC_TRACKS+5 && heap.live[i].pointer) ++i;assert(i<KUI_MUSIC_TRACKS+5);
    heap.live[i].pointer=pointer;heap.live[i].bytes=bytes;
    heap.bytes+=bytes;++heap.allocations;if(heap.bytes>heap.peak) heap.peak=heap.bytes;
    if(heap.bytes>heap.high) heap.high=heap.bytes;
    assert(heap.bytes<=KUI_MUSIC_CACHE_MAX);return pointer;
}
void __wrap_free(void *pointer) {
    if(!pointer) return;
    if(pointer==heap.scratch) {
        heap.scratch=NULL;
        heap.scratch_bytes=0;
        __real_free(pointer);
        return;
    }
    unsigned i=0;while(i<KUI_MUSIC_TRACKS+5 && heap.live[i].pointer!=pointer) ++i;assert(i<KUI_MUSIC_TRACKS+5);
    assert(heap.bytes>=heap.live[i].bytes);heap.bytes-=heap.live[i].bytes;++heap.frees;
    memset(&heap.live[i],0,sizeof(heap.live[i]));__real_free(pointer);
}
#endif
static struct {
    uint8_t header[44];const uint8_t *ogg_file;size_t size,pos;
    /* Allow any mix of ADPCM, previous Ogg and original PCM tracks. */
    bool bundled_adpcm,bundled_ogg,bundled_wav;
    const uint8_t *open_ogg,*open_adpcm;size_t open_size;
    unsigned connects,disconnects,opens,reads,closes,unmounts,init,shutdown,alloc,destroy,polls,starts;
    bool cancel,missing,short_read,close_error,unmount_error,init_error,alloc_error,poll_error,queued,active;
    unsigned cancel_after_reads,volume,seeks;size_t advertised_size;
    bool adpcm,stereo;
    /* KOS's one command-queue lock (snd_iface.c queue_proc_mutex). A queued
     * start keeps it until snd_stream_queue_go; snd_stream_volume takes it for
     * a two-channel stream. It is not recursive: taking it twice on one thread
     * is an assertion in the KOS this project builds. */
    bool queue_lock;
    unsigned init_channels;
    snd_stream_callback_t callback;
    struct {
        snd_stream_callback_t callback;
        bool queued, active, fail, low_spu_ram;
        unsigned volume, pos;
        int16_t data[16384];
    } preview;
    void *previous;uint8_t previous_copy[131072];size_t previous_size;
    unsigned log_lines;char last_log[256];
#ifdef KUI_ON_CONSOLE
    bool ui_snapshot_during_poll;unsigned skipped_ui_snapshots;
#endif
} fake;
#define ADPCM_HEADER 58u
static struct {uint8_t *file;size_t size;} tracks[KUI_MUSIC_TRACKS];
static uint64_t fake_time;
uint64_t timer_ms_gettime64(void) {return fake_time;}
static struct {
    unsigned next,follow;
    uint64_t start_ms,halves;
    const uint8_t *payload;
    size_t frames,position,wraps;
    int step,sample;
} oracle;
/* Feed the actual distribution recordings through the FatFs stubs. */
static void prepare_adpcm(void) {
    static uint8_t data[KUI_MUSIC_TRACKS*KUI_MUSIC_FILE_MAX];
    size_t used=0;
    for(unsigned i=0;i<KUI_MUSIC_TRACKS;i++) {
        char path[96];snprintf(path,sizeof(path),"resources/music/%s",kui_music_track_file(i));
        FILE *f=fopen(path,"rb");assert(f);
        tracks[i].file=data+used;
        tracks[i].size=fread(tracks[i].file,1,sizeof(data)-used,f);
        assert(feof(f) && tracks[i].size>ADPCM_HEADER && !fclose(f));
        used+=tracks[i].size;
    }
    fake.bundled_adpcm=true;
    oracle.next=0;
}
#ifdef KUI_ON_CONSOLE
static kthread_t fake_thread;
static bool thread_live,thread_fail;
kthread_t *thd_create_ex(const kthread_attr_t *attrs,void *(*routine)(void *),void *param) {
    assert(!thread_live && attrs->stack_size==32768 && !strcmp(attrs->label,"kui-audio") && routine && !param);
    if(thread_fail) return NULL;
    thread_live=true;return &fake_thread;
}
int thd_join(kthread_t *thread,void **result) {assert(thread==&fake_thread && thread_live && !result);thread_live=false;return 0;}
void thd_sleep(unsigned ms) {assert(ms==32);}
#endif
static void put16(uint8_t *p,unsigned n) {p[0]=(uint8_t)n;p[1]=(uint8_t)(n>>8);}
static void put32(uint8_t *p,uint32_t n) {for(unsigned i=0;i<4;i++) p[i]=(uint8_t)(n>>(8*i));}
static void source(unsigned channels,size_t pcm) {
    fake.ogg_file=NULL;fake.size=pcm+44u;fake.pos=0;memset(fake.header,0,sizeof(fake.header));
    memcpy(fake.header,"RIFF",4);put32(fake.header+4,(uint32_t)fake.size-8);memcpy(fake.header+8,"WAVEfmt ",8);
    put32(fake.header+16,16);put16(fake.header+20,1);put16(fake.header+22,channels);put32(fake.header+24,22050);
    put32(fake.header+28,22050*2*channels);put16(fake.header+32,2*channels);put16(fake.header+34,16);
    memcpy(fake.header+36,"data",4);put32(fake.header+40,(uint32_t)pcm);
}
static void reset(unsigned channels) {
#ifdef KUI_MUSIC_ALLOC_TEST
    assert(!heap.scratch && !heap.bytes && heap.allocations==heap.frees);
    memset(&heap,0,sizeof(heap));
#endif
    /* Default to a 1.5 card to exercise both missing-file fallbacks. */
    memset(&fake,0,sizeof(fake));fake.bundled_wav=true;source(channels,70000u);
}
static struct kui_music_status state(void) {struct kui_music_status out;kui_music_status_copy(&out);return out;}
#if defined(KUI_ON_CONSOLE) && defined(KUI_MUSIC_ALLOC_TEST)
static bool interleave_resume,inside_unlock_hook;
static unsigned resume_interleavings;
void kui_music_test_unlock_hook(void) {
    if(!interleave_resume || inside_unlock_hook) return;
    inside_unlock_hook=true;++resume_interleavings;
    /* Model a control thread resuming at every possible mutex-release boundary.
     * The public resume locks again; guard only this deterministic test hook. */
    kui_music_resume();
    inside_unlock_hook=false;
}
#endif
static void allocations_match(void) {
    struct kui_music_status s=state();
    assert(s.cache_bytes+s.loading_bytes<=KUI_MUSIC_CACHE_MAX);
    assert(s.peak_file_bytes<=KUI_MUSIC_CACHE_MAX);
#ifdef KUI_MUSIC_ALLOC_TEST
    assert(heap.bytes==s.cache_bytes+s.loading_bytes);
    assert(heap.peak==s.peak_file_bytes);
    assert(heap.allocations==s.file_allocations && heap.frees==s.file_frees);
#endif
}
static bool cancel(void) {return fake.cancel || (fake.cancel_after_reads && fake.reads>=fake.cancel_after_reads);}
static void log_line(const char *fmt,...) {
    /* A logger may snapshot status: logging under audio_lock would deadlock. */
    (void)state();++fake.log_lines;
    va_list ap;va_start(ap,fmt);vsnprintf(fake.last_log,sizeof(fake.last_log),fmt,ap);va_end(ap);
}
bool kui_sd_connect(void) {++fake.connects;return true;}
void kui_sd_disconnect(void) {++fake.disconnects;}
bool kui_mount(FATFS *fs,kui_log_fn log) {(void)fs;(void)log;return true;}
FRESULT f_mount(FATFS *fs,const TCHAR *path,BYTE opt) {assert(!fs && !strcmp(path,"0:") && !opt);++fake.unmounts;return fake.unmount_error?FR_DISK_ERR:FR_OK;}
#if KUI_SCI2_STORAGE_GUI
static char music_trace[128];
void kui_log(const char *fmt,...) {
    (void)state();
    va_list ap;va_start(ap,fmt);vsnprintf(music_trace,sizeof(music_trace),fmt,ap);va_end(ap);
}
const char *kui_storage_session_open_media(struct kui_storage_session *s,bool writable) {
    assert(!writable);
    s->connected=kui_sd_connect();
    return s->connected?NULL:"open failed";
}
const char *kui_storage_session_close(struct kui_storage_session *s) {
    if(!s->connected) return NULL;
    s->connected=false;
    bool ok=f_mount(NULL,"0:",0)==FR_OK;
    kui_sd_disconnect();
    return ok?NULL:"close failed";
}
#endif
FRESULT f_open(FIL *file,const TCHAR *path,BYTE mode) {
    bool bundled=!strncmp(path,"0:/KUI/apps/music/",18),ogg=strlen(path)>4u && !strcmp(path+strlen(path)-4u,".ogg");
    assert(mode==FA_READ && (bundled || !strcmp(path,"0:/Music/test.wav") || !strcmp(path,"0:/Music/test.ogg")));++fake.opens;
    if(fake.missing) return FR_NO_FILE;
    fake.open_adpcm=fake.open_ogg=NULL;
    if(bundled && strstr(path,"-aica.wav")) {
        if(!fake.bundled_adpcm) return FR_NO_FILE;
        unsigned i=0;
        while(i<KUI_MUSIC_TRACKS && strcmp(path+18,kui_music_track_file(i))) ++i;
        assert(i<KUI_MUSIC_TRACKS);
        fake.open_adpcm=tracks[i].file;
        fake.open_size=tracks[i].size;
    } else {
        if(bundled && !(ogg?fake.bundled_ogg:fake.bundled_wav)) return FR_NO_FILE;
        fake.open_ogg=bundled?(ogg?ogg_mono:NULL):fake.ogg_file;
        fake.open_size=bundled && ogg?sizeof(ogg_mono):fake.size;
    }
    memset(file,0,sizeof(*file));file->obj.objsize=fake.advertised_size?fake.advertised_size:fake.open_size;fake.pos=0;return FR_OK;
}
FRESULT f_read(FIL *file,void *out,UINT requested,UINT *got) {
    (void)file;assert(requested<=32768 && requested<=fake.open_size-fake.pos);++fake.reads;
    /* An Ogg is read with its staging arena already reserved and allocated. */
    allocations_match();assert(state().loading_bytes==fake.open_size+(fake.open_ogg?ARENA_BYTES:0u));
    *got=fake.short_read?requested-1:requested;
    const uint8_t *bytes=fake.open_adpcm?fake.open_adpcm:fake.open_ogg;
    if(bytes) memcpy(out,bytes+fake.pos,*got);
    else for(UINT i=0;i<*got;i++) {size_t at=fake.pos+i;((uint8_t *)out)[i]=at<44u?fake.header[at]:(uint8_t)at;}
    fake.pos+=*got;
    /* Model the independently scheduled RAM-only audio poll during card I/O. */
    if(fake.active) kui_music_service();
    return FR_OK;
}
FRESULT f_lseek(FIL *file,FSIZE_t at) {(void)file;assert(at<=fake.open_size);++fake.seeks;fake.pos=(size_t)at;return FR_OK;}
FRESULT f_close(FIL *file) {(void)file;++fake.closes;return fake.close_error?FR_DISK_ERR:FR_OK;}
uint32_t snd_mem_available(void) {return fake.preview.low_spu_ram?8191u:2097152u;}
int snd_stream_init_ex(int channels,size_t size) {
    assert(!fake.init_channels && ((channels==1 && !size) || (channels==2 && size==65536)));
    fake.init_channels=(unsigned)channels;
    ++fake.init;return fake.init_error?-1:0;
}
void snd_stream_shutdown(void) {assert(!fake.active && !fake.preview.active);fake.init_channels=0;++fake.shutdown;}
snd_stream_hnd_t snd_stream_alloc(snd_stream_callback_t cb,int size) {
    if(size==8192) {
        assert(!fake.preview.active);fake.preview.callback=cb;
        return fake.alloc_error?SND_STREAM_INVALID:1;
    }
    assert((size==65536 || size==28672) && !fake.active);
    fake.adpcm=size==28672;++fake.alloc;fake.callback=cb;return fake.alloc_error?SND_STREAM_INVALID:0;}
void snd_stream_destroy(snd_stream_hnd_t hnd) {
    if(hnd==1) {assert(fake.preview.active);fake.preview.active=false;return;}
    assert(hnd==0);++fake.destroy;fake.active=false;fake.previous=NULL;}
void snd_stream_queue_enable(snd_stream_hnd_t hnd) {if(hnd==1){fake.preview.queued=true;return;}assert(hnd==0);fake.queued=true;}
void snd_stream_queue_disable(snd_stream_hnd_t hnd) {if(hnd==1){fake.preview.queued=false;return;}assert(hnd==0);fake.queued=false;}
static void queue_lock(void) {assert(!fake.queue_lock);fake.queue_lock=true;}
static void queue_unlock(void) {assert(fake.queue_lock);fake.queue_lock=false;}
void snd_stream_queue_go(snd_stream_hnd_t hnd) {queue_unlock();if(hnd==1){assert(fake.preview.queued);fake.preview.active=true;return;}assert(hnd==0 && fake.queued);assert(fake.volume<=255);fake.active=true;}
static void check_adpcm(const uint8_t *data,size_t count);
/* The samples of a song: its data chunk. A pad byte after an odd chunk is
 * in the file and must never reach the sound chip. */
static uint32_t adpcm_frames(unsigned index) {
    const uint8_t *f=tracks[index].file;
    uint32_t bytes=(uint32_t)f[54]|(uint32_t)f[55]<<8|(uint32_t)f[56]<<16|(uint32_t)f[57]<<24;
    assert(bytes==tracks[index].size-ADPCM_HEADER-(bytes&1u));
    return bytes*2u;
}
static void fill(unsigned requested) {
    int got=0;void *data=fake.callback(0,(int)requested,&got);
    assert(data && got==(int)requested && !((uintptr_t)data&31));
    if(fake.previous) {
        assert(data!=fake.previous);
        assert(!memcmp(fake.previous,fake.previous_copy,fake.previous_size));
    }
    if(fake.adpcm) check_adpcm(data,requested);
    memcpy(fake.previous_copy,data,requested);fake.previous=data;fake.previous_size=requested;
}
static void preview_fill(void) {
    int got=0;
    int16_t *buf=fake.preview.callback(1,4096,&got);
    assert(buf && got==4096 && !((uintptr_t)buf&31));
    assert(fake.preview.pos+2048<=sizeof(fake.preview.data)/sizeof(int16_t));
    memcpy(fake.preview.data+fake.preview.pos,buf,4096);fake.preview.pos+=2048;
}
void snd_stream_start(snd_stream_hnd_t hnd,uint32_t rate,int stereo) {
    if(hnd==1) {
        assert(!stereo && rate==16000 && fake.preview.queued);
        queue_lock();
        fake.preview.pos=0;preview_fill();preview_fill();return;
    }
    assert(hnd==0 && (rate==22050 || (rate==44100 && stereo)) && fake.queued);
    queue_lock();
    ++fake.starts;fake.volume=255;
    fake.stereo=stereo!=0;
    assert(fake.init_channels==(fake.stereo?2u:1u));
#ifdef KUI_MUSIC_ALLOC_TEST
    assert(heap.scratch && heap.scratch_bytes==(fake.stereo?131072u:65536u)+31u);
#endif
    fill(stereo?65536:32768);fill(stereo?65536:32768);
}
void snd_stream_start_adpcm(snd_stream_hnd_t hnd,uint32_t rate,int stereo) {
    assert(fake.adpcm && !stereo && rate==22050 && hnd==0 && fake.queued);
    assert(fake.init_channels==1u && oracle.next<KUI_MUSIC_TRACKS);
    queue_lock();
#ifdef KUI_MUSIC_ALLOC_TEST
    assert(!heap.scratch);
#endif
    oracle.start_ms=fake_time;
    oracle.halves=0;
    oracle.follow=oracle.next;
    oracle.payload=tracks[oracle.next].file+ADPCM_HEADER;
    oracle.frames=adpcm_frames(oracle.next);
    oracle.position=oracle.wraps=0;
    oracle.step=127;oracle.sample=0;
    ++fake.starts;fake.volume=255;fill(14336);fill(14336);
}
void snd_stream_volume(snd_stream_hnd_t hnd,int volume) {
    if(hnd==1){assert(volume>=0 && volume<=255);fake.preview.volume=(unsigned)volume;return;}
    assert(hnd==0 && volume>=0 && volume<=255);
    if(fake.stereo && !fake.adpcm) {queue_lock();queue_unlock();} /* two channels: stop, two commands, start */
    fake.volume=(unsigned)volume;
}
int snd_stream_poll(snd_stream_hnd_t hnd) {
    if(hnd==1) {
        assert(fake.preview.active);
        if(fake.preview.fail)return -1;
        preview_fill();return 0;
    }
    assert(hnd==0 && fake.active);++fake.polls;if(fake.poll_error) return -1;
#ifdef KUI_ON_CONSOLE
    if(fake.ui_snapshot_during_poll) {
        /* Interleave the UI while audio_lock belongs to the stream/decoder.
         * The stub rejects nested blocking locks. A failed nonblocking copy
         * must leave every byte of the preceding display snapshot intact. */
        struct kui_music_status retained,before;
        memset(&retained,0xa5,sizeof(retained));before=retained;
        assert(!kui_music_status_try_copy(&retained));
        assert(!memcmp(&retained,&before,sizeof(retained)));
        ++fake.skipped_ui_snapshots;
    }
#endif
    /* Polling the hardware does not itself advance the read head. Simulate
     * a new 14 KiB refill only after 28,672 mono samples have played. */
    if(fake.adpcm) {
        if((fake_time-oracle.start_ms)*22050u>=(oracle.halves+1)*28672u*1000u) {
            ++oracle.halves;
            fill(14336);
        }
    } else fill(fake.stereo?65536:32768);
    return 0;
}
/* Mono starts fill two 32 KiB halves; previous_copy holds the second. A WAV
 * source's PCM byte k is (uint8_t)(44+k). */
static bool played_pcm(void) {
    for(size_t i=0;i<fake.previous_size;i++) if(fake.previous_copy[i]!=(uint8_t)(44u+32768u+i)) return false;
    return fake.previous_size==32768u;
}
/* A selected Ogg restarts from its first decoded sample. */
static bool played_ogg(void) {
    static _Alignas(16) uint8_t arena[KUI_OGG_WORKSPACE_BYTES];
    static uint8_t first[32768],second[32768];
    struct kui_ogg ogg;
    if(!kui_ogg_open(&ogg,ogg_mono,sizeof(ogg_mono),arena,sizeof(arena),NULL)) return false;
    bool same=kui_ogg_fill(&ogg,first,sizeof(first))==sizeof(first) &&
        kui_ogg_fill(&ogg,second,sizeof(second))==sizeof(second) &&
        fake.previous_size==sizeof(second) && !memcmp(fake.previous_copy,second,sizeof(second));
    kui_ogg_close(&ogg);return same;
}
static void init_classic(void) {
    kui_music_init(log_line);
    kui_music_set_playlist(KUI_MUSIC_ORIGINAL,KUI_MUSIC_SEQUENCE);
}
static void compressed_music(void) {
    reset(1);init_classic();kui_music_set_config(true,20);
    assert(kui_music_load(0,cancel));
    fake.ogg_file=ogg_mono;fake.size=sizeof(ogg_mono);
    assert(kui_music_load_path("/Music/test.ogg","Compressed song",cancel));
    allocations_match();assert(state().compressed && state().decoder_bytes==ARENA_BYTES);
    assert(state().playing && state().current_index==KUI_MUSIC_CUSTOM_INDEX);
    unsigned reads=fake.reads,connects=fake.connects,allocations=state().file_allocations;
    for(unsigned i=0;i<30u;i++) kui_music_service();
    unsigned wanted=99;assert(kui_music_step_cached(1,&wanted) && wanted==0);
    assert(!state().compressed && played_pcm());
    assert(kui_music_step_cached(-1,&wanted) && wanted==KUI_MUSIC_CUSTOM_INDEX);
    assert(state().compressed && played_ogg());
    for(unsigned i=0;i<30u;i++) kui_music_service();
    assert(fake.reads==reads && fake.connects==connects && state().file_allocations==allocations);
    /* A second compressed load is validated in a tracked staging arena while
     * the first decoder keeps polling in the shared one; no hidden heap. */
    for(unsigned i=0;i<20u;i++) {
        assert(kui_music_load_path("/Music/test.ogg","Replacement Ogg",cancel));allocations_match();
        fake.cancel_after_reads=fake.reads+1;
        assert(!kui_music_load_path("/Music/test.ogg","Cancelled Ogg",cancel));
        fake.cancel_after_reads=0;allocations_match();assert(state().playing && state().compressed);
    }
    reads=fake.reads;connects=fake.connects;kui_music_clear_cache();allocations_match();
    assert(!state().loaded && !state().playing && !state().cache_bytes && !state().cached_mask &&
           !state().compressed && !state().decoder_bytes && state().enabled && state().volume==20);
    assert(fake.reads==reads && fake.connects==connects && state().file_allocations==state().file_frees);
    assert(kui_music_next_index(0,-1)==HARBOR && kui_music_next_index(HARBOR,1)==0);
    kui_music_shutdown();
}
#ifdef KUI_MUSIC_ALLOC_TEST
/* Model RAM corruption of the single live allocation of this size. */
static void corrupt_cached(size_t bytes,size_t at) {
    unsigned found=0;
    for(unsigned i=0;i<KUI_MUSIC_TRACKS+5;i++) if(heap.live[i].pointer && heap.live[i].bytes==bytes) {
        ((uint8_t *)heap.live[i].pointer)[at]^=0xffu;++found;
    }
    assert(found==1u);
}
#endif
static void bundled_ogg(void) {
    /* Previous layout: all six Ogg songs share one decoder arena, and
     * cycling reopens the chosen song without allocating or touching SD. */
    reset(1);fake.bundled_ogg=true;fake.bundled_wav=false;
    init_classic();kui_music_set_config(true,20);
    for(unsigned i=0;i<KUI_MUSIC_CLASSIC;i++) {assert(kui_music_load(i,cancel));allocations_match();}
    struct kui_music_status s=state();
    assert(s.cached_mask==ALL_CLASSIC && s.playing && s.compressed && s.current_index==HARBOR && s.pcm_bytes==22050u);
    assert(!s.missing_mask && !strcmp(s.title,"Harbor Lights"));
    assert(s.decoder_bytes==ARENA_BYTES && s.cache_bytes==KUI_MUSIC_CLASSIC*sizeof(ogg_mono)+ARENA_BYTES);
    /* Each load staged its own arena; only the first was kept for playback. */
    assert(s.file_allocations==2u*KUI_MUSIC_CLASSIC && s.file_frees==KUI_MUSIC_CLASSIC-1u);
    assert(s.peak_file_bytes==KUI_MUSIC_CLASSIC*sizeof(ogg_mono)+2u*ARENA_BYTES);
    assert(fake.opens==2u*KUI_MUSIC_CLASSIC);
    unsigned reads=fake.reads,connects=fake.connects,allocated=s.file_allocations,starts=fake.starts;
    for(unsigned i=0;i<100u;i++) {
        assert(kui_music_select_cached(i%KUI_MUSIC_CLASSIC));allocations_match();
        assert(state().playing && state().compressed && state().current_index==i%KUI_MUSIC_CLASSIC);
        kui_music_service();
    }
    assert(fake.starts==starts+100u);
    unsigned wanted=99,last=99u%KUI_MUSIC_CLASSIC;
    assert(kui_music_step_cached(-1,&wanted) && wanted==last-1u && state().compressed && played_ogg());
    assert(fake.reads==reads && fake.connects==connects && state().file_allocations==allocated);
    /* A browser path with the 1.5 WAV name, or any ASCII case, reuses the slot. */
    assert(kui_music_load_path("/KUI/apps/music/menu.wav","Legacy name",cancel));
    assert(state().current_index==0 && state().compressed && !strcmp(state().title,"After Hours"));
    assert(kui_music_load_path("/kui/APPS/MUSIC/NEON-CIRCUIT.OGG","Upper case",cancel));
    assert(state().current_index==1 && state().file_allocations==allocated && fake.reads==reads);
    /* A custom Ogg shares the same arena; its staging arena is released. */
    fake.ogg_file=ogg_mono;fake.size=sizeof(ogg_mono);
    assert(kui_music_load_path("/Music/test.ogg","Custom Ogg",cancel));allocations_match();
    assert(state().current_index==KUI_MUSIC_CUSTOM_INDEX && state().compressed && state().decoder_bytes==ARENA_BYTES);
    assert(state().cache_bytes==(KUI_MUSIC_CLASSIC+1u)*sizeof(ogg_mono)+ARENA_BYTES);
#ifdef KUI_MUSIC_ALLOC_TEST
    /* Failing either the file or its staging arena keeps the current song. */
    for(unsigned fail=1;fail<=2u;fail++) {
        allocated=state().file_allocations;heap.fail_at=fail;
        assert(!kui_music_load_path("/Music/test.ogg","No memory",cancel));
        assert(!heap.fail_at && strstr(fake.last_log,"Not enough RAM"));allocations_match();
        assert(state().playing && !strcmp(state().title,"Custom Ogg") && !state().loading_bytes);
        assert(state().file_allocations==allocated+fail-1u);
    }
#endif
    kui_music_clear_cache();allocations_match();
    assert(!state().cache_bytes && !state().decoder_bytes && !state().loaded);
    assert(state().file_allocations==state().file_frees);
    kui_music_shutdown();
    /* Without ADPCM, prefer the Ogg to the legacy PCM WAV. */
    reset(1);fake.bundled_ogg=true;init_classic();kui_music_set_config(true,20);
    assert(kui_music_load(2,cancel) && state().compressed && !state().adpcm && fake.opens==2);
    kui_music_shutdown();
    reset(1);init_classic();kui_music_set_config(true,20);
    assert(kui_music_load(2,cancel) && !state().compressed && !state().adpcm && state().pcm_bytes==70000u && fake.opens==3);
    assert(!state().decoder_bytes && state().cache_bytes==70044u);
    kui_music_shutdown();
    reset(1);fake.bundled_wav=false;init_classic();kui_music_set_config(true,20);
    assert(!kui_music_load(2,cancel) && fake.opens==3 && strstr(state().message,"Track file missing"));
    kui_music_shutdown();
    /* Replacing the only cached Ogg with a WAV releases the shared arena. */
    reset(1);init_classic();kui_music_set_config(true,20);
    assert(kui_music_load(0,cancel));
    fake.ogg_file=ogg_mono;fake.size=sizeof(ogg_mono);
    assert(kui_music_load_path("/Music/test.ogg","Custom Ogg",cancel) && state().decoder_bytes==ARENA_BYTES);
    fake.ogg_file=NULL;source(1,70000u);
    assert(kui_music_load_path("/Music/test.wav","Custom WAV",cancel));allocations_match();
    assert(!state().compressed && !state().decoder_bytes && state().cache_bytes==2u*70044u && state().playing);
    assert(played_pcm());
    kui_music_shutdown();
    /* Evicting the last cached Ogg also releases its arena, which is exactly
     * what lets this 2 MiB replacement reach the 8 MiB budget. */
    reset(1);fake.bundled_ogg=true;fake.bundled_wav=false;
    init_classic();kui_music_set_config(true,20);
    for(unsigned i=0;i<KUI_MUSIC_CLASSIC;i++) assert(kui_music_cache_menu(i,cancel));
    source(1,KUI_MUSIC_CUSTOM_MAX-44u);
    assert(kui_music_load_path("/Music/test.wav","Six MiB",cancel));allocations_match();
    assert(state().decoder_bytes==ARENA_BYTES && KUI_MUSIC_CACHE_MAX-state().cache_bytes<2u*1024u*1024u);
    source(1,2u*1024u*1024u-44u);
    assert(kui_music_load_path("/Music/test.wav","Two MiB",cancel));allocations_match();
    assert(state().cached_mask==1u<<KUI_MUSIC_CUSTOM_INDEX && !state().decoder_bytes && state().playing);
    assert(state().cache_bytes==2u*1024u*1024u && state().peak_file_bytes==KUI_MUSIC_CACHE_MAX);
    kui_music_shutdown();
#ifdef KUI_MUSIC_ALLOC_TEST
    /* A cached Ogg that no longer opens stops cleanly; others still play. */
    reset(1);init_classic();kui_music_set_config(true,20);
    assert(kui_music_load(0,cancel));
    fake.ogg_file=ogg_mono;fake.size=sizeof(ogg_mono);
    assert(kui_music_load_path("/Music/test.ogg","Custom Ogg",cancel) && kui_music_select_cached(0));
    corrupt_cached(sizeof(ogg_mono),27u+ogg_mono[26]+1u);
    allocated=state().file_allocations;
    assert(!kui_music_step_cached(-1,&wanted) && wanted==KUI_MUSIC_CUSTOM_INDEX);
    assert(!state().loaded && !state().playing && strstr(state().message,"did not reopen"));
    assert(kui_music_select_cached(0) && state().playing && !state().compressed && played_pcm());
    assert(state().file_allocations==allocated);allocations_match();
    kui_music_shutdown();
#endif
}
static void missing_songs(void) {
    /* A 1.5 card lacks Harbor Lights. Until a load finds it absent, the cycle
     * still offers it; afterwards L/R skip it. Choosing it by path, or Clear
     * cache, looks at the card again. */
    reset(1);init_classic();kui_music_set_config(true,20);
    for(unsigned i=0;i<LEGACY_TRACKS;i++) assert(kui_music_cache_menu(i,cancel));
    assert(kui_music_select_cached(HARBOR-1u) && kui_music_next_index(HARBOR-1u,1)==HARBOR);
    unsigned opens=fake.opens;
    assert(!kui_music_cache_menu(HARBOR,cancel) && fake.opens==opens+2u);
    assert(state().missing_mask==1u<<HARBOR && strstr(state().message,"Track file missing"));
    assert(state().playing && state().current_index==HARBOR-1u);
    unsigned wanted=99;assert(kui_music_step_cached(1,&wanted) && wanted==0 && state().current_index==0);
    assert(kui_music_step_cached(-1,&wanted) && wanted==HARBOR-1u);
    assert(kui_music_next_index(0,-1)==HARBOR-1u && kui_music_next_index(HARBOR-1u,1)==0);
    fake.bundled_ogg=true;
    assert(kui_music_load_path("/KUI/apps/music/harbor-lights.ogg","Harbor",cancel));
    assert(state().current_index==HARBOR && !state().missing_mask && state().compressed);
    assert(!strcmp(state().title,"Harbor Lights") && kui_music_next_index(HARBOR-1u,1)==HARBOR);
    kui_music_shutdown();
    /* With every other bundled song missing, the cycle keeps its place. */
    reset(1);fake.bundled_wav=false;init_classic();kui_music_set_config(true,20);
    for(unsigned i=0;i<KUI_MUSIC_TRACKS;i++) assert(!kui_music_cache_menu(i,cancel));
    assert(state().missing_mask==ALL_BUNDLED && !state().loaded);
    assert(kui_music_next_index(2,1)==2 && kui_music_next_index(2,-1)==2);
    assert(!kui_music_step_cached(1,&wanted) && wanted==0);
    kui_music_clear_cache();assert(!state().missing_mask && kui_music_next_index(2,1)==3);
    /* A missing custom song is reported without marking a bundled one. */
    fake.missing=true;assert(!kui_music_load_path("/Music/test.wav","Gone",cancel) && !state().missing_mask);
    kui_music_shutdown();
}
static void silent_reason(void) {
    /* A failure is the reason for silence only when no loaded song could
     * play. A Stop, a cancelled load or a song that starts ends it. */
    reset(1);init_classic();kui_music_set_config(true,20);assert(!state().problem);
    fake.short_read=true;
    assert(!kui_music_load(0,cancel) && state().problem && strstr(state().message,"Track read failed"));
    fake.cancel=true;assert(!kui_music_load(0,cancel) && !state().problem);fake.cancel=false;
    assert(!kui_music_load(0,cancel) && state().problem);fake.short_read=false;
    assert(kui_music_load(0,cancel) && state().playing && !state().problem);
    kui_music_pause();fake.short_read=true;
    assert(!kui_music_load(1,cancel) && strstr(state().message,"Track read failed"));
    assert(state().loaded && state().paused && !state().problem);
    fake.short_read=false;kui_music_resume();assert(state().playing && !state().problem);
    kui_music_shutdown();
    reset(1);init_classic();kui_music_set_config(true,20);fake.init_error=true;
    assert(kui_music_load(0,cancel) && !state().playing && state().problem);
    assert(strstr(state().message,"Audio initialization failed"));
    fake.init_error=false;kui_music_set_config(false,20);assert(!state().problem);
    kui_music_shutdown();
}
static void cache_churn(void) {
    /* Reproduce the 1.5 five-WAV working set, then cycle it repeatedly.
     * Selecting cached music must not allocate file memory or touch storage. */
    static const size_t sizes[LEGACY_TRACKS]={1058444,846764,1058444,769790,940844};
    reset(1);init_classic();kui_music_set_config(true,15);
    for(unsigned i=0;i<LEGACY_TRACKS;i++) {
        source(1,sizes[i]-44u);assert(kui_music_load(i,cancel));allocations_match();
    }
    assert(state().cache_bytes==4674286u);
    unsigned allocated=state().file_allocations,reads=fake.reads,connects=fake.connects;
    assert(kui_music_load_path("/KUI/apps/music/menu.wav","Manual first song",cancel));
    assert(state().current_index==0 && !strcmp(state().title,"After Hours"));
    assert(kui_music_load_path("/kui/APPS/MUSIC/NEON-CIRCUIT.WAV","Manual second song",cancel));
    assert(state().current_index==1 && state().cached_mask==31u);
    assert(state().file_allocations==allocated && state().cache_bytes==4674286u);
    fake.cancel=true;
    assert(!kui_music_load_path("/KUI/apps/music/menu.wav","Cancelled selection",cancel));
    fake.cancel=false;assert(state().current_index==1);
    for(unsigned i=0;i<1000u;i++) {
        assert(kui_music_select_cached(i%LEGACY_TRACKS));allocations_match();
        assert(state().cache_bytes==4674286u && state().file_allocations==allocated);
    }
    assert(fake.reads==reads && fake.connects==connects);
    /* Each manual selection replaces the custom slot. Failed or cancelled
     * staging must release the temporary bytes and preserve the current song. */
    for(unsigned i=0;i<300u;i++) {
        source(1,65536u+(i%7u)*2048u);
        assert(kui_music_load_path("/Music/test.wav","Repeated choice",cancel));
        allocations_match();assert(state().cache_bytes==4674286u+fake.size);
        if(i%3u==0) fake.short_read=true;
        else if(i%3u==1) fake.cancel_after_reads=fake.reads+1u;
        else fake.close_error=true;
        assert(!kui_music_load_path("/Music/test.wav","Failed replacement",cancel));
        fake.short_read=false;fake.cancel_after_reads=0;fake.close_error=false;
        allocations_match();assert(state().loading_bytes==0);
        assert(!strcmp(state().title,"Repeated choice") && state().playing);
        assert(kui_music_select_cached(i%LEGACY_TRACKS));
    }
    unsigned lines=fake.log_lines;kui_music_log_stats("stress check");
    assert(fake.log_lines==lines+2u && strstr(fake.last_log,"Stop/mute retains cache"));
    kui_music_shutdown();
#ifdef KUI_MUSIC_ALLOC_TEST
    assert(heap.bytes==0 && heap.allocations==heap.frees);
#endif
    /* Large replacements exercise eviction and the exact staging-inclusive
     * limit, not just small files that would fit even with a leaked old slot. */
    reset(1);init_classic();kui_music_set_config(true,15);
    source(1,4u*1024u*1024u-44u);
    assert(kui_music_load_path("/Music/test.wav","Large first",cancel));
    for(unsigned i=0;i<16u;i++) {
        assert(kui_music_load_path("/Music/test.wav","Large replacement",cancel));
        allocations_match();assert(state().cache_bytes==4u*1024u*1024u);
        assert(state().peak_file_bytes==KUI_MUSIC_CACHE_MAX);
    }
    source(1,KUI_MUSIC_CUSTOM_MAX-44u);allocated=state().file_allocations;
    assert(!kui_music_load_path("/Music/test.wav","Over budget",cancel));
    allocations_match();assert(state().file_allocations==allocated && state().playing);
#ifdef KUI_MUSIC_ALLOC_TEST
    source(1,65536u);heap.fail_at=1;
    assert(!kui_music_load_path("/Music/test.wav","Allocation failure",cancel));
    assert(!heap.fail_at);allocations_match();
    assert(state().file_allocations==allocated && state().playing);
#endif
    kui_music_shutdown();
#ifdef KUI_MUSIC_ALLOC_TEST
    assert(heap.bytes==0 && heap.allocations==heap.frees);
#endif
}
static void replacement_interleave(void) {
#if defined(KUI_ON_CONSOLE) && defined(KUI_MUSIC_ALLOC_TEST)
    reset(1);init_classic();kui_music_set_config(true,15);
    assert(kui_music_load_path("/Music/test.wav","First custom song",cancel));
    interleave_resume=true;
    for(unsigned i=0;i<16u;i++) {
        source(1,70000u+i*2048u);
        assert(kui_music_load_path("/Music/test.wav","Replacement song",cancel));
        allocations_match();assert(state().playing && state().pcm_bytes==fake.size-44u);
    }
    /* Alternating Ogg and WAV replacements also move the shared decoder arena
     * in and out of use; each swap stays one audio-lock transaction. */
    for(unsigned i=0;i<16u;i++) {
        bool ogg=(i&1u)==0;
        if(ogg) {fake.ogg_file=ogg_mono;fake.size=sizeof(ogg_mono);}
        else {fake.ogg_file=NULL;source(1,70000u+i*2048u);}
        assert(kui_music_load_path(ogg?"/Music/test.ogg":"/Music/test.wav","Mixed replacement",cancel));
        allocations_match();assert(state().playing && state().compressed==ogg);
        assert(state().decoder_bytes==(ogg?ARENA_BYTES:0u));
    }
    interleave_resume=false;assert(resume_interleavings>32u);
    kui_music_shutdown();assert(heap.bytes==0 && heap.allocations==heap.frees);
#endif
}
static void ui_status_during_refill(void) {
    assert(!kui_music_status_try_copy(NULL));
    reset(1);fake.bundled_ogg=true;fake.bundled_wav=false;
    init_classic();kui_music_set_config(true,30);
    assert(kui_music_load(0,cancel));
    struct kui_music_status copied,expected=state();
    assert(kui_music_status_try_copy(&copied));
    assert(!memcmp(&copied,&expected,sizeof(copied)));
    unsigned reads=fake.reads,connects=fake.connects;
    unsigned allocations=state().file_allocations;
#ifdef KUI_ON_CONSOLE
    fake.ui_snapshot_during_poll=true;
#endif
    for(unsigned i=0;i<128u;i++) {
#if KUI_SCI2_STORAGE_GUI
        fake_time+=160;
#endif
        kui_music_service();
        assert(kui_music_status_try_copy(&copied) && copied.playing && copied.compressed);
        expected=state();assert(!memcmp(&copied,&expected,sizeof(copied)));
    }
#ifdef KUI_ON_CONSOLE
    assert(fake.skipped_ui_snapshots==128u);
    fake.ui_snapshot_during_poll=false;
#endif
    assert(fake.reads==reads && fake.connects==connects && state().file_allocations==allocations);
    kui_music_shutdown();
}
/* A worker that already holds the card mounted preloads through it. */
static void shared_mount_preload(void) {
    reset(1);init_classic();kui_music_set_config(true,20);
    assert(kui_music_load(0,cancel));
    unsigned connects=fake.connects,disconnects=fake.disconnects,unmounts=fake.unmounts,opens=fake.opens,closes=fake.closes;
    for(unsigned i=1;i<LEGACY_TRACKS;i++) assert(kui_music_cache_menu_mounted(i,cancel));
    assert(fake.connects==connects && fake.disconnects==disconnects && fake.unmounts==unmounts);
    assert(fake.opens==opens+3u*(LEGACY_TRACKS-1u) && fake.closes==closes+LEGACY_TRACKS-1u);
    assert(state().cached_mask==31u && state().current_index==0 && state().playing);
    /* A missing song is recorded and the caller's mount stays untouched. */
    assert(!kui_music_cache_menu_mounted(HARBOR,cancel) && state().missing_mask==1u<<HARBOR);
    assert(fake.connects==connects && fake.disconnects==disconnects && fake.unmounts==unmounts);
    /* Cached: no file access at all; an unknown index is refused. */
    opens=fake.opens;assert(kui_music_cache_menu_mounted(2,cancel) && fake.opens==opens);
    assert(!kui_music_cache_menu_mounted(KUI_MUSIC_TRACKS,cancel));
    fake.cancel=true;assert(!kui_music_cache_menu_mounted(HARBOR,cancel) && fake.opens==opens);fake.cancel=false;
    kui_music_shutdown();
}
/* The control thread requests cached songs without waiting for the audio mutex. */
static void nonblocking_requests(void) {
    reset(1);init_classic();kui_music_set_config(true,20);
    for(unsigned i=0;i<LEGACY_TRACKS;i++) assert(kui_music_load(i,cancel));
    assert(!kui_music_cache_menu(HARBOR,cancel) && kui_music_select_cached(0));
    /* The snapshot cycle matches the locked one in every state. */
    struct kui_music_status now=state();
    for(unsigned i=0;i<=KUI_MUSIC_TRACKS+1u;i++) {
        assert(kui_music_next_index_in(&now,i,1)==kui_music_next_index(i,1));
        assert(kui_music_next_index_in(&now,i,-1)==kui_music_next_index(i,-1));
    }
    assert(kui_music_next_index_in(NULL,3,1)==3);
    /* Requests apply at the next service poll; selection waits until then. */
    unsigned reads=fake.reads,connects=fake.connects;
    kui_music_request_select(3,7u);assert(state().current_index==0 && !state().selected_request);
    kui_music_service();assert(state().current_index==3 && state().selected_request==7u && state().playing);
    /* A newer request replaces one not yet applied; applied ones never replay. */
    kui_music_request_select(1,8u);kui_music_request_select(4,9u);kui_music_service();
    assert(state().current_index==4 && state().selected_request==9u);
    assert(kui_music_select_cached(2));kui_music_service();assert(state().current_index==2 && state().selected_request==9u);
    /* Number 0 is ignored; an uncached song is not selected or reported. */
    kui_music_request_select(1,0u);kui_music_service();assert(state().current_index==2);
    kui_music_request_select(HARBOR,10u);kui_music_service();
    assert(state().current_index==2 && state().selected_request==9u && state().playing);
    assert(fake.reads==reads && fake.connects==connects);
    /* A Pause (also used for the standalone CD player) wins whichever side
     * of a poll it lands on. A later intentional step is still allowed. */
    kui_music_request_select(1,20u);kui_music_pause();kui_music_service();
    assert(!state().playing && state().paused && state().current_index==2 && state().selected_request==9u);
    kui_music_request_select(3,21u);kui_music_service();
    assert(state().playing && state().current_index==3 && state().selected_request==21u);
    kui_music_pause();kui_music_service();assert(state().paused && state().current_index==3);
    kui_music_request_select(1,22u);kui_music_set_config(false,20);kui_music_set_config(true,20);
    kui_music_service();assert(!state().playing && state().current_index==3);
    kui_music_request_select(1,23u);assert(kui_music_select_cached(2));kui_music_service();
    assert(state().playing && state().current_index==2);
    kui_music_request_select(1,24u);kui_music_request_select(HARBOR,25u);kui_music_service();
    assert(state().playing && state().current_index==2 && state().selected_request==21u);
    kui_music_request_select(1,26u);kui_music_release_audio();kui_music_service();
    assert(state().paused && state().current_index==2 && !fake.active);
    assert(fake.reads==reads && fake.connects==connects);
    kui_music_request_select(1,27u);kui_music_clear_cache();assert(kui_music_cache_menu(1,cancel));
    kui_music_service();assert(!state().loaded && !state().playing);
    /* A request made before the service restarts is not replayed. */
    kui_music_request_select(1,11u);kui_music_shutdown();reset(1);init_classic();kui_music_set_config(true,20);
    assert(kui_music_load(0,cancel) && kui_music_cache_menu(1,cancel));kui_music_service();
    assert(state().current_index==0 && !state().selected_request);
    kui_music_request_select(1,12u);kui_music_service();assert(state().current_index==1 && state().selected_request==12u);
    kui_music_shutdown();
}
static void preview_playback(void) {
    static int16_t samples[5000];
    for(unsigned i=0;i<5000;++i) samples[i]=(int16_t)(i-2500);
    reset(1);init_classic();kui_music_set_config(true,80);
    assert(kui_music_load(0,cancel) && kui_music_preview_enabled());
    unsigned reads=fake.reads, starts=fake.starts, destroyed=fake.destroy;
    fake.preview.low_spu_ram=true;
    assert(!kui_music_preview_play(samples,5000,16000,cancel) && fake.volume==204);
    fake.preview.low_spu_ram=false;
    fake.alloc_error=true;
    assert(!kui_music_preview_play(samples,5000,16000,cancel) && fake.volume==204);
    fake.alloc_error=false;
    assert(kui_music_preview_play(samples,5000,16000,cancel));
    assert(fake.preview.volume==204 && fake.volume==51 && state().volume==80 && state().playing);
    kui_music_service();
    assert(!memcmp(fake.preview.data,samples,sizeof(samples)));
    for(unsigned i=5000;i<fake.preview.pos;++i)assert(fake.preview.data[i]==0);
    kui_music_set_config(true,40);
    assert(fake.preview.volume==102 && fake.volume==25 && state().volume==40);
    fake.cancel=true;kui_music_service();
    assert(!fake.preview.active && fake.volume==102 && state().playing);
    assert(!kui_music_preview_play(samples,5000,16000,cancel));
    fake.cancel=false;
    assert(kui_music_preview_play(samples,5000,16000,cancel));
    fake.preview.fail=true;kui_music_service();fake.preview.fail=false;
    assert(!fake.preview.active && fake.volume==102 && state().playing);
    assert(kui_music_preview_play(samples,5000,16000,cancel));
    kui_music_preview_stop();kui_music_preview_stop();
    assert(!fake.preview.active && fake.volume==102 && fake.starts==starts &&
           fake.destroy==destroyed && fake.reads==reads);
    assert(kui_music_preview_play(samples,5000,16000,cancel));
    kui_music_pause();assert(!fake.preview.active && !kui_music_preview_enabled());
    assert(!kui_music_preview_play(samples,5000,16000,cancel) && state().paused);
    kui_music_resume();assert(kui_music_preview_play(samples,5000,16000,cancel));
    kui_music_set_config(true,0);assert(!fake.preview.active && !kui_music_preview_enabled());
    kui_music_set_config(true,40);assert(kui_music_preview_play(samples,5000,16000,cancel));
    kui_music_set_config(false,40);assert(!fake.preview.active && !kui_music_preview_enabled());
    kui_music_shutdown();

    reset(1);init_classic();kui_music_set_config(true,30);
    kui_music_pause();assert(!kui_music_preview_enabled());
    kui_music_set_config(true,60);assert(!kui_music_preview_enabled());
    kui_music_resume();
    assert(!state().loaded && kui_music_preview_play(samples,5000,16000,NULL));
    kui_music_release_audio();assert(!fake.preview.active && !state().loaded);
    kui_music_shutdown();
}
#if KUI_SCI2_STORAGE_GUI
/* Keep the unmodified real decoder and simulate a queued poll, timing
 * wrap, a user's Stop and a blocked card during a job. */
static void capture_playback(void) {
    reset(1);fake.bundled_ogg=true;
    init_classic();
    kui_music_set_config(true,40);
    assert(kui_music_load(0,cancel) && state().compressed && state().playing);
    unsigned reads=fake.reads,starts=fake.starts,destroy=fake.destroy;
    fake_time=UINT32_MAX-55u;
    kui_music_capture_begin();
    assert(strstr(music_trace,"Capture music: Ogg"));
    fake_time+=32;
    kui_music_service();
    unsigned polls=fake.polls;
    for(unsigned i=0;i<4;i++) {
        fake_time+=32;
        kui_music_service();
        assert(fake.polls==polls);
    }
    assert(kui_music_rx_begin());
    fake_time+=32;
    kui_music_service();
    assert(fake.polls==polls && state().playing);
    kui_music_rx_end();
    fake_time+=60;
    kui_music_service();
    kui_music_capture_end(false);
    assert(strstr(music_trace,"playing polls=2 fills=2 max gap=220ms"));
    assert(fake.starts==starts && fake.destroy==destroy && fake.reads==reads);
    kui_music_capture_begin();
    kui_music_pause();
    kui_music_capture_end(false);
    assert(!state().playing && strstr(music_trace,"Music stopped"));
    kui_music_capture_begin();kui_music_service();kui_music_capture_end(false);
    assert(!state().playing && strstr(music_trace,"Capture music: off"));
    kui_music_resume();kui_music_capture_begin();kui_music_capture_end(true);
    assert(!state().playing && strstr(music_trace,"Music halted"));
    kui_music_shutdown();
    puts("PASS SCI2 capture, queued audio, Ogg continuity, user Stop and quarantine");
}
#endif
/* Decode the bytes actually handed to the DMA callback, across two
 * complete loops. Check the predictor independently of the encoder. */
static void check_adpcm(const uint8_t *data,size_t count) {
    static const int scale[8]={230,230,230,230,307,409,512,614};
    for(size_t i=0;i<count*2;i++) {
        assert(data[i/2]==oracle.payload[oracle.position/2]);
        unsigned c=(data[i/2] >> (4*(i%2))) & 15u;
        int diff=oracle.step*(2*(int)(c&7u)+1)/8;
        assert(diff<=32767);
        oracle.sample+=c<8?diff:-diff;
        if(oracle.sample>32767) oracle.sample=32767;
        if(oracle.sample< -32768) oracle.sample=-32768;
        oracle.step=oracle.step*scale[c&7u]/256;
        if(oracle.step<127) oracle.step=127;
        if(oracle.step>24576) oracle.step=24576;
        if(++oracle.position==oracle.frames) {
            assert(oracle.step==127 && oracle.sample==0);
            oracle.position=0;++oracle.wraps;
            assert(oracle.follow<KUI_MUSIC_TRACKS);
            oracle.payload=tracks[oracle.follow].file+ADPCM_HEADER;
            oracle.frames=adpcm_frames(oracle.follow);
        }
    }
}
static void bundled_adpcm(void) {
    reset(1);prepare_adpcm();fake.bundled_ogg=true;
    init_classic();kui_music_set_playlist(KUI_MUSIC_ORIGINAL,KUI_MUSIC_REPEAT);kui_music_set_config(true,50);
    /* A manual install may have all three versions. Only the ADPCM file
     * should be opened and retained, with no staging or decode arena. */
    size_t bytes=0;
    for(unsigned i=0;i<KUI_MUSIC_CLASSIC;i++) {
        oracle.next=i;
        assert(kui_music_load(i,cancel));
        bytes+=tracks[i].size;
        struct kui_music_status s=state();
        assert(s.playing && s.adpcm && !s.compressed && s.current_index==i);
        assert(s.sample_rate==22050 && s.pcm_bytes==(tracks[i].size-ADPCM_HEADER)*4u);
        assert(!s.decoder_bytes && !s.loading_bytes && s.cache_bytes==bytes && s.peak_file_bytes==bytes);
        assert(fake.opens==i+1u && fake.closes==fake.opens && s.file_allocations==i+1u && !s.file_frees);
        allocations_match();
        unsigned reads=fake.reads,starts=fake.starts;
#if KUI_SCI2_STORAGE_GUI
        kui_music_capture_begin();assert(strstr(music_trace,"Capture music: ADPCM"));
        kui_music_service();
        unsigned polls=fake.polls;
        for(unsigned j=0;j<4;j++) {fake_time+=32;kui_music_service();}
        assert(fake.polls==polls);
#endif
        for(unsigned j=0;j<100;j++) {
            fake_time+=1301;
            kui_music_service();
        }
#if KUI_SCI2_STORAGE_GUI
        kui_music_capture_end(false);
#endif
        assert(oracle.wraps>=2 && fake.starts==starts);
        kui_music_pause();assert(!fake.active && state().paused);
        kui_music_resume();
        assert(fake.starts==starts+1 && state().adpcm && fake.active && fake.reads==reads);
    }
    assert(state().cached_mask==ALL_CLASSIC && !state().missing_mask);
    unsigned reads=fake.reads,connects=fake.connects;
    oracle.next=0;
    assert(kui_music_load_path("/kui/APPS/MUSIC/MENU-AICA.WAV","After Hours",cancel));
    assert(state().current_index==0 && state().adpcm);
    for(unsigned i=1;i<KUI_MUSIC_CLASSIC;i++) {
        oracle.next=i;
        unsigned wanted=99;
        assert(kui_music_step_cached(1,&wanted) && wanted==i && state().adpcm);
    }
    assert(fake.reads==reads && fake.connects==connects && state().file_allocations==KUI_MUSIC_CLASSIC);
    /* Crossing to user files must select the right decoder and release the
     * Ogg arena when its only owner is replaced by a PCM track. */
    fake.ogg_file=ogg_mono;fake.size=sizeof(ogg_mono);
    assert(kui_music_load_path("/Music/test.ogg","Custom Ogg",cancel));
    assert(!state().adpcm && state().compressed && played_ogg() && state().decoder_bytes==ARENA_BYTES);
    oracle.next=0;
    assert(kui_music_select_cached(0) && state().adpcm && fake.adpcm);
    assert(kui_music_select_cached(KUI_MUSIC_CUSTOM_INDEX) && played_ogg() && !state().adpcm);
    source(1,70000u);
    assert(kui_music_load_path("/Music/test.wav","Custom WAV",cancel));
    assert(!state().adpcm && !state().compressed && !state().decoder_bytes && played_pcm());
    assert(kui_music_select_cached(0) && state().adpcm);
    assert(kui_music_select_cached(KUI_MUSIC_CUSTOM_INDEX) && played_pcm() && !state().adpcm);
    allocations_match();
    kui_music_clear_cache();
    assert(!state().cache_bytes && !state().adpcm && !state().cached_mask);
    /* A clean install has only the native files. Preload through an
     * existing card session, then keep playing through failed replacements. */
    fake.bundled_ogg=fake.bundled_wav=false;
    connects=fake.connects;
    assert(kui_music_cache_menu_mounted(0,cancel) && fake.connects==connects);
    assert(kui_music_select_cached(0) && fake.adpcm);
    fake.bundled_ogg=fake.bundled_wav=true;
    unsigned starts=fake.starts,opens=fake.opens;
    /* The two 24-second tracks are the same size. A valid file placed
     * under the wrong name must still fail the slot-specific check. */
    assert(tracks[2].size==tracks[0].size);
    uint8_t *saved=tracks[2].file;
    tracks[2].file=tracks[0].file;
    assert(!kui_music_load(2,cancel));
    tracks[2].file=saved;
    ++opens;assert(fake.opens==opens && fake.starts==starts && !state().missing_mask);
    assert(state().invalid_mask==1u<<2 && kui_music_next_index(1,1)==3);
    const size_t damage[]={20,46,54,ADPCM_HEADER+1234u};
    for(unsigned i=0;i<sizeof(damage)/sizeof(damage[0]);i++) {
        tracks[1].file[damage[i]]^=1;
        assert(!kui_music_load(1,cancel));
        tracks[1].file[damage[i]]^=1;
        ++opens;assert(fake.opens==opens && !state().missing_mask);
        assert(state().invalid_mask==((1u<<1)|(1u<<2)) && kui_music_next_index(0,1)==3);
        assert(state().playing && state().adpcm && state().current_index==0 && fake.starts==starts);
        allocations_match();
    }
    fake.cancel_after_reads=fake.reads+1;
    assert(!kui_music_load(1,cancel));fake.cancel_after_reads=0;
    fake.short_read=true;assert(!kui_music_load(1,cancel));fake.short_read=false;
#ifdef KUI_MUSIC_ALLOC_TEST
    heap.fail_at=1;assert(!kui_music_load(1,cancel) && !heap.fail_at);
#endif
    assert(!state().loading_bytes && state().cache_bytes==tracks[0].size && state().playing && fake.starts==starts);
    oracle.next=1;assert(kui_music_load(1,cancel) && state().adpcm);
    assert(state().invalid_mask==1u<<2);
    kui_music_clear_cache();assert(!state().adpcm && !state().cache_bytes && !fake.active && !state().invalid_mask);
    allocations_match();kui_music_shutdown();
    puts("PASS six Classic AICA loops, cached switches, restart, corruption, cancel, custom Ogg and PCM");
}
/* Run the RAM-only audio service on a realistic 32 ms clock. Separate
 * submitted bytes from audible bytes using the fake AICA half-buffer clock.
 * Even when part of the next song has been handed to DMA, the title and gain
 * must still refer to the song the listener hears. */
static void play_boundary(unsigned current,unsigned following,uint64_t boundary_ms) {
    struct kui_music_status s=state();
    unsigned reads=fake.reads,opens=fake.opens,allocs=s.file_allocations;
    size_t boundaries=oracle.wraps;
    unsigned volume=fake.volume;
    assert(s.playing && s.adpcm && s.current_index==current);
    uint64_t duration=(tracks[current].size-ADPCM_HEADER)*2000u/22050u;
    assert(s.duration_ms>=duration && s.duration_ms<=duration+1);
    assert(s.next_index==following && !strcmp(s.next_title,kui_music_track_name(following)));
    oracle.follow=following;
    bool queued=false;
    while(fake_time+32u<boundary_ms) {
        fake_time+=32;
        kui_music_service();
        s=state();
        assert(s.playing && s.current_index==current && !strcmp(s.title,kui_music_track_name(current)));
        assert(fake.volume==volume && s.elapsed_ms<=s.duration_ms);
        if(oracle.wraps>boundaries) queued=true;
    }
    assert(queued && oracle.wraps==boundaries+1u);
    assert(s.elapsed_ms+320u>=s.duration_ms);
    fake_time=boundary_ms+256u;
#if KUI_SCI2_STORAGE_GUI
    /* When a wide SD read owns G2, automatic gain changes must wait just
     * like play-cursor reads. The same service tick should retry afterward. */
    unsigned polls=fake.polls;
    assert(kui_music_rx_begin());kui_music_service();
    assert(fake.polls==polls && fake.volume==volume);
    kui_music_rx_end();
#endif
    kui_music_service();
    s=state();
    assert(s.playing && s.current_index==following && !strcmp(s.title,kui_music_track_name(following)));
    assert(s.elapsed_ms<=320u && s.adpcm && !s.decoder_bytes);
    assert(fake.starts==1 && !fake.destroy && fake.reads==reads && fake.opens==opens);
    assert(s.file_allocations==allocs);
    allocations_match();
}
static void automatic_playlist(void) {
    reset(1);prepare_adpcm();init_classic();kui_music_set_config(true,50);
    fake_time=UINT32_MAX-11000u;
    assert(kui_music_load(0,cancel) && kui_music_cache_menu(1,cancel));
    assert(fake.volume>=115 && fake.volume<=119);
    uint64_t start=fake_time;
#if KUI_SCI2_STORAGE_GUI
    kui_music_capture_begin();kui_music_service();
    unsigned polls=fake.polls;
    for(unsigned n=0;n<7;n++) {fake_time+=32;kui_music_service();}
    assert(fake.polls==polls);
    fake_time+=32;kui_music_service();assert(fake.polls==polls+1);
#endif
    play_boundary(0,1,start+24000u);
    assert(fake.volume>=134 && fake.volume<=138);
    /* An explicit repeat keeps a complete second track in the same stream. */
    kui_music_set_playlist(KUI_MUSIC_ORIGINAL,KUI_MUSIC_REPEAT);
    play_boundary(1,1,start+43200u);
#if KUI_SCI2_STORAGE_GUI
    kui_music_capture_end(false);
#endif
    kui_music_shutdown();

    /* The new set exceeds the cache. Simulate the worker fetching exactly
     * the next track in each idle window; handoffs must never trigger I/O. */
    for(unsigned mode=0;mode<2;mode++) {
        reset(1);fake.bundled_adpcm=true;
        kui_music_init(log_line);
        assert(state().collection==0 && state().mode==0);
        kui_music_set_playlist(KUI_MUSIC_NEXT,mode);kui_music_set_config(true,50);
        unsigned current=KUI_MUSIC_CLASSIC,seen=0;
        oracle.next=current;
        assert(kui_music_load(current,cancel));
        start=fake_time;
        uint64_t frames=0;
        for(unsigned i=KUI_MUSIC_CLASSIC;i<KUI_MUSIC_TRACKS;i++) {
            assert(current>=KUI_MUSIC_CLASSIC && current<KUI_MUSIC_TRACKS && !(seen&(1u<<current)));
            seen|=1u<<current;
            struct kui_music_status s=state();
            assert(s.collection==0 && s.mode==mode);
            unsigned next=s.next_index;
            assert(next>=KUI_MUSIC_CLASSIC && next<KUI_MUSIC_TRACKS && next!=current);
            if(!mode) assert(next==(i+1u<KUI_MUSIC_TRACKS?i+1u:KUI_MUSIC_CLASSIC));
            assert(kui_music_cache_menu_mounted(next,cancel));
            unsigned pair=(1u<<current)|(1u<<next);
            assert((state().cached_mask&pair)==pair);
            frames+=(tracks[current].size-ADPCM_HEADER)*2u;
            play_boundary(current,next,start+frames*1000u/22050u);
            current=next;
        }
        assert(seen==(ALL_BUNDLED^ALL_CLASSIC));
        assert(!fake.destroy && fake.starts==1 && fake.connects==1 && state().file_frees);
        kui_music_shutdown();
    }
    puts("PASS audible titles, gain and progress, ADPCM byte continuity through Classic, repeat, NeXT sequential and shuffled rotations");
}
/* With storage busy, a single ready song wraps in place. If a preload
 * arrives after that wrap was submitted it may only affect the next join. */
static void late_preload(void) {
    reset(1);fake.bundled_adpcm=true;init_classic();kui_music_set_config(true,50);
    oracle.next=0;
    assert(kui_music_load(0,cancel) && state().next_index==1);
    unsigned reads=fake.reads;
    while(fake_time-oracle.start_ms<23000u) {fake_time+=32;kui_music_service();}
    assert(fake.reads==reads && fake.starts==1 && oracle.wraps==1 && state().next_index==0);
    assert(kui_music_cache_menu_mounted(1,cancel) && state().next_index==0);
    while(fake_time-oracle.start_ms<24300u) {fake_time+=32;kui_music_service();}
    assert(state().current_index==0 && state().next_index==1 && state().elapsed_ms<400u);
    play_boundary(0,1,oracle.start_ms+48000u);
    kui_music_shutdown();
}
/* A foreground action cancels the first song's read. The bytes read so far
 * stay held, and the next preload of the same song continues from them; a
 * different song, a cache release or a failed read frees them. */
static void resume_cancelled_read(void) {
    reset(1);fake.bundled_adpcm=true;init_classic();kui_music_set_config(true,50);
    const unsigned chunks=(unsigned)((tracks[0].size+32767u)/32768u);
    assert(chunks>=4u);
    unsigned reads=fake.reads,opens=fake.opens;
    fake.cancel_after_reads=reads+2u;
    assert(!kui_music_cache_menu(0,cancel));fake.cancel_after_reads=0;
    assert(fake.reads==reads+2u && state().loading_bytes==tracks[0].size && !state().cached_mask);
    allocations_match();
    unsigned allocations=state().file_allocations;
    fake.cancel_after_reads=fake.reads+1u;
    assert(!kui_music_cache_menu(0,cancel));fake.cancel_after_reads=0;
    assert(fake.reads==reads+3u && fake.seeks==1u && state().loading_bytes==tracks[0].size);
    oracle.next=0;
    assert(kui_music_load(0,cancel) && state().adpcm && state().current_index==0);
    /* Only the remaining chunks were read; no second buffer was taken. */
    assert(fake.reads==reads+chunks && fake.seeks==2u && fake.opens==opens+3u);
    assert(state().file_allocations==allocations && !state().loading_bytes);
    allocations_match();
    /* Another song's load frees a held partial read. */
    fake.cancel_after_reads=fake.reads+1u;
    assert(!kui_music_cache_menu(1,cancel));fake.cancel_after_reads=0;
    assert(state().loading_bytes==tracks[1].size);
    assert(kui_music_cache_menu(2,cancel) && !state().loading_bytes);allocations_match();
    /* A failed read frees it; the next load starts from the beginning. */
    fake.cancel_after_reads=fake.reads+1u;
    assert(!kui_music_cache_menu(1,cancel));fake.cancel_after_reads=0;
    fake.short_read=true;assert(!kui_music_cache_menu(1,cancel));fake.short_read=false;
    assert(!state().loading_bytes);allocations_match();
    unsigned seeks=fake.seeks;assert(kui_music_cache_menu(1,cancel) && fake.seeks==seeks);
    /* A launch's cache release frees it too. */
    fake.cancel_after_reads=fake.reads+1u;
    assert(!kui_music_cache_menu(3,cancel));fake.cancel_after_reads=0;
    assert(state().loading_bytes==tracks[3].size);
    kui_music_clear_cache();assert(!state().loading_bytes && !state().cache_bytes);allocations_match();
    /* A held partial read is freed at shutdown. */
    fake.cancel_after_reads=fake.reads+1u;
    assert(!kui_music_cache_menu(4,cancel));fake.cancel_after_reads=0;
    kui_music_shutdown();
    puts("PASS a cancelled song read continues from its bytes, and is freed by another song, a failure, release and shutdown");
}
static void protect_queued_song(void) {
    reset(1);fake.bundled_adpcm=true;kui_music_init(log_line);kui_music_set_config(true,50);
    unsigned current=KUI_MUSIC_CLASSIC;
    oracle.next=current;
    assert(kui_music_load(current,cancel) && kui_music_cache_menu(current+1,cancel));
    oracle.follow=current+1;
    assert(kui_music_cache_menu(0,cancel));
    while(fake_time-oracle.start_ms<119000u) {fake_time+=32;kui_music_service();}
    struct kui_music_status s=state();
    assert(oracle.wraps==1 && s.current_index==current && s.next_index==current+1);
    /* The audible and already-submitted tracks together exceed 2 MiB. No
     * eviction can make this 6 MiB replacement fit until the handoff. */
    assert(s.cached_mask&1u);
    source(1,KUI_MUSIC_CUSTOM_MAX-44u);
    unsigned reads=fake.reads;
    assert(!kui_music_load_path("/Music/test.wav","Too large",cancel));
    assert(state().cached_mask==s.cached_mask && state().file_frees==s.file_frees && fake.reads==reads);
    kui_music_pause();kui_music_resume();
    assert(state().current_index==current && state().elapsed_ms==0 && fake.starts==2);
    assert(kui_music_set_playlist(KUI_MUSIC_ALL,KUI_MUSIC_SEQUENCE));
    assert(kui_music_next_index(HARBOR,1)==current && kui_music_next_index(current,-1)==HARBOR);
    assert(kui_music_next_index(KUI_MUSIC_TRACKS-1,1)==0);
    allocations_match();kui_music_shutdown();
}
static void stereo_and_native(void) {
    static const int16_t samples[5000]={0};
    reset(1);fake.bundled_adpcm=true;init_classic();kui_music_set_config(true,50);
    oracle.next=0;
    assert(kui_music_load(0,cancel) && state().adpcm);
    fake.ogg_file=ogg_stereo;fake.size=sizeof(ogg_stereo);
    assert(kui_music_load_path("/Music/test.ogg","Stereo song",cancel));
    assert(state().playing && state().compressed && state().sample_rate==44100u);
    assert(state().duration_ms==500u && fake.init_channels==2);
    /* Two channels: the queue lock was released before the gain was sent, and
     * the stream does not stay at the start command's full volume. */
    assert(fake.stereo && !fake.queue_lock && fake.volume==kui_music_aica_volume(50));
    unsigned inits=fake.init,reads=fake.reads;
    assert(kui_music_preview_play(samples,5000,16000,cancel));
    assert(fake.init==inits && fake.preview.active);
    assert(kui_music_select_cached(0) && !fake.preview.active && fake.init_channels==1);
    assert(kui_music_select_cached(KUI_MUSIC_CUSTOM_INDEX) && fake.init_channels==2);
    assert(state().playing && fake.reads==reads);
    assert(!fake.queue_lock && fake.volume==kui_music_aica_volume(50));
#ifdef KUI_MUSIC_ALLOC_TEST
    /* An unavailable PCM DMA buffer must stop cleanly. Retrying a cached
     * selection after memory pressure subsides requires no card reads. */
    kui_music_pause();
    assert(!heap.scratch);heap.fail_at=1;kui_music_resume();
    assert(!heap.fail_at && !state().playing && !heap.scratch && !fake.active);
    assert(kui_music_select_cached(KUI_MUSIC_CUSTOM_INDEX) && state().playing);
    assert(fake.reads==reads && heap.scratch);
#endif
    kui_music_shutdown();
    puts("PASS stereo custom Ogg, mono preview, native stream reconfiguration and PCM allocation recovery");
}
static void old_card_and_silence(void) {
    reset(1);kui_music_init(log_line);kui_music_set_config(true,40);
    for(unsigned i=KUI_MUSIC_CLASSIC;i<KUI_MUSIC_TRACKS;i++)
        assert(!kui_music_cache_menu(i,cancel));
    assert(state().missing_mask==(ALL_BUNDLED^ALL_CLASSIC));
    assert(kui_music_next_index(KUI_MUSIC_TRACKS-1u,1)==0);
    assert(kui_music_load(0,cancel) && played_pcm());
    unsigned reads=fake.reads,opens=fake.opens,polls=fake.polls,starts=fake.starts;
    kui_music_set_config(true,0);
    for(unsigned j=0;j<100;j++) {fake_time+=32;kui_music_service();}
    assert(state().loaded && !state().playing && !fake.active && !kui_music_preview_enabled());
    assert(fake.polls==polls && fake.reads==reads && fake.opens==opens && fake.starts==starts);
#ifdef KUI_MUSIC_ALLOC_TEST
    assert(!heap.scratch);
#endif
    kui_music_set_config(true,40);assert(state().playing && fake.starts==starts+1);
    kui_music_set_config(true,0);kui_music_pause();kui_music_set_config(true,40);
    assert(!state().playing && !fake.active);
    kui_music_resume();assert(state().playing);
    kui_music_pause();kui_music_set_config(true,0);kui_music_set_config(true,40);
    assert(!state().playing && fake.reads==reads && fake.opens==opens);
    kui_music_shutdown();
    puts("PASS old-card fallback, true zero-volume suspension and explicit Stop");
}
/* The next song of a folder: the old song plays until the new file is known
 * to be open and of a good size, and the two are never in RAM together. */
static void folder_song(void) {
    reset(1);init_classic();kui_music_set_config(true,20);
    for(unsigned i=0;i<3u;i++) assert(kui_music_cache_menu(i,cancel));
    source(1,5u*1024u*1024u);assert(kui_music_load_path("/Music/test.wav","One",cancel));
    /* The song's end is counted, and only a selection starts the count anew. */
    uint32_t duration=state().duration_ms;assert(duration>1000u);
    fake_time+=duration-32u;kui_music_service();assert(!state().loops);
    fake_time+=64u;kui_music_service();assert(state().loops==1u && state().elapsed_ms==32u && state().playing);
    kui_music_pause();kui_music_resume();assert(state().loops==1u);
    unsigned connects=fake.connects,closes=fake.closes;bool unplayable=true;
#ifdef KUI_MUSIC_ALLOC_TEST
    heap.high=0;
#endif
    source(1,6u*1024u*1024u-44u);unsigned alloc=fake.alloc;
    assert(kui_music_load_alone("/Music/test.wav","Two",cancel,&unplayable) && !unplayable);
    assert(state().playing && !strcmp(state().title,"Two") && !state().loops && fake.alloc==alloc+1u);
    assert(state().cache_bytes==KUI_MUSIC_CUSTOM_MAX && state().cached_mask==1u<<KUI_MUSIC_CUSTOM_INDEX);
    assert(fake.connects==connects && fake.closes==closes+1u);
#ifdef KUI_MUSIC_ALLOC_TEST
    assert(heap.high==KUI_MUSIC_CUSTOM_MAX && heap.bytes==KUI_MUSIC_CUSTOM_MAX);
#endif
    /* Gone, too large, or cancelled before the read: the song plays on. */
    fake.missing=true;
    assert(!kui_music_load_alone("/Music/test.wav","Gone",cancel,&unplayable) && unplayable);
    fake.missing=false;fake.advertised_size=KUI_MUSIC_CUSTOM_MAX+1u;
    assert(!kui_music_load_alone("/Music/test.wav","Large",cancel,&unplayable) && unplayable);
    fake.advertised_size=0;fake.cancel=true;
    assert(!kui_music_load_alone("/Music/test.wav","Stopped",cancel,&unplayable) && !unplayable);
    fake.cancel=false;assert(state().playing && !strcmp(state().title,"Two"));
    /* No song for this player, or a failed read: no song is left. */
    fake.header[20]=3;
    assert(!kui_music_load_alone("/Music/test.wav","Damaged",cancel,&unplayable) && unplayable);
    assert(!state().loaded && !state().playing && !state().cache_bytes && state().problem);
#ifdef KUI_MUSIC_ALLOC_TEST
    assert(!heap.bytes && !heap.scratch);
#endif
    source(1,70000u);fake.short_read=true;
    assert(!kui_music_load_alone("/Music/test.wav","Read error",cancel,&unplayable) && !unplayable);
    fake.short_read=false;fake.ogg_file=ogg_mono;fake.size=sizeof(ogg_mono);
    assert(kui_music_load_alone("/Music/test.ogg","Ogg",cancel,&unplayable));
    assert(state().playing && state().compressed && state().cache_bytes==sizeof(ogg_mono)+ARENA_BYTES);
    /* A second Ogg: one file and one decoder arena at any moment. */
#ifdef KUI_MUSIC_ALLOC_TEST
    heap.high=0;
#endif
    assert(kui_music_load_alone("/Music/test.ogg","Ogg 2",cancel,&unplayable) && state().playing);
#ifdef KUI_MUSIC_ALLOC_TEST
    assert(heap.high==sizeof(ogg_mono)+ARENA_BYTES);
#endif
    kui_music_shutdown();
}
int main(void) {
    bundled_adpcm();automatic_playlist();late_preload();resume_cancelled_read();protect_queued_song();stereo_and_native();old_card_and_silence();
#if KUI_SCI2_STORAGE_GUI
    capture_playback();
#endif
    preview_playback();
    for(unsigned channels=1;channels<=2;channels++) {
        reset(channels);init_classic();assert(!fake.connects && !fake.init);
        kui_music_set_config(true,30);assert(!fake.connects && !fake.init);
        assert(kui_music_load(0,cancel));
        assert(state().loaded && state().playing && state().current_index==0 && state().pcm_bytes==70000);
        assert(fake.disconnects==1 && fake.unmounts==1 && fake.closes==1 && fake.volume==76);
        unsigned reads=fake.reads;
        for(unsigned i=0;i<20;i++) kui_music_service();
        assert(fake.reads==reads && fake.connects==1);
        /* Background preload doesn't interrupt the old song; all five can be
         * selected during a rip without making even one filesystem call. */
        unsigned starts=fake.starts,destroy=fake.destroy;
        for(unsigned i=1;i<LEGACY_TRACKS;i++) assert(kui_music_cache_menu(i,cancel));
        assert(!kui_music_cache_menu(HARBOR,cancel) && state().missing_mask==1u<<HARBOR);
        assert(state().cached_mask==31u && state().current_index==0 && fake.starts==starts && fake.destroy==destroy);
        reads=fake.reads;unsigned connects=fake.connects;
        unsigned wanted=99;assert(kui_music_step_cached(-1,&wanted) && wanted==4 && state().current_index==4);
        assert(kui_music_step_cached(1,&wanted) && wanted==0);
        assert(kui_music_select_cached(3) && state().current_index==3);
        assert(fake.reads==reads && fake.connects==connects);
        kui_music_set_config(true,50);assert(fake.volume==127);
        kui_music_pause();assert(!state().playing && state().paused && !fake.active);
        unsigned polls=fake.polls;kui_music_service();assert(fake.polls==polls);
        kui_music_resume();assert(state().playing && fake.reads==reads && fake.connects==connects);
        kui_music_set_config(false,50);assert(!state().playing && state().loaded && !state().paused);
        kui_music_resume();assert(!state().playing);kui_music_set_config(true,500);kui_music_resume();assert(fake.volume==255);
        assert(state().playing && !state().problem);
        fake.poll_error=true;kui_music_service();assert(!state().playing && strstr(state().message,"playback error") && state().problem);
        unsigned allocations=fake.alloc;
        for(unsigned i=0;i<10;i++) {kui_music_resume();kui_music_service();}
        assert(fake.alloc==allocations);
        fake.poll_error=false;assert(kui_music_select_cached(state().current_index));
        assert(state().playing && fake.alloc==allocations+1u);
        kui_music_shutdown();assert(!state().loaded && !fake.active && fake.shutdown==1);
    }
    for(unsigned fault=0;fault<8;fault++) {
        reset(1);init_classic();kui_music_set_config(true,15);
        assert(kui_music_load(0,cancel));unsigned starts=fake.starts,destroy=fake.destroy;
        if(fault==0) fake.cancel=true;
        if(fault==1) fake.cancel_after_reads=fake.reads+1;
        if(fault==2) fake.missing=true;
        if(fault==3) fake.short_read=true;
        if(fault==4) fake.advertised_size=KUI_MUSIC_FILE_MAX+1u;
        if(fault==5) fake.close_error=true;
        if(fault==6) fake.unmount_error=true;
        if(fault==7) fake.header[20]=3;
        assert(!kui_music_load(1,cancel));
        /* Only an absent file marks a song missing, never a failed load. */
        assert(state().missing_mask==(fault==2?1u<<1:0u));
        assert(state().invalid_mask==((fault==4 || fault==7)?1u<<1:0u));
        assert(state().loaded && state().playing && state().current_index==0 && fake.starts==starts && fake.destroy==destroy);
        unsigned connects=fake.connects;for(unsigned i=0;i<5;i++) kui_music_service();
        assert(fake.connects==connects);kui_music_shutdown();
    }
    reset(1);init_classic();kui_music_set_config(true,15);
    assert(kui_music_load(0,cancel));source(2,3u*1024u*1024u);
    assert(kui_music_load_path("/Music/test.wav","Long song",cancel));
    assert(state().playing && state().current_index==KUI_MUSIC_CUSTOM_INDEX && state().pcm_bytes==3u*1024u*1024u);
    assert(!strcmp(state().title,"Long song"));unsigned reads=fake.reads;
    for(unsigned i=0;i<20;i++) kui_music_service();
    assert(fake.reads==reads);
    /* 6 MiB plus retained 3 MiB cannot exceed the staging-inclusive budget. */
    struct kui_music_status before=state();
    source(1,KUI_MUSIC_CUSTOM_MAX-44u);assert(!kui_music_load_path("/Music/test.wav","Too much staging",cancel));
    assert(state().playing && !strcmp(state().title,"Long song") && state().cache_bytes<=KUI_MUSIC_CACHE_MAX);
    /* Impossible staging must fail BEFORE evicting an unrelated cached song. */
    assert(state().cache_bytes==before.cache_bytes && state().cached_mask==before.cached_mask);
    assert(state().file_frees==before.file_frees && state().file_allocations==before.file_allocations);
    assert(kui_music_load(0,cancel) && fake.reads==reads && played_pcm());
    kui_music_shutdown();
    reset(1);init_classic();kui_music_set_config(true,15);source(1,KUI_MUSIC_CUSTOM_MAX-44u);
    assert(kui_music_load_path("/Music/test.wav","Six MiB",cancel));assert(state().cache_bytes==KUI_MUSIC_CUSTOM_MAX);
    assert(!kui_music_select_cached(4));unsigned wanted=99;
    assert(!kui_music_step_cached(1,&wanted) && wanted==0);
    kui_music_shutdown();
    reset(1);init_classic();assert(!kui_music_load(KUI_MUSIC_TRACKS,cancel));
    assert(!kui_music_load_path("relative.wav","Bad",cancel));kui_music_shutdown();
    reset(1);init_classic();kui_music_set_config(true,15);fake.init_error=true;
    assert(kui_music_load(0,cancel));assert(!state().playing && fake.shutdown==1);
    for(unsigned i=0;i<10;i++) kui_music_resume();
    assert(fake.init==1);
    fake.init_error=false;kui_music_set_config(true,15);fake.alloc_error=true;kui_music_resume();
    assert(!state().playing);unsigned allocations=fake.alloc;fake.alloc_error=false;kui_music_resume();assert(fake.alloc==allocations);
    kui_music_set_config(true,15);kui_music_resume();assert(state().playing);kui_music_shutdown();
#ifdef KUI_ON_CONSOLE
    reset(1);thread_fail=true;init_classic();kui_music_set_config(true,15);
    assert(kui_music_load(0,cancel));assert(!state().playing && strstr(state().message,"Audio service unavailable"));
    assert(!fake.init && !thread_live);kui_music_shutdown();thread_fail=false;
#endif
    cache_churn();compressed_music();bundled_ogg();missing_songs();silent_reason();
    replacement_interleave();ui_status_during_refill();shared_mount_preload();nonblocking_requests();folder_song();
    puts("PASS background music: independent polling, no playback I/O, preserved replacements, 1000 cached switches, 300 replacements/failures, exact 8MiB staging budget, allocation cleanup, replacement/resume interleaving, bundled Oggs sharing one decoder arena, 1.5 WAV fallback, missing songs skipped, shared-mount preload, nonblocking song requests");return 0;
}
