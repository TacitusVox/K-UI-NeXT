/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_MUSIC_H
#define KUI_MUSIC_H
#include "kui/probe.h"
#define KUI_MUSIC_CLASSIC 6u
#define KUI_MUSIC_TRACKS 20u
enum kui_music_collection { KUI_MUSIC_NEXT, KUI_MUSIC_ORIGINAL, KUI_MUSIC_ALL };
enum kui_music_mode { KUI_MUSIC_SEQUENCE, KUI_MUSIC_SHUFFLE, KUI_MUSIC_REPEAT };
#define KUI_MUSIC_CUSTOM_INDEX KUI_MUSIC_TRACKS
#define KUI_MUSIC_FILE_MAX (2u*1024u*1024u)
#define KUI_MUSIC_CUSTOM_MAX (6u*1024u*1024u)
#define KUI_MUSIC_CACHE_MAX (8u*1024u*1024u)
struct kui_music_status {
    bool enabled,loaded,playing,paused,compressed,adpcm;
    bool problem; /* message says what keeps the music from playing. */
    /* missing_mask: bundled songs whose files this card lacks. They leave the
     * L/R cycle until Clear cache or a successful load of that song. */
    unsigned volume,current_index,cached_mask,missing_mask,invalid_mask;
    /* Bundled songs kui_music_skip was told about: the card or the RAM failed
     * them again and again, though the file may be fine. The rotation passes
     * over them, and so does L/R while any other song is left. */
    unsigned skipped_mask;
    unsigned collection,mode,next_index;
    uint32_t elapsed_ms,duration_ms;
    /* How often a WAV or Ogg song has come to its end since it was selected;
     * each time it starts again by itself. */
    unsigned loops;
    uint8_t order[KUI_MUSIC_TRACKS];
    char next_title[40];
    uint32_t sample_rate,pcm_bytes,cache_bytes,decoder_bytes;
    /* File allocations: ready cache plus an in-flight replacement. cache_bytes
     * includes decoder_bytes, one ~384 KiB arena shared by all cached Oggs;
     * an Ogg load stages a second arena while validating the new file.
     * Fixed callback buffers, thread stack and KOS streamer are separate. */
    uint32_t loading_bytes,peak_file_bytes,file_allocations,file_frees;
    /* Number of the newest kui_music_request_select the audio service has
     * applied; 0 before any. */
    unsigned selected_request;
    char title[40],message[128];
};
/* One audio thread polls RAM-only callbacks. Public controls/status copies
 * serialize with it; only the existing I/O worker may call preload functions.
 * The audio mutex is never held across SD reads or calls to the app logger. */
void kui_music_init(kui_log_fn log);
/* The first song after a start is drawn from the songs of the soundtrack
 * with this number; 0 (the default) starts at the soundtrack's first song.
 * The songs after it follow in the playlist's order. */
void kui_music_first_song(uint32_t seed);
const char *kui_music_track_name(unsigned index);
const char *kui_music_track_file(unsigned index);
/* Bare file name. Unrecognized names return KUI_MUSIC_CUSTOM_INDEX. */
unsigned kui_music_bundle_index(const char *name);
/* Configure the RAM rotation. Returns true on a change of collection. */
bool kui_music_set_playlist(unsigned collection,unsigned mode);
void kui_music_status_copy(struct kui_music_status *out);
/* Display-only snapshot: never wait for the decoder/stream refill. Returns
 * false without changing out while the audio thread owns its mutex. Keep the
 * preceding UI snapshot and try on the next poll. Controls and worker decisions
 * needing authoritative state continue to use status_copy. */
bool kui_music_status_try_copy(struct kui_music_status *out);
/* Snapshot under the audio mutex, then emit through the app logger after
 * releasing it. Safe while loading/capturing; performs no storage I/O. */
void kui_music_log_stats(const char *reason);
/* Compatibility snapshot for single-threaded host clients; console/UI callers
 * should use status_copy, not retain a pointer across controls. */
