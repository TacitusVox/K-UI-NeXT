/* SPDX-License-Identifier: GPL-3.0-only */
#include "kui/music.h"
#include "kui/wav.h"
#include "kui/music_ogg.h"
#include "music_adpcm.h"
#include "platform.h"
#include "storage_session.h"
#include <dc/sound/stream.h>
#include <dc/sound/sound.h>
#if KUI_SCI2_STORAGE_GUI
#include <kos/sem.h>
#endif
#include <kos/timer.h>
#ifdef KUI_ON_CONSOLE
#include <kos/mutex.h>
#include <kos/thread.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* At 44.1 kHz stereo this gives about 740 ms of queued audio. The callback
 * copies RAM only, leaving the single SD/optical worker free to run captures. */
#define MUSIC_STREAM_BYTES 65536u
#define PREVIEW_STREAM_BYTES 8192u
/* Pinned KOS fills at most half the per-channel size, for at most
 * two channels. Both DMA sources stay aligned and independently owned. */
#define MUSIC_CALLBACK_BYTES MUSIC_STREAM_BYTES
#define ADPCM_STREAM_BYTES 28672u
/* How often the audio worker polls the stream. Each poll reads the sound
 * chip's play position over the G2 bus, which holds the SH-4's bus long
 * enough to make an FTP upload's DMA read from the W5500 fall behind and
 * be tried again (w5500_sci.c): at 8 ms that cost uploads with music on a
 * quarter of their DMA pieces. KOS refills only once half the buffer has
 * played (at least 340 ms at 48 kHz), so a refill still starts with over
 * 300 ms of audio queued. */
#define MUSIC_POLL_MS 32u
#define MUSIC_SLOTS (KUI_MUSIC_TRACKS+1u)
/* One decoder arena, plus 16-byte alignment slack, serves whichever cached
 * Ogg is selected. Unselected Oggs retain only their compressed bytes. */
#define MUSIC_ARENA_BYTES (KUI_OGG_WORKSPACE_BYTES+15u)
static const char *const titles[KUI_MUSIC_TRACKS]={
    "After Hours","Neon Circuit","Orbital Drift","Midnight Vector","Chrome Horizon","Harbor Lights",
    "Midnight Express","Shibuya Rain","Electric Summer","Last Train Home",
    "Satellite Dreams","Neon Coast","Circuit Breaker","Blue Hour",
    "Breakwater","Player Two","Rain Check","Afterimage","Daybreak Run","Glass Elevator"};
/* Keep the new files distinct from each older installation. An absent
 * ADPCM file falls back to Ogg, then to the original 1.5 PCM recording. */
static const char *const adpcm_files[KUI_MUSIC_TRACKS]={
    "menu-aica.wav","neon-circuit-aica.wav","orbital-drift-aica.wav",
    "midnight-vector-aica.wav","chrome-horizon-aica.wav","harbor-lights-aica.wav",
    "midnight-express-aica.wav","shibuya-rain-aica.wav","electric-summer-aica.wav","last-train-home-aica.wav",
    "satellite-dreams-aica.wav","neon-coast-aica.wav","circuit-breaker-aica.wav","blue-hour-aica.wav",
    "breakwater-aica.wav","player-two-aica.wav","rain-check-aica.wav","afterimage-aica.wav",
    "daybreak-run-aica.wav","glass-elevator-aica.wav"};
static const char *const files[KUI_MUSIC_CLASSIC]={
    "menu.ogg","neon-circuit.ogg","orbital-drift.ogg","midnight-vector.ogg","chrome-horizon.ogg",
    "harbor-lights.ogg"};
static const char *const legacy_files[KUI_MUSIC_CLASSIC]={
    "menu.wav","neon-circuit.wav","orbital-drift.wav","midnight-vector.wav","chrome-horizon.wav",NULL};
enum music_format { MUSIC_PCM16, MUSIC_VORBIS, MUSIC_AICA };
struct cached_track {uint8_t *file;size_t size;struct kui_wav wav;enum music_format format;char title[40];};
static struct {
    struct kui_music_status status;
    kui_log_fn log;
    struct cached_track tracks[MUSIC_SLOTS];
    struct kui_pcm_loop loop;
    /* The selected Ogg's decoder, inside arena. The arena is retained while
     * any cached song is an Ogg, so reselection never allocates. */
    struct kui_ogg ogg;
    uint8_t *arena;
    snd_stream_hnd_t stream;
    bool audio_initialized,playback_failed,thread_stop,preview_suspended;
    unsigned next_buffer,stream_channels,feed_index;
    uint32_t started_ms;
    bool muted,queued;
    uint8_t *pcm_buffers;
    /* A bundled ADPCM read that a foreground action cancelled. The bytes
     * already read stay in RAM (counted in loading_bytes) so the next idle
     * preload of the same song continues where it stopped instead of reading
     * the whole song again. Only this one song is held. */
    struct {uint8_t *file;size_t size,at;uint32_t crc;DWORD sclust;unsigned index;} partial;
#if KUI_SCI2_STORAGE_GUI
    uint32_t last_poll_ms;
    bool poll_valid;
#endif
#ifdef KUI_ON_CONSOLE
    kthread_t *thread;
#endif
} music={.stream=SND_STREAM_INVALID};
#ifdef KUI_ON_CONSOLE
static mutex_t audio_lock=MUTEX_INITIALIZER;
static void lock_audio(void) {mutex_lock(&audio_lock);}
static void unlock_audio(void) {mutex_unlock(&audio_lock);}
#else
static void lock_audio(void) {}
static void unlock_audio(void) {}
#endif
#if KUI_SCI2_STORAGE_GUI
/* A waiting refill gets the next turn between wide SCI2 reads. Neither
 * side takes this permit under audio_lock. The sound chip keeps playing
 * queued PCM. Short G2-guarded sessions and SD programming waits do not
 * take it. This serializes KOS polling, not asynchronous AICA DMA. */
static semaphore_t rx_window=SEM_INITIALIZER(1);
bool kui_music_rx_begin(void) {return sem_wait(&rx_window)==0;}
void kui_music_rx_end(void) {sem_signal(&rx_window);}

/* One capture/verify job at a time. Only touch these counters under the
 * audio mutex. A service gap is diagnostic evidence, not an underrun. */
