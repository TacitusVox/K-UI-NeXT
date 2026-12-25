/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_MUSIC_PLAYER_H
#define KUI_MUSIC_PLAYER_H
#include "kui/apps.h"
#include "kui/destination.h"
#define KUI_MUSIC_PLAYER_ROWS 8u
struct kui_music_player_entry {char name[KUI_DEST_NAME_CAP];bool directory,disabled;};
struct kui_music_player_page {
    struct kui_music_player_entry entries[KUI_MUSIC_PLAYER_ROWS];
    unsigned count;bool has_more;
    char root[KUI_DEST_ROOT_CAP],message[128];
};
/* Single I/O worker only. Discard the directory snapshot on entry, refresh
 * or before other apps can change the card. This never stops playback. */
void kui_music_player_forget_listing(void);
/* Read-only, one bounded sorted snapshot for paging. Folders too large for
 * the index remain browsable in card order. Offset counts entries, not pages.
 * Paths use '/Music/song.wav'. */
bool kui_music_player_list(const char *root,unsigned offset,
    struct kui_music_player_page *out,kui_log_fn log,kui_cancel_fn cancel);
/* The song after `name` in a folder, or before it with `back`: by name as the
 * page lists them, or in the shuffled order that `seed` stands for. After the
 * last comes the first. `out` is empty when there is no other song; *songs
 * counts them all. `name` itself may be gone. One read of the folder through
 * a volume "0:" that the worker has already mounted; nothing is kept. */
bool kui_music_folder_next(const char *root,const char *name,bool back,bool shuffle,uint32_t seed,
    char out[KUI_DEST_NAME_CAP],unsigned *songs,kui_cancel_fn cancel);
/* Preload a PCM16 WAV or Ogg Vorbis file (mono/stereo 8–44.1 kHz, <=6 MiB) into the shared
 * background player, then return. SD is released before playback starts; failed
 * or cancelled replacement keeps the previously selected song. */
void kui_music_player_run(const char *path,unsigned volume,struct kui_app_status *out,
    kui_log_fn log,kui_cancel_fn cancel,kui_app_progress_fn progress);
#endif