const struct kui_music_status *kui_music_status(void);
void kui_music_set_config(bool enabled,unsigned volume_percent);
/* Preload one bundled track without changing the selected song. Failed or
 * cancelled replacements retain current playback; inactive cache may be evicted.
 * The cache budget includes the temporary new allocation, at most 8 MiB total.
 * Bundled songs use Yamaha ADPCM. Older cards can use Ogg or PCM16 WAV. */
bool kui_music_cache_menu(unsigned index,kui_cancel_fn cancel);
/* The same preload through a volume "0:" the calling worker has already
 * mounted and keeps: no SD connect, mount, unmount or disconnect. */
bool kui_music_cache_menu_mounted(unsigned index,kui_cancel_fn cancel);
bool kui_music_load(unsigned index,kui_cancel_fn cancel);
/* Normalize/validate the caller's card path before passing it here. PCM16 WAV or Ogg Vorbis,
 * up to 6 MiB including headers. Ogg compressed bytes stay cached; all I/O finishes before selecting the cache.
 * Selecting a bundled file by path (including an old name) reuses its menu
 * slot instead of duplicating it as a custom song; matching is ASCII
 * case-insensitive. */
bool kui_music_load_path(const char *path,const char *title,kui_cancel_fn cancel);
/* The same for the next song of a folder, through a volume "0:" the calling
 * worker has already mounted and keeps. Never two songs in RAM: once the file
 * is open and its size is right, every cached song is freed, and then it is
 * read. Until then the song that plays goes on; after that a failure leaves
 * no song. *unplayable: the file is missing or is no song for this player. */
bool kui_music_load_alone(const char *path,const char *title,kui_cancel_fn cancel,bool *unplayable);
/* No card I/O, safe while capture owns SD. Returns false if track isn't cached.
 * step_cached traverses bundled songs plus the retained custom song, if any,
 * skipping songs known to be missing; with none left it keeps the current one.
 * Returns the wanted bundled index when uncached, via wanted. */
bool kui_music_select_cached(unsigned index);
bool kui_music_step_cached(int direction,unsigned *wanted);
unsigned kui_music_next_index(unsigned current,int direction);
/* The same L/R cycle over a status snapshot, without the audio mutex. */
unsigned kui_music_next_index_in(const struct kui_music_status *status,unsigned current,int direction);
/* Pass over a bundled song after repeated failed reads, until it loads, the
 * cache is cleared or the playlist changes. RAM only. */
void kui_music_skip(unsigned index);
/* For one control thread: never waits for the audio mutex. The audio service
 * selects cached song `index` at its next poll; a newer request replaces one
 * not yet applied. `number` must be nonzero and change with each request;
 * status.selected_request reports it once applied. An uncached song is not
 * selected: preload it from the worker and select it there. */
void kui_music_request_select(unsigned index,unsigned number);
/* Call from the single I/O worker while no preload is active. RAM-only: Stop
 * first drains audio, then releases cached files. Enabled/volume are preserved. */
void kui_music_clear_cache(void);
void kui_music_pause(void);
void kui_music_resume(void);
/* Normally called by the audio service thread; exposed for deterministic host
 * tests. Never reads SD. A playback failure latches until explicit controls. */
void kui_music_service(void);
void kui_music_shutdown(void);
/* Drain and release global KOS streamer, retaining cache/config. Used only for
 * the startup cue and exiting to the BIOS, not ordinary foreground work. */
void kui_music_release_audio(void);
/* Preview PCM is borrowed until stop. The optional cancellation check runs on
 * the audio thread under its mutex and must only read nonblocking RAM state.
 * Stop is safe after cancellation. Only the viewer/hover worker owns playback. */
bool kui_music_preview_enabled(void);
bool kui_music_preview_play(const int16_t *samples, size_t count, unsigned rate, kui_cancel_fn cancel);
void kui_music_preview_stop(void);
void kui_music_play_boot_chime(kui_cancel_fn cancel);
#endif