static struct {
    bool active;
    uint32_t last_ms,max_gap,polls,fills;
} capture_audio;
static void sample_gap(void) {
    uint32_t now=(uint32_t)timer_ms_gettime64();
    uint32_t gap=now-capture_audio.last_ms;
    if(gap>capture_audio.max_gap) capture_audio.max_gap=gap;
    capture_audio.last_ms=now;
}
void kui_music_capture_begin(void) {
    lock_audio();
    memset(&capture_audio,0,sizeof(capture_audio));
    capture_audio.active=music.status.playing;
    music.poll_valid=false;
    capture_audio.last_ms=(uint32_t)timer_ms_gettime64();
    const char *source=!music.status.playing?"off":music.status.adpcm?"ADPCM":music.status.compressed?"Ogg":"PCM";
    unlock_audio();
    kui_log("Capture music: %s",source);
}
void kui_music_capture_end(bool halted) {
    lock_audio();
    bool active=capture_audio.active,playing=music.status.playing;
    if(active && playing) sample_gap();
    capture_audio.active=false;
    uint32_t polls=capture_audio.polls,fills=capture_audio.fills,gap=capture_audio.max_gap;
    unlock_audio();
    if(halted && playing) kui_music_pause();
    if(active) kui_log("Music %s polls=%lu fills=%lu max gap=%lums",
        halted?"halted":playing?"playing":"stopped",
        (unsigned long)polls,(unsigned long)fills,(unsigned long)gap);
}
#endif

/* Control-thread song requests. One writer, one reader (the audio service,
 * under audio_lock); aligned word accesses only, so the control thread never
 * waits for the audio mutex. The writer zeroes the number while it changes
 * the index; the reader accepts an index only when the number it read before
 * and after the index is the same nonzero value. */
static volatile unsigned request_index,request_number;
static unsigned request_seen;
/* Called only by explicit controls, under audio_lock. The UI remains the
 * sole writer of the mailbox. Do not discard a newer request in the stream
 * teardown inside select_locked: the UI can already have queued it. */
static void supersede_request_locked(void) {request_seen=request_number;}
/* KOS requests the next callback before draining the preceding transfer. */
static _Alignas(32) uint8_t callback_data[2][ADPCM_STREAM_BYTES/2u];
/* A separate AICA stream preserves the selected song's decoder position. The
 * pinned KOS polls at most half a channel buffer per refill and may still be
 * transferring the previous callback when it asks for the next one. */
static struct {
    snd_stream_hnd_t stream;
    const int16_t *samples;
    size_t remaining;
    kui_cancel_fn cancel;
    uint8_t *buffers;
    unsigned next;
} preview = {.stream=SND_STREAM_INVALID};

static void *preview_data(snd_stream_hnd_t hnd, int requested, int *received) {
    (void)hnd;
    *received=0;
    if(requested<=0 || requested%2 || (unsigned)requested>PREVIEW_STREAM_BYTES/2) return NULL;
    size_t count=(unsigned)requested/sizeof(int16_t);
    if(count>preview.remaining) count=preview.remaining;
    uintptr_t aligned=((uintptr_t)preview.buffers+31u)&~(uintptr_t)31u;
    uint8_t *out=(uint8_t *)aligned+preview.next*(PREVIEW_STREAM_BYTES/2);
    preview.next^=1u;
    size_t bytes=count*sizeof(int16_t);
    memcpy(out,preview.samples,bytes);
    memset(out+bytes,0,(size_t)requested-bytes);
    preview.samples+=count;
    preview.remaining-=count;
    *received=requested;
    return out;
}
static void set_song_gain_locked(void) {
    if(music.stream==SND_STREAM_INVALID) return;
    unsigned gain=kui_music_aica_volume(music.status.volume);
    /* The Classic files predate NeXT's -21 LUFS mastering. Keep their
     * checksums and correct only the known recordings, never custom songs. */
    if(music.status.adpcm && music.status.current_index<KUI_MUSIC_CLASSIC) {
        static const uint8_t percent[KUI_MUSIC_CLASSIC]={92,107,92,122,104,79};
        gain=(gain*percent[music.status.current_index]+50u)/100u;
        if(gain>255u) gain=255u;
    }
    if(preview.stream!=SND_STREAM_INVALID) gain/=4;
    snd_stream_volume(music.stream,(int)gain);
}
static void preview_stop_locked(void) {
    if(preview.stream==SND_STREAM_INVALID) return;
    snd_stream_destroy(preview.stream);
    preview.stream=SND_STREAM_INVALID;
    free(preview.buffers);
    preview.buffers=NULL;
    preview.samples=NULL;
    preview.remaining=0;
    preview.cancel=NULL;
    set_song_gain_locked();
}
void kui_music_preview_stop(void) {
    lock_audio();
    preview_stop_locked();
    unlock_audio();
}
static bool preview_enabled_locked(void) {
#ifdef KUI_ON_CONSOLE
    if(!music.thread) return false;
#endif
    return music.status.enabled && music.status.volume && !music.status.paused && !music.preview_suspended;
}
bool kui_music_preview_enabled(void) {
    lock_audio();
    bool enabled=preview_enabled_locked();
    unlock_audio();
    return enabled;
}
static bool initialize_streams_locked(unsigned channels) {
    /* Only reconfigure after the previous streams have drained. A mono
     * preview can also share an active stereo configuration. */
    if(music.audio_initialized) {
        if(music.stream!=SND_STREAM_INVALID || preview.stream!=SND_STREAM_INVALID)
            return channels<=music.stream_channels;
        if(music.stream_channels==channels) return true;
        snd_stream_shutdown();
        music.audio_initialized=false;
    }
    if(snd_stream_init_ex(channels,channels==2u?MUSIC_STREAM_BYTES:0u)<0) {
        snd_stream_shutdown();
        return false;
    }
    music.stream_channels=channels;
    music.audio_initialized=true;
    return true;
}
bool kui_music_preview_play(const int16_t *samples, size_t count, unsigned rate, kui_cancel_fn cancel) {
    lock_audio();
    preview_stop_locked();
    if(!samples || !count || !rate || !preview_enabled_locked() || (cancel && cancel()) ||
       !initialize_streams_locked(1)) {
        unlock_audio();
        return false;
    }
    /* KOS allocates max_channels * bufsize even for a mono stream, and its
     * snd_stream_alloc does not reject a failed SPU allocation. */
    if(snd_mem_available()<music.stream_channels*PREVIEW_STREAM_BYTES ||
       !(preview.buffers=malloc(PREVIEW_STREAM_BYTES+31u))) {
        unlock_audio();
        return false;
    }
    preview.stream=snd_stream_alloc(preview_data,PREVIEW_STREAM_BYTES);
    if(preview.stream==SND_STREAM_INVALID) {
        free(preview.buffers);
        preview.buffers=NULL;
        unlock_audio();
        return false;
    }
    preview.samples=samples;
    preview.remaining=count;
    preview.cancel=cancel;
    preview.next=0;
    snd_stream_queue_enable(preview.stream);
    snd_stream_start(preview.stream,rate,0);
    snd_stream_volume(preview.stream,(int)kui_music_aica_volume(music.status.volume));
    snd_stream_queue_go(preview.stream);
    snd_stream_queue_disable(preview.stream);
    set_song_gain_locked();
    unlock_audio();
    return true;
}
static void notice_locked(const char *text) {
    snprintf(music.status.message,sizeof(music.status.message),"%s",text);
    music.status.problem=false;
}
static void problem_locked(const char *text) {notice_locked(text);music.status.problem=true;}
static void report(const char *text) {
    lock_audio();notice_locked(text);
    /* With a song still loaded, a failed load is not why the menu is silent. */
    music.status.problem=(!music.status.loaded || music.playback_failed) &&
        strncmp(text,"Load cancelled",14) && !kui_storage_session_stopped(text);
    kui_log_fn log=music.log;unlock_audio();
    if(log) log("Music: %s",text);
}
const char *kui_music_track_name(unsigned index) {return index<KUI_MUSIC_TRACKS?titles[index]:"Selected song";}
const char *kui_music_track_file(unsigned index) {return index<KUI_MUSIC_TRACKS?adpcm_files[index]:NULL;}
void kui_music_status_copy(struct kui_music_status *out) {
    if(!out) return;
    lock_audio();*out=music.status;unlock_audio();
}
bool kui_music_status_try_copy(struct kui_music_status *out) {
    if(!out) return false;
#ifdef KUI_ON_CONSOLE
    if(mutex_trylock(&audio_lock)<0) return false;
#endif
    *out=music.status;unlock_audio();return true;
}
void kui_music_log_stats(const char *reason) {
    struct kui_music_status s;
    lock_audio();s=music.status;kui_log_fn log=music.log;unlock_audio();
    if(!log) return;
    log("Music RAM [%s]: cached=%lu (decoder %lu) loading=%lu peak files=%lu budget=%u bytes",
        reason?reason:"snapshot",(unsigned long)s.cache_bytes,(unsigned long)s.decoder_bytes,
        (unsigned long)s.loading_bytes,(unsigned long)s.peak_file_bytes,KUI_MUSIC_CACHE_MAX);
    log("Music file allocations=%lu frees=%lu cached mask=0x%x missing mask=0x%x; Stop/mute retains cache",
        (unsigned long)s.file_allocations,(unsigned long)s.file_frees,s.cached_mask,s.missing_mask);
}
const struct kui_music_status *kui_music_status(void) {
    static struct kui_music_status snapshot;kui_music_status_copy(&snapshot);return &snapshot;
}
/* A shuffle is a permutation, so previous and next are inverses even when
 * the GUI has issued several requests before the audio worker gets a turn. */
static void order_locked(void) {
    struct kui_music_status *s=&music.status;
    for(unsigned i=0;i<KUI_MUSIC_TRACKS;i++) s->order[i]=(uint8_t)i;
    if(s->mode!=KUI_MUSIC_SHUFFLE) return;
    uint32_t seed=(uint32_t)timer_ms_gettime64()|1u;
    for(unsigned i=KUI_MUSIC_TRACKS-1;i;i--) {
        seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
        unsigned j=seed%(i+1u);
        uint8_t tmp=s->order[i];s->order[i]=s->order[j];s->order[j]=tmp;
    }
}
static unsigned available(const struct kui_music_status *s) {
    const unsigned all=(1u<<KUI_MUSIC_TRACKS)-1u,classic=(1u<<KUI_MUSIC_CLASSIC)-1u;
    unsigned mask=all&~(s->missing_mask|s->invalid_mask);
    if(s->collection==KUI_MUSIC_ORIGINAL) return mask&classic;
    /* A card with only the original six can still play at first boot. */
    if(s->collection==KUI_MUSIC_NEXT && (mask&~classic)) return mask&~classic;
    return mask;
}
static unsigned walk(const struct kui_music_status *s,unsigned mask,unsigned current,int direction) {
    unsigned at=KUI_MUSIC_CUSTOM_INDEX;
    for(unsigned i=0;i<KUI_MUSIC_TRACKS;i++)
        if(s->order[i]==current) {at=i;break;}
    for(unsigned i=0;i<MUSIC_SLOTS;i++) {
        at=direction<0?(at?at-1u:MUSIC_SLOTS-1u):(at+1u)%MUSIC_SLOTS;
        unsigned index=at==KUI_MUSIC_CUSTOM_INDEX?at:s->order[at];
        if(index<MUSIC_SLOTS && (mask&(1u<<index))) return index;
    }
    return current;
}
/* A skipped song is still a choice when nothing else is left. */
static unsigned step(const struct kui_music_status *s,unsigned mask,unsigned current,int direction) {
    unsigned next=walk(s,mask&~s->skipped_mask,current,direction);
    return next==current?walk(s,mask,current,direction):next;
}
unsigned kui_music_next_index_in(const struct kui_music_status *s,unsigned current,int direction) {
    if(!s) return current;
    return step(s,available(s)|(s->cached_mask&(1u<<KUI_MUSIC_CUSTOM_INDEX)),current,direction);
}
/* Kept over kui_music_init, so the menu music that returns after a program
 * asks for the same song as this start did. */
static uint32_t first_seed;
/* Before anything has played: one of the songs that can play, by the seed. */
static unsigned first_locked(const struct kui_music_status *s) {
    unsigned mask=available(s)&~s->skipped_mask,count=0;
    for(unsigned i=0;i<KUI_MUSIC_TRACKS;i++) count+=mask>>i&1u;
    if(!first_seed || !count) return step(s,available(s),KUI_MUSIC_CUSTOM_INDEX,1);
    unsigned pick=first_seed%count;
    for(unsigned i=0;i<KUI_MUSIC_TRACKS;i++)
        if((mask>>i&1u) && !pick--) return i;
    return KUI_MUSIC_CUSTOM_INDEX;
}
static void update_next_locked(void) {
    struct kui_music_status *s=&music.status;
    unsigned next=s->current_index;
    if(music.queued) next=music.feed_index;
    else if(!s->loaded) next=first_locked(s);
    else if(s->adpcm && s->mode!=KUI_MUSIC_REPEAT) next=walk(s,available(s)&~s->skipped_mask,s->current_index,1);
    s->next_index=next;
    const char *title=next<KUI_MUSIC_TRACKS?titles[next]:s->title;
    memcpy(s->next_title,title,strlen(title)+1u);
}
void kui_music_first_song(uint32_t seed) {
    /* Spread the seed: two starts a second apart must not pick neighbours. */
    if(seed) {
        seed^=seed>>16;seed*=0x7feb352du;seed^=seed>>15;seed*=0x846ca68bu;seed^=seed>>16;
        if(!seed) seed=1u;
    }
    lock_audio();first_seed=seed;update_next_locked();unlock_audio();
}
bool kui_music_set_playlist(unsigned collection,unsigned mode) {
    if(collection>KUI_MUSIC_ALL || mode>KUI_MUSIC_REPEAT) return false;
    lock_audio();
    bool changed=music.status.collection!=collection;
    if(changed || music.status.mode!=mode) {
        music.status.collection=collection;music.status.mode=mode;
        music.status.skipped_mask=0;
        order_locked();update_next_locked();
    }
    unlock_audio();
    return changed;
}
void kui_music_skip(unsigned index) {
    if(index>=KUI_MUSIC_TRACKS) return;
    lock_audio();music.status.skipped_mask|=1u<<index;update_next_locked();unlock_audio();
}
static void set_loop_locked(unsigned index) {
    const struct cached_track *t=&music.tracks[index];
    music.loop=(struct kui_pcm_loop){.data=t->file+t->wav.offset,
        .bytes=t->wav.bytes,.frame_bytes=t->wav.frame_bytes};
}
static void describe_locked(unsigned index) {
    const struct cached_track *t=&music.tracks[index];
    struct kui_music_status *s=&music.status;
    s->loaded=true;s->current_index=index;s->sample_rate=t->wav.rate;
    s->compressed=t->format==MUSIC_VORBIS;s->adpcm=t->format==MUSIC_AICA;
    s->pcm_bytes=(uint32_t)t->wav.bytes*(s->adpcm?4u:1u);
    uint32_t frames=s->pcm_bytes/(2u*t->wav.channels);
    s->duration_ms=(uint32_t)(((uint64_t)frames*1000u+s->sample_rate/2u)/s->sample_rate);
    s->elapsed_ms=0;s->loops=0;
    memcpy(s->title,t->title,sizeof(s->title));
    update_next_locked();
}
/* The 28 KiB ring runs ~2.6 seconds ahead of the speakers. All pinned
 * recordings are longer than that and end in the same initial predictor
 * state. No file read, decoder, channel restart or allocation at the join. */
static size_t fill_aica_locked(uint8_t *out,size_t bytes) {
    size_t tail=music.loop.bytes-music.loop.position;
    if(bytes<tail) return kui_pcm_loop_fill(&music.loop,out,bytes);
    memcpy(out,music.loop.data+music.loop.position,tail);
    unsigned ready=available(&music.status)&music.status.cached_mask;
    for(unsigned i=0;i<KUI_MUSIC_TRACKS;i++)
        if(music.tracks[i].format!=MUSIC_AICA) ready&=~(1u<<i);
    unsigned next=music.feed_index;
    if(music.status.mode!=KUI_MUSIC_REPEAT) next=walk(&music.status,ready,next,1);
    music.feed_index=next;music.queued=true;
    set_loop_locked(next);update_next_locked();
    if(bytes>tail) {
        memcpy(out+tail,music.loop.data,bytes-tail);
        music.loop.position=bytes-tail;
    }
    return bytes;
}
/* Keep display time and the normalized gain on the audible song. Unsigned
 * deltas survive timer wrap. A late service never invents an unqueued title. */
static void clock_locked(void) {
    struct kui_music_status *s=&music.status;
    uint32_t elapsed=(uint32_t)timer_ms_gettime64()-music.started_ms;
    if(!s->duration_ms) return;
    if(elapsed>=s->duration_ms) {
        if(!s->adpcm) {
            elapsed%=s->duration_ms;++s->loops;
            music.started_ms=(uint32_t)timer_ms_gettime64()-elapsed;
        } else if(music.queued) {
            music.started_ms+=s->duration_ms;
            elapsed-=s->duration_ms;
            bool change=s->current_index!=music.feed_index;
            music.queued=false;describe_locked(music.feed_index);
            if(change) set_song_gain_locked();
        } else elapsed=s->duration_ms;
    }
    s->elapsed_ms=elapsed;
}

static void *stream_data(snd_stream_hnd_t hnd,int requested,int *received) {
    (void)hnd;
    if(!received) return NULL;
    *received=0;
    /* Called synchronously by KOS start/poll while audio_lock is already held.
     * Its arguments are bytes, including both channels, in the pinned KOS. */
    if(requested<=0 || (unsigned)requested>MUSIC_CALLBACK_BYTES || !music.status.loaded) return NULL;
    unsigned capacity=music.status.adpcm?ADPCM_STREAM_BYTES/2u:music.loop.frame_bytes*MUSIC_STREAM_BYTES/4u;
    if((unsigned)requested>capacity) return NULL;
    uint8_t *out=music.status.adpcm?callback_data[music.next_buffer]:
        (uint8_t *)(((uintptr_t)music.pcm_buffers+31u)&~(uintptr_t)31u)+music.next_buffer*capacity;
    music.next_buffer^=1u;
    size_t count=music.status.adpcm?fill_aica_locked(out,(size_t)requested):
        music.ogg.decoder?kui_ogg_fill(&music.ogg,out,(size_t)requested):
        kui_pcm_loop_fill(&music.loop,out,(size_t)requested);
    if(!count) return NULL;
#if KUI_SCI2_STORAGE_GUI
    if(capture_audio.active) ++capture_audio.fills;
#endif
    *received=(int)count;return out;
}
static void pause_locked(void) {
    preview_stop_locked();
    if(music.stream!=SND_STREAM_INVALID) {
        snd_stream_destroy(music.stream);music.stream=SND_STREAM_INVALID;
    }
    free(music.pcm_buffers);music.pcm_buffers=NULL;
    music.muted=false;
    music.queued=false;
    music.feed_index=music.status.current_index;
    if(music.status.loaded && music.status.adpcm) {
        set_loop_locked(music.feed_index);
        update_next_locked();
    }
    music.status.playing=false;
    music.status.paused=music.status.loaded && music.status.enabled;
}
void kui_music_pause(void) {
    lock_audio();supersede_request_locked();music.preview_suspended=true;pause_locked();
    if(music.status.paused && !music.playback_failed) notice_locked("Music paused");
    unlock_audio();
}
void kui_music_release_audio(void) {
    lock_audio();supersede_request_locked();music.preview_suspended=true;pause_locked();
    if(music.audio_initialized) {snd_stream_shutdown();music.audio_initialized=false;}
    unlock_audio();
}
static void resume_locked(void) {
#ifdef KUI_ON_CONSOLE
    if(!music.thread) {problem_locked("Audio service unavailable; restart K-UI");return;}
#endif
    if(!music.status.enabled || !music.status.loaded || music.status.playing || music.playback_failed) return;
    if(!music.status.volume) {music.muted=true;notice_locked("Muted");return;}
    unsigned channels=music.tracks[music.status.current_index].wav.channels;
    if(!initialize_streams_locked(channels)) {
        music.playback_failed=true;problem_locked("Audio initialization failed; choose Music again");return;
    }
    unsigned buffer=music.status.adpcm?ADPCM_STREAM_BYTES:MUSIC_STREAM_BYTES;
    /* KOS reads at most half the per-channel ring in a single callback.
     * Larger PCM buffers live only as long as the active stream. */
    if(!music.status.adpcm && !(music.pcm_buffers=malloc(channels*buffer+31u))) {
        music.playback_failed=true;problem_locked("Not enough RAM for PCM buffers");return;
    }
    music.stream=snd_mem_available()<music.stream_channels*buffer?SND_STREAM_INVALID:snd_stream_alloc(stream_data,buffer);
    if(music.stream==SND_STREAM_INVALID) {
        free(music.pcm_buffers);music.pcm_buffers=NULL;
        music.playback_failed=true;problem_locked("Audio stream unavailable; choose Music again");return;
    }
    music.next_buffer=0;
#if KUI_SCI2_STORAGE_GUI
    music.poll_valid=false;
#endif
    snd_stream_queue_enable(music.stream);
    if(music.status.adpcm) {
        /* A new AICA channel always starts from the initial predictor. */
        music.loop.position=0;music.status.elapsed_ms=0;
        music.feed_index=music.status.current_index;music.queued=false;
        snd_stream_start_adpcm(music.stream,music.status.sample_rate,0);
    } else snd_stream_start(music.stream,music.status.sample_rate,music.loop.frame_bytes==4);
    /* A queued start keeps KOS's command-queue lock until snd_stream_queue_go,
     * and snd_stream_volume takes that lock again for a two-channel stream.
     * The lock is not recursive: on one thread that is a failed assertion and
     * abort. One channel: the gain rides in the same queue pass as the start.
     * Two channels: release the queue first; the gain follows at once. */
    bool two_channels=!music.status.adpcm && music.loop.frame_bytes==4;
    if(!two_channels) set_song_gain_locked();
    snd_stream_queue_go(music.stream);snd_stream_queue_disable(music.stream);
    if(two_channels) set_song_gain_locked();
    music.started_ms=(uint32_t)timer_ms_gettime64()-music.status.elapsed_ms;
    music.muted=false;
    music.status.playing=true;music.status.paused=false;notice_locked("Playing from RAM");
}
void kui_music_resume(void) {lock_audio();music.preview_suspended=false;resume_locked();unlock_audio();}
void kui_music_request_select(unsigned index,unsigned number) {
    if(!number) return;
    request_number=0;request_index=index;request_number=number;
}
static bool select_locked(unsigned index);
static void apply_request_locked(void) {
    unsigned number=request_number;
    if(!number || number==request_seen) return;
    unsigned index=request_index;
    if(request_number!=number) return;   /* Replaced while reading: next poll. */
    request_seen=number;
    if(select_locked(index)) music.status.selected_request=number;
}
void kui_music_service(void) {
    lock_audio();
#if KUI_SCI2_STORAGE_GUI
    /* Keep 32 ms control response. A mono 22.05 kHz song has 743 ms
     * per PCM half-buffer. Skip redundant play-cursor reads BEFORE queuing
     * behind SCI2. Never delay a preview, track request or first poll. */
    bool pending=request_number && request_number!=request_seen;
    bool slow=music.status.adpcm || (music.status.compressed &&
              music.status.sample_rate<=22050 && music.loop.frame_bytes==2);
    bool skip=!pending && preview.stream==SND_STREAM_INVALID &&
        (!music.status.playing || (slow && music.poll_valid &&
        (uint32_t)timer_ms_gettime64()-music.last_poll_ms<(music.status.adpcm?256u:160u)));
    unlock_audio();
    if(skip || !kui_music_rx_begin()) return;
    lock_audio();
#endif
#if KUI_SCI2_STORAGE_GUI
    if(capture_audio.active && music.status.playing) {
        sample_gap();
        ++capture_audio.polls;
    }
#endif
    /* Automatic gain changes also touch G2, so wait for the RX permit. */
    if(music.status.playing) clock_locked();
    apply_request_locked();
#if KUI_SCI2_STORAGE_GUI
    /* Timestamp actual service, including when the preceding wait crossed
     * the millisecond counter wrap. A failed wait never consumes a poll. */
    music.last_poll_ms=(uint32_t)timer_ms_gettime64();
    music.poll_valid=music.status.playing;
#endif
    if(preview.stream!=SND_STREAM_INVALID &&
       ((preview.cancel && preview.cancel()) || snd_stream_poll(preview.stream)<0))
        preview_stop_locked();
    if(music.status.playing && snd_stream_poll(music.stream)<0) {
        pause_locked();music.playback_failed=true;problem_locked("Audio stopped after a playback error; choose Music again");
    }
    unlock_audio();
#if KUI_SCI2_STORAGE_GUI
    kui_music_rx_end();
#endif
}
#ifdef KUI_ON_CONSOLE
static void *audio_worker(void *unused) {
    (void)unused;
    for(;;) {
        lock_audio();bool stop=music.thread_stop;unlock_audio();
        if(stop) break;
        kui_music_service();thd_sleep(MUSIC_POLL_MS);
    }
    return NULL;
}
#endif
void kui_music_shutdown(void) {
#ifdef KUI_ON_CONSOLE
    lock_audio();music.thread_stop=true;kthread_t *thread=music.thread;unlock_audio();
    if(thread) thd_join(thread,NULL);
#endif
    kui_music_release_audio();lock_audio();kui_ogg_close(&music.ogg);
    for(unsigned i=0;i<MUSIC_SLOTS;i++) {free(music.tracks[i].file);memset(&music.tracks[i],0,sizeof(music.tracks[i]));}
    free(music.arena);music.arena=NULL;
    free(music.partial.file);memset(&music.partial,0,sizeof(music.partial));
    memset(&music.loop,0,sizeof(music.loop));music.playback_failed=false;
    memset(&music.status,0,sizeof(music.status));notice_locked("Music off");
#ifdef KUI_ON_CONSOLE
    music.thread=NULL;
#endif
    unlock_audio();
}
void kui_music_init(kui_log_fn log) {
    kui_music_shutdown();lock_audio();music.log=log;music.next_buffer=0;
    /* A request made before this service started is not replayed. */
    request_seen=request_number;
    music.status.volume=30;order_locked();update_next_locked();
    music.thread_stop=false;music.preview_suspended=false;unlock_audio();
#ifdef KUI_ON_CONSOLE
    kthread_attr_t attrs={.stack_size=32u*1024u,.label="kui-audio"};
    music.thread=thd_create_ex(&attrs,audio_worker,NULL);
    if(!music.thread) {lock_audio();music.playback_failed=true;problem_locked("Audio service unavailable");unlock_audio();}
#endif
}
void kui_music_set_config(bool enabled,unsigned volume_percent) {
    lock_audio();music.playback_failed=false;
    if(enabled && !music.status.enabled) music.preview_suspended=false;
    music.status.enabled=enabled;music.status.volume=volume_percent>100?100:volume_percent;
    if(!enabled) {supersede_request_locked();pause_locked();notice_locked("Music off");}
    else {
        if(!music.status.volume) {
            bool resume=music.status.playing || music.muted;
            supersede_request_locked();pause_locked();music.muted=resume;
            notice_locked("Muted");
        } else if(music.muted) resume_locked();
        if(preview.stream!=SND_STREAM_INVALID)
            snd_stream_volume(preview.stream,(int)kui_music_aica_volume(music.status.volume));
        set_song_gain_locked();
    }
    unlock_audio();
}
static void cache_status_locked(void) {
    music.status.cached_mask=0;music.status.decoder_bytes=music.arena?MUSIC_ARENA_BYTES:0;
    music.status.cache_bytes=music.status.decoder_bytes;
    for(unsigned i=0;i<MUSIC_SLOTS;i++) if(music.tracks[i].file) {
        music.status.cached_mask|=1u<<i;music.status.cache_bytes+=(uint32_t)music.tracks[i].size;
    }
}
static void release_file_locked(uint8_t *file) {
    if(file) {free(file);++music.status.file_frees;}
}
static void allocated_locked(size_t bytes) {
    ++music.status.file_allocations;music.status.loading_bytes+=(uint32_t)bytes;
    uint32_t total=music.status.cache_bytes+music.status.loading_bytes;
    if(total>music.status.peak_file_bytes) music.status.peak_file_bytes=total;
}
static void *arena_workspace(uint8_t *arena) {
    return (void *)(((uintptr_t)arena+15u)&~(uintptr_t)15u);
}
/* Only the selected song can own the open decoder; the arena itself stays
 * while any cached song is an Ogg that may be selected later. */
static void trim_arena_locked(void) {
    if(!music.arena || music.ogg.decoder) return;
    for(unsigned i=0;i<MUSIC_SLOTS;i++) if(music.tracks[i].file && music.tracks[i].format==MUSIC_VORBIS) return;
    release_file_locked(music.arena);music.arena=NULL;
}
static void unload_locked(void) {
    memset(&music.loop,0,sizeof(music.loop));
    music.status.loaded=false;music.status.paused=false;music.status.compressed=false;music.status.adpcm=false;
    music.status.current_index=0;music.status.sample_rate=0;music.status.pcm_bytes=0;music.status.title[0]=0;
    music.status.elapsed_ms=music.status.duration_ms=0;music.status.loops=0;
    update_next_locked();
}
static bool pinned_locked(unsigned i) {
    return (music.status.loaded && music.status.current_index==i) ||
           (music.queued && music.feed_index==i);
}
static void evict_locked(unsigned i) {
    release_file_locked(music.tracks[i].file);
    memset(&music.tracks[i],0,sizeof(music.tracks[i]));
    trim_arena_locked();cache_status_locked();
}
static void drop_partial_locked(void) {
    release_file_locked(music.partial.file);
    memset(&music.partial,0,sizeof(music.partial));music.status.loading_bytes=0;
}
static bool reserve_locked(size_t size,unsigned index) {
    cache_status_locked();
    /* Reject an impossible replacement before sacrificing any working
     * rotation. The selected Vorbis decoder cannot share a staging arena. */
    size_t pinned=music.ogg.decoder?MUSIC_ARENA_BYTES:0u;
    for(unsigned i=0;i<MUSIC_SLOTS;i++) if(pinned_locked(i)) pinned+=music.tracks[i].size;
    if(size>KUI_MUSIC_CACHE_MAX-pinned) return false;
    /* A rolling pair of long tracks, plus the small Classic rotation.
     * Retire played tracks before allocating another MiB-sized buffer. */
    if(index>=KUI_MUSIC_CLASSIC && index<KUI_MUSIC_TRACKS) {
        unsigned keep=KUI_MUSIC_CUSTOM_INDEX;
        for(unsigned i=KUI_MUSIC_CLASSIC;i<KUI_MUSIC_TRACKS;i++) {
            if(!music.tracks[i].file) continue;
            if(keep==KUI_MUSIC_CUSTOM_INDEX || pinned_locked(i)) keep=i;
        }
        for(unsigned i=KUI_MUSIC_CLASSIC;i<KUI_MUSIC_TRACKS;i++)
            if(i!=keep && !pinned_locked(i) && music.tracks[i].file) evict_locked(i);
    }
    for(unsigned i=0;i<MUSIC_SLOTS && size>KUI_MUSIC_CACHE_MAX-music.status.cache_bytes;i++)
        if(!pinned_locked(i) && music.tracks[i].file) evict_locked(i);
    return size<=KUI_MUSIC_CACHE_MAX-music.status.cache_bytes;
}
/* Drain the audio, then free every cached song and the decoder arena. */
static void drop_songs_locked(void) {
    pause_locked();kui_ogg_close(&music.ogg);
    for(unsigned i=0;i<MUSIC_SLOTS;i++) {
        release_file_locked(music.tracks[i].file);memset(&music.tracks[i],0,sizeof(music.tracks[i]));
    }
    release_file_locked(music.arena);music.arena=NULL;
    unload_locked();cache_status_locked();
}
static bool stopped(kui_cancel_fn cancel) {return cancel && cancel();}
static bool select_locked(unsigned index);
static bool is_ogg_path(const char *path) {
    size_t n=strlen(path);return n>=4u && path[n-4]=='.' &&
        (path[n-3]=='o'||path[n-3]=='O') && (path[n-2]=='g'||path[n-2]=='G') &&
        (path[n-1]=='g'||path[n-1]=='G');
}
/* A missing packaged song can use a previous format on the same mount.
 * A card error, cancellation or corrupt file must preserve current playback.
 * A custom path is always read exactly as requested. With `unplayable` the
 * other songs make way before the read: see kui_music_load_alone. */
static bool cache_path(unsigned index,const char *path,const char *title,
    size_t limit,bool mounted,kui_cancel_fn cancel,bool *unplayable) {
    if(stopped(cancel)) {report("Load cancelled; previous song retained");return false;}
    /* A held partial read belongs to one song; any other load releases it. */
    lock_audio();if(music.partial.file && music.partial.index!=index) drop_partial_locked();unlock_audio();
    struct kui_storage_session card={0};
    if(!mounted) {
        /* Keep the previous song and queued trigger requests live throughout
         * the read. A mounted preload borrows its caller's session instead. */
        const char *error=kui_storage_session_open_media(&card,false);
        if(error) {report(error);return false;}
    }
    FATFS fs;FIL file;bool opened=false,ok=false;
    const char *problem="Cannot mount SD card; previous song retained";
    uint8_t *loaded=NULL,*staging=NULL;size_t file_size=0;struct kui_wav wav={0};
    enum music_format format=index<KUI_MUSIC_TRACKS?MUSIC_AICA:
        is_ogg_path(path)?MUSIC_VORBIS:MUSIC_PCM16;
    bool missing=false,invalid=false,cancelled=false;
    size_t at=0;uint32_t crc=0;
    if(!mounted && !kui_mount(&fs,music.log)) goto out;
    if(stopped(cancel)) {cancelled=true;problem="Load cancelled; previous song retained";goto out;}
    FRESULT r=f_open(&file,path,FA_READ);
    if(r==FR_NO_FILE && index<KUI_MUSIC_CLASSIC) {
        char fallback[96];
        snprintf(fallback,sizeof(fallback),"0:/KUI/apps/music/%s",files[index]);
        r=f_open(&file,fallback,FA_READ);format=MUSIC_VORBIS;
        if(r==FR_NO_FILE && legacy_files[index]) {
            snprintf(fallback,sizeof(fallback),"0:/KUI/apps/music/%s",legacy_files[index]);
            r=f_open(&file,fallback,FA_READ);format=MUSIC_PCM16;
        }
    }
    if(r!=FR_OK) {missing=r==FR_NO_FILE || r==FR_NO_PATH;problem=missing?"Track file missing; previous song retained":"Cannot open track";goto out;}
    opened=true;
    FSIZE_t length=f_size(&file);
    if(length<44 || length>limit) {invalid=true;problem=index==KUI_MUSIC_CUSTOM_INDEX?"Song file must be 44 bytes to 6 MiB":"Invalid bundled song size";goto out;}
    file_size=(size_t)length;
    if(format==MUSIC_AICA && file_size!=aica_tracks[index].bytes) {
        invalid=true;problem="Incomplete ADPCM track; previous song retained";goto out;
    }
    /* An Ogg is fully validated in its own staging arena, so the song playing
     * from the shared arena continues. The budget includes both. */
    size_t staging_size=format==MUSIC_VORBIS?MUSIC_ARENA_BYTES:0;
    /* Continue a cancelled read of this same bundled file: same size and same
     * first cluster on the card. The whole-file CRC below still checks it. */
    lock_audio();if(unplayable) drop_songs_locked();
    if(music.partial.file && format==MUSIC_AICA && music.partial.size==file_size &&
       music.partial.sclust==file.obj.sclust) {
        loaded=music.partial.file;at=music.partial.at;crc=music.partial.crc;
        memset(&music.partial,0,sizeof(music.partial));
    } else if(music.partial.file) drop_partial_locked();
    bool room=reserve_locked(file_size+staging_size,index);
    if(room && !loaded && (loaded=malloc(file_size))) {
        allocated_locked(file_size);
        if(staging_size && (staging=malloc(staging_size))) allocated_locked(staging_size);
    }
    unlock_audio();
    if(!room) {problem="Not enough cache space; choose a smaller song first";goto out;}
    if(!loaded || (staging_size && !staging)) {problem="Not enough RAM; previous song retained";goto out;}
    if(at && f_lseek(&file,(FSIZE_t)at)!=FR_OK) {problem="Track read failed; previous song retained";goto out;}
    /* No audio mutex here: the independent service continues the previous PCM
     * throughout SD reads. The temporary allocation was included in reserve. */
    while(at<file_size) {
        if(stopped(cancel)) {cancelled=true;problem="Load cancelled; previous song retained";goto out;}
        UINT requested=(UINT)(file_size-at);if(requested>32768u) requested=32768u;
        UINT got=0;r=f_read(&file,loaded+at,requested,&got);
        if(r!=FR_OK || got!=requested) {problem="Track read failed; previous song retained";goto out;}
        if(format==MUSIC_AICA) crc=kui_crc32(crc,loaded+at,got);
        at+=got;
    }
    if(stopped(cancel)) {cancelled=true;problem="Load cancelled; previous song retained";goto out;}
    if(format==MUSIC_AICA) {
        if(!aica_track(index,file_size,crc,&wav)) {
            invalid=true;problem="Damaged ADPCM track; previous song retained";goto out;
        }
    } else if(format==MUSIC_VORBIS) {
        struct kui_ogg ogg;
        if(!kui_ogg_open(&ogg,loaded,file_size,arena_workspace(staging),KUI_OGG_WORKSPACE_BYTES,cancel)) {
            invalid=!stopped(cancel);problem=!invalid?"Load cancelled; previous song retained":
                "Invalid/unsupported Ogg: mono/stereo Vorbis, 8-44.1 kHz, bounded decoder";goto out;
        }
        wav=(struct kui_wav){.bytes=(size_t)ogg.frames*ogg.channels*2u,.rate=ogg.rate,
            .channels=ogg.channels,.frame_bytes=ogg.channels*2u};
        kui_ogg_close(&ogg);
    } else if(!kui_wav_parse(loaded,file_size,&wav)) {
        invalid=true;problem="Unsupported WAV: use mono/stereo PCM16, 8-44.1 kHz";goto out;
    }
    ok=true;
out:
    if(opened && f_close(&file)!=FR_OK) {ok=false;invalid=false;problem="Cannot close track; previous song retained";}
    if(!mounted) {
        const char *error=kui_storage_session_close(&card);
        if(error) {ok=false;missing=invalid=false;problem=error;}
    }
    if(ok && stopped(cancel)) {ok=false;cancelled=true;problem="Load cancelled; previous song retained";}
    if(!ok) {
        if(unplayable) *unplayable=missing || invalid;
        lock_audio();
        /* Only a cancelled bundled ADPCM read is kept for later; any other
         * failure frees its bytes and any partial read of this song. */
        if(cancelled && loaded && format==MUSIC_AICA && index<KUI_MUSIC_TRACKS && !staging) {
            music.partial.file=loaded;music.partial.size=file_size;music.partial.at=at;music.partial.crc=crc;
            music.partial.sclust=file.obj.sclust;music.partial.index=index;loaded=NULL;
        } else if(!cancelled) drop_partial_locked();
        release_file_locked(loaded);release_file_locked(staging);
        music.status.loading_bytes=music.partial.file?(uint32_t)music.partial.size:0u;
        if(missing && index<KUI_MUSIC_TRACKS) music.status.missing_mask|=1u<<index;
        if(invalid && index<KUI_MUSIC_TRACKS) music.status.invalid_mask|=1u<<index;
        update_next_locked();
        unlock_audio();report(problem);return false;
    }
    lock_audio();
    /* Only a selected custom slot can be replaced; drain it before swapping its
     * allocation, after the replacement has been fully validated and closed. */
    bool selected=music.status.loaded && music.status.current_index==index;
    if(selected) {pause_locked();kui_ogg_close(&music.ogg);}
    release_file_locked(music.tracks[index].file);
    music.tracks[index]=(struct cached_track){.file=loaded,.size=file_size,.wav=wav,.format=format};
    snprintf(music.tracks[index].title,sizeof(music.tracks[index].title),"%s",title);
    /* The first cached Ogg keeps its staging arena as the shared decoder arena. */
    if(format==MUSIC_VORBIS && !music.arena) {music.arena=staging;staging=NULL;}
    release_file_locked(staging);music.status.loading_bytes=0;music.status.missing_mask&=~(1u<<index);
    music.status.invalid_mask&=~(1u<<index);music.status.skipped_mask&=~(1u<<index);
    trim_arena_locked();cache_status_locked();update_next_locked();
    /* Custom loads also select their new PCM in this same transaction. Leaving
     * the old loop visible after freeing its selected file would let a Resume
     * on another thread dereference that freed memory at the unlock boundary. */
    if(selected || index==KUI_MUSIC_CUSTOM_INDEX) {
        supersede_request_locked();
        (void)select_locked(index);
    }
    unlock_audio();return true;
}
static bool cache_menu(unsigned index,bool mounted,kui_cancel_fn cancel) {
    if(index>=KUI_MUSIC_TRACKS) {report("Unknown track");return false;}
    lock_audio();bool cached=music.tracks[index].file!=NULL;unlock_audio();
    if(cached) return true;
    char path[96];
    snprintf(path,sizeof(path),"0:/KUI/apps/music/%s",adpcm_files[index]);
    return cache_path(index,path,titles[index],KUI_MUSIC_FILE_MAX,mounted,cancel,NULL);
}
bool kui_music_cache_menu(unsigned index,kui_cancel_fn cancel) {return cache_menu(index,false,cancel);}
bool kui_music_cache_menu_mounted(unsigned index,kui_cancel_fn cancel) {return cache_menu(index,true,cancel);}
static bool select_locked(unsigned index) {
    if(index>=MUSIC_SLOTS || !music.tracks[index].file) return false;
    music.preview_suspended=false;
    music.playback_failed=false;
    if(music.status.loaded && music.status.current_index==index && music.loop.data==music.tracks[index].file+music.tracks[index].wav.offset) {
        resume_locked();return true;
    }
    pause_locked();kui_ogg_close(&music.ogg);struct cached_track *track=&music.tracks[index];
    /* The file passed the full check when cached. Reopening only rebuilds the
     * codec tables in the shared arena; it neither allocates nor reads SD. */
    if(track->format==MUSIC_VORBIS && (!music.arena || !kui_ogg_reopen(&music.ogg,track->file,track->size,
       arena_workspace(music.arena),KUI_OGG_WORKSPACE_BYTES))) {
        unload_locked();music.playback_failed=true;problem_locked("Cached Ogg did not reopen; choose another song");
        return false;
    }
    /* The callback borrows the selected cache slot. Never hold a second
     * conversion buffer or invoke the Vorbis decoder for an AICA stream. */
    set_loop_locked(index);
    music.feed_index=index;
    music.playback_failed=false;
    describe_locked(index);
    music.status.paused=music.status.enabled;notice_locked("Track cached in RAM");resume_locked();return true;
}
bool kui_music_select_cached(unsigned index) {
    lock_audio();supersede_request_locked();bool ok=select_locked(index);unlock_audio();return ok;
}
static unsigned next_index_locked(unsigned current,int direction) {
    return kui_music_next_index_in(&music.status,current,direction);
}
unsigned kui_music_next_index(unsigned current,int direction) {
    lock_audio();unsigned index=next_index_locked(current,direction);unlock_audio();return index;
}
bool kui_music_step_cached(int direction,unsigned *wanted) {
    lock_audio();unsigned index=next_index_locked(music.status.current_index,direction);
    if(wanted) *wanted=index;
    supersede_request_locked();
    bool ok=select_locked(index);unlock_audio();return ok;
}
void kui_music_clear_cache(void) {
    lock_audio();supersede_request_locked();music.preview_suspended=true;drop_partial_locked();drop_songs_locked();
    /* The card may have changed; look for missing songs again. */
    music.playback_failed=false;music.status.missing_mask=music.status.invalid_mask=music.status.skipped_mask=0;update_next_locked();
    notice_locked("Music stopped; song cache released");
    unlock_audio();
}
bool kui_music_load(unsigned index,kui_cancel_fn cancel) {
    return kui_music_cache_menu(index,cancel) && kui_music_select_cached(index);
}
static bool same_card_path(const char *a,const char *b) {
    /* The caller normalizes separators/components; FatFs names are insensitive
     * to ASCII case. The bundled music paths are ASCII only. */
    while(*a && *b) {
        unsigned char x=(unsigned char)*a++,y=(unsigned char)*b++;
        if(x>='A' && x<='Z') x=(unsigned char)(x+('a'-'A'));
        if(y>='A' && y<='Z') y=(unsigned char)(y+('a'-'A'));
        if(x!=y) return false;
    }
    return !*a && !*b;
}
unsigned kui_music_bundle_index(const char *name) {
    if(name) for(unsigned i=0;i<KUI_MUSIC_TRACKS;i++) {
        if(same_card_path(name,adpcm_files[i]) || (i<KUI_MUSIC_CLASSIC &&
           (same_card_path(name,files[i]) || (legacy_files[i] && same_card_path(name,legacy_files[i]))))) return i;
    }
    return KUI_MUSIC_CUSTOM_INDEX;
}
bool kui_music_load_path(const char *path,const char *title,kui_cancel_fn cancel) {
    if(!path || path[0]!='/' || strlen(path)>127u || !title) {report("Invalid song path");return false;}
    if(stopped(cancel)) {report("Load cancelled; previous song retained");return false;}
    const char *base=strrchr(path,'/')+1;
    if((size_t)(base-path)==sizeof("/KUI/apps/music/")-1u) {
        char dir[sizeof("/KUI/apps/music/")];
        memcpy(dir,path,sizeof(dir)-1u);dir[sizeof(dir)-1u]=0;
        unsigned index=kui_music_bundle_index(base);
        if(index<KUI_MUSIC_TRACKS && same_card_path(dir,"/KUI/apps/music/")) return kui_music_load(index,cancel);
    }
    char qualified[131];snprintf(qualified,sizeof(qualified),"0:%s",path);
    return cache_path(KUI_MUSIC_CUSTOM_INDEX,qualified,title,KUI_MUSIC_CUSTOM_MAX,false,cancel,NULL);
}
bool kui_music_load_alone(const char *path,const char *title,kui_cancel_fn cancel,bool *unplayable) {
    *unplayable=false;
    if(!path || path[0]!='/' || strlen(path)>127u || !title) {report("Invalid song path");return false;}
    char qualified[131];snprintf(qualified,sizeof(qualified),"0:%s",path);
    return cache_path(KUI_MUSIC_CUSTOM_INDEX,qualified,title,KUI_MUSIC_CUSTOM_MAX,true,cancel,unplayable);
}
